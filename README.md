# SAPIE

<p align="center">
  <strong>Your games. Your server.</strong><br>
  <sub>Old Steam games, no Steam client.</sub>
</p>

<p align="center">
  <a href="https://github.com/2kfi/SAPIE/releases/latest"><img src="https://img.shields.io/github/v/release/2kfi/SAPIE?label=latest%20release" alt="Latest release"></a>
  <a href="https://img.shields.io/github/actions/workflow/status/2kfi/SAPIE/ci.yml?branch=dev-client"><img src="https://img.shields.io/github/actions/workflow/status/2kfi/SAPIE/ci.yml?branch=dev-client&label=CI" alt="CI status"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/2kfi/SAPIE" alt="License"></a>
</p>

**SAPIE (Steam API Emulator)** is a non-commercial, self-hosted Steam API compatibility project for older PC games you already own. It gives supported games an online backend you control, so you can keep playing with friends without depending on the Steam client and the original online services.

The goal is straightforward: **keep older games playable, and put the server back in the hands of the people playing them.**

SAPIE is an independent project. It is not affiliated with, endorsed by, or connected to Valve or Steam. Compatibility is game-specific; not every Steam game or online feature is supported.

## What SAPIE is

SAPIE combines four parts:

| Component | Purpose |
| --- | --- |
| **SAPIE Launcher** | A native desktop app for adding games, detecting the required platform and interface era, installing the matching compatibility library, and launching or restoring the game. |
| **Game-side library** | A Goldberg-derived Steam API compatibility layer that handles supported game calls and connects the game to your SAPIE server. |
| **SAPIE Server** | A Go server with SQLite storage for accounts, identity, presence, friends, lobbies, achievements, stats, and supported game networking. |
| **SAPIE Web** | A browser interface for account access, friends, requests, blocks, and lobbies on your server. |

### What you get

- **Self-hosted accounts:** SAPIE accounts with server-assigned SteamIDs.
- **Friends and presence:** friend requests, online status, invites, blocking, and friend management.
- **Lobbies:** create, browse, join, and invite friends to game sessions.
- **Achievements and stats:** store and retrieve supported game achievements and statistics.
- **Peer networking:** direct UDP traffic when a peer route is available, with server relay fallback.
- **A desktop game library:** add installed games, inspect detected details, launch them, repair the SAPIE library, or restore the original game library.
- **Remote game library support:** an operator-managed catalog of game packages that the launcher can browse.

The server owns account identity and shared online state. The game-side library provides the compatibility layer, and the launcher handles local game setup.

## Screenshots

SAPIE's UI screenshots are not mockups. CI captures PNGs from the **real Rust/Rune desktop launcher renderer** and uploads them as workflow artifacts.

Every Linux native-launcher CI run that reaches the screenshot step publishes:

| Artifact | Contents |
| --- | --- |
| `sapie-rune-ui-pngs` | Full launcher PNG gallery: Home, Library, game details, Add Game, Friends, Requests, Lobbies, Settings, Logs, and more. |
| `sapie-rune-reference-viewport` | A focused set of key screens captured at 1344×756 for consistent review. |

**[Open SAPIE CI runs and download the latest PNG galleries](https://github.com/2kfi/SAPIE/actions/workflows/ci.yml)**. Open the latest run and look under **Artifacts** for the two names above.

## Platform support

The current build matrix covers:

| Component | Targets |
| --- | --- |
| Desktop launcher | Windows x64, Linux x64, Linux ARM64 |
| Game-side compatibility libraries | Windows x86/x64, Linux x86/x64/ARM64 |
| Game API variants | Legacy and modern Steam interface eras |
| Server | Windows and Linux, x86, x64, and ARM64 builds |

That is ten game-side library variants across five platform targets and two interface eras. A supported build target does not automatically mean every game has been tested on that platform.

## Get started

### 1. Download SAPIE

Get the latest release from the **[SAPIE Releases page](https://github.com/2kfi/SAPIE/releases/latest)**.

For the simplest setup, download the full server bundle for the machine that will host your SAPIE server. It includes the server, launcher, game-side libraries, and web UI.

### 2. Start your server

From the extracted bundle, start the server with registration enabled for initial account creation:

```bash
# Linux
./sapie-server --allow-register
```

```powershell
# Windows PowerShell
.\sapie-server.exe --allow-register
```

Default listeners:

| Port | Purpose | Default address |
| --- | --- | --- |
| TCP 47584 | SAPIE game protocol | All network interfaces |
| 8081 | Web UI and user API | All network interfaces |
| 8080 | Admin API | 127.0.0.1 only |

The first start generates an admin token and prints it in the server log. It is saved in the database for later restarts. Keep it private.

### 3. Create your accounts

Open **http://127.0.0.1:8081** on the server itself, or use **http://<server-ip>:8081** from another device on your network.

Create the accounts you need, then restart the server without `--allow-register` to turn public registration off again:

```bash
./sapie-server
```

### 4. Add and launch a game

Start `launcher/sapie-launcher` (or `launcher/sapie-launcher.exe` on Windows), sign in using your SAPIE server address, and add a game by selecting its installed executable.

Review the detected platform, interface era, and AppID before adding it to your library. The launcher installs the matching compatibility library, keeps an original backup, and lets you launch the game from your library.

For the full walkthrough and manual setup, see the **[Quickstart guide](docs/QUICKSTART.md)**.

### Docker

You can also build and run the server with Docker Compose from the repository root:

```bash
docker compose up --build
```

The Compose setup keeps its data in the persistent `sapie-data` volume. Account registration is disabled by default.

## Security notes

- Registration is **off by default**. Enable it only while creating accounts, then disable it again.
- The admin API listens on `127.0.0.1:8080` by default. Keep it private and do not expose it through your reverse proxy.
- The web UI uses plain HTTP by default. Session tokens can be read by someone able to observe that network traffic. Use a TLS reverse proxy on networks you do not fully trust.
- The game protocol uses TCP port `47584`. It is not an HTTP endpoint, so opening it in a browser will not work.

Read the **[Security guide](docs/SECURITY.md)** before exposing a server beyond a trusted local network.

## Compatibility and project status

SAPIE is under active development. A feature being implemented or covered by automated tests does not mean every game, operating system, or network configuration has been verified in a real game session.

When reporting compatibility, include the game title and build, operating system, CPU architecture, SAPIE version, server setup, and the exact behavior you observed. Be clear about what worked and what you could not verify. Do not upload game files, passwords, session tokens, or admin tokens.

## Contributing

**Contributions are welcome.** Bug reports, game compatibility reports, reproducible test cases, documentation improvements, and code contributions are all useful.

For a bug or compatibility report, include:

- The game and game build, plus the operating system and architecture.
- The SAPIE version and whether you used a packaged or source build.
- Steps to reproduce, expected behavior, and actual behavior.
- Relevant logs with passwords, session tokens, and admin tokens removed.

For code contributions:

1. Branch from `dev-client`.
2. Open your pull request against `dev-client`, the default development and integration branch.
3. Keep the change focused and explain the problem it solves.
4. Run the relevant checks and include the results in your pull request.
5. Update documentation when behavior or setup changes.

Do not push directly to `main-client` or create release tags as part of normal development. Release tags trigger the build and publishing workflow.

### Useful checks

Run the checks that match the area you changed:

```bash
# Go server
cd server && go test ./... && go vet ./...

# Shared Rust core
cd launcher && cargo test
cd launcher && cargo clippy --all-targets -- -D warnings

# Native desktop launcher
cd launcher/native && cargo test
cd launcher/native && cargo fmt --check
cd launcher/native && cargo clippy --all-targets -- -D warnings

# Web interface
cd web && npm ci && npm run build && npm test

# Keep protocol copies in sync
bash tools/check-proto-sync.sh
```

See the **[Build guide](docs/BUILD.md)** for platform dependencies and the full build matrix, and **[Contributing guide](docs/CONTRIBUTING.md)** for repository workflow details.

## Brand identity

SAPIE has an approved visual identity. The product voice is short and factual, with the public line **“Your games. Your server.”** The descriptor is **“Old Steam games, no Steam client.”**

The launcher identity uses the **Nested** keyhole-and-play mark direction, a Manrope wordmark, Manrope interface typography, IBM Plex Mono for machine values, a dark neutral interface, and a restrained violet accent. The brand is part of the product, not a placeholder theme.

- [Brand identity and usage rules](design/identity.md)
- [Branding implementation guide](AGENTS-BRANDING.md)
- [Identity sign-off and CI evidence](docs/verification/0.5-identity-gate.md)
- [UI design direction](AGENTS-UI.md)

## Project docs

| Document | Description |
| --- | --- |
| [Quickstart](docs/QUICKSTART.md) | Set up a server, create accounts, and connect a game. |
| [Build guide](docs/BUILD.md) | Build requirements, platform targets, and CI details. |
| [HTTP API](docs/API.md) | Server endpoints and account/social API. |
| [Protocol](docs/PROTOCOL.md) | Game client and server protocol. |
| [Security](docs/SECURITY.md) | Listener exposure, tokens, and TLS guidance. |
| [Game metadata](docs/METADATA.md) | Metadata and artwork providers. |
| [Remote game library](docs/REMOTE-GAME-LIBRARY.md) | Publish and serve an operator-managed game catalog. |
| [License](LICENSE) | License text and notices for the repository. |

---

Have a game you want to bring back online? **[Open an issue](https://github.com/2kfi/SAPIE/issues)** with the game details and what you tested.
