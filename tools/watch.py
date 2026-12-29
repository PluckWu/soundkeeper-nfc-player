import time,sys,re,pathlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent/'vendor'))
import serial
p=serial.Serial(port=None,baudrate=115200,timeout=.25)
p.dtr=False
p.rts=False
p.port='COM15'
p.open()
name='watch.log'
with p,open(name,'a',encoding='utf8') as log:
 p.write(b'info\n')
 end=time.time()+1800
 while time.time()<end:
  if Path('watch.cmd').exists():
   cmd=Path('watch.cmd').read_text(encoding='utf-8-sig').strip()
   Path('watch.cmd').unlink()
   if cmd=='exit':break
   p.write(cmd.encode()+b'\n')
  line=p.readline().decode('utf8','replace').strip()
  if not line:continue
  print(time.strftime('%H:%M:%S'),line,file=log,flush=True)
