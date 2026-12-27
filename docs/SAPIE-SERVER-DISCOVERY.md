# SAPIE Server Discovery

## Scope

SAPIE's Go server owns the Internet server directory. A game server registers through its authenticated SAPIE session; a game client queries the directory through its own authenticated SAPIE session. The directory is separate from LAN discovery, lobby matchmaking, and gameplay transport.

This is a SAPIE-native protocol. No external master-server service is required for Internet discovery.

## Registration lifecycle

The client-side `Steam_GameServer` periodically sends its `Gameserver` status through two independent paths: `Networking::send_sapie_steam` registers with the central Go directory over the authenticated TCP session, and the existing `sendToAllIndividuals` peer advertisement remains available to the local/LAN cache. Either path can operate without being used as a fallback for the other.

The Go session derives trusted identity and address data:

- `steam_id` is stamped from the authenticated account; the advertised ID is not trusted.
- IPv4 is derived from the TCP peer address.
- The advertised AppID must match the authenticated session AppID when supplied.
- Game port and query port are validated. A missing query port falls back to the game port.
- Name, map, game description, product, mod directory, region, tags, game data, player counts, secure state, and version are bounded and validated before persistence.

A registration is refreshed by the server heartbeat. Directory queries exclude rows older than 30 seconds and return at most 1,000 rows in deterministic order. An explicit offline advertisement or authenticated session disconnect removes that account's registration.

## Directory query envelope

The current directory request reuses the existing `Common_Message.Gameserver` message. This is an additive SAPIE convention inside the existing protobuf message shape; it does not require a new protobuf field or a change to the frame encoding.

A request has:

- `Common_Message.dest_id`: nonzero request correlation ID.
- `Gameserver.id`: `0`.
- `Gameserver.offline`: `true`.
- `Gameserver.appid`: requested title AppID.
- `Gameserver.product`: one of the reserved request values below.

| Product value | Meaning |
| --- | --- |
| `sapie.directory-query.v1:internet` | Return live registrations for the AppID. |
| `sapie.directory-query.v1:friends` | Return only registrations owned by the requester's persisted friends. |

The request is accepted only from an authenticated SAPIE session. The reserved product prefix and zero server ID distinguish the query from a real game-server shutdown.

## Directory response

Each result is a `Frame.Steam` containing `Common_Message.Gameserver`:

- `source_id = 0` identifies a server-authored directory result.
- `dest_id` echoes the request correlation ID.
- `Gameserver.id` is the registered server's owner identity.
- Address, ports, AppID, server fields, flags, and player counts are copied from the validated directory record.

The final response is a marker with `Gameserver.id = 0` and `Gameserver.offline = true`:

| Product value | Meaning |
| --- | --- |
| `sapie.directory-result.v1:complete` | The directory query completed successfully. |
| `sapie.directory-result.v1:failed` | The directory query failed. |

Rows and the completion marker are sent directly to the requesting authenticated session. The client correlates responses by `dest_id`; an eight-second client timeout converts a missing completion marker into `eServerFailedToRespond`.

## Source semantics

| Steam list source | Current behavior |
| --- | --- |
| Internet | SAPIE Go server directory, filtered by AppID. |
| Friends | SAPIE Go server directory, filtered by AppID and the caller's block-aware friend list. |
| LAN | Local LAN broadcast cache; never calls the Internet directory. |
| Favorites | Explicitly unsupported; returns failure. |
| History | Explicitly unsupported; returns failure. |
| Spectator | Explicitly unsupported; returns failure. |

The first revision rejects filtered Internet and Friends requests instead of silently ignoring filters. It does not return LAN servers as a substitute for a failed Internet query.

## Current limitations

The first directory revision establishes server registration, Internet/Friends queries, AppID isolation, distinct LAN behavior, correlation, explicit completion, and request timeout. It is not yet a complete Steam server browser:

- Filter expression evaluation is not implemented.
- Favorites and History storage/query semantics are not implemented.
- Spectator-specific listing is not implemented.
- `RefreshServer` is not implemented.
- Player-detail retrieval is incomplete.
- Directory results are advertisements, not live UDP ping measurements; a zero ping is not a successful ping.
- Rules and player query callbacks still require full protocol-backed implementations.

Do not mark V1-04 verified until CI passes and a reproducible client-to-running-Go-server integration test exercises Internet discovery end to end, including cancellation, refresh, timeout, and callback behavior.
