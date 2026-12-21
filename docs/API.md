# SAPIE HTTP API

Base path: `/api/v1`. Requests and responses use JSON. The admin API listens on
`127.0.0.1:8080` by default. The LAN web UI listens on `0.0.0.0:8081` and exposes
only the user routes listed in the proxy section.

## Authentication

| Credential | Header | Used for |
| --- | --- | --- |
| Session token | `Authorization: Bearer <session_token>` | User routes |
| Admin token | `Authorization: Bearer <admin_token>` | Admin routes and account CRUD |

`POST /login` returns a fresh session token on every call. Password login creates
a new session and leaves other sessions valid. Sending `session_token` in the
body rotates that session: the old token is consumed immediately and fails on the
next request, while the replacement keeps the original expiry cap. Game-protocol
`LoginRequest.session_token` does not rotate; the presented token stays valid.
`POST /password` verifies the old password, replaces the hash and revokes every
session except the one that made the change.

Session rows store a SHA-256 digest of the token, never the token itself.
`GET /sessions` shows a 12-character digest prefix as the session ID, so the list
cannot be used to recover a token.

Missing or invalid credentials return `401` with `WWW-Authenticate: Bearer`.
Revoked tokens fail immediately on the next request. Admin tokens are compared in constant time;
session tokens are stored and resolved by SHA-256 digest, so the raw token is never stored.

## Error codes

| Status | Meaning |
| --- | --- |
| `400` | Invalid JSON, missing query, bad ID or invalid field length |
| `401` | Missing, expired or revoked credential |
| `403` | Public registration is disabled, or a blocked pair tries to join a lobby |
| `404` | Missing resource, wrong account, or a lookup that must not disclose existence |
| `410` | Lobby invite link has expired |
| `429` | Social rate limit exceeded |
| `500` | Server-side failure |

For friend requests, an unknown username, a self request, an existing friend,
a blocked pair and a request owned by another account all return `404`. This is
deliberate: the response does not let a caller enumerate accounts or relationships.

## Idempotency and rate limits

`POST /api/v1/accounts`, `POST /api/v1/friends/requests`, accept, decline and
block accept an optional `Idempotency-Key` header. Keys are scoped to the
authenticated account, so the same key on another account is a separate call.
Only successful responses are cached. A failed call can be retried with the same
key and will run again.

`sendFriendRequest`, `searchUsers` and `blockFriend` share a per-account limit
of 30 calls per hour. Login, account and social counters live in the
`rate_events` table, so a restart does not clear a lockout. Rows older than one
hour are deleted at startup and hourly.

Game-socket logins have two failure limits: five failed attempts per source IP in one minute,
shared with HTTP `POST /login`, and five failed attempts per account in one minute. A locked game
login returns `LoginResponse{status: RATE_LIMITED}` for either bucket. The server log records the
specific reason `login temporarily locked after repeated failures` with the IP or account ID,
never credentials. HTTP `POST /login` uses the shared per-IP limit only and returns `401` while
blocked. Game frames are capped at 1 MiB and JSON request bodies at 64 KiB; oversized input is
rejected before handling.

## Public routes

| Method and path | Handler | Request | Response |
| --- | --- | --- | --- |
| `GET /healthz` | anonymous | none | `{"status":"ok"}` |
| `GET /config` | anonymous | none | `{"allow_register":true}` |
| `POST /register` | `register` | `{"username":"alice","password":"pw","persona_name":"Alice"}` | `201` account object, or `403` when registration is off |
| `POST /login` | `login` | `{"username":"alice","password":"pw"}` or `{"session_token":"..."}` | `200 {"session_token":"...","steam_id":76561197960265729,"persona_name":"Alice"}`; a presented token is rotated |

## Remote game library routes

These routes are public and read-only. The catalog is returned by `GET /library` (or `GET /library/library.json`). Published manifests, artwork, artifact archives and write manifests are fetched using their library-relative path, for example `GET /library/123456/metadata.json`. `HEAD`, conditional requests and byte ranges are supported. Paths not listed by the catalog or the selected game manifest are not served. The API prefix is `/api/v1`; the directory, version 1 constraints and response headers are documented in [REMOTE-GAME-LIBRARY.md](REMOTE-GAME-LIBRARY.md).

## User routes

All routes below require a session token.

| Method and path | Handler | Request | Response |
| --- | --- | --- | --- |
| `GET /friends` | `listFriends` | none | `{"friends":[{steam_id,persona_name,persona_state,appid,rich_presence,lobby_id,connect_str}]}` |
| `POST /friends/{steam_id}/invite` | `inviteFriend` | `{"connect_str":"connect=127.0.0.1:27015"}` | `202`; target must remain an unblocked friend |
| `GET /friends/requests` | `listFriendRequests` | none | `{"incoming":[...],"outgoing":[...]}` |
| `POST /friends/requests` | `sendFriendRequest` | `{"username":"bob","message":"play?"}` | `201 {"id":1,"status":"pending","created_at":1795199695}` |
| `POST /friends/requests/{id}/accept` | `acceptFriendRequest` | none | `200 {"status":"accepted"}` |
| `POST /friends/requests/{id}/decline` | `declineFriendRequest` | none | `200 {"status":"declined"}` |
| `DELETE /friends/requests/{id}` | `deleteFriendRoute` to `cancelFriendRequest` | none | `204`; sender only |
| `DELETE /friends/{steam_id}` | `removeFriend` | none | `204` |
| `POST /friends/{steam_id}/block` | `blockFriend` | none | `204` |
| `DELETE /friends/{steam_id}/block` | `deleteFriendRoute` to `unblockFriend` | none | `204` |
| `GET /friends/blocked` | `listBlocked` | none | `{"blocked":[{steam_id,persona_name,created_at}]}` |
| `GET /users/search?q=bo` | `searchUsers` | none | `{"users":[{steam_id,persona_name}]}` |
| `GET /users/{steam_id}/stats` | `userStats` | none | Own stats, or `401` for another account |
| `GET /lobbies` | `listLobbies` | none | `{"lobbies":[{lobby_id,owner,appid,member_limit,type,joinable,members}]}` |
| `POST /lobbies` | `createLobby` | `{"appid":480,"type":0,"member_limit":4}` | `201 {"lobby_id":1}` |
| `POST /lobbies/{lobby_id}/join` | `joinLobby` | optional `{"invite":"sapie://join/..."}` | `200` and a `Lobby` push to members; `400` bad link, `410` expired link |
| `POST /lobbies/{lobby_id}/invite` | `lobbyInvite` | none | `200 {"url":"sapie://join/<lobby_id>?exp=...&sig=...","expires_at":1795199695}`; members only |
| `POST /logout` | `logout` | none | `204`; revokes the presented token |
| `POST /logout-all` | `logoutAll` | none | `204`; revokes every session for the account |
| `POST /password` | `changePassword` | `{"old_password":"pw","new_password":"new-pw"}` | `204`; revokes every other session |
| `GET /sessions` | `listSessions` | none | `{"sessions":[{id,created_at,expires_at,current}]}` |
| `DELETE /sessions/{id}` | `revokeSession` | none | `204`, or `404` for another account's session |

A request item has this shape:

```json
{
  "id": 1,
  "from_steam_id": 76561197960265729,
  "to_steam_id": 76561197960265730,
  "persona_name": "Bob",
  "message": "play?",
  "created_at": 1795199695,
  "status": "pending"
}
```

`persona_name` is the other participant. Status is `pending`, `accepted` or
`declined`; only pending requests appear in the list.

Search `q` must be 2 to 64 characters. It matches an exact username or a
leading prefix and returns at most 10 results. It returns only `steam_id` and
`persona_name`, never password hashes, full account rows or tokens. A blocked
account can still appear as a search hit; requests, presence and invites to it
are rejected.

Removing a friend deletes both friendship directions and cancels pending
invites between that pair. Blocking hides presence in both directions and
cancels pending invites between that pair, but keeps the friendship rows so
unblocking restores the graph. Accept, remove, block and unblock push a fresh
friend snapshot over the game socket.

## Lobby invite links

Only a member of a joinable lobby can issue a link. `url` is a `sapie://join/<lobby_id>` link with
an `exp` Unix expiry and an HMAC-SHA256 `sig` over the lobby ID and expiry. Links last one hour.
The signing key is the server's admin token, so changing that token invalidates outstanding links.
The web UI resolves a link by passing the whole string as `invite` to the existing join route. A
tampered or malformed link returns `400`, an expired link returns `410`, and a link for another
lobby returns `400`. The joiner is always the authenticated session owner. Invites do not bypass
lobby access rules, so private lobbies cannot be joined by link. Joining without `invite` keeps the
existing behaviour.

## Admin routes

| Method and path | Handler | Request | Response |
| --- | --- | --- | --- |
| `GET /accounts` | `listAccounts` | none | All accounts with presence |
| `POST /accounts` | `createAccount` | Same body as `/register` | `201` account object; `Idempotency-Key` supported |
| `DELETE /accounts/{id}` | `deleteAccount` | none | `204` |
| `POST /tickets/verify` | `verifyTicket` | `{"ticket":"...","steam_id":76561197960265729,"appid":480,"number":1}` | `{"valid":true}` |
| `GET /users` | `listUsers` | none | All accounts with presence; no hashes or tokens |

## LAN proxy

Port 8081 forwards only these user routes to the admin listener:

- `GET /config`, `POST /register`, `POST /login`
- `GET /friends`, `POST /friends/{id}/invite`
- `GET /friends/requests`, `POST /friends/requests`
- `POST /friends/requests/{id}/accept`, `POST /friends/requests/{id}/decline`
- `DELETE /friends/{a}/{b}`, `DELETE /friends/{steam_id}`
- `POST /friends/{steam_id}/block`, `GET /friends/blocked`
- `GET /users/search`, `GET /users/{steam_id}/stats`
- `GET /lobbies`, `POST /lobbies`, `POST /lobbies/{id}/join`, `POST /lobbies/{id}/invite`
- `POST /logout`, `POST /logout-all`, `POST /password`, `GET /sessions`, `DELETE /sessions/{id}`

Admin-only paths such as `/api/v1/users` and account CRUD return `404` on 8081.
Because 8081 is plain HTTP on the LAN, session tokens cross it in cleartext.
Use a reverse proxy with TLS when the LAN is not trusted.
