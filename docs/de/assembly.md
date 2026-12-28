# Gehäuse zusammenbauen

Zuerst entsteht die Front, dann kommt von hinten die Elektronik hinein. Die Kabel verbinden Sie am bequemsten während des Zusammenbaus. Öffnen Sie deshalb daneben die Seite [Anschluss](wiring.md).

Bevor Sie beginnen:

- drucken Sie die [Gehäuseteile](cad.md) und schmelzen Sie die Gewindeeinsätze M3 ein;
- bereiten Sie die [Front](bom.md#front-part) vor: das Acrylglas oder eine andere Scheibe;
- [laden Sie die Firmware](setup.md#flash-firmware) auf den Controller.

!!! danger "Gefahr"
    Das Netzkabel bleibt während des gesamten Zusammenbaus gezogen.

## Front

### 1. Außenrahmen

Der weiße Rahmen besteht aus vier Teilen: zwei Seiten, oben und unten.

![Teile des Außenrahmens](../img/pixel-asm-01a.jpg)

Legen Sie die Teile zusammen und verschrauben Sie die Stöße von der Rückseite.

![Die Stöße werden von der Rückseite verschraubt](../img/pixel-asm-01b.jpg)

![Außenrahmen fertig](../img/pixel-asm-01c.jpg)

### 2. Innenrahmen

Der schwarze Rahmen kommt ohne Schrauben aus. Seine Teile werden von Schwalbenschwanz-Einsätzen gehalten, dem Teil `butterfly key`, je einem an den vier Stößen.

![Teile des Innenrahmens und Einsätze](../img/pixel-asm-02a.jpg)

![Innenrahmen fertig](../img/pixel-asm-02b.jpg)

### 3. Panels

Legen Sie beide LED-Panels mit den LEDs nach oben in den schwarzen Rahmen.

Der Ausgang des ersten Panels muss neben dem Eingang des zweiten liegen, damit das [Flachbandkabel](wiring.md) sie verbinden kann.

![Das erste Panel im Rahmen](../img/pixel-asm-03.jpg)

### 4. Gitter

Legen Sie die beiden Hälften des Gitters auf die Panels. Es trennt die Pixel, damit sich ihr Licht nicht mischt.

![Das Gitter auf den Panels](../img/pixel-asm-04.jpg)

### 5. Scheibe

Legen Sie das Acrylglas oder die andere Scheibe Ihrer Wahl darauf.

![Die Scheibe auf dem Gitter](../img/pixel-asm-05.jpg)

### 6. Weißer Rahmen darüber

Setzen Sie den weißen Rahmen auf.

![Der weiße Rahmen deckt die Scheibe ab](../img/pixel-asm-06.jpg)

Halten Sie die Rahmen zusammen und drehen Sie alles mit der Front nach unten.

![Rückseite der Panels](../img/pixel-asm-07.jpg)

## Rückseite

### 7. Flachbandkabel und erste Abdeckung

1. Stecken Sie ein Flachbandkabel in den Eingang des ersten Panels und führen Sie es durch die Öffnung der seitlichen Abdeckung.
2. Setzen Sie die seitliche Abdeckung ein.
3. Verbinden Sie den Ausgang des ersten Panels mit einem Flachbandkabel mit dem Eingang des zweiten.

![Flachbandkabel angeschlossen, erste seitliche Abdeckung eingesetzt](../img/pixel-asm-08.jpg)

### 8. Versorgung der Panels und übrige Abdeckungen

1. Setzen Sie oben und unten die schmalen Abdeckungen ein.
2. Schließen Sie die Versorgungskabel an die Panels an.
3. Setzen Sie die zweite seitliche Abdeckung ein.
4. Verschrauben Sie die Abdeckungen.

![Versorgungskabel an beiden Panels angeschlossen](../img/pixel-asm-09a.jpg)

![Die Abdeckung wird verschraubt](../img/pixel-asm-09b.jpg)

### 9. Controller, Verstärker und Lautsprecher

1. Befestigen Sie Controller, Verstärker und Lautsprecher in der ersten Hälfte des Elektronikfachs.
2. Verbinden Sie den Verstärker nach der [Tabelle](wiring.md#amp) mit Controller und Lautsprecher.
3. Schrauben Sie das Fach an das Gehäuse.
4. Stecken Sie das Flachbandkabel des ersten Panels in den Anschluss **75EX1** des Controllers.

![Controller, Verstärker und Lautsprecher im Elektronikfach](../img/pixel-asm-10a.jpg)

![Die erste Hälfte des Elektronikfachs ist montiert](../img/pixel-asm-10b.jpg)

### 10. Netzteil

Schrauben Sie die zweite Hälfte des Elektronikfachs an und setzen Sie das Netzteil probeweise ein. Messen Sie die Leitungen für 5 V und GND ab, kürzen Sie sie und crimpen Sie die Kabelschuhe an.

![Das Netzteil im Gehäuse](../img/pixel-asm-11.jpg)

### 11. Netzeingang und Schalter

!!! danger "Netzspannung 110/230 V"
    Wenn Sie keine Erfahrung mit Netzspannung haben, überlassen Sie diesen Schritt einer Elektrofachkraft.

1. Nehmen Sie das Netzteil heraus.
2. Löten Sie die Leitungen an Netzeingang und Schalter. Isolieren Sie die Kontakte mit Schrumpfschlauch.
3. Setzen Sie Netzeingang und Schalter in das Gehäuse ein.
4. Setzen Sie das Netzteil wieder ein und schließen Sie die Leitungen an die [Klemmen](wiring.md#psu) an.
5. Prüfen Sie die Polarität von 5 V und GND und ob alle Klemmschrauben fest sitzen.

![Löten der Leitungen von Netzeingang und Schalter](../img/pixel-asm-12a.jpg)

![Alle Leitungen angeschlossen](../img/pixel-asm-12b.jpg)

### 12. Füße oder Haken

Schrauben Sie die Füße an, wenn PIXEL stehen soll, oder die Haken, wenn es hängen soll.

![Die Füße sind am Elektronikfach verschraubt](../img/pixel-asm-13.jpg)

### 13. Deckel

Schließen Sie beide Hälften des Elektronikfachs mit den Deckeln und verschrauben Sie sie.

![Der erste Deckel sitzt](../img/pixel-asm-14a.jpg)

![Zusammenbau fertig](../img/pixel-asm-14b.jpg)

## Weiter

[Erster Start](setup.md#boot).
