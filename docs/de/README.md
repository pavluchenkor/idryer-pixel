# iDryer PIXEL

![iDryer PIXEL und Beispielbildschirme](../img/pixel-hero.jpg)

iDryer PIXEL ist ein LED-Panel mit 128×32 Punkten und einem ESP32-S3-Controller. Es zeigt im Wechsel:

- Ihre iDryer-Geräte: Trockner, Lagersysteme, Kammerheizungen;
- 3D-Drucker in Ihrem lokalen Netzwerk;
- Abonnenten und Zuschauer von YouTube, Mitglieder von Discord;
- Werte von Websites und aus Ihren eigenen Skripten;
- Animationen.

Jedes Gerät des iDryer-Projekts bringt eigene fertige Bildschirme mit, das Panel zeigt sie nacheinander. Außerdem können Sie eigene Bildschirme zusammenstellen: aus den Daten Ihrer Geräte und aus externen [Quellen](sources.md) wie Druckern, YouTube, Discord, Websites und Ihren Skripten.

Was in welcher Reihenfolge erscheint, stellen Sie im Portal [portal.idryer.org](https://portal.idryer.org/) oder in der iDryer-App ein.

![PIXEL im Regal: Trocknung, Feuchtediagramm, Drucker](../img/pixel-photo-shelf.jpg)

Ein fertiges PIXEL im Regal. Oben ein Trockner bei der Arbeit, unten ein Feuchtediagramm und ein Drucker im Leerlauf.

## Was Sie brauchen

Sie bauen PIXEL selbst aus fertigen Modulen. Das Gehäuse kommt aus dem 3D-Drucker.

| Was | Anzahl | Hinweis |
|---|---|---|
| Controller Huidu HD-WF2 oder ESP32-S3-DevKitC-1 (8 MB Flash) | 1 | HD-WF2 ist die Hauptvariante |
| HUB75-Panel 64×32, P4, 1/16 Scan | 2 | werden nebeneinander montiert |
| Netzteil **5 V** | 1 | MEAN WELL LRS-35-5 oder LRS-50-5 |
| Verstärker MAX98357A und Lautsprecher 4–8 Ω | je 1 | für den Ton |
| Keramikkondensator 470 pF | 1 | für HD-WF2, falls der Ton aussetzt |
| USB-Kabel mit Datenleitungen | 1 | zum Flashen |
| Dupont-Kabel, Buchse–Buchse | Set | bis 20 cm |
| Telefon mit der iDryer-App | 1 | für WLAN-Einrichtung und Kopplung |
| Computer | 1 | zum Flashen |

Die vollständige Liste mit Anforderungen und Links steht in der [Stückliste](bom.md). Die Gehäuseteile finden Sie unter [Druckmodelle](cad.md).

Außerdem brauchen Sie ein **2,4-GHz**-WLAN mit Internetzugang und ein iDryer-Konto. Das Konto ist kostenlos, Sie legen es auf [portal.idryer.org](https://portal.idryer.org/) oder in der App an.

!!! note "Hinweis"
    Das Projekt befindet sich in einer frühen Entwicklungsphase. Bildschirme, Schaltflächen und Namen können sich ändern.

## Kurzer Ablauf

!!! danger "Versorgung: nur 5 V"
    Ein Netzteil mit 12 V oder 24 V darf nicht verwendet werden.

!!! warning "Achtung"
    Verbinden oder trennen Sie Panels und Verstärker niemals bei eingeschalteter Versorgung.

1. Laden Sie Firmware und Töne auf den Controller, solange die Panels noch nicht angeschlossen sind: [Firmware](setup.md#flash-firmware).
2. Bauen Sie das Gehäuse zusammen und verbinden Sie die Kabel bei ausgeschalteter Versorgung: [Zusammenbau](assembly.md) und [Anschluss](wiring.md).
3. Schalten Sie das Panel ein. Es zeigt **WI-FI SETUP** und einen QR-Code.
4. Scannen Sie den Code mit dem Telefon. Übergeben Sie dem Panel in der iDryer-App Name und Passwort des Netzwerks: [WLAN einrichten](setup.md#wifi).
5. Koppeln Sie das Panel dort auch gleich mit Ihrem Konto: [Kopplung](setup.md#account).
6. Stellen Sie im Portal oder in der App im Gerätemenü die Leistung Ihres Netzteils ein: **DISPLAY → PSU POWER**, siehe [Menü](settings.md#menu-items).
7. Stellen Sie den Feed zusammen: [Feed und Bildschirme](feed.md).

## Das erste Bild

Solange Sie den Feed nicht geändert haben, zeigt das Panel nacheinander Ihre eigenen Bildschirme, die Geräte des Kontos, die gerade online sind, und die Drucker.

Gibt es nichts anzuzeigen, bleibt das Panel auf dem Bildschirm **ONLINE** mit der Zeile **WAITING FOR DATA**. Das ist normal. Fügen Sie dem Feed etwas hinzu: eine [Datenquelle](sources.md), eine Animation oder einen Bildschirm aus der Galerie.

## Abschnitte

| Abschnitt | Inhalt |
|---|---|
| [Gehäuse zusammenbauen](assembly.md) | Reihenfolge des Zusammenbaus mit Fotos |
| [Anschluss](wiring.md) | welches Kabel wohin gehört |
| [Feed und Bildschirme](feed.md) | was das Panel zeigt, Bildschirm-Editor, Animationen, Symbole, Galerie |
| [Datenquellen](sources.md) | Drucker, YouTube, Discord, Zahlen von Websites, eigene Werte |
| [Bambu Lab prüfen](bambu-check.md) | wie Sie erfahren, ob iDryer Ihren Drucker versteht |
| [Bedienung und Menü](settings.md) | Ein/Aus, Helligkeit, Ton, Einstellungen, Update |
| [Fehlerbehebung](troubleshooting.md) | was zu tun ist, wenn etwas nicht funktioniert |

Jedes Panel hat seinen eigenen Feed. Quellen, Bildschirme, Animationen und Symbole teilen sich alle PIXEL Ihres Kontos.

## Hilfe

- [Forum](https://forum.idryer.org)
- [Telegram](https://t.me/iDryer)
- [Discord](https://discord.gg/jGce5eeHHz)
