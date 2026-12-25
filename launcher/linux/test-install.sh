#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
  printf "Usage: %s <staged-linux-archive>\\n" "$0" >&2
  exit 2
fi

ARCHIVE_DIR="$(cd -- "$1" && pwd)"
for required in "$ARCHIVE_DIR/sapie-launcher" "$ARCHIVE_DIR/sapie-app.svg" "$ARCHIVE_DIR/install.sh" "$ARCHIVE_DIR/uninstall.sh"; do
  if [[ ! -f "$required" ]]; then
    printf "SAPIE install smoke test: required file is missing: %s\\n" "$required" >&2
    exit 1
  fi
done
[[ -x "$ARCHIVE_DIR/install.sh" ]] || { echo "install.sh is not executable" >&2; exit 1; }
[[ -x "$ARCHIVE_DIR/uninstall.sh" ]] || { echo "uninstall.sh is not executable" >&2; exit 1; }
[[ -d "$ARCHIVE_DIR/resources/steam_api" ]] || { echo "resources/steam_api is missing" >&2; exit 1; }

smoke_tmp="${RUNNER_TEMP:-${TMPDIR:-/tmp}}"
smoke_home="$(mktemp -d "$smoke_tmp/sapie install smoke.XXXXXX")"
trap 'rm -rf "$smoke_home"' EXIT
data_home="$smoke_home/.local/share"
mkdir -p "$data_home/sapie-user-data"
printf "preserve this user data\\n" > "$data_home/sapie-user-data/sentinel"

HOME="$smoke_home" XDG_DATA_HOME="$data_home" "$ARCHIVE_DIR/install.sh"
HOME="$smoke_home" XDG_DATA_HOME="$data_home" "$ARCHIVE_DIR/install.sh"

executable="$smoke_home/.local/opt/sapie/sapie-launcher"
desktop="$data_home/applications/io.github.2kfi.sapie.desktop"
icon="$data_home/icons/hicolor/scalable/apps/io.github.2kfi.sapie.svg"
test -x "$executable"
grep -Fqx "Exec=\\\"$executable\\\"" "$desktop"
grep -Fqx "TryExec=$executable" "$desktop"
grep -Fqx "Icon=io.github.2kfi.sapie" "$desktop"
grep -Fqx "StartupWMClass=io.github.2kfi.sapie" "$desktop"
test -s "$icon"
test -s "$executable"
test -s "$smoke_home/.local/opt/sapie/resources/steam_api" 2>/dev/null || test -d "$smoke_home/.local/opt/sapie/resources/steam_api"

HOME="$smoke_home" XDG_DATA_HOME="$data_home" "$smoke_home/.local/opt/sapie/uninstall.sh"
test ! -e "$smoke_home/.local/opt/sapie"
test ! -e "$desktop"
test ! -e "$icon"
test -s "$data_home/sapie-user-data/sentinel"
echo "Linux install/uninstall smoke test passed."
