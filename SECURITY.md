# Sicherheitsrichtlinie

## Unterstützte Versionen

| PrinterControl | Veyon  | Unterstützt |
|----------------|--------|-------------|
| 1.0.x          | 4.11.x | ✅          |

## Sicherheitslücke melden

Bitte melde Sicherheitslücken **nicht** als öffentliches Issue.
Nutze stattdessen die Funktion **„Report a vulnerability“** (GitHub Private Vulnerability Reporting) im Tab *Security* dieses Repositorys.

Hilfreich sind:
* betroffene Version von PrinterControl und Veyon, Betriebssystem,
* Schritte zum Nachstellen,
* mögliche Auswirkungen.

Ich melde mich nach Möglichkeit innerhalb von 14 Tagen.
Dies ist ein privates Freizeitprojekt, daher kann ich keine festen Reaktionszeiten zusagen.

Betrifft die Lücke **Veyon selbst** (z. B. Authentifizierung oder Zugriffskontrolle), melde sie bitte direkt an das Veyon-Projekt: <https://github.com/veyon/veyon/security>.

## Sicherheitsmodell (kurz)

* Das Plugin nutzt **ausschließlich** die Authentifizierung und Zugriffskontrolle von Veyon. Wer die Funktion auf einem Rechner starten darf, legen die Veyon-Einstellungen fest (Schlüsseldateien bzw. Anmeldung, Zugriffskontrollregeln).
* Es öffnet keine eigenen Netzwerkports.
* Es verarbeitet keine Parameter aus Netzwerknachrichten. Ausgewertet werden nur die Feature-ID und der Befehl „Lock“ bzw. „Unlock“.
* Es ändert ausschließlich den Dienst Druckwarteschlange (Windows) bzw. die CUPS-Units (Linux). Alle Namen und Pfade sind fest im Code hinterlegt. Es gibt keine Shell-Aufrufe.
* Das Plugin wird aus dem Veyon-Programmordner geladen. Dieser Ordner darf nur für Administratoren bzw. root beschreibbar sein.

Die Ergebnisse der Code-Prüfung stehen in [docs/SECURITY-REVIEW.md](docs/SECURITY-REVIEW.md).
