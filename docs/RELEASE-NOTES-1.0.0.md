## PrinterControl 1.0.0: „Drucker sperren“ für Veyon 4.11

Sperrt das Drucken auf den Schülerrechnern. Solange die Sperre aktiv ist, können keine Druckaufträge erteilt werden, weder an lokale noch an Netzwerk- oder virtuelle Drucker.
Gesperrte Rechner sind in Veyon Master an einem Schloss-Symbol zu erkennen. Die Sperre bleibt auch nach einem Neustart bestehen.

**Inoffizielles Plugin, nicht mit Veyon Solutions verbunden.** Bitte vorher den [Haftungsausschluss](../DISCLAIMER.md) lesen.

### Downloads

| Datei | Plattform |
|---|---|
| `printercontrol-1.0.0-windows-x64.zip` | Windows 10/11 x64, Veyon 4.11.4 |
| `printercontrol-1.0.0-linux-x86_64.tar.gz` | Linux x86_64 (Ubuntu 24.04), Veyon 4.11.4 |
| `SHA256SUMS.txt` | Prüfsummen |

Es gibt keinen Installer. Die Installation von Hand beschreibt [docs/INSTALLATION.md](INSTALLATION.md).
Kurz gesagt: Datei in den Veyon-Plugin-Ordner kopieren und den Veyon-Dienst neu starten, auf dem Lehrerrechner **und** auf allen Schülerrechnern.

### Funktionen
- Button „Drucker“ in Veyon Master mit „Drucker sperren“ und „Drucker freigeben“.
- Windows: Sperre über die Druckwarteschlange (Spooler). Linux: Sperre über CUPS/systemd.
- Schloss-Symbol auf der Kachel gesperrter Rechner, Status kommt live vom Rechner.
- Kommandozeile: `veyon-cli printercontrol lock|unlock|status`, z. B. zur Notfall-Entsperrung.
- Der Lehrerrechner wird nie gesperrt.
