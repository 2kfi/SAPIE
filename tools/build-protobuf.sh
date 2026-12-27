#!/usr/bin/env bash
# Build a target-specific static protobuf-lite for the SAPIE client matrix.
set -euo pipefail

readonly PROTOBUF_TAG=v36.1
readonly SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

target="${1:-}"
case "$target" in
  windows-x86|windows-x64|linux-x86|linux-arm64) ;;
  linux-x64)
    echo "linux-x64 is the host target: using system /usr/lib/libprotobuf-lite.so"
    exit 0
    ;;
  *)
    echo "usage: $0 <windows-x86|windows-x64|linux-x86|linux-x64|linux-arm64>" >&2
    exit 2
    ;;
esac

toolchain="$REPO_ROOT/client/cmake/toolchains/$target.cmake"
if [[ ! -f "$toolchain" ]]; then
  echo "error: missing toolchain file $toolchain" >&2
  exit 1
fi
prefix="$REPO_ROOT/third_party/protobuf/$target"
# Use a stable in-workspace path so ccache can normalize source paths between
# clean Protobuf builds. The CMake tree is still discarded after installation.
tmp="$REPO_ROOT/.cache/protobuf-build/$target"
rm -rf "$tmp"
mkdir -p "$tmp"
trap 'rm -rf "$tmp"' EXIT

echo "Building protobuf-lite ($PROTOBUF_TAG) for $target into $prefix"
# Pin the release tag to its immutable upstream commit as well as its
# human-readable version. If Git's smart-HTTP endpoint is temporarily denied,
# fall back to GitHub's codeload archive for that exact commit.
readonly PROTOBUF_COMMIT=f377bfefc5e2cfab68b816903c25b23e091c439d

clone_ok=0
for attempt in 1 2 3; do
  if git -c http.version=HTTP/1.1 clone --depth 1 --branch "$PROTOBUF_TAG" \
      https://github.com/protocolbuffers/protobuf.git "$tmp/src"; then
    clone_ok=1
    break
  fi
  rm -rf "$tmp/src"
  if (( attempt < 3 )); then
    echo "warning: Protobuf clone attempt $attempt failed; retrying" >&2
    sleep "$((attempt * 2))"
  fi
done

if (( clone_ok )); then
  actual_commit="$(git -C "$tmp/src" rev-parse HEAD)"
  if [[ "$actual_commit" != "$PROTOBUF_COMMIT" ]]; then
    echo "error: Protobuf $PROTOBUF_TAG resolved to unexpected commit $actual_commit" >&2
    exit 1
  fi
else
  echo "warning: Git clone unavailable; using pinned codeload source archive" >&2
  source_archive="$tmp/protobuf-source.tar.gz"
  source_url="https://codeload.github.com/protocolbuffers/protobuf/tar.gz/$PROTOBUF_COMMIT"
  curl -fL --connect-timeout 20 --retry 5 --retry-all-errors --retry-delay 2 \
    "$source_url" -o "$source_archive" \
    || { echo "error: could not download Protobuf $PROTOBUF_TAG source archive" >&2; exit 1; }
  mkdir -p "$tmp/src"
  tar -xzf "$source_archive" --strip-components=1 -C "$tmp/src"
fi

# Use the upstream prebuilt compiler from the same pinned Protobuf release as
# the cross-compiled headers/runtime. SHA-256 values are from the v36.1
# GitHub release metadata; never accept an unverified compiler archive.
case "$(uname -m)" in
  x86_64)
    protoc_asset="protoc-36.1-linux-x86_64.zip"
    protoc_sha256="c4bc672d9d49214dc8cafdceadf4df92182d6ca8e3ec65a56b2d7de5602669b4"
    ;;
  aarch64|arm64)
    protoc_asset="protoc-36.1-linux-aarch_64.zip"
    protoc_sha256="237a68856edf1bd28b6204bddd0596c1cf46d298bc29c620012540b2e44c73e7"
    ;;
  i386|i486|i586|i686)
    protoc_asset="protoc-36.1-linux-x86_32.zip"
    protoc_sha256="b8875ab09a8e9f72de78d257e250c8e7e5d041dfbded649ef5f5320c686ee994"
    ;;
  *)
    echo "error: no pinned Protobuf v36.1 protoc asset for host architecture $(uname -m)" >&2
    exit 1
    ;;
esac
protoc_archive="$tmp/$protoc_asset"
protoc_url="https://github.com/protocolbuffers/protobuf/releases/download/$PROTOBUF_TAG/$protoc_asset"
echo "Downloading pinned host protoc: $protoc_asset"
curl -fsSL --retry 3 --retry-delay 2 "$protoc_url" -o "$protoc_archive"
printf '%s  %s\n' "$protoc_sha256" "$protoc_archive" | sha256sum --check

host_prefix="$REPO_ROOT/third_party/protobuf/host"
mkdir -p "$host_prefix/bin"
python3 - "$protoc_archive" "$host_prefix/bin/protoc" <<'PY'
import sys
from pathlib import Path
from zipfile import ZipFile

with ZipFile(sys.argv[1]) as archive:
    binary = archive.read("bin/protoc")
Path(sys.argv[2]).write_bytes(binary)
PY
chmod 755 "$host_prefix/bin/protoc"
protoc_version="$("$host_prefix/bin/protoc" --version)"
if [[ "$protoc_version" != "libprotoc 36.1" ]]; then
  echo "error: expected libprotoc 36.1, got $protoc_version" >&2
  exit 1
fi
echo "Using $protoc_version from the pinned v36.1 release"

cmake_args=()
if command -v ccache >/dev/null 2>&1; then
  cmake_args+=("-DCMAKE_C_COMPILER_LAUNCHER=ccache" "-DCMAKE_CXX_COMPILER_LAUNCHER=ccache")
fi

cmake -S "$tmp/src" -B "$tmp/build" -G Ninja \
  "${cmake_args[@]}" \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" \
  -DCMAKE_INSTALL_PREFIX="$prefix" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_STANDARD=17 \
  -DCMAKE_INSTALL_LIBDIR=lib \
  -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
  -DBUILD_SHARED_LIBS=OFF \
  -Dprotobuf_BUILD_SHARED_LIBS=OFF \
  -Dprotobuf_BUILD_PROTOBUF_BINARIES=ON \
  -Dprotobuf_BUILD_PROTOC_BINARIES=OFF \
  -Dprotobuf_BUILD_LIBPROTOBUF=OFF \
  -Dprotobuf_BUILD_LIBPROTOC=OFF \
  -Dprotobuf_BUILD_LIBUPB=OFF \
  -Dprotobuf_BUILD_TESTS=OFF \
  -Dprotobuf_BUILD_CONFORMANCE=OFF \
  -Dprotobuf_BUILD_EXAMPLES=OFF \
  -Dprotobuf_WITH_ZLIB=OFF \
  -Dprotobuf_FORCE_FETCH_DEPENDENCIES=ON \
  -Dprotobuf_INSTALL=ON \
  || { echo "error: protobuf configure for $target failed" >&2; exit 1; }

# Build all fetched dependencies too: protobuf's install rule expects every
# absl archive to exist, not just the ones libprotobuf-lite links directly.
cmake --build "$tmp/build" --parallel \
  || { echo "error: protobuf build for $target failed" >&2; exit 1; }
cmake --install "$tmp/build" \
  || { echo "error: protobuf-lite install for $target failed" >&2; exit 1; }

echo "Done: $prefix/lib/libprotobuf-lite.a and $prefix/include"
