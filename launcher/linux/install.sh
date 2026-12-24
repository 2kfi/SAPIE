#!/usr/bin/env bash
set -euo pipefail

APP_ID="io.github.2kfi.sapie"
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
INSTALL_DIR="$HOME/.local/opt/sapie"
DATA_HOME="${XDG_DATA_HOME:-$HOME/.local/share}"
APPLICATIONS_DIR="$DATA_HOME/applications"
ICON_DIR="$DATA_HOME/icons/hicolor/scalable/apps"

for required in "$SCRIPT_DIR/sapie-launcher" "$SCRIPT_DIR/sapie-app.svg" "$SCRIPT_DIR/uninstall.sh"; do
  if [[ ! -f "$required" ]]; then
    printf 'SAPIE installer: required archive file is missing: %s\n' "$required" >&2
    exit 1
  fi
done
if [[ ! -d "$SCRIPT_DIR/resources/steam_api" ]]; then
  printf 'SAPIE installer: resources/steam_api is missing from this archive.\n' >&2
  exit 1
fi

mkdir -p "$INSTALL_DIR/resources" "$APPLICATIONS_DIR" "$ICON_DIR"
install -m 0755 "$SCRIPT_DIR/sapie-launcher" "$INSTALL_DIR/sapie-launcher"
rm -rf "$INSTALL_DIR/resources/steam_api"
cp -a "$SCRIPT_DIR/resources/steam_api" "$INSTALL_DIR/resources/"
install -m 0644 "$SCRIPT_DIR/sapie-app.svg" "$INSTALL_DIR/sapie-app.svg"
install -m 0644 "$SCRIPT_DIR/sapie-app.svg" "$ICON_DIR/$APP_ID.svg"
install -m 0755 "$SCRIPT_DIR/uninstall.sh" "$INSTALL_DIR/uninstall.sh"

cat > "$APPLICATIONS_DIR/$APP_ID.desktop" <<EOF
[Desktop Entry]
Type=Application
Version=1.0
Name=SAPIE
GenericName=Game Launcher
Comment=SAPIE desktop launcher
Exec="$INSTALL_DIR/sapie-launcher"
TryExec="$INSTALL_DIR/sapie-launcher"
Icon=$APP_ID
Terminal=false
Categories=Game;Utility;
StartupNotify=true
StartupWMClass=$APP_ID
EOF

if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database "$APPLICATIONS_DIR" >/dev/null 2>&1 || true
fi

printf 'SAPIE installed for this user.\n'
printf 'Application: %s\n' "$INSTALL_DIR/sapie-launcher"
printf 'Desktop entry: %s\n' "$APPLICATIONS_DIR/$APP_ID.desktop"
printf 'Uninstall with: %s/uninstall.sh\n' "$INSTALL_DIR"
