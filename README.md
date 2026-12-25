<p align="center">
  <img src="design/mark.svg" alt="SAPIE mark" width="72" height="72">
</p>

<h1 align="center">SAPIE</h1>

<p align="center">
  <strong>Your games. Your server.</strong><br>
  <sub>Old Steam games, no Steam client.</sub>
</p>

<p align="center">
  <a href="https://github.com/2kfi/SAPIE/releases/latest"><img src="https://img.shields.io/github/v/release/2kfi/SAPIE?label=latest%20release" alt="Latest release"></a>
  <a href="https://github.com/2kfi/SAPIE/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/2kfi/SAPIE/ci.yml?branch=dev-client&label=CI" alt="CI status"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/2kfi/SAPIE" alt="License"></a>
</p>

**SAPIE (Steam API Emulator)** is a non-commercial, self-hosted Steam API compatibility project for older PC games you already own. It gives supported games an online backend you control, so you can keep playing with friends without depending on the Steam client and the original online services.

SAPIE's goal: **keep the games you own playable, with or without a server.** The desktop launcher and local game library work standalone; a self-hosted SAPIE server is optional and enables shared online features.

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
- **A desktop game library:** add installed games, inspect detected details, launch them locally without a server, repair the SAPIE library, or restore the original game library.
- **Remote game library support:** an operator-managed catalog of game packages that the launcher can browse.

The server owns account identity and shared online state. The game-side library provides the compatibility layer, and the launcher handles local game setup. The launcher can also run in standalone mode: local game management and direct launch do not require an account or server. See the [standalone/offline launcher guide](docs/OFFLINE-LAUNCHER.md).

## Screenshots

These are real screenshots captured from the native Rust/Rune launcher by CI.

**Home**

![SAPIE Home](docs/screenshots/home.png)

**Game Library**

![SAPIE Game Library](docs/screenshots/library.png)

**Game Details**

![SAPIE Game Details](docs/screenshots/game-details.png)

**Friends**

![SAPIE Friends](docs/screenshots/friends.png)

[Browse the full CI screenshot gallery](https://github.com/2kfi/SAPIE/actions/workflows/ci.yml) for the remaining launcher screens and reference captures.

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

### 2. Optional: start your server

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

### 3. Optional: create your accounts

Open **http://127.0.0.1:8081** on the server itself, or use `http://your-server-ip:8081` from another device on your network.

Create the accounts you need, then restart the server without `--allow-register` to turn public registration off again:

```bash
./sapie-server
```

### 4. Add and launch a game

For **standalone local play**, skip the server and account steps above. Open the launcher, add an already-installed game's executable, then select **Play**. Sign in only when you need SAPIE's shared online features.

Start `launcher/sapie-launcher` (or `launcher/sapie-launcher.exe` on Windows). For server-backed features, sign in using your SAPIE server address. For standalone use, skip sign-in and add an installed game's executable directly.

Review the detected platform, interface era, and AppID before installing SAPIE's compatibility library. The launcher keeps an original backup, and you can still manage or restore that library later. Direct local launch does not require SAPIE's library or a server session.

For the full walkthrough and manual setup, see the **[Quickstart guide](docs/QUICKSTART.md)**.

### Docker

#### Use the published GHCR image

SAPIE publishes its server container to GitHub Container Registry:

```text
ghcr.io/2kfi/sapie-server:<tag>
ghcr.io/2kfi/sapie-server:latest
```

The [container publishing workflow](.github/workflows/build.yml) runs for `0.*` release tags and can also be started manually. After its `proto-sync` dependency succeeds, it builds the repository's `Dockerfile` and pushes the versioned image and `latest`. Ordinary branch pushes and pull requests do not publish an image.

Pull a specific release (replace `0.6.0` with the version you want):

```bash
docker pull ghcr.io/2kfi/sapie-server:0.6.0
```

Run it with a persistent data volume:

```bash
docker volume create sapie-data

docker run -d \
  --name sapie-server \
  --restart unless-stopped \
  -p 47584:47584/tcp \
  -p 8081:8081/tcp \
  -v sapie-data:/data \
  ghcr.io/2kfi/sapie-server:0.6.0
```

The web UI is available on port `8081`, and the game protocol uses TCP port `47584`. Registration is disabled by default. The admin API listens on container loopback `127.0.0.1:8080` and is not published by this command. The named volume stores the database, admin token, and game library.

#### Build from source with Docker Compose

To build the image from the checked-out source instead of pulling a published release, configure the deployment through `.env` (start from `.env.example`) and run this from the repository root:

```bash
cp .env.example .env
# Set SAPIE_ALLOW_REGISTER=true only while creating accounts.
docker compose up -d --build
docker compose logs -f sapie-server
```

The default web UI is published on `http://<server-host>:8081` and the game protocol on TCP port `47584`. Change the host bindings and published ports in `.env`. Registration is disabled by default; temporarily set `SAPIE_ALLOW_REGISTER=true` to create accounts, then set it back to `false` and run `docker compose up -d`.

The admin API listens on container loopback `127.0.0.1:8080` and is not published. The named `sapie-data` volume stores the database, admin token, and game library. `docker compose down` preserves it; `docker compose down -v` deletes it.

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

SAPIE's visual direction is documented and uses the public line **“Your games. Your server.”** The descriptor is **“Old Steam games, no Steam client.”**

The current repository assets include a keyhole-and-play mark and a Manrope wordmark. The SVG artwork is still marked provisional in the design files; it should not be described as final G1-approved artwork until that gate is complete.

- [SAPIE mark SVG](design/mark.svg)
- [SAPIE wordmark SVG](design/wordmark.svg)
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
