# Firmware Center – Build und Veröffentlichung

## GitHub Pages einrichten

Im Repository **Settings → Pages → Build and deployment → Source: GitHub Actions** wählen. Dann unter **Actions → Build firmware → Run workflow** den Branch main auswählen. Der Build-Workflow veröffentlicht bei Erfolg die vollständige Website inklusive Firmware. Ein separater manueller Upload ist nicht erforderlich.

Der Workflow startet automatisch nur bei Änderungen an seiner eigenen YAML-Datei (Initialisierung und Build-Anpassungen); alle normalen Quellcode-Änderungen lösen keinen neuen Firmware-Build aus. Er kann jederzeit manuell gestartet werden.

## Build-Umfang

- Arduino AVR 1.8.6: PumpController ATmega328P
- Arduino ESP32 3.3.12: Gateway WT32, Panel WT32 und P4 vor v3.00 / ab v3.00
- Adafruit GFX, SH110X, BusIO
- Hosttests und JavaScript-Syntaxprüfung
- PUP-CRC-Prüfung, ESP-Vollimages aus der Core-Toolchain, getrennte Manifeste und Katalog

Alle Firmwaredateien liegen zusätzlich im Actions-Artefakt `firmware-pages`. Wenn Pages-Deployment wegen der Repository-Einstellungen scheitert, bleibt ein erfolgreiches Build-Artefakt verfügbar. Bei einem fehlgeschlagenen Build werden keine Ersatz- oder alten Images als neue Firmware veröffentlicht.

## USB-Installation

ESP-Web-Tools verwendet die vollständigen, vom Core erzeugten Merge-Images (Offset 0). Diese sind keine OTA-Updates und können NVS/Einstellungen überschreiben. PUP-Dateien werden im normalen lokalen Updateweg verwendet. WT32 Gateway und Panel haben dieselbe Chipfamilie, deshalb ist die Wahl des richtigen Geräts durch den Benutzer nötig.

Der AVR-Web-Flasher unterstützt nur den vorhandenen PUP7-Bootloader; er prüft Paket-CRC und Bootloader-Antworten und schreibt ausschließlich die Anwendung. Für die Erstinstallation den separaten ISP-Weg mit lokalen Original-Backups und dokumentiertem Fuse-Stand verwenden. Keine originalen Sicherungen veröffentlichen.

Hardwaretests stehen aus. Keine Maschinenfreigabe.
