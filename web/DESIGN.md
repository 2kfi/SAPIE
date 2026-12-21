# SAPIE Store UI

The browser WebUI is the Store surface for a SAPIE server. It is not a browser version of the desktop launcher and must not reproduce the launcher's Home, Library, Friends, Settings, social tools or application shell.

## Product boundary

The Store is a read-only catalog browser with direct package downloads.

- Browse games published in the connected server's library.json.
- Read only metadata, artwork and screenshots declared for each published game.
- Show actual package entries, their kind, required/optional status, archive format and declared size.
- Download the published archive files directly from the server.
- Show honest empty, loading, unavailable and missing-metadata states.

The web Store does not install or extract packages, verify downloaded content, register games in a local library, launch executables, or manage a user's local installation. Those operations belong to the native SAPIE launcher. Do not add fake Play, Install, Add to Library, account, friend, lobby or settings controls here.

## Data contract

The Store uses the public read-only routes described in docs/REMOTE-GAME-LIBRARY.md:

- GET /api/v1/library returns the versioned catalog.
- GET /api/v1/library/{game-id}/metadata.json returns the published game metadata.
- Other declared artwork and package paths are fetched from /api/v1/library/{relative-path}.

No user session or admin token is needed for the published catalog. Keep every path relative to the catalog or game directory, reject traversal and unsafe segments, and encode each URL path segment separately. The server is the authority for which files are published.

Display only data actually present in catalog and metadata. Never invent cover art, prices, ratings, review counts, release dates, download counts, player activity or availability claims. A missing poster gets a neutral unavailable-art tile. Missing metadata remains absent or is explicitly marked as unavailable.

Package links must target the actual installation.artifacts[].file path. Use the declared archive.format and archive.size_bytes. The server streams the file as an attachment and supports range requests. Do not implement browser installation or a second package-download protocol.

## Visual direction

Use the current SAPIE identity from design/identity.md and design/tokens.css:

- Dark charcoal application background and quiet near-black navigation surface.
- Violet accent used sparingly for active Store context, focus and download affordances.
- Use the shared interface and machine-value font tokens.
- Compact desktop-launcher density, restrained separators, small radii and artwork-first browsing.
- A narrow SAPIE top bar with a single Store context. Do not reproduce the desktop launcher's full navigation.

Avoid marketing-page hero layouts, generic admin dashboards, glass effects, decorative gradients, neon glow, giant rounded cards and excessive purple controls. On wide screens, use a browsable cover grid with a focused details/package pane; collapse the inspector below the grid on smaller screens. Keep the catalog usable with keyboard and touch input.

## Interaction and accessibility

- Catalog refresh must make a real catalog request.
- Search filters the loaded published titles by name or game ID.
- Selecting a game fetches its metadata and exposes real download links.
- Use buttons for in-page selection and anchors for actual file downloads.
- Provide meaningful accessible names, visible focus, alt text and reduced-motion support.
- Keep the interface read-only apart from selecting, searching, refreshing and downloading published files.
