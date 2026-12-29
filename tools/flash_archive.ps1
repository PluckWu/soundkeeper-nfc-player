param([Parameter(Mandatory=$true)][string]$Dir,[int]$Baud=460800)
$ErrorActionPreference="Stop"
$root=Split-Path -Parent $PSScriptRoot
Set-Location $root
$tool="$env:LOCALAPPDATA\Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe"
if ((Get-Item "original-8684.bin").Length -ne 4194304){throw 'Backup absent'}
$chip=& $tool --port COM15 read-mac
if ($LASTEXITCODE -or ($chip -join ' ') -notmatch '20:9b:a9:8b:86:84'){throw 'Wrong board or COM15 busy'}
$base=Join-Path $Dir "SoundKeeper.ino"
$bootApp=Join-Path $Dir "boot_app0.bin"
& $tool --chip esp32 --port COM15 --baud $Baud write-flash 0x1000 "$base.bootloader.bin" 0x8000 "$base.partitions.bin" 0xe000 $bootApp 0x10000 "$base.bin"
if ($LASTEXITCODE){throw 'Flash failed'}
& "$PSScriptRoot\serial.ps1" -Seconds 6 -Reset
