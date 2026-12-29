# Bambu-Lab-Drucker prüfen

Das Programm `bambu_report.py` zeigt, ob iDryer Ihren Bambu-Lab-Drucker versteht. Sie brauchen nur einen Computer. Ein PIXEL ist für die Prüfung nicht nötig.

!!! note "Unterstützung für Bambu Lab ist in Vorbereitung"
    In der Firmware 0.1.2 lässt sich kein Bambu-Lab-Drucker hinzufügen. Die Abfrage ist auf dem Panel mit simulierten Druckern geprüft, mit einem echten Drucker noch nicht.

Das Programm liegt im Repository des iDryer-Kerns: [tools/bambu-report](https://github.com/pavluchenkor/idryer-core/tree/main/tools/bambu-report). Es liest die Berichte des Druckers nach denselben Regeln wie die Firmware, die zur Veröffentlichung vorbereitet wird. Druck und Druckereinstellungen ändert es nicht.

## Was geprüft wird

- Verbindung und Zugangscode;
- Lesen der Druckerberichte;
- Druckerstatus, Fortschritt in Prozent und Restzeit;
- verwendetes Filament.

## Vorbereitung

1. Installieren Sie [Python](https://www.python.org/downloads/) 3.8 oder neuer.
2. Verbinden Sie den Computer mit demselben Netzwerk wie den Drucker. Schalten Sie das VPN aus.
3. Suchen Sie auf dem Bildschirm des Druckers IP-Adresse, Access Code und Seriennummer:

    | Was | P1P, P1S | Andere Modelle |
    |---|---|---|
    | IP-Adresse und Access Code | Settings → WLAN | Settings → LAN Only |
    | Seriennummer | Settings → Device | Settings → Device |

!!! warning "Ändern Sie den Modus des Druckers nicht"
    Schalten Sie LAN Only und Developer Mode nicht um. LAN Only trennt den Drucker von der Cloud und der App Bambu Handy.

!!! warning "Der Zugangscode ist geheim"
    Senden Sie den Access Code an niemanden.

## Prüfung

1. Starten Sie einen Druck auf dem Drucker.
2. Öffnen Sie ein Terminal und laden Sie das Programm herunter:

    ```sh
    curl -fLO https://raw.githubusercontent.com/pavluchenkor/idryer-core/main/tools/bambu-report/bambu_report.py
    ```

3. Starten Sie es.

    Windows:

    ```sh
    py bambu_report.py
    ```

    macOS und Linux:

    ```sh
    python3 bambu_report.py
    ```

4. Wählen Sie Englisch und geben Sie Adresse, Seriennummer und Zugangscode ein. Die Prüfung dauert bis zu einer Minute.
5. Vergleichen Sie Prozentwert und Filament mit dem Bildschirm des Druckers. Stimmen sie nicht überein, geben Sie im Programm ein, was der Drucker anzeigt.

Beispiel für das Ergebnis:

```text
How iDryer understands your printer:
  [YES] Connection and access code accepted
  [YES] The printer's reports are read in full
  [YES] Printer state: printing
  [YES] Printed 58%, 1:13 left (hours:minutes)
  [YES] iDryer Progress and PIXEL would show the print progress
  [YES] Filament in use: ABS
```

Während der Prüfung kann ein anderes Programm oder ein anderer Bildschirm am Drucker kurz die Verbindung verlieren.

## Ergebnis senden

Das Programm speichert eine Datei `bambu-report-….txt`. Hängen Sie sie an eine Antwort im Thema [Bambu Lab: printer check](https://forum.idryer.org/t/1853) im iDryer-Forum an. Jedes Ergebnis hilft: Anhand der NO-Zeilen wird die Firmware korrigiert.

Schlägt die Prüfung fehl, lesen Sie die [Beschreibung des Programms](https://github.com/pavluchenkor/idryer-core/blob/main/tools/bambu-report/README.md#if-something-goes-wrong). Dort sind die Fehlermeldungen erklärt.
