# Firmware und erster Start

!!! warning
    Verbinden oder trennen Sie Panels und Verstärker niemals bei eingeschalteter Versorgung.

<a id="flash-firmware"></a>

## Firmware laden

Flashen Sie den Controller vor dem Zusammenbau. Panels und Netzteil brauchen Sie dafür nicht: Der Controller wird über USB versorgt.

### Im Browser

PIXEL erscheint im Installer zusammen mit der ersten Firmware-Veröffentlichung.

1. Verbinden Sie den Controller über ein USB-Kabel mit Datenleitungen mit dem Computer: den HD-WF2 am USB-A-Anschluss, den DevKitC-1 am Anschluss **UART**.
2. Öffnen Sie [install.idryer.org](https://install.idryer.org/) in Chrome oder Edge und wählen Sie **iDryer Pixel**.
3. Wählen Sie Ihren Controller.
4. Klicken Sie auf **Connect** und wählen Sie den Port.
5. Klicken Sie auf **Install** und warten Sie, bis der Vorgang fertig ist.

Weiter geht es mit [Gehäuse zusammenbauen](assembly.md) und [Anschluss](wiring.md).

### Aus dem Quellcode

!!! warning "Bauen ist noch nicht möglich"
    Das Bauen aus dem Quellcode funktioniert nach der nächsten Veröffentlichung von idryer-core. Der öffentlichen Version der Bibliothek fehlen noch Teile, die PIXEL braucht.

Dieser Weg ist für alle, die die Firmware ändern. Wenn Sie nur ein PIXEL bauen, nehmen Sie den Browser. Die Firmware wird mit [PlatformIO](https://platformio.org/) gebaut, die Befehle geben Sie im Terminal ein.

Sie brauchen PlatformIO, Git und ein USB-Kabel mit Datenleitungen:

| Controller | Kabel und Anschluss | Umgebung |
|---|---|---|
| Huidu HD-WF2 | USB-A auf USB-A (Stecker–Stecker), USB-A-Anschluss der Platine | `hd-wf2-prod` |
| ESP32-S3-DevKitC-1 | Kabel passend zur Platine, Anschluss **UART** | `esp32s3-devkitc-prod` |

#### Dateien herunterladen

Die Firmware braucht die iDryer-Bibliothek. Sie liegt in einem eigenen Repository, und die Ordner müssen genau so liegen, wie es die Befehle vorgeben. Führen Sie beide Befehle im selben Ordner aus, der Ordner `docs` wird automatisch angelegt:

```sh
git clone https://github.com/pavluchenkor/idryer-pixel
git clone https://github.com/pavluchenkor/idryer-core docs/idryer-core
cd idryer-pixel
```

<a id="flash-sounds"></a>

#### Firmware und Töne laden

Verbinden Sie den Controller mit dem Computer und ermitteln Sie seinen Port:

```sh
pio device list
```

Die Befehle unten gelten für den HD-WF2. Für den DevKitC ersetzen Sie `hd-wf2-prod` durch `esp32s3-devkitc-prod`. Statt `<Port>` setzen Sie Ihren Port ein, zum Beispiel `/dev/cu.usbserial-210`.

1. Laden Sie die Firmware:

    ```sh
    pio run -e hd-wf2-prod -t upload --upload-port <Port>
    ```

2. Laden Sie die Töne:

    ```sh
    pio run -e hd-wf2-prod -t uploadfs --upload-port <Port>
    ```

Der erste Build dauert einige Minuten.

!!! note
    Geben Sie den Port immer an. So landet die Firmware nicht auf einem anderen Gerät, und es wird kein fremder Port gesucht.

!!! warning "Der Befehl uploadfs löscht die Dateien auf dem Panel"
    Zusammen mit den Tönen werden auch die Animationen und Symbole überschrieben, die vom Portal kamen. Das Panel fordert sie beim Portal neu an.

### HD-WF2: wenn sich die Platine nicht flashen lässt

Normalerweise versetzt PlatformIO die Platine selbst in den Download-Modus. Reagiert die Platine nicht über USB, flashen Sie sie über einen USB-UART-Adapter mit **3,3-V**-Logik.

![UART-Anschluss und GPIO0-Kontakte auf dem HD-WF2](../img/pixel-hd-wf2-uart.png)

| Anschluss | Kontakte |
|---|---|
| UART, 4 Kontakte | GND (Markierung ◁), RX, TX, 5V |
| Download-Modus, 2 Kontakte | GND (quadratisches Pad), GPIO0 |

!!! warning
    Wenn die Platine über die Klemme versorgt wird, schließen Sie den 5V-Kontakt des Adapters nicht an. Entscheiden Sie das, bevor Sie die Kabel verbinden.

1. Schalten Sie die Versorgung aus.
2. Verbinden Sie TX des Adapters mit RX der Platine, RX des Adapters mit TX der Platine und GND mit GND.
3. Verbinden Sie GPIO0 mit GND.
4. Versorgen Sie die Platine: vom 5-V-Netzteil über die Klemme oder vom 5V-Kontakt des Adapters, aber nie von beiden zugleich.
5. Laden Sie die Firmware.
6. Schalten Sie die Versorgung aus.
7. Entfernen Sie die Brücke an GPIO0.
8. Schalten Sie die Versorgung ein.

Solange die Brücke steckt, startet die Firmware nicht.

<a id="boot"></a>

## Erster Start

Schalten Sie die Versorgung ein. Das Panel spielt eine Melodie aus fünf Tönen, farbige Ringe laufen über den Bildschirm.

In der ersten Zeile stehen immer der Name **iDryer Pixel**, die Firmware-Version und die Stärke des WLAN-Signals. Darunter steht, was das Panel gerade tut.

| Text auf dem Panel | Bedeutung | Was zu tun ist |
|---|---|---|
| **WI-FI SETUP**, **SCAN THE CODE** und ein QR-Code | das Panel wartet auf Name und Passwort des Netzwerks | Code scannen |
| **CONNECTING**, **WI-FI** | Verbindung mit dem Netzwerk läuft | warten |
| **NOT LINKED**, **ADD DEVICE IN THE APP** | Netzwerk vorhanden, kein Konto | Panel in der App koppeln |
| **CONNECTING**, **PORTAL.IDRYER.ORG** | Verbindung mit dem Portal läuft | warten |
| **ONLINE**, **WAITING FOR DATA** | das Panel ist online, hat aber noch nichts zu zeigen | [Feed](feed.md) zusammenstellen |

<a id="wifi"></a>

## WLAN einrichten

!!! note "Nur 2,4 GHz"
    Das Panel sieht keine 5-GHz-Netzwerke. Verbinden Sie das Telefon mit dem Netzwerk, in dem das Panel arbeiten soll, und nutzen Sie kein Gastnetz: Dort findet das Telefon das Panel womöglich nicht.

Die Einrichtung läuft über die iDryer-App auf dem Telefon. Vom Computer aus lässt sich PIXEL derzeit nicht einrichten.

![Bildschirm WI-FI SETUP mit QR-Code](../img/pixel-status-wifi-setup.png)

### Schritt 1. App öffnen

Richten Sie die Kamera des Telefons auf den QR-Code und öffnen Sie ihn.

- **Die App ist installiert**: Das Fenster **Neues Gerät** öffnet sich sofort. Wenn Sie nicht angemeldet sind, melden Sie sich zuerst an.
- **Die App fehlt**: Es öffnet sich eine Seite, über die Sie sie installieren können: [App Store](https://apps.apple.com/app/idryer/id6760609044) oder [Google Play](https://play.google.com/store/apps/details?id=org.idryer.mobile). Melden Sie sich an und scannen Sie den Code noch einmal.

Wenn sich der Code nicht öffnen lässt, geht es auch ohne ihn: Tippen Sie auf der Startseite der App auf **Neues Gerät verbinden**.

![Startseite der App, Schaltfläche Connect a new device](../img/pixel-app-home.png){ width="320" }

### Schritt 2. Netzwerkdaten übergeben

1. Prüfen Sie das Feld **WLAN-Name (SSID)**. Die App trägt das aktuelle Netzwerk ein.
2. Geben Sie das **Passwort** ein.
3. Tippen Sie auf **Gerät verbinden**.
4. Warten Sie auf die Meldung **Gerät verbunden** mit einer Adresse. Das dauert bis zu 90 Sekunden.
5. Tippen Sie auf **Weiter**.

Das Panel wechselt in dieser Zeit zum Bildschirm **NOT LINKED**.

![Bildschirm NOT LINKED](../img/pixel-status-not-linked.png)

![Fenster New device, Tab Wi-Fi](../img/pixel-app-wifi.png){ width="320" }

Bei falschem Passwort meldet die App, dass das Gerät die Verbindung nicht bestätigt hat. Das Panel wartet dann wieder auf die Einrichtung. Prüfen Sie das Passwort und wiederholen Sie den Vorgang.

<a id="account"></a>

## Kopplung mit dem Konto

Ein PIN-Code ist nicht nötig. Die App findet das Panel im Netzwerk selbst und koppelt es mit Ihrem Konto.

1. Achten Sie darauf, dass das Telefon im selben WLAN ist wie das Panel.
2. Tippen Sie im Tab **Kopplung** auf **Koppeln**.
3. Warten Sie. Die App findet das Panel, übergibt ihm ein Token und wartet, bis es online ist.
4. Wenn **Gerät gekoppelt. Es erscheint in der Geräteliste** erscheint, tippen Sie auf **Fertig**.

Das Panel zeigt **CONNECTING · PORTAL.IDRYER.ORG**, danach **ONLINE**.

![Bildschirm ONLINE](../img/pixel-status-online.png)

Das Panel steht jetzt in der Geräteliste der App und auf [portal.idryer.org](https://portal.idryer.org/).

![Tab Pairing mit gefundenem Panel](../img/pixel-app-pairing.png){ width="320" }

Weiter:

1. Stellen Sie die [Leistung des Netzteils](settings.md#psu-limit) ein.
2. Stellen Sie den [Feed](feed.md) zusammen.

<a id="new-wifi"></a>

## WLAN wechseln

Eine Taste zum Zurücksetzen des WLANs hat das Panel nicht. Es wechselt von selbst zur Einrichtung, wenn es sich etwa 90 Sekunden lang nicht mit dem alten Netzwerk verbinden kann.

1. Schalten Sie das alte Netzwerk ab oder schalten Sie das Panel dort ein, wo dieses Netzwerk nicht erreichbar ist.
2. Warten Sie auf den Bildschirm **WI-FI SETUP**.
3. Scannen Sie den Code und übergeben Sie das neue Netzwerk wie unter [WLAN einrichten](#wifi).

Ein gekoppeltes Panel ohne Verbindung startet alle 5 Minuten neu. Wenn der Code verschwindet, warten Sie noch etwa 90 Sekunden.

Die Kopplung mit dem Konto bleibt erhalten. Sie müssen das Panel nicht neu koppeln: Schließen Sie das Fenster nach der Meldung über die Verbindung.

## Panel entkoppeln oder weitergeben

Löschen Sie das Panel, solange es eingeschaltet und online ist. Dann erhält es den Befehl sofort.

**In der App:**

1. Öffnen Sie das Panel und dann seine Einstellungen.
2. Tippen Sie im Abschnitt **Gefahrenzone** auf **Gerät löschen…**.
3. Bestätigen Sie mit **Löschen**.

**Im Portal:**

1. Öffnen Sie die Seite des Panels.
2. Tippen Sie im Abschnitt **Gefahrenzone** auf **Gerät löschen…**.
3. Folgen Sie den Hinweisen: Geben Sie den Gerätenamen ein und klicken Sie auf **Für immer löschen**.

Das Panel löscht seinen Zugangsschlüssel und zeigt **NOT LINKED**. Das WLAN merkt es sich weiterhin. Um auch das Netzwerk zu löschen, flashen Sie das Panel über [install.idryer.org](https://install.idryer.org/) neu und lassen den Speicher löschen (**Erase device**). Der neue Besitzer verbindet das Panel mit seinem Netzwerk wie unter [WLAN wechseln](#new-wifi) und koppelt es mit seinem Konto.
