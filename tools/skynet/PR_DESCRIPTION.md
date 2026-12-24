# PR draft: Broaden general Steam API coverage in shipped DLL (SKYNET spec audit)

Target branch: `dev-client` (per CONTRIBUTING). Source branch: `feat/skynet-api-coverage-upstream`.

## Summary

Ports SKYNET Steam API spec coverage into SAPIE's shipped Goldberg-derived
DLL (`client/dll/`). No sidecar runtime, no SKYNET server/hook code is shipped.
SKYNET reference specs (247 interface versions, MIT) are vendored under
`tools/skynet/specs/` with attribution in `tools/skynet/README.md`, and used
as the oracle for missing interface versions.

Name-presence coverage against the 247 specs: 187/247 before, **247/247
(100%)** after (see `tools/skynet/gap-matrix.md`). The final 14 were
legacy-era (pre-2016) interfaces, now implemented as safe-default stubs from
the spec slot lists (GameServerItems/UserItems 001-004, AppDisableUpdate001,
AppTicket001, GameStats001, Billing002); `SteamBilling002` signatures beyond
return type/arity are unknown in the spec and its ABI is unverified, and
`SteamNetworkingFakeUDPPort001` is recognised but objects are created via
`CreateFakeUDPPort`. Details in `tools/skynet/PORTING_NOTES.md`.

## Changes

- `client/dll/steam_client.cpp`: unknown versions of known families now fall
  back to the latest implementation (with debug log) instead of returning
  NULL, in `GetISteamGenericInterface` and per-family getters. Explicit
  mappings added for SKYNET versions that were missing (Friends001/002/018,
  UGC018-021, RemotePlay002-004, Screenshots001, MatchMakingServers003,
  NetworkingSockets010/013, Input007, Controller002, Apps009, Video V007,
  old SteamUser001-008, UserStats012/013, Utils001/011, GameServer001-003).
  Timeline requests are recognized but return `NULL` until a verified SDK
  ABI is available; the previous non-virtual placeholder is not exposed.
- `client/dll/dll.cpp`: `SteamClient001`-`006` map to `ISteamClient007`,
  `SteamClient021`-`023` map to latest in `create_client_interface`;
  interface-file loader recognises Timeline/RemotePlay/Input/NetworkingSockets
  lines (sockets before legacy networking).
- `client/dll/flat.cpp` + `client/sdk_includes/steam_api_flat.h`: 31 missing
  flat accessors for the versions above (+ GameServer variants), declared in
  a SAPIE block in the flat header.
- `client/dll/steam_client_interface_getter.h/.cpp` (new): generic-interface
  fallback helper used by flat.cpp.
- `client/dll/steam_timeline.h` (new): reference-only Timeline placeholder
  (SKYNET v001-v004 method names). It is not exposed by `Steam_Client`;
  Timeline accessors return `NULL` until a verified SDK ABI is available.
- `client/dll/steam_ugc.h`, `steam_remote_storage.h`, `steam_user_stats.h`:
  defensive null/out-param guards (games must never read uninitialized
  buffers); fixes a stack-buffer over-read in `UpdateAvgRateStat`.
- `tools/skynet/`: vendored specs, MIT attribution, gap matrix, porting notes.

## Licence

SKYNET is MIT (see `tools/skynet/README.md` for provenance + full text).
SAPIE client remains LGPLv3 (Goldberg fork); notices preserved.

## Verification

The original source-porting pass was not compiled locally. CI run #771 is
building the updated client matrix. ABI/layout and in-game smoke checks
(legacy + modern) remain required per `SAPIE-PLAN.md` gates. No server/proto/schema changes.
