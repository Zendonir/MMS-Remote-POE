# Build only; no upload or fuse writes. Requires Arduino CLI, core ESP32 3.3.12,
# Arduino AVR Boards, Adafruit SH110X/GFX/BusIO, Python 3.
param([string]$Cli = 'arduino-cli', [string]$AvrBin = '', [string]$Python = 'python', [switch]$SkipP4)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
& $Python tools/sync_shared.py
if($LASTEXITCODE -ne 0){throw "Shared header sync failed"}

if (!$AvrBin) {
  $root=Join-Path $env:LOCALAPPDATA 'Arduino15\packages\arduino\tools\avr-gcc'
  $v=Get-ChildItem $root -Directory | Sort-Object Name -Descending | Select-Object -First 1
  if (!$v) { throw 'Arduino AVR toolchain missing: install Arduino AVR Boards.' }
  $AvrBin=Join-Path $v.FullName 'bin'
}
$out=Join-Path $PSScriptRoot 'Build'; New-Item -ItemType Directory -Force $out | Out-Null
Get-ChildItem $out -Filter '*.pup' -File | Remove-Item
function Check { if ($LASTEXITCODE -ne 0) {throw 'Build failed; no installation.'} }
& (Join-Path $AvrBin 'avr-gcc.exe') -mmcu=atmega328p -DF_CPU=16000000UL -Os -std=gnu99 -Wall -Wextra -ffunction-sections -fdata-sections '-Wl,--gc-sections,--section-start=.text=0x7000' 'Bootloader/boot.c' -o "$out/boot.elf"; Check
& (Join-Path $AvrBin 'avr-size.exe') "$out/boot.elf"; Check
& (Join-Path $AvrBin 'avr-objcopy.exe') -O ihex -R .eeprom "$out/boot.elf" "$out/boot.hex"; Check
function Build($fqbn,$folder,$label) {
  if(Test-Path "$out/$label"){Remove-Item "$out/$label" -Recurse -Force}
  & $Cli compile --fqbn $fqbn --output-dir "$out/$label" "$folder"; Check
}
$wt='esp32:esp32:wt32-eth01:PartitionScheme=min_spiffs'
$p4='esp32:esp32:waveshare_p4_poe_eth:PartitionScheme=default_8MB'
Build 'arduino:avr:uno' 'PumpController' 'PumpController'
Build $wt 'Gateway' 'Gateway_WT32'
Build $wt 'RemotePanel' 'RemotePanel_WT32'
if (!$SkipP4) { Build $p4 'RemotePanel' 'RemotePanel_P4' }
& $Python tools/pack.py isp "$out/PumpController/PumpController.ino.hex" "$out/boot.hex" Recovery/PumpBoard_EEPROM_Backup.hex "$out/ISP"; Check
& $Python tools/pack.py bundle pump "$out/PumpController/PumpController.ino.hex" "$out/PumpController.pup"; Check
& $Python tools/pack.py bundle gateway "$out/Gateway_WT32/Gateway.ino.bin" "$out/Gateway_WT32.pup"; Check
& $Python tools/pack.py bundle panel "$out/RemotePanel_WT32/RemotePanel.ino.bin" "$out/RemotePanel_WT32.pup"; Check
if (!$SkipP4) { & $Python tools/pack.py bundle panel "$out/RemotePanel_P4/RemotePanel.ino.bin" "$out/RemotePanel_P4.pup"; Check }
$pups=Get-ChildItem $out -Filter '*.pup' -File | ForEach-Object {$_.FullName}
& $Python tools/verify_pup.py @pups | Set-Content -Encoding UTF8 "$out/manifest.json"; Check
Write-Host 'Build fertig. Vor Installation Build-Ergebnis und ISP-Dateien pruefen lassen. Keine Hardware programmiert.'
