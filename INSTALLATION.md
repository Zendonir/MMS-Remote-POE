# v0.10.0 – Wechsel von deinem bereits installierten v0.9-Gateway

## 1. Neue Anwendungs-PUPs bauen

Maschine stillsetzen und gegen Anlauf sichern. Ersttests bei getrennten Pumpen-/Ventillasten. Alten Ordner sichern, ZIP in einen **neuen** Ordner entpacken, nicht mit vorherigen Ständen vermischen.

PowerShell im neuen Ordner (WT32 ist die Panelvariante aus dem Screenshot):

```powershell
powershell -ExecutionPolicy Bypass -File .\build_all_updates.ps1 -Panel WT32
```

Bei P4 stattdessen `-Panel P4`, für beide `-Panel Both`. Benötigt Arduino CLI, Arduino AVR Boards, ESP32-Core 3.3.12, Adafruit GFX / SH110X / BusIO und Python 3 wie beim vorherigen Build. Ohne passende installierte Toolchains bricht das Skript ab. Ergebnis in `Build/`:

- `Gateway_WT32.pup`
- `PumpController.pup`
- `RemotePanel_WT32.pup` (oder `RemotePanel_P4.pup`)
- `manifest.json` mit Paketprüfung

## 2. Installationsreihenfolge

1. Am v0.9-Gateway `http://192.168.4.1/firmware` öffnen. Ggf. alten Upload abbrechen. `Gateway_WT32.pup` auswählen, die dort noch vorhandene Bestätigung setzen und installieren. Gateway startet neu; Setup-WLAN erneut verbinden, Seite neu laden. Der neue Firmwaremanager trägt v0.10 und hat keine Service-Checkbox mehr. Sollte der alte Gateway-Updater nicht mehr funktionieren, einmalig den normalen seriellen Flashweg verwenden.
2. Auf dem neuen Gateway `PumpController.pup` installieren. Der vorhandene AVR-Bootloader bleibt installiert. **Keine Fuse- oder Bootloaderänderung** für normale Updates. Wenn der noch alte AVR seinen Boot-Einstieg verweigert, können bei diesem einmaligen Übergang die alten Eingangsbedingungen weiterhin gelten; nicht mit Brücken umgehen, sondern Maschine sicher stillsetzen und normale Eingänge/Taster loslassen. Wenn der AVR bereits im Recovery-Bootloader ist, kann der neue Gateway direkt erneut programmieren. Nach Erfolg Gateway wieder verbinden. Wenn Panel und AVR verbunden sind, muss Gateway-Status AVR-Version 0.10.0 melden. Bei Fehler konkrete I2C-Meldung prüfen.
3. `RemotePanel_WT32.pup` (oder P4-Datei passend zur realen Hardware) am neuen Gateway auswählen. Wenn das **alte** Panel bei seinem alten Empfangscode noch ablehnt oder nicht antwortet, einmal kontrolliert neu starten und erneut versuchen. Das v0.10-Gateway zeigt detailliertere Fehler, kann aber die bereits auf dem anderen Mikrocontroller laufenden alten Prüfungen nicht entfernen. Wenn es weiterhin ablehnt, ist ein einmaliger normaler USB/UART-Flash von `RemotePanel/RemotePanel.ino` nötig. Erst danach existiert auf dem Panel der neue direkte Web-Updater. Keine Betriebs-/Testbrücke notwendig.
4. Auf `http://192.168.4.1/panel` Panel-Version 0.10.0, Pumpenlink, Sollwerte und OLED prüfen. Drehgeberwerte ändern, warten und bei sicher abgeschalteten Lasten neu starten, gespeicherte Werte prüfen.
5. Mit getrennten Lasten zunächst Ausgangspolarität und Schrittsignal, danach einzeln Verbraucher unter unabhängiger Abschaltung testen. AIR ONLY 3 s, FAST PUMP 2 s, Kühlung/SPIT 10 s; anschließend Websteuerung Luft/Kühlung bis 60 s und STOP. Browser schließen bzw. Verbindung trennen: Ausgänge müssen sicher ausfallen. Lokale Eingangskonflikte sowie Wiederanlauf nach Update und Abbruch prüfen. Erst nach elektrischer und funktionaler Prüfung CNC anschließen.

## 3. Normale Updates ab v0.10

Gateway-Firmwaremanager wie oben. Keine Service-Auswahl, keine Checkbox, kein Jumper. Alternativ von einem Rechner im Panel-Ethernet-Subnetz `http://<Panel-IP>/firmware` öffnen. Die aktuelle IP steht unter `/gateway-status` oder auf der Gateway-Startseite. Ohne DHCP ist die Panel-Fallback-IP 192.168.77.11 (PC z.B. 192.168.77.100/24); Gateway 192.168.77.10. Nicht davon ausgehen, dass Gateway-Setup-WLAN automatisch ins Ethernet routet. Panel-Direktseite nimmt nur Panel-PUPs. Gateway nimmt alle drei Gerätetypen. Beide verwenden dieselben PUP-Prüfungen.

Bei Abbruch oder fehlerhaftem Upload wird die OTA-Session beendet. Neue Firmware wird erst nach gültigem CRC und Commit gebootet. Nach Fehlern wird die Steuerverbindung neu aufgebaut; gehaltene Eingänge sollen nicht automatisch wieder starten. Falls AVR-Flash bereits begonnen hat, kann der AVR im Recovery-Bootloader bleiben und muss neu programmiert werden. Gerät bei Update nicht abschalten. Browserfehlermeldung nicht mit bestätigtem Hardwarezustand verwechseln.

Einzelkomponente patchen:

```powershell
powershell -ExecutionPolicy Bypass -File .\build_update.ps1 -Target Gateway
# oder Pump, PanelWT32, PanelP4
```

Nur die gewünschte Datei hochladen. Bei Änderungen des gemeinsamen Steuerprotokolls alle betroffenen Geräte aktualisieren. Die neue Langzeit-Webbedienung erst benutzen, wenn Gateway, AVR und Panel v0.10 laufen; ältere Geräte erkennen das neue Befehlsbit nicht.

## 4. Einmalige Wiederherstellung / Serienflash

WT32: bisherige Boardvariante WT32-ETH01 4 MB, Minimal SPIFFS (1.9 MB APP with OTA), Upload 115200. Normaler ESP32-Downloadmodus über USB/UART mit IO0 beim Reset (nur wenn der alte Updater nicht erreichbar ist), danach normal booten. CP2104 TX→RX0, RX→TX0, GND; Pegel 3,3 V. Erase All Flash deaktiviert, sofern Einstellungen erhalten bleiben sollen. P4: vorhandenes Waveshare ESP32-P4-POE-ETH-Boardprofil 8 MB, passende Boardrevision und USB-C/UART-Flashweg. Keine falsche Chipfamilie flashen. Anschlussplan beachten.

AVR: `Recovery/` enthält unveränderte Original-Backups und Fuses. Nur bei notwendiger Erstinstallation des benutzerdefinierten Bootloaders den vollständigen Build (`build_windows.ps1`) und den bestehenden ISP-Weg verwenden. Keine Fuse-Änderung für v0.10-Anwendungsupdates. `tools/uart_recovery.py` ist der alternative USB-UART-Wiederherstellungsweg für den installierten PUP7-Bootloader. Firmware ist nicht als Hardware-geprüft freigegeben.
