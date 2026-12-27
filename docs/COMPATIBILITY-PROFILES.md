# Per-game compatibility profiles

## Purpose

A compatibility profile records evidence for one exact game build. Profiles are part of each game's published SAPIE `metadata.json`, alongside its existing game identity, artwork, and `SAPIE-package` artifacts.

A profile is not a general claim that every release of a game works. It binds its tested executable to the package artifact containing those exact bytes.

## Required information

Each profile records:

- A stable `profile_id`, status, exact game build, and RFC3339 `tested_at` timestamp.
- Operating system, client architecture, server architecture, and requested Steamworks interface versions.
- Executable path, SHA-256, and the artifact ID whose write manifest contains that executable.
- Feature-by-feature status with evidence for each feature.
- Authentication, statistics, discovery, and networking status.
- Known limitations and reproducible test steps.

Statuses are `verified`, `partial`, `unsupported`, and `untested`. A profile marked `verified` must have every feature and all four release areas marked `verified`. Package validation rejects an executable path or SHA-256 that does not match the selected artifact's write manifest.

## Authoring a profile

Build the game package first so its artifact IDs and file manifests exist. Then write a profile JSON file and add it to the package project:

```sh
SAPIE-package init --id 123456 --name "Example Game" --source ./game
SAPIE-package build-base --id 123456
SAPIE-package compatibility set --id 123456 --profile ./compatibility-profile.json
SAPIE-package build --id 123456
SAPIE-package validate --id 123456
```

Use `--work-dir` consistently when the project is not in the default package work directory.

The CLI rejects unknown JSON fields, multiple JSON values, oversized/non-regular profile files, duplicate profile IDs, unsupported statuses/architectures, missing evidence, unknown artifact IDs, and executable identities that do not match the selected artifact manifest. Re-running the command with an existing `profile_id` replaces that profile; a new ID adds a separate build profile.

## Profile format

This is a structural example. Replace the example build, timestamp, executable, hash, artifact ID, and evidence with the values from the build actually tested.

```json
{
  "profile_id": "example-win64-build-1",
  "status": "partial",
  "game_build": "1.0.0",
  "tested_at": "2026-12-27T12:00:00Z",
  "operating_system": "Windows 11 24H2",
  "client_architecture": "x64",
  "server_architecture": "x64",
  "interface_versions": [
    "SteamClient020",
    "SteamUser023"
  ],
  "executable": {
    "path": "bin/game.exe",
    "sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
    "artifact_id": "game-package-001"
  },
  "features": [
    {
      "name": "SAPIE login",
      "status": "verified",
      "evidence": [
        "Replace with a CI run URL and the exact test name."
      ]
    },
    {
      "name": "Internet server discovery",
      "status": "untested",
      "evidence": [
        "Replace with a reproducible client-to-server integration result."
      ]
    }
  ],
  "authentication": "verified",
  "statistics": "partial",
  "discovery": "untested",
  "networking": "untested",
  "limitations": [
    "Two-client gameplay has not been tested for this build."
  ],
  "reproduction_steps": [
    "Install this exact package build.",
    "Launch the listed executable with the SAPIE compatibility library.",
    "Run each feature test and preserve its evidence."
  ]
}
```

The example SHA-256 is intentionally a placeholder; it will not pass executable-manifest validation. Use the actual hash of the executable bytes included by the selected artifact.

## Release discipline

Profiles must not infer compatibility from DLL loading, launcher startup, or a server-list result alone. Update a profile when a new executable build, interface set, environment, or tested feature set changes. Keep partial and unsupported findings visible rather than omitting them.
