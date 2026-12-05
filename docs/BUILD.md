# Selbst bauen

Das Plugin wird gegen **genau die Veyon-Version** gebaut, die auf den Rechnern läuft.
Die Skripte nehmen standardmäßig `v4.11.4`. Eine andere Version gibst du als Parameter an, z. B. `scripts/build-linux.sh v4.11.5`.
Ab Veyon 4.11.5 ist ein Build pro Version Pflicht: Veyon prüft beim Laden die Funktion `veyonPluginBuildVersion()` und lehnt Plugins ab, die für eine andere Version gebaut wurden. Der Windows-Build erzeugt sie aus `cmake/modules/VeyonPluginBuildVersion.cpp.in` von Veyon, der Linux-Build über `build_veyon_plugin()`.

## Linux

Voraussetzungen sind die Build-Abhängigkeiten von Veyon für deine Distribution.
Du findest sie in `veyon/.ci/linux.<distribution>/Dockerfile`, z. B. für Ubuntu 24.04:

```bash
sudo apt install git cmake ninja-build g++ qt6-base-dev qt6-5compat-dev qt6-l10n-tools qt6-tools-dev \
  qt6-declarative-dev qt6-httpserver-dev qt6-websockets-dev libpipewire-0.3-dev libspa-0.2-dev xorg-dev \
  libfakekey-dev libvncserver-dev libssl-dev libpam0g-dev libproc2-dev libldap2-dev libsasl2-dev \
  libqca-qt6-dev libqca-qt6-plugins libavcodec-dev libavformat-dev libavutil-dev libswscale-dev
scripts/build-linux.sh
```

Das Ergebnis liegt in `dist/<VEYON_TAG>/linux/printercontrol.so`.

Alternativ kannst du `src/printercontrol` von Hand nach `veyon/plugins/printercontrol` kopieren und Veyon ganz normal mit CMake bauen.
Das Plugin wird dann automatisch mitgebaut und mit installiert.

## Windows (Cross-Build unter Linux)

Veyon für Windows wird offiziell mit MinGW-w64 unter Linux gebaut. Dieses Skript macht das auch, braucht dafür aber keinen kompletten Windows-Build von Qt und Veyon:

```bash
sudo apt install git curl python3 cmake ninja-build g++ g++-mingw-w64-x86-64-posix \
                 binutils-mingw-w64-x86-64 libqca-qt6-dev p7zip-full rpm2cpio cpio
scripts/build-windows-mingw.sh
```

Das Ergebnis liegt in `dist/<VEYON_TAG>/windows-x64/printercontrol.dll`. Der erste Durchlauf dauert etwa 5 Minuten, die meiste Zeit braucht `moc`; weitere Veyon-Versionen mit derselben Qt-Version nutzen das gebaute `moc` mit.

Release-Pakete aller gebauten Versionen: `scripts/package-release.sh 1.1.0 v4.11.4 v4.11.5 v4.11.6` (Ergebnis in `dist/release-1.1.0/`).

So funktioniert das Skript:
1. Es lädt den **offiziellen Veyon-Installer** von GitHub und entpackt ihn. Gelinkt wird direkt gegen dessen `veyon-core.dll`, `Qt6Core.dll` und `Qt6Gui.dll`.
2. Es liest die Qt-Version aus der mitgelieferten `Qt6Core.dll` (Veyon 4.11.4: Qt 6.10.3) und lädt die MinGW-Header dieser Version aus dem Fedora-Paket `mingw64-qt6-qtbase`. Gesucht wird die gleiche Minor-Version mit gleicher oder kleinerer Patch-Version. Mit `QT_RPM_URL=…` gibst du das Paket von Hand vor.
3. `moc` und `rcc` werden in genau dieser Qt-Version aus den Qt-Quellen für Linux gebaut. Das Ubuntu-Qt 6.4 ist dafür zu alt: Das Format der moc-Ausgabe hat sich geändert.
4. Kompiliert wird mit denselben Defines wie im Veyon-Build, dazu `-Wall -Wextra -Werror`, Stack-Protector und `_FORTIFY_SOURCE=2`. ASLR und DEP sind aktiv.
5. `scripts/check-dll-imports.py` prüft am Ende, ob jedes importierte Symbol in den DLLs des Installers vorhanden ist.

`libstdc++-6.dll` wird wie bei den offiziellen Veyon-Plugins aus der Veyon-Installation geladen.

Benötigte Downloads: `github.com` (Veyon-Quellen, Installer, Qt-Quellen) und `dl.fedoraproject.org` (MinGW-Qt).

## Tests

`tests/ServerPathTest.cpp` prüft den Weg Veyon Master → Veyon Server über den echten `FeatureManager` von Veyon.
Er wird gegen einen Linux-Build von Veyon gebaut (nach `scripts/build-linux.sh`, Build-Ordner `build-linux/build`):

```bash
B=build-linux/build
# Plattform-Plugin wird zum Laden der Plugins gebraucht; GCC 13 meldet darin einen Fehlalarm
cmake -DCMAKE_CXX_FLAGS=-Wno-error=maybe-uninitialized $B
ninja -C $B linux-platform
mkdir -p $B/lib/x86_64-linux-gnu/veyon
ln -sf $PWD/$B/plugins/platform/linux/linux-platform.so $PWD/$B/plugins/printercontrol/printercontrol.so \
       $B/lib/x86_64-linux-gnu/veyon/
g++ -std=gnu++20 -DQT_NO_KEYWORDS -I build-linux/veyon/core/src -I $B/core/src -I /usr/include/Qca-qt6/QtCrypto \
    $(pkg-config --cflags Qt6Core Qt6Gui Qt6Network Qt6Widgets) tests/ServerPathTest.cpp -o $B/cli/servertest \
    -L $B/core -lveyon-core $(pkg-config --libs Qt6Core Qt6Gui Qt6Network Qt6Widgets) -Wl,-rpath,$PWD/$B/core
sudo QT_QPA_PLATFORM=offscreen $B/cli/servertest
```

Achtung: Der Test **sperrt und entsperrt das Drucken wirklich** auf dem Rechner, auf dem er läuft.
In Containern ohne systemd ersetzt `tests/fake-systemctl.sh` das echte `systemctl` (siehe Kommentar im Skript).

## Reproduzierbarkeit

Die Release-Dateien wurden mit genau diesen Skripten auf Ubuntu 24.04 erzeugt:
Linux mit GCC 13 und Qt 6.4.2, Windows mit MinGW-w64 GCC 13 (posix) gegen die Qt-6.10.3-Header aus `mingw64-qt6-qtbase-6.10.3-2.fc43`.
Die SHA-256-Prüfsummen stehen im jeweiligen Release.
