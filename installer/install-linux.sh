#!/usr/bin/env bash
# OpenHack standalone installer for Linux (Steam + Proton). Installs the bundled Geode loader
# when the Geometry Dash folder has none yet, then OpenHack.
# Usage: ./openhack-install.sh ["/path/to/Geometry Dash"] [--uninstall]
set -euo pipefail
MOD=winklerv.openhack.geode
uninstall=0
GD_DIR="${GD_DIR:-}"
for a in "$@"; do
	case $a in
	--uninstall) uninstall=1 ;;
	*) GD_DIR=$a ;;
	esac
done

if [ -z "$GD_DIR" ]; then
	for steam in ~/.local/share/Steam ~/.steam/steam ~/.var/app/com.valvesoftware.Steam/.local/share/Steam; do
		vdf=$steam/steamapps/libraryfolders.vdf
		[ -f "$vdf" ] || continue
		while read -r lib; do
			if [ -f "$lib/steamapps/common/Geometry Dash/GeometryDash.exe" ]; then
				GD_DIR="$lib/steamapps/common/Geometry Dash"
				break 2
			fi
		done < <(sed -n 's/^\s*"path"\s*"\(.*\)"/\1/p' "$vdf")
	done
fi
if [ ! -f "$GD_DIR/GeometryDash.exe" ]; then
	echo "Geometry Dash not found. Pass its folder: $0 \"/path/to/Geometry Dash\"" >&2
	exit 1
fi
echo "Geometry Dash: $GD_DIR"

if [ $uninstall = 1 ]; then
	rm -f "$GD_DIR/geode/mods/$MOD"
	echo "OpenHack removed. The Geode loader stays installed because other mods may use it."
	exit 0
fi

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
tail -n +$(($(grep -an '^__PAYLOAD__$' "$0" | cut -d: -f1) + 1)) "$0" | tar -xz -C "$tmp"

if [ ! -f "$GD_DIR/Geode.dll" ]; then
	cp "$tmp"/{Geode.dll,GeodeUpdater.exe,XInput1_4.dll} "$GD_DIR/"
	echo "Installed the Geode loader."
fi
mkdir -p "$GD_DIR/geode/mods"
cp "$tmp/$MOD" "$GD_DIR/geode/mods/"
echo "OpenHack installed."
echo
echo "If you haven't already, set the Geometry Dash launch options in Steam"
echo "(right-click → Properties → Launch Options) to:"
echo '    WINEDLLOVERRIDES="xinput1_4=n,b" %command%'
echo "Then start the game and press Tab."
exit 0
__PAYLOAD__
