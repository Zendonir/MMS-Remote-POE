# Build und Migration

## Originalquellen
Das bisherige v0.10-Archiv muss unverändert importiert werden, bevor ein Release gebaut wird. Bekannte Einstiegspunkte: Gateway/Gateway.ino, RemotePanel/RemotePanel.ino, PumpController/PumpController.ino, Shared/Protocol.h. Beide Panelprofile müssen erhalten bleiben.

## Zielprofile
- gateway-wt32: WT32-ETH01
- panel-wt32: WT32-ETH01
- panel-p4: Waveshare ESP32-P4 PoE, genaue Revision prüfen
- pump-controller: ATmega328P mit bestehendem Bootloader und EEPROM-Initialisierung

## Release-Regeln
Keine geratenen Boardprofile, Flashoffsets, Fuses oder Protokollkonstanten. ESP32-Flashmanifest aus den tatsächlich erzeugten Buildartefakten ableiten. AVR-Initialflash und EEPROM getrennt bereitstellen. Hardwaretest mit abgeklemmten Aktoren. Pages darf nur vollständige, geprüfte Buildartefakte anbieten.

## P4 Diagnose
Bootlog 115200 Baud; Versorgung, PHY-Modell, MDC/MDIO, RMII-Takt, Reset und Ethernet-IP prüfen. GPIO-Belegung des OLED und der Encoder mit Schaltplan und Originalquellen vergleichen. Gateway ETH OK allein bestätigt keine Panelverbindung.
