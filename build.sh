#!/usr/bin/env bash
# Build the mod for Windows from Linux. First run installs the Geode SDK + cross tools (~1 GB).
# Usage: ./build.sh [--install]   (--install copies the .geode into the GD mods folder)
set -euo pipefail
cd "$(dirname "$0")"

GD_DIR="${GD_DIR:-$HOME/.local/share/Steam/steamapps/common/Geometry Dash}"
export GEODE_SDK="${GEODE_SDK:-$HOME/.local/share/Geode/sdk}"
CROSS="${CROSS:-$HOME/.local/share/Geode/cross-tools}"
GEODE_VERSION="$(sed -n 's/.*"geode": *"\([^"]*\)".*/\1/p' mod.json)"

if ! geode profile list 2>/dev/null | grep -q .; then
	geode profile add --name gd "$GD_DIR/GeometryDash.exe" win
fi

if [ ! -d "$GEODE_SDK/.git" ]; then
	geode sdk install "$GEODE_SDK"
fi
git -C "$GEODE_SDK" fetch -q --tags
git -C "$GEODE_SDK" checkout -q "v$GEODE_VERSION"
geode sdk install-binaries --platform windows

if [ ! -d "$CROSS" ]; then
	geode sdk install-linux "$CROSS"
fi

geode build --platform windows

if [ "${1:-}" = "--install" ]; then
	mkdir -p "$GD_DIR/geode/mods"
	cp -v build*/*.geode "$GD_DIR/geode/mods/"
fi
