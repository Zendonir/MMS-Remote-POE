# v0.11 – P4 Fehlerdiagnose und Bedienpanel

Annahme: Waveshare ESP32-P4-POE-ETH ohne WiFi6, Rev 1.1. USB-C ist CH343P/UART0. Neue Firmware schreibt Diagnose ausdrücklich auf Serial0, 115200 8N1, RX38/TX37. OLED bleibt SH1106 128x64, Adresse 0x3C. GPIO20/21 sind jetzt Drucktaster (Fein-/Normalmodus). Protokoll und Pumpenausgangsschutz bleiben unverändert. Kein Servicejumper.

## Zuerst nur P4 über USB flashen
1. Maschine stillsetzen, Pumpenlasten trennen. PoE und externe Leitungen am P4 abziehen.
2. In Arduino IDE RemotePanel/RemotePanel.ino öffnen. Board Waveshare ESP32-P4-POE-ETH, passende Chiprevision/Flashgröße und Partition wählen; USB CDC On Boot deaktivieren, falls das Menü vorhanden ist. COM-Port des CH343P auswählen. Bibliotheken Adafruit SH110X/GFX/BusIO installieren. ESP32-Core mit diesem Boardprofil erforderlich. Kein generisches P4-Profil.
3. Hochladen über USB-C. Seriellen Monitor 115200 öffnen, Reset drücken. Bei fehlender Ausgabe Boardrevision und Bootloader/Flash-Log prüfen. Bei unlesbaren Daten trotz 115200 auch ohne Peripherie ist ein Problem vor setup() möglich.
4. Erwartet: [BOOT], [GPIO], [NVS], [ENC], [I2C], [OLED], [ETH], [HTTP], [READY], danach [RUN] alle 3 s. OLED darf ohne Display fehlen. I2C 0x18 ist der Audio-Codec. 0x3C muss mit angeschlossenem SH1106 antworten. 0x3D wird diagnostiziert, nicht als Displayadresse benutzt.
5. Erst danach OLED anschließen (stromlos), dann Ethernet mit gemeinsamer LAN-Verbindung zum Gateway. Ohne DHCP Fallback Gateway .10, Panel .11 im Netz 192.168.77.0/24. Beide müssen am selben Layer-2-Netz hängen. PumpController erst danach testen.

## Windows Build nur P4
Im Projektordner PowerShell: `powershell -ExecutionPolicy Bypass -File .\build_update.ps1 -Target PanelP4`
Erzeugt bei erfolgreicher Kompilierung Build/RemotePanel_P4.pup und Build/RemotePanel_P4/RemotePanel.ino.bin etc. Bei nicht erreichbarem Panel den USB-Upload aus der IDE verwenden, nicht das PUP über das Gateway.

## Grenzen
Hosttests und JavaScript-Prüfung ausgeführt (siehe TESTERGEBNIS.txt); keine Arduino-Zieltoolchain verfügbar, kein Hardwaretest, keine kompilierten Dateien enthalten. Ursache des ursprünglichen Bootfehlers noch nicht nachgewiesen. Bestehende ältere Installationsdokumente beziehen sich auf v0.10; diese Datei hat Vorrang für P4. Alte Recovery-Dateien unverändert. Die Drucktasterfunktion ist neu und noch nicht am Gerät geprüft. Kein WiFi6-Modell unterstützt.
