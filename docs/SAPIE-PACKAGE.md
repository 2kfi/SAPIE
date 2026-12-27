# SAPIE-package administrator guide

SAPIE-package is the server-side publishing utility for the SAPIE Remote Game Library. Run it on the machine that has the game source files and access to the server's published library volume. It is independent of the graphical launcher.

The executable is built with sapie-server and included in the SAPIE server container as /usr/local/bin/SAPIE-package. It does not expose an upload endpoint and does not copy files through the launcher. It stages, validates and publishes directly to the configured library filesystem.

## Installation and configuration

Build from the repository:

    cd server
    go build -o SAPIE-package ./cmd/sapie-package

Configuration is available through flags and environment variables:

| Setting | Flag | Environment | Default |
|---|---|---|---|
| Working project root | --work-dir | SAPIE_PACKAGE_WORKDIR | ./sapie-package-work |
| Published library root | --library-dir on publish | SAPIE_LIBRARY_DIR | ./game-lib |
| Maximum compressed base size | --max-part-size | — | 2GiB |
| Archive format | --format on build-base | — | tar.gz |

The first schema version only publishes tar.gz. Each base archive is independently extractable and must be no larger than 2,147,483,648 bytes after compression.

For Docker deployments, the server and CLI share /data/game-lib, inside the persistent data volume. Run the CLI in the container with the volume mounted, or build the standalone binary and point --library-dir at that same mount. The working directory is private staging data; it must not be placed under the published library root.

## Working directory

A project is created under sapie-package-work/{game-id}/:

    sapie-package-work/
    └── 123456/
        ├── source/                 # Imported source files, never publicly served
        ├── metadata_art/           # Artwork copied into the final package
        ├── artifacts/              # Built TAR.GZ files
        ├── manifests/              # Per-artifact write manifests
        ├── package-config.json     # Editable project configuration
        └── dist/                   # Optional local built output

A six-digit ID is stored and handled as a string. Empty/reserved IDs are not added to the public catalog. Supported source inputs are an existing directory, ZIP, TAR, or TAR.GZ. EXE/MSI installers, 7z/RAR archives and ISO images are not parsed. Extract those with their vendor-supported tooling first, then import the resulting directory. Import rejects traversal, symlinks, special files, excessive file counts and archives with excessive expanded size.

## Typical workflow: single-package Steam game

    SAPIE-package init --id 123456 --name "Call of Duty: Modern Warfare 3" --source ./mw3-installed/

    SAPIE-package metadata set --id 123456 --release-date 2011-11-08 --steam-appid 42680 --developer "Infinity Ward" --developer "Sledgehammer Games" --publisher "Activision" --genre Action

    SAPIE-package art add --id 123456 --poster ./art/poster.webp --header ./art/header.webp --logo ./art/logo.png --icon ./art/icon.png --screenshot ./art/screenshot-001.webp --description ./art/description.md

    SAPIE-package build-base --id 123456 --max-part-size 2GiB
    SAPIE-package build --id 123456
    SAPIE-package validate --id 123456
    SAPIE-package publish --id 123456 --library-dir /data/game-lib

Non-Steam games are supported without a Steam App ID:

    SAPIE-package init --id 654321 --name "Standalone Game" --source ./standalone/
    SAPIE-package metadata set --id 654321 --non-steam --developer "Example Studio"
    SAPIE-package build-base --id 654321
    SAPIE-package publish --id 654321 --library-dir /data/game-lib

When is_steam_game is true, game.steam.appid is required. When it is false, the steam object is omitted.

The metadata command also exposes the remaining schema-backed fields:

    SAPIE-package metadata set --id 123456 \
      --category "Single-player" --category "Steam Achievements" \
      --platform Windows --platform Linux --game-mode "Co-op" \
      --short-description "A concise summary." --age-rating "PEGI 12" \
      --official-website https://example.com/game \
      --system-requirements ./system-requirements.json \
      --metadata-source "steam|https://store.steampowered.com/app/123456/|2026-12-21T07:00:00Z"

`--metadata-source` is repeatable and records provenance; its format is `provider|URL|retrieved-at` with an RFC3339 timestamp. `--system-requirements` reads a JSON object from the specified file. The CLI records metadata manually; it does not fetch or normalize external provider data.

## Per-build compatibility profiles

Author one compatibility profile for each exact game build that SAPIE tests. Profiles are published in `metadata.json`, not in a separate, untracked sidecar. They include the executable SHA-256, the artifact ID containing those bytes, architecture and OS, interface versions, feature evidence, per-area statuses, limitations and reproduction steps.

After `build-base` has generated its artifact write manifest, use:

    SAPIE-package compatibility set --id 123456 --profile ./compatibility-profile.json
    SAPIE-package build --id 123456
    SAPIE-package validate --id 123456

The CLI replaces an existing profile with the same `profile_id` or adds a new one. The package validator checks that the executable path and SHA-256 match the selected artifact's write manifest. Read [COMPATIBILITY-PROFILES.md](COMPATIBILITY-PROFILES.md) for the JSON contract and status rules.


## Multi-part base games

build-base walks source files in lexicographic relative-path order and assigns whole files to package parts using a deterministic greedy size estimate. Individual files are never split. The compressed size of every generated archive is checked after compression. If one file or one package compresses above the configured limit, the build fails with the affected file/artifact; it does not create an arbitrary byte-split archive.

    SAPIE-package build-base --id 123456 --max-part-size 2GiB

The generated artifacts are named game-package-001.tar.gz, game-package-002.tar.gz, and so on. Their IDs are base-001, base-002, etc. Each has a separate manifests/base-00N.files.json. Rebuilding stages the replacement archive/manifest set first, preserves addon/patch artifacts, and only switches the working project to the replacement set after the new files are ready.

A game with one package remains a valid one-artifact game. It does not need placeholder parts or empty addon/patch records.

## Addons and patches

An addon can be downloaded before the base game is installed; the install dependency holds it until the game is installed:

    SAPIE-package add-addon --id 123456 --artifact addon-001 --source ./addon-maps/ --destination zone/maps --requires game:installed

A patch can be downloaded early but wait for both the base game and addon. Use explicit source-to-destination steps when an archive has multiple install roots:

    SAPIE-package add-patch --id 123456 --artifact patch-001 --source ./patch-payload/ --step payload/root=. --step payload/maps=zone/maps --requires game:installed --requires artifact:addon-001:installed --overwrite

Install prerequisites use game:installed or artifact:ID:installed, combined as an all group by repeatable --requires. Download prerequisites are configured independently with repeatable --download-requires artifact:ID:verified. For example, a patch can declare --download-requires artifact:addon-001:verified while keeping --requires game:installed --requires artifact:addon-001:installed. Download dependencies gate only scheduling of the dependent archive; installation dependencies gate only extraction. The metadata uses objects with artifact_id and status fields, and v1 accepts only the verified download status. The packager validates missing artifact references and cycles in both graphs. Install metadata may also express nested all and any conditions. The CLI does not accept arbitrary scripts or expression evaluators.

--overwrite is explicit. It is intended for patch packages that intentionally replace existing files. Each artifact receives a write manifest containing normalized output path, archive member path, file type, size, SHA-256 and mode. The validator compares actual TAR members to that manifest and checks output-path conflicts. A malformed manifest is always rejected. At runtime, if a legacy server returns 404 for a write manifest, the launcher first verifies the archive hash and size, scans the TAR.GZ to synthesize a manifest, and installs that artifact alone in a sequential batch. It rejects traversal, links, special files, duplicate entries, unmapped payload files and expanded-size/file-count limit violations during this fallback.

## Build, validate and publish

build writes a complete game directory outside the public library and creates package-receipt.json:

    SAPIE-package build --id 123456 --output ./dist/123456
    SAPIE-package validate --id 123456 --output ./dist/123456

The build receipt records the game ID, metadata SHA-256, artifact sizes/hashes and write-manifest paths. The catalog and metadata are validated against the embedded versioned JSON Schemas used by both the server and CLI.

Publish validates the built directory again, stages all game files under a hidden temporary name inside the library volume, validates the staged copy, then renames the finished game directory into place. Only after the directory is complete does it atomically replace library.json. Existing games are preserved unless an explicit update is requested:

    # First publication; duplicate IDs fail.
    SAPIE-package publish --id 123456 --library-dir /data/game-lib

    # Replace an existing game with the same ID and increment the catalog revision.
    SAPIE-package publish --id 123456 --library-dir /data/game-lib --update

A failure before the catalog swap leaves the prior catalog visible. A fully copied but unadvertised directory may remain only in the event of a process crash between the game-directory rename and the catalog update; it is not visible to clients until the index is updated. Remove such orphan directories only after confirming that they are not referenced by library.json.

## Public package layout

    game-lib/
    ├── library.json
    └── 123456/
        ├── metadata.json
        ├── metadata_art/
        │   ├── poster.webp
        │   └── description.md
        ├── game-package-001.tar.gz
        ├── game-addon-001.tar.gz
        ├── patch-001.tar.gz
        └── manifests/
            ├── base-001.files.json
            ├── addon-001.files.json
            └── patch-001.files.json

The package receipt is kept with the published game tree as publisher evidence but is not a public downloadable artifact.

## Schemas

The canonical v1 JSON Schema files are under server/internal/schema/schemas/:

- library-v1.schema.json: public catalog, six-digit string IDs, revision and metadata/poster paths.
- metadata-v1.schema.json: game identity, Steam/non-Steam identity, provider sources, artwork assets, artifacts, dependencies and extraction destinations.
- artifact-files-v1.schema.json: artifact ID plus safe output/archive paths, file sizes, SHA-256 values and modes.
- package-receipt-v1.schema.json: build receipt with metadata and artifact hashes.

The server embeds and validates these schemas before serving the catalog/manifests. The CLI uses the same embedded schemas and then performs semantic checks that schemas alone cannot express, including file existence/hash matching, dependency references/cycles, TAR member matching and base output conflicts.

## Security and operational notes

- Do not place original source directories or working projects under the public library root.
- ZIP/TAR import rejects absolute/parent paths, links and special archive entries. Imported directories reject symlinks and nonregular files.
- Generated archive entries contain complete files; no arbitrary byte-splitting is used.
- Validate every package before publication. The server checks manifest schema, path allowlists, and declared file sizes; the launcher verifies downloaded archive/artwork bytes against published SHA-256 values.
- The server does not execute commands or scripts from metadata and does not perform installation.
- Back up game-lib/ separately from sapie.db. The library is content storage.

## Current limitations

- Only tar.gz is emitted and accepted as a distribution artifact. ZIP and TAR are import formats, not published runtime formats.
- EXE/MSI installers, 7z/RAR and ISO sources must be extracted externally before import. The tool does not silently claim to parse them.
- Metadata provider retrieval/normalization is not yet integrated into SAPIE-package; metadata and source provenance are authored manually. Existing launcher metadata providers remain separate. The generated manifest uses `installation.game_root: "${GAME_ROOT}"`; adding a Markdown description with `art add --description` creates both the `metadata_art.assets.description` descriptor and matching `game.description_path`.
- Publication uses the server's shared filesystem volume; it does not upload to an arbitrary remote host over HTTP/SFTP. Run the tool on the server or a host with the same mounted storage.
- The launcher separates download and install operations. Required base packages and selected optional artifacts download concurrently when their download dependencies permit it. Download dependencies gate downloading only and are satisfied only after the prerequisite is verified. For required base packages, the launcher validates every available write manifest and batches only artifacts with disjoint normalized output paths; up to four independent archives can be extracted concurrently. File placement and transaction finalization remain serialized so receipts and rollback journals have a single writer. Overlapping output paths are deferred to a later sequential batch. A valid server manifest is preferred; if it is unavailable (404), the launcher synthesizes one from the already-verified TAR.GZ and schedules that artifact alone. A malformed manifest is rejected. After the base game is installed, the user selects its main executable inside the managed install directory to register it in the ordinary SAPIE Library. Registered remote games use the existing favorites, launch options, last-played and Play flow, with executable containment checks.
- The launcher persists per-artifact download/install states and byte counts, resumes partial HTTP range downloads, verifies SHA-256 before install, and recovers interrupted installation transactions. Multi-step extraction is supported. The Remote Store provides a confirmed uninstall action that uses local install receipts to remove only files whose current size and SHA-256 still match the package output and restores pre-install backups. Modified files are left untouched; an incomplete uninstall keeps the game registered, retains its receipts and recovery backups, and allows the user to fix those files and retry. A completed uninstall unregisters the game and clears install state. Downloaded archives remain cached for reinstall.
