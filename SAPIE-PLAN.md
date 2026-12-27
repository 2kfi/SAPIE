# SAPIE V1 Engineering Plan

## Objective

Make SAPIE's client DLL a dependable Steamworks compatibility layer for explicitly supported games and interface versions. A game loading the SAPIE DLL is not, by itself, evidence of compatibility: ABI layout, method semantics, asynchronous lifecycles, server-backed behavior, and real-game operation must all be verified.

This is an engineering roadmap, not a claim that the listed functionality is already implemented. Compatibility claims must be backed by source-level evidence, automated tests, or reproducible game-session results.

## Guiding principles

1. ABI correctness before feature breadth. Never return an interface pointer whose vtable layout is not known to match the requested version.
2. Explicit support boundaries. Reject unknown or incompatible interface versions. Unsupported operations must fail honestly and consistently; they must not fabricate success, ownership, identity, or server data.
3. Separate local emulation from SAPIE-backed behavior. Document which operations are local, persisted by the SAPIE server, or dependent on external infrastructure.
4. Test lifecycles, not just construction. Interface creation, callbacks, call results, cancellation, teardown, and error paths all require coverage.
5. Per-game evidence. Compatibility is recorded per game build, architecture, interface version, and tested feature set.
6. No Valve-equivalence claims. SAPIE-issued credentials are SAPIE credentials and are not proof of Valve account ownership, Valve licensing, or Valve authentication.

## Workstream 1 — Steamworks ABI and compatibility contract (V1-01, critical)

### 1.1 Complete the method/interface inventory

Extend docs/STEAMWORKS-API-INVENTORY.md into the authoritative compatibility record. Inventory:

- Every exported SteamAPI_* and SteamInternal_* symbol and flat API export.
- Every interface factory, accepted historical interface version, and returned implementation.
- Every method on each supported interface.
- Callback IDs/types, call-result types, and asynchronous operations.
- ABI-visible structs, enums, handles, pointer ownership, calling conventions, and architecture assumptions.

Classify every method as implemented, SAPIE-backed, partial, unsupported, or unknown. Record whether behavior is local, server-backed, or infrastructure-dependent. Link each claim to the implementation and its tests. Do not infer game support solely from SDK declarations.

### 1.2 Verify historical interface layouts and exports

- Establish the supported target architectures and platform ABI for each release artifact.
- Compare interface declarations and historical vtable layouts against corresponding Steamworks SDK headers/reference definitions.
- Verify method order, signatures, calling conventions, return types, structure size/alignment/field offsets, and pointer adjustment where inheritance is involved.
- Inspect actual generated DLL/shared-library exports, including required names and symbol decoration.
- Audit every interface factory. An unrecognized version must return the documented failure value/null unless binary layout compatibility is explicitly demonstrated and tested.
- Do not alias a historical version to a current interface merely because the factory can return a pointer.
- Resolve the legacy/modern build distinction: implement genuinely distinct interface-era sets or remove claims that the configurations represent different compatibility eras.

### 1.3 Callback and call-result lifecycle

Add deterministic tests and fix the implementation for:

- Registration, unregistration, duplicate registration, and object destruction.
- Multiple listeners and callback dispatch ordering.
- Results received before and after call-result registration.
- Completion, cancellation, timeout, and failure paths.
- SteamAPI_RunCallbacks dispatch behavior and callback payload validity.
- Teardown/shutdown behavior, including no callbacks into destroyed objects.
- Correct callback identity and result contents for supported asynchronous methods.

A returned handle or constructed interface is not sufficient evidence that an asynchronous operation works.

### 1.4 ABI regression suite and release gates

Add automated tests for exports, architecture-specific ABI, interface version routing, vtable dispatch, structure layout, calling conventions, and unknown-version rejection. Run them against built artifacts for every supported architecture. Keep source-level checks separate from binary-level checks.

Acceptance criteria:

- Every advertised interface version has a verified layout and an explicit factory mapping.
- Unknown versions are rejected safely.
- Export tables are checked on built artifacts for each supported architecture.
- ABI-visible structures and calling conventions have regression coverage.
- Callback and call-result lifecycle tests pass.
- The inventory distinguishes verified behavior from unknown or untested behavior.

## Workstream 2 — Authentication tickets and identity (V1-02, high)

Unify the client DLL and Go server around an explicitly SAPIE-owned ticket lifecycle.

- Connect GetAuthSessionTicket to server-issued SAPIE tickets rather than an unrelated local compatibility-ticket path.
- Define ticket issuance, app scoping, expiry, server-side validation, replay policy, cancellation, and callback semantics.
- Define behavior for GetAuthTicketForWebApi and RequestEncryptedAppTicket; implement only when their contracts can be supported correctly.
- Replace placeholder behavior in UserHasLicenseForApp with a truthful SAPIE-specific policy or an explicit unsupported result.
- Ensure every failure path reports failure rather than a fabricated successful ticket or ownership assertion.

Acceptance criteria: end-to-end issuance and validation tests cover valid, expired, wrong-app, cancelled, replayed, and unknown tickets. Documentation clearly states that SAPIE tickets do not establish Valve ownership or Valve authentication.

## Workstream 3 — Statistics and achievements (V1-03, high)

Complete the protocol and persistence path for typed stats and achievements.

- Implement Go session handling for the existing StatsSet protocol message.
- Validate stat names, types, ranges, and app/user scope.
- Persist accepted changes and return meaningful success/failure results.
- Ensure StoreStats uploads pending values and does not merely issue a read.
- Keep client cache state consistent with server acknowledgements and failures.
- Complete achievement read/unlock synchronization and reset semantics.
- Define and test behavior for offline updates and reconnect synchronization if offline mutation is supported.

Acceptance criteria: integration tests prove that integer/float stats and achievement changes survive a server restart and are visible to a second authenticated session. Failed validation or persistence is reported to the caller.

## Workstream 4 — Client server browser (V1-04B, high)

Implement ISteamMatchmakingServers.

- Provide distinct Internet, LAN, Friends, Favorites, History, and Spectator query semantics where supported.
- Do not route every list method through the LAN implementation.
- Define refresh lifecycle, cancellation, result ordering, duplicate handling, and callback delivery.
- Implement server details and player-detail retrieval with explicit unsupported/error behavior where data is unavailable.
- Define the discovery provider/protocol and its relationship to the DPMS service; do not conflate it with lobby matchmaking or gameplay transport.

Acceptance criteria: tests demonstrate that each supported list source has its own semantics, refresh and cancellation behave correctly, and callbacks return valid result data. Internet discovery is verified against a running service.

## Workstream 5 — P2P networking validation (V1-05, high)

Treat current direct UDP and relay paths as a foundation, not proof of full SteamNetworkingSockets compatibility.

- Audit connection state transitions, peer/lobby authorization, blocking, source identity enforcement, direct-path failure, relay fallback, timeouts, disconnect, and resource cleanup.
- Add deterministic unit and integration tests for transport state and routing.
- Run real-client tests on the same LAN and across different networks.
- Verify direct connectivity where available and relay fallback where direct connectivity fails.
- Test reconnection, disconnect, timeout, and server restart behavior.
- Record tested NAT/network conditions and known limitations.

Acceptance criteria: two actual game clients complete a representative gameplay session over both direct and relay paths, with clean failure/recovery behavior in tested scenarios. Packet-routing unit tests alone do not satisfy this gate.

## Workstream 6 — Per-game compatibility profiles (V1-06)

Maintain a profile for every game SAPIE claims to support. The profile is part of the game's published SAPIE `metadata.json` and records:

- Exact game title/build and executable identity, including SHA-256 and the SAPIE package artifact containing those bytes.
- Client/server architecture and operating environment.
- Requested Steamworks interface versions.
- Verified features and test evidence for each.
- Authentication, stats, discovery, and networking results.
- Known limitations, unsupported methods, and reproduction steps.

Use verified, partial, unsupported, and untested states. A profile marked verified must have verified results for every declared feature and every release area. `SAPIE-package compatibility set --id ID --profile FILE` adds or updates a profile; package validation rejects profiles whose executable hash does not match the selected artifact's write manifest. Never promote a game to a compatibility claim based only on successful DLL loading or launcher startup.

## Proposed implementation and review sequence

1. Complete and review the source-backed compatibility inventory (PR #68).
2. Establish the ABI contract and explicit interface-version routing.
3. Add export, layout, architecture, and factory regression tests.
4. Fix and test callback/call-result lifecycles.
5. Complete ticket issuance/validation and identity semantics.
6. Implement server-backed stats persistence and achievement synchronization.
7. Implement the client server browser independently of LAN discovery.
8. Validate P2P with real game clients and document results.
9. Publish per-game compatibility profiles and release evidence.

Keep each workstream in reviewable changes with focused tests. Avoid combining broad runtime changes with documentation-only inventory changes.

## Steamworks compatibility release gates

These are the eleven release gates from the compatibility checklist. A gate is checked only when the complete criterion is verified with evidence; an open PR, partial implementation, or queued/running CI is not sufficient.

**Verified release gates: 2/11**

- [ ] Every advertised interface version has a verified layout.
- [x] Unknown interface versions are safely rejected.
- [x] Exported DLL symbols are verified across supported architectures.
- [ ] ABI regression tests cover historical interface versions.
- [ ] Callback and call-result lifecycles pass regression tests.
- [ ] Unsupported methods do not falsely report success.
- [ ] SAPIE ticket issuance and validation work end to end.
- [ ] Statistics persist on the Go server.
- [ ] Internet discovery is independent of LAN discovery.
- [ ] Two real game clients successfully complete networking tests.
- [ ] Per-game profiles document verified functionality and limitations.

### Current evidence and partial progress

| Gate | Status | Evidence / remaining work |
|---|---|---|
| Interface layouts | In progress (not verified) | PR #100 and #105 reject eight unproven aliases/placeholders. This follow-up makes the spec/header harness fail closed and derive its test set from every literal positive version in `legacy_dispatch_test.cpp`, plus the explicit server-pipe-only ABI list; each route must have an exact versioned SDK header or an exact matching version string in its shared SDK header. Missing declarations, method-count/order/signature mismatches, and unknown signature fields fail CI. It also explicitly covers the direct GameServerStats, Game Search, and Parties factories, as well as generic UnifiedMessages, AppDisableUpdate, AppTicket, GameStats, and MasterServerUpdater routes. It also rejects `SteamNetworkingSocketsSerialized002`-`005` and the legacy `STEAMCONTROLLER_INTERFACE_VERSION` literal because no authoritative declaration matches those strings. Source-level signature evidence exists for 40 selected interface versions via `client/harness/spec_abi_header_test.cpp` (spec-vs-SDK-header name/return/arg check; CTest/CI linux-x64; reports unverified slots when spec types are unknown). Runtime slot-count/non-null/slot-diff evidence exists for a small selected set via `client/harness/legacy_vtable_test.cpp`; selected call-through/default-path evidence exists via `client/harness/legacy_dispatch_test.cpp` and `client/harness/old_client_sim_test.cpp`. Verification-only audit `tools/check_abi_coverage.py` (runs in CTest as `sapie_abi_coverage_audit` when Python3 is present) reports 182 literal advertised versions in `client/dll/steam_client.cpp`: 179/182 have spec files, 165/182 have heuristic header matches, 27/182 are covered by spec_abi_header_test, 16/182 are mentioned by legacy_vtable_test, 162/182 are mentioned by legacy_dispatch/old_client_sim source (mention is not layout proof). Missing specs: `SteamGameServer006`, `SteamGameServer007`, `STEAMCONTROLLER_INTERFACE_VERSION_002`. Not verified: complete binary calling-convention, structure layout, enum, pointer-adjustment, adapter-forwarding, and per-architecture/runtime evidence remain outstanding, and the audit is a coverage inventory rather than layout proof. |
| Unknown-version rejection | Verified | Merged PR #103 head `4c5fe817` passed [ci #52067596930](https://github.com/2kfi/SAPIE/actions/runs/52067596930) and [ci_new #52067596968](https://github.com/2kfi/SAPIE/actions/runs/52067596968), all 24 jobs each. Null, empty, unknown, and malformed values are checked across all 27 public `ISteamClient` getter methods and the public SteamInternal creation/FindOrCreate boundaries. The merged B matrix contained 536 positive exact-routing assertions. This A follow-up removes unverified entries from that positive set and now exercises 417 runtime positive routing checks after rejecting UserStats001-012, GameServerStats001, SteamUtils002/003/005/006/007/010, UGC012-017, SteamClient007, SteamGameServer005, 008-011, 014, NetworkingSockets002-004, 006, 008-009, 012, Apps002-008, and Inventory002-003 and keeping UnifiedMessages generic-only: 118 direct getter versions, 118 of those through the generic factory, 19 generic-only routes, 22 SteamClient versions through each creation export, and 118 user FindOrCreate routes. The four serialized-sockets strings were removed from the positive generic-only route list, and the unverified controller legacy literal is now explicitly rejected. GameServerItems001-004 remain excluded from client-pipe positives because they are server-pipe-only. Inventory002 and current Inventory003 are rejected because the SetProperty overloads appear in a different vtable order between the spec and vendored SDK header. SteamUtils002/003/005/006/007/010 are rejected because their SKYNET spec versus SDK-header method counts are 11/14, 17/18, 23/27, 25/29, 27/26, and 39/38 respectively; only v004, v008, and v009 remain in the supported historical matrix. UGC012 is rejected because its two `CreateQueryAllUGCRequest` overloads appear in reverse vtable order in the SKYNET spec compared with the vendored SDK header. UGC013 is rejected because both overloaded method pairs (`CreateQueryAllUGCRequest` slots 1/2 and `GetQueryUGCKeyValueTag` slots 13/14) are reversed in the SKYNET spec compared with the vendored SDK header. UGC014-016 are rejected because each SKYNET spec reverses the `CreateQueryAllUGCRequest` cursor/page overloads in slots 1/2 compared with the corresponding vendored SDK header. UserStats001-012 are rejected because the SKYNET specs reverse the SDK overload order for float/int `GetStat` and `SetStat`: v001-011 differ from their matching versioned SDK declarations, and v012 differs from the shared SDK header whose macro identifies the current version. v013 uses explicit named methods whose order matches the exact spec and versioned header. SteamClient007 is rejected because its SKYNET spec declares 22 methods while its vendored SDK header declares 21. SteamGameServerStats001 is rejected because the spec reverses float/int `GetUserStat` and `SetUserStat` overload slots relative to the SDK. SteamGameServer005 is rejected because its spec declares 15 methods, including `GetGameplayStats`, while its SDK header declares 14. SteamGameServer008-011 and 014 are also rejected because their matching spec/header method counts differ (17/15, 19/17, 23/21, 44/43, and 44/46 respectively); v012, v013, and current v015 remain accepted. SteamController008 has one spelling-only SDK alias at the Xbox-origin translation slot (`GetActionOriginFromXboxOrigin_` in the header versus `GetActionOriginFromXboxOrigin` in the spec); the vtable slot and full signature still have to match. SteamGameCoordinator001 also has a spelling-only alias for slot 0 (`SendMessage_` in the header versus `SendMessage` in the spec); its slot and full signature are still checked. SteamGameServer015 has a spelling-only deprecated-name alias at slot 38 (`SendUserConnectAndAuthenticate_DEPRECATED` in the spec versus `SendUserConnectAndAuthenticate` in the active SDK declaration); its slot and full signature remain checked. It has a second deprecated-name alias at slot 40 (`SendUserDisconnect_DEPRECATED` versus `SendUserDisconnect`), also checked against the active slot and signature. SteamUser023 has a deprecated-name alias at slot 3 (`InitiateGameConnection_DEPRECATED` versus `InitiateGameConnection`), with the slot and full signature still checked. It has a second deprecated-name alias at slot 4 (`TerminateGameConnection_DEPRECATED` versus `TerminateGameConnection`), also with slot and signature checks. SteamNetworkingSockets003 is rejected because its SKYNET spec declares 29 methods while its matching SDK header declares 33. SteamNetworkingSockets004 is also rejected because its spec declares 31 methods while the SDK header declares 33. SteamNetworkingSockets006 is rejected because its spec declares 34 methods while the SDK header declares 36. SteamNetworkingSockets009 is rejected because its spec declares 41 methods while the SDK header declares 40. v002 (28/29), v008 (39/44), and current v012 (47/46) are also rejected; only v001, v010, and v013 remain accepted in the checked generic-only NetworkingSockets matrix. This verifies route behavior and source declarations, not full historical binary ABI layout. |
| Exported symbols | Verified | Current PR #102 head `05fd0518` passed [ci_new #52063625477](https://github.com/2kfi/SAPIE/actions/runs/52063625477) and [ci #52063625521](https://github.com/2kfi/SAPIE/actions/runs/52063625521). All ten client architecture/era builds passed exact comparison against the 1,244-name manifest: zero missing and zero unexpected exports. This verifies exported names/architecture only, not interface vtable/method ABI. |
| Historical ABI tests | In progress (not verified) | The source-level spec/header matrix now covers every literal positive route and fails closed on unknown declarations/signatures. Runtime vtable forwarding remains selective. Verification-only audit `tools/check_abi_coverage.py` (runs in CTest as `sapie_abi_coverage_audit` when Python3 is present) cross-references 182 literal advertised versions in `client/dll/steam_client.cpp`: 179/182 have spec files, 165/182 have heuristic header matches, 27/182 are covered by spec_abi_header_test, 16/182 are mentioned by legacy_vtable_test, 162/182 are mentioned by legacy_dispatch/old_client_sim source (mention is not layout proof). Missing specs: `SteamGameServer006`, `SteamGameServer007`, `STEAMCONTROLLER_INTERFACE_VERSION_002`. Not verified: complete historical-version coverage, struct size/alignment/field offsets, calling conventions, architecture-specific binary/export checks, and full vtable dispatch proof for every advertised historical version. |
| Callback/call-result lifecycles | In progress (not verified) | Existing runtime evidence: `client/harness/callback_runtime_test.cpp` (C++ Steamworks runtime harness) proves `GetAuthSessionTicketResponse_t`, `ValidateAuthTicketResponse_t`, and `UserStatsStored_t` are emitted at runtime against a live SAPIE server; `tools/harness` runs it on native linux-x64 CI when `SAPIE_CALLBACK_RUNTIME_TEST_BIN` is set (`.github/workflows/ci_new.yml`, `.github/workflows/build_new.yml`), and the Go harness also passes protocol-level ticket/stats callback-driving flows locally (`go run .` in `tools/harness`, 2026-12-27). This PR adds verification-only unit test `client/harness/callback_lifecycle_test.cpp` (ctest: `sapie_callback_lifecycle_test`) covering SteamCallResults/SteamCallBacks mechanics already supported by code: call-result dispatch with payload/api_call ID, multiple listeners on one call result, unregister prevents dispatch, listener registered after result creation but before dispatch receives it, `SteamAPICallCompleted_t` notification/cleanup, and SteamCallBacks registration/dispatch/unregister plus stored-result delivery to later-registered callback. Not verified: the new C++ unit test has not been built/run locally (no local C++ toolchain for this build) and needs CI; no coverage for duplicate-registration semantics, timeout/cancellation/failure paths, dispatch ordering guarantees beyond exercised cases, teardown/shutdown with no callbacks into destroyed objects, or all supported async Steamworks methods. Gate remains open. |
| Honest unsupported behavior | In progress | The inventory identifies stubs and misleading behavior, but a complete method-by-method correction and verification is outstanding. |
| Ticket issuance/validation (V1-07 gate) | In progress (not verified) | PRs [#73](https://github.com/2kfi/SAPIE/pull/73) / [#79](https://github.com/2kfi/SAPIE/pull/79) merged baseline parsing/identity checks. Dev-client contains server-issued single-use ticket records (uth_tickets, SHA-256 hash only, no raw nonce), bounded TicketRequest issuance with explicit failure/0 on error, TicketValidateRequest/Response + TicketCancel (additive proto, regenerated Go pb), server-side consume-on-validate, app/identity binding, expiry/altered/replay/mismatch/unknown rejection, and admin verify kept issuance-only. Plan notes (code, not re-proven in this pass) also describe SAPIE client wait-for-server-issuance, server-verdict auth gating, cancel revocation, and truthful UserHasLicenseForApp/RequestEncryptedAppTicket local-only/explicit-fail behavior. Evidence (this verification-only pass, Windows, dev-client worktree): cd server && go test ./internal/state ./internal/session ./internal/protocol -count=1 PASS. State tests cover valid/consume-single-use, wrong user/app/number/zero/empty/short, tampered, replay, expired/cancelled, foreign-cancel, raw-nonce-not-stored, invalid args (server/internal/state/state_test.go). Session TCP test TestTicketValidateAndStatsOverTCPWithRestart covers zero-appid refusal, cross-client valid validation, replay, wrong identity/app, mismatch/tamper not consuming original, expired rejection, and post-restart survival (server/internal/session/session_test.go). New verification-only session TCP test TestTicketValidateCancelledAndUnknownOverTCP covers cancelled-ticket rejection and unknown-never-issued-ticket rejection over TCP. 	ools/harness contains ticket issuance/second-client validation/replay/mismatch/tamper checks (not re-run this pass). client/harness/auth_ticket_validation_test.cpp covers ticket format parse/write only (not run this pass). Docs updated to state SAPIE tickets do not establish Valve ownership or Valve authentication and to reflect single-use server-side validation bound to identity/appid/number (docs/PROTOCOL.md, docs/SECURITY.md). Not verified / remaining gaps: no local C++ build/runtime, no C++ callback runtime harness run (SAPIE_CALLBACK_RUNTIME_TEST_BIN path unexecuted), no real game auth-path proof, no CI/review evidence for this PR, and no evidence every real game auth path behaves identically. |
| Go statistics persistence (V1-08 gate) | In progress (partially verified; gate open) | PRs [#74](https://github.com/2kfi/SAPIE/pull/74) / [#75](https://github.com/2kfi/SAPIE/pull/75) / [#80](https://github.com/2kfi/SAPIE/pull/80) merged baseline persistence/upload/snapshot plumbing. PR [#96](https://github.com/2kfi/SAPIE/pull/96) merged the ack-honesty/validation path: server `StatsSet` validates (achievements-in-StatsSet rejected, nil/empty name/value limits, duplicate names, batch cap, atomic upsert) and returns `StatsSetResponse{ok,error}`; client emits `UserStatsStored_t` success/failure from server ack (legacy no-ack path defaults ok only when StatsGet arrives). Evidence (code/tests reviewed): file-backed Go SQLite persistence across reopen (`TestSetStatsPersistsAndScopesByAppID`), TCP StatsSet/StatsGet persistence across server restart on same DB file (`TestTicketValidateAndStatsOverTCPWithRestart`: valid ack, duplicate rejected without corrupting accepted value, cross-client read, value returned after restart), invalid-batch rejection/no-corruption (`TestSetStatsRejectsDuplicateNames`, `TestSetStatsRejectsOversizedBatchAtomically`), authenticated store path (`TestStatsSetPersistsAuthenticatedAccount`). Harness source includes `PASS StatsSet ack honesty and cross-client persistence` (in-memory run path; not disk restart). Verification-only review command (this PR, Windows): `cd server && go test ./internal/state ./internal/session -count=1` PASS. See `docs/verification/gate-8-stats-persistence.md`. Not verified: full real Steam client/game `StoreStats`->`UserStatsStored_t` end-to-end path, full Steamworks UserStats semantics, multi-app stress/load, and all failure modes/runtime coverage. Gate remains open. |
| SAPIE-backed Internet discovery | In progress (not verified) | Branch `feat/v1-04b-sapie-discovery-v1-06-profiles` adds an authenticated SAPIE directory query over the existing game protocol: Internet and Friends are distinct sources, LAN remains local, results are scoped by AppID, Friends uses the block-aware persisted friend list, stale registrations expire, and requests carry correlation IDs, explicit completion, and an eight-second failure timeout. Favorites, History, Spectator, and filtered queries fail instead of returning LAN data. Server tests cover AppID isolation and Friends filtering. Still required: Go/C++ CI, a live client-to-Go-server directory test, and full callback/cancel/refresh lifecycle evidence. The gate remains unchecked. |
| Two real game clients | Not started | No reproducible two-client gameplay/networking test evidence recorded. |
| Per-game profiles | In progress (not verified) | The package project and published `metadata.json` now carry per-build profiles with executable path/SHA-256/artifact binding, OS and architecture, interface versions, feature evidence, per-area statuses, limitations, and reproduction steps. `SAPIE-package compatibility set` validates the selected executable against its artifact write manifest; launcher-core metadata parsing accepts the optional profile collection. A package test covers publishing and rejects a mismatched executable hash. No actual game profile is claimed until a real build has been tested and its evidence recorded. |

### V1-01A/B/C baseline gap analysis (2026-12-26)

Audit baseline: `dev-client` at `e2ba80120828fc549061c50e1c24ea1f922e5b9c`. PRs [#72](https://github.com/2kfi/SAPIE/pull/72), [#83](https://github.com/2kfi/SAPIE/pull/83), and [#96](https://github.com/2kfi/SAPIE/pull/96) are merged baseline work. Their implementation is reused; none is counted as proof that a release gate is complete.

#### V1-01A — advertised interface layouts

- `client/harness/spec_abi_header_test.cpp` derives its matrix from every literal positive route in `legacy_dispatch_test.cpp`. It requires the matching SKYNET spec and either an exact versioned SDK header or a shared SDK header with an exact matching version macro, then fails on missing declarations, method-count/order/signature mismatches, or unknown/incomplete signature fields. This is source-level declaration evidence only; it does not independently prove binary ABI properties.
- `client/harness/legacy_vtable_test.cpp` still exercises selected adapters and a subset of runtime vtable slots. The expanded fail-closed source matrix does not establish all runtime adapter dispatch, calling conventions, inheritance/pointer adjustment, ABI-visible structure size/alignment/offsets, or enum values.
- `GetISteamMatchmaking` previously accepted `SteamMatchMaking001` but returned an `ISteamMatchmaking002` pointer behind a TODO. There is no matching `isteammatchmaking001.h`; PR #100 rejects it. The same PR rejects `SteamUtils001` and `SteamInput007` because their historical declarations are absent and the only justification was matching initial slots.
- The A follow-up also rejects `SteamMatchMakingServers001` (no authoritative historical server-interface declaration is vendored), `STEAMREMOTESTORAGE_INTERFACE_VERSION015` (no v015 header), `STEAMSCREENSHOTS_INTERFACE_VERSION001` (no v001 header), and `STEAMVIDEO_INTERFACE_V007` (no v007 header). Each former route returned a newer interface pointer behind a slot-count or local-layout comment. It also rejects the bare `STEAMUGC_INTERFACE_VERSION` placeholder; the concrete numbered versions remain distinct. UGC012 is rejected because its two `CreateQueryAllUGCRequest` overloads appear in reverse vtable order in the SKYNET spec versus the vendored SDK header. UGC013 is also rejected because both overloaded method pairs (`CreateQueryAllUGCRequest` slots 1/2 and `GetQueryUGCKeyValueTag` slots 13/14) are reversed in the SKYNET spec versus the vendored SDK vtable. UGC014–016 are also rejected because their cursor/page `CreateQueryAllUGCRequest` overloads are reversed in the SKYNET specs versus the matching vendored SDK vtables. UGC017 is also rejected because its 90-method spec conflicts with the vendored 89-method SDK interface declaration. Apps002 is rejected because its spec declares eight methods while the versioned header declares seven. Apps004 is rejected because its spec declares fourteen methods while its versioned header declares fifteen, including `RegisterActivationCode`. Apps005–008 are also rejected because of additional method-count or slot-signature mismatches, including the Apps006 `GetDlcDownloadProgress`/`RegisterActivationCode` conflict. UserStats001–012 are rejected because their `GetStat`/ `SetStat` float/int overload slot order differs from the corresponding SDK declarations. v013 remains accepted because its explicitly named methods match.
- `GetISteamUtils` previously mapped `SteamUtils001` to the 002 declaration based on a first-slots-match comment; no historical 001 declaration is present in the vendored SDK tree. `GetISteamInput` previously mapped `SteamInput007` to the local v006 declaration based on a slot-equivalence comment, while no version-007 declaration is vendored. V1-01A now rejects both mappings rather than treating comments or slot counts as ABI proof.
- The layout matrix in `docs/STEAMWORKS-API-INVENTORY.md` must distinguish versions that are returned, versions deliberately rejected, and names merely recognized by generic routing. A SKYNET spec file alone is not ABI evidence.

#### V1-01B — unknown interface rejection

- PR #72's strict matcher is present: `steam_interface_version_matches` rejects null pointers and uses exact string equality.
- The main `GetISteam*` factories and generic family router are substantially fail-closed. Generic routing uses a family prefix only to select a factory; the target factory must still accept an exact version string.
- Baseline defect: `create_client_interface(const char *ver)` called `strstr(ver, "SteamClient")` before checking `ver`; `SteamInternal_CreateInterface` and `SteamGameServerInternal_CreateInterface` reach this path. The two `SteamInternal_FindOrCreate*Interface` wrappers also formatted the supplied version with `%s` before generic validation. PR #103 adds early null guards in `create_client_interface` and at all four public SteamInternal entry points before diagnostic formatting and routing.
- PR #103 adds null and empty-string rejection checks to all 27 public `ISteamClient` getter methods, plus unknown/malformed checks across all getter families and the generic router. It also exercises null, empty, unknown, and malformed inputs through `SteamInternal_CreateInterface`, both `SteamInternal_FindOrCreate*Interface` wrappers, and `SteamGameServerInternal_CreateInterface`. The positive exact-version matrix verifies 536 routes: 155 direct getter routes, those 155 through the generic router, 25 generic-only client-pipe routes, 23 exact SteamClient versions through each creation entry point, and 155 user FindOrCreate routes. `SteamGameServerItems001`–`004` are intentionally excluded from client-pipe positives because they are server-pipe-only. Both [ci #52067091688](https://github.com/2kfi/SAPIE/actions/runs/52067091688) and [ci_new #52067091677](https://github.com/2kfi/SAPIE/actions/runs/52067091677) passed all jobs on head `3307e4df`. Gate 2 is verified; historical ABI proof remains Gate 1.

#### V1-01C — compiled export verification

- `.github/workflows/ci_new.yml` already builds all five requested target architectures for both `legacy` and `modern` interface eras. V1-01C adds a verifier step to each client matrix job and stores its JSON report in the uploaded artifact.
- The source-derived manifest is `client/steamworks-exports.json` (1,244 unique names). Its sorted-name fingerprint `fnv1a32:991beece` matches the PE exports extracted from both Windows architectures in the existing release artifacts. The set is built from the flat SteamAPI header, public/internal SteamAPI headers, and exported client definitions in `dll.cpp`/ `flat.cpp`.
- Inspection of all ten existing release artifacts from Actions run [`51844685457`](https://github.com/2kfi/SAPIE/actions/runs/51844685457): Windows x86/x64, both eras, each contain exactly 1,244 expected named exports. Every one of those names is present on Linux x86/x64/ARM64, both eras, but Linux also exports 9,783–15,784 extra dynamic symbols depending on target. This is the concrete reason V1-01C adds `client/steamworks-exports.map` with a local catch-all.
- `tools/verify_steamworks_exports.py` checks PE export names with `objdump`, ELF defined dynamic symbols with `nm`, architecture with `objdump -f`/`readelf -h`, and writes a report including missing/unexpected names and the binary SHA-256. Fresh builds must demonstrate that the link map yields exact parity.
- Gate 3 is verified on current PR #102 head `05fd0518`: both [ci_new run #52063625477](https://github.com/2kfi/SAPIE/actions/runs/52063625477) and [ci run #52063625521](https://github.com/2kfi/SAPIE/actions/runs/52063625521) passed all ten client target/era builds. Every compiled PE/ELF export verifier reported exact equality with the 1,244-name manifest: zero missing and zero unexpected exports. The job artifacts include JSON reports; the Linux x64 legacy job also passed all six native client tests and the callback proof harness. This gate verifies exported names and architecture only, not interface method ABI.

#### Separate existing release-build failure (not part of V1-01)

Actions release run `51844685457` failed in `server/internal/router/TestRelayPacketLimitDropsOverflow` at `router_test.go:409`: 201 frames were observed against a 200-frame limit. The current in-memory limiter computes its cutoff with `Unix()` and compares truncated second values; a wall-clock second boundary can discard events that are still within the one-second window. This is a server rate-limit defect to fix and test on a separate branch/PR. Do not combine router changes with ABI work.

#### Focused implementation sequence

1. **V1-01A:** reject mappings that cannot be proven; expand the per-version source/header and runtime vtable matrix; add regression evidence for method slots and ABI-visible types. Keep any version without authoritative layout evidence explicitly unsupported.
2. **V1-01B:** guard null version strings at every public/internal factory boundary; exercise every factory family with exact supported versions, deliberately supported historical versions, unknown names, malformed suffixes, empty strings, and null pointers.
3. **V1-01C:** freeze the expected export manifest from the compatibility declarations, apply the documented Linux export visibility policy, inspect the actual PE/ELF output for every matrix entry, and retain JSON plus readable reports with each build artifact.
4. Run the existing client/server suites without folding unrelated fixes into the ABI commits. A passing compile or test suite is necessary but not sufficient to verify any gate.

### Active implementation PRs

- [PR #68 — Steamworks inventory and engineering plan](https://github.com/2kfi/SAPIE/pull/68): open, not merged.
- [PR #72 — Strict interface-version routing](https://github.com/2kfi/SAPIE/pull/72): merged (baseline; see gate row for remaining ABI evidence).
- [PR #73 — Authentication-ticket validation](https://github.com/2kfi/SAPIE/pull/73): merged baseline; V1-07 server-issuance/validation completion is implemented on `feat/v1-07-v1-08-gates` (pending review/CI).
- [PR #74 — Go statistics persistence](https://github.com/2kfi/SAPIE/pull/74): merged baseline.
- [PR #75 — Client statistics upload](https://github.com/2kfi/SAPIE/pull/75): merged baseline; V1-08 ack-honesty/validation completion is implemented on `feat/v1-07-v1-08-gates` (pending review/CI).
- [PR #79 — Ticket validation follow-up](https://github.com/2kfi/SAPIE/pull/79): merged baseline (reused).
- [PR #80 — Stats upload follow-up](https://github.com/2kfi/SAPIE/pull/80): merged baseline (reused).

Do not mark a gate complete until its acceptance criteria are met and the corresponding tests or reproducible integration evidence are available.

## Scope boundaries and non-goals

This plan does not promise complete Steamworks SDK compatibility, Valve authentication/ownership equivalence, a complete Internet server browser, or complete networking compatibility from unit tests. Any unsupported method must have a deliberate, documented behavior and must not report success unless the operation actually succeeded.
