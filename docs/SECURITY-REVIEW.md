# Sicherheitsprüfung (Version 1.0.0)

Stand: 20.11.2026. Geprüft wurden alle Dateien in `src/printercontrol` und die Build-Skripte.

## Angriffsfläche

| Eingang | Bewertung |
|---|---|
| Feature-Nachrichten über das Netzwerk (Master → Service) | Kommen nur über die **authentifizierte** Veyon-Verbindung an. Zugriffskontrolle macht Veyon selbst; per Configurator deaktivierte Funktionen verwirft Veyon vor dem Plugin. Das Plugin wertet nur Feature-UID und Befehl aus (`LockPrinters` + `Lock`, `UnlockPrinters` + `Unlock`). Andere Kombinationen werden verworfen. Parameter (`arguments`) werden bewusst ignoriert. |
| Statusabfrage (`isFeatureActive`) | Liefert nur „gesperrt ja/nein“. Keine Daten über Drucker, Aufträge oder Benutzer. |
| Kommandozeile (`veyon-cli printercontrol …`) | Nur lokal. Ohne Administrator- bzw. root-Rechte schlagen Sperren und Freigeben fehl, weil das Betriebssystem den Zugriff verweigert. |
| Systemaufrufe Windows | Nur Service Control Manager, fest auf den Dienst `Spooler` und dessen abhängige Dienste. |
| Systemaufrufe Linux | `systemctl` über `QProcess` mit fester Argumentliste, **ohne Shell**. Gesucht wird nur in `/usr/bin`, `/bin`, `/usr/sbin`, `/sbin`, nie über `PATH`. Unit-Namen sind fest im Code. |
| Dateien, Registry, Umgebungsvariablen | Gelesen wird nur, ob `/etc/systemd/system/cups.service` bzw. `/run/systemd/system/cups.service` ein Link auf `/dev/null` ist. Keine Umgebungsvariablen. |
| Eigene Netzwerkverbindungen | Keine. |

## Befunde und Maßnahmen

| Nr. | Befund | Schwere | Status |
|---|---|---|---|
| 1 | `systemctl` wurde zunächst über `PATH` gesucht. Bei einer manipulierten `PATH`-Variable hätte root ein fremdes Programm starten können. | mittel | **behoben** in 1.0.0: nur feste Systemordner |
| 2 | Stoppen und Starten von Diensten dauert mehrere Sekunden. Im Hauptthread hätte das Bildübertragung und Fernsteuerung blockiert. | niedrig (Verfügbarkeit) | **behoben**: eigener Thread, Aufträge nacheinander abgearbeitet (max. 1 Thread). Getestet: Nachrichtenverarbeitung < 100 ms. |
| 3 | Die Sperre ist ein Systemzustand und überdauert Neustart, Beenden von Veyon Master und Entfernen des Plugins. Eine vergessene Sperre bleibt bestehen. | niedrig (Verfügbarkeit) | **gemindert**: Schloss-Symbol in Veyon Master zeigt den echten Zustand; Notfall-Entsperrung per `veyon-cli` und von Hand dokumentiert ([INSTALLATION.md](INSTALLATION.md#5-fehlersuche)). Bewusste Entscheidung, damit Schüler die Sperre nicht durch Neustart umgehen. |
| 4 | Windows: Beim Freigeben wird der Starttyp immer auf „Automatisch“ gesetzt, auch wenn er vorher anders war. Abhängige Dienste (z. B. Fax) werden nicht wieder gestartet. | niedrig (Funktion) | dokumentiert |
| 5 | Die Sperre betrifft den ganzen Rechner, also alle Benutzer, auch Administratoren, die dort angemeldet sind. | Hinweis | dokumentiert; der Lehrerrechner wird nie gesperrt (`removeLocalHostInterfaces()`) |
| 6 | Wer auf dem Schülerrechner Administrator- bzw. root-Rechte hat, kann die Sperre selbst aufheben. | Hinweis | Prinzipbedingt. Schüler dürfen keine Administratorrechte haben. |
| 7 | Andere Druckwege ohne Spooler bzw. CUPS werden nicht gesperrt: direkte Netzwerkverbindung zum Drucker (z. B. Port 9100, Weboberfläche des Druckers), unter Linux „In Datei drucken“ in GTK. | niedrig | dokumentiert. Für Prüfungen mit strengen Anforderungen zusätzlich die Druckerports in der Firewall sperren. |
| 8 | Aufträge, die vor der Sperre in der Warteschlange lagen, werden nach der Freigabe gedruckt. | Hinweis | dokumentiert |
| 9 | Mehrere Lehrkräfte bzw. Master können sich gegenseitig sperren oder freigeben. | niedrig | wie bei Veyon üblich; über die Zugriffskontrolle regelbar |
| 10 | Wer den Plugin-Ordner beschreiben kann, kann beliebigen Code als SYSTEM bzw. root ausführen. | Hinweis | Betrifft alle Veyon-Plugins. Ordnerrechte müssen restriktiv sein. Prüfsummen aus dem Release prüfen. |
| 11 | Release-Binärdateien stammen aus einem inoffiziellen Build (Cross-Build). | Hinweis | Build-Skripte liegen bei, damit das Ergebnis nachvollziehbar ist. Die Windows-DLL wird gegen die DLLs des offiziellen Installers gelinkt, und jedes importierte Symbol wird geprüft (`scripts/check-dll-imports.py`). SHA-256-Prüfsummen im Release. |
| 12 | Härtung der Windows-DLL | — | umgesetzt: `-fstack-protector-strong`, `_FORTIFY_SOURCE=2`, ASLR (`--dynamicbase`, `--high-entropy-va`), DEP (`--nxcompat`), `-Wall -Wextra -Werror` |

## Nicht betroffen

* Keine Speicherverwaltung von Hand. Das Backend gehört einem `std::unique_ptr`, Dienst-Handles unter Windows einem RAII-Wrapper (`ScopedServiceHandle`). Der Destruktor des Plugins wartet auf laufende Aufträge, bevor das Backend freigegeben wird.
* Das Backend wird nur im Hauptthread angelegt. Der Arbeitsthread nutzt es erst danach. Der Status-Cache wird nur im Hauptthread gelesen und geschrieben; der Arbeitsthread setzt nur ein `std::atomic<bool>`.
* Keine Formatstrings mit Daten aus dem Netzwerk, keine Puffer mit Daten von außen. Die Puffer für `EnumDependentServices` und `QueryServiceConfig` werden in der von Windows gemeldeten Größe angelegt.
* Wartezeiten auf Dienste sind begrenzt (Windows 30 s, `systemctl` 60 s). Ein hängender Dienst blockiert das Plugin nicht dauerhaft.
