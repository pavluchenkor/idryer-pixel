# YouTube-Schlüssel für die Datenquelle

Die Quelle „YouTube“ zeigt auf dem Panel die Zahl der Kanalabonnenten oder der Zuschauer des Streams. Das Portal holt diese Zahlen über die YouTube Data API v3.

## Brauchen Sie einen eigenen Schlüssel

Ein eigener Schlüssel ist optional. Ohne ihn holt das Portal die Daten mit einem gemeinsamen Schlüssel und aktualisiert sie **einmal pro Stunde**.

| | Ohne eigenen Schlüssel | Mit eigenem Schlüssel |
|---|---|---|
| Kanalabonnenten | einmal pro Stunde | alle 5 Minuten |
| Zuschauer des Streams | einmal pro Stunde | einmal pro Minute |

!!! tip "Sie streamen? Erstellen Sie einen eigenen Schlüssel"
    Soll das Panel einen Stream oder andere Aktivität in Echtzeit verfolgen, zum Beispiel die Zahl der Zuschauer, erstellen Sie einen eigenen Schlüssel. Ohne ihn wird die Zahl nur einmal pro Stunde aktualisiert, und das Panel zeigt einen veralteten Wert.

Für die Zahl der Abonnenten reicht der gemeinsame Schlüssel meist aus.

## Was der Schlüssel erlaubt und was nicht

Ein API-Schlüssel ist nicht mit Ihrem YouTube-Konto verbunden. Er gehört zu einem Projekt in Google Cloud: Google zählt damit das Kontingent der Anfragen dieses Projekts.

Mit einem Schlüssel und ohne Anmeldung lassen sich nur **öffentliche Daten** lesen, also das, was jeder auf YouTube ohne Anmeldung sieht: Zahl der Abonnenten, Aufrufe, Videotitel. In der YouTube-Dokumentation steht: „unauthorized requests only retrieve public data“ ([Getting started → Supported operations](https://developers.google.com/youtube/v3/getting-started)).

Mit dem Schlüssel lässt sich der Kanal **nicht** verwalten: keine Videos hochladen, ändern oder löschen, keine Kommentare schreiben, keine privaten Daten lesen. Dafür ist eine Anmeldung über OAuth 2.0 mit Ihrer ausdrücklichen Zustimmung auf einer Google-Seite nötig: „Operations that insert, update, or delete resources always require user authorization“ ([Getting started](https://developers.google.com/youtube/v3/getting-started), [Authentication](https://developers.google.com/youtube/v3/guides/authentication)).

### Kontingent

- Ein Projekt erhält kostenlos **10 000 Einheiten pro Tag** ([Getting started → Quota usage](https://developers.google.com/youtube/v3/getting-started)).
- Eine Anfrage nach der Zahl der Abonnenten (`channels.list`) oder der Zuschauer (`videos.list`) kostet **1 Einheit** ([Quota calculator](https://developers.google.com/youtube/v3/determine_quota_cost)).
- Mit eigenem Schlüssel verbraucht das Portal pro Quelle etwa 288 Einheiten am Tag für Abonnenten (alle 5 Minuten) oder etwa 1 440 Einheiten für Zuschauer (einmal pro Minute). Das Kontingent eines Schlüssels reicht für einen Stream und mehrere Kanäle.

### Wenn der Schlüssel in fremde Hände gerät

Ein Schlüssel, der auf die YouTube Data API v3 beschränkt ist (Schritt 5 unten), funktioniert nur für diese API. Fremde könnten damit öffentliche YouTube-Daten lesen und das Kontingent Ihres Projekts verbrauchen. Ist das Kontingent aufgebraucht, wird die Quelle auf dem Panel bis zum nächsten Tag nicht mehr aktualisiert.

Ein Schlüssel ohne Beschränkung funktioniert für alle im Projekt aktivierten APIs: „API keys without API restrictions can be used with all APIs that accept keys“ ([Google Cloud: API keys](https://docs.cloud.google.com/docs/authentication/api-keys)). Deshalb ist die Beschränkung Pflicht.

Sie können den Schlüssel jederzeit auf der Seite [Credentials](https://console.cloud.google.com/apis/credentials) löschen oder durch einen neuen ersetzen.

## Schlüssel erstellen

!!! note "Hinweis"
    Erstellen Sie den Schlüssel in einem eigenen Google-Cloud-Projekt. Nehmen Sie keine Schlüssel aus Projekten, in denen andere Dienste von Ihnen laufen, zum Beispiel Firebase: Kontingent und Beschränkungen gelten dort gemeinsam.

### Schritt 1. Projekt erstellen

Öffnen Sie die [Projekterstellung](https://console.cloud.google.com/projectcreate), tragen Sie im Feld **Project name** einen Namen ein, zum Beispiel `PIXEL`, und klicken Sie auf **Create**.

![Projekt erstellen](../img/youtube-01-project.png)

### Schritt 2. YouTube Data API v3 aktivieren

Öffnen Sie [YouTube Data API v3](https://console.cloud.google.com/apis/library/youtube.googleapis.com) und klicken Sie auf **Enable**.

Schlüssel und API gehören zu einem Projekt. Prüfen Sie vor dem Klick oben auf der Seite neben dem Google-Cloud-Logo, ob das neue Projekt ausgewählt ist. Prüfen Sie das auch in den nächsten Schritten.

![YouTube Data API v3 aktivieren, oben ist das Projekt PIXEL ausgewählt](../img/youtube-02-enable.png)

### Schritt 3. Credentials öffnen

Wählen Sie links im Menü **APIs & Services** den Punkt **Credentials** oder öffnen Sie [Credentials](https://console.cloud.google.com/apis/credentials) direkt.

![Punkt Credentials im Menü APIs & Services](../img/youtube-03-menu.png)

In einem neuen Projekt ist die Liste **API Keys** leer.

![Seite Credentials eines neuen Projekts](../img/youtube-04-credentials.png)

### Schritt 4. Schlüssel anlegen

Klicken Sie auf **Create credentials** und wählen Sie **API key**.

![Menü Create credentials](../img/youtube-05-create.png)

### Schritt 5. Schlüssel beim Erstellen beschränken

Im Fenster **Create API key**:

1. Tragen Sie im Feld **Name** einen verständlichen Namen ein, zum Beispiel `PIXEL`.
2. Öffnen Sie die Liste **Select API restrictions**, markieren Sie nur **YouTube Data API v3** und klicken Sie auf **OK**. Schneller finden Sie den Punkt, wenn Sie in der Zeile **Filter** `YouTube` eintippen.
3. Lassen Sie unter **Application restrictions** **None** stehen: Den Schlüssel nutzt der Server des Portals, keine Website und keine App.
4. Klicken Sie auf **Create**.

![Fenster Create API key: nur YouTube Data API v3 ist markiert](../img/youtube-06-restrict.png)

### Schritt 6. Schlüssel kopieren

In der Liste **API Keys** muss beim Schlüssel in der Spalte **Restrictions** **YouTube Data API v3** stehen. Steht dort etwas anderes, klicken Sie auf den Namen des Schlüssels und korrigieren Sie die Beschränkung.

![Der Schlüssel in der Liste API Keys](../img/youtube-07-list.png)

Klicken Sie auf **Show key** und kopieren Sie den Schlüssel mit der Schaltfläche rechts daneben.

![Fenster mit Schlüssel und Kopierschaltfläche](../img/youtube-08-show-key.png)

!!! warning "Achtung"
    Veröffentlichen Sie den Schlüssel nicht und verschicken Sie ihn nicht in Nachrichten. Ist er in fremde Hände geraten, ersetzen Sie ihn auf der Seite [Credentials](https://console.cloud.google.com/apis/credentials).

### Schritt 7. Schlüssel im Portal einfügen

1. Öffnen Sie [Datenquellen](https://portal.idryer.org/pixel/sources) und klicken Sie auf **Neue Quelle**.
2. Wählen Sie die Art **YouTube**, geben Sie einen Namen ein, wählen Sie, was gezeigt wird, und geben Sie den Kanal an.
3. Fügen Sie den Schlüssel in das Feld **Eigener Schlüssel für YouTube Data API v3 – optional** ein und klicken Sie auf **Speichern**.

Im Portal:

![Quelle YouTube, Feld für den eigenen Schlüssel](../img/pixel-ui-source-youtube.png)

In der App:

![YouTube-Quelle in der App](../img/pixel-app-source-youtube.png){ width="320" }

Das Portal speichert den Schlüssel und zeigt ihn nie wieder an. Wenn Sie ihn für eine weitere Quelle brauchen, bewahren Sie eine Kopie auf.

Um zum gemeinsamen Schlüssel zurückzukehren, öffnen Sie die Quelle, markieren Sie **Eigenen Schlüssel entfernen und den gemeinsamen nutzen** und klicken Sie auf **Speichern**.

## Wie das Portal den Schlüssel speichert

- Der Schlüssel liegt verschlüsselt in der Datenbank des Portals. Ohne den Verschlüsselungsschlüssel, den es nur auf dem Server gibt, lässt er sich nicht lesen.
- Der Schlüssel wird in der Oberfläche nicht angezeigt und nicht an den Browser zurückgegeben.
- Bei Anfragen an Google wird der Schlüssel im Header `x-goog-api-key` übertragen, nicht in der Adresse, wie Google es empfiehlt ([Best practices for managing API keys](https://docs.cloud.google.com/docs/authentication/api-keys-best-practices)).
