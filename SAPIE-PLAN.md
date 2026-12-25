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

## Workstream 4 — Dedicated-server registration (V1-04A)

Review and finish PR #69 as a separate master-server registration workstream.

- Validate the DP/ID Tech challenge-response and heartbeat behavior against the intended protocol.
- Verify registration, heartbeat cadence, shutdown/unregistration behavior, challenge handling, and server metadata.
- Confirm game identifiers and protocol numbers independently for each target title.
- Add protocol-level tests and a reproducible dedicated-server integration test.

Do not treat successful registration as proof that the client server browser is complete.

## Workstream 5 — Client server browser (V1-04B, high)

Implement ISteamMatchmakingServers independently of dedicated-server registration.

- Provide distinct Internet, LAN, Friends, Favorites, History, and Spectator query semantics where supported.
- Do not route every list method through the LAN implementation.
- Define refresh lifecycle, cancellation, result ordering, duplicate handling, and callback delivery.
- Implement server details and player-detail retrieval with explicit unsupported/error behavior where data is unavailable.
- Define the discovery provider/protocol and its relationship to the DPMS service; do not conflate it with lobby matchmaking or gameplay transport.

Acceptance criteria: tests demonstrate that each supported list source has its own semantics, refresh and cancellation behave correctly, and callbacks return valid result data. Internet discovery is verified against a running service.

## Workstream 6 — P2P networking validation (V1-05, high)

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
7. Finish dedicated-server registration (PR #69) independently.
8. Implement the client server browser independently of LAN discovery.
9. Validate P2P with real game clients and document results.
10. Publish per-game compatibility profiles and release evidence.

Keep each workstream in reviewable changes with focused tests. Avoid combining broad runtime changes with documentation-only inventory changes.

## Steamworks compatibility release gates

These are the twelve release gates from the compatibility checklist. A gate is checked only when the complete criterion is verified with evidence; an open PR, partial implementation, or queued/running CI is not sufficient.

**Verified release gates: 0/12**

- [ ] Every advertised interface version has a verified layout.
- [ ] Unknown interface versions are safely rejected.
- [ ] Exported DLL symbols are verified across supported architectures.
- [ ] ABI regression tests cover historical interface versions.
- [ ] Callback and call-result lifecycles pass regression tests.
- [ ] Unsupported methods do not falsely report success.
- [ ] SAPIE ticket issuance and validation work end to end.
- [ ] Statistics persist on the Go server.
- [ ] Dedicated server registration works against the intended master-server protocol.
- [ ] Internet discovery is independent of LAN discovery.
- [ ] Two real game clients successfully complete networking tests.
- [ ] Per-game profiles document verified functionality and limitations.

### Current evidence and partial progress

| Gate | Status | Evidence / remaining work |
|---|---|---|
| Interface layouts | In progress | PR [#72](https://github.com/2kfi/SAPIE/pull/72) adds stricter factory routing, but historical vtable layouts have not been fully verified. |
| Unknown-version rejection | In progress | PR #72 adds exact version checks and a matcher test. The latest CI run is still running; factory-level regression coverage and full audit remain outstanding. |
| Exported symbols | Not started | No architecture-by-architecture export-table verification recorded. |
| Historical ABI tests | Not started | Current tests cover version-string matching, not historical vtable dispatch, struct layout, or calling conventions. |
| Callback/call-result lifecycles | Not started | No complete lifecycle regression suite recorded. |
| Honest unsupported behavior | In progress | The inventory identifies stubs and misleading behavior, but a complete method-by-method correction and verification is outstanding. |
| Ticket issuance/validation (V1-07 gate) | In progress (not verified) | PRs [#73](https://github.com/2kfi/SAPIE/pull/73) / [#79](https://github.com/2kfi/SAPIE/pull/79) merged baseline parsing/identity checks. Branch `feat/v1-07-v1-08-gates` (uncommitted, pending review/CI) adds server-issued single-use ticket records (`auth_tickets`, SHA-256 hash only, no raw nonce), bounded `TicketRequest` issuance with explicit failure/0 on error, `TicketValidateRequest/Response` + `TicketCancel` (additive proto, regenerated Go pb), server-side consume-on-validate, app/identity binding, expiry/altered/replay/mismatch rejection, and admin verify kept issuance-only. Client SAPIE mode now waits for server issuance (bounded ~3s) and returns no usable success on failure; `BeginAuthSession`/`SendUserConnectAndAuthenticate` authorize only after server verdict; cancel sends server revocation; `UserHasLicenseForApp`/`RequestEncryptedAppTicket` are truthful (local SAPIE session only / explicit fail) instead of fabricated ownership/ticket success. Evidence: `go test ./internal/state/ ./internal/session/ ./internal/protocol/ -count=1` PASS (Windows); `go test ./internal/state -run 'TestValidateTicket|TestTicketStorage|TestSetStats|TestIssueTicket'` PASS; `go test ./internal/session -run TestTicketValidateAndStatsOverTCPWithRestart` PASS (TCP multi-client + restart). `tools/harness` (go run) shows PASS for ticket validated by second client, replay rejected, mismatched/tampered rejected without consuming original (then exits later on pre-existing unrelated `socket lobby snapshot: lobby not found`). Not verified: no local C++ build/runtime (CI needed for `sapie_auth_ticket_validation_test`/DLL), no reviewed merge, no evidence that every real game auth path behaves identically. |
| Go statistics persistence (V1-08 gate) | In progress (not verified) | PRs [#74](https://github.com/2kfi/SAPIE/pull/74) / [#75](https://github.com/2kfi/SAPIE/pull/75) / [#80](https://github.com/2kfi/SAPIE/pull/80) merged baseline persistence/upload/snapshot plumbing. Branch `feat/v1-07-v1-08-gates` closes a false-success gap: server `StatsSet` now validates (achievements-in-StatsSet rejected, nil/empty name/value limits, duplicate names, batch cap, atomic upsert) and returns `StatsSetResponse{ok,error}`; client emits `UserStatsStored_t` success/failure from server ack (legacy no-ack path defaults ok only when StatsGet arrives). StoreStats upload path reused (no duplicate). Evidence: state/session tests above PASS including restart persistence (`TestTicketValidateAndStatsOverTCPWithRestart`), invalid-batch rejection/no-corruption (`TestSetStatsRejectsDuplicateNames`, `TestSetStatsRejectsOversizedBatchAtomically`), and ticket/storage tests. Harness shows `PASS StatsSet ack honesty and cross-client persistence` (accepted write read by second client; duplicate-name batch rejected with reason; original value preserved). Not verified: full end-to-end client Steamworks `StoreStats`->`UserStatsStored_t` callback not runtime-proven locally (no C++ build), CI/review pending, no multi-app stress/load evidence. |
| Dedicated-server registration | Not verified | Protocol implementation and integration evidence against the intended master-server protocol remain outstanding. |
| Independent Internet discovery | Not started | Internet discovery still needs an implementation and tests independent of LAN discovery. |
| Two real game clients | Not started | No reproducible two-client gameplay/networking test evidence recorded. |
| Per-game profiles | Not started | Profiles with exact builds, features, limitations, and test evidence remain to be produced. |

### Active implementation PRs

- [PR #68 — Steamworks inventory and engineering plan](https://github.com/2kfi/SAPIE/pull/68): open, not merged.
- [PR #72 — Strict interface-version routing](https://github.com/2kfi/SAPIE/pull/72): merged (baseline; see gate row for remaining ABI evidence).
- [PR #73 — Authentication-ticket validation](https://github.com/2kfi/SAPIE/pull/73): merged baseline; V1-07 server-issuance/validation completion is implemented on `feat/v1-07-v1-08-gates` (pending review/CI).
- [PR #74 — Go statistics persistence](https://github.com/2kfi/SAPIE/pull/74): merged baseline.
- [PR #75 — Client statistics upload](https://github.com/2kfi/SAPIE/pull/75): merged baseline; V1-08 ack-honesty/validation completion is implemented on `feat/v1-07-v1-08-gates` (pending review/CI).
- [PR #79 — Ticket validation follow-up](https://github.com/2kfi/SAPIE/pull/79): merged baseline (reused).
- [PR #80 — Stats upload follow-up](https://github.com/2kfi/SAPIE/pull/80): merged baseline (reused).
- [PR #77 — Honest master-server updater results](https://github.com/2kfi/SAPIE/pull/77): open draft; changes unsupported packet/list operations to return failure rather than success.

Do not mark a gate complete until its acceptance criteria are met and the corresponding tests or reproducible integration evidence are available.

## Scope boundaries and non-goals

This plan does not promise complete Steamworks SDK compatibility, Valve authentication/ownership equivalence, a complete Internet server browser merely from merging PR #69, or complete networking compatibility from unit tests. Any unsupported method must have a deliberate, documented behavior and must not report success unless the operation actually succeeded.
