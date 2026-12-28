# Anschluss

[Laden Sie zuerst die Firmware](setup.md#flash-firmware), dann verbinden Sie die Kabel.

!!! danger "Versorgung: nur 5 V"
    Panels, Controller und Verstärker arbeiten mit 5 V. Verwenden Sie ein Netzteil mit 5 V Ausgangsspannung. Die Masse aller Geräte muss verbunden sein.

!!! warning "Achtung"
    Verbinden oder trennen Sie Panels und Verstärker niemals bei eingeschalteter Versorgung.

!!! danger "Netzspannung 110/230 V"
    Ziehen Sie vor jeder Arbeit an den Leitungen mit 110/230 V das Netzkabel.

Wie alles im Gehäuse sitzt, zeigt die Seite [Gehäuse zusammenbauen](assembly.md).

<a id="psu"></a>

## Netzteil

Geeignet sind **MEAN WELL LRS-35-5** (5 V, 7 A) und **MEAN WELL LRS-50-5** (5 V, 10 A).

Anforderungen:

- Ausgangsspannung: 5 V;
- Strom: mindestens 7 A;
- die Masse des Netzteils ist mit dem GND-Kontakt des Controllers verbunden.

Welches ist das richtige:

- **LRS-35-5** reicht für den normalen Betrieb, der Autor nutzt es selbst. Die höchste Helligkeit damit beträgt 82 %.
- **LRS-50-5** ist für volle Helligkeit mit Reserve: Ein ganz weißer Bildschirm nimmt rechnerisch bis zu 8 A auf.

Das Panel überschreitet die Leistung nicht, die Sie im Menü einstellen. Beide Netzteile haben dieselben Maße und Befestigungslöcher.

Schließen Sie das Netzteil nach den Empfehlungen seines Herstellers an.

Klemmen des Netzteils:

| Klemme | Was angeschlossen wird |
|---|---|
| **L**, **N** | zwei Leitungen vom Netzeingang C8; eine davon führt über den Schalter |
| **−V** | GND der Panels und des Controllers |
| **+V** | 5 V der Panels und des Controllers |

Crimpen Sie Kabelschuhe an die Leitungen und isolieren Sie die Kontakte von Netzeingang und Schalter mit Schrumpfschlauch.

!!! danger "Keine Erfahrung mit Netzspannung?"
    Überlassen Sie diesen Teil einer Elektrofachkraft.

Vor dem Anschließen:

1. Prüfen Sie, ob auf dem Netzteil 5 V steht.
2. Messen Sie die Spannung an den Ausgangsklemmen mit einem Multimeter.
3. Trennen Sie das Netzteil vom Stromnetz.

Stellen Sie nach dem ersten Start die Leistung Ihres Netzteils im Menü des Panels ein: **DISPLAY → PSU POWER**. Das Panel begrenzt die Helligkeit entsprechend. Mehr dazu unter [Leistung des Netzteils](settings.md#psu-limit).

!!! warning "Versorgen Sie die Panels nicht über USB"
    Der USB-Anschluss eines Computers oder einer Platine liefert nicht den Strom, den die Panels brauchen. Das Panel verliert die Verbindung und startet neu. USB eignet sich nur zum Flashen und für einen Test bei geringer Helligkeit.

![Im Gehäuse: Controller, Verstärker, Lautsprecher und Netzteil](../img/pixel-build-inside.jpg)

## Huidu HD-WF2

Die Hauptvariante des Controllers. Die Anschlüsse für die Panels und die Versorgungsklemme sind schon auf der Platine.

!!! warning "Achtung"
    Zulässige Versorgungsspannung des Controllers: 4,2–5,5 V.

![Platine HD-WF2: Versorgungsklemme, Anschlüsse 75EX1 und 75EX2](../img/pixel-hd-wf2-board.png)

### Panels und Versorgung

Die Versorgung ist ausgeschaltet.

1. Verbinden Sie den Anschluss **75EX1** des Controllers mit einem Flachbandkabel mit dem **Eingang** des ersten Panels.
2. Verbinden Sie den Ausgang des ersten Panels mit einem Flachbandkabel mit dem Eingang des zweiten.
3. Schließen Sie 5 V und GND des Netzteils an die Klemme **5V / GND** des Controllers an.
4. Schließen Sie beide Panels mit den mitgelieferten Versorgungskabeln an die Klemmen **+V** und **−V** des Netzteils an.
5. Prüfen Sie die Polarität: Plus an Plus, Minus an Minus.

Das Panel arbeitet nur am Anschluss **75EX1**. Beide Anschlüsse gleichzeitig funktionieren nicht. An den freien Anschluss **75EX2** kommt der Verstärker.

![Flachbandkabel zwischen den Panels: Ausgang des ersten an Eingang des zweiten](../img/pixel-panels-ribbon.jpg)

![Panels mit angeschlossenen Flachbandkabeln und Versorgung](../img/pixel-panels-power.jpg)

<a id="amp"></a>

### Audioverstärker

!!! warning "Kurze Kabel"
    Halten Sie die Kabel zwischen Controller und Verstärker so kurz wie möglich. Lange Kabel fangen Störungen ein. Dann hören Sie statt des Tons Klicken, Knistern oder Rauschen oder gar nichts.

Kontakt 1 des Anschlusses **75EX2** ist das quadratische Pad neben der Markierung ▶. An diesem Anschluss gibt es keine 5 V, deshalb bekommt der Verstärker seine Versorgung von der Klemme des Controllers.

| MAX98357A | Wohin |
|---|---|
| BCLK | 75EX2, Kontakt 1 |
| LRC | 75EX2, Kontakt 2 |
| DIN | 75EX2, Kontakt 3 |
| GND | Klemme GND des Controllers |
| Vin | Klemme 5V des Controllers |
| GAIN, SD | nicht angeschlossen |

Schließen Sie den Lautsprecher mit 4–8 Ω an die Kontakte **+** und **−** des Verstärkermoduls an.

![Anschluss von Panels, Versorgung und Verstärker an HD-WF2](../img/pixel-wiring-hd-wf2-sound.png)

Anschluss 75EX2, Ansicht von oben:

```text
   ▶  ■ 1  ← BCLK     ○ 2  ← LRC
      ○ 3  ← DIN      ○ 4  GND (zum Prüfen)
      ○ 5             ○ 6
      ○ 7             ○ 8
      ○ 9             ○ 10
      ○ 11            ○ 12
      ○ 13            ○ 14
      ○ 15            ○ 16 GND
```

![Kontakte des Verstärkers am Anschluss 75EX2](../img/pixel-hd-wf2-75ex2-sound.png)

Um sicherzugehen, dass Sie die Seiten des Anschlusses nicht vertauscht haben, prüfen Sie bei ausgeschalteter Versorgung den Durchgang zwischen Kontakt 4 und der Klemme GND.

<a id="sound-drops"></a>

### Wenn der Ton aussetzt

Der Ton setzt aus, kommt nur in Bruchstücken, oder es ist nur ein Klicken zu hören. Löten Sie einen Keramikkondensator mit 470 pF (Aufdruck `471`) zwischen die Anschlüsse **BCLK** und **GND**. Löten Sie auf der Seite des Moduls, auf der **MAX98357A** steht. Geeignet sind Kondensatoren von 100 bis 470 pF (`101`–`471`).

Auf dieser Seite liegen die Anschlüsse von links nach rechts so: Vin, GND, SD, GAIN, DIN, BCLK, LRC. Der Kondensator kommt an den zweiten und sechsten Anschluss von links.

![Kondensator an den Anschlüssen GND und BCLK, Seite mit der Aufschrift MAX98357A](../img/pixel-max98357a-cap471.jpeg)

Die Taste **S1** auf der Platine nutzt die Firmware nicht.

## ESP32-S3-DevKitC-1

Die Variante für den Eigenbau. Sie brauchen eine Platine mit 8 MB Flash. Das Panel wird mit einzelnen Kabeln an die Stiftleiste **J1** angeschlossen.

### Panels und Versorgung

Der HUB75-Anschluss hat zwei Spalten mit je 8 Kontakten. Halten Sie den Anschluss senkrecht: Kontakt 1 liegt oben links, 2 rechts daneben, 3 unter dem ersten. Ungerade Kontakte liegen in der linken Spalte, gerade in der rechten.

| HUB75-Signal | HUB75-Kontakt | GPIO der Platine |
|---|---|---|
| R1 | 1 | 4 |
| G1 | 2 | 5 |
| B1 | 3 | 6 |
| GND | 4 | GND |
| R2 | 5 | 7 |
| G2 | 6 | 15 |
| B2 | 7 | 16 |
| E | 8 | nicht angeschlossen |
| A | 9 | 17 |
| B | 10 | 18 |
| C | 11 | 8 |
| D | 12 | 9 |
| CLK | 13 | 12 |
| LAT | 14 | 10 |
| OE | 15 | 11 |
| GND | 16 | GND |

1. Schließen Sie die Kabel an den **Eingang** des ersten Panels an. Das Netzteil ist ausgeschaltet, USB getrennt.
2. Verbinden Sie den Ausgang des ersten Panels mit einem Flachbandkabel mit dem Eingang des zweiten.
3. Schließen Sie beide Panels an das 5-V-Netzteil an.
4. Verbinden Sie die Masse des Netzteils mit dem GND-Kontakt der Platine.
5. Schalten Sie das Netzteil ein.

Signalkabel dürfen höchstens 20 cm lang sein und sollten ordentlich verlegt werden.

!!! warning "Achtung"
    Versorgen Sie die Panels nicht über den USB-Anschluss der Platine.

### Audioverstärker

!!! warning "Kurze Kabel"
    Halten Sie die Kabel zwischen Controller und Verstärker so kurz wie möglich. Lange Kabel fangen Störungen ein und verderben den Ton.

| MAX98357A | Wohin |
|---|---|
| BCLK | GPIO 13 |
| LRC | GPIO 14 |
| DIN | GPIO 21 |
| GND | GND von Netzteil und Platine |
| Vin | +5 V des Netzteils |
| GAIN, SD | nicht angeschlossen |

Schließen Sie den Lautsprecher mit 4–8 Ω an die Kontakte **+** und **−** des Moduls an.

![Anschluss des Verstärkers an ESP32-S3-DevKitC-1](../img/pixel-wiring-devkitc-sound.png)

## Weiter

[Erster Start](setup.md#boot).
