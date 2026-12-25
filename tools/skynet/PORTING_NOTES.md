# SKYNET porting notes (SAPIE / Goldberg fork)

## Imported material and attribution

- `tools/skynet/specs/` contains 247 Steamworks interface-vtable specifications copied from `Hackerprod/-SKYNET-Steam-Emulator` (`SKYNET.Hook/specs/`, snapshot commit `61fe7bd`, MIT). See root `NOTICE.md` and `tools/skynet/README.md` for the upstream attribution and full license.
- `tools/skynet/gap-matrix.md` is a name-presence checklist generated against `client/dll/`.

The specs are reference material for porting and auditing. SAPIE does not ship the SKYNET server, launcher, or hook runtime.

## Coverage status: names are not ABI coverage

The gap matrix reports 247/247 spec names found in `client/dll/`. This is only a string-presence heuristic. Several recognized requests intentionally return `NULL` because SAPIE does not have an ABI-compatible interface definition. It must not be described as 100% functional or ABI coverage.

Known interfaces deliberately unavailable pending ABI work:

| Interface versions | Reason |
|---|---|
| `SteamClient001-006`, `SteamClient021-023` | Historical/future layouts do not match the client vtables exposed by this SDK build. `SteamClient001` starts with `CreateGlobalInstance`, not `CreateSteamPipe`. |
| `SteamUser001/002/004-008` | Historical layouts differ from `ISteamUser009` and later; v001 starts with `Init`, while v009 starts with `GetHSteamUser`. |
| `SteamGameServer001-003`, `SteamGameServer006-007` | v001-v003 differ from `ISteamGameServer004`; v006-v007 have no matching local SDK declaration or verified slot spec. |
| `SteamFriends001-002`, `SteamFriends018` | v001-v002 reorder methods relative to v003; v018 does not match the local v017 SDK layout. |
| `SteamController002` / `STEAMCONTROLLER_INTERFACE_VERSION_002` | v002 has `TriggerHapticPulse` at slot 4; local v003 has `ShowBindingPanel` at that slot. |
| `SteamUserStats001/002`, `SteamUserStats013` | v001-v002 expose legacy per-game statistics and do not match v003; v013 starts with `GetStatFloat`, unlike local v012's `RequestCurrentStats`. |
| `SteamUtils011` | The spec has additional slots beyond the local v010 implementation. |
| `SteamMatchMakingServers003` | Slot 16 adds `ServerFriends`, which the local interface does not implement. |
| `SteamNetworkingSockets010/013` | Their method ordering/signatures differ from the local v012 interface. |
| `STEAMAPPS_INTERFACE_VERSION009` | Includes methods beyond the local v008 interface. |
| `STEAMUGC_INTERFACE_VERSION011` | Slot ordering differs from local v012. |
| `STEAMUGC_INTERFACE_VERSION018-021` | These layouts reorder overloads/add methods relative to local v017; v018 already reverses the first two `CreateQueryAllUGCRequest` slots. |
| `STEAMREMOTEPLAY_INTERFACE_VERSION002-004` | These versions insert/reorder methods relative to local v001. |
| `SteamBilling002` | The spec does not provide complete callable prototypes; return type/arity metadata alone is insufficient to establish the ABI. |
| `STEAMTIMELINE_INTERFACE_V001-V004` | No SDK-backed `ISteamTimeline` ABI is available; the getter returns `NULL`. |

## Mappings retained after slot-layout checks

These additional names are only mapped where the available spec and local declaration support the same callable prefix/layout:

- `SteamUtils001/002` use the local v002 interface as a prefix-compatible implementation; the older specs use only the matching initial slots.
- `STEAMSCREENSHOTS_INTERFACE_VERSION001` uses the local v003 interface because the six v001 methods match the beginning of the v003 vtable.
- `STEAMVIDEO_INTERFACE_V007` has the same four-method slot layout as the local video interface.
- `SteamInput007` has the same 48-method slot sequence/signatures as the local input interface.
- Older and current versions with dedicated local interface declarations continue to use their exact declared interface type.

These checks cover vtable ordering and the available signature metadata; they do not prove semantic correctness or complete runtime behavior.

## Implementation policy

- **Fail closed on unknown versions.** Per-family getters return `NULL` for versions without an explicit, verified mapping. Generic-interface accessors do not retry with a guessed latest version.
- **Do not alias incompatible historical layouts.** A recognized version string does not justify returning a pointer to a different interface's vtable. Add an exact interface declaration/implementation before enabling it.
- **Keep recognition separate from availability.** A recognized-but-unavailable version is logged and returns `NULL`; this preserves diagnostics without exposing a mismatched vtable.
- **Legacy safe-default stubs:** `Steam_GameServerItems` and `Steam_UserItems` expose explicit v001-v004 layouts; `SteamAppDisableUpdate001`, `STEAMAPPTICKET_INTERFACE_VERSION001`, and `SteamGameStats001` have dedicated safe-default implementations.
- **Flat API accessors:** matching `SteamAPI_Steam*_vNNN` exports are declared in the SAPIE block in `client/sdk_includes/steam_api_flat.h` and implemented in `client/dll/flat.cpp`. Their returned interfaces follow the same ABI policy.
- **Loader recognition:** `try_load_steam_interfaces` in `client/dll/dll.cpp` recognizes Timeline/RemotePlay/Input/NetworkingSockets and selected legacy interface version strings. Recognition does not guarantee that a getter returns an interface.
- **Safe-default hardening:** null/out-parameter guards in `steam_ugc.h`, `steam_remote_storage.h`, and `steam_user_stats.h` prevent reads from uninitialized buffers; `UpdateAvgRateStat` also had a stack-buffer over-read fixed.

## Verification status

The previously passing CI run #772 predates the fail-closed ABI changes in this follow-up. A fresh CI run is required for the current head. Even a successful build does not prove ABI compatibility; vtable/layout checks and in-game smoke tests remain release gates in `SAPIE-PLAN.md`.

## Remaining work

- Add exact SDK-compatible declarations and implementations for the deliberately unavailable interfaces listed above, then validate their slot ordering on each supported ABI.
- Continue checking every explicit version mapping against its spec/header pair, including argument types and return types, before calling it ABI-verified.
- Run the full client matrix and legacy/modern in-game smoke tests after the current changes.
## What's left
- Build and smoke-test (legacy + modern sample games) when compiling is allowed; fix any vtable/layout findings from the build. Highest risk: new legacy stub headers, Billing slot ABI, flat accessor/declaration pairing.
- Replace the opaque `ISteamTimeline` stub with an SDK-backed interface if/when vendored SDK headers add Timeline.
- Push the branch and open the PR against `dev-client` (see `PR_DESCRIPTION.md`); `gh` was not available in the working environment.

## ABI-correctness pass (this follow-up)

This pass addresses the unsafe "cast to wrong interface version" pattern identified in review.

### Implemented as ABI-correct adapters (vtable order from 	ools/skynet/specs/)
- SteamClient001-006, 021-023: dedicated adapter classes (steam_client_legacy.h/.cpp) with one vtable per version, wired in dll.cpp create_client_interface. Old 001-004 map to the modern pipe/user model; 005/006 delegate pipe-based calls; 021-023 delegate modern calls but expose the exact historical vtable (021 drops UnifiedMessages/AppList vs 020, 022 also drops GameSearch, 023 also drops MusicRemote).
- SteamUser001, 002, 004-008: generated ABI-correct adapters (steam_user_legacy.h/.cpp) wired in Steam_Client::GetISteamUser. Methods return safe defaults; key methods (BLoggedOn, GetSteamID, GetHSteamUser, BConnected, LogOff/LogOn where signature matches, TerminateGameConnection, TrackAppUsageEvent, RefreshSteam2Login, GetUserDataFolder) delegate to Steam_User.
- SteamGameServer001-003: generated ABI-correct adapters (steam_gameserver_legacy.h/.cpp) wired in Steam_Client::GetISteamGameServer. Safe defaults; key status/logon methods delegate where signatures match.

### Explicitly NOT ABI-claimed (returned NULL / name-recognized only)
- SteamGameServer006-007: no authoritative spec file present in 	ools/skynet/specs/ (only 001-005,008-015 exist). Previous cast to ISteamGameServer008 was ABI-unsafe; now returns NULL until an authoritative vtable can be verified.
- SteamFriends001-002: spec exists but no ABI adapter implemented; previous cast to ISteamFriends003 was ABI-unsafe. Now returns NULL.
- SteamFriends018, SteamUserStats001-002/013 (spec names STEAMUSERSTATS_INTERFACE_VERSION001/002/013), SteamUtils011, SteamMatchMakingServers003, SteamNetworkingSockets010/013, SteamApps009, SteamUGC011/018-021, SteamRemotePlay002-004, SteamController002, SteamBilling002, SteamTimeline V001-V004: still present by name recognition/fallback/stub in the codebase, but **not ABI-verified** by this pass. They must not be described as ABI-compatible until their vtable layouts are checked against authoritative headers and dispatch/arg/return behavior is tested.
- SteamBilling002: spec slot list exists but method signatures/arg types are unknown (_unknown_fn_*), so ABI cannot be asserted; existing stub remains lowest-confidence.

### Verification
No build/compile/tests were executed in this environment (no MSVC build toolchain invoked). Changes were validated by source inspection and spec cross-checks only. Required before claiming support: Windows x86/x64 and Linux x86/x64 builds, ABI layout/vtable-order tests for each implemented version, dispatch/arg/return tests, and regression of existing interfaces.

### Follow-up 2 (continued)

Additional spec-derived ABI-layout adapters (vtable order from skynet specs, safe-default bodies; wired into dispatch):
- `SteamUserStats001/002/013` (`STEAMUSERSTATS_INTERFACE_VERSION001/002/013`) via `steam_userstats_legacy.*`
- `SteamUtils011` via `steam_utils_legacy.*`
- `SteamMatchMakingServers003` via `steam_matchmaking_servers_legacy.*`
- `SteamApps009` spec/header exists, but runtime adapter/dispatch remains NULL because vendored SDK lacks authoritative `EGamePerformanceSetting` type declaration (cannot fabricate).
- `SteamRemotePlay002/003/004` via `steam_remoteplay_legacy.*`
- `SteamTimeline V001-V004` (`STEAMTIMELINE_INTERFACE_V001..V004`): spec-derived SDK header declarations exist, but runtime adapter/dispatch remains NULL because required timeline ABI types/enums are not present in the vendored SDK (cannot fabricate).
- `SteamNetworkingSockets010` via `steam_networkingsockets_legacy.*` (`013` mapped to identical `012`/latest)
- `SteamUGC011/019/020/021` via `steam_ugc_legacy.*` (`018` mapped to identical `017`/latest)

Still blocked (authoritative signatures/spec unavailable; left NULL, not fabricated):
- `SteamGameServer006-007`: no spec files in `tools/skynet/specs/`.
- `SteamController002`: existing header/spec contains `unknown_ret` / unnamed params.
- `SteamBilling002`: spec method names/signatures are unknown (`_unknown_fn_*`).


### Final status (supersedes stale Follow-up 2 lines above)

- Compile failures from missing vendored-SDK type declarations were fixed by removing runtime adapters (dispatch now returns NULL with an explicit debug reason) for: `SteamApps009` (`EGamePerformanceSetting`), `SteamRemotePlay003/004` (`RemotePlayInput_t`/`RemotePlayCursorID_t`), `SteamUser002/004/005/006/007` (`ELogonState`/`ERegistrySubTree`), `SteamUtils011` (`ESteamHardwareType`/`ESteamHardwareDefaultConfig`), and `SteamMatchMakingServers003` (`ISteamMatchmakingServerFriendsResponse`). No types were invented. `SteamUser001`/`SteamUser008` and `SteamRemotePlay002` adapters remain wired.
- `SteamNetworkingSockets013` is NOT aliased to 012 and `STEAMUGC018` is NOT aliased to 017 (specs differ); both use ABI-layout adapters.
- CI run 51799043246 for commit 8ff13f8: completed **success** ? all client matrix jobs (Windows/Linux x86/x64/ARM64, modern+legacy) passed `Configure and build`; native client tests ran and passed only on linux-x64 (modern+legacy), skipped elsewhere by workflow design.
- `sapie_spec_abi_header_test` source is present but currently disabled in CMake, so it is not part of the passing ctest evidence above. No runtime adapter dispatch or Win32 x86 calling-convention validation is claimed.


### Update: spec test enabled, Tier A/B + old-client sim added

Supersedes the ?spec test disabled? note above:
- `sapie_spec_abi_header_test` is now enabled in `client/CMakeLists.txt` (`BUILD_TESTING`; CI Release builds run it, `-DBUILD_TESTING=OFF` packaging excludes it, nothing test-related is installed). It **passed** on linux-x64 CI ctest.
- Added runtime tests (all passed on linux-x64 ctest, 6/6 in run for `0e7774b` era log): `sapie_legacy_vtable_test` (Tier A raw-vtable slot presence + discriminating slots 12/48), `sapie_legacy_dispatch_test` (Tier B call-through with adapter safe-default/delegated assertions), and `sapie_old_client_sim_test` (historical-headers-only old-game simulation via public API).
- Windows client jobs are MinGW cross-builds inside a Linux container; their executables cannot run there (`exec format error`), so Windows targets are compile-tested only. Win32 runtime/calling-convention validation is not claimed.
- Final CI for this state: run 51806767144 (`5dfa41f`) completed success (all client matrix builds; native ctest on linux-x64 modern+legacy).
