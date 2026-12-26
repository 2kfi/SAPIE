# Steamworks client export verification

## Contract

`client/steamworks-exports.json` is the frozen public export manifest for SAPIE's client library. It contains 1,244 unique symbols sourced from:

- `client/sdk_includes/steam_api_flat.h`
- `client/sdk_includes/steam_api.h`
- `client/sdk_includes/steam_api_internal.h`
- `client/dll/dll.cpp`
- `client/dll/flat.cpp`

The set includes the public SteamAPI flat functions, SteamAPI and SteamInternal entry points, compatibility accessors, and the exported game-server client pointer. The manifest records the source baseline, expected count, and sorted-name fingerprint.

The inspected release artifacts from Actions run [51844685457](https://github.com/2kfi/SAPIE/actions/runs/51844685457) show the same 1,244 undecorated named exports in Windows x86 and x64, across both legacy and modern eras. Every one of those names is present in the Linux x86, x64, and ARM64 shared libraries. Before this change the Linux binaries also exposed unrelated implementation and runtime symbols; this was not an acceptable stable export contract.

## Enforcement

- Linux production builds link with `client/steamworks-exports.map`, which exports only the manifest names and localizes every other defined symbol. The native callback-runtime harness links a separate test-support library without that map, so its private C++ references do not expand the production export surface. The login smoke harness compiles its generated Protobuf sources directly, rather than depending on those generated classes being exported from the production library.
- `tools/verify_steamworks_exports.py` inspects actual built PE exports with GNU `objdump` and ELF dynamic definitions with `nm`; it checks target architecture using `objdump -f` or `readelf -h`.
- The `ci_new.yml` client matrix runs the verifier for Windows x86/x64 and Linux x86/x64/ARM64, for both legacy and modern interface eras.
- Each build artifact includes `steamworks-export-report.json`, including the binary SHA-256, architecture, expected/actual counts, and full missing/unexpected lists.
- Any missing or unexpected named export fails the build.

This gate verifies exported names and architecture of the compiled binary. It does **not** verify interface vtable layouts, calling conventions of methods reached through interfaces, or semantic compatibility; those are separate ABI gates.
