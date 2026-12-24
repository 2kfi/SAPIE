# SKYNET porting notes (SAPIE / Goldberg fork)

## Imported material and attribution

- `tools/skynet/specs/` contains 247 Steamworks interface-vtable specifications copied from `Hackerprod/-SKYNET-Steam-Emulator` (`SKYNET.Hook/specs/`, snapshot commit `61fe7bd`, MIT). See the root `NOTICE.md` and `tools/skynet/README.md` for attribution and the full license.
- `tools/skynet/gap-matrix.md` is a name-presence checklist generated against `client/dll/`.

The specs are reference material for porting and auditing. SAPIE does not ship the SKYNET server, launcher, or hook runtime.

## Coverage status: names are not ABI coverage

The gap matrix reports 247/247 spec names found in `client/dll/`. This is only a string-presence heuristic. Some recognized requests intentionally return `NULL` because SAPIE does not have an ABI-compatible interface definition. It must not be reported as 100% functional or ABI coverage.

Known interfaces deliberately unavailable pending ABI work:

- `SteamClient001`-`006`: the v001 layout starts with `CreateGlobalInstance`, not the v007 `CreateSteamPipe` slot sequence.
- `SteamClient021`-`023`: their slot sequence differs from the current SDK interface exposed by `Steam_Client`.
- `SteamUser001`, `002`, and `004`-`008`: historical layouts differ from the SDK v009+ interface; v001 starts with `Init`, while v009 starts with `GetHSteamUser`.
- `SteamGameServer001`-`003`: their method ordering differs from `ISteamGameServer004`.
- `SteamFriends001`-`002`: their method ordering differs from `ISteamFriends003`.
- `SteamBilling002`: the available spec gives slot names and return/arity metadata, but not complete verified prototypes. The interface is recognized but not exposed.
- `STEAMTIMELINE_INTERFACE_V001`-`V004`: no SDK-backed `ISteamTimeline` ABI is available; the getter returns `NULL`.
- `SteamNetworkingFakeUDPPort001`: this is an object created through `ISteamNetworkingSockets::CreateFakeUDPPort`, not a standalone `CreateInterface` result.

## Implementation policy

- **Fail closed on unknown versions.** Per-family getters return `NULL` for versions without an explicit mapping. Generic-interface accessors do not retry with a guessed latest version.
- **Do not alias incompatible historical layouts.** A recognized version string does not justify returning a pointer to a different interface's vtable. Add an exact interface declaration/implementation before enabling it.
- **Explicit mappings remain visible.** The port includes explicit dispatch for SDK interface versions and selected additional versions from the SKYNET specs. Each mapping still requires comparative slot-layout review; name recognition alone is not evidence of compatibility.
- **Legacy safe-default stubs:** `Steam_GameServerItems` and `Steam_UserItems` expose explicit v001-v004 layouts; `SteamAppDisableUpdate001`, `STEAMAPPTICKET_INTERFACE_VERSION001`, and `SteamGameStats001` have dedicated safe-default implementations.
- **Flat API accessors:** matching `SteamAPI_Steam*_vNNN` exports are declared in the SAPIE block in `client/sdk_includes/steam_api_flat.h` and implemented in `client/dll/flat.cpp`. Their returned interfaces follow the same ABI policy.
- **Loader recognition:** `try_load_steam_interfaces` in `client/dll/dll.cpp` recognizes Timeline, RemotePlay, Input, NetworkingSockets, GameServerItems, UserItems, AppDisableUpdate, AppTicket, GameStats, and Billing version strings.
- **Safe-default hardening:** null/out-of-range guards in `steam_ugc.h`, `steam_remote_storage.h`, and `steam_user_stats.h` prevent reads from uninitialized buffers; `UpdateAvgRateStat` also had a stack-buffer over-read fixed.

## Verification status

The previously passing CI run #772 predates the fail-closed ABI changes in this follow-up. A fresh CI run is required for the current head. Even a successful build does not prove ABI compatibility; vtable/layout checks and in-game smoke tests remain release gates in `SAPIE-PLAN.md`.

## Remaining work

- Add authoritative SDK-compatible declarations and implementations for the deliberately unavailable interfaces listed above, then validate their slot ordering on each supported ABI.
- Compare each explicit later-version mapping against its corresponding SKYNET spec and official SDK header before calling it ABI-verified.
- Run the full client matrix and legacy/modern in-game smoke tests after the current changes.
