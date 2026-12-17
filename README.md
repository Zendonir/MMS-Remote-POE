# MMS Remote POE – Firmware Center

**[Firmware installieren und seriellen Monitor öffnen](https://zendonir.github.io/MMS-Remote-POE/)**

Zentrales Quellprojekt v0.12.0 für PumpController ATmega328P, Gateway WT32-ETH01, Bedienpanel WT32-ETH01 sowie Waveshare ESP32-P4-POE-ETH. Die P4-Builds unterscheiden zusätzlich die Chiprevision vor v3.00 und ab v3.00. Die Chiprevision ist nicht die Platinenrevision.

P4: ST7789 1,54 Zoll, 240 × 240, SPI; WT32 bleibt beim SH1106. Taster und Drehgeber unverändert.

## Dokumentation

- [Installation und Fehlerdiagnose](docs/guide.html)
- [Anschlussplan](ANSCHLUSSPLAN.md)
- [P4-Startdiagnose](P4_START_HIER.md)
- [DHCP und Fallback-Netz](NETZWERK_DHCP.md)
- [Build und Veröffentlichung](docs/BUILD.md)
- [Historische Installationsanleitung v0.10](INSTALLATION.md)

## Firmware und Installation

Die Website bietet nur tatsächlich gebaute Images an. USB-Vollinstallation der ESP-Geräte kann gespeicherte Einstellungen überschreiben. Für normale Updates die geprüften PUP-Pakete über den lokalen Gateway-Firmwaremanager verwenden. Der Browser-USB-Flasher des PumpControllers benötigt den bereits installierten PUP7-Bootloader; Erstinstallation/Bootloader-Reparatur bleibt ein ISP-Vorgang. Original-Flash- und EEPROM-Backups wurden bewusst nicht in dieses öffentliche Repository übernommen. Zugangsdaten vor Einsatz anpassen und Netzwerk isolieren.

## Entwicklung

GitHub Actions kompiliert und prüft Firmware für alle Zielprofile und veröffentlicht die Website als Pages-Artefakt. Der Workflow ist manuell startbar; nur Änderungen am Build-Workflow selbst lösen einen automatischen Build aus. Keine Hardwarefreigabe: Ersttests ausschließlich bei getrennter Pumpen-/Ventillast und sicher stillgesetzter Maschine.

`python tools/run_tests.py` führt Hosttests aus. Der Test der privaten Original-Backups wird in öffentlichen Checkouts übersprungen.
