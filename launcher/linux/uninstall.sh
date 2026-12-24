#!/usr/bin/env bash
set -euo pipefail

APP_ID="io.github.2kfi.sapie"
INSTALL_DIR="$HOME/.local/opt/sapie"
DATA_HOME="${XDG_DATA_HOME:-$HOME/.local/share}"

rm -f "$DATA_HOME/applications/$APP_ID.desktop"
rm -f "$DATA_HOME/icons/hicolor/scalable/apps/$APP_ID.svg"
rm -rf "$INSTALL_DIR"

if command -v update-desktop-database >/dev/null 2>&1 && [[ -d "$DATA_HOME/applications" ]]; then
  update-desktop-database "$DATA_HOME/applications" >/dev/null 2>&1 || true
fi

printf 'SAPIE application files removed. User data and credentials were left untouched.\n'
