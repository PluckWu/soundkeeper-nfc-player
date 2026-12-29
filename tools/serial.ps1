param([int]$Seconds = 5,[string]$Command='info',[string]$Log='serial.log',[switch]$Reset)
$ErrorActionPreference='Stop'
$p=[IO.Ports.SerialPort]::new('COM15',115200)
$p.Encoding=[Text.Encoding]::UTF8
$p.ReadTimeout=250
try {
 $p.Open()
 if($Reset){$p.RtsEnable=$true;Start-Sleep -Milliseconds 120;$p.RtsEnable=$false}
 Start-Sleep -Milliseconds 350
 if($Command){$p.WriteLine($Command)}
 $end=(Get-Date).AddSeconds($Seconds)
 while((Get-Date) -lt $end){
  try {$s=$p.ReadLine().Trim(); $s; Add-Content -LiteralPath $Log -Value ("{0:HH:mm:ss.fff} {1}" -f (Get-Date),$s)}
  catch [TimeoutException] {}
 }
} finally {$p.Dispose()}
