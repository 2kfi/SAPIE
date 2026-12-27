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

Audit baseline: `dev-client` at `e2ba80120828fc549061c50e1c24ea1f922e5b9c` (2026-12-26). PRs [#72](https://github.com/2kfi/SAPIE/pull/72) and [#83](https://github.com/2kfi/SAPIE/pull/83) are merged baseline work and are reused. The shared version matcher is exact and rejects null strings. Generic routing uses a family prefix only to select a factory; the selected factory still performs exact version matching. V1-01B additionally guards null version strings at the public SteamInternal factory boundaries before diagnostic formatting and routing.

The table is a source audit of **currently returned pointers**, not a statement that each layout is verified. “Current macro” is the exact interface-version macro value for the build; it is not a latest-version fallback. A version marked **unverified** is currently returned by code but must not be advertised as ABI-verified.

| Factory family | Currently returned versions / routes | ABI evidence and rejection notes |
| --- | --- | --- |
| `GetISteamUser` | `SteamUser001` adapter, `SteamUser008` adapter, `SteamUser009`–`SteamUser022`, current macro | `SteamUser002`, `004`–`007` explicitly return null; unmatched versions return null. Each returned version still needs a declaration/test link in the final layout matrix. |
| `GetISteamGameServer` | `SteamGameServer001`–`004`, `012`–`013`, current macro | `005`, `008`–`011`, and `014` are explicitly rejected because their SKYNET spec/header method counts differ (15/14, 17/15, 19/17, 23/21, 44/43, and 44/46 respectively). `006` and `007` also explicitly return null; unmatched versions return null. |
| `GetISteamFriends` | `SteamFriends001` and `002` adapters, `003`–`016`, `018` adapter, current macro | `017` has no successful route; unmatched versions return null. |
| `GetISteamUtils` | `SteamUtils004`, `SteamUtils008`, `SteamUtils009` | `001` and `011` return null (no verified 001 declaration; 011 lacks required SDK types). `002` (11/14), `003` (17/18), `005` (23/27), `006` (25/29), `007` (27/26), and current macro v010 (39/38) are explicitly rejected because SKYNET spec and SDK header method counts differ. |
| `GetISteamMatchmaking` | `SteamMatchMaking002`–`008`, current macro | `SteamMatchMaking001` is rejected by V1-01A because no authoritative historical header establishes its 002 alias; a SKYNET spec alone does not establish the declaration. |
| `GetISteamMatchmakingServers` | Current macro (`SteamMatchMakingServers002`) | `SteamMatchMakingServers001` is rejected by the A follow-up because no authoritative historical declaration is vendored; `003` also explicitly returns null because required response types are unavailable. |
| `GetISteamUserStats` | `STEAMUSERSTATS_INTERFACE_VERSION013` only | v001–012 are rejected because their SKYNET specs reverse the SDK overload order for `GetStat` and `SetStat` (float/int). v001–011 use versioned headers whose declared overload order differs; v012 maps to the shared SDK header whose flattened overload order also differs. The current interface macro resolves to v012 and is rejected. v013 has distinct `GetStatFloat`/`GetStatInt32` and `SetStatFloat`/`SetStatInt32` methods matching its exact header and spec. Full per-version structure/runtime proof remains outstanding. |
| `GetISteamGameServerStats` | None | `SteamGameServerStats001` is explicitly rejected because the SKYNET spec reverses float/int overload slots for both `GetUserStat` and `SetUserStat` relative to `isteamgameserverstats.h`. |
| `GetISteamApps` | `STEAMAPPS_INTERFACE_VERSION001`, `003` | `002` is explicitly rejected: its SKYNET spec declares 8 virtual methods, while vendored `isteamapps002.h` declares 7. `004` is also explicitly rejected: its spec declares 14 virtual methods but `isteamapps004.h` declares 15, including `RegisterActivationCode`. `005`–`008` are also rejected: v005 is 20 spec methods vs 21 header methods; v006 has a slot-22 signature/name mismatch (`GetDlcDownloadProgress` vs `RegisterActivationCode`); v007 is 25 spec vs 24 header methods; v008 is 33 spec vs 30 shared-header methods. The current macro resolves to v008 and is rejected as well. `009` also explicitly returns null. |
| `GetISteamNetworking` | `SteamNetworking001`–`005`, current macro | This legacy API is distinct from NetworkingSockets. |
| `GetISteamRemoteStorage` | `STEAMREMOTESTORAGE_INTERFACE_VERSION001`–`014`, current macro (`016`) | `015` is rejected by the A follow-up: no matching v015 header is vendored; the former route returned a v016 pointer. Historical method/structure proof for remaining accepted versions is still incomplete. |
| `GetISteamScreenshots` | Current macro (`STEAMSCREENSHOTS_INTERFACE_VERSION003`) | `001` is rejected by the A follow-up because no v001 header is vendored; the former route aliased it to v003 based on six matching slots. |
| `GetISteamHTTP` | `STEAMHTTP_INTERFACE_VERSION001`, `002`, current macro | Other versions return null. |
| Generic Unified Messages | `STEAMUNIFIEDMESSAGES_INTERFACE_VERSION001` | Supported through the generic factory; the legacy `DEPRECATED_GetISteamUnifiedMessages` method is protected in the public SDK interface and is not called directly by the external harness. |
| `GetISteamController` | `SteamController003`–`008` | `SteamController002`, `STEAMCONTROLLER_INTERFACE_VERSION_002`, and the legacy literal `STEAMCONTROLLER_INTERFACE_VERSION` return null. The literal alias has no matching versioned SDK declaration; the generic header's macro advertises `SteamController008`, not that literal string. |
| `GetISteamUGC` | `STEAMUGC_INTERFACE_VERSION001`–`011`, `018`–`021` | The bare literal `STEAMUGC_INTERFACE_VERSION` placeholder and v012–v017 are rejected. UGC012's two `CreateQueryAllUGCRequest` overloads appear in reverse vtable order in the SKYNET spec versus the vendored SDK header. UGC013 reverses both the `CreateQueryAllUGCRequest` overloads (slots 1/2) and the `GetQueryUGCKeyValueTag` overloads (slots 13/14) compared with the SDK vtable. UGC014–016 each reverse the `CreateQueryAllUGCRequest` cursor/page overloads in slots 1/2 compared with their vendored SDK headers. The v017 spec lists 90 virtual methods, but the vendored `ISteamUGC` SDK declaration exposes 89. v011 is the last accepted version before the mismatched 012–017 range; v018+ use legacy adapters. Each accepted historical declaration and adapter still needs independent runtime proof. |
| `GetISteamAppList`, `GetISteamMusic`, `GetISteamMusicRemote`, `GetISteamParentalSettings`, `GetISteamMasterServerUpdater` | Current macro only for each factory | Unknown versions return null. |
| `GetISteamHTMLSurface` | `STEAMHTMLSURFACE_INTERFACE_VERSION001`–`004`, current macro | Other versions return null. |
| `GetISteamInventory` | `STEAMINVENTORY_INTERFACE_V001` only | `V002` and the current macro (`V003`) are explicitly rejected. The four overloaded `SetProperty` methods have the same signatures but a different vtable order in the SKYNET spec versus the versioned/shared SDK declarations. |
| `GetISteamVideo` | Current macro (`STEAMVIDEO_INTERFACE_V002`) | `V007` is rejected by the A follow-up because no v007 header is vendored; the former route aliased it to v002 based only on a four-slot comment. |
| `GetISteamGameSearch` | `SteamMatchGameSearch001` only | Other versions return null. |
| `GetISteamInput` | `SteamInput001`, `002`, `005`, current macro | `SteamInput007` now returns null: its previous v006 alias was justified only by a slot-equivalence comment, and no authoritative v007 header is vendored. |
| `GetISteamParties` | `SteamParties002` only | Other versions return null. |
| `GetISteamRemotePlay` | `STEAMREMOTEPLAY_INTERFACE_VERSION002` adapter, current macro | `003` and `004` explicitly return null because required SDK types are missing. |
| Generic NetworkingSockets | `001`, `010`, `013` | `002` (28/29), `003` (29/33), `004` (31/33), `006` (34/36), `008` (39/44), `009` (41/40), and current v012 (47/46) are explicitly rejected for method-count mismatches. 010 and 013 use dedicated legacy adapters; accepted versions are selected by the generic family router. |
| Generic serialized sockets | No supported versions | `SteamNetworkingSocketsSerialized002`–`005` now return null: the vendored tree has SAPIE implementation classes but no authoritative Steamworks SDK interface declarations for these versioned vtables. |
| Generic NetworkingUtils | `001`–`003`, current macro | Other versions in this family return null. |
| Generic NetworkingMessages | Current macro only | Other versions return null. |
| Other generic families | GameCoordinator `001`/current; GameServerItems `001`–`004`; UserItems `001`–`004`; AppDisableUpdate `001`; AppTicket current; GameStats `001`; SteamTV current | Billing and NetworkingFakeUDPPort names are recognized but return null. Timeline and ContentServer getters return null and are not supported routes. |

### ABI evidence status

- `client/harness/spec_abi_header_test.cpp` now reads every literal positive version in `legacy_dispatch_test.cpp` and requires its matching SKYNET spec plus either an exact versioned SDK header or a shared SDK header whose version macro literally advertises that exact string. It compares the spec class's complete method count/order/return/argument signatures. Missing specs, missing declarations, mismatches, and unknown/incomplete signature fields fail the test; there is no `OK-WITH-UNVERIFIED` success path.
- The fail-closed declaration matrix derives its client-side entries from every literal positive route in the dispatch harness and separately includes the four server-pipe-only GameServerItems declarations. It also includes direct GameServerStats, Game Search, and Parties routes plus generic UnifiedMessages, AppDisableUpdate, AppTicket, GameStats, and MasterServerUpdater routes. It establishes source-level method order and the parsed return/argument types for each accepted route. It does not yet establish calling conventions at the binary boundary, ABI-visible structure size/alignment/field offsets, enum values, multiple-inheritance pointer adjustments, runtime forwarding for every adapter, or native execution on every supported architecture. Those remain separate V1-01A evidence requirements.
- `client/harness/legacy_vtable_test.cpp` and `legacy_dispatch_test.cpp` exercise selected historical interfaces and adapters; they do not cover every successfully returned version. Merged PR #103 includes null/empty/unknown/malformed rejection checks for all 27 public getters and SteamInternal boundaries. Its original positive matrix contained 536 routes. This follow-up expands the positive matrix to 417 runtime positive routing checks after rejecting UserStats001–012, GameServerStats001, SteamUtils002/003/005/006/007/010, UGC012–017, SteamClient007, SteamGameServer005, 008–011, 014, NetworkingSockets002–004, 006, 008–009, 012, Apps002–008, and Inventory002–003: 118 direct getter versions, 118 of those also through the generic router, 19 generic-only client-pipe routes, 22 SteamClient versions through each creation entry point, and 118 user FindOrCreate routes. Four serialized-sockets IDs were removed from the positive matrix for lack of authoritative SDK declarations. The expanded matrix adds supported generic-only routes and direct GameServerStats/Game Search/Parties/UnifiedMessages routes, and separately declaration-checks the four server-only GameServerItems layouts. The controller legacy literal alias is rejected. GameServerItems001–004 are server-pipe-only and excluded from client-pipe positives. B's final-head workflows passed all jobs: [ci #52067596930](https://github.com/2kfi/SAPIE/actions/runs/52067596930) and [ci_new #52067596968](https://github.com/2kfi/SAPIE/actions/runs/52067596968).
- Known unsupported routes rejected by earlier A work and this follow-up include `SteamMatchMaking001`, `SteamUtils001`, `SteamInput007`, `SteamMatchMakingServers001`, `STEAMREMOTESTORAGE_INTERFACE_VERSION015`, `STEAMSCREENSHOTS_INTERFACE_VERSION001`, `STEAMVIDEO_INTERFACE_V007`, the bare UGC placeholder, `SteamNetworkingSocketsSerialized002`–`005`, the legacy `STEAMCONTROLLER_INTERFACE_VERSION` literal, `STEAMUGC_INTERFACE_VERSION013` due to reversed overload slots for both `CreateQueryAllUGCRequest` and `GetQueryUGCKeyValueTag` relative to the SDK header, `STEAMUGC_INTERFACE_VERSION014`–`016` due to reversed cursor/page `CreateQueryAllUGCRequest` overload slots, `STEAMUGC_INTERFACE_VERSION017` due to the 90-spec/89-header method-count mismatch, `STEAMUSERSTATS_INTERFACE_VERSION001`–`012` due to reversed float/int `GetStat`/`SetStat` overload slots,  `STEAMAPPS_INTERFACE_VERSION002` due to the 8-spec/7-header method-count mismatch, and `STEAMAPPS_INTERFACE_VERSION004` due to the 14-spec/15-header method-count mismatch. The remaining successfully returned mappings still require the runtime/layout evidence listed above before A can be marked verified.
- There is no blanket latest-version fallback in the audited direct factories. Keep “recognized generic family,” “successfully returned interface,” and “ABI verified interface” as three separate states.

Source links at the audited baseline: [steam_client.cpp](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/steam_client.cpp), [interface_version.h](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/dll/interface_version.h), [spec_abi_header_test.cpp](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/harness/spec_abi_header_test.cpp), [legacy_vtable_test.cpp](https://github.com/2kfi/SAPIE/blob/e2ba80120828fc549061c50e1c24ea1f922e5b9c/client/harness/legacy_vtable_test.cpp).

## Compiled binary export contract

Gate 3 uses `client/steamworks-exports.json` as the frozen expected export set: **1,244 unique names** derived from the flat SteamAPI declarations, public/internal SteamAPI declarations, and exported client definitions. The sorted-name fingerprint is `fnv1a32:991beece`. The actual Windows x86 and x64 export name tables from release run [`51844685457`](https://github.com/2kfi/SAPIE/actions/runs/51844685457), across legacy and modern builds, match that set exactly.

The baseline Linux binaries exposed additional implementation/runtime symbols (9,783–15,784 unexpected names depending on architecture). V1-01C adds `client/steamworks-exports.map` to localize all symbols not in the manifest and `tools/verify_steamworks_exports.py` to inspect actual PE/ELF artifacts in each CI matrix leg. Each report records target, era, detected architecture, expected/actual counts, missing/unexpected names, and binary SHA-256.

**Gate 3 verified:** Current PR #102 head `05fd0518` passed [ci_new #52063625477](https://github.com/2kfi/SAPIE/actions/runs/52063625477) and [ci #52063625521](https://github.com/2kfi/SAPIE/actions/runs/52063625521). All ten client architecture/era jobs passed with exact parity to the 1,244-name manifest: zero missing and zero unexpected exports. All ten reports were uploaded. The Linux x64 legacy job also passed all six native client tests and the callback proof harness.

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

### ISteamMatchmakingServers: SAPIE server discovery

The current feature branch implements the first SAPIE-native Internet/Friends directory path. It is deliberately separate from LAN broadcasts, lobby matchmaking, and gameplay transport.

- Game-server status is sent through the authenticated SAPIE TCP session using the existing `Common_Message.Gameserver` payload. The Go session stamps the owner identity from the authenticated account, derives the public IPv4 address from the TCP peer, and persists the registration in `game_servers`.
- The game-server client sends periodic status updates through `send_sapie_steam` for central registration and retains `sendToAllIndividuals` for the independent peer/LAN cache. The Go session deletes its central registration on disconnect or an explicit offline advertisement.
- Internet requests query the Go server's directory by AppID. Friends requests use the same directory but include only registrations owned by the caller's persisted, block-aware friends.
- LAN requests continue to use the local broadcast cache and do not query the Go directory.
- Directory requests are correlated using `Common_Message.dest_id`; a server-authored response has `source_id=0`, includes the requested correlation ID, and ends with an explicit completion marker. A request that cannot be sent or completed within eight seconds fails rather than remaining active forever.
- Directory entries older than 30 seconds are excluded. The server caps each result at 1,000 entries and orders them deterministically by update time and server identity.

The first revision deliberately rejects filtered Internet/Friends queries and returns `eServerFailedToRespond` for Favorites, History, and Spectator. These modes are not aliased to LAN. `RefreshQuery` reissues remote queries and resets LAN queries; `IsRefreshing` reflects active state. `RefreshServer`, player-detail retrieval, and complete remote ping/rules semantics remain incomplete and must not be described as verified.

Classification: **In progress — SAPIE Internet/Friends directory implementation; end-to-end client/runtime verification and full lifecycle tests remain required.**

Source: `server/internal/state/game_servers.go`, `server/internal/session/session.go`, `client/dll/steam_gameserver.cpp`, `client/dll/network.cpp`, and `client/dll/steam_matchmaking_servers.cpp`.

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
