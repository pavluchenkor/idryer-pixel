# Check a Bambu Lab printer

The `bambu_report.py` program shows whether iDryer understands your Bambu Lab printer. You only need a computer. You do not need a PIXEL for the check.

!!! note "Bambu Lab support is in preparation"
    You cannot add a Bambu Lab printer in firmware 0.1.2. Polling has been tested on the panel with simulated printers, and not yet with a real printer.

The program is in the iDryer core repository: [tools/bambu-report](https://github.com/pavluchenkor/idryer-core/tree/main/tools/bambu-report). It reads the printer reports by the same rules as the firmware that is being prepared for release. It does not change the print or the printer settings.

## What is checked

- connection and access code;
- reading of the printer reports;
- printer state, print percentage and time left;
- filament in use.

## Preparation

1. Install [Python](https://www.python.org/downloads/) 3.8 or newer.
2. Connect the computer to the same network as the printer. Turn the VPN off.
3. Find the IP address, Access Code and serial number on the printer screen:

    | What | P1P, P1S | Other models |
    |---|---|---|
    | IP address and Access Code | Settings → WLAN | Settings → LAN Only |
    | Serial number | Settings → Device | Settings → Device |

!!! warning "Do not change the printer mode"
    Do not switch LAN Only or Developer Mode. LAN Only disconnects the printer from the cloud and the Bambu Handy app.

!!! warning "The access code is a secret"
    Do not send the Access Code to anyone.

## Check

1. Start a print on the printer.
2. Open a terminal and download the program:

    ```sh
    curl -fLO https://raw.githubusercontent.com/pavluchenkor/idryer-core/main/tools/bambu-report/bambu_report.py
    ```

3. Run it.

    Windows:

    ```sh
    py bambu_report.py
    ```

    macOS and Linux:

    ```sh
    python3 bambu_report.py
    ```

4. Enter the address, serial number and access code. The check takes up to a minute.
5. Compare the print percentage and the filament with the printer screen. If they do not match, type what the printer shows.

Example of the result:

```text
How iDryer understands your printer:
  [YES] Connection and access code accepted
  [YES] The printer's reports are read in full
  [YES] Printer state: printing
  [YES] Printed 58%, 1:13 left (hours:minutes)
  [YES] iDryer Progress and PIXEL would show the print progress
  [YES] Filament in use: ABS
```

During the check, another program or display connected to the printer may lose its connection for a short time.

## Send the result

The program saves a `bambu-report-….txt` file. Attach it to a reply in the [Bambu Lab: printer check](https://forum.idryer.org/t/1853) topic on the iDryer forum. Any result is useful: the NO lines are used to fix the firmware.

If the check fails, see the [program description](https://github.com/pavluchenkor/idryer-core/blob/main/tools/bambu-report/README.md#if-something-goes-wrong): it explains the error messages.
