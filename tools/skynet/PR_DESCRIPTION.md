# PR draft: Broaden Steam API interface coverage using SKYNET specifications

Target branch: `dev-client`. Source branch: `feat/skynet-api-coverage-upstream`.

## Summary

This change ports selected Steamworks interface-version handling into SAPIE's shipped Goldberg-derived client DLL (`client/dll/`). It does not ship the SKYNET server, launcher, or hook runtime.

The 247 SKYNET reference specifications are vendored under `tools/skynet/specs/`. The gap matrix reports **247/247 names present**, but this is a string-presence metric, not ABI or behavioral coverage. Several versions are deliberately recognized and rejected with `NULL` because the current SAPIE interfaces do not have matching historical vtable layouts. See `tools/skynet/PORTING_NOTES.md` for the current support boundary.

## Changes

- `client/dll/steam_client.cpp`: removed the blanket latest-version fallback. Unknown versions now return `NULL`; generic-interface requests no longer substitute another version. Historical layouts for `SteamUser001/002/004-008`, `SteamGameServer001-003`, and `SteamFriends001-002` are recognized but rejected until ABI-compatible implementations exist.
- `client/dll/dll.cpp`: `SteamClient001-006` and `SteamClient021-023` are recognized but return `NULL` because their vtable layouts do not match the interfaces exposed by this SDK build. Unknown `SteamClient` strings also fail closed.
- `SteamBilling002`: recognized but not exposed; the available spec does not provide complete callable method prototypes. This avoids relying on an unverified vtable/calling convention.
- `SteamGameServerItems001-004` and `SteamUserItems001-004`: explicit per-version dispatch to their matching interface layouts; unknown versions return `NULL`.
- Timeline requests remain recognized but return `NULL` until an authoritative SDK-backed `ISteamTimeline` ABI is available.
- `client/dll/flat.cpp` and `client/sdk_includes/steam_api_flat.h`: flat accessor declarations/implementations for selected additional interface versions.
- `client/dll/steam_client_interface_getter.h/.cpp`: generic-interface routing now passes the exact requested version through without guessing a replacement.
- `client/dll/steam_ugc.h`, `steam_remote_storage.h`, and `steam_user_stats.h`: defensive null/out-parameter checks and a fixed stack-buffer over-read in `UpdateAvgRateStat`.
- `tools/skynet/` and root `NOTICE.md`: vendored spec references, gap matrix, porting notes, and MIT attribution to Hackerprod's SKYNET project.

## Licensing

SKYNET-derived material is attributed under its MIT License in `NOTICE.md` and `tools/skynet/README.md`. SAPIE's Goldberg-derived client remains under LGPLv3; the SKYNET notice does not relicense the rest of SAPIE.

## Verification

The earlier CI run #772 passed before this fail-closed follow-up. The current branch needs a fresh CI run. Build success alone does not establish Steamworks ABI compatibility; interface layout checks and legacy/modern in-game smoke tests remain required. No server, protobuf, or schema changes are intended.
