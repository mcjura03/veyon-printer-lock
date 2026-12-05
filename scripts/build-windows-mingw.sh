#!/usr/bin/env bash
# Cross-Build von printercontrol.dll (Windows x64) unter Linux mit MinGW-w64 (GCC, posix-Threads).
#
# Copyright (c) 2026 Julian Rahn [mcjura03]
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Hintergrund: Veyon für Windows wird offiziell ebenfalls mit MinGW-w64 gebaut. Damit nicht Qt und
# Veyon komplett für Windows gebaut werden müssen, wird hier
#   - der offizielle Veyon-Installer geladen und entpackt; gelinkt wird direkt gegen dessen
#     veyon-core.dll, Qt6Core.dll und Qt6Gui.dll,
#   - die Qt-Version aus der mitgelieferten Qt6Core.dll gelesen und das passende MinGW-Qt
#     (Header) aus dem Fedora-Paket mingw64-qt6-qtbase verwendet,
#   - moc/rcc in genau dieser Qt-Version aus den Qt-Quellen für Linux gebaut,
#   - am Ende geprüft, dass jedes importierte Symbol in den DLLs des Installers vorhanden ist
#     (scripts/check-dll-imports.py).
#
# Voraussetzungen (Ubuntu 24.04):
#   sudo apt install git curl python3 cmake ninja-build g++ g++-mingw-w64-x86-64-posix \
#                    binutils-mingw-w64-x86-64 libqca-qt6-dev p7zip-full rpm2cpio cpio
#
# Aufruf:  scripts/build-windows-mingw.sh [VEYON_TAG]      (Standard: v4.11.4)
#          QT_RPM_URL=<url> scripts/build-windows-mingw.sh  (Fedora-Paket von Hand vorgeben)
# Ergebnis: dist/<VEYON_TAG>/windows-x64/printercontrol.dll
#
# Ab Veyon 4.11.5 lädt Veyon nur Plugins, die für genau dieselbe Version (major.minor.patch) gebaut
# wurden (exportierte Funktion veyonPluginBuildVersion()). Für jede Veyon-Version gibt es daher einen
# eigenen Arbeitsordner und Build; Downloads und das Host-Qt werden geteilt.

set -euo pipefail

VEYON_TAG="${1:-v4.11.4}"
VERSION="${VEYON_TAG#v}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SHARED="$ROOT/build-windows/_shared"
WORK="$ROOT/build-windows/$VEYON_TAG"
DIST="$ROOT/dist/$VEYON_TAG/windows-x64"
SRC="$ROOT/src/printercontrol"

CXX=x86_64-w64-mingw32-g++-posix
STRIP=x86_64-w64-mingw32-strip
QCAINC=/usr/include/Qca-qt6/QtCrypto
FEDORA=https://dl.fedoraproject.org/pub

mkdir -p "$WORK/gen" "$WORK/obj" "$WORK/dl" "$SHARED" "$DIST"
export LC_ALL=C.UTF-8

# 1) Veyon-Quellcode (nur Header werden benötigt, keine Submodule)
if [ ! -d "$WORK/veyon" ]; then
	git clone --depth 1 --branch "$VEYON_TAG" https://github.com/veyon/veyon.git "$WORK/veyon"
fi
VEYONINC="$WORK/veyon/core/src"

# 2) Offiziellen Installer laden und entpacken
INSTALLER="veyon-${VERSION}.0-win64-setup.exe"
if [ ! -f "$WORK/veyon-win/veyon-core.dll" ]; then
	curl -sSfL -o "$WORK/dl/$INSTALLER" "https://github.com/veyon/veyon/releases/download/$VEYON_TAG/$INSTALLER"
	7z x -y -o"$WORK/veyon-win" "$WORK/dl/$INSTALLER" > /dev/null
fi
VEYONWIN="$WORK/veyon-win"

QTVER=$(strings "$VEYONWIN/Qt6Core.dll" | sed -n 's/^Qt \(6\.[0-9]*\.[0-9]*\) (.*/\1/p' | head -1)
[ -n "$QTVER" ] || { echo "Qt-Version in Qt6Core.dll nicht gefunden" >&2; exit 1; }
QTMINOR="${QTVER%.*}"
echo "* Veyon $VERSION liefert Qt $QTVER mit"

# 3) MinGW-Qt (Header) aus Fedora: gleiche Minor-Version, Patch-Version <= mitgelieferter
if [ ! -d "$WORK/qt-sysroot" ]; then
	if [ -z "${QT_RPM_URL:-}" ]; then
		best=""; bestpatch=-1
		for rel in $(seq 46 -1 40); do
			for dir in "fedora/linux/updates/$rel/Everything/x86_64/Packages/m" \
			           "fedora/linux/releases/$rel/Everything/x86_64/os/Packages/m" \
			           "archive/fedora/linux/updates/$rel/Everything/x86_64/Packages/m" \
			           "archive/fedora/linux/releases/$rel/Everything/x86_64/os/Packages/m"; do
				for rpm in $(curl -sf "$FEDORA/$dir/" | grep -oE "mingw64-qt6-qtbase-${QTMINOR//./\\.}\.[0-9]+-[^\"]+\.rpm" | sort -u); do
					patch=$(echo "$rpm" | sed -E "s/^mingw64-qt6-qtbase-${QTMINOR//./\\.}\.([0-9]+)-.*/\1/")
					if [ "$patch" -le "${QTVER##*.}" ] && [ "$patch" -gt "$bestpatch" ]; then
						best="$FEDORA/$dir/$rpm"; bestpatch=$patch
					fi
				done
			done
			[ "$bestpatch" = "${QTVER##*.}" ] && break
		done
		[ -n "$best" ] || { echo "Kein Fedora-Paket mingw64-qt6-qtbase-$QTMINOR.x gefunden, QT_RPM_URL setzen" >&2; exit 1; }
		QT_RPM_URL="$best"
	fi
	echo "* MinGW-Qt: $QT_RPM_URL"
	curl -sSfL -o "$WORK/dl/qtbase.rpm" "$QT_RPM_URL"
	mkdir -p "$WORK/qt-sysroot"
	( cd "$WORK/qt-sysroot" && rpm2cpio "$WORK/dl/qtbase.rpm" | cpio -idm --quiet )
fi
QTSYSROOT="$WORK/qt-sysroot/usr/x86_64-w64-mingw32/sys-root/mingw"
QTINC="$QTSYSROOT/include/qt6"
HDRVER=$(sed -n 's/^#define QT_VERSION_STR "\(.*\)"/\1/p' "$QTINC/QtCore/qtcore-config.h" "$QTINC/QtCore/qconfig.h" 2>/dev/null | head -1)
HDRVER="${HDRVER:-$(echo "$QT_RPM_URL" | sed -E 's/.*mingw64-qt6-qtbase-([0-9.]+)-.*/\1/')}"
echo "* Qt-Header: $HDRVER"

# 4) moc/rcc in derselben Qt-Version für Linux bauen
QTHOSTDIR="$SHARED/qt-host-$HDRVER"
if [ ! -x "$QTHOSTDIR/libexec/moc" ]; then
	rm -rf "$SHARED/qtbase-src-$HDRVER"
	git clone --depth 1 --branch "v$HDRVER" https://github.com/qt/qtbase.git "$SHARED/qtbase-src-$HDRVER"
	cmake -S "$SHARED/qtbase-src-$HDRVER" -B "$QTHOSTDIR" -G Ninja -DCMAKE_BUILD_TYPE=Release \
		-DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF -DFEATURE_gui=OFF -DFEATURE_network=OFF \
		-DFEATURE_sql=OFF -DFEATURE_testlib=OFF -DFEATURE_xml=OFF -DFEATURE_dbus=OFF \
		-DFEATURE_concurrent=OFF -DFEATURE_widgets=OFF -DFEATURE_icu=OFF -DFEATURE_glib=OFF > /dev/null
	ninja -C "$QTHOSTDIR" moc rcc > /dev/null
fi
QTHOST="$QTHOSTDIR/libexec"

# 5) veyonconfig.h für Windows (wird sonst von CMake erzeugt)
cat > "$WORK/gen/veyonconfig.h" <<EOF
#pragma once
#define VEYON_VERSION "${VERSION}"
#define VEYON_VERSION_MAJOR ${VERSION%%.*}
#define VEYON_VERSION_MINOR $(echo "$VERSION" | cut -d. -f2)
#define VEYON_VERSION_PATCH $(echo "$VERSION" | cut -d. -f3)
#define VEYON_PLUGIN_DIR "plugins"
#define VEYON_TRANSLATIONS_DIR "translations"
#define VEYON_EXECUTABLE_SUFFIX ".exe"
#define VEYON_SHARED_LIBRARY_SUFFIX ".dll"
#define CMAKE_BINARY_DIR ""
#define CMAKE_INSTALL_PREFIX ""
EOF

# 5b) Build-Version des Plugins (wie build_veyon_plugin() ab Veyon 4.11.5)
BUILDVERSION_SRC=""
if [ -f "$WORK/veyon/cmake/modules/VeyonPluginBuildVersion.cpp.in" ]; then
	BUILDVERSION_SRC="$WORK/gen/printercontrol-build-version.cpp"
	sed "s/@VEYON_PLUGIN_BUILD_VERSION@/${VERSION}/" \
		"$WORK/veyon/cmake/modules/VeyonPluginBuildVersion.cpp.in" > "$BUILDVERSION_SRC"
fi

# 6) moc / rcc
DEFINES=(
	-DWIN32 -DWIN64 -D_WIN64 -DUNICODE -D_UNICODE -DMINGW_HAS_SECURE_API=1 -D_ENABLE_EXTENDED_ALIGNED_STORAGE
	-DNDEBUG -DQT_NO_DEBUG -DQT_CORE_LIB -DQT_GUI_LIB -DQT_NETWORK_LIB -DQT_WIDGETS_LIB -DQT_CONCURRENT_LIB
	-DQT_DEPRECATED_WARNINGS -DQT_DISABLE_DEPRECATED_BEFORE=0x050e00
	-DQT_NO_CAST_FROM_ASCII -DQT_NO_CAST_FROM_BYTEARRAY -DQT_NO_CAST_TO_ASCII -DQT_NO_KEYWORDS
	-DQT_NO_NARROWING_CONVERSIONS_IN_CONNECT -DQT_STRICT_ITERATORS -DQT_USE_QSTRINGBUILDER
	-Dprintercontrol_EXPORTS
)
INCLUDES=(
	-I"$SRC" -I"$WORK/gen" -I"$VEYONINC"
	-isystem "$QTINC" -isystem "$QTINC/QtCore" -isystem "$QTINC/QtGui" -isystem "$QTINC/QtNetwork"
	-isystem "$QTINC/QtWidgets" -isystem "$QTINC/QtConcurrent" -isystem "$QCAINC"
)
"$QTHOST/moc" "${DEFINES[@]}" -I"$SRC" -I"$VEYONINC" -I"$QTINC" -I"$QTINC/QtCore" \
	"$SRC/PrinterControlFeaturePlugin.h" -o "$WORK/gen/moc_PrinterControlFeaturePlugin.cpp"
"$QTHOST/rcc" --name printercontrol "$SRC/printercontrol.qrc" -o "$WORK/gen/qrc_printercontrol.cpp"

# 7) kompilieren (gleiche Defines wie der Veyon-Build, zusätzlich Härtung)
CXXFLAGS=(
	-std=gnu++20 -O2 -fno-exceptions -fvisibility=hidden -fvisibility-inlines-hidden
	-Wall -Wextra -Werror -Wno-attributes
	-fstack-protector-strong -D_FORTIFY_SOURCE=2
)
rm -f "$WORK/obj/"*.o
for f in "$SRC/PrinterControlFeaturePlugin.cpp" "$SRC/PrinterAccessBackend.cpp" "$SRC/WindowsPrinterAccessBackend.cpp" \
         "$SRC/KeepAnEyeOnItLicense.cpp" \
         "$WORK/gen/moc_PrinterControlFeaturePlugin.cpp" "$WORK/gen/qrc_printercontrol.cpp" $BUILDVERSION_SRC; do
	"$CXX" "${CXXFLAGS[@]}" "${DEFINES[@]}" "${INCLUDES[@]}" -c "$f" -o "$WORK/obj/$(basename "${f%.cpp}").o"
done

# 8) linken: direkt gegen die DLLs des Installers, ASLR/DEP aktiv
"$CXX" -shared -o "$WORK/printercontrol.dll" "$WORK/obj/"*.o \
	"$VEYONWIN/veyon-core.dll" "$VEYONWIN/Qt6Core.dll" "$VEYONWIN/Qt6Gui.dll" "$VEYONWIN/Qt6Widgets.dll" \
	"$VEYONWIN/libqca-qt6.dll" -ladvapi32 -liphlpapi \
	-fstack-protector-strong -Wl,-Bstatic -lssp -Wl,-Bdynamic \
	-Wl,--no-undefined -Wl,--dynamicbase -Wl,--nxcompat -Wl,--high-entropy-va

"$STRIP" --strip-unneeded -o "$DIST/printercontrol.dll" "$WORK/printercontrol.dll"

# 9) Prüfen, dass alle Importe in den DLLs des Installers vorhanden sind
python3 "$ROOT/scripts/check-dll-imports.py" "$DIST/printercontrol.dll" "$VEYONWIN"

( cd "$DIST" && sha256sum printercontrol.dll > printercontrol.dll.sha256 )
echo "Fertig: $DIST/printercontrol.dll (Veyon $VERSION, Qt $QTVER)"
