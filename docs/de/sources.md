# Datenquellen

Eine Quelle ist das, woher das Panel Zahlen und Texte bekommt. Sie fügen eine Quelle einmal hinzu, danach steht sie auf allen Ihren PIXEL bereit.

## Arten von Quellen

| Art der Quelle | Was sie zeigt | Wie oft sie aktualisiert wird |
|---|---|---|
| **Klipper (Moonraker HTTP)**, **FlashForge (HTTP)**, **PrusaLink (HTTP)** | Zustand des Druckers, Fortschritt, Temperaturen | das Panel fragt den Drucker selbst ab |
| **YouTube** | Abonnenten des Kanals oder Zuschauer des Streams | einmal pro Stunde; mit eigenem Schlüssel öfter |
| **Discord** | Mitglieder online oder insgesamt | online einmal pro Minute, insgesamt alle 15 Minuten |
| **JSON per Link** | ein Wert von einer Website | einmal pro Minute |
| **Eigener Wert** | eine Zahl oder ein Text aus Ihrem Skript | wenn Sie ihn senden, höchstens alle 5 Sekunden |

Von YouTube, Discord, JSON und eigenen Werten können Sie zusammen höchstens drei Quellen hinzufügen. Drucker zählen nicht mit.

## Quelle hinzufügen

1. Öffnen Sie das Panel und dann den Abschnitt **Quellen**.
2. Klicken Sie auf **Neue Quelle**.
3. Wählen Sie die Art der Quelle.
4. Geben Sie einen **Namen** ein (bis 20 Zeichen), füllen Sie die übrigen Felder aus und speichern Sie.

Fügen Sie die Quelle danach dem Feed hinzu oder wählen Sie sie in einer Zelle Ihres eigenen Bildschirms.

Im Portal:

![Abschnitt Data sources](../img/pixel-ui-sources.png)

In der App:

![Abschnitt Sources in der App](../img/pixel-app-sources.png){ width="320" }

Im Portal:

![Neue Quelle, Auswahl der Art](../img/pixel-ui-source-new.png)

In der App:

![Auswahl des Quellentyps in der App](../img/pixel-app-source-new.png){ width="320" }

!!! note "Hinweis"
    Ein Wert auf dem Panel besteht aus lateinischen Buchstaben, Ziffern und Zeichen, höchstens 24 Zeichen. Schreiben Sie den Namen in lateinischen Buchstaben: Kyrillische Zeichen fehlen in den Schriften des Panels.

## Drucker

Den Drucker fragt nicht das Portal ab, sondern Ihr PIXEL. Deshalb müssen Panel und Drucker im selben lokalen Netzwerk sein.

!!! note "Hinweis"
    Ist am Drucker schon ein drahtloses iDryer-Gerät angeschlossen (Trockner, iHeater, Lagersystem), fügen Sie den Drucker hier nicht hinzu. Dieses Gerät übermittelt die Druckerdaten selbst.

| Art der Quelle | Standardport | Zugangsdaten |
|---|---|---|
| Klipper (Moonraker HTTP) | 7125 | **API key**: im Heimnetz meist nicht nötig, lassen Sie das Feld leer |
| FlashForge (HTTP) | 8898 | **Seriennummer** und **Check code** |
| PrusaLink (HTTP) | 80 | **Benutzer** und **Passwort** |
| Bambu Lab | nicht nötig | **Seriennummer** und **LAN-Zugangscode** |

FlashForge und PrusaLink wurden mit Emulatoren geprüft, mit echten Druckern noch nicht.

Die Abfrage von Bambu-Lab-Druckern ist mit simulierten Druckern geprüft, mit einem echten Drucker noch nicht. So prüfen Sie Ihren Drucker: [Bambu-Lab-Drucker prüfen](bambu-check.md).

### Makro für Klipper

Das Makro `iDryerDataSource` liefert Temperatur, Fortschritt und Restzeit. Es wird einmal in die Konfiguration des Druckers eingetragen.

1. Warten Sie, bis der Druck fertig ist.
2. Legen Sie in Fluidd oder Mainsail neben `printer.cfg` die Datei `iDryerDataSource.cfg` an und fügen Sie den Text unten ein.
3. Hat der Drucker einen Temperatursensor in der Kammer, tragen Sie dessen Namen in die Zeile `CHAMBER_SENSOR` ein. Den Namen finden Sie in `printer.cfg`: Beim Abschnitt `[temperature_sensor cavity]` lautet er zum Beispiel `temperature_sensor cavity`. Gibt es keinen Sensor, ändern Sie nichts.
4. Fügen Sie in `printer.cfg` diese Zeile hinzu:

    ```ini
    [include iDryerDataSource.cfg]
    ```

5. Prüfen Sie, ob es in der Konfiguration den Abschnitt `[display_status]` gibt. Meist steht er schon in `fluidd.cfg` oder `mainsail.cfg`. Fehlt er überall, fügen Sie die Zeile `[display_status]` in `printer.cfg` hinzu.
6. Speichern Sie und starten Sie Klipper neu.

??? example "Datei iDryerDataSource.cfg"

    ```ini
    # iDryer data source: printer state in one object for iDryer devices (Pixel panel, iHeater).
    #
    # Devices read it with a single request:
    #   GET /printer/objects/query?gcode_macro%20iDryerDataSource&webhooks=state,state_message&print_stats=state,message,filename
    #
    # The macro holds numbers only. Print state, print error text and file name
    # come from the standard "print_stats" object in the same request.
    #
    # Klipper errors are not reported here: macros do not run while Klipper is in
    # error or shutdown. Devices read them from the standard "webhooks" object.
    #
    # "updated" grows by one on every refresh (every 5 s). If it stops changing,
    # the values are stale.
    #
    # Setup: add [include iDryerDataSource.cfg] to printer.cfg. If the printer has a chamber
    # sensor, put its name in the CHAMBER_SENSOR line below.

    [gcode_macro iDryerDataSource]
    variable_v: 1
    variable_progress: 0
    variable_eta: -1
    variable_nozzle: 0
    variable_nozzle_target: 0
    variable_bed: 0
    variable_bed_target: 0
    variable_chamber: -1
    variable_updated: 0
    gcode:

    [delayed_gcode iDryerDataSourceUpdate]
    initial_duration: 2
    gcode:
      {% set CHAMBER_SENSOR = "temperature_sensor cavity" %}
      {% set ps = printer.print_stats %}
      {% set exn = printer.toolhead.extruder %}
      {% set ex = printer[exn] if exn and exn in printer else {"temperature": 0, "target": 0} %}
      {% set p = printer.display_status.progress %}
      {% set eta = (ps.print_duration / p - ps.print_duration)|int if ps.state == "printing" and p > 0.01 else -1 %}
      {% set bed = printer.heater_bed if "heater_bed" in printer else {"temperature": 0, "target": 0} %}
      {% set chamber = printer[CHAMBER_SENSOR].temperature|round(1) if CHAMBER_SENSOR in printer else -1 %}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=progress VALUE={(p * 100)|int}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=eta VALUE={eta}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=nozzle VALUE={ex.temperature|round(1)}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=nozzle_target VALUE={ex.target|round(1)}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=bed VALUE={bed.temperature|round(1)}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=bed_target VALUE={bed.target|round(1)}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=chamber VALUE={chamber}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=updated VALUE={printer["gcode_macro iDryerDataSource"].updated + 1}
      UPDATE_DELAYED_GCODE ID=iDryerDataSourceUpdate DURATION=5
    ```

### Drucker hinzufügen

1. Klicken Sie auf **Neue Quelle** und wählen Sie den Druckertyp.
2. Wählen Sie im Feld **Welches Pixel fragt ihn ab** ein Panel. Es muss online sein.
3. Geben Sie den **Namen**, die Adresse des Druckers (**Host**) und bei Bedarf den **Port** ein.
4. Füllen Sie die Felder für den Zugang aus.
5. Speichern Sie.

Außerdem wichtig:

- An ein PIXEL lassen sich bis zu 10 Drucker anbinden.
- Der Schlüssel oder das Passwort liegt nur in diesem Panel. Ihre anderen Panels bekommen von ihm die fertigen Daten.
- Die Druckereinstellungen lassen sich nur ändern, solange dieses Panel online ist.
- Wenn Sie die Adresse ändern, geben Sie Schlüssel oder Passwort neu ein.

Das Panel wählt den Druckerbildschirm nach dem Zustand:

| Zustand | Was gezeigt wird |
|---|---|
| Druck, Pause | Fortschritt, Restzeit, Temperaturen von Düse und Druckbett |
| Leerlauf | Temperaturen von Düse und Druckbett |
| Druck fertig | Druckzeit und Dateiname |
| Fehler | Fehlertext als Laufschrift |
| keine Verbindung | Druckersymbol und der Text **OFFLINE** |

![Der Drucker druckt](../img/pixel-screen-printer-printing.png)

![Der Drucker wartet](../img/pixel-screen-printer-idle.png)

![Druck fertig](../img/pixel-screen-printer-done.png)

![Druckerfehler](../img/pixel-screen-printer-fault.png)

![Keine Verbindung zum Drucker](../img/pixel-screen-printer-offline.png)

## YouTube

1. Wählen Sie die Art **YouTube**.
2. Wählen Sie im Feld **Was zeigen** **Kanalabonnenten** oder **Zuschauer des Streams**.
3. Geben Sie den **Kanal** an (Name mit @ oder ID, die mit `UC` beginnt) oder einen Link zum **Stream**.
4. Fügen Sie bei Bedarf Ihren Schlüssel in das Feld **Eigener Schlüssel für YouTube Data API v3 – optional** ein.
5. Speichern Sie.

| | Ohne eigenen Schlüssel | Mit eigenem Schlüssel |
|---|---|---|
| Abonnenten | einmal pro Stunde | alle 5 Minuten |
| Zuschauer des Streams | einmal pro Stunde | einmal pro Minute |

Zuschauer gibt es nur während des Streams. So bekommen Sie einen Schlüssel: [YouTube-Schlüssel](youtube-api-key.md).

## Discord

1. Wählen Sie die Art **Discord**.
2. Wählen Sie im Feld **Was zeigen** **Online** oder **Alle Mitglieder**.
3. Fügen Sie einen **Einladungslink** zum Server ein. Jede gültige Einladung passt, am besten eine unbefristete.
4. Speichern Sie.

## JSON per Link

Das Portal öffnet den Link einmal pro Minute und nimmt einen Wert aus der Antwort.

1. Wählen Sie die Art **JSON per Link**.
2. Fügen Sie den **Link** ein.
3. Geben Sie den **Pfad zum Wert** an.
4. Speichern Sie.

Anforderungen an den Link:

- nur `https`, ohne abweichenden Port, Benutzernamen und Passwort im Link;
- höchstens 500 Zeichen lang;
- ein Domainname, keine IP-Adresse;
- keine Weiterleitungen;
- die Antwort ist JSON bis 64 KB und kommt innerhalb von 5 Sekunden.

Der Pfad besteht aus Schlüsseln, getrennt durch Punkte. Die Nummer eines Listenelements wird als Zahl geschrieben. Ist der Pfad leer, wird die ganze Antwort genommen. Erlaubt sind lateinische Buchstaben, Ziffern, `_`, `-` und der Punkt, insgesamt bis 64 Zeichen.

```json
{"printer": {"temp": 23.47, "jobs": [{"name": "Benchy"}]}}
```

| Pfad | Was das Panel zeigt |
|---|---|
| `printer.temp` | `23.5` |
| `printer.jobs.0.name` | `Benchy` |

## Eigener Wert

Den Wert sendet Ihr Skript oder Dienst.

1. Wählen Sie die Art **Eigener Wert**, geben Sie einen Namen ein und speichern Sie die Quelle.
2. Klicken Sie auf der Karte der Quelle auf **Kopieren**: Sie erhalten einen fertigen Befehl mit Adresse und Token.
3. Führen Sie diesen Befehl aus Ihrem Skript mit dem gewünschten Wert aus.

```sh
curl -X POST https://portal.idryer.org/api/pixel/sources/<id>/push \
  -H "X-Source-Token: <Token>" \
  -H "Content-Type: application/json" \
  -d '{"value": 42}'
```

!!! warning "Das Token ist geheim"
    Das Token liegt im Portal, in Ihrem Konto. Veröffentlichen Sie es nicht. Gerät die Adresse in fremde Hände, klicken Sie auf **Neues Token**. Das alte funktioniert dann nicht mehr, und Sie müssen Ihr Skript neu einrichten.

## Quelle löschen

Klicken Sie auf der Karte der Quelle auf das Löschsymbol und bestätigen Sie. Ein Bildschirm mit dieser Quelle bleibt im Feed, aber der Platz der Quelle darauf ist leer. Entfernen Sie einen solchen Bildschirm selbst aus dem Feed.
