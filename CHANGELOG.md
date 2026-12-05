# Changelog

Das Format orientiert sich an [Keep a Changelog](https://keepachangelog.com/de/1.1.0/). Die Versionen folgen [Semantic Versioning](https://semver.org/lang/de/).

## [1.1.0] – 2026-12-05

### Hinzugefügt
- Jahreslizenz pro Lehrer-PC: Drucker werden auf höchstens so vielen Geräten gleichzeitig gesperrt, wie die Lizenz erlaubt
  (ohne Lizenz 5). Werden mehr ausgewählt, kommen die ersten in Namensreihenfolge dran; Veyon Master zeigt einen Hinweis.
  Freigeben und die Notfall-Entsperrung `veyon-cli printercontrol unlock` sind nie eingeschränkt.
- Lizenzdatei `*.lic` (signiert, an die dauerhafte MAC eines fest eingebauten Adapters gebunden) in
  `%ProgramData%\Veyon\Lizenzen` bzw. `/etc/veyon/lizenzen`.
- Kommandozeile: `veyon-cli printercontrol license`, `license request [datei]`, `license install <datei>`.
- Lizenzmodul identisch mit KeepAnEyeOnIT und InputLock (`KeepAnEyeOnItLicense.*`). Builds ohne öffentlichen
  Schlüssel in `KeepAnEyeOnItLicenseKeys.h` begrenzen nichts.
- Lizenzschlüssel `k1` ist eingetragen, die Prüfung ist aktiv: Lehrer-PCs ohne Lizenz sperren höchstens 5 Geräte gleichzeitig.

### Geändert
- Windows-Build: zusätzlich gegen `Qt6Widgets.dll`, `libqca-qt6.dll` (aus Veyon) und `iphlpapi` gelinkt.
- Releases gibt es jetzt **pro Veyon-Version** (4.11.4 bis 4.11.6), jeweils für Windows x64 und Linux x86_64, mit
  `INSTALLATION.txt`, `LICENSE`, `DISCLAIMER.md` und `THIRD-PARTY-NOTICES.md` (`scripts/package-release.sh`).
- Haftungsausschluss: unentgeltlicher Download und Jahreslizenz getrennt.

### Behoben
- Windows-Build exportiert `veyonPluginBuildVersion()` wie `build_veyon_plugin()` ab Veyon 4.11.5. Ohne diese
  Funktion lädt Veyon ab 4.11.5 das Plugin nicht; PrinterControl 1.0.0 läuft daher nur mit Veyon 4.11.4.

## [1.0.0] – 2026-11-20

### Hinzugefügt
- Erste Version: Funktion „Drucker sperren“ / „Drucker freigeben“ für Veyon 4.11.4.
- Windows: Sperre über den Dienst Druckwarteschlange (`Spooler`), inklusive abhängiger Dienste.
- Linux: Sperre über die CUPS-Units von systemd (maskieren und stoppen).
- Statusanzeige in Veyon Master: Schloss-Symbol auf der Kachel gesperrter Rechner.
- Kommandozeile: `veyon-cli printercontrol lock|unlock|status|help`.
- Builds: `printercontrol.dll` (Windows x64) und `printercontrol.so` (Ubuntu 24.04).
- Build-Skripte, Importprüfung für die Windows-DLL, Test des Server-Pfads, Dokumentation, Haftungsausschluss, Sicherheitsrichtlinie.

### Sicherheit
- `systemctl` wird nur aus den Systemordnern (`/usr/bin`, `/bin`, `/usr/sbin`, `/sbin`) gestartet, nie über `PATH`.
- Windows-DLL gehärtet: Stack-Protector, `_FORTIFY_SOURCE=2`, ASLR, DEP, `-Wall -Wextra -Werror`.
