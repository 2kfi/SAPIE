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

## Workstream 4 — Client server discovery and browser (V1-04, high)

Implement ISteamMatchmakingServers using SAPIE's own server-discovery infrastructure. SAPIE's Go server is the Internet discovery service; clients must not depend on DPMS or any external DP/ID Tech master-server service.

- Provide distinct Internet, LAN, Friends, Favorites, History, and Spectator query semantics where supported.
- Internet discovery queries SAPIE's server directory/API and returns SAPIE-registered game servers.
- Keep LAN discovery as a separate source with its own query and refresh behavior.
- Do not implement DP/ID Tech master-server registration, DP heartbeat/challenge packets, or DPMS compatibility.
- Define refresh lifecycle, cancellation, result ordering, duplicate handling, and callback delivery.
- Implement server details and player-detail retrieval with explicit unsupported/error behavior where data is unavailable.
- Keep server discovery separate from lobby matchmaking and gameplay transport.

Acceptance criteria: tests demonstrate that each supported list source has its own semantics, refresh and cancellation behave correctly, and callbacks return valid result data. Internet discovery is verified against SAPIE's running Go server.

## Workstream 5 — P2P networking validation (V1-05, high)

Treat current direct UDP and relay paths as a foundation, not proof of full SteamNetworkingSockets compatibility.

- Audit connection state transitions, peer/lobby authorization, blocking, source identity enforcement, direct-path failure, relay fallback, timeouts, disconnect, and resource cleanup.
- Add deterministic unit and integration tests for transport state and routing.
- Run real-client tests on the same LAN and across different networks.
- Verify direct connectivity where available and relay fallback where direct connectivity fails.
- Test reconnection, disconnect, timeout, and server restart behavior.
- Record tested NAT/network conditions and known limitations.

Acceptance criteria: two actual game clients complete a representative gameplay session over both direct and relay paths, with clean failure/recovery behavior in tested scenarios. Packet-routing unit tests alone do not satisfy this gate.

## Workstream 7 — Per-game compatibility profiles (V1-06)

Maintain a profile for every game SAPIE claims to support. Each profile records:

- Exact game title/build and executable identity.
- Client/server architecture and operating environment.
- Requested Steamworks interface versions.
- Verified features and test evidence for each.
- Authentication, stats, discovery, and networking results.
- Known limitations, unsupported methods, and reproduction steps.

Use verified, partial, unsupported, and untested states. Never promote a game to a compatibility claim based only on successful DLL loading or launcher startup.

## Proposed implementation and review sequence

1. Complete and review the source-backed compatibility inventory (PR #68).
2. Establish the ABI contract and explicit interface-version routing.
3. Add export, layout, architecture, and factory regression tests.
4. Fix and test callback/call-result lifecycles.
5. Complete ticket issuance/validation and identity semantics.
6. Implement server-backed stats persistence and achievement synchronization.
7. Implement SAPIE-backed Internet server discovery independently of LAN discovery.
8. Validate P2P with real game clients and document results.
9. Publish per-game compatibility profiles and release evidence.

Keep each workstream in reviewable changes with focused tests. Avoid combining broad runtime changes with documentation-only inventory changes.

## Steamworks compatibility release gates

These are the twelve release gates from the compatibility checklist. A gate is checked only when the complete criterion is verified with evidence; an open PR, partial implementation, or queued/running CI is not sufficient.

**Verified release gates: 2/12**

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
| Interface layouts | In progress (not verified) | PR #100 rejects `SteamMatchMaking001`, `SteamUtils001`, and `SteamInput007`; follow-up rejection removed five more unsupported routes: `SteamMatchMakingServers001`, `STEAMREMOTESTORAGE_INTERFACE_VERSION015`, `STEAMSCREENSHOTS_INTERFACE_VERSION001`, `STEAMVIDEO_INTERFACE_V007`, and the non-version UGC placeholder string `STEAMUGC_INTERFACE_VERSION`. These rejections remove unsupported aliases but do not prove remaining historical layouts. Source-level signature evidence exists for 40 selected interface versions via `client/harness/spec_abi_header_test.cpp` (spec-vs-SDK-header name/return/arg check; CTest/CI linux-x64; reports unverified slots when spec types are unknown). Runtime slot-count/non-null/slot-diff evidence exists for a small selected set via `client/harness/legacy_vtable_test.cpp`; selected call-through/default-path evidence exists via `client/harness/legacy_dispatch_test.cpp` and `client/harness/old_client_sim_test.cpp`. Verification-only audit `tools/check_abi_coverage.py` (runs in CTest as `sapie_abi_coverage_audit` when Python3 is present) reports 182 literal advertised versions in `client/dll/steam_client.cpp`: 179/182 have spec files, 165/182 have heuristic header matches, 27/182 are covered by spec_abi_header_test, 16/182 are mentioned by legacy_vtable_test, 162/182 are mentioned by legacy_dispatch/old_client_sim source (mention is not layout proof). Missing specs: `SteamGameServer006`, `SteamGameServer007`, `STEAMCONTROLLER_INTERFACE_VERSION_002`. Not verified: binary vtable layout/sizeof/offsetof/calling convention for every advertised version, architecture-specific artifact checks, inheritance adjustment, ABI-visible structures, enum values, and full historical layout proof. |
| Unknown-version rejection | Verified | Merged PR #103 head `4c5fe817` passed [ci #52067596930](https://github.com/2kfi/SAPIE/actions/runs/52067596930) and [ci_new #52067596968](https://github.com/2kfi/SAPIE/actions/runs/52067596968), all 24 jobs each. Null, empty, unknown, and malformed values are checked across all 27 public `ISteamClient` getter methods and the public SteamInternal creation/FindOrCreate boundaries. The merged B matrix contained 536 positive exact-routing assertions. This A follow-up removes two unverified entries from that positive set, leaving 532: 153 direct getter versions and those same 153 through the generic factory, 25 client-pipe generic-only routes, 23 SteamClient versions through each creation export, and 155 user FindOrCreate routes. GameServerItems001–004 remain excluded from client-pipe positives because they are server-pipe-only. This verifies route behavior, not historical ABI layout. |
| Exported symbols | Verified | Current PR #102 head `05fd0518` passed [ci_new #52063625477](https://github.com/2kfi/SAPIE/actions/runs/52063625477) and [ci #52063625521](https://github.com/2kfi/SAPIE/actions/runs/52063625521). All ten client architecture/era builds passed exact comparison against the 1,244-name manifest: zero missing and zero unexpected exports. This verifies exported names/architecture only, not interface vtable/method ABI. |
| Historical ABI tests | In progress (not verified) | Historical ABI regression tests exist but are partial. `client/harness/interface_version_test.cpp` covers version-string matching. `client/harness/spec_abi_header_test.cpp` covers source-level spec-vs-header signatures for 40 selected versions. `client/harness/legacy_vtable_test.cpp` covers runtime vtable slot-count/non-null and selected slot-diff checks (SteamNetworkingSockets010/013 vs 012, STEAMUGC 011/018/019/020/021 vs 017, SteamUser001/008, SteamRemotePlay002, SteamClient001/021, SteamFriends001/018). `client/harness/legacy_dispatch_test.cpp` and `client/harness/old_client_sim_test.cpp` cover selected historical call-through/arity/default paths. `tools/check_abi_coverage.py` records coverage gaps across 182 literal advertised versions and runs as `sapie_abi_coverage_audit` (CTest, Python3-guarded). Not verified: complete historical-version coverage, struct size/alignment/field offsets, calling conventions, architecture-specific binary/export checks, and full vtable dispatch proof for every advertised historical version. |
| Callback/call-result lifecycles | Not started | No complete lifecycle regression suite recorded. |
| Honest unsupported behavior | In progress | The inventory identifies stubs and misleading behavior, but a complete method-by-method correction and verification is outstanding. |
| Ticket issuance/validation (V1-07 gate) | In progress (not verified) | PRs [#73](https://github.com/2kfi/SAPIE/pull/73) / [#79](https://github.com/2kfi/SAPIE/pull/79) merged baseline parsing/identity checks. Branch `feat/v1-07-v1-08-gates` (uncommitted, pending review/CI) adds server-issued single-use ticket records (`auth_tickets`, SHA-256 hash only, no raw nonce), bounded `TicketRequest` issuance with explicit failure/0 on error, `TicketValidateRequest/Response` + `TicketCancel` (additive proto, regenerated Go pb), server-side consume-on-validate, app/identity binding, expiry/altered/replay/mismatch rejection, and admin verify kept issuance-only. Client SAPIE mode now waits for server issuance (bounded ~3s) and returns no usable success on failure; `BeginAuthSession`/`SendUserConnectAndAuthenticate` authorize only after server verdict; cancel sends server revocation; `UserHasLicenseForApp`/`RequestEncryptedAppTicket` are truthful (local SAPIE session only / explicit fail) instead of fabricated ownership/ticket success. Evidence: `go test ./internal/state/ ./internal/session/ ./internal/protocol/ -count=1` PASS (Windows); `go test ./internal/state -run 'TestValidateTicket|TestTicketStorage|TestSetStats|TestIssueTicket'` PASS; `go test ./internal/session -run TestTicketValidateAndStatsOverTCPWithRestart` PASS (TCP multi-client + restart). `tools/harness` (go run) shows PASS for ticket validated by second client, replay rejected, mismatched/tampered rejected without consuming original (then exits later on pre-existing unrelated `socket lobby snapshot: lobby not found`). Not verified: no local C++ build/runtime (CI needed for `sapie_auth_ticket_validation_test`/DLL), no reviewed merge, no evidence that every real game auth path behaves identically. |
| Go statistics persistence (V1-08 gate) | In progress (not verified) | PRs [#74](https://github.com/2kfi/SAPIE/pull/74) / [#75](https://github.com/2kfi/SAPIE/pull/75) / [#80](https://github.com/2kfi/SAPIE/pull/80) merged baseline persistence/upload/snapshot plumbing. Branch `feat/v1-07-v1-08-gates` closes a false-success gap: server `StatsSet` now validates (achievements-in-StatsSet rejected, nil/empty name/value limits, duplicate names, batch cap, atomic upsert) and returns `StatsSetResponse{ok,error}`; client emits `UserStatsStored_t` success/failure from server ack (legacy no-ack path defaults ok only when StatsGet arrives). StoreStats upload path reused (no duplicate). Evidence: state/session tests above PASS including restart persistence (`TestTicketValidateAndStatsOverTCPWithRestart`), invalid-batch rejection/no-corruption (`TestSetStatsRejectsDuplicateNames`, `TestSetStatsRejectsOversizedBatchAtomically`), and ticket/storage tests. Harness shows `PASS StatsSet ack honesty and cross-client persistence` (accepted write read by second client; duplicate-name batch rejected with reason; original value preserved). Not verified: full end-to-end client Steamworks `StoreStats`->`UserStatsStored_t` callback not runtime-proven locally (no C++ build), CI/review pending, no multi-app stress/load evidence. |
| SAPIE-backed Internet discovery | Not started | The Go server's game-server directory exists, but the client Internet browser is not yet wired to a SAPIE discovery API; implement and test it independently of LAN discovery. |
| Two real game clients | Not started | No reproducible two-client gameplay/networking test evidence recorded. |
| Per-game profiles | Not started | Profiles with exact builds, features, limitations, and test evidence remain to be produced. |

### V1-01A/B/C baseline gap analysis (2026-12-26)

Audit baseline: `dev-client` at `e2ba80120828fc549061c50e1c24ea1f922e5b9c`. PRs [#72](https://github.com/2kfi/SAPIE/pull/72), [#83](https://github.com/2kfi/SAPIE/pull/83), and [#96](https://github.com/2kfi/SAPIE/pull/96) are merged baseline work. Their implementation is reused; none is counted as proof that a release gate is complete.

#### V1-01A — advertised interface layouts

- `client/harness/spec_abi_header_test.cpp` compares selected SKYNET method specs with selected vendored SDK headers. The checked-in pair list is not exhaustive for the versions currently returned by the factories. The parser compares method names/order and a subset of signature text; unknown signature fields can be reported as unverified rather than making the gate fail.
- `client/harness/legacy_vtable_test.cpp` exercises selected adapters and a subset of runtime vtable slots. It does not establish all returned layouts, calling conventions, inheritance/pointer adjustment, ABI-visible structure size/alignment/offsets, or enum values.
- `GetISteamMatchmaking` previously accepted `SteamMatchMaking001` but returned an `ISteamMatchmaking002` pointer behind a TODO. There is no matching `isteammatchmaking001.h`; PR #100 rejects it. The same PR rejects `SteamUtils001` and `SteamInput007` because their historical declarations are absent and the only justification was matching initial slots.
- The A follow-up also rejects `SteamMatchMakingServers001` (no authoritative historical server-interface declaration is vendored), `STEAMREMOTESTORAGE_INTERFACE_VERSION015` (no v015 header), `STEAMSCREENSHOTS_INTERFACE_VERSION001` (no v001 header), and `STEAMVIDEO_INTERFACE_V007` (no v007 header). Each former route returned a newer interface pointer behind a slot-count or local-layout comment. It also rejects the bare `STEAMUGC_INTERFACE_VERSION` placeholder; the concrete numbered versions and the current v017 macro remain distinct.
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

This plan does not promise complete Steamworks SDK compatibility, Valve authentication/ownership equivalence, or complete networking compatibility from unit tests. DP/ID Tech master-server registration is out of scope; the Steam Master Server Updater interface may remain as an honest unsupported compatibility stub, but it must not implement an external master-server protocol. Any unsupported method must have a deliberate, documented behavior and must not report success unless the operation actually succeeded.
