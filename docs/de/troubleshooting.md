# Fehlerbehebung

!!! warning "Achtung"
    Schalten Sie die Versorgung aus, bevor Sie die Kabel prüfen.

## Das Panel leuchtet nicht

| Was prüfen | Was tun |
|---|---|
| Versorgung | prüfen Sie, ob das Netzteil 5 V liefert und die Leitungen von Panels und Controller sitzen |
| Flachbandkabel | es muss am **Eingang** des ersten Panels stecken; beim HD-WF2 kommt es vom Anschluss **75EX1** |
| Bildschirm ist aus | klicken Sie auf der Karte des Panels auf **Einschalten** oder schalten Sie **DISPLAY ON** ein |
| Helligkeit ist 0 | erhöhen Sie **BRIGHTNESS** |
| Firmware | laden Sie sie noch einmal; prüfen Sie beim HD-WF2, ob die Brücke an GPIO0 entfernt ist |

## Das Bild ist verzerrt oder flackert

1. Schalten Sie die Versorgung aus.
2. Prüfen Sie die HUB75-Kabel anhand der [Tabelle](wiring.md). Kürzen Sie sie.
3. Schalten Sie die Versorgung ein.

Geht es nicht kürzer, senken Sie die Taktfrequenz: Ersetzen Sie in der Datei `platformio.ini` in der Zeile `-DPIXEL_PANEL_CLOCK` den Wert `HZ_20M` durch `HZ_16M` und laden Sie die Firmware neu. Die Farben werden dadurch etwas gröber.

## Das Panel ist dunkel

Prüfen Sie **PSU POWER**. Mit dem Standardwert 20 W steigt die Helligkeit nicht über 45 %. Siehe [Leistung des Netzteils](settings.md#psu-limit).

<a id="lost"></a>

## Das Panel verliert die Verbindung oder startet neu

Anzeichen: Die Verbindung bricht bei hellen Bildschirmen ab, das Panel startet von selbst neu. Die Signalstärke kann dabei gut sein.

Die häufigste Ursache ist eine schwache Versorgung.

1. Schalten Sie die Versorgung aus.
2. Schließen Sie die Panels an das 5-V-Netzteil an, nicht an USB.
3. Verbinden Sie die Masse des Netzteils mit GND des Controllers.
4. Prüfen Sie die Kontakte und den Querschnitt der Versorgungsleitungen.
5. Stellen Sie unter **PSU POWER** die tatsächliche Leistung des Netzteils ein.
6. Bricht die Spannung weiterhin ein, setzen Sie einen Elektrolytkondensator mit 1000 µF und 10–16 V an die Versorgung des Controllers, zwischen 5 V und GND, so nah wie möglich an der Platine. Achten Sie auf die Polarität: Plus an 5 V, Minus an GND.

Prüfen Sie auch die Verkabelung zwischen Controller und Panel: Schlechte Kabel stören das WLAN.

## Die WLAN-Einrichtung klappt nicht

| Was passiert | Was tun |
|---|---|
| Die Kamera öffnet eine Webseite statt der App | installieren Sie die App oder tippen Sie darin auf **Neues Gerät verbinden** |
| Die App meldet, dass das Gerät die Verbindung nicht bestätigt hat | prüfen Sie das Passwort; stellen Sie sicher, dass das Netzwerk 2,4 GHz nutzt; stellen Sie das Panel näher an den Router |
| Das Feld mit dem Netzwerknamen ist leer (Android) | schalten Sie den Standort ein oder tragen Sie den Namen von Hand ein |
| **Das WLAN-Passwort muss mindestens 8 Zeichen haben** | prüfen Sie, ob das Passwort vollständig eingegeben ist |

## Die Kopplung klappt nicht

| Meldung der App | Was tun |
|---|---|
| **Kein ungekoppeltes Gerät im Netzwerk gefunden** | Telefon und Panel müssen im selben Netzwerk sein; ein Gastnetz stört oft |
| **Das Gerät war im Netzwerk nicht erreichbar** | versuchen Sie es noch einmal; prüfen Sie, ob das Panel eingeschaltet ist |
| **Das Portal hat kein Kopplungstoken ausgegeben** | prüfen Sie das Internet auf dem Telefon und tippen Sie noch einmal auf **Koppeln** |
| **Das Gerät hat das Token angenommen, ist aber noch nicht online** | prüfen Sie, ob das Netzwerk Internetzugang hat, und versuchen Sie es noch einmal |
| **Der Kopplungscode ist abgelaufen…** | tippen Sie noch einmal auf **Koppeln** |
| Das Gerät ist mit einem anderen Konto gekoppelt | der bisherige Besitzer muss das Panel aus seinem Konto löschen |
| **Dieses Gerät ist bereits mit einem Konto gekoppelt** | das Panel gehört zu einem anderen Konto; der bisherige Besitzer muss es dort löschen |

## Was die Bildschirme bei Verbindungsverlust bedeuten

| Bildschirm | Was passiert |
|---|---|
| **CONNECTING · WI-FI** | das Netzwerk ist weg, das Panel versucht zurückzukehren |
| **WI-FI SETUP** | seit etwa 90 Sekunden kein Netzwerk; das Panel wartet auf neue Daten, das alte Netzwerk bleibt gespeichert |
| **CONNECTING · PORTAL.IDRYER.ORG** | WLAN ist da, das Portal ist nicht erreichbar |

Ein gekoppeltes Panel ohne Verbindung zum Portal startet nach 5 Minuten neu und versucht es wieder mit dem alten Netzwerk. Nach dem Einschalten des Routers kommt es deshalb von selbst zurück, manchmal aber erst nach einigen Minuten. Falls nicht, schalten Sie die Versorgung aus und wieder ein.

## Das Panel ist online, zeigt aber nichts

| Was zu sehen ist | Was tun |
|---|---|
| **ONLINE · WAITING FOR DATA** | im Konto ist kein Gerät online: Fügen Sie dem [Feed](feed.md) etwas hinzu |
| Der Feed ändert sich nicht | klicken Sie auf **Speichern**; prüfen Sie, ob das richtige Set **auf dem Panel** läuft; schalten Sie **IGNOR EXT CMD** aus |
| Ein Bildschirm erscheint nicht | prüfen Sie, ob er eingeschaltet ist, im Feed steht und die **Anzeigebedingung** erfüllt ist |
| Leere Stellen statt Buchstaben | schreiben Sie in lateinischen Buchstaben |

## Der Drucker antwortet nicht

1. Prüfen Sie, ob das Panel online ist, über das er hinzugefügt wurde.
2. Stellen Sie sicher, dass Drucker und Panel im selben Netzwerk sind.
3. Prüfen Sie Adresse, Port und Schlüssel oder Passwort.
4. Prüfen Sie bei Klipper das Makro `iDryerDataSource`.

## Kein Ton oder verzerrter Ton

1. Stellen Sie sicher, dass der Bildschirm eingeschaltet ist.
2. Prüfen Sie **VOLUME**: Bei 0 gibt es keinen Ton.
3. Prüfen Sie die Kabel von Verstärker und Lautsprecher anhand des [Schaltplans](wiring.md). Kürzen Sie die I2S-Kabel.
4. Löten Sie beim HD-WF2 den [Kondensator](wiring.md#sound-drops) ein.
5. Erklingt statt der Signaltöne eine Melodie aus fünf Tönen, laden Sie die Töne mit dem Befehl [`uploadfs`](setup.md#flash-sounds).

## Wenn nichts geholfen hat

Schreiben Sie im [Forum](https://forum.idryer.org), auf [Telegram](https://t.me/iDryer) oder [Discord](https://discord.gg/jGce5eeHHz). Nennen Sie Controller, Netzteil, Firmware-Version und was das Panel zeigt.
