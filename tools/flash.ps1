param([ValidateSet("probe","SoundKeeper","seed")] [string]$Name="SoundKeeper",[int]$Baud=460800)
$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot\.."
$tool="$env:LOCALAPPDATA\Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe"
if ((Get-Item original-8684.bin).Length -ne 4194304){throw 'Backup absent'}
$chip=& $tool --port COM15 read-mac
if ($LASTEXITCODE -or ($chip -join ' ') -notmatch '20:9b:a9:8b:86:84'){throw 'Wrong board'}
$base="build-$Name\$Name.ino"
& $tool --chip esp32 --port COM15 --baud $Baud write-flash 0x1000 "$base.bootloader.bin" 0x8000 "$base.partitions.bin" 0xe000 "build-$Name\boot_app0.bin" 0x10000 "$base.bin" > "flash-$Name.log"
if ($LASTEXITCODE){throw 'Flash failed'}
Get-Content "flash-$Name.log" | Select-String 'verified|resetting'
if($Name -eq "seed"){ & "$PSScriptRoot\serial.ps1" -Seconds 12 -Command "" }else{ & "$PSScriptRoot\serial.ps1" -Seconds 6 -Reset }

