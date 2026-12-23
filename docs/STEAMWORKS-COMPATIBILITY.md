# Steamworks compatibility roadmap: classic Call of Duty

Status: design proposal. This document defines the next compatibility work; it does not claim
that any listed Call of Duty title is currently verified against SAPIE.

## Goal

Expand SAPIE from a general Goldberg-derived Steam API replacement into a predictable compatibility
layer for classic PC games, with an initial focus on:

- Call of Duty 4: Modern Warfare (2007)
- Call of Duty: World at War (2008)
- Call of Duty: Modern Warfare 2 (2009)
- Call of Duty: Modern Warfare 3 (2011)

The scope here is the **Steamworks side**: Steam identity and tickets, friends and presence,
lobbies/invites where the title uses them, server discovery, stats/achievements, and the client
transport required by those interfaces. SAPIE is a compatibility implementation, not a source of
game binaries or ownership bypasses. Users must supply games they are entitled to use.

## Keep the backend boundaries explicit

These games do not share one universal multiplayer backend. SAPIE must not infer that a game uses
a Steam server browser merely because it uses Steamworks for other features.

| Component | Responsibility | Boundary |
| --- | --- | --- |
| SAPIE Steam compatibility client | Exposes the existing Steam API ABI and translates supported calls into SAPIE protocol operations | No title-specific backend implementation in the exported Steam DLL |
| SAPIE Go service | Accounts, SteamID assignment, sessions, friends, presence, lobbies, tickets, stats, achievements and event delivery | Owns SAPIE account state; does not impersonate unrelated vendor services |
| Server-directory adapter | Lists compatible community/dedicated servers and supports filters, refresh and favorites | Integrates with the separate `2kfi/master-server` repository only after wire compatibility is demonstrated |
| Title profile | Declares the interfaces and capabilities expected by one app/build family | Data/configuration, not scattered title checks |
| Demonware integration | Separate, separately researched compatibility project for games/services that actually depend on it | Not part of the Steamworks protocol and not implemented by pretending it is Steam |

The master-server repository remains the owner of its master-server protocol and server registration
logic. SAPIE may consume its directory through a documented adapter. Do not move DP master-server
protocol code into SAPIE or claim compatibility with a title until its actual query/heartbeat
protocol has been verified.

## Title support matrix

This is a planning matrix, not a claim of current support. Each cell must be promoted to supported
only with reproducible client/API evidence and a test record.

| Title | Steam-side areas to validate first | Important distinction |
| --- | --- | --- |
| Call of Duty 4 | Steam identity/API initialization, server browser, favorites, server query metadata, friends/invites and achievements where exposed | Treat community server discovery as its own integration. Validate the actual game query protocol before connecting it to the separate master-server service. |
| World at War | Steam identity/API initialization, server browser, favorites, server query metadata, friends and achievements | Do not assume its browser or server-query behavior is identical to CoD4. Give it a distinct profile and test fixture. |
| Modern Warfare 2 (2009) | Steam identity, app tickets/auth-facing API calls, friends/presence, achievements/stats, invites and the actual multiplayer join flow | Do not model it as a conventional dedicated-server-browser title without evidence. Keep title-specific online-service behavior outside the shared Steam DLL. |
| Modern Warfare 3 (2011) | Steam identity, friends, server browser, dedicated-server metadata, achievements, stats and join-friend behavior | Steamworks integration and other online-service dependencies are separate concerns. Validate each interface independently. |

### Evidence labels

Use these labels in docs, code comments and test reports:

- **Implemented**: code exists, but may not yet be exercised by a real game.
- **Protocol-tested**: client/server behavior is covered by automated tests.
- **Game-tested**: exercised in the named game build, with OS, architecture and build recorded.
- **Not applicable**: the title does not use that capability in the tested configuration.
- **Unknown**: no reliable evidence yet.

Do not use a generic “supported” badge to blur these distinctions.

## Protocol evolution

The current game connection is a four-byte big-endian length prefix followed by a protobuf
`sapie.Frame`. Existing field numbers and meanings are compatibility contracts. The next protocol
revision should be additive and explicitly negotiated.

### 1. Version and capability negotiation

Introduce a protocol hello/capability exchange before enabling optional services. The negotiated
profile should include:

- protocol major/minor version;
- application ID and SAPIE client build;
- a stable title-profile identifier;
- requested and accepted capability sets;
- compatibility flags for known client behavior.

The server must reject unsupported major versions clearly and negotiate optional features without
silently changing existing field semantics. Existing clients must retain the current login path
during a documented migration window.

### 2. Application profiles

Represent per-title differences as versioned profile data, not branches throughout the Steam API
implementation. A profile should declare:

- app ID and supported executable/build identifiers;
- supported Steam interfaces and interface versions;
- server-discovery mode: none, directory, LAN, or title-specific adapter;
- matchmaking mode: lobby, invite/join, server browser, or external service;
- networking mode: direct, relay-capable, or title-owned transport;
- supported stats, achievements and ticket capabilities;
- platform and architecture coverage;
- known limitations and evidence links.

A profile is a compatibility declaration, not a claim that SAPIE can replace every external
multiplayer service used by the game.

### 3. Events and callbacks

Audit callback delivery as a first-class protocol concern. The client must preserve Steam callback
ordering and lifetime expectations, dispatch asynchronous results on the expected pump path, and
avoid inventing successful results for unsupported operations. Add request correlation where an
operation is asynchronous; keep callback IDs and payload semantics stable within each interface
version.

### 4. Tickets, stats and achievements

The current protocol already has ticket request/response and stats/achievement message types, but
the documented client path does not use every server capability. Close that gap deliberately:

- distinguish a locally synthesized compatibility value from a server-issued ticket;
- define ticket validation, expiry, audience and replay behavior before using tickets for auth;
- add typed stat values and explicit set/get result semantics without reinterpreting existing byte
  values;
- define achievement definitions, unlock timestamps and synchronization behavior;
- scope all state by authenticated SteamID and app ID on the server.

A SAPIE-issued ticket proves only what SAPIE itself issued. It is not proof of ownership from Valve
or another publisher unless a separately documented, legitimate verification mechanism exists.

### 5. Server directory adapter

Define a server-directory interface independent of the game DLL and the master-server implementation.
It should support query, refresh, filters, favorites, LAN discovery, server details and explicit
source attribution. A DPMS-backed implementation belongs at this boundary and must be enabled only
for title/build combinations whose packet formats and behavior have been verified.

The Steam API surface should receive normal server-list results and callbacks. It should not know
whether a result came from a local LAN scan, a DPMS-compatible directory, or another configured
provider.

## Steam API audit order

Audit the Goldberg-derived implementation and its exported ABI before adding new behavior. Keep the
ABI stable and record the exact interface version tested.

1. `ISteamUtils`: callback pump, app ID and timing behavior.
2. `ISteamUser`: logged-on state, SteamID and ticket lifecycle.
3. `ISteamFriends`: persona state, names, rich presence, invites and join-game strings.
4. `ISteamMatchmaking`: lobby create/search/join/leave, metadata and member callbacks.
5. `ISteamMatchmakingServers`: Internet/LAN/favorites/history requests, filters, refresh and
   callback completion.
6. `ISteamUserStats`: stat get/set/store, achievement state and unlock callbacks.
7. `ISteamNetworking` and `ISteamNetworkingSockets`: interface-specific connection semantics,
   not just packet forwarding.
8. `ISteamApps` and `ISteamRemoteStorage`: app metadata, install/ownership-facing behavior and
   cloud APIs, only where a title demonstrably calls them.

For each method, record whether it is implemented, safely unsupported, locally emulated, or backed
by a server operation. Avoid returning plausible-looking success for an operation SAPIE does not
perform.

## Implementation sequence

### Phase A: compatibility inventory

- Build an interface/method inventory from the current exported headers and implementation.
- Record interface versions and ABI/export checks for Windows and Linux, x86 and x64.
- Add title-profile fixtures for the four games with unknown fields left explicitly unknown.
- Add a test harness that records API calls and callback sequences without requiring a game binary.

### Phase B: protocol foundation

- Specify and implement additive protocol negotiation and capability reporting.
- Add profile lookup and server-side validation for app ID/profile combinations.
- Introduce correlated request/result events and a deterministic callback queue.
- Define typed stats and ticket lifecycle semantics while preserving legacy fields.
- Add backward-compatibility tests for the current protocol and the negotiated protocol.

### Phase C: Steamworks feature completeness

- Close the documented client/server gaps in tickets, stats and achievements.
- Implement callback semantics for friends, lobbies and server-list operations.
- Add server-directory abstraction and a DPMS adapter only after protocol compatibility is proven.
- Test LAN and Internet server-list behavior independently.

### Phase D: per-title validation

Test each game independently. Capture exact game build, OS, architecture, interface versions, config,
server source, logs and pass/fail evidence. Do not use one title's success as evidence for another.

Priority order for initial validation: CoD4 and World at War server discovery; MW3 Steam friends,
server browser and dedicated-server flows; MW2 identity/ticket/friends and its actual multiplayer
join path. Adjust this order only when test evidence identifies a more useful dependency.

### Phase E: separate Demonware research

Create a separate design and implementation track for Demonware-dependent services. First identify
which title/build actually requires which external service, then document the observed service
boundary and legal interoperability constraints. Do not fold Demonware message formats, identity
or matchmaking assumptions into SAPIE's Steamworks protocol.

## Acceptance criteria for this roadmap

- The existing Steam API ABI and current protocol remain backward compatible.
- Protocol negotiation is explicit, tested and fails closed for unsupported major versions.
- Every title has an independent profile and an evidence-backed capability matrix.
- Callback delivery is tested for ordering, correlation, completion and failure paths.
- Server discovery has a provider-neutral interface; DPMS is an adapter, not copied into SAPIE.
- CoD4, WaW, MW2 and MW3 are reported separately by OS and architecture.
- No title is marked game-tested without a reproducible real-game test record.
- Steamworks and Demonware responsibilities remain separate in code, protocol and documentation.

## Out of scope

- Replacing or reverse engineering publisher-owned services as part of the Steamworks implementation.
- Claiming Steam ownership or entitlement verification where none exists.
- Bundling copyrighted game files, official assets or proprietary credentials.
- Treating the separate master-server repository as proof that every listed game uses the same
  master-server protocol.
