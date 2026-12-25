# Third-party notices

This file ships in every release bundle and in the container bundle. Release
SBOMs list the third-party components recorded by the build.

## Goldberg `steam_api` fork (LGPLv3)

The game-side compatibility library in `client/dll/` is derived from the
Goldberg Steam Emulator. Its upstream LGPLv3 notices remain with the source,
and this fork is published with its modifications.

## Native desktop launcher

The current desktop launcher uses the Rust-native Rune UI framework, pinned to
upstream revision
`6e57ad774e94b3409cd24ba138678b43e7e9ff5a`. Its direct dependencies are
declared in `launcher/native/Cargo.toml`; shared launcher-core dependencies
are declared in `launcher/core/Cargo.toml`. Both dependency graphs are pinned
by the committed `launcher/native/Cargo.lock` and `launcher/Cargo.lock` files;
release SBOMs include the resolved third-party crates from both lockfiles.

## Fonts (OFL 1.1)

Manrope is the UI face and IBM Plex Mono is the machine-value face. Both are
licensed under the SIL Open Font License 1.1. The font files ship in the
launcher resources and the web build. Font names are not modified.

## GSAP

The LAN web UI uses `gsap` and `@gsap/react` under the GSAP standard license.
See https://gsap.com/standard-license.

## Go modules

The server dependency set is declared in `server/go.mod`. Release SBOMs
include the Go modules recorded by the release build.

## Protobuf

The game-side client uses protobuf-lite v36.1. The generated protocol code
keeps its upstream license header, and the protobuf build inputs retain their
upstream license notices.
