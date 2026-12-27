# Remote game library server

The Go server exposes a read-only HTTP view of a game library directory. It stores no launcher state and does not install games. Package creation, archive splitting and dependency-aware installation remain separate responsibilities of the package authoring tool and launcher.

## Storage

The directory passed to `--library-dir` is the library root. It contains `library.json` plus one directory per published six-digit game ID:

```text
game-lib/
├── library.json
└── 123456/
    ├── metadata.json
    ├── metadata_art/
    │   ├── poster.webp
    │   └── description.md
    ├── game-package-001.tar.gz
    └── manifests/
        └── base-001.files.json
```

The default is `./game-lib`. The Docker image and Compose service use `/data/game-lib`, inside the persistent `sapie-data` volume. The directory is created on server startup when it does not exist. When `library.json` is absent, the server creates a valid schema-version-1 catalog with revision `1`, the current UTC timestamp, and an empty `games` array. A fresh server therefore returns `200` with an empty catalog; the launcher can display its normal “No published games” state while the administrator prepares the first package. An existing catalog is never replaced during startup, including when it is invalid.

Publish content by staging a complete directory and copying the game files first, then replacing `library.json` last. Keep the index and every referenced file on the same storage volume. The server reads the index and manifests from disk, so it does not need a restart when a new revision is published. Avoid modifying a file while it is being downloaded.

## HTTP routes

The catalog is available anonymously at:

- `GET /api/v1/library`
- `GET /api/v1/library/library.json`

Every published path is served below the same prefix:

- `GET /api/v1/library/{relative-path}`
- `HEAD` is supported for both forms.

For example, the catalog entry `123456/metadata.json` is fetched from `/api/v1/library/123456/metadata.json`, and the poster path `123456/metadata_art/poster.webp` is fetched from the same relative path below the API prefix. Asset paths in `metadata.json` are relative to the game directory; artifact `file` paths and `write_manifest` paths are also relative to that directory.

The routes are read-only and do not require a session or admin token. The UI listener on port 8081 proxies only these GET routes. No upload or publication API is exposed. The admin listener remains available for the existing account and ticket operations only.

Responses include `ETag`, `Last-Modified`, `Cache-Control: public, max-age=0, must-revalidate` and `X-Content-Type-Options: nosniff`. The server supports conditional requests and byte ranges, including `206 Partial Content` for resumable downloads. Artifact responses use attachment disposition. The ETag is a weak validator derived from file size and modification time; the published SHA-256 remains the content-integrity value.

## Compatibility profile metadata

A game's `metadata.json` may include an optional `compatibility_profiles` array. Each profile is bound to the executable bytes and artifact write manifest inside the published package. The launcher core deserializes the optional field while preserving support for older metadata that has no profiles. See [COMPATIBILITY-PROFILES.md](COMPATIBILITY-PROFILES.md).

## Version 1 validation and publication constraints

The server accepts schema version 1 only.

- Catalogs require a positive `library_revision` and an RFC3339 `updated_at`. Game IDs are six ASCII digits and unique. Each catalog metadata path must be `{id}/metadata.json`; poster paths must be under that game's `metadata_art/` directory.
- Each game manifest must have the matching `game_id`, a non-empty `game.friendly_name`, and at least one installation artifact.
- Artwork descriptors must use game-relative paths under `metadata_art/`, an image MIME type or `text/markdown`, a non-negative size and a 64-character hexadecimal SHA-256.
- Each game must declare at least one required artifact. Artifacts must use `tar.gz`, declare a positive size and SHA-256, use `extract` into the `game` root, and provide a write-manifest path under `manifests/`. The `required_artifacts` list and `required_for_game_install` flags must agree.
- A base artifact may not exceed 2 GiB. When `max_size_bytes` is supplied, it may not exceed that limit and the declared size may not exceed it either.
- `download.depends_on` is an array of `{ "artifact_id", "status" }` conditions. Version 1 supports only `status: "verified"`; every referenced artifact must exist and the download dependency graph must be acyclic.
- Catalog and game metadata files are limited to 2 MiB and 4 MiB respectively.

The server verifies that each requested referenced file is a regular file, rejects symlinks and unsafe relative paths, and checks the on-disk file size against its declared size. It does not recompute archive or artwork SHA-256 values while serving them. The launcher must verify downloaded bytes against the manifest before accepting an asset or installing an artifact.

The server hides unlisted games and files not referenced by the catalog or that game's manifest. A request for a missing referenced file, malformed metadata or a size mismatch produces `503 Service Unavailable`; an unknown game or an unreferenced path produces `404 Not Found`. A missing catalog is initialized when the library handler starts; an existing malformed or incomplete catalog continues to produce `503`.

This is a serving boundary, not an installer or scheduler. The server does not evaluate download or installation dependency conditions, inspect archive contents, compare write manifests for path conflicts, or extract files. `SAPIE-package` is responsible for authoring and validating packages; the launcher is responsible for dependency scheduling, archive verification and safe installation.

## Operator setup

For a local server:

```sh
sapie-server --library-dir ./game-lib
```

For Docker Compose, the default configuration already mounts the storage volume and points the server at `/data/game-lib`. Copy the published tree into that directory inside the volume or use a controlled deployment step that updates the volume contents.

Keep game archives out of Git. The library directory is content storage, not source code. Back it up separately from `sapie.db`.
