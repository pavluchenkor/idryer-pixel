# Firmware und erster Start

!!! warning
    Verbinden oder trennen Sie Panels und Verstärker niemals bei eingeschalteter Versorgung.

<a id="flash-firmware"></a>

## Firmware laden

Flashen Sie den Controller vor dem Zusammenbau. Panels und Netzteil brauchen Sie dafür nicht: Der Controller wird über USB versorgt.

### Im Browser

Der Installer enthält die Firmware für den HD-WF2. Für den DevKitC-1 [bauen Sie sie aus dem Quellcode](#flash-sounds).

<a id="new-board"></a>

#### Neue Platine: zwei Kontakte verbinden

Mit der Werksfirmware von Huidu sieht der Computer den Port der Platine nicht. Verbinden Sie vor dem ersten Flashen die Kontakte **GPIO0** und **GND**. Sie sind auf dem Foto eingekreist.

![HD-WF2: die Kontakte GPIO0 und GND sind eingekreist](../img/pixel-hd-wf2-gpio0.jpg)

!!! warning
    Berühren Sie nicht die Reihe mit vier Kontakten daneben: An einem davon liegen 5 V an.

1. Trennen Sie die Platine von USB und vom Netzteil.
2. Verbinden Sie die beiden Kontakte mit einem Stück Draht oder einer Metallpinzette.
3. Halten Sie die Kontakte verbunden und schließen Sie USB an. Die Platine erscheint in der Portliste als **USB JTAG/serial debug unit**.
4. Flashen Sie die Platine mit den Schritten unten. Geben Sie im Fenster des Installers kein WLAN ein: Solange die Kontakte verbunden sind, startet die Firmware nicht.
5. Trennen Sie USB, entfernen Sie die Brücke und schließen Sie USB wieder an.

Beim Aktualisieren von PIXEL brauchen Sie die Brücke nicht.

Die Firmware passt zu HD-WF2-Platinen mit dem Chip ESP32-S3 und ist auf der Version V7.2.0 geprüft. Auf der Platine V6.1.1 sitzt ein anderer Chip, dort läuft die Firmware nicht.

#### Flashen

1. Verbinden Sie den HD-WF2 über seinen USB-A-Anschluss und ein USB-Kabel mit Datenleitungen mit dem Computer.
2. Öffnen Sie [install.idryer.org](https://install.idryer.org/) in Chrome oder Edge und wählen Sie **iDryer Pixel**.
3. Starten Sie das Flashen und wählen Sie den Port der Platine.
4. Klicken Sie auf **Install** und warten Sie, bis der Vorgang fertig ist.
5. Geben Sie im selben Fenster Ihr WLAN ein oder [richten Sie es später mit dem Smartphone ein](#wifi).

!!! warning "Das Flashen kann die Einstellungen löschen"
    Wird der Speicher gelöscht, verliert das Panel WLAN, Kopplung und Druckerliste. Richten Sie sie neu ein.

Weiter geht es mit [Gehäuse zusammenbauen](assembly.md) und [Anschluss](wiring.md).

### Aus dem Quellcode

Dieser Weg ist für alle, die die Firmware ändern. Wenn Sie nur ein PIXEL bauen, nehmen Sie den Browser. Die Firmware wird mit [PlatformIO](https://platformio.org/) gebaut, die Befehle geben Sie im Terminal ein.

Sie brauchen PlatformIO, Git und ein USB-Kabel mit Datenleitungen:

| Controller | Kabel und Anschluss | Umgebung |
|---|---|---|
| Huidu HD-WF2 | USB-A auf USB-A (Stecker–Stecker), USB-A-Anschluss der Platine | `hd-wf2-prod` |
| ESP32-S3-DevKitC-1 | Kabel passend zur Platine, Anschluss **UART** | `esp32s3-devkitc-prod` |

#### Dateien herunterladen

Die iDryer-Bibliothek lädt PlatformIO beim Bauen selbst herunter.

```sh
git clone https://github.com/pavluchenkor/idryer-pixel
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

Normalerweise versetzt PlatformIO die Platine selbst in den Download-Modus. Reagiert die Platine nicht über USB, [verbinden Sie zuerst die zwei Kontakte](#new-board). Hilft das nicht, flashen Sie sie über einen USB-UART-Adapter mit **3,3-V**-Logik.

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
