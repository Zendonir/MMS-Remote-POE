#pragma once
#include <stdint.h>
namespace ota {
enum Reply:uint8_t { LEGACY_REJECT=0, OK=1, AUTH=2, HEADER=3, BUSY=4, NO_SPACE=5, BEGIN=6, CHIP=7, TRANSFER=8, CRC=9, COMMIT=10 };
inline const char* message(uint8_t r){switch(r){case OK:return "OK";case AUTH:return "Gateway-IP / Update-Schluessel abgelehnt";case HEADER:return "PUP-Kopf / Ziel ungueltig";case BUSY:return "Anderer Upload aktiv";case NO_SPACE:return "OTA-Partition fehlt oder zu klein";case BEGIN:return "OTA-Start fehlgeschlagen";case CHIP:return "ESP-Chip passt nicht zur Firmware";case TRANSFER:return "Uebertragung / Flash-Schreibfehler";case CRC:return "Panel CRC32 falsch";case COMMIT:return "OTA-Abschluss fehlgeschlagen";case LEGACY_REJECT:return "Altes Panel: Update abgelehnt (kein Detailcode)";default:return "Unbekannter Panel-Fehlercode";}}
}
