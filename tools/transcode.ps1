param([Parameter(Mandatory=$true)][string]$Path)
$ErrorActionPreference='Stop'
$item=Get-Item -LiteralPath $Path
$dest=Join-Path $item.DirectoryName ($item.BaseName+'-SoundKeeper.mp3')
& ffmpeg -hide_banner -loglevel error -n -i $item.FullName -vn -ar 44100 -ac 2 -b:a 128k -write_xing 0 $dest
if($LASTEXITCODE){throw 'Conversion failed'}
Write-Output $dest
