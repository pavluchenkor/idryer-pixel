# Feed und Bildschirme

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Feed | die Liste dessen, was das Panel in Schleife zeigt |
| Set | ein gespeicherter Feed; das Panel zeigt immer ein Set |
| Feed-Element | ein Gerät, ein eigener Bildschirm, eine Datenquelle, ein Drucker oder eine Animation |
| Bildschirm | ein Bild auf dem Panel; ein Element kann mehrere haben |
| Zelle | ein Teil des Bildschirms mit einem Wert, Text, einer Anzeige, einer Animation oder einem Symbol |

## Feed

Solange kein Feed zusammengestellt ist, zeigt das Panel nacheinander Ihre eigenen Bildschirme, die Geräte des Kontos, die gerade online sind, und die Drucker.

1. Klicken Sie auf **+** (**Zum Feed hinzufügen**).
2. Wählen Sie einen Tab: **Quellen**, **Geräte**, **Animationen**, **Meine Bildschirme** oder **Galerie**.
3. Klicken Sie auf das Gewünschte. Es kommt ans Ende des Feeds.
4. Ziehen Sie die Elemente in die gewünschte Reihenfolge.
5. Klicken Sie auf **Speichern**. Manche Elemente, etwa ein Bildschirm aus der Galerie, werden sofort gespeichert.

Beim nächsten Durchlauf wechselt das Panel zum neuen Feed.

Im Portal:

![Feed des Panels im Portal](../img/pixel-ui-feed.png)

In der App:

![Feed des Panels in der App](../img/pixel-app-feed.png){ width="320" }

Im Portal:

![Fenster Add to feed](../img/pixel-ui-add.png)

In der App:

![Fenster Add to the feed in der App](../img/pixel-app-add.png){ width="320" }

- Um ein Element vorübergehend auszublenden, schalten Sie auf seiner Karte **Auf dem Panel zeigen** aus.
- Um ein Element zu entfernen, klicken Sie auf **Aus dem Feed entfernen** (im Portal das Papierkorbsymbol).
- Ein Feed fasst bis zu 24 Elemente.
- Ein Bildschirm aus der Galerie wird als Ihre Kopie hinzugefügt.
- Ein Gerät oder Drucker mit Fehler erscheint zuerst, auch wenn es ausgeblendet ist oder nicht im Feed steht.

### Sets

Mit Sets wechseln Sie schnell, was das Panel zeigt. Zum Beispiel eines für die Arbeit, ein anderes für den Stream.

1. Klicken Sie auf **Neues Set**.
2. Fügen Sie Elemente hinzu.
3. Klicken Sie auf **Speichern**.

Möglich sind bis zu 8 Sets.

Damit das Panel ein anderes Set zeigt, wählen Sie es aus und klicken Sie auf **Auf dem Panel zeigen**. Das Set, das auf dem Panel läuft, darf nicht leer sein.

## Bildschirme eines Geräts

Jedes Gerät des iDryer-Projekts, also Trockner, Lagersystem oder Kammerheizung, bringt eigene fertige Bildschirme mit. Das Panel zeigt sie nacheinander. Auch Drucker, die Sie als Quelle hinzugefügt haben, haben fertige Bildschirme: Das Panel wählt den passenden nach dem Zustand des Druckers.

!!! info "Auch eigene Bildschirme sind möglich"
    Sie sind nicht auf die fertigen Bildschirme beschränkt. Ändern Sie einen davon oder stellen Sie [Ihren eigenen](#own) zusammen: Er kann Ihre Geräte und beliebige [Datenquellen](sources.md) zeigen, also Drucker, YouTube, Discord, Zahlen von Websites und aus Ihren Skripten.

Um die Bildschirme eines Geräts zu öffnen, klicken Sie auf das Element im Feed. In der App tippen Sie danach auf **Bildschirme bearbeiten**.

![Hauptbildschirm des Trockners](../img/pixel-screen-dryer-main.png)

![Temperaturdiagramm](../img/pixel-screen-dryer-temp-chart.png)

![Bildschirm des Lagersystems](../img/pixel-screen-storage-norm.png)

![Bildschirm der Kammerheizung](../img/pixel-screen-heater-main.png)

- Die Bildschirme erscheinen in der Reihenfolge der Liste.
- Von einem Element werden höchstens 5 Bildschirme gezeigt.
- Die Bildschirme eines Geräts gelten für alle Ihre Panels.
- Solange Sie nichts ändern, zeigt das Panel die fertigen Bildschirme. Nach der ersten Änderung gehört die Auswahl Ihnen.
- Um die fertigen Bildschirme zurückzuholen, klicken Sie auf **Auf Standardbildschirme zurücksetzen** (in der App **Auf Standard zurücksetzen**).

Um einen Bildschirm hinzuzufügen, klicken Sie auf **Bildschirm hinzufügen** und wählen Sie einen fertigen oder **Leerer Bildschirm**.

Im Portal:

![Bildschirme eines Geräts](../img/pixel-ui-screens.png)

In der App:

![Bildschirme eines Geräts in der App](../img/pixel-app-screens.png){ width="320" }

<a id="own"></a>

## Eigener Bildschirm

Ein eigener Bildschirm ist nicht an ein einzelnes Gerät gebunden. Er kann bis zu 8 Geräte und Quellen zusammen zeigen. Zum Beispiel so:

![Eigener Bildschirm: vier Drucker](../img/pixel-screen-own-printers.png)

![Eigener Bildschirm: Kurse und Wetter](../img/pixel-screen-own-markets.png)

1. Klicken Sie im Feed auf **+**.
2. Klicken Sie im Tab **Meine Bildschirme** auf **Eigener Bildschirm**.
3. Geben Sie einen Namen ein und klicken Sie auf **Erstellen und einrichten**.
4. Bauen Sie den Bildschirm aus Zellen auf. Wählen Sie bei jeder Zelle unter **Woher** ein Gerät oder eine Quelle.
5. Speichern Sie.

Eine Änderung am eigenen Bildschirm wirkt in allen Sets, in denen er vorkommt.

## Bildschirm-Editor

Ein Bildschirm ist ein Raster aus 4 Spalten und 2–4 Zeilen.

1. Wählen Sie unter **Rasterzeilen** 2, 3 oder 4.
2. Markieren Sie freie Felder: im Portal mit der Maus, in der App mit dem Finger.
3. Wählen Sie im Feld **Element** **Wert**, **Anzeige** oder **Animation**. Eigenen Text geben Sie als Wert ein: **Wert aus** → **Text**. Symbol und Farbfläche stellen Sie in der Zelle selbst ein.
4. Legen Sie fest, was gezeigt wird. Stellen Sie Schrift, Ausrichtung und Farben ein.
5. Klicken Sie auf **Speichern**.

Panels, die online sind, erhalten den Bildschirm sofort.

- Um eine Zelle zu verschieben, ziehen Sie sie.
- Um die Größe zu ändern, ziehen Sie an der weißen Ecke.
- Ein Bildschirm fasst bis zu 12 Zellen.
- Die Vorschau zeigt **Beispiel** (erfundene Werte) oder **Live** (was das Gerät gerade meldet).

!!! warning "Nur lateinische Buchstaben"
    Die Schriften des Panels enthalten keine kyrillischen Zeichen. Schreiben Sie Texte und Namen in lateinischen Buchstaben.

Im Portal:

![Editor: ausgewählte Zelle und ihre Einstellungen](../img/pixel-ui-editor.png)

In der App:

![Editor in der App: ausgewählte Zelle und ihre Einstellungen](../img/pixel-app-editor.png){ width="320" }

### Einstellungen des Bildschirms

| Einstellung | Was sie festlegt |
|---|---|
| **Hintergrund** | kein Hintergrund, Farben, Systemhintergrund oder Animation |
| **Effekt** | Glanz oder Ring über dem Bildschirm |
| **Anzeigebedingung** | wann der Bildschirm erscheint, zum Beispiel nur während des Betriebs |
| **Ton beim Erscheinen des Bildschirms** | **Kein Ton**, **Hinweis**, **Warnung** oder **Fehler** |

Ist die Bedingung nicht erfüllt, wird der Bildschirm übersprungen. Passt kein Bildschirm eines Elements, wird das ganze Element übersprungen.

## Animationen

1. Öffnen Sie **Animationen** und klicken Sie auf **GIF hochladen**.
2. Wählen Sie eine GIF-Datei bis 8 MB.
3. Ist sie nicht 128×32 groß, wählen Sie die Anpassung: **Füllen** schneidet die Ränder ab, **Einpassen** lässt Ränder frei, **Unverändert** behält die Größe, was bei einer kleinen Animation in einer Zelle praktisch ist.
4. Prüfen Sie die Vorschau und speichern Sie.

Nach der Anpassung darf die Animation höchstens 200 KB groß sein. Insgesamt können Sie bis zu 32 Animationen speichern.

Eine Animation kann Hintergrund sein, in einer Zelle liegen oder direkt in den Feed kommen. Auf einen Bildschirm passt eine hochgeladene Animation. Systemhintergründe zählen dabei nicht mit.

## Symbole

Ein Symbol können Sie aus dem Katalog nehmen oder Punkt für Punkt zeichnen. Die Suche im Katalog ist auf Englisch. Ändern Sie ein fertiges Symbol, wird es bei Ihren gespeichert.

## Galerie

In der Galerie liegen Bildschirme, Animationen und Symbole, die andere geteilt haben. Öffnen Sie **Bildschirme**, **Animationen** oder **Symbole**.

Klicken Sie im Portal auf **Zu mir kopieren** oder tippen Sie in der App auf **Kopie übernehmen**. Sie erhalten eine eigene Kopie, das Original bleibt beim Autor.

!!! warning "Neue Bildschirme und Symbole sind für alle sichtbar"
    Ein Bildschirm oder Symbol, das Sie erstellen, kommt sofort in die öffentliche Galerie. Schreiben Sie keine persönlichen Daten darauf. Um Ihre Arbeit aus der Galerie zu nehmen, öffnen Sie sie und klicken Sie auf **Privat machen**.

Kopien aus der Galerie bleiben privat, bis Sie sie selbst veröffentlichen. Eine unveränderte Kopie lässt sich nicht veröffentlichen. Eine Animation kommt nur dann in die Galerie, wenn beim Hochladen **Öffentlich** gewählt ist.

!!! warning "Veröffentlichen Sie nur, woran Sie die Rechte haben"
    Fremde Logos und Werke werden nach einer Beschwerde aus der Galerie entfernt.

Eine Animation oder ein Symbol, das auf einem Bildschirm verwendet wird, lässt sich nicht löschen. Entfernen Sie es zuerst vom Bildschirm.
