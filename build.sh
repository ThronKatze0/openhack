#!/usr/bin/env bash
# Build the mod for Windows from Linux. First run installs the Geode SDK + cross tools (~1 GB).
# Usage: ./build.sh [--install|--dist]
#   --install  copies the .geode into the GD mods folder
#   --dist     also builds the standalone installers into dist/ (bundling the Geode loader)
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
git -C "$GEODE_SDK" fetch -q --tags --force
git -C "$GEODE_SDK" checkout -q "v$GEODE_VERSION"
geode sdk install-binaries --platform windows

if [ ! -d "$CROSS" ]; then
	geode sdk install-linux "$CROSS"
fi

geode build --platform windows

if [ "${1:-}" = "--install" ]; then
	mkdir -p "$GD_DIR/geode/mods"
	cp -v build*/winklerv.openhack.geode "$GD_DIR/geode/mods/"
fi

if [ "${1:-}" = "--dist" ]; then
	LOADER="$GEODE_SDK/bin/$GEODE_VERSION"
	SPLAT="$CROSS/splat"
	stage="$(mktemp -d)"
	trap 'rm -rf "$stage"' EXIT
	rm -rf dist && mkdir dist
	cp build*/winklerv.openhack.geode dist/

	# Windows: setup.exe with the loader + mod embedded as resources.
	cat >"$stage/setup.rc" <<-RC
		1 RCDATA "$LOADER/Geode.dll"
		2 RCDATA "$LOADER/GeodeUpdater.exe"
		3 RCDATA "$LOADER/XInput1_4.dll"
		4 RCDATA "$PWD/dist/winklerv.openhack.geode"
	RC
	llvm-rc /FO "$stage/setup.res" "$stage/setup.rc"
	clang-cl --target=x86_64-pc-windows-msvc /c /O2 /std:c++20 /EHsc /MT /DUNICODE /D_UNICODE \
		/imsvc "$SPLAT/crt/include" /imsvc "$SPLAT/sdk/include/ucrt" \
		/imsvc "$SPLAT/sdk/include/um" /imsvc "$SPLAT/sdk/include/shared" \
		-Xclang -ivfsoverlay -Xclang "$(ls -d build*/winsdk_vfs_overlay.yaml | head -1)" \
		installer/setup.cpp /Fo"$stage/setup.obj"
	lld-link /nologo /out:dist/OpenHack-Setup.exe /subsystem:windows \
		/manifest:embed "/manifestuac:level='requireAdministrator'" \
		/libpath:"$SPLAT/crt/lib/x86_64" /libpath:"$SPLAT/sdk/lib/ucrt/x86_64" \
		/libpath:"$(ls -d "$PWD"/build*/winsdk_lib_symlinks | head -1)" \
		"$stage/setup.obj" "$stage/setup.res" advapi32.lib shell32.lib ole32.lib user32.lib

	# Linux: self-extracting shell script.
	tar -czf "$stage/payload.tgz" -C "$LOADER" Geode.dll GeodeUpdater.exe XInput1_4.dll -C "$PWD/dist" winklerv.openhack.geode
	cat installer/install-linux.sh "$stage/payload.tgz" >dist/openhack-install.sh
	chmod +x dist/openhack-install.sh
	ls -lh dist
fi
