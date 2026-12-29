"""Private demo catalogue, no access to arbitrary files or external music services."""
import http.server, json, re, socket, shutil, sys, ipaddress, threading
from pathlib import Path
root=Path(__file__).resolve().parents[1]
catalog_dir=root/'catalog'
key=re.search(r'MUSIC_KEY "(\w+)"',(root/'SoundKeeper'/'keys.h').read_text()).group(1)
_catalog_lock=threading.Lock()
_auto_ids={}
_MAX_FILE_BYTES=16_000_000
_MAX_ID=999
def _parse_auto_meta(stem):
 if ' - ' in stem:
  artist,title=(p.strip() for p in stem.split(' - ',1))
  if not artist or not title:
   artist,title='本地曲库',stem.strip()
 else:
  artist,title='本地曲库',stem.strip()
 tokens=[t for t in re.split(r'[\s\-_·—()（）【】\[\]]+',stem) if t]
 tags=' '.join([stem.strip(),*tokens])
 return title[:48],artist[:24],tags
def load_catalog():
 with _catalog_lock:
  raw=json.loads((catalog_dir/'songs.json').read_text('utf8'))
  entries=[]
  used_files=set()
  used_ids=set()
  max_json_id=-1
  for s in raw:
   sid=int(s['id'])
   fname=s.get('file') or f"{sid}.mp3"
   fpath=catalog_dir/fname
   entries.append({
    'id':sid,
    'title':s['title'],
    'artist':s['artist'],
    'tags':s.get('tags',''),
    'file':fpath,
   })
   used_files.add(fname.casefold())
   used_ids.add(sid)
   if sid>max_json_id:max_json_id=sid
  live_auto=set()
  candidates=[]
  for p in sorted(catalog_dir.iterdir(),key=lambda x:x.name.casefold()):
   if not p.is_file() or p.name.startswith('.'):continue
   if p.suffix.casefold()!='.mp3':continue
   if p.name.casefold() in used_files:continue
   size=p.stat().st_size
   if size<=0 or size>_MAX_FILE_BYTES:continue
   candidates.append(p)
   live_auto.add(p.name)
  for stale in [name for name in _auto_ids if name not in live_auto]:
   del _auto_ids[stale]
  for name,aid in list(_auto_ids.items()):
   if aid in used_ids or aid<=max_json_id or aid>_MAX_ID:
    del _auto_ids[name]
   else:
    used_ids.add(aid)
  next_id=max_json_id+1
  for p in candidates:
   if p.name in _auto_ids:
    sid=_auto_ids[p.name]
   else:
    while next_id in used_ids and next_id<=_MAX_ID:
     next_id+=1
    if next_id>_MAX_ID:break
    sid=next_id
    next_id+=1
    _auto_ids[p.name]=sid
    used_ids.add(sid)
   title,artist,tags=_parse_auto_meta(p.stem)
   entries.append({
    'id':sid,
    'title':title,
    'artist':artist,
    'tags':tags,
    'file':p,
   })
  return entries
songs=load_catalog()
def song_path(song_id):
 for s in load_catalog():
  if s['id']==song_id and s['file'].is_file():
   return s['file']
 return None
def lookup(term,magic):
 term=term.strip().casefold()
 if not 1<=len(term)<=200:return []
 def score(s):
  if not s['file'].is_file():return 0
  title=s['title'].casefold()
  artist=s['artist'].casefold()
  points=100 if title in term or term in title else 0
  if term in artist or (artist and artist!='本地曲库' and artist in term):points+=10
  for tag in s['tags'].casefold().split():
   if tag in term or term in tag:points+=len(tag)**2
  return points
 ranked=sorted((s for s in load_catalog() if score(s)),key=score,reverse=True)
 out=[{k:s[k] for k in ('id','title','artist')} for s in ranked[:1 if magic else 8]]
 while len(out)>1 and len(json.dumps(out,ensure_ascii=False).encode('utf8'))>2200:
  out.pop()
 return out
class Music(http.server.BaseHTTPRequestHandler):
 def log_message(self,*args):pass
 def reply(self,n,kind):
  self.send_response(200)
  self.send_header('Content-Length',str(n))
  self.send_header('Content-Type',kind)
  self.send_header('Cache-Control','no-store')
  self.end_headers()
 def do_POST(self):
  if self.path not in ('/'+key+'/E','/'+key+'/F'):return self.send_error(404)
  try:
   n=int(self.headers.get('Content-Length',0))
   if n<=0 or n>800:raise ValueError()
   term=self.rfile.read(n).decode('utf8')
  except ValueError:return self.send_error(400)
  body=json.dumps(lookup(term,self.path.endswith('/F')),ensure_ascii=False).encode()
  self.reply(len(body),'application/json; charset=utf-8')
  self.wfile.write(body)
 def do_GET(self):
  m=re.fullmatch('/'+key+r'/([0-9]{1,3})\.mp3',self.path)
  if not m:return self.send_error(404)
  file=song_path(int(m[1]))
  if not file:return self.send_error(404)
  self.reply(file.stat().st_size,'audio/mpeg')
  try:
   with file.open('rb') as f:shutil.copyfileobj(f,self.wfile)
  except ConnectionError:pass
def local_ips():
 addrs=[a for a in socket.gethostbyname_ex(socket.gethostname())[2] if ipaddress.ip_address(a).is_private]
 good=[a for a in addrs if not a.startswith(('198.18.','172.28.'))]
 return good or addrs or ['127.0.0.1']
if __name__=='__main__':
 ips=local_ips()
 bind_ip=sys.argv[1] if len(sys.argv)>1 else '0.0.0.0'
 if bind_ip!='0.0.0.0' and not ipaddress.ip_address(bind_ip).is_private:raise SystemExit('Choose a private IPv4 address')
 with http.server.ThreadingHTTPServer((bind_ip,8765),Music) as server:
  shown=', '.join(ips) if bind_ip=='0.0.0.0' else bind_ip
  count=len([s for s in load_catalog() if s['file'].is_file()])
  print(f'SoundKeeper  |  PC IP  {shown}  |  port 8765  |  {count} songs',flush=True)
  server.serve_forever()
