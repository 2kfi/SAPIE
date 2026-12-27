# Steamworks API compatibility inventory

Status: **Phase A source inventory**. This is a source-backed snapshot, not a title-support claim.

Inventory baseline: `dev-client` at `e2ba80120828fc549061c50e1c24ea1f922e5b9c` (2026-12-26).

This document distinguishes an interface that is exposed from an operation that is actually implemented, server-backed, and verified in a game. No Call of Duty title is marked game-tested by this inventory.

## Evidence vocabulary

Use these labels consistently in follow-up work:

- **Implemented (local):** the method performs local emulation or reads local configuration/storage.
- **Implemented (SAPIE-backed):** the method sends/receives SAPIE protocol messages or uses SAPIE server state.
- **Partial:** a useful path exists, but documented operations, semantics, filtering, or failure handling are incomplete.
- **Stub / placeholder:** the method returns a fixed/default value, does nothing, or explicitly logs TODO.
- **Unknown:** source presence alone is insufficient to determine compatibility with a specific game's use.

These labels describe code paths, not Steam equivalence. A locally synthesized ticket is not a Steam-issued ticket, and a SAPIE database record is not a Valve entitlement.

## Interface construction and version routing

Audit baseline: `dev-client` at `e2ba80120828fc549061c50e1c24ea1f922e5b9c` (2026-12-26). PRs [#72](https://github.com/2kfi/SAPIE/pull/72) and [#83](https://github.com/2kfi/SAPIE/pull/83) are merged baseline work and are reused. The shared version matcher is exact and rejects null strings. Generic routing uses a family prefix only to select a factory; the selected factory still performs exact version matching.

The table is a source audit of **currently returned pointers**, not a statement that each layout is verified. “Current macro” is the exact interface-version macro value for the build; it is not a latest-version fallback. A version marked **unverified** is currently returned by code but must not be advertised as ABI-verified.

| Factory family | Currently returned versions / routes | ABI evidence and rejection notes |
| --- | --- | --- |
| `GetISteamUser` | `SteamUser001` adapter, `SteamUser008` adapter, `SteamUser009`–`SteamUser022`, current macro | `SteamUser002`, `004`–`007` explicitly return null; unmatched versions return null. Each returned version still needs a declaration/test link in the final layout matrix. |
| `GetISteamGameServer` | `SteamGameServer001`–`005`, `008`–`014`, current macro | `006` and `007` explicitly return null; unmatched versions return null. |
| `GetISteamFriends` | `SteamFriends001` and `002` adapters, `003`–`016`, `018` adapter, current macro | `017` has no successful route; unmatched versions return null. |
| `GetISteamUtils` | `SteamUtils002`–`009`, current macro | `SteamUtils001` and `SteamUtils011` return null. 001 is rejected because no authoritative historical 001 declaration is in the vendored Valve SDK include set; a first-slots-match comment is not ABI evidence. |
| `GetISteamMatchmaking` | `SteamMatchMaking002`–`008`, current macro | `SteamMatchMaking001` is rejected by V1-01A because no authoritative historical header establishes its 002 alias; a SKYNET spec alone does not establish the declaration. |
| `GetISteamMatchmakingServers` | `SteamMatchMakingServers001`, current macro | `003` explicitly returns null because the required historical response type is unavailable; unmatched versions return null. |
| `GetISteamUserStats` | `STEAMUSERSTATS_INTERFACE_VERSION001`–`013`, current macro | 001, 002, and 013 use legacy adapters; other explicit branches select versioned declarations. Complete per-version signature/structure proof remains outstanding. |
| `GetISteamGameServerStats` | Current macro only | Other versions return null. |
| `GetISteamApps` | `STEAMAPPS_INTERFACE_VERSION001`–`008`, current macro | `009` explicitly returns null; other unknown versions return null. |
| `GetISteamNetworking` | `SteamNetworking001`–`005`, current macro | This legacy API is distinct from NetworkingSockets. |
| `GetISteamRemoteStorage` | `STEAMREMOTESTORAGE_INTERFACE_VERSION001`–`015`, current macro | Exact branch mapping exists; historical method/structure proof is not yet complete. |
| `GetISteamScreenshots` | `STEAMSCREENSHOTS_INTERFACE_VERSION001`, current macro | Other versions return null. |
| `GetISteamHTTP` | `STEAMHTTP_INTERFACE_VERSION001`, `002`, current macro | Other versions return null. |
| `GetISteamUnifiedMessages` | Current macro only | Other versions return null. The deprecated generic getter follows the same exact check. |
| `GetISteamController` | Legacy `STEAMCONTROLLER_INTERFACE_VERSION` alias, `SteamController003`–`007`, current macro | `SteamController002` and `STEAMCONTROLLER_INTERFACE_VERSION_002` explicitly return null because slot order differs from the local v003 declaration. |
| `GetISteamUGC` | Legacy `STEAMUGC_INTERFACE_VERSION` alias, `STEAMUGC_INTERFACE_VERSION001`–`016`, `018`–`021`, current macro | 018+ use legacy adapters. There is no explicit successful 017 branch. Each historical declaration and adapter needs independent proof. |
| `GetISteamAppList`, `GetISteamMusic`, `GetISteamMusicRemote`, `GetISteamParentalSettings`, `GetISteamMasterServerUpdater` | Current macro only for each factory | Unknown versions return null. |
| `GetISteamHTMLSurface` | `STEAMHTMLSURFACE_INTERFACE_VERSION001`–`004`, current macro | Other versions return null. |
| `GetISteamInventory` | `STEAMINVENTORY_INTERFACE_V001`, `V002`, current macro | Other versions return null. |
| `GetISteamVideo` | `STEAMVIDEO_INTERFACE_V007`, current macro | Other versions return null. |
| `GetISteamGameSearch` | `SteamMatchGameSearch001` only | Other versions return null. |
| `GetISteamInput` | `SteamInput001`, `002`, `005`, `007`, current macro | **007 unverified:** source maps it to local `ISteamInput` v006 based on a slot-equivalence comment; a corresponding authoritative v007 header is absent from the vendored SDK include set. |
| `GetISteamParties` | `SteamParties002` only | Other versions return null. |
| `GetISteamRemotePlay` | `STEAMREMOTEPLAY_INTERFACE_VERSION002` adapter, current macro | `003` and `004` explicitly return null because required SDK types are missing. |
| Generic NetworkingSockets | `001`–`004`, `006`, `008`–`010`, `013`, current macro | 010 and 013 use dedicated legacy adapters; each exact branch is selected by the generic family router. |
| Generic serialized sockets | `002`–`005` | Other versions in this family return null. |
| Generic NetworkingUtils | `001`–`003`, current macro | Other versions in this family return null. |
| Generic NetworkingMessages | Current macro only | Other versions return null. |
| Other generic families | GameCoordinator `001`/current; GameServerItems `001`–`004`; UserItems `001`–`004`; AppDisableUpdate `001`; AppTicket current; GameStats `001`; SteamTV current | Billing and NetworkingFakeUDPPort names are recognized but return null. Timeline and ContentServer getters return null and are not supported routes. |

### ABI evidence status

- `client/harness/spec_abi_header_test.cpp` compares selected SKYNET method specs with vendored SDK headers. Its checked-in pair list is not exhaustive for the routes above. A spec file's presence is not proof: the method names, order, full signatures, and authoritative origin must be checked against the corresponding declaration.
- The current parser checks selected method ordering and a subset of return/argument types. It does not establish calling conventions, ABI-visible structure size/alignment/field offsets, enum values, multiple-inheritance pointer adjustments, or all adapter slot forwarding. Unknown/incomplete signature fields must be treated as unverified, not passed.
- `client/harness/legacy_vtable_test.cpp` and `legacy_dispatch_test.cpp` exercise selected historical interfaces and adapters; they do not cover every successfully returned version.
- Known layout gaps: `SteamMatchMaking001` is rejected by V1-01A; `SteamUtils001` and `SteamInput007` are now deliberately rejected alongside `SteamMatchMaking001`; none is counted as a supported return. The remaining successfully returned mappings are not collectively ABI-verified by this inventory update.
- There is no blanket latest-version fallback in the audited direct factories. Keep “recognized generic family,” “successfully returned interface,” and “ABI verified interface” as three separate states.

Source links at the audited baseline: [steam_client.cpp](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_client.cpp), [interface_version.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/interface_version.h), [spec_abi_header_test.cpp](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/harness/spec_abi_header_test.cpp), [legacy_vtable_test.cpp](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/harness/legacy_vtable_test.cpp).

### V1-01B — unknown-version and null-factory rejection

- PR #72's exact, case-sensitive matcher is reused. Generic factory routing uses family prefixes only to select a direct factory; the direct factory must still accept the complete exact version string.
- Draft PR [#103](https://github.com/2kfi/SAPIE/pull/103) guards null strings before parsing or diagnostic formatting in `create_client_interface`, `SteamInternal_CreateInterface`, both `SteamInternal_FindOrCreate*Interface` entry points, and `SteamGameServerInternal_CreateInterface`.
- PR #103's expanded native dispatch tests cover null and empty strings for all 27 public `ISteamClient` direct getter families, unknown/malformed values for every direct getter family, and null/empty/unknown/malformed version requests through the SteamInternal creation and FindOrCreate entry points.
- The current dispatch suite covers all 27 public `ISteamClient` direct getter methods for null/empty/unknown/malformed inputs, plus `SteamInternal_CreateInterface`, both FindOrCreate wrappers, and `SteamGameServerInternal_CreateInterface`. The protected deprecated unified-messages vtable slot is not callable through the public client pointer and is not counted as a public getter. The corrected test head `5d1c060` is awaiting both full CI workflows. Positive supported-version acceptance remains selective and is not covered by this rejection matrix.
- Gate 2 remains **in progress** until the expanded test head is exercised in CI and every supported/historical route is proven to return only its intended implementation.

## Compiled binary export contract

Gate 3 uses `client/steamworks-exports.json` as the frozen expected export set: **1,244 unique names** derived from the flat SteamAPI declarations, public/internal SteamAPI declarations, and exported client definitions. The sorted-name fingerprint is `fnv1a32:991beece`. The actual Windows x86 and x64 export name tables from release run [`51844685457`](https://github.com/2kfi/SAPIE/actions/runs/51844685457), across legacy and modern builds, match that set exactly.

The baseline Linux binaries exposed additional implementation/runtime symbols (9,783–15,784 unexpected names depending on architecture). V1-01C adds `client/steamworks-exports.map` to localize all symbols not in the manifest and `tools/verify_steamworks_exports.py` to inspect actual PE/ELF artifacts in each CI matrix leg. Each report records target, era, detected architecture, expected/actual counts, missing/unexpected names, and binary SHA-256.

**Gate 3 verified:** CI run [51920805480](https://github.com/2kfi/SAPIE/actions/runs/51920805480), code head `a3b9c882`, completed all ten architecture/era client jobs. Every verifier step passed with exact parity to the 1,244-name manifest: zero missing and zero unexpected exports. All ten artifacts with their `steamworks-export-report.json` reports were uploaded. A downloaded Linux x64 modern artifact was independently inspected; its report records `PASS`, ELF64 x86-64, 1,244 expected/actual exports, empty difference arrays, and binary SHA-256 `ba211121f219060db5b75b3f8e79c8f1ad82991e2f0348a61d10ada4037dc728`.

The check is intentionally exact: a required missing export or an unexpected dynamic export fails CI. This gate verifies export names and machine architecture only; it does not prove interface vtable layouts, method signatures/calling conventions, pointer adjustments, or semantic compatibility.

See [ABI export verification](ABI-EXPORT-VERIFICATION.md).

## Priority interface/method inventory

### ISteamUser: identity, tickets, and authentication

| Method / behavior | Current source behavior | Classification |
| --- | --- | --- |
| `BLoggedOn`, `GetSteamID` | Expose the client-side SAPIE identity/session state from the configured settings and login path. | Implemented (local/SAPIE session); exact game behavior still unknown. |
| `GetAuthSessionTicket` | SAPIE mode requests a server-issued ticket (`TicketRequest`/`TicketResponse`) and returns a SAPIE envelope carrying the 32-byte server ticket; issuance failure returns 0 / callback failure (no fabricated success). Local/non-SAPIE mode keeps legacy local envelope. | Implemented for SAPIE server-backed tickets (V1-07, not Steam-equivalent). |
| `BeginAuthSession`, `EndAuthSession`, `CancelAuthTicket` | SAPIE mode validates via server `TicketValidateRequest/Response` (single-use, server-consumed) and only then reports auth success; cancel also sends server `TicketCancel`. Local/non-SAPIE mode keeps legacy local validation. | Implemented for SAPIE server validation (V1-07). |
| `GetAuthTicketForWebApi` | Logs TODO and returns 0. | Stub. |
| `UserHasLicenseForApp` | SAPIE mode: truthful local-session policy only (authenticated local user + configured local app); no Steam ownership claim. Local/non-SAPIE mode keeps legacy emulator answer. | SAPIE-local policy (not ownership). |
| `RequestEncryptedAppTicket` | SAPIE mode returns explicit failure (cannot mint app-secret-encrypted ticket). Local/non-SAPIE mode keeps legacy synthetic behavior. | Unsupported/fail in SAPIE mode. |
| `GetEncryptedAppTicket` | Returns the previously synthesized local payload when one exists. | Local only; not publisher-validated. |
| `BIsBehindNAT` | Always returns false. | Placeholder. |
| `AdvertiseGame` | Empty implementation. | Stub. |

The Go service issues SAPIE tickets (`TicketRequest`/`TicketResponse`), stores only a SHA-256 ticket hash with SteamID/appid/number/expiry/consumed state, validates/consumes tickets server-side (`TicketValidateRequest/Response`), supports session-bound cancellation, and exposes a non-consuming admin issuance check. SAPIE-mode DLL auth paths use this server validation; local/non-SAPIE mode remains legacy/local only. SAPIE ticket issuance/validation is not proof of Steam ownership.

Sources: [steam_user.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_user.h), [PROTOCOL.md](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/docs/PROTOCOL.md), [session.go](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/server/internal/session/session.go).

### ISteamFriends: friends, presence, and invites

| Method / behavior | Current source behavior | Classification |
| --- | --- | --- |
| Friend list and persona state | Uses the local mirror populated by SAPIE friend/presence messages; app compatibility filters are applied. | Implemented (SAPIE-backed). |
| Persona name / rich presence | Local mutations trigger outgoing friend/presence updates. | Implemented (SAPIE-backed). |
| `InviteUserToGame` | Sends a `Friend_Messages{GAME_INVITE}` message to a friend; server routing checks friendship and blocks. | Implemented (SAPIE-backed). |
| Friend game/lobby data | Derived from stored presence and lobby state. | Partial; title-specific join-string behavior still needs game traces. |
| Avatar image data | Allocates blank RGBA buffers; source explicitly leaves real peer image data as TODO. | Stub/placeholder. |
| Clan and clan-chat methods | Multiple methods return zero/false; `JoinClanChatRoom` reports success without actually joining a room. | Stub/placeholder. |
| Recently played with / coplay | Count/time/game methods return zero or nil. | Stub. |

Do not treat a method's successful return as proof that the corresponding social service exists. In particular, clan chat and coplay are not supplied by the SAPIE friends/lobby protocol.

Source: [steam_friends.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_friends.h).

### ISteamMatchmaking: lobbies and invites

The client has a SAPIE-backed lobby implementation. It maintains a lobby mirror, sends lobby updates through the existing `Common_Message{Lobby}` and `Lobby_Messages` envelopes, and uses `LobbyListRequest`/`LobbyListResponse` for discovery. The Go service persists lobby state, filters list requests by app ID/member count/joinability/metadata, and routes membership events.

Current functional area:

- Create, join, leave, owner changes, metadata/member-data updates, and lobby membership callbacks have code paths.
- Lobby list discovery has a request ID and server-side filtering.
- Lobby/P2P routing is constrained by membership, friendship, and block state in the server router.

Known limits:

- This is SAPIE lobby behavior, not proof of compatibility with every Steam lobby callback ordering or edge case.
- Some filter comparison and lifetime behavior is marked TODO in the implementation.
- Callback sequencing, cancellation, timeout, ownership migration, and unusual concurrent lobby transitions still need deterministic tests.

Classification: **Implemented (SAPIE-backed), with semantic gaps to audit.**

Sources: [steam_matchmaking.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_matchmaking.h), [sapie.proto](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/proto/sapie.proto), [session.go](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/server/internal/session/session.go).

### ISteamMatchmakingServers: server discovery

The current server-list implementation is not a provider-neutral Internet directory:

- `RequestInternetServerList`, `RequestFriendsServerList`, `RequestFavoritesServerList`, `RequestHistoryServerList`, and `RequestSpectatorServerList` all delegate to `RequestLANServerList`.
- Those methods do not apply their supplied filters or select distinct Internet/friends/favorites/history sources.
- The request callback path filters the in-memory `gameservers` collection by app ID.
- Server ping is hard-coded to 10.
- `RefreshQuery` is empty, `IsRefreshing` always returns false, and `RefreshServer` is TODO.
- Player-detail completion is TODO. Rules and ping callbacks are only partially implemented against the collected server records.

The server session handler currently does not accept a dedicated `Common_Message_Gameserver` case; its handled variants are Friend, Lobby, LobbyMessages, FriendMessages, and NetworkingSockets. The router's broadcast recipient selection handles friends and lobbies, not a Gameserver directory. Consequently, the present code does not establish an Internet master-server registration/query path.

Classification: **Partial local/in-memory list behavior; Internet directory integration is not implemented by the audited path.**

Priority: keep LAN discovery separate from Internet directory providers. Add an adapter only after the exact title's query/heartbeat wire behavior and the provider contract are verified.

Source: [steam_matchmaking_servers.cpp](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_matchmaking_servers.cpp), [session.go](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/server/internal/session/session.go), [router.go](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/server/internal/router/router.go).

### ISteamMasterServerUpdater: DP master-server registration

This is a separate interface from `ISteamMatchmakingServers`. It is the game-server-facing contract used to register a running dedicated server with a DP/ID Tech master server through the game's UDP socket.

**Current SAPIE state:** `client/dll/steam_masterserver_updater.h` exposes the interface but is effectively a stub:

- `SetActive`, `SetHeartbeatInterval`, `SetBasicServerData`, `SetKeyValue`, `ClearAllKeyValues`, `NotifyShutdown`, and `ForceHeartbeat` do not retain or act on their arguments.
- `HandleIncomingPacket` returns true without parsing or validating the packet.
- `GetNextOutgoingPacket` always returns 0, so no heartbeat or challenge response is sent.
- `AddMasterServer` and `RemoveMasterServer` always return true but do not manage an endpoint; `GetNumMasterServers` and `GetMasterServerAddress` always return 0.

Classification: **Stub; dedicated-server registration with a DP master server is not implemented in SAPIE.**

#### What the two companion repositories establish

[2kfi/open-iw5](https://github.com/2kfi/open-iw5) contains a working reference implementation of the `ISteamMasterServerUpdater` socket-sharing contract and a small DP packet encoder/parser:

1. The game server sends an out-of-band `heartbeat` packet (four 0xFF bytes followed by the command).
2. The master responds to the registration source with `getinfo <challenge>`.
3. The updater replies with `infoResponse` and an info string containing at least `gamename`, `protocol`, `clients`, `bots`, `hostname`, and the returned `challenge`.
4. Heartbeats are repeated on a configurable interval (30 seconds by default in that reference).

The engine/game server owns the UDP socket in GameSocketShare mode. `HandleIncomingPacket` validates packets addressed to the updater, while `GetNextOutgoingPacket` hands the game the bytes and destination to send. This is not a separate SAPIE TCP/protobuf connection.

[2kfi/master-server](https://github.com/2kfi/master-server) implements the matching UDP master-side behavior:

- Receives `heartbeat`, records the source endpoint, and schedules a `getinfo` challenge.
- Validates the returned `infoResponse` challenge before marking the server registered.
- Serves `getservers <game> <protocol>` queries and emits compact address/port tuples, split into UDP-sized responses and terminated by `EOT`.
- Matches the requested game identifier and protocol exactly when producing the list.

#### Important boundary: server registration is not the browser API

The `open-iw5` repository's `ISteamMatchmakingServers` implementation is still stubbed: its Internet/LAN/Favorites/History/etc. methods return null/zero. MW3's observed engine-side discovery is instead redirected to a configured DP master endpoint by the separate `master_endpoint_override` mechanism. Its configuration guide explicitly distinguishes master discovery/registration from game traffic and from the Steam API replacement.

Therefore, the repositories provide two reusable *protocol references*, not an existing SAPIE browser integration:

- Port/independently implement the **server updater** contract in `Steam_Masterserver_Updater` to register dedicated servers with DPMS.
- Separately design the **Internet browser provider** for `Steam_Matchmaking_Servers`: issue `getservers`, parse the endpoint list, query server details as required by the target game, preserve Steam callback/lifetime semantics, and merge it with local/LAN results without conflating providers.
- Keep SAPIE's current lobby service and DPMS server directory separate. DPMS is not a SAPIE lobby backend and does not relay gameplay traffic.
- The current DPMS game-name map explicitly lists `IW4`, `IW5`, `IW6`, `IW7`, `S1`, and `T7`. Do not assume it already covers all four roadmap titles; missing game identifiers and each title's exact protocol number need their own evidence and tests.

The protocol references are [open-iw5 updater](https://github.com/2kfi/open-iw5/blob/master/src/steam/interfaces/master_server_updater.cpp), [open-iw5 protocol](https://github.com/2kfi/open-iw5/blob/master/src/steam/master_server_protocol.cpp), [DPMS registration handler](https://github.com/2kfi/master-server/blob/master/src/services/info_response_command.cpp), and [DPMS server-list handler](https://github.com/2kfi/master-server/blob/master/src/services/getservers_command.cpp).

### ISteamUserStats: stats and achievements

| Method / behavior | Current source behavior | Classification |
| --- | --- | --- |
| `RequestCurrentStats` | Sends `StatsGet` when SAPIE networking is active. | Implemented (SAPIE-backed). |
| `RequestUserStats` | Sends `StatsGet` for the requested SteamID. | Implemented (SAPIE-backed), callback/result mapping needs further verification. |
| `GetStat` / `SetStat` | Reads/writes local stats storage/cache. | Implemented (local cache). |
| `StoreStats` | Uploads configured/cached stats via `StatsSet`, then requests `StatsGet`; server returns `StatsSetResponse{ok,error}` and client emits `UserStatsStored_t` from server outcome (legacy no-ack path defaults to success only when StatsGet arrives). | Implemented for SAPIE stats write/readback (V1-08). |
| `SetAchievement` | Sends `AchievementUnlock` to SAPIE when networking is active. | Implemented (SAPIE-backed). |
| `GetAchievement` / unlock time | Reads the local mirror when SAPIE networking is active. | Implemented (SAPIE-backed read path). |
| `ResetAllStats` | Has a TODO; local achievement reset behavior is present, but server synchronization is not established. | Partial/local. |
| Remote `GetUserStat` | Current method writes zero for another user and returns true. | Placeholder semantics; remote stat values are not exposed through this method. |

The protocol handles `StatsSet` server-side: it validates authenticated caller/app scope, rejects achievement names and invalid/duplicate/oversized batches atomically, persists accepted values, and replies with `StatsSetResponse{ok,error}`. StatsGet remains the readback path.

Classification: **Partial; read/achievement paths exist, stat persistence from game clients does not.**

Sources: [steam_user_stats.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_user_stats.h), [sapie.proto](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/proto/sapie.proto), [session.go](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/server/internal/session/session.go).

### ISteamNetworking / ISteamNetworkingSockets

The current implementation has a working SAPIE peer-message transport path with direct-UDP probing and server relay fallback. The Go router only permits P2P delivery to friends or users sharing a lobby, checks blocks, stamps the authenticated source ID, and applies a per-sender relay rate limit. Endpoint reports/signals support peer address exchange.

This is not evidence of complete SteamNetworkingSockets compatibility. The source still marks several behaviors TODO, including IPv6-related behavior in legacy networking, timeout handling, socket metadata/lanes, and some connection/authentication methods. Direct UDP route selection and real-game behavior are not fully game-verified.

Classification: **Partial SAPIE-backed P2P transport; method-by-method Steam semantic coverage remains unknown.**

Sources: [steam_networking.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_networking.h), [steam_networking_sockets.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_networking_sockets.h), [router.go](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/server/internal/router/router.go).

### ISteamApps / ownership-facing behavior

The Apps interface is constructed and routed through the generic factory. Its methods largely read local settings, installed-game paths, language, DLC configuration, or emulated state. No server-side app entitlement model is present in the protocol contract: app ID is a label used for session/lobby/ticket/stat scoping, not an ownership proof. Any ownership-facing result must be classified as local emulation unless a separate, legitimate entitlement mechanism is designed and documented.

Classification: **Local/emulated; no Valve ownership validation.** A focused per-method audit is still required before claiming a particular Call of Duty build works.

Source: [steam_apps.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_apps.h), [PROTOCOL.md](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/docs/PROTOCOL.md).

### ISteamUtils: timing, metadata, images, and call results

The Utils implementation exposes useful local functionality but several values are fixed or synthetic:

| Method / behavior | Current source behavior | Classification |
| --- | --- | --- |
| `GetAppID` | Returns the locally configured app ID. | Implemented (local). |
| `GetImageSize` / `GetImageRGBA` | Reads images registered in the local settings image map. | Implemented (local); peer avatar content is currently blank. |
| `GetConnectedUniverse` | Always returns the public universe. | Fixed compatibility value. |
| `GetIPCountry` | Always returns `US`. | Placeholder. |
| `GetSecondsSinceComputerActive` | Returns app-active time plus a fixed 2000 seconds. | Placeholder. |
| `GetCurrentBatteryPower` | Always returns 255 (AC power). | Fixed compatibility value. |
| `GetCSERIPPort` | Always returns false. | Unsupported. |
| `IsAPICallCompleted` | Treats a special call handle as completed/failed; otherwise reports complete when a callback result exists. | Partial; not a complete asynchronous Steam call lifecycle. |
| `GetAPICallFailureReason` | Always returns no failure. | Placeholder. |
| `GetIPCCallCount` | Increments by 123 per call. | Placeholder/debug behavior. |
| `SetWarningMessageHook` | Empty implementation. | Stub. |

The central `Steam_Client::RunCallbacks` path drives network polling and the client/server callback queues, but the Utils call-result helpers' immediate-completion behavior means asynchronous semantics need a separate audit. Do not mark a method compatible merely because a callback result can be retrieved.

Sources: [steam_utils.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_utils.h), [steam_client.cpp](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_client.cpp).

## Current Go game-protocol dispatch

After the first login frame, the Go session loop explicitly handles:

| Frame | Server behavior |
| --- | --- |
| `Ping` | Replies with `Pong`. |
| `EndpointReport` | Stores sanitized reported endpoints. |
| `EndpointSignal` | Ignored from clients; signaling is server-authored. |
| `LobbyListRequest` | Searches persisted lobbies and returns a response plus lobby snapshots. |
| `Steam` (`Common_Message`) | Handles Friend, Lobby, LobbyMessages, FriendMessages, NetworkingSockets; routes authorized messages. |
| `TicketRequest` | Issues a SAPIE ticket and replies with `TicketResponse`. |
| `StatsGet` | Returns app-filtered stats and achievements, respecting hidden-achievement privacy. |
| `ContentServerRequest` | Returns a neutral `ok` acknowledgement; no content is served. |
| `AchievementUnlock` | Persists an unlock and pushes visible unlocks to friends/lobby members. |
| Other payloads | Logged and ignored. |

There is no protocol hello/version negotiation before login. The first frame must be `LoginRequest`; unsupported first payloads close the connection. Framing is a four-byte big-endian length prefix followed by a protobuf `sapie.Frame`, capped at 1 MiB.

Sources: [session.go](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/server/internal/session/session.go), [frame.go](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/server/internal/protocol/frame.go).

## Per-title evidence status

For the four initial targets, this pass found no checked-in title profile or reproducible game-test record that would justify a Steamworks capability claim.

| Title | App/build profile | Interface trace | Real-game validation |
| --- | --- | --- | --- |
| Call of Duty 4: Modern Warfare | Unknown | Unknown | Not tested |
| Call of Duty: World at War | Unknown | Unknown | Not tested |
| Call of Duty: Modern Warfare 2 (2009) | Unknown | Unknown | Not tested |
| Call of Duty: Modern Warfare 3 (2011) | Unknown | Unknown | Not tested |

Do not populate a profile from assumptions about neighboring titles. Record exact executable hashes/build identifiers, requested interface strings, method calls, callback sequence, OS, architecture, and test result for each title/build.

## Prioritized implementation gaps

1. **DP master-server updater:** implement the `ISteamMasterServerUpdater` heartbeat/challenge/info-response contract against a configured DPMS endpoint, with packet validation, multiple-master handling, retry timing, shutdown behavior, and socket-sharing tests.
2. **Server-browser provider boundary:** keep SAPIE LAN/lobby discovery separate from DPMS Internet discovery; implement `getservers` parsing, details queries, filters, cancellation, refresh, and callback completion behind a provider adapter.
3. **Stats write semantics:** define typed stat values, validation, persistence, conflict behavior, and StoreStats callback results; then wire `StatsSet` end-to-end with backward-compatible tests.
4. **Ticket semantics:** distinguish SAPIE-issued tickets from local compatibility tickets; define audience, expiry, replay/consumption, app scoping, and server validation before using them for authentication. Do not imply Steam ownership.
5. **Interface ABI contract:** record the exact SDK interface layouts and validate every explicit historical cast; fail clearly for unsupported interface versions rather than silently assuming the current vtable is safe.
6. **Callback harness:** test callback ordering, call-result correlation, callback pump requirements, cancellation, timeout, and teardown for the audited high-priority interfaces.
7. **Friends/lobby method gaps and title evidence:** replace stubs only when a target game demonstrably uses them; capture each title/build separately before setting any capability to protocol-tested or game-tested.

## Safe implementation order

- Complete the interface/method matrix from SDK declarations and implementation bodies.
- Add focused unit tests around current behavior before changing it.
- Implement server-directory and stats-write foundations as separate changes.
- Add protocol negotiation only after an additive schema and legacy-client migration plan are reviewed.
- Validate CoD4, WaW, MW2, and MW3 independently; keep Demonware-dependent work on a separate track.

This inventory is intentionally conservative. The next change should improve one well-defined compatibility capability with tests, not turn this roadmap into an unbounded rewrite.
