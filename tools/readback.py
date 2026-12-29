import sys,struct,hashlib,time
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent/'vendor'))
import esptool
def read(esp,start,n):
 esp.check_command('read flash',esp.ESP_READ_FLASH,struct.pack('<IIII',start,n,1024,1))
 b=bytearray()
 while len(b)<n:
  packet=esp.read()
  if len(packet)!=1024:raise RuntimeError(len(packet))
  b.extend(packet)
  esp.write(struct.pack('<I',len(b)))
 if esp.read()!=hashlib.md5(b).digest():raise RuntimeError('checksum')
 return b
folder=Path('flashcopy')
folder.mkdir(exist_ok=True)
for trial in range(6):
 e=None
 try:
  e=esptool.ESP32ROM('COM15',115200)
  e.connect()
  assert bytes(e.read_mac()).hex()=='209ba98b8684'
  e=e.run_stub()
  e.change_baud(460800 if trial<3 else 230400)
  e.flash_spi_attach(0)
  for i in range(32):
   file=folder/f'{i}.bin'
   if file.exists() and file.stat().st_size==131072:continue
   file.write_bytes(read(e,i*131072,131072))
   print('ok',i,flush=True)
  data=b''.join((folder/f'{i}.bin').read_bytes() for i in range(32))
  digest=e.flash_md5sum(0,len(data))
  if digest!=hashlib.md5(data).hexdigest():raise RuntimeError('full hash '+digest)
  Path('original-8684.bin').write_bytes(data)
  print('VERIFIED',len(data),hashlib.sha256(data).hexdigest(),flush=True)
  e.hard_reset()
  break
 except Exception as err:print(repr(err),flush=True)
 finally:
  if e:e._port.close()
 time.sleep(.4)
else:sys.exit(1)
