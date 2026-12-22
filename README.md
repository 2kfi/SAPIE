# SAPIE

<p align="center">
  <strong>Your old games. Your server. Another round.</strong><br>
  A self-hosted online backend for supported legacy Steam games.
</p>

<p align="center">
  <a href="https://github.com/2kfi/SAPIE/releases/latest"><img src="https://img.shields.io/github/v/release/2kfi/SAPIE?label=latest%20release" alt="Latest release"></a>
  <a href="https://github.com/2kfi/SAPIE/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/2kfi/SAPIE/ci.yml?branch=dev-client&label=CI" alt="CI status"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/2kfi/SAPIE" alt="License"></a>
</p>

**SAPIE (Steam API Emulator)** is a non-commercial, self-hosted compatibility project that gives supported older PC games an online layer you can run yourself. It recreates the Steam-facing services a game expects, then connects players through a SAPIE server instead of relying on the original Steam online backend.

The goal is simple: **keep older games playable with your friends, on infrastructure you control.**

SAPIE is actively developed. Compatibility is game-specific, and not every Steam game or online feature is supported yet. It is not affiliated with, endorsed by, or connected to Valve or Steam.

## What SAPIE does

SAPIE is made of four pieces that work together:

| Part | What it does |
| --- | --- |
| **Desktop launcher** | Finds and configures your game, installs the matching SAPIE compatibility library, keeps the original library backed up, and launches the game. |
| **Game-side library** | A Goldberg-derived Steam API compatibility layer that handles supported game calls and communicates with your SAPIE server. |
| **SAPIE server** | A Go server with SQLite storage for accounts, identity, presence, friends, lobbies, achievements, stats, and game traffic. |
| **Web interface** | A browser-based interface for signing in, registering when enabled, managing friends, and viewing lobbies and account information. |

### Main features

- **Your own accounts:** create SAPIE accounts with server-assigned SteamIDs.
- **Friends and presence:** friend requests, online status, invites, blocking, and friend management.
- **Lobbies:** create, browse, join, and invite friends to game sessions.
- **Achievements and stats:** store and retrieve supported game achievements and statistics.
- **Peer networking:** direct UDP traffic when a peer route is available, with server relay fallback.
- **A real game library:** add installed games, inspect detected details, repair or restore the original game library, and launch from one place.
- **Optional remote game library:** host an operator-managed catalog of game packages for the launcher.

The launcher and game-side library do the platform-specific work. The server owns account identity and shared online state.

## Platform support

The current build matrix covers:

| Component | Targets |
| --- | --- |
| Desktop launcher | Windows x64, Linux x64, Linux ARM64 |
| Game-side compatibility libraries | Windows x86/x64, Linux x86/x64/ARM64 |
| Game API variants | Legacy and modern Steam interface eras |
| Server | Windows and Linux, x86, x64, and ARM64 builds |

That is ten game-side library variants across the five platform targets and two interface eras. The exact game compatibility still depends on what each title uses.

## Get started

### 1. Download SAPIE

Get the latest release from the **[SAPIE Releases page](https://github.com/2kfi/SAPIE/releases/latest)**.

For the simplest setup, download the full server bundle for the machine that will host your SAPIE server. The bundle includes the server, launcher, game-side libraries, and web UI.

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

The default ports are:

| Port | Purpose | Default address |
| --- | --- | --- |
| TCP 47584 | SAPIE game protocol | All network interfaces |
| 8081 | Web UI and user API | All network interfaces |
| 8080 | Admin API | 127.0.0.1 only |

The first start generates an admin token and prints it in the server log. It is saved in the database for later restarts, so keep the token private.

### 3. Create your accounts

Open **http://127.0.0.1:8081** on the server itself, or use **http://<server-ip>:8081** from another device on your network.

Create the accounts you need, then restart the server without `--allow-register` to turn public registration off again:

```bash
./sapie-server
```

### 4. Add and launch a game

Start `launcher/sapie-launcher` (or `launcher/sapie-launcher.exe` on Windows), sign in using your SAPIE server address, and add a game by selecting its installed executable.

Review the detected platform, interface era, and AppID before adding it to your library. The launcher installs the matching compatibility library, keeps an original backup, and gives you a Play action from your library.

For the full walkthrough and manual setup, see the **[Quickstart guide](docs/QUICKSTART.md)**.

### Docker

You can also build and run the server with Docker Compose from the repository root:

```bash
docker compose up --build
```

The Compose setup keeps its data in the persistent `sapie-data` volume. Account registration is disabled by default; see the Quickstart and server options before inviting other players.

## Important security notes

- Registration is **off by default**. Enable it only while creating accounts, then disable it again.
- The admin API listens on `127.0.0.1:8080` by default. Keep it private and do not expose it through your reverse proxy.
- The web UI uses plain HTTP by default. Session tokens can be read by someone able to observe that network traffic. Use a TLS reverse proxy on networks you do not fully trust.
- The game protocol uses TCP port `47584`. It is not an HTTP endpoint, so opening it in a browser will not work.

Read the **[Security guide](docs/SECURITY.md)** before exposing a server beyond a trusted local network.

## Compatibility and current status

SAPIE is still under active development. The presence of a feature in the code does not mean every game, operating system, or network configuration has been verified with a real game session.

When reporting compatibility, include the game title and build, operating system, CPU architecture, SAPIE version, server setup, and the exact behavior you observed. Be clear about what worked and what you could not verify. Please do not upload game files, account passwords, session tokens, or admin tokens.

## Contributing

**Contributions are welcome.** Bug reports, compatibility reports, test cases, documentation improvements, and code contributions are all useful.

A good contribution starts with a clear problem and a reproducible report. For a bug or compatibility issue, include:

- The game and game build, plus the operating system and architecture.
- The SAPIE version and whether you used a packaged or source build.
- Steps to reproduce, expected behavior, and actual behavior.
- Relevant logs with passwords, session tokens, and admin tokens removed.

For code contributions:

1. Branch from `dev-client`.
2. Open your pull request against `dev-client`. It is the default development and integration branch.
3. Keep the change focused and explain the reason for it.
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
| [License](LICENSE) | License text for the project components covered by it. |

---

**Have a game you want to bring back online?** Open an issue with its details and what you have tested: [github.com/2kfi/SAPIE/issues](https://github.com/2kfi/SAPIE/issues).