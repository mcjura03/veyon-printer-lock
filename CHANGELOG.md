# Changelog

Das Format orientiert sich an [Keep a Changelog](https://keepachangelog.com/de/1.1.0/). Die Versionen folgen [Semantic Versioning](https://semver.org/lang/de/).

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
