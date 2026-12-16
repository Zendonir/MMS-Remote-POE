# Generates one PUP application update. Does not program any hardware.
param([Parameter(Mandatory=$true)][ValidateSet('Pump','Gateway','PanelWT32','PanelP4','PanelP4V3')][string]$Target,[string]$Cli='arduino-cli',[string]$Python='python')
$ErrorActionPreference='Stop'; Set-Location $PSScriptRoot
& $Python tools/sync_shared.py
if($LASTEXITCODE -ne 0){throw "Shared header sync failed"}

switch ($Target) {
 'Pump' {$fqbn='arduino:avr:uno';$folder='PumpController';$label='PumpController';$role='pump';$ext='hex'}
 'Gateway' {$fqbn='esp32:esp32:wt32-eth01:PartitionScheme=min_spiffs';$folder='Gateway';$label='Gateway_WT32';$role='gateway';$ext='bin'}
 'PanelWT32' {$fqbn='esp32:esp32:wt32-eth01:PartitionScheme=min_spiffs';$folder='RemotePanel';$label='RemotePanel_WT32';$role='panel';$ext='bin'}
 'PanelP4' {$fqbn='esp32:esp32:waveshare_p4_poe_eth:ChipVariant=prev3,CDCOnBoot=default,PartitionScheme=default_8MB';$folder='RemotePanel';$label='RemotePanel_P4';$role='panel';$ext='bin'}
 'PanelP4V3' {$fqbn='esp32:esp32:waveshare_p4_poe_eth:ChipVariant=postv3,CDCOnBoot=default,PartitionScheme=default_8MB';$folder='RemotePanel';$label='RemotePanel_P4_V3';$role='panel';$ext='bin'}
}
$out=Join-Path $PSScriptRoot 'Build'; New-Item -ItemType Directory -Force $out | Out-Null
$pup=Join-Path $out "$label.pup"; if(Test-Path $pup){Remove-Item $pup}
if(Test-Path "$out/$label"){Remove-Item "$out/$label" -Recurse -Force}
& $Cli compile --fqbn $fqbn --output-dir "$out/$label" $folder
if($LASTEXITCODE -ne 0){throw 'Kompilierung fehlgeschlagen; kein neues PUP erzeugt.'}
& $Python tools/pack.py bundle $role "$out/$label/$folder.ino.$ext" $pup
if($LASTEXITCODE -ne 0){throw 'PUP-Erstellung fehlgeschlagen.'}
& $Python tools/verify_pup.py $pup
if($LASTEXITCODE -ne 0){Remove-Item $pup;throw "PUP verification failed"}
Write-Host "Fertig: $pup"
