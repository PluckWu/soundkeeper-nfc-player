import time,sys,re,pathlib
sys.path.insert(0,str(pathlib.Path(__file__).parent/'vendor'))
import serial
with serial.Serial('COM15',115200,timeout=.4) as p,open('cards.log','a',encoding='utf8') as log:
 p.write(b'info\n')
 uids=[]
 end=time.time()+480
 while time.time()<end and len(uids)<6:
  line=p.readline().decode('utf8','replace').strip()
  if not line:continue
  m=re.fullmatch('UID ([0-9A-F]{8}(?:[0-9A-F]{6}){0,2})',line)
  if m and m[1] not in uids:
   line='ABCDEF'[len(uids)]+' '+line
   uids.append(m[1])
  print(time.strftime('%H:%M:%S'),line,file=log,flush=True)
 print('UIDs',*uids)
