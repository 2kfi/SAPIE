# Native launcher preview environment

CI's Rune PNG captures use a deterministic, populated preview profile rather than rendering only empty-state screens.

## Preview library

The preview contains these seven real Steam AppIDs:

| Game | Steam AppID |
| --- | ---: |
| Call of Duty: Modern Warfare 3 (2011) | 42680 |
| Stardew Valley | 413150 |
| Call of Duty (2003) | 2620 |
| Just Cause 2 | 8190 |
| Far Cry 6 | 2369390 |
| Bread & Fred | 1607680 |
| Hypnospace Outlaw | 844590 |

Before Linux CI captures the populated scenes, it runs the native launcher's `--prefetch-preview-metadata` command. That command invokes the same credential-free Steam Storefront and Wikidata providers, parsers, disk cache and validated artwork downloader as the production launcher. It reports which AppIDs returned a provider title and fails when fewer than five of the seven games have usable metadata. A provider failure for an individual title is logged; the executable-derived title remains the fallback.

The preview uses real provider artwork where the public providers return a supported image. It does not package copied game images or manufacture artwork. Missing assets continue to use the launcher's AppID monogram.

## Social preview

The account shown in the preview is **2kfi**. The Friends page includes:

- **Loqman** — online, with Bread & Fred rich presence and an invite-capable preview lobby.
- **James** — offline, with no invented rich presence or connection address.

Requests, blocked accounts and a joinable lobby are also seeded so their full UI branches are visible.

These are API-shaped test responses, not records inserted into a real SAPIE account. In preview mode the existing UI actions mutate an isolated in-memory response model: send/accept/decline/cancel requests, block/unblock/remove friends, send an invite and join a lobby. This exercises the same presentation and action dispatch paths without credentials, a test server, or writes to a real account. The production path remains authenticated and calls the actual SAPIE server.

## Safety and isolation

- CI sets `XDG_DATA_HOME` to a disposable workspace directory. Metadata records and downloaded artwork therefore cannot enter a developer's profile. The prefetch command refuses to run unless this variable is explicitly set.
- Placeholder executable/library files exist only to exercise the installed/readiness presentation branches. They are not game binaries, cannot be launched, and are stored under the operating system's temporary directory for preview snapshots.
- Preview game actions never execute placeholder files. Play records local preview activity; install, repair, restore and remove are disabled.
- Normal signed-out and empty-library scenes remain in the capture matrix to preserve empty-state regression coverage.
- No sample games, friends or invented activity are written to a production profile or returned by production API calls.

## CI scenes

The `sapie-rune-ui-pngs` artifact includes populated Home, Grid/selected/List Library, Friends, Requests, Blocked, Lobbies and game-detail states for Modern Warfare 3, Far Cry 6, Bread & Fred and Hypnospace Outlaw, alongside the signed-out and empty Home/Library regression scenes. Runtime tests cover seeded game IDs, actual presence values, social state mutations and the preview Play guard.
