# MMS Remote POE

Central firmware repository for PumpController (ATmega328P), Gateway WT32-ETH01, RemotePanel WT32 and Waveshare ESP32-P4 PoE.

## Status

Migration pending: original PUMPBoard_Firmware_v0.9_Quellprojekt.zip or v0.10 source archive required. No substitute firmware or unverified flash images are published.

## Web installer

Enable GitHub Pages in Settings > Pages > Deploy from a branch > main > /docs. The installer only offers targets with published manifests under docs/firmware/<target>/manifest.json. ESP32 targets use USB Web Serial (Chrome/Edge); AVR requires a compatible ISP/bootloader workflow.

## Build and compatibility

GitHub Actions build setup requires original source, board profiles and dependencies. Preserve existing .pup protocol and bootloader. Verify P4 Ethernet PHY, OLED I2C, encoder GPIOs and board revision. Disconnect actuator power during commissioning.
