# PR draft: Broaden Steam API interface coverage using SKYNET specifications

Target branch: `dev-client`. Source branch: `feat/skynet-api-coverage-upstream`.

## Summary

This change ports selected Steamworks interface-version handling into SAPIE's shipped Goldberg-derived client DLL (`client/dll/`). It does not ship the SKYNET server, launcher, or hook runtime.

The 247 SKYNET reference specifications are vendored under `tools/skynet/specs/`. The gap matrix reports **247/247 names present**, but that is only a string-presence metric, not ABI or behavioral coverage. Several recognized versions intentionally return `NULL` because the local SDK declarations do not have matching vtable layouts. The verified/unsupported boundary is documented in `tools/skynet/PORTING_NOTES.md`.

## Changes

- Removed blanket latest-version fallback. Unknown interface versions now return `NULL`; generic-interface requests pass the exact requested version through without guessing a substitute.
- Recognize but reject incompatible layouts: `SteamClient001-006/021-023`, `SteamUser001/002/004-008`, `SteamGameServer001-003/006-007`, `SteamFriends001-002/018`, `SteamController002`, `SteamUserStats001/002/013`, `SteamUtils011`, `SteamMatchMakingServers003`, `SteamNetworkingSockets010/013`, `SteamApps009`, `SteamUGC011/018-021`, and `SteamRemotePlay002-004`.
- `SteamBilling002` is recognized but not exposed because the available spec does not provide complete callable method prototypes.
- Timeline requests remain recognized but return `NULL` until an authoritative SDK-backed `ISteamTimeline` ABI is available.
- Retain selected mappings whose slot sequence/prefix was compared against the local SDK declaration: `SteamUtils001/002`, `STEAMSCREENSHOTS_INTERFACE_VERSION001`, `STEAMVIDEO_INTERFACE_V007`, and `SteamInput007`.
- Add explicit per-version dispatch for `SteamGameServerItems001-004` and `SteamUserItems001-004`; unknown versions return `NULL`.
- Add selected flat accessor declarations/implementations and defensive null/out-parameter checks; fix the `UpdateAvgRateStat` stack-buffer over-read.
- Add SKYNET MIT attribution in root `NOTICE.md` and `tools/skynet/README.md`.

## Licensing

SKYNET-derived material is attributed under its MIT License. SAPIE's Goldberg-derived client remains under LGPLv3; the SKYNET notice does not relicense the rest of SAPIE.

## Verification

The earlier CI run #772 passed before this fail-closed follow-up. The current branch needs a fresh CI run. Build success alone does not establish Steamworks ABI compatibility; interface layout checks and legacy/modern in-game smoke tests remain required. No server, protobuf, or schema changes are intended.
Not compiled in this pass (explicit constraint). Verified by source
inspection and the gap matrix only. Before merge, CI must build the full
client matrix; ABI/layout and in-game smoke checks (legacy + modern) remain
required per `SAPIE-PLAN.md` gates. No server/proto/schema changes.

## ABI correctness follow-up

This follow-up replaces unsafe casts with ABI-correct adapter vtables for:
- SteamClient001-006, 021-023
- SteamUser001, SteamUser002, SteamUser004-SteamUser008
- SteamGameServer001-003

It also makes unsafe/unverified mappings safe:
- SteamFriends001-002 and SteamGameServer006-007 now return NULL (previously cast to incompatible layouts / missing spec).

Remaining requested interfaces are still name-recognized/fallback-stubbed but **not ABI-verified** in this pass (see PORTING_NOTES.md). SteamBilling002 signatures remain unknown beyond slot count. No build/tests were run in this environment.

## Final CI status (supersedes stale verification notes above)

- Commit `8ff13f8`, CI run 51799043246: **completed success**. All 10 client matrix jobs (Windows x86/x64, Linux x86/x64/ARM64; modern+legacy) passed `Configure and build`; linux-x64 modern+legacy also passed `Run native client tests` (ctest). Other targets skip native tests by workflow design (compile-only).
- Interfaces depending on vendored-SDK types that are not declared in this tree (SteamApps009, SteamRemotePlay003/004, SteamUser002/004/005/006/007, SteamUtils011, SteamMatchMakingServers003, SteamTimeline V001-V004, plus SteamGameServer006-007/SteamController002/SteamBilling002) return NULL. No types/signatures were fabricated.
- The spec ABI header test is currently disabled in CMake; no runtime dispatch or Win32 x86 calling-convention validation is claimed from this CI run.


## Update: ABI tests enabled and passing (linux-x64)

- `sapie_spec_abi_header_test` enabled in CMake `BUILD_TESTING`: passed on linux-x64 CI ctest (spec/header slot, signature, and arg checks; unknown-type slots reported unverified).
- Runtime dispatch evidence on linux-x64 ctest (6/6 passing): Tier A raw-vtable test, Tier B call-through test, and old-client simulation test (historical headers only, public API, incl. v013 4-arg `SendMessages` and v018 3-arg `SetItemTags`).
- Windows/Linux-x86/ARM64 client jobs are compile-only in CI (MinGW cross-builds in a Linux container cannot execute); Win32 runtime validation is not claimed.
- Final CI: run 51806767144 (`5dfa41f`) completed success.
