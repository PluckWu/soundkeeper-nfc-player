"""USB control transport for the PC catalogue while classic Bluetooth owns ESP32 RAM."""
import hashlib,sys,zlib,time,threading,re,json
from pathlib import Path
from music import root,songs,lookup,song_path
sys.path.insert(0,str(root/'tools/vendor'))
import serial
def song_data(i):
 p=song_path(i)
 if not p:raise FileNotFoundError(f'Missing song {i}')
 return p.read_bytes()
def tag(data):return hashlib.sha256(data).hexdigest()[:16]
class Link:
 def __init__(self):
  self.lock=threading.Lock()
  self.owner=''
  self.beat=0
  self.results={}
  self.port=serial.Serial(None,115200,timeout=.3,write_timeout=2)
  self.port.dtr=False
  self.port.rts=False
  self.port.port='COM15'
  self.port.open()
  self.log=open(root/'bridge.log','a',encoding='utf8')
 def rx(self,deadline=5):
  end=time.monotonic()+deadline
  while time.monotonic()<end:
   line=self.port.readline().decode('utf8','replace').strip()
   if line.startswith('@'):return line[1:]
   if line:print(time.strftime('%H:%M:%S'),line,file=self.log,flush=True)
  raise RuntimeError('音乐盒没有响应')
 def send(self,cmd):
  self.port.write(('@'+cmd+'\n').encode())
  return self.rx()
 def populate(self):
  with self.lock:
   for i in [0,1,2,3,4,5]:
    b=song_data(i)
    r=self.send(f'put {tag(b)} {len(b)}')
    if r=='EXISTS':
     print(i,'cached',flush=True);continue
    if r!='SEND':raise RuntimeError(r)
    for offset in range(0,len(b),1024):
     block=b[offset:offset+1024]
     for trial in range(4):
      r=self.send(f'block {offset} {len(block)} {zlib.crc32(block):x}')
      if r!='DATA':raise RuntimeError(r)
      self.port.write(block)
      r=self.rx()
      if r=='OK':break
      if r!='RETRY':raise RuntimeError(r)
     else:raise RuntimeError('UART checksum')
     if offset%65536==0:print(i,offset,len(b),flush=True)
    print(i,'done',flush=True)
 def rpc(self,q):
  with self.lock:
   sid=q.get('sid','')
   if not re.fullmatch('[a-f0-9]{24}',sid):raise ValueError('会话无效')
   op=q.get('op')
   if op=='claim':
    if self.owner!=sid and self.owner:self.send('release')
    self.owner=sid
    self.beat=time.monotonic()
   if sid!=self.owner or time.monotonic()-self.beat>=6:raise ValueError('请点手机接管')
   self.beat=time.monotonic()
   if op=='release':
    self.owner='';self.send('release');return {}
   reply=self.send('claim' if op=='claim' else 'beat')
   if not reply.startswith('{'):raise ValueError(reply)
   state=json.loads(reply)
   if not state['mine']:raise ValueError('请点手机接管')
   if op in ('claim','beat'):return state
   event=state['id']
   if event!=q.get('id') or state['boot']!=q.get('boot') or not state['prompt']:raise ValueError('本轮已结束')
   if op in ('ack','cancel'):
    if self.send(f'{op} {event}')!='OK':raise ValueError('已过期，请重新刷入')
    return {}
   if not state['ack']:raise ValueError('请重新刷入')
   if op=='find':
    term=q.get('q','').strip()
    if not 1<=len(term)<=200:raise ValueError('请输入 1 到 200 个字')
    magic=state['prompt']=='F'
    matches=lookup(term,magic)
    if not matches:raise ValueError('没有匹配的歌曲，换个词试试')
    self.results={(sid,state['boot'],event):matches}
    if not magic:return {'results':matches}
    song=matches[0]
   elif op=='play' and state['prompt']=='E':
    matches=self.results.get((sid,state['boot'],event),[])
    song=next((s for s in matches if s['id']==q.get('song')),None)
    if not song:raise ValueError('请重新搜索')
   else:raise ValueError('无效操作')
   name=song['title']+' · '+song['artist']
   r=self.send(f'play {event} {tag(song_data(song["id"]))} {name}')
   if r!='OK':raise ValueError('请检查曲库缓存与设备状态')
   self.results.clear()
   return {'played':name}
 def monitor(self):
  while True:
   with self.lock:
    file=root/'watch.cmd'
    if file.is_file():
     cmd=file.read_text('utf-8-sig').strip();file.unlink()
     if cmd=='exit':return
     self.port.write((cmd+'\n').encode())
    if self.port.in_waiting:
     line=self.port.readline().decode('utf8','replace').strip()
     if line:print(time.strftime('%H:%M:%S'),line,file=self.log,flush=True)
   time.sleep(.04)
if __name__=='__main__':
 link=Link()
 try:
  print(link.send('status'),flush=True)
  if '--learn' in sys.argv:link.port.write(b'learn\n')
  if '--sync' in sys.argv:link.populate()
 finally:link.port.close()

