# Build just application PUPs. No bootloader, no ISP, no hardware programming.
param([ValidateSet('WT32','P4','Both')][string]$Panel='WT32',[string]$Cli='arduino-cli',[string]$Python='python')
$ErrorActionPreference='Stop'; Set-Location $PSScriptRoot
$targets=@('Gateway','Pump')
if($Panel -eq 'WT32' -or $Panel -eq 'Both'){$targets+= 'PanelWT32'}
if($Panel -eq 'P4' -or $Panel -eq 'Both'){$targets+= 'PanelP4'}
$names=@{Gateway='Gateway_WT32.pup';Pump='PumpController.pup';PanelWT32='RemotePanel_WT32.pup';PanelP4='RemotePanel_P4.pup'}
# Remove old selected files before building; a failed build cannot leave an older selected PUP looking new.
if(Test-Path Build){foreach($t in $targets){$p=Join-Path Build $names[$t];if(Test-Path $p){Remove-Item $p}};if(Test-Path Build/manifest.json){Remove-Item Build/manifest.json}}
foreach($t in $targets){& "$PSScriptRoot/build_update.ps1" -Target $t -Cli $Cli -Python $Python}
$pups=@($targets | ForEach-Object {Join-Path (Join-Path $PSScriptRoot 'Build') $names[$_]})
& $Python tools/verify_pup.py @pups | Set-Content -Encoding UTF8 Build/manifest.json
if($LASTEXITCODE -ne 0){throw 'PUP-Verifikation fehlgeschlagen.'}
Write-Host 'Anwendungs-PUPs erstellt und geprüft. Reihenfolge: Gateway, Pump, Panel.'
