# Standalone and offline launcher mode

The SAPIE desktop launcher can be used as a local game library without running or connecting to a SAPIE server.

## What works without a server

- Open SAPIE directly into the local game library.
- Add an already-installed game by selecting its executable.
- Keep local game entries, launch arguments, favorites, and launcher preferences on this device.
- Launch a local game directly, without a SAPIE account or session token.
- Continue using local metadata and artwork that have already been cached.

Signing in is optional. The account menu exposes **Connect to SAPIE** when the launcher is in local mode. The sign-in screen also offers **Continue offline**.

## What still needs a SAPIE server

The following features are server-backed and are not provided by standalone mode:

- Accounts and shared identity.
- Friends, presence, invitations, lobbies, and activity synchronization.
- The Remote Store catalog, remote game downloads, and package installation.
- SAPIE-backed Steam API operations that require a server session.

Metadata providers and update checks also need network access, although previously cached local metadata remains available offline.

## Launch behavior

For a local game, the launcher uses the SAPIE integration path when the game is configured and a local SAPIE session token is available. Otherwise, it starts the selected executable directly with the saved launch arguments and platform-specific preload setting. The direct-launch path does not create or require a SAPIE session-token file; it also removes an old SAPIE client-token file left by a previous online launch.

Direct process launch does not make server-backed Steam API calls available. A game that currently has the SAPIE compatibility library installed may still load that library, but this local launch does not provide a SAPIE session token. Account, lobby, presence, and other server-dependent behavior will therefore not work. To return a configured game to its original Steam API library, use **Restore original library** in that game's management screen.

SAPIE does not install or supply the game itself in standalone mode. The user must already have a local game installation and select its executable.

## Quick start

1. Launch `sapie-launcher` (Linux) or `sapie-launcher.exe` (Windows).
2. Select **Add game** and choose an installed game's executable.
3. Open the game in the library and select **Play**.

No server setup or account creation is needed for this local workflow. To use shared online features later, open the account menu, choose **Connect to SAPIE**, and sign in to a server.
