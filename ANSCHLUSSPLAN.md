# Anschlussplan v0.12 – Bedienbox mit zwei EC11-Endlosdrehgebern

## Waveshare ESP32-P4-POE-ETH (ohne WiFi6), Rev 1.1

| Funktion | GPIO | Header-Pin |
|---|---:|---:|
| FLOW A | 16 | 6 |
| FLOW B | 18 | 4 |
| SPIT A | 17 | 5 |
| SPIT B | 19 | 2 |
| FLOW Drucktaster | 20 | 35 |
| SPIT Drucktaster | 21 | 34 |
| TFT SCL (SPI SCK) | 27 | 27 |
| TFT SDA (SPI MOSI) | 32 | 26 |
| TFT RST | 26 | 29 |
| TFT DC | 23 | 31 |
| TFT CS | 22 | 32 |
| TFT VCC / BL* | 3V3 | 36 |
| GND | GND | 3, 8, 13, 18, 23, 28, 33, 38 |
| FAST PUMP | 14 | 9 |
| AIR ONLY | 15 | 7 |
| COOLANT MANUAL | 6 | 10 |

P4 Rev 1.1 Pinbelegung: https://chiptron.eu/pinouts/waveshare-esp32-p4-eth-pinout/ und https://docs.waveshare.com/ESP32-P4-ETH . Pin 1 und Boardrevision prüfen. Kein WiFi6-Modell (andere interne Belegung). Original-PoE-Modul und geeigneter PoE-Switch; USB/PoE beim Flashen nicht parallel ohne geprüften Herstellerpfad.

## WT32-ETH01 (Original, nicht EVO)

| Funktion | GPIO / Beschriftung |
|---|---|
| FLOW A | IO36 |
| FLOW B | IO35 |
| SPIT A | IO39 |
| SPIT B | IO15 |
| OLED SDA | IO32 / CFG |
| OLED SCL | IO33 / 485_EN |
| OLED VDD / Pull-ups | 3V3 |
| FAST PUMP | IO14 |
| AIR ONLY | IO4 |
| COOLANT MANUAL | IO17 / TXD (nicht TXD0) |

WT32: IO35/36/39 ohne interne Pull-ups, deshalb externe Pull-ups zwingend. GPIO15 ist Strapping-Pin; Low beim Reset unterdrückt ROM-Bootmeldungen. Alle Encoderstellungen beim Neustart prüfen. Falls GPIO17 LED belastet, Ruhepegel prüfen. WT32 benötigt separate 5-V-Versorgung bzw. passenden PoE-Splitter. Quellen: https://wiki.wireless-tag.com/docs/en/WT32-ETH01/board_features.html ; https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html

## Jeder passive EC11: drei Kontakte, vier externe Widerstände insgesamt

```
              3V3                    3V3
               |                      |
             4,7k                   4,7k
               |                      |
GPIO A --------+---- A     B ---------+-------- GPIO B
                     \   /
                       C
                       |
                      GND
```

A und B sind die zwei Quadraturkontakte, C ist der gemeinsame Kontakt (Datenblatt / Durchgang prüfen; bei nackten EC11 oft Mitte). P4: Je ein Tasterkontakt nach GND, der andere an GPIO20 (FLOW) bzw. GPIO21 (SPIT). Druck schaltet zwischen Schrittweite 1 und konfigurierter Schrittweite um; * im Display zeigt Feinmodus. WT32: Tasterkontakte unbenutzt. Kein 5 V an Signale. Vier Pull-ups à 4,7 kΩ an 3,3 V; kurze Leitungen, gemeinsame Masse. Bei einem Modul mit integrierten Pull-ups sicherstellen, dass diese nur nach 3,3 V gehen. Kein 100-nF-Kondensator pauschal nötig; Entprellung durch Graycode-Auswertung; bei Störungen Leitungsführung überprüfen. Optional kleine Filterkondensatoren erst nach Signalprüfung. Wenn Drehung falsch herum: A/B tauschen oder in Einstellungen invertieren.

FAST = Taster (Schließer), AIR und COOLANT MANUAL = rastende Schalter (Schließer), je GPIO nach GND. Interner Pull-up. WT32: OLED SH1106 I2C Adresse 0x3C, 128x64, 3,3 V. P4: ST7789 SPI 240x240, alle Displayleitungen rechts. *BL nur direkt an 3V3, wenn Modul für direkte Versorgung ausgelegt ist. Keine Versorgung über GPIO.

## Gateway WT32-ETH01 – Direktmontage Pegelwandler ab v0.12.2

| Gateway (Funktionsleiste, nicht Programmierleiste) | Pegelwandler | PumpBoard |
|---|---|---|
| RXD / GPIO5 | LV4 ↔ HV4 | SCL / A5 |
| TXD / GPIO17 | LV3 ↔ HV3 | SDA / A4 |
| GND | GND | GND |
| 3V3 | LV | – |
| – | HV | 5V des PumpBoards |

I²C 100 kHz. GPIO5 ist ein Strapping-Pin: vor Reset muss er durch einen passenden I²C-Pull-up auf 3,3 V liegen. Beide Signal-Ruhepegel prüfen, vor dem Löten tatsächliche Reihenfolge und Orientierung kontrollieren. WT32 separat passend versorgen, keine fremden 5-V-Versorgungen parallel verbinden. Kein 5V direkt an ESP32. Keine IO14-GND-Brücke nötig. Pumpenlasten bei Erstprüfung getrennt lassen. Bei alten Gateway-Firmwares bis v0.12.1 gilt noch GPIO32/33; das WT32-RemotePanel bleibt unverändert.

## PUMP Board AVR (bisherige rekonstruierte Belegung, vor Lastanschluss prüfen)

D2 DIR low, D3 STEP, D4 EN low, D5 AIR Eingang low, D6 COOLANT Eingang low, D7 zweiter COOLANT Eingang low (ehemals FAST; D6 und D7 ODER-verknüpft), D8 Luftrelais high, D9 Flüssigkeitsrelais high, D12 LED high. SDA/SCL A4/A5. Pinmapping ist aus der Originalfirmware rekonstruiert, keine elektrische Abnahme. Eingangssignale über vorhandene Originalschaltung führen; keine Fremdspannung direkt an den AVR.

Die Flankenanzahl pro Rastschritt ist in `RemotePanel/BoardProfile.h` unabhängig je Encoder einstellbar (P4: 2, WT32: 4). Kein Potentiometer mehr und keine analoge Stellungsauswertung.

Ab v0.12.3: D7 startet normale Kühlung mit FLOW/SPIT-Sollwerten, nicht FAST PUMP. AIR ONLY und COOLANT MANUAL am Panel sind rastend; nach Verbindungsverlust erst beide ausschalten und FAST loslassen. Die manuelle Zeitbegrenzung bleibt konfigurierbar. Drehgeberdiagnose zeigt AB und Flankenzähler.

Ab v0.12.4 erfasst P4 beide Encoder über GPIO-Flankeninterrupts; bei fehlgeschlagener ISR-Initialisierung wird POLL angezeigt. Die Panel-Webdiagnose zählt A und B getrennt, gültige Schritte und ungültige Doppelsprünge. GPIO-Belegung unverändert. WT32 bleibt bei Polling.

Ab v0.12.5: Panel-Webdiagnose → Eingangslog starten, Eingänge einzeln betätigen, Log stoppen und TXT herunterladen/kopieren. Erfasst IRQ-Pin, AB-Pegel, Quadratur-Akkumulator und Schritt, Panel-Schalter sowie gemeldete PumpBoard-Eingänge. D6 ist bei aktivem D7 nicht separat aus dem bestehenden Protokoll erkennbar. Panel-Puffer 128 Ereignisse; Browser markiert Überläufe. Keine Steuerbefehle durch Logfunktionen.

Ab v0.12.6: P4 PCNT-Hardwarediagnose parallel zur bisherigen IRQ-Auswertung. Netto = gerichteter Quadraturzähler; brutto = erkannte A/B-Flanken (1 µs Hardwarefilter). Die PCNT-Werte steuern keine Ausgänge. -- = Einheit nicht verfügbar; Zählerlimit ±30000.
