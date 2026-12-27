# SAPIE wire protocol

The game client talks to `cmd/sapie-server` over TCP (default port `47584`, `--port`). This is a
binary protobuf protocol, not HTTP; a browser pointed at that port shows a connection reset,
which is expected. Optional TLS is enabled by passing both `--tls-cert` and `--tls-key`.

0.1 is published and frozen at `62007f5`. 0.2 adds P2P signaling, direct DATA and relay fallback and
is tagged `0.2` at https://github.com/2kfi/SAPIE/releases/tag/0.2. Tag `0.3` exists on a docs-only
commit. The `0.4` tag and its release assets are published. The 0.5 work in this tree is
code-complete but unreleased. G0 is deferred to the user.

## Framing

| Field | Size | Meaning |
| --- | --- | --- |
| length | 4 bytes | big-endian `uint32`, length of the protobuf payload |
| payload | `length` bytes | one `sapie.Frame` |

Maximum frame size is **1 MiB**. Oversized frames are rejected before decoding;
a zero length is invalid. A truncated header or body closes the connection.

## Login handshake

1. Client opens TCP (or TLS) and sends its **first** frame as `LoginRequest`
   (`username`, `password`, `appid`, `client_version`, optional `session_token`).
   Any other first payload closes the connection without a response.
2. Server verifies `LoginRequest.session_token` when present by resolving an
   unexpired session hash and binding the connection to that session's account.
   The presented token stays valid: game-protocol token login does not rotate it.
   Otherwise it verifies the password against the stored argon2id hash. Failed
   logins return `LoginResponse{status: BAD_CREDENTIALS}`. Five failures per
   source IP or per account within one minute return `RATE_LIMITED`; counters
   persist across restart.
3. On success the server creates a 32-byte session token (stored hashed, 24 h
   lifetime) and replies `LoginResponse{status: OK, steam_id, persona_name,
   session_token, friends}`. The 0.4 game client keeps using the token it
   presented; rotation is available to HTTP clients that opt in by supplying
   `session_token`. `friends` lists the account's friends with their stored name,
   appid, lobby and rich presence (offline friends included), plus the
   `persona_state` key (`1` online, `0` offline). `connect_str` is stripped from
   the rich-presence map.

`RATE_LIMITED` is emitted for IP and account lockouts. `BANNED`, `SERVER_FULL` and
`VERSION_MISMATCH` statuses exist in the contract but are never emitted.

### Game-side credential handoff

The launcher writes a short-lived token file immediately before spawning the game and passes no
credential environment variables. The DLL reads that file once at login, removes it, and sends the
token in `LoginRequest.session_token` (field 5). The server resolves an unexpired session by
`auth.HashToken(token)`, derives identity from that session and leaves the presented token valid.
The password path remains for compatibility. `source_id` stamping in `router.Route` is unchanged
and remains authoritative.

The shipped DLL does not adopt `LoginResponse.session_token`, so it keeps using its in-memory
token. The launcher keeps the same token in its keychain for HTTP calls. Game-protocol token
login does not rotate that token, so both 0.4 flows keep working.

The shipped contract is:

- Path: `steam_settings/sapie_client.json` under the game directory, then `sapie_client.json` in the
  game directory. These are the same two locations used for `sapie_server.txt`.
- Content: one JSON object with a single key, `session_token`, holding the raw 43 character
  base64url token returned by `POST /api/v1/login`. No password, username, appid or other field.
- Mode: `0600` on Unix. In 0.4 the file used the default ACL of the Windows game directory. The 0.5
  Windows platform layer adds an owner-only ACL through `launcher/windows/src/win_acl.cpp`; that
  path is not verified on a Windows host.
- Lifetime: one launch only. The DLL reads the file once at startup, keeps the token in process
  memory for reconnects, and removes the file after the read attempt. A file whose modification
  time is more than 10 minutes old is rejected and removed. Server side expiry or revocation still
  wins. The launcher also removes the file if process spawn fails.
- Fallback order: token file, then `SAPIE_SESSION_TOKEN` only when no file exists, then
  `SAPIE_USERNAME` and `SAPIE_PASSWORD` as a compatibility path. The env values are visible to
  other processes under the same OS account and in `/proc` on Linux. A password is never read from
  a token file, and neither the token nor either credential is logged.

## Identity rule

`Common_Message.source_id` is **always overwritten** by the server with the
authenticated connection's server-assigned SteamID. Client-supplied identity is
never trusted. SteamIDs are `76561197960265728 + monotonic counter`.

For `Networking_Sockets` P2P frames the server also stamps a direct-connect hint:
`source_ip` (field 128) is set from the authenticated TCP connection's IPv4
address, never from the client. `source_port` (field 129) is taken from the
client-declared real bound UDP port, falling back to the TCP port when the
declaration is missing or out of range. IPv6 peers get no hint (no IPv4 address
is available). The hint is advisory; the server never trusts a client-supplied
`source_ip`.

## App tickets

After login a client may send TicketRequest{appid, data}; the server replies
TicketResponse{ticket, number}. Ticket is 32 opaque bytes derived from a
server-side nonce, the SteamID, the appid, the per-ticket number and the time;

Number is a per-session counter starting at 1. The server stores only a
SHA-256 hash of the ticket bytes plus SteamID/appid/number/issued/expiry/consumed
metadata in auth_tickets (no raw nonce). Expiry is 10 minutes.

Validation is server-side over the game socket: a peer sends
TicketValidateRequest{ticket, steam_id, appid, number} and receives
TicketValidateResponse{valid, steam_id, number}. Validation consumes the ticket
atomically on success (single-use). Invalid, expired, consumed, altered, or
identity/app-mismatched tickets are rejected and never authorize identity.
TicketCancel{ticket, steam_id, appid, number} revokes an unconsumed ticket
bound to the sender's authenticated identity/app.

POST /api/v1/tickets/verify remains an admin issuance check (non-consuming):
it confirms this server issued that ticket record for the given SteamID/appid/number
and that it is not expired/consumed. This is a SAPIE issuance record only - not a
Steam ticket, not interoperable with Steam, and not proof of Steam ownership or Valve authentication.
SAPIE tickets do not establish Valve ownership or Valve authentication.

SAPIE-mode C++ clients request server tickets and authorize peers only after a
server TicketValidateResponse. Local/non-SAPIE mode keeps a legacy local
envelope for compatibility but it has no server backing and is not a SAPIE
server-authenticated ticket.

## Supported frames

| Client → server | Server behaviour |
| --- | --- |
| `LoginRequest` | Authenticate; reply `LoginResponse` with friends |
| `ping` | Reply `pong` |
| `Common_Message{Friend}` | Store own presence, then fan out to unblocked friends |
| `Common_Message{Friend_Messages}` | Record game-invite connect string, then deliver to `dest_id` or all friends. Blocked or non-friend accounts are rejected; blocked peers are skipped in broadcast. |
| `Common_Message{Lobby}`, `{Lobby_Messages}` | Fan out to the lobby's members, skipping peers blocked with the sender |
| `Common_Message{Networking_Sockets}`, `{Networking_Messages}` (signaling) | P2P signaling; allowed only to unblocked friends/lobby mates, delivered to `dest_id`. `source_ip`/`source_port` hint stamped on `Networking_Sockets`. |
| `Common_Message{Networking_Sockets}`, `{Networking_Messages}` with `DATA` | Relay fallback: forwarded to the explicit `dest_id` peer only (unblocked friend/lobby gate, no broadcast). See P2P traffic. |
| Other `Common_Message` variants | `source_id` stamped, logged and dropped |
| `TicketRequest` | Reply `TicketResponse` (see App tickets); not sent by the shipped client |
| `ContentServerRequest` | Post-login only; reply `ContentServerResponse{ok: true}` as a neutral acknowledgement. No content data is served. |
| `ContentServerResponse` | Server-to-client reply to `ContentServerRequest`; carries only `ok`. |
| `StatsGet` | Reply `StatsResponse` for `steam_id` (0 means self), filtered by `appid` and, when `names` is supplied, to those stat names |
| `AchievementUnlock` | Persist the unlock; push visible unlocks to friends and lobby mates, never push hidden ones |
| `StatsSet`, other variants | Logged and ignored; no response frame is sent |

Server pushes use `Common_Message` frames: presence is a `Friend` with a
`persona_state` rich-presence key (`1` online, `0` offline), invites are
`Friend_Messages{GAME_INVITE}`, and lobby updates are `Lobby` frames. Login and
disconnect push presence to friends. The server sends a `ping` every 30 s and
closes a connection with no frame read for 90 s.

A friend graph change (accept, remove, block or unblock) pushes a snapshot as a
sequence of existing `Common_Message{Friend}` frames, one per visible friend.
There is no snapshot message and no new proto field. Blocking hides both
directions of presence and removes a peer from invite, signaling and relay
paths while the friendship rows stay in place. Unblocking restores the visible
graph.

## Achievements and stats

`AchievementUnlock{appid, def}` is sent by the unlocking client. `def` carries
`id`, `display_name`, `description`, `hidden` and `icon`. The server ignores any
client clock: it stamps one canonical `unlock_time` (Unix seconds, `int64`)
from the database when the record is first created. Repeat unlocks keep that
first timestamp and only refresh the definition fields.

Observers are the union of the unlocker's friends and the members of every
lobby the unlocker has joined. Each receives a `Common_Message` with
`achievement_unlock` set; `source_id` is the unlocker and `steam_id` inside the
message is the same value. The `unlock_time` in the push is the exact integer
stored in the database and returned by the admin API. Achievements marked
`hidden` are stored canonically but are never pushed to friends or lobby mates:
the whole push is skipped rather than sending a redacted record, so existing
clients get no malformed or empty definition. The owner still sees the hidden
achievement through `StatsGet{steam_id: 0}`, and the admin HTTP stats endpoint
still returns it.

`StatsGet{appid, names, steam_id}` queries another user by `steam_id`; zero
means the caller. A nonzero `appid` limits both stats and achievements to that
app; zero returns every app. A nonempty `names` list limits the returned stats
to those exact names; an empty list returns all stats, and `names` does not
affect achievements. When the caller is not the owner, achievements marked
`hidden` are omitted entirely, including their names and unlock times.
The reply is `StatsResponse{stats, achievements, steam_id}`. Each achievement
has both the legacy `unlock_time` (`uint32`) and the canonical
`unlock_time_unix` (`int64`). Use the latter for new clients. The admin HTTP
stats endpoint is unaffected by these game-socket filters and returns all apps.

## Appid and ownership

`appid` is a label used to filter stats and achievements and to tag lobbies,
presence and tickets. There is no per-account app-ownership table: any
authenticated account can name any appid in `LoginRequest`, `TicketRequest`,
`StatsGet` or lobby calls. Verifying a ticket confirms only that this server
issued those bytes to that SteamID for that appid; it is not a Steam entitlement
check. A real ownership gate would need a new table and a game-client check,
neither of which is part of this wire contract.

## P2P traffic (0.2, punching added in 0.5)

Game traffic uses `Common_Message` with `Networking_Sockets` or
`Networking_Messages` payloads. Two paths exist, and the client picks exactly
one per frame so a packet is never sent twice:

- **Direct UDP.** A peer hint (`source_ip`/`source_port` from the stamped
  `Networking_Sockets` signaling frame) is only a probe target, not proof of a
  route. Both peers send UDP probes every 250 ms for up to 2 seconds after the
  signal. An inbound probe adds a candidate endpoint, but only inbound DATA from
  a peer named by an authenticated signal confirms the path. A confirmed
  endpoint stays direct while inbound DATA arrives within 2 seconds. Reliable
  DATA over UDP is best-effort; the server does not guarantee delivery. IPv6
  peers get no hint, and punching uses the IPv4 UDP socket only.
- **Relay fallback.** Until a direct path is confirmed, and whenever confirmed
  DATA has stopped for 2 seconds, the client sends the DATA frame to the server
  with an explicit `dest_id`, and the server forwards it to that peer only.
  Authorization is the same friend/lobby gate used for signaling; there is no
  broadcast and a frame addressed to self is dropped. Symmetric NAT and carrier
  grade NAT are expected to fail the probe phase, so the relay is the guaranteed
  path there. A direct path is never claimed from a hint or a probe alone.

Relay frames are rate-limited per sender to 200 packets per second. A headless
two-client C++ to Go session is recorded in `docs/verification/0.4-two-client.md`;
it predates the 0.5 punching work. Real NAT, direct UDP and relay path selection
in a game are UNVERIFIED.

## SAPIE game-server directory

Game-server registration and client Internet discovery use the same authenticated game TCP session as other SAPIE game messages. This is the SAPIE-owned directory; it is not lobby matchmaking and it is not LAN broadcast.

A game server periodically sends its `Common_Message.Gameserver` status through the authenticated session. The Go server assigns the owner SteamID from the session, derives the public IPv4 address from the TCP peer, validates the advertisement, and updates `game_servers`. An offline advertisement or session disconnect removes the registration. Queries exclude records that have not refreshed within 30 seconds.

The current client sends a directory query by wrapping a `Gameserver` payload in `Common_Message`:

| Field | Query value |
| --- | --- |
| `dest_id` | Nonzero request correlation ID |
| `Gameserver.id` | `0` |
| `Gameserver.offline` | `true` |
| `Gameserver.appid` | Requested AppID |
| `Gameserver.product` | `sapie.directory-query.v1:internet` or `sapie.directory-query.v1:friends` |

Each returned server uses `Frame.Steam` with `Common_Message.source_id=0` and the same `dest_id`. The server ends the response with a zero-ID/offline marker whose product is `sapie.directory-result.v1:complete` or `sapie.directory-result.v1:failed`. This convention uses existing protobuf fields; it adds no new wire fields. See [SAPIE-SERVER-DISCOVERY.md](SAPIE-SERVER-DISCOVERY.md) for lifecycle, query semantics and current limitations.

## Not supported yet

Tickets are validated/consumed server-side for SAPIE game auth (single-use) and can be revoked by the owning session. Admin verify is a non-consuming issuance/expiry/consumed check. No Steam ownership check exists.
bound to a peer. P2P game traffic (direct and relay) ships in 0.2; the old 0.1
P2P notice is superseded and G0 no longer gates the wording. A headless
two-client C++ to Go session is recorded in `docs/verification/0.4-two-client.md`;
a real game run is still UNVERIFIED.

Known 0.1 limit, closed in 0.2 code:

- The C++ client's `friends()` and `lobbies()` returned references to internal
  lists rather than copies. In 0.2 they return locked copies, and local lobby
  mutations write back to the mirror explicitly. The headless two-client run
  exercised the joined-lobby path. A later harness failure was caused by host teardown ordering,
  not by the mirror; it was fixed and five consecutive runs pass.

## HTTP API

Base `/api/v1`, JSON bodies, Bearer auth. Admin calls use the token generated on first start and
stored in `sapie.db` (override with `--admin-token`); user calls use the `session_token` from login. The same per-IP login limiter guards
game and HTTP login. CORS allows only `localhost` and `127.0.0.1` origins over
`http` or `https`.

The admin API listens on `--admin-listen` (default `127.0.0.1:8080`, loopback).
The 0.2 web UI listens separately on `--ui-listen` (default `0.0.0.0:8081`) and
serves the SPA from `--ui-dir` (default `./web/dist`). On 8081 a narrow reverse
proxy forwards only user routes: `config`, `register`, `login`, password change, friends,
requests, remove, block, blocked list, user search, lobbies, join, sessions and
one's own stats. Admin-only paths such as `/api/v1/users` and account CRUD return
404 on 8081 and still work on 8080. Because 8081 is plain HTTP on the LAN,
session tokens cross it in cleartext.

| Method and path | Auth | Result |
| --- | --- | --- |
| `GET /config` | public | `{allow_register}`; drives whether the SPA offers registration |
| `POST /register` | public when `--allow-register` | Creates an account; 403 when registration is off |
| `POST /login` | public | `{session_token, steam_id, persona_name}`; 401 on bad credentials; rotates a presented `session_token` |
| `GET /friends` | user | `{friends:[{steam_id, persona_name, persona_state, appid, rich_presence, lobby_id, connect_str}]}` |
| `POST /friends/{steam_id}/invite` | user | 202, pushes `Friend_Messages{GAME_INVITE}` with the body's `connect_str` |
| `GET /friends/requests` | user | `{incoming:[...], outgoing:[...]}` of pending requests |
| `POST /friends/requests` | user | 201 `{id, status, created_at}` for `{username, message}`; 30/hour |
| `POST /friends/requests/{id}/accept`, `POST /friends/requests/{id}/decline` | user | 200 `{status}`; accept writes both friendship directions |
| `DELETE /friends/requests/{id}` | user | 204, cancels a pending request sent by the caller |
| `DELETE /friends/{steam_id}` | user | 204, removes both friendship directions and pair invites |
| `POST /friends/{steam_id}/block`, `DELETE /friends/{steam_id}/block` | user | 204, hides both directions and restores visibility on unblock |
| `GET /friends/blocked` | user | `{blocked:[{steam_id, persona_name, created_at}]}` |
| `GET /users/search?q=bo` | user | `{users:[{steam_id, persona_name}]}`; 2 to 64 characters, 30/hour |
| `POST /logout`, `POST /logout-all` | user | 204, revokes one token or every session for the account |
| `POST /password` | user | 204 for `{old_password,new_password}`; revokes every other session |
| `GET /sessions` | user | `{sessions:[{id, created_at, expires_at, current}]}`; IDs are hash prefixes |
| `DELETE /sessions/{id}` | user | 204, or 404 for another account's session |
| `POST /tickets/verify` | admin | 200 `{valid}` for `{ticket, steam_id, appid, number}`; issuance check only |
| `GET /lobbies` | user or admin | `{lobbies:[{lobby_id, owner, appid, member_limit, type, joinable, members}]}` |
| `POST /lobbies` | user | 201 `{lobby_id}`; body `{appid,type,member_limit}` |
| `POST /lobbies/{lobby_id}/join` | user | 200, pushes a `Lobby` update to members |
| `GET /users` | admin | All accounts with presence; no password hashes or tokens |
| `GET /users/{steam_id}/stats` | admin, or the matching user | `{steam_id, stats:[{name,value}], achievements:[{steam_id,appid,id,display_name,description,hidden,icon,achieved,unlock_time}]}` |
| `GET /accounts`, `POST /accounts`, `DELETE /accounts/{id}` | admin | Account management; create accepts `Idempotency-Key` |

`rich_presence` values and stat `value` fields are byte maps, so JSON encodes
them as base64 strings. `unlock_time` is Unix seconds as a JSON number, the
same integer sent in the `AchievementUnlock` push. A user token can only read
its own stats path; any other user returns 401.
`connect_str` is stored in the inviter's presence and exposed to friends.
`persona_state` is `1` when the user holds a live game session, `0` otherwise.
`GET /healthz` is public. All responses omit password hashes and session tokens
except `POST /login`. See `docs/API.md` for full request bodies, handler names,
idempotency rules and error codes.
