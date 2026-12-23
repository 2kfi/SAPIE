# SAPIE UI

SAPIE has two distinct UI surfaces: the LAN web application in `web/` (React 18, TypeScript and
Vite) and the desktop launcher in `launcher/native/` (Rust and Rune). The desktop app does
not load `web/dist` and has no Qt, QML, Tauri, React, WebView2, WebKitGTK or embedded browser.
The Go server hosts the web SPA on the LAN with `--ui-listen 0.0.0.0:8081` (default) from
`--ui-dir ./web/dist`. Port 8081 proxies user API routes; admin paths stay on the loopback admin
listener at 8080.

The UI is dark only. Desktop game metadata and artwork may also come from the
credential-free public providers documented in `docs/METADATA.md`. Their normalized responses are
cached in the user's per-user data directory; cached values are displayed offline. Local user-selected
covers take precedence over downloaded artwork. Data from executables, the Rust core and server APIs
must remain grounded in actual state. Missing values remain missing; the launcher does not invent
game art, player counts, achievements or statistics.

## Brand implementation status

The desktop shell uses the **candidate A (Nested)** geometry from
`design/icons/mark-directions/candidate-a-nested.svg`. The owner signed off G1 on 2026-12-19;
see `docs/verification/0.5-identity-gate.md`. The active UI preserves the inset violet field,
dark keyhole cut-out and nested violet play triangle.

Missing cover art follows the exact AppID/SHA-256 recipe in `tools/gen-monogram.py`, reproduced by
the native painter. It is geometric placeholder treatment, not generated game art. Game cards keep
the specified 2:3 portrait proportion. `AGENTS-BRANDING.md` and `design/identity.md` are binding
identity sources, with `design/tokens.css` as the canonical token source. The library also allows a
user to select a local cover image; the launcher stores its canonical path and never downloads,
moves or invents artwork.

The desktop launcher is Home-first and game-first: a featured-game presentation and real library shelves form the authenticated landing page. The dedicated Library retains the cover grid, compact collection filters and selected-game inspector. Selecting a cover keeps the collection
visible and opens a right-side inspector; the full Game details page remains a separate destination. Interaction patterns are
informed by the user's Playnite screenshots, but SAPIE does not copy Playnite's branding, palette,
assets or product identity.

## Web routes

Hash routing keeps the SPA servable from any path without server rewrites.

| Route | Screen |
| --- | --- |
| `#/login` | Server sign in, with registration offered only when `GET /api/v1/config` allows it |
| `#/register` | Opt-in account creation |
| `#/friends` | Friends list and detail pane with the P2P explanation and lobbies |
| `#/account` | Achievements from `GET /api/v1/users/{steam_id}/stats`, read-only |
| `#/live` | Lobby table from `GET /api/v1/lobbies` |

The friends detail pane explains direct peer-to-peer play between friends with a server relay fallback.
That behavior has not been verified in a live two-client game.

Game setup is owned by the desktop launcher. The web client does not provide native file selection,
game installation or process launch. Admin credentials and user administration are not available in
the browser.

## Design tokens

`design/tokens.css` and `design/identity.md` are canonical. The desktop UI maps their values into
Rune `Color` tokens in `launcher/native/src/tokens.rs`. Manrope and IBM Plex Mono TTF files and their OFL
license notices are bundled under `launcher/native/assets/fonts`; no remote font is imported.

| Role | Value |
| --- | --- |
| App background | `#17191D` |
| Sidebar | `#14161A` |
| Panel | `#1D2025` |
| Panel hover | `#252930` |
| Elevated surface | `#292D34` |
| Border | `#2A2E35` |
| Primary text | `#E6E8EB` |
| Secondary text | `#A0A5AE` |
| Muted text | `#969DA8` |
| Violet accent | `#B18AF0` |
| Success / warning / danger / info | `#73C991` / `#E6B86C` / `#E17B7B` / `#82B8E8` |

Type is Manrope for interface text and IBM Plex Mono for paths, app IDs, Steam IDs and log values.
The font scale is 12/13/14/16/20/24, spacing is 4/8/12/16/20/24/32, and corner radii are 4/6px.
The UI has no gradients, glow, glass effects or decorative motion. Linux CI exports the launcher scenes as real PNG snapshots using Rune's headless `--snap` mode. The scenes are explicitly preview-only: they contain no real account, game, friend, lobby, activity, or log data.

## Native Rust launcher

The desktop entry point is `launcher/native/src/main.rs`. `app.rs` implements the Rune application
and its views; `service.rs` is the task boundary to the existing `sapie-core` crate in
`launcher/core`. The native frontend links the Rust core directly. It does not use the C ABI bridge.

| Surface | Connected behavior |
| --- | --- |
| Sign in | Real server login; token is stored by the core in the OS credential store |
| Home | Featured game selected from saved activity, Jump Back In, Favorites and Your Games shelves; empty state with Add Game and Library actions |
| Library | Responsive 2:3 cover grid, All/Recently Played/Favorites/Installed filters, search, sorting, Grid/List views, right-side selected-game inspector, local user-selected covers and real installation state |
| Add game | Native executable picker and inspection; local executable import works without a server login, App ID or neighbouring Steam API library |
| Game details | Wide artwork-led hero, Steam App ID editor, deferred Install SAPIE action, Play after configuration, repair, restore original library, remove, launch arguments and Linux preload |
| Friends | Server-backed list, send request, remove friend and block |
| Requests | Server-backed incoming/outgoing requests, accept, decline and cancel |
| Blocked | Server-backed list and unblock |
| Lobbies | Server-backed lobby list and join only when the server marks it joinable |
| Activity | Authenticated stat records, achievement totals, and real achievement rows |
| Settings | Update channel, reduced-motion preference, account sign-out and data-folder access |
| Logs / About | Local operation log and build/platform information |

A custom cover is a path to a user-owned local image, not an imported or downloaded game asset.
PNG, JPEG, WebP, BMP and GIF files up to 32 MiB are supported. A missing custom file falls back to
the deterministic AppID monogram where an actual App ID is available.

The launcher performs network and filesystem operations away from the UI thread. Loading, empty,
error, offline and missing-executable states are distinct. When the server is unreachable, the cached
local library remains available; server-backed actions report the failure rather than displaying
sample content. The Home landing page features the latest saved game launch when available, followed by Jump Back In, Favorites and Your Games shelves. The UI has a minimum window size of 860×560, supports resizing and uses native
window scaling. Keyboard navigation and semantic accessibility roles are provided by Rune's UI tree and native runtime. No non-essential animated transitions are used, so reduced
motion is respected by default; the preference is persisted for future animated surfaces.

### Native platform and credential handling

- `rfd` opens the platform's native file picker. Linux builds use the XDG desktop portal backend.
- `sapie-core::platform::SystemPlatform` owns per-user application paths, process creation and the
  OS credential-store implementation.
- The sign-in password is not persisted. The session token is held in the OS credential store.
- On launch, the core writes the game token file with Unix mode `0600`; Windows uses the core's
  owner-only ACL implementation.
- A per-user file lock prevents multiple launcher processes from using the same state concurrently.
- Open-folder actions use the operating system's file manager.

The launcher currently does not implement the earlier launcher specification's tray menu, deep-link registration,
Windows jump-list/taskbar progress, or platform installer flows. These are not shown as live controls.
The release workflow builds portable executable archives; AppImage, deb, Flatpak, MSI and NSIS
packaging require a separate native packaging pass.

The reasoning behind the shared palette, type and motion is in `design/identity.md`. Copy for shared
surfaces is in [identity surface copy](SURFACES.md).

## Build

```sh
cd launcher && cargo test
cd launcher/native && cargo check
cd launcher/native && cargo test
cd launcher/native && cargo fmt --check
cd launcher/native && cargo clippy --all-targets -- -D warnings
cd launcher/native && cargo build --release
cd web && npm ci && npm run build && npm test
```

See `docs/BUILD.md` for Linux development packages, Windows MSVC prerequisites and CI coverage.
