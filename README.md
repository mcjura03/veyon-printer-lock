# PrinterControl: „Drucker sperren“ für Veyon

Ein inoffizielles Add-on (Plugin) für [Veyon](https://veyon.io), die freie Software zur Steuerung von Computerräumen.

Das Plugin fügt Veyon Master den Button **„Drucker“** mit den Befehlen **„Drucker sperren“** und **„Drucker freigeben“** hinzu.
Solange die Sperre aktiv ist, können auf den ausgewählten Schülerrechnern **keine Druckaufträge** erteilt werden.
Das gilt für lokale Drucker, Netzwerkdrucker und virtuelle Drucker.

* Auf der Kachel jedes gesperrten Rechners zeigt Veyon Master ein **rotes Drucker-Schloss-Symbol**.
* Die Sperre bleibt auch **nach einem Neustart** des Schülerrechners bestehen, bis sie freigegeben wird.
* Der Lehrerrechner wird nie gesperrt.

> ⚠️ Dies ist **kein offizielles Veyon-Projekt**. Es gibt keine Verbindung zu Veyon Solutions und keine Unterstützung durch Veyon Solutions.
> Bitte lies vor dem Einsatz den [Haftungsausschluss](DISCLAIMER.md).

---

## Kompatibilität

| Plattform                     | Datei                | Getestet mit / gebaut für   |
|-------------------------------|----------------------|-----------------------------|
| Windows 10/11, 64 Bit         | `printercontrol.dll` | Veyon 4.11.4 bis 4.11.6 (x64, Qt 6.10) |
| Linux x86_64 (Ubuntu 24.04)   | `printercontrol.so`  | Veyon 4.11.4 bis 4.11.6, Qt 6          |

**Für jede Veyon-Version gibt es ein eigenes Paket**, z. B. `printercontrol-1.1.0-veyon-4.11.6-windows-x64.zip`.
Veyon lädt ab 4.11.5 nur Plugins, die für genau die installierte Version gebaut wurden. Nach einem Veyon-Update
das Paket für die neue Version installieren. Andere Veyon-Versionen oder Linux-Distributionen brauchen einen eigenen
Build, siehe [docs/BUILD.md](docs/BUILD.md).

## Installation (kurz)

Das Plugin muss auf **dem Lehrerrechner und auf allen Schülerrechnern** installiert werden.

**Windows:**
1. Veyon-Dienst stoppen.
2. `printercontrol.dll` nach `C:\Program Files\Veyon\plugins\` kopieren.
3. Veyon-Dienst starten.

**Linux:**
1. `printercontrol.so` in den Veyon-Plugin-Ordner kopieren, z. B. `/usr/lib/x86_64-linux-gnu/veyon/`.
2. `sudo systemctl restart veyon`

Die ausführliche Anleitung mit Prüfsummen, Verteilung auf viele Rechner und Fehlersuche steht in **[docs/INSTALLATION.md](docs/INSTALLATION.md)**.
Einen Installer gibt es bewusst nicht.

## Benutzung

* In Veyon Master Rechner auswählen (oder keinen, dann gilt es für alle), auf **„Drucker“** klicken und **„Drucker sperren“** bzw. **„Drucker freigeben“** wählen.
* Die Funktion ist auch im Rechtsklick-Menü eines Rechners.
* Fernsteuerung per Kommandozeile:
  `veyon-cli feature start <host> LockPrinters` bzw. `veyon-cli feature start <host> UnlockPrinters`
  (unter Windows `veyon-wcli`).
* Lokal auf einem Rechner (mit Administrator- bzw. root-Rechten), z. B. als Notfall-Entsperrung:
  `veyon-cli printercontrol lock`, `veyon-cli printercontrol unlock`, `veyon-cli printercontrol status`

## Lizenz für den Lehrer-PC

Ab dieser Version gibt es eine **Jahreslizenz pro Lehrer-PC**. Sie legt fest, auf wie vielen Geräten gleichzeitig die Drucker gesperrt sein dürfen. **Ohne Lizenz sind es 5 Geräte.**

* Wählt die Lehrkraft mehr Geräte aus, als die Lizenz erlaubt, kommen die ersten in Namensreihenfolge dran. Bereits gesperrte Geräte zählen mit. Veyon Master zeigt dazu einen Hinweis.
* **Freigeben geht immer**, auch ohne Lizenz. Gesperrte Geräte bleiben gesperrt, wenn die Lizenz abläuft.
* Die Lizenz gehört nur auf die **Lehrer-PCs**, die Schülerrechner prüfen nichts. Sie gilt für den Rechner, dessen fest eingebauter Netzwerkadapter (LAN oder WLAN) in der Lizenz steht. USB-, Docking- und VPN-Adapter zählen nicht.
* Anfrage erzeugen und an kontakt@keepaneyeonit.de senden:
  `veyon-cli printercontrol license request <datei>` (unter Windows `veyon-wcli`)
* Lizenz installieren (als Administrator bzw. root):
  `veyon-cli printercontrol license install <datei.lic>`
  Die Datei landet in `%ProgramData%\Veyon\Lizenzen\` bzw. `/etc/veyon/lizenzen/`.
* Status anzeigen: `veyon-cli printercontrol license`
* Eine Lizenz kann mehrere Add-ons enthalten (`printercontrol`, `printercontrol`, `inputlock`, `keepaneyeonit`). Dieselbe Datei gilt dann für alle.
* Bei `veyon-cli feature start` gilt die Grenze je Aufruf.

Die Lizenzprüfung regelt die Nutzung der ausgelieferten Builds im Rahmen des Vertrags mit der Schule. Die Rechte aus der GPL bleiben unberührt.

## Wie funktioniert das?

| Plattform | Sperren | Freigeben |
|-----------|---------|-----------|
| Windows   | Dienst **Druckwarteschlange** (`Spooler`) auf Starttyp „Deaktiviert“ setzen und anhalten (abhängige Dienste wie Fax vorher stoppen) | Starttyp „Automatisch“, Dienst starten |
| Linux     | CUPS-Units `cups.service`, `cups.socket`, `cups.path` per systemd **maskieren** und stoppen | demaskieren und starten |

Ohne Druckwarteschlange bzw. CUPS kann keine Anwendung drucken. Weil der Zustand im System gespeichert ist (Starttyp bzw. Maskierung), hilft auch kein Neustart.
Das Schloss-Symbol in Veyon Master zeigt immer den **tatsächlichen** Zustand des Rechners, nicht nur den letzten Befehl.

Veyon Service bzw. Server läuft unter Windows als SYSTEM und unter Linux als root, deshalb sind keine zusätzlichen Rechte nötig.
Sperren und Freigeben laufen in einem eigenen Thread, damit Bildschirmübertragung und Fernsteuerung nicht hängen.

Details stehen in [docs/SECURITY-REVIEW.md](docs/SECURITY-REVIEW.md).

### Gut zu wissen

* Druckaufträge, die **vor** der Sperre abgeschickt wurden und noch in der Warteschlange liegen, werden nach der Freigabe gedruckt.
* Unter Windows ist auch „Microsoft Print to PDF“ gesperrt. Unter Linux funktioniert „In Datei drucken“ im GTK-Druckdialog weiter, weil es CUPS nicht benutzt.
* Beim Freigeben wird die Druckwarteschlange unter Windows immer auf „Automatisch“ gesetzt, den Standard von Windows.

## Projektstruktur

```
src/printercontrol/     Quellcode des Plugins (wird in veyon/plugins/ eingebunden)
scripts/                Build-Skripte für Linux und Windows (Cross-Build mit MinGW), Prüfskript, Symbole
tests/                  Test des Server-Pfads und systemctl-Ersatz für Container
docs/                   Installation, Build, Sicherheitsprüfung, Release-Notes
LICENSE                 GNU GPL v2
DISCLAIMER.md           Haftungsausschluss und rechtliche Hinweise
SECURITY.md             Sicherheitslücken melden
THIRD-PARTY-NOTICES.md  Hinweise zu Drittkomponenten
CHANGELOG.md            Änderungen
```

## Lizenz

Copyright © 2026 Julian Rahn [mcjura03]

Der Aufbau des Plugins orientiert sich an `ScreenLockFeaturePlugin` und `PowerControlFeaturePlugin` aus Veyon,
Copyright © 2017–2026 Tobias Junghans.

Dieses Programm ist freie Software. Du kannst es unter den Bedingungen der **GNU General Public License, Version 2 oder (nach deiner Wahl) jeder späteren Version** weitergeben und/oder verändern.
Den vollständigen Lizenztext findest du in [LICENSE](LICENSE).

„Veyon“ ist ein Name bzw. eine Marke von Veyon Solutions. Er wird hier nur verwendet, um die Kompatibilität zu beschreiben.
