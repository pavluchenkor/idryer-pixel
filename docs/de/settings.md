# Bedienung und Menü

Das Panel selbst hat keine Bedientasten. Alles wird in der iDryer-App oder im Portal eingestellt.

## Karte des Panels

| Element | Was es tut |
|---|---|
| **Ausschalten** / **Einschalten** | schaltet den Bildschirm aus oder ein |
| **Helligkeit** | ändert die Helligkeit sofort |
| **Lautstärke** | ändert die Lautstärke und spielt einen Testton |
| Glocke in der Kopfzeile (**Finden — LED blitzen** im Portal) | das Panel gibt einen Ton aus |

Im Portal:

![Karte des Panels](../img/pixel-ui-card.png)

In der App:

![Helligkeit und Lautstärke des Panels in der App](../img/pixel-app-card.png){ width="320" }

Bei ausgeschaltetem Bildschirm bleibt das Panel online, zeigt aber nichts und meldet Ereignisse nicht mit Tönen.

<a id="menu-items"></a>

## Gerätemenü

Im Portal ist das der Block **Gerätemenü** auf der Seite des Panels. In der App sind es die Einstellungen des Panels. Die Menüpunkte heißen auf Englisch.

| Punkt | Werte | Standard | Was er tut |
|---|---|---|---|
| DISPLAY → DISPLAY ON | ein / aus | ein | schaltet den Bildschirm ein |
| DISPLAY → BRIGHTNESS | 0–100 %, Schritt 1 | 40 % | Helligkeit |
| DISPLAY → PSU POWER | 5–100 W, Schritt 5 | 20 W | Leistung Ihres Netzteils |
| DISPLAY → SCREEN TIME | 5–120 s, Schritt 5 | 15 s | wie lange ein Bildschirm zu sehen ist |
| SOUND → VOLUME | 0–100 %, Schritt 1 | 50 % | Lautstärke; 0 bedeutet stumm |
| SOUND → VOLUME LIMIT | 10–100 %, Schritt 5 | 80 % | Grenze der Lautstärke |
| IGNOR EXT CMD | ein / aus | aus | lassen Sie es ausgeschaltet |
| UNITS | 1 | 1 | interner Punkt, ändert sich nicht |
| LANGUAGE | 0–1 | 1 | interner Punkt, bitte nicht ändern |

!!! warning "Schalten Sie IGNOR EXT CMD nicht ein"
    Das Panel erhält den Feed vom Portal in Form von Befehlen. Mit diesem Schalter nimmt es sie nicht mehr an, und der Feed wird nicht aktualisiert.

Im Portal:

![Gerätemenü](../img/pixel-ui-menu.png)

In der App:

![Gerätemenü in der App](../img/pixel-app-menu.png){ width="320" }

<a id="psu-limit"></a>

### Leistung des Netzteils

!!! warning "Achtung"
    Geben Sie die tatsächliche Leistung des Netzteils an. Ist der Wert zu hoch, bricht die Spannung bei hellen Bildschirmen ein: Das Panel verliert die Verbindung oder startet neu.

Das Panel begrenzt die Helligkeit nach diesem Wert. Der Helligkeitsregler kann deshalb höher stehen, als das Panel tatsächlich leuchtet.

| PSU POWER | Höchste Helligkeit |
|---|---|
| 20 W (Standard) | 45 % |
| 35 W (LRS-35-5) | 82 % |
| 50 W (LRS-50-5) | 100 % |

Die Berechnung beruht auf dem geschätzten Verbrauch der Panels, nicht auf einer Messung an Ihrem Aufbau.

### Grenze der Lautstärke

**VOLUME LIMIT** hilft, wenn der Lautsprecher bei voller Lautstärke verzerrt. Bei einer Grenze von 80 % entspricht die Lautstärke 100 % genau 80 % der vollen Tonleistung.

## Töne

Klicken Sie auf den Namen, um den Ton zu hören.

| Ton | Dauer | Wann er erklingt |
|---|---|---|
| [Info](../img/sound-info.wav) | etwa 1 s | der Modus eines Geräts im Feed hat gewechselt, zum Beispiel ist die Trocknung zu Ende; ein Drucker ist fertig; die Lautstärke wurde geändert |
| [Error](../img/sound-error.wav) | etwa 7 s | ein Gerät oder Drucker meldet einen neuen Fehler |
| [Warning](../img/sound-warning.wav) | etwa 5 s | auf einem Bildschirm, für den Sie **Warnung** gewählt haben |

Derselbe Fehler erklingt in den nächsten Durchläufen nicht noch einmal.

Beim Einschalten und beim Ruf über die Glocke spielt das Panel eine Melodie aus fünf Tönen mit farbigen Ringen. Dieselbe Melodie erklingt anstelle der Signaltöne, wenn Sie die Töne nicht mit dem Befehl `uploadfs` geladen haben.

## Firmware aktualisieren

Sie können das Panel vom Computer aus über USB aktualisieren: über [install.idryer.org](https://install.idryer.org/) oder aus dem Quellcode.

Aus dem Quellcode:

1. Öffnen Sie den Ordner, in den Sie die Dateien heruntergeladen haben.
2. Aktualisieren Sie sie:

    ```sh
    git -C idryer-pixel pull
    ```

3. Wechseln Sie in `idryer-pixel` und [laden Sie die Firmware](setup.md#flash-sounds) noch einmal.

Netzwerk, Kopplung und Menüeinstellungen bleiben dabei erhalten. Animationen und Symbole holt sich das Panel nach dem Befehl `uploadfs` neu vom Portal.

Das Panel kann ein Update auch per WLAN vom Portal erhalten. Dann zeigt es **UPDATE** und **DO NOT POWER OFF**.

!!! danger "Gefahr"
    Schalten Sie die Versorgung nicht aus, solange **UPDATE** zu sehen ist.

Die Firmware-Version steht in der ersten Zeile des Verbindungsbildschirms und auf der Seite des Panels.
