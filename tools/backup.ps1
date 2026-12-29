$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot\.."
$tool="$env:LOCALAPPDATA\Arduino15\packages\esp32\tools\esptool_py\4.5.1\esptool.exe"
if(!(Test-Path flashcopy)){New-Item -ItemType Directory flashcopy | Out-Null}
$bytes=[Collections.Generic.List[byte]]::new()
for($i=0;$i -lt 32;$i++){
 $offset=$i*131072
 $part="flashcopy\$i.bin"
 if(!(Test-Path $part) -or (Get-Item $part).Length -ne 131072){
  foreach($baud in 460800,230400,230400,115200){
   $out=& $tool --port COM15 --baud $baud read_flash $offset 131072 "$part.partial"
   if(!$LASTEXITCODE -and ($out -join ' ') -match '20:9b:a9:8b:86:84' -and (Get-Item "$part.partial").Length -eq 131072){
    Move-Item -LiteralPath "$part.partial" -Destination $part
    break
   }
   Add-Content backup-parts.log "retry $i $baud $($out[-1])"
  }
 }
 $bytes.AddRange([IO.File]::ReadAllBytes("$PWD\$part"))
 Add-Content backup-parts.log "OK $i"
}
if($bytes.Count -ne 4194304){throw 'short backup'}
[IO.File]::WriteAllBytes("$PWD\original-8684.bin",$bytes.ToArray())
Get-FileHash original-8684.bin
