# Native launcher preview environment

CI's Rune PNG captures use a deterministic, populated preview profile rather than rendering only empty-state screens.

## Preview library

The preview contains these nine real Steam AppIDs:

| Game | Steam AppID | Fixture state |
| --- | ---: | --- |
| Call of Duty: Modern Warfare 3 (2011) | 42680 | Installed/configured |
| Stardew Valley | 413150 | Installed/configured |
| Call of Duty (2003) | 2620 | Not installed |
| Just Cause 2 | 8190 | Installed/configured |
| Far Cry 6 | 2369390 | Not installed |
| Bread & Fred | 1607680 | Installed/configured |
| Hypnospace Outlaw | 844590 | Installed/configured |
| Jazzpunk: Director's Cut | 250260 | Not installed |
| Cruelty Squad | 1388770 | Installed/configured |

The fixtures intentionally mix newer and older releases, well-known games and niche indie titles, favorites and non-favorites, and installed/configured records with missing executables. Installed files are inert placeholders, never actual game binaries.

Before Linux CI captures the populated scenes, it runs the native launcher's `--prefetch-preview-metadata` command. That command calls the same credential-free Steam Storefront and Wikidata providers, parsers, disk cache and validated artwork downloader as the production launcher for **all nine AppIDs**. It fails if fewer than six titles return usable provider metadata. Each provider result and error is logged, and the report is uploaded as the `sapie-live-game-metadata` CI artifact. The report includes the seeded title, AppID, provider-returned title, provider IDs, advertised artwork count, successfully cached artwork-file count and per-provider errors.

The preview uses actual provider artwork where the public providers return a supported image. It does not package copied game images or manufacture artwork. Missing assets continue to use the launcher's AppID monogram.

## Social preview

The account shown in the preview is **2kfi**. The Friends page includes:

- **Loqman** — online, with Bread & Fred rich presence and an invite-capable preview lobby.
- **James** — offline, with no rich presence or connection address.

Requests, blocked accounts and a joinable lobby are also seeded so their full UI branches are visible. Online/offline rendering is driven by the same numeric `persona_state` values used by the server response contract.

These are API-shaped test responses, not records inserted into a real SAPIE account. Preview interactions are exercised through Rune pointer input against the actual rendered controls. Tests send and accept friend requests, invite and block Loqman, remove James and join the Bread & Fred lobby, then assert the resulting response state. The isolated in-memory adapter uses the same UI action dispatch path while deliberately avoiding credentials, a live test server and writes to a real account. The production path remains authenticated and calls the actual SAPIE server.

## Safety and isolation

- CI sets `SAPIE_PREVIEW_DATA_DIR` to an absolute, disposable workspace directory. Metadata records and downloaded artwork therefore cannot enter a developer's profile. The prefetch command refuses to run unless this dedicated variable is explicitly set; snapshot mode never infers a data directory from the platform's normal user profile.
- Snapshot mode is detected before launcher initialization. It does not acquire the normal per-user launcher lock, load the user's saved launcher state, read the OS keychain, or read the launcher log. Preview metadata is loaded only from `SAPIE_PREVIEW_DATA_DIR` and never from AppData or the normal XDG profile.
- Sign-in/out, executable inspection/add, update checks, profile-folder access and metadata recache are disabled in preview mode. Preferences, favorites, launch history and custom-cover selection change only fixture state in memory. Friend/lobby actions mutate only the in-memory API-shaped preview response.
- Placeholder executable/library files exist only to exercise installed/readiness presentation branches. They are non-executable data files under the operating system's temporary directory. Preview Play records local fixture activity and never invokes a process.
- Normal signed-out and empty-library scenes remain in the capture matrix to preserve empty-state regression coverage.
- No sample games, friends or invented activity are written to a production profile or returned by production API calls.

## CI scenes

The `sapie-rune-ui-pngs` artifact includes populated Home, Grid/selected/List Library, Friends, Requests, Blocked, Lobbies and individual game-detail scenes for all nine games, alongside signed-out and empty Home/Library regression scenes. Runtime tests cover all seeded AppIDs, mixed installed/uninstalled state, live metadata coverage, numeric online/offline presence, pointer-driven library selection/favorites/filters/sorting/Grid-List switching, game Play/readiness, friend/request/block/invite actions and lobby joining.
