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
