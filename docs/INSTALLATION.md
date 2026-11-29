# Installation

Es gibt keinen Installer. Das Plugin ist eine einzelne Datei, die du von Hand in den Plugin-Ordner von Veyon kopierst.

**Wichtig:**
* Installiere das Plugin auf **dem Lehrerrechner (Veyon Master) und auf allen Schülerrechnern (Veyon Service)**.
* Verwende nur die Datei, die zu deiner Plattform und Veyon-Version passt (siehe [README](../README.md#kompatibilität)).
* Für die Installation brauchst du Administrator- bzw. root-Rechte.

---

## 1. Download prüfen (empfohlen)

Lade die Dateien nur von der offiziellen Release-Seite dieses Repositorys herunter.
Vergleiche dann die SHA-256-Prüfsumme mit `SHA256SUMS.txt` aus dem Release.

**Windows (PowerShell):**
```powershell
Get-FileHash .\printercontrol.dll -Algorithm SHA256
```

**Linux:**
```bash
sha256sum -c SHA256SUMS.txt --ignore-missing
```

Stimmt die Prüfsumme nicht überein, darfst du die Datei **nicht** verwenden.

---

## 2. Windows (64 Bit)

Öffne eine **Eingabeaufforderung als Administrator**:

```bat
"C:\Program Files\Veyon\veyon-wcli.exe" service stop
copy /Y printercontrol.dll "C:\Program Files\Veyon\plugins\"
"C:\Program Files\Veyon\veyon-wcli.exe" service start
```

Danach Veyon Master neu starten, falls er geöffnet ist.

Hast du Veyon in einen anderen Ordner installiert, passe den Pfad an. Der richtige Ordner ist der, in dem `screenlock.dll` liegt.

### Auf viele Rechner verteilen

Verteile die drei Befehle oben z. B. per GPO-Startskript, PDQ Deploy, Intune oder opsi.
Beispiel für ein Skript, das neben `printercontrol.dll` liegt (`install-printercontrol.cmd`):

```bat
@echo off
set VEYON=%ProgramFiles%\Veyon
if not exist "%VEYON%\veyon-service.exe" exit /b 1
"%VEYON%\veyon-wcli.exe" service stop
copy /Y "%~dp0printercontrol.dll" "%VEYON%\plugins\" || exit /b 2
"%VEYON%\veyon-wcli.exe" service start
```

### Nach einem Veyon-Update

Der Veyon-Installer leert beim Update den Ordner `plugins`.
**Nach jedem Veyon-Update musst du `printercontrol.dll` erneut kopieren.**
Bringt das Update eine neue Qt-Version mit (z. B. Qt 6.11), ist ein neuer Build des Plugins nötig, siehe [BUILD.md](BUILD.md).

Eine bestehende Druckersperre bleibt beim Update erhalten, weil sie in den Einstellungen der Druckwarteschlange gespeichert ist.

---

## 3. Linux (x86_64)

Die mitgelieferte `printercontrol.so` wurde für **Ubuntu 24.04 und Veyon 4.11.4 mit Qt 6** gebaut.
Für andere Distributionen baust du das Plugin am besten selbst, siehe [BUILD.md](BUILD.md).

1. Plugin-Ordner der Installation herausfinden:
   ```bash
   dirname "$(find /usr/lib* -name 'screenlock.so' -path '*veyon*' 2>/dev/null | head -1)"
   ```
   Üblich ist `/usr/lib/x86_64-linux-gnu/veyon`.
2. Datei kopieren und den Dienst neu starten:
   ```bash
   sudo install -m 0644 -o root -g root printercontrol.so /usr/lib/x86_64-linux-gnu/veyon/
   sudo systemctl restart veyon
   ```

Die Datei darf nur für root beschreibbar sein (`0644`, Besitzer `root`).
Voraussetzung auf den Schülerrechnern: CUPS wird über systemd gestartet (Standard bei Ubuntu, Debian, Fedora, openSUSE).

---

## 4. Prüfen, ob es funktioniert

```bash
veyon-cli feature list | grep Printer                  # Linux
"C:\Program Files\Veyon\veyon-wcli.exe" feature list   # Windows
```

In der Liste müssen `PrinterControl`, `LockPrinters`, `UnlockPrinters` und `PrintersLocked` stehen.
In Veyon Master erscheint dann der Button **„Drucker“**.

Auf einem Schülerrechner kannst du die Funktion auch lokal testen (als Administrator bzw. root):

```bash
veyon-cli printercontrol status     # "Drucker sind freigegeben."
veyon-cli printercontrol lock       # danach Druckversuch: muss scheitern
veyon-cli printercontrol unlock
```

Unter Windows heißt das Programm `veyon-wcli.exe` bzw. `veyon-cli.exe` im Veyon-Ordner.

### Lizenz (nur Lehrer-PCs)

Ohne Lizenz lassen sich die Drucker auf 5 Geräten gleichzeitig sperren. Für mehr:

```bash
veyon-cli printercontrol license request lizenzanfrage.json    # Anfrage an kontakt@keepaneyeonit.de senden
sudo veyon-cli printercontrol license install R204-LEHRER.lic  # Windows: veyon-wcli als Administrator
veyon-cli printercontrol license                               # Status
```

Die Lizenzdatei kann auch von Hand oder per Softwareverteilung nach `%ProgramData%\Veyon\Lizenzen\` bzw. `/etc/veyon/lizenzen/` kopiert werden. Veyon Master liest den Ordner einmal pro Minute neu ein.

## 5. Fehlersuche

| Problem | Lösung |
|---|---|
| Button fehlt in Veyon Master | Plugin auch auf dem Lehrerrechner installiert? Veyon Master neu gestartet? Im Veyon Configurator unter **Master → Funktionen** prüfen, ob die Funktion deaktiviert ist. |
| Button da, Sperre wirkt nicht | Plugin auf dem Schülerrechner installiert und Veyon-Dienst neu gestartet? Zugriffskontrollregeln prüfen. Im Veyon-Log nach „PrinterControl“ suchen. |
| `PrinterControl` fehlt in `feature list` | Falsche Datei für Plattform oder Version, oder falscher Ordner. Im Veyon-Log (Configurator → Protokollierung) nach „printercontrol“ suchen. |
| Kein Schloss-Symbol, obwohl gesperrt | Das Symbol erscheint erst, wenn der Rechner verbunden ist, und nach etwa einer Sekunde. Kachelansicht nicht zu klein wählen. |
| Rechner bleibt gesperrt / Veyon nicht verfügbar | Lokal als Administrator bzw. root: `veyon-cli printercontrol unlock`. Ohne Veyon: siehe unten. |

**Sperre ohne Veyon von Hand aufheben:**

* Windows (Eingabeaufforderung als Administrator):
  ```bat
  sc config Spooler start= auto
  net start Spooler
  ```
* Linux:
  ```bash
  sudo systemctl unmask cups.service cups.socket cups.path
  sudo systemctl start cups.service cups.socket cups.path
  ```

## 6. Deinstallation

**Vorher die Sperre auf allen Rechnern aufheben** („Drucker freigeben“). Ein Entfernen des Plugins hebt eine aktive Sperre nicht auf.

* **Windows:** Dienst stoppen, `C:\Program Files\Veyon\plugins\printercontrol.dll` löschen, Dienst starten.
* **Linux:** `sudo rm /usr/lib/x86_64-linux-gnu/veyon/printercontrol.so && sudo systemctl restart veyon`
