# Building SAPIE

Builds are done from the repository root on Arch Linux. The client matrix is
5 target triplets × 2 interface eras = 10 shared libraries. Only the
`steam_api` target is built; overlay, detours, `steamclient`,
`steamnetworkingsockets`, `lobby_connect` and `generate_interfaces_file` are
not part of the matrix.

## Packages

```bash
# Client, server and web build prerequisites
sudo pacman -S --needed \
  base-devel cmake ninja git go python protobuf \
  mingw-w64-gcc aarch64-linux-gnu-gcc \
  lib32-glibc lib32-gcc-libs rust nodejs npm \
  dbus glib2 libdbusmenu-glib libxkbcommon wayland libx11 libxcb libxi libxrandr mesa

# AUR (yay/paru): cross-built protobuf for Windows targets
yay -S mingw-w64-protobuf
```

- `mingw-w64-gcc` provides both `i686-w64-mingw32-*` and `x86_64-w64-mingw32-*`.
- `aarch64-linux-gnu-gcc` pulls binutils/glibc/headers.
- `lib32-*` may require uncommenting `[multilib]` in `/etc/pacman.conf`.
- Host `protoc` comes from `protobuf`. Protobuf 36 requires C++17; the client
  CMake uses C++17.
- CI uses an `archlinux` container for the ten client builds. The Rust core is tested separately
  from the native desktop app. The desktop app uses Rune and `rfd`; it has no Qt, QML,
  Tauri, React or WebView dependency. The native build requires Rust 1.95 or newer. Linux CI installs
  the X11/Wayland/OpenGL and D-Bus development packages used by Rune and the XDG desktop portal.
  No WebKitGTK or Qt runtime is needed by the desktop launcher.

## Cross protobuf-lite (required)

`protoc` runs on the host for all targets, but each cross target needs a
matching **static** `libprotobuf-lite` built with that target's compiler. The
system/host `/usr/lib/libprotobuf-lite.so` is only used for native `linux-x64`.
The pinned source tag is `v36.1` (package version 36.1.0).

```bash
for t in windows-x86 windows-x64 linux-x86 linux-arm64; do
  tools/build-protobuf.sh "$t"
done
# linux-x64 needs no step:
tools/build-protobuf.sh linux-x64
```

Each script run clones into a temporary directory under `/tmp`, configures
with `client/cmake/toolchains/<target>.cmake`, builds only `libprotobuf-lite`,
and installs into `third_party/protobuf/<target>/{include,lib}`. Generated
output is not committed. The script fails with a clear message on any clone,
configure, build or install error.

## Client build matrix

```bash
build() {
  local target="$1" era="$2" tc=()
  [[ "$target" == linux-x64 ]] || \
    tc=(-DCMAKE_TOOLCHAIN_FILE="$PWD/client/cmake/toolchains/$target.cmake")
  cmake -S client -B "build/client/$target-$era" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DSAPIE_INTERFACE_ERA="$era" \
    -DCMAKE_LIBRARY_OUTPUT_DIRECTORY="$PWD/out/client/$target-$era" \
    "${tc[@]}"
  cmake --build "build/client/$target-$era" --parallel
}

build windows-x86 legacy
build windows-x86 modern
build windows-x64 legacy
build windows-x64 modern
build linux-x86 legacy
build linux-x86 modern
build linux-x64 legacy
build linux-x64 modern
build linux-arm64 legacy
build linux-arm64 modern
```

`SAPIE_INTERFACE_ERA=legacy` defines `SAPIE_LEGACY_INTERFACES`; `modern`
defines nothing. Interface string tables are wired up in a later milestone, so
both eras currently produce the same upstream Goldberg interface set.

## Output layout

```
out/client/
├── windows-x86-legacy/steam_api.dll
├── windows-x86-modern/steam_api.dll
├── windows-x64-legacy/steam_api64.dll
├── windows-x64-modern/steam_api64.dll
├── linux-x86-legacy/libsteam_api.so
├── linux-x86-modern/libsteam_api.so
├── linux-x64-legacy/libsteam_api.so
├── linux-x64-modern/libsteam_api.so
├── linux-arm64-legacy/libsteam_api.so
└── linux-arm64-modern/libsteam_api.so
```

CMake also emits an import library (`libsteam_api*.dll.a`) next to each
Windows DLL; the DLL itself is the artifact to copy next to the game exe.
`CMAKE_LIBRARY_OUTPUT_DIRECTORY` is mirrored to
`CMAKE_RUNTIME_OUTPUT_DIRECTORY` so Windows DLLs land in the same directory.

## Windows runtime dependencies

The Windows toolchains (`windows-x86.cmake`, `windows-x64.cmake`) link with
`-static-libgcc -static-libstdc++ -static`, so `steam_api.dll` and
`steam_api64.dll` import no `libwinpthread-1.dll` and ship self-contained.
If a future toolchain change drops those flags, the launcher warns about the
missing runtime DLL, which is never bundled. Linux x64 is not static: it uses
the host `libprotobuf-lite.so` by design.

## Known gaps and build notes

- Cross `protobuf-lite` is the hard prerequisite. A cross build with no
  `third_party/protobuf/<target>/` present fails at compile (missing
  `google/protobuf/message_lite.h`) or at link (protobuf/absl symbols), never
  against the host `.so`. An installed distro `mingw-w64-protobuf` may be a
  different protobuf/absl version than host `protoc` 36.1 and will fail to link.
- `dll/wrap.cpp` maps the glibc ≤2.32 `__xstat`/`__lxstat`/`__xmknod` calls to
  modern `stat`/`lstat`/`mknod` on glibc 2.33+.
- MinGW builds define `_S4N_` so the Steamworks headers keep by-value virtual
  returns, matching Goldberg's implementations.
- Windows builds define `STEAM_WIN32`; `utf8_decode` returns a wrapper that is
  both a `std::wstring` and a `const wchar_t*` so GCC 16 `fstream` overloads
  resolve.
- `glew/` is absent from the upstream reference snapshot; the overlay is
  excluded from the matrix, so it is not needed.
- LGPLv3 headers in all vendored files are unchanged.

## Native Rust launcher

The desktop app is a standalone Rust workspace in `launcher/native`. It links the existing
`sapie-core` library directly. It is not a Qt, QML, C++, Tauri, React or WebView application.

### Linux development packages

On Ubuntu 24.04, install the windowing, OpenGL and XDG portal development libraries:

```bash
sudo apt-get update
sudo apt-get install -y build-essential pkg-config libudev-dev libdbus-1-dev libglib2.0-dev \
  libxkbcommon-dev libxkbcommon-x11-dev libwayland-dev \
  libx11-dev libx11-xcb-dev libxcb1-dev libxcb-randr0-dev \
  libxcb-shape0-dev libxcb-xfixes0-dev libxcb-xinerama0-dev \
  libxcb-xkb-dev libxcb-cursor-dev libxi-dev libxrandr-dev \
  libxcursor-dev libxinerama-dev libegl1-mesa-dev libgl1-mesa-dev
```

The Linux file picker uses the XDG desktop portal. On Windows, install the Rust stable toolchain and
Visual Studio 2022 C++ Build Tools with the MSVC x64 toolchain. The Windows GitHub runner already
provides those tools.

### Build and test

```bash
# Existing core and its C ABI tests
cd launcher
cargo test
cargo clippy --all-targets -- -D warnings

# Rust-native desktop app
cd native
cargo check
cargo test
cargo fmt
cargo clippy --all-targets -- -D warnings
cargo build --release
```

The standalone app's executable is written to `launcher/native/target/release/sapie-launcher`
(or `sapie-launcher.exe` on Windows). The frontend embeds Manrope and IBM Plex Mono from
`launcher/native/assets/fonts`, including their OFL license texts. No remote font or Qt runtime is required.

### Game library resources

The Rust core searches for the matching SAPIE game library beside the launcher in
`steam_api/<os>-<era>-<arch>/` and `resources/steam_api/<os>-<era>-<arch>/`. Release jobs stage
the client DLL/SO artifacts under `resources/steam_api`; a local build must copy the relevant client
matrix output into that layout before the Add Game operation can install SAPIE into a game folder.

Example directory names are `windows-legacy-x86`, `windows-modern-x64`,
`linux-legacy-x64` and `linux-modern-arm64`. Do not commit generated DLL/SO files.

## Web UI build

```sh
cd web && npm ci && npm run build   # tsc --noEmit + vite build -> web/dist
```

The server hosts `web/dist` with `--ui-dir` (default `./web/dist`) on `--ui-listen`
(default `0.0.0.0:8081`).

## CI and releases

`.github/workflows/ci.yml` runs on pushes to `dev-client`, pull requests to `dev-client` and
`main-client`, and manual dispatch. It builds the client matrix, tests the server and Rust core,
builds and tests the Rust-native launcher on Windows and Linux, builds the web UI and runs the
dependency audits. The native launcher job uploads the built executable as CI evidence.

`.github/workflows/build.yml` is the tag-triggered release workflow. Its native launcher jobs
produce Windows x64 and Linux x64/arm64 archives containing the launcher binary and matching
game-library resources. The Windows executable embeds the SAPIE icon resource. Linux archives
also include `install.sh`, `uninstall.sh` and the scalable SAPIE icon. The user-local installer
writes `io.github.2kfi.sapie.desktop` and the matching hicolor icon, so Hyprland users can install
from the official GitHub release without a software store or root access. AppImage, Flatpak,
deb, MSI and NSIS packages are not currently produced.
The server bundles and signed update manifests retain their existing release path.

The release workflow uses `tools/release-bundle.sh` to gather launcher, game-client, server and web
artifacts. The update signing key remains the `SAPIE_UPDATE_SIGNING_KEY` repository secret. Verify a
manifest with:

```bash
python3 tools/update-manifest.py verify \
  --manifest update-stable.json --public-key update-signing-public.pem \
  --channel stable --version 0.5.0
```

## Known gaps and build notes

- The native launcher build is verified by the cross-platform CI matrix, not by this development
  container. Local manual Windows and Linux GUI click-through still needs to be recorded.
- Release archives are not currently signed. Linux has a user-local installer script, not a distro
  package; AppImage, Flatpak and deb remain optional future formats. Windows Authenticode, MSI
  and NSIS packaging remain future work.
- Linux x64 and arm64 need their corresponding game-library artifacts staged at the documented
  resource paths. No binary game-library artifacts are stored in Git.
- Cross protobuf-lite remains a prerequisite for the ten-target client matrix. The toolchain and
  interface-era requirements are documented above.
