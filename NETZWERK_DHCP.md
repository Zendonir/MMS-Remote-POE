# Netzwerk v0.7.1 – DHCP und feste Fallback-Adressen

Diese Revision basiert auf v0.7 Central. Geändert werden ausschließlich die beiden ESP32-Projekte und Dokumentation/Hosttests. PUMP-Controller, AVR-Bootloader, Recovery-Dateien, elektrische Anschlüsse, Pumpenprotokoll und lokale Update-Freigaben bleiben unverändert. Kein DHCP-Server auf dem Gateway-Ethernet.

## Verhalten

| Gerät | Bei DHCP | Ohne DHCP |
|---|---|---|
| Gateway WT32 (optional P4 ohne AP) | Router-Adresse, DHCP-Hostname pumpgateway | 192.168.77.10/24 |
| Panel WT32 / Waveshare P4 | Router-Adresse, DHCP-Hostname pumppanel | 192.168.77.11/24 |
| PC | DHCP | Manuell 192.168.77.100/24 |
| Gateway WLAN-AP | 192.168.4.1/24 | 192.168.4.1/24 |

- Nach physischem Ethernet-Link beginnt ein nicht blockierender DHCP-Wartezeitraum von 10 Sekunden. Keine gültige Adresse: feste Fallback-IP. Der AP wartet nicht auf DHCP.
- Fallback bleibt bis Neustart oder Ethernet-Linkverlust mit erneutem Linkaufbau aktiv; kein periodischer Adresswechsel während laufender Steuerkommunikation. Gültige DHCP-Leases werden normal erneuert. Bei Verlust einer DHCP-IP startet erneut die Wartezeit. Nur ein abgeschalteter DHCP-Server bedeutet nicht sofort, dass die noch gültige Lease verloren ist.
- Bei DHCP-Subnetzüberlappung mit 192.168.4.0/24 (reserviert für AP) wird ebenfalls Fallback versucht. Solche überlappenden LAN-Netze vermeiden. Statische Fallback-Adressen im isolierten Segment freihalten; keine automatische Adresskonfliktprüfung. Falls nur eines der Geräte eine DHCP-IP erhält oder unterschiedliche Subnetze zugewiesen werden, kann die Erkennung fehlschlagen: DHCP/Netz korrigieren, beide Links neu aufbauen. Kein Routing zwischen AP und Ethernet erforderlich.
- Bedienbox sendet UDP-Discovery (Port 42112) im Ethernet-Subnetz; Gateway antwortet. Danach frische Unicast-Heartbeats; Ablauf 1,8 s. Jeweils nur ein Gegenüber gepinnt, bis Ablauf. Antworten außerhalb des Subnetzes, falscher Rolle/CRC/Nonce/Port werden verworfen. TCP-Steuerung, Web-Proxy und Panel-Update verwenden die erkannte IP statt fest codierter Ziele. IP-/Subnetzwechsel oder Verlust der Gegenstelle setzt den Steuerkanal zurück. Bestehende AVR-Watchdogs, Neutralstellung und Wiederanlaufsperren bleiben aktiv.
- Die Discovery ist NICHT kryptografisch authentifiziert. Nur ein vertrauenswürdiges, isoliertes Ethernet/VLAN mit genau einem Gateway und einer Bedienbox verwenden. Keine Internetfreigabe. IP-/CRC-Checks und Web-Passwort ersetzen keine Authentifizierung der Steuerpakete. DHCP-Namen sind keine Zusage für .local/mDNS-Auflösung.

## Zugriff

WLAN wie bisher `PumpGateway-Setup` / `pumppanel`, `http://192.168.4.1`. Live-Diagnose zeigt Ethernet-Modus (DHCP wartet, DHCP, Fallback oder Fehler), tatsächliche LAN-IP und erkannte Panel-IP. Bei DHCP LAN-IP von der Diagnose oder aus dem Router übernehmen; PC im selben Netz. Ohne DHCP PC manuell auf `192.168.77.100`, Subnetzmaske `255.255.255.0`, Gateway/DNS leer; Browser `http://192.168.77.10`.

## Aktualisieren und prüfen

Beide ESP32 auf v0.7.1 aktualisieren (Gateway.ino, RemotePanel.ino, passendes WT32-/P4-Profil). Bei noch nicht installiertem v0.7 Bootloader/AVR weiterhin INSTALLATION.md beachten; kein erneutes AVR-Flashen allein wegen DHCP erforderlich. Der vollständige lokale Build ist nach wie vor Voraussetzung. Bei bereits installiertem und geprüftem v0.7 zentralem Firmwaremanager können die daraus erzeugten ESP32-PUP-Dateien einzeln im Update-Modus verwendet werden (zuerst Panel, dann Gateway; Lasten getrennt). Bei Verbindungsverlust per USB/UART wiederherstellen.

Prüfstand (Motor/Ventile/Steuersignale getrennt, Ausgänge gesperrt):
1. Isolierter Switch ohne DHCP: beide ESP32 starten; nach ~10 s je .10/.11, ETH und GW aktiv. PC statisch, Gateway-Webseite testen.
2. Switch mit DHCP im vertrauenswürdigen LAN: beide neue Adressen, Live-Diagnose und Steuerstatus sowie interner HTTP-Proxy prüfen. Panel-Web-OTA im lokalen Updatebetrieb prüfen.
3. Ethernet abziehen: Steuerlink aus, AVR-Timeout prüfen; erneut anstecken: DHCP erneut versuchen. Mit und ohne Server wiederholen; keine ungewollte Aktivierung.
4. DHCP-Lease-/IP-Wechsel, AP parallel, DHCP-Subnetzkonflikt, P4 und WT32 getrennt prüfen. Kein echter Netztest in der Erstellungsumgebung.

Hosttests mit simuliertem Ethernet-Treiber und UDP-Sockets: `g++ -std=c++11 -O2 -Wall -Wextra -Werror -Itests/net_mock tests/test_dhcp.cpp -o test_dhcp && ./test_dhcp` sowie entsprechend `test_discovery.cpp`. Zielcompiler fehlen weiterhin. Kein freigegebener Maschinenbetrieb.
