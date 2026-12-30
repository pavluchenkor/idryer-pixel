# Druckeinstellungen

Die Dateien der Teile finden Sie auf der Seite [Druckmodelle](cad.md). Drucken Sie alle Teile außer dem Gitter mit den üblichen Einstellungen.

## Allgemeine Einstellungen

| Einstellung | Wert |
|---|---|
| Material | PLA |
| Schichthöhe | 0,2 mm |
| Wände | 2 |
| Füllung | 10 % |
| Farbe | Außenrahmen — weiß; Innenrahmen und Gitter — schwarz |

!!! tip "Anzahl"
    `x2` oder `x4` im Namen eines Teils ist die Anzahl: Drucken Sie dieses Teil 2- oder 4-mal.

!!! note "Frontscheibe"
    Das Modell `PC_Glass` wird nicht gedruckt. Es ist die Frontscheibe, 542×158×2 mm: Am Modell nehmen Sie die Maße für den Zuschnitt ab.

Wählen Sie die Füße `Stand_x2` oder die Haken `Hook_x2`: die Füße, wenn PIXEL stehen soll, die Haken, wenn es hängen soll.

## Gitter

Das Gitter `Grid_x2` trennt die Pixel, damit sich ihr Licht nicht mischt. Es ist ein dünnwandiges Teil: Die Wände zwischen den Zellen sind 0,6 mm dick, das Zellenraster beträgt 4 mm, die Höhe 4 mm.

Der Slicer muss jede Wand als eine Linie drucken. Dann werden die Wände gleichmäßig, und der Druck läuft ohne unnötige Bahnen.

1. Stellen Sie im Slicer die Linienbreite auf die Wandstärke ein: Beginnen Sie mit 0,6 mm.
2. Slicen Sie das Modell und öffnen Sie die Schichtvorschau.
3. Prüfen Sie, dass in jeder Wand eine Linie liegt: ohne zweite Bahn daneben und ohne Füllung im Inneren.
4. Wenn der Slicer zwei Linien legt oder Wände auslässt, ändern Sie die Linienbreite und slicen Sie erneut.

![Schichtvorschau des Gitters: jede Wand ist eine Linie](../img/pixel-print-grid.gif)

So sieht die richtige Vorschau aus: Die Düse fährt jede Wand einmal ab.
