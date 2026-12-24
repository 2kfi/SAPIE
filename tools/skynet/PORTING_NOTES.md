# SKYNET porting notes (SAPIE / Goldberg fork)

## What was vendored
- `tools/skynet/specs/` - 247 Steamworks interface vtable spec files copied from `Hackerprod/-SKYNET-Steam-Emulator` (`SKYNET.Hook/specs/`, snapshot commit `61fe7bd`, MIT license; see `tools/skynet/README.md`).
- `tools/skynet/gap-matrix.md` - name-presence gap matrix generated against `client/dll/`.

This is reference material for porting/auditing only; it is **not** a runtime sidecar DLL. Relevant coverage is ported into the shipped Goldberg-derived C++ DLL (`client/dll/`).

## Gap status (name-presence heuristic)
Source: `tools/skynet/gap-matrix.md` (heuristic: interface version string appears anywhere under `client/dll/`).

After this pass:
- Total specs: 247
- Present (name found): 247 (100%)
- Missing (name not found): 0

The final 14 were legacy-era (pre-2016) interfaces, which are in scope for
the legacy DLL. They are now implemented as safe-default stubs built from
the SKYNET spec slot lists and wired into dispatch:

- `STEAMGAMESERVERITEMS_INTERFACE_VERSION001`-`004`: new SDK headers
  `isteamgameserveritems001.h`-`004.h` + `Steam_GameServerItems` stub.
- `STEAMUSERITEMS_INTERFACE_VERSION001`-`004`: new SDK headers
  `isteamuseritems001.h`-`004.h` + `Steam_UserItems` stub.
- `SteamAppDisableUpdate001` (1 slot), `STEAMAPPTICKET_INTERFACE_VERSION001`
  (existing vendored SDK header, new stub class), `SteamGameStats001`
  (13 slots per spec, not 15), `SteamBilling002` (43 slots; spec signatures
  beyond return type/arity are unknown, so the stub follows per-slot returns
  with no-arg methods and is the lowest-confidence piece).
- `SteamGameCoordinator001`: explicit branch added alongside the existing
  macro match.
- `SteamNetworkingFakeUDPPort001`: explicit recognition branch; objects are
  created via `ISteamNetworkingSockets::CreateFakeUDPPort`, not
  `CreateInterface`, so the branch returns NULL with a debug note.

Behavioural caveats remain: stubs return safe defaults only, Billing ABI is
unverified beyond slot count, and nothing has been compiled in this pass.
Unknown versions of a *known* family also fall back to the latest
implementation, so behavioural coverage exceeds the string count.

The heuristic can undercount real coverage (version accepted via macro/fallback without the literal string) and can overcount safety (name present but behaviour incomplete). Use it as a porting checklist, not proof of ABI correctness.

## Strategy used
- **Fallback to latest in shipped DLL**: when a requested interface version is not implemented as a distinct layout, resolve to the closest compatible/latest implementation (existing Goldberg pattern), with a debug log.
- **Explicit version mappings**: version strings from SKYNET specs that were missing (e.g. `SteamFriends018`, `STEAMUGC_INTERFACE_VERSION018`-`021`, `STEAMREMOTEPLAY_INTERFACE_VERSION002`-`004`, `STEAMSCREENSHOTS_INTERFACE_VERSION001`, `SteamMatchMakingServers003`, `SteamNetworkingSockets010`/`013`, `SteamInput007`, `SteamController002`, `STEAMAPPS_INTERFACE_VERSION009`, `STEAMVIDEO_INTERFACE_V007`, old `SteamUser001`-`008`, `SteamUserStats012`/`013`, `SteamUtils001`/`011`, `SteamClient001`-`006`/`021`-`023`, `SteamGameServer001`-`003`, `SteamFriends001`/`002`) now map to the earliest inherited or latest existing type.
- **Flat API accessors**: matching `SteamAPI_Steam*_vNNN` accessors added in `client/dll/flat.cpp`, declared in a SAPIE block in `client/sdk_includes/steam_api_flat.h`.
- **Loader recognition**: `try_load_steam_interfaces` in `client/dll/dll.cpp` recognises Timeline, RemotePlay, Input and NetworkingSockets version lines.
- **Safe-default hardening**: null/out-of-range guards in `steam_ugc.h`, `steam_remote_storage.h`, `steam_user_stats.h` so games never read uninitialized buffers or crash on null names (SKYNET "neutral default, never crash" behaviour, ported).

## Landed in this pass
- `client/dll/steam_client.cpp`: fallback-to-latest for unknown versions of known families in `GetISteamGenericInterface` and per-family getters; explicit mappings listed above; `SteamUtils011`; Timeline branch returning the stub.
- `client/dll/dll.cpp`: `SteamClient020` recognition, explicit `SteamClient001`-`006` (to `ISteamClient007`) and `021`-`023` (to latest) in `create_client_interface`; old-interface loader strings for Timeline/RemotePlay/Input/NetworkingSockets (sockets matched before legacy networking).
- `client/dll/flat.cpp` + `client/sdk_includes/steam_api_flat.h`: 31 missing flat accessors (Apps009, UGC018-021, RemoteStorage015, RemotePlay002-004, Screenshots001, Input007, Controller002, Friends018, MatchMakingServers003, NetworkingSockets010/013, Timeline001-004) plus GameServer variants.
- `client/dll/steam_client_interface_getter.h/.cpp` (new): generic-interface fallback helper retrying with the latest version for known families; used by `flat.cpp`.
- `client/dll/steam_timeline.h` (new): minimal `Steam_Timeline` stub covering SteamTimeline method names from SKYNET specs v001-v004, **wired** into `Steam_Client` (`steam_client.h`/`.cpp`: member, new/delete, `GetISteamTimeline`, generic dispatch) and `dll.cpp` loader.
  - No `ISteamTimeline` SDK header is vendored under `client/sdk_includes/`, so the stub does not inherit an SDK interface and uses primitive types. Flat accessors forward-declare `ISteamTimeline` as opaque. A future SDK-backed port can replace the stub return type without changing dispatch.
- `client/dll/steam_ugc.h`, `steam_remote_storage.h`, `steam_user_stats.h`: defensive guards (see above), including a fixed stack-buffer over-read in `UpdateAvgRateStat`.
- Legacy-era stubs (follow-up commit): `steam_gameserveritems.h`, `steam_useritems.h`, `steam_appdisableupdate.h`, `steam_appticket_interface.h`, `steam_gamestats.h`, `steam_billing.h` (+ new minimal SDK headers in `sdk_includes/`), wired in `steam_client.cpp` dispatch (by version string in both eras), flat accessors in `flat.cpp`/`steam_api_flat.h`, and `old_*` loader lines in `dll.cpp`. `SAPIE_LEGACY_INTERFACES` is defined for legacy builds but currently unused in DLL code, so no era gating is applied; modern games never request these versions.

## Verification status
Per explicit user instruction for this pass: **no build/compile commands were run.** Verification is by source inspection and the string-presence gap matrix only. The DLL build matrix, ABI/layout checks and in-game smoke runs remain required before release (SAPIE release gates are tracked in `SAPIE-PLAN.md`).

## What's left
- Build and smoke-test (legacy + modern sample games) when compiling is allowed; fix any vtable/layout findings from the build. Highest risk: new legacy stub headers, Billing slot ABI, flat accessor/declaration pairing.
- Replace the opaque `ISteamTimeline` stub with an SDK-backed interface if/when vendored SDK headers add Timeline.
- Push the branch and open the PR against `dev-client` (see `PR_DESCRIPTION.md`); `gh` was not available in the working environment.
