#!/usr/bin/env bash
# Baut printercontrol.so für Linux innerhalb des Veyon-Quellbaums.
#
# Copyright (c) 2026 Julian Rahn [mcjura03]
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Voraussetzungen (Beispiel Ubuntu 24.04): die Pakete aus
#   veyon/.ci/linux.ubuntu.24.04/Dockerfile  (Qt6, QCA, X11, OpenSSL, ...)
#
# Aufruf:  scripts/build-linux.sh [VEYON_TAG]      (Standard: v4.11.4)
# Ergebnis: dist/<VEYON_TAG>/linux/printercontrol.so
#
# Ab Veyon 4.11.5 lädt Veyon nur Plugins, die für genau dieselbe Version (major.minor.patch) gebaut
# wurden. Für jede Veyon-Version wird deshalb ein eigener Arbeitsordner und Build verwendet.

set -euo pipefail

VEYON_TAG="${1:-v4.11.4}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$ROOT/build-linux/$VEYON_TAG"
DIST="$ROOT/dist/$VEYON_TAG/linux"

mkdir -p "$WORK" "$DIST"

if [ ! -d "$WORK/veyon" ]; then
	git clone --depth 1 --branch "$VEYON_TAG" https://github.com/veyon/veyon.git "$WORK/veyon"
	# kldap/kldap-qt5 kommen von invent.kde.org; falls das nicht erreichbar ist, den GitHub-Spiegel nehmen
	if ! git -C "$WORK/veyon" submodule update --init --recursive; then
		git -C "$WORK/veyon" config submodule.3rdparty/kldap.url https://github.com/KDE/kldap.git
		git -C "$WORK/veyon" config submodule.3rdparty/kldap-qt5.url https://github.com/KDE/kldap.git
		git -C "$WORK/veyon" submodule update --init --recursive
	fi
fi

rm -rf "$WORK/veyon/plugins/printercontrol"
cp -r "$ROOT/src/printercontrol" "$WORK/veyon/plugins/printercontrol"

CI_COMMIT_TAG="$VEYON_TAG" cmake -S "$WORK/veyon" -B "$WORK/build" -G Ninja \
	-DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
	-DWITH_LTO=OFF -DWITH_PCH=OFF -DWITH_TRANSLATIONS=OFF
ninja -C "$WORK/build" printercontrol

strip --strip-unneeded -o "$DIST/printercontrol.so" "$WORK/build/plugins/printercontrol/printercontrol.so"
( cd "$DIST" && sha256sum printercontrol.so > printercontrol.so.sha256 )
echo "Fertig: $DIST/printercontrol.so"
