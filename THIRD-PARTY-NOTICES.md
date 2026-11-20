# Hinweise zu Drittkomponenten

## Veyon

Der Aufbau von `PrinterControlFeaturePlugin` (Feature-Definitionen, Steuerung über `controlFeature`,
Verarbeitung im Server) orientiert sich an `plugins/screenlock/ScreenLockFeaturePlugin.cpp` und
`plugins/powercontrol/PowerControlFeaturePlugin.cpp` aus Veyon.

* Copyright © 2017–2026 Tobias Junghans <tobydox@veyon.io>
* Lizenz: GNU General Public License v2 oder später
* Quelle: <https://github.com/veyon/veyon>

Das Plugin wird zur Laufzeit gegen `veyon-core` gelinkt.
Das ist nicht Teil der Release-Dateien, sondern Teil der installierten Veyon-Software.

## Qt

Das Plugin nutzt die Qt-Bibliotheken (Qt Core, Qt Gui) von The Qt Company Ltd. und anderen.
Sie sind **nicht** in den Release-Dateien enthalten. Veyon bringt sie mit.
Für den Windows-Build werden nur die Header aus dem Fedora-Paket `mingw64-qt6-qtbase` sowie `moc` und `rcc` aus den Qt-Quellen verwendet.
Lizenz: GNU LGPL v3 / GPL v2 / GPL v3. Quelle: <https://www.qt.io>, <https://code.qt.io>

## GCC-Laufzeitbibliotheken (nur Windows-DLL)

Die Windows-DLL enthält statisch gelinkte Teile von `libgcc` und `libssp` aus der GNU Compiler Collection.
Diese stehen unter der GPL v3 mit **GCC Runtime Library Exception 3.1**.
Die Ausnahme erlaubt ausdrücklich, sie in Programme unter beliebiger Lizenz einzubinden.
Quelle: <https://gcc.gnu.org>

`libstdc++-6.dll` (ebenfalls GCC Runtime Library Exception) wird dynamisch aus der Veyon-Installation geladen, genau wie bei den offiziellen Veyon-Plugins.

## Symbole

`printer.png`, `printer-locked.png` und `printer-unlocked.png` wurden für dieses Projekt neu erstellt (`scripts/make-icons.py`) und stehen unter derselben Lizenz wie das Projekt (GPL-2.0-or-later).
