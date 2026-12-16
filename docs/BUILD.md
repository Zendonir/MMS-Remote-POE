# Firmware Center – Build und Veröffentlichung

Die Seite wird aus main /docs veröffentlicht. Der Browser bietet ausschließlich im Katalog vorhandene Builds an. Keine Beispiel-BINs.

1. Das originale v0.11-Quellprojekt in die Repository-Wurzel entpacken (Gateway, RemotePanel, PumpController, Shared, Bootloader, tools, tests, Build-Skripte). Recovery-Backups und persönliche Konfiguration nicht in dieses öffentliche Repository hochladen.
2. Unter Actions den Workflow Build firmware manuell starten. Er baut alle vier Varianten, prüft PUP-Dateien und erzeugt ESP Web Tools Manifeste sowie den Katalog.
3. Das Artefakt firmware-pages herunterladen und seinen Inhalt nach docs/firmware übernehmen (ein Commit). Erst dann werden Installationsbuttons sichtbar.
4. Bei Buildfehlern keine alten Images als neue Version veröffentlichen.

ESP-Images enthalten Bootloader, Partitionstabelle und Anwendung entsprechend den vom Arduino-Core ausgegebenen Flash-Argumenten. AVR-USB nutzt ausschließlich den vorhandenen PUP7-Bootloader. ISP-Erstinstallation bleibt separat. Keine Hardwareprüfung behauptet.
