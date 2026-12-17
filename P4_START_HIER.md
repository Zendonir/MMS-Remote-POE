# v0.12 – P4 ST7789 Farbdisplay

ST7789 SPI (240 x 240): GND=GND, VCC=3V3, SCL=GPIO27, SDA=GPIO32, RST=GPIO26, DC=GPIO23, CS=GPIO22, BL=3V3 only if module supports direct 3.3 V backlight input.

Waveshare ESP32-P4-ETH ohne WiFi6. Chiprevision v3.00 oder neuer: P4-V3-Build (bei dem zuvor gemeldeten Chip v3.2). Vorherige Chiprevision: P4-Build.

| Display | P4 rechte Leiste |
|---|---|
| GND | GND (zwischen GPIO26 und GPIO27) |
| VCC | 3V3 |
| SCL | GPIO27 |
| SDA | GPIO32 |
| RST | GPIO26 |
| DC | GPIO23 |
| CS | GPIO22 |
| BL | 3V3 sofern Modul direkt dafür ausgelegt |

Keine 5 V, kein GPIO als Versorgung. GPIO7/8 bleiben beim P4 für das Display unbenutzt. RUN und EN bleiben frei. Taster und Encoder wie im Anschlussplan.

USB-Flash: Maschine stillsetzen, Lasten trennen, PoE abziehen, richtigen Chip-Build auswählen. Falls Web Serial nicht initialisiert: offizielles Espressif Flash Tool mit dem passenden Vollimage (Offset 0), BOOT/RESET nach Herstelleranleitung. Einstellungen können überschrieben werden.

Serieller Monitor UART0, 115200 8N1. Erwartet: [BOOT] PumpPanel v0.12, [TFT] ST7789 SPI ..., [TFT] init sent; visual check required, [ETH], [READY]. Der SPI-Bus liefert hier keine Bestätigung der Displayverbindung. Bei schwarzem Bild zuerst VCC/BL, GND und Leitungen prüfen. Farbtest über die Panel-Weboberfläche. WT32-Firmware verwendet weiterhin SH1106.

Keine Hardwarefreigabe. Pumpenlogik und Kommunikationsprotokoll unverändert.
