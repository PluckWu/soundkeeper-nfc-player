"""Run the normal music endpoint and the USB-backed phone page on a private IP."""
import hmac,ipaddress,json,re,socket,sys,threading,time
from music import Music,root,http
from linkbox import Link
password=re.search('BOX_PASS "(\\w+)"',(root/'SoundKeeper/keys.h').read_text()).group(1)
class Companion(Music):
 def do_GET(self):
  if self.path not in ('/','/box'):return super().do_GET()
  body=(root/'web/companion.html').read_bytes()
  self.reply(len(body),'text/html; charset=utf-8')
  self.wfile.write(body)
 def do_POST(self):
  if self.path!='/phone':return super().do_POST()
  if not hmac.compare_digest(self.headers.get('X-SoundKeeper','').encode(),password.encode()):return self.send_error(403)
  q={}
  try:
   n=int(self.headers.get('Content-Length',0))
   if n<2 or n>1600:raise ValueError('请求无效')
   q=json.loads(self.rfile.read(n))
   if not isinstance(q,dict):raise ValueError('请求无效')
   answer=self.server.link.rpc(q)
  except (RuntimeError,ValueError,OSError) as err:answer={'error':str(err)}
  except Exception:answer={'error':'请检查输入和设备连接'}
  if q.get('op')!='beat' or answer.get('prompt') or 'error' in answer:
   with self.server.link.lock:
    print(time.strftime('%H:%M:%S'),'PHONE',q.get('op','?'),json.dumps(answer,ensure_ascii=False),file=self.server.link.log,flush=True)
  data=json.dumps(answer,ensure_ascii=False).encode()
  self.reply(len(data),'application/json; charset=utf-8')
  self.wfile.write(data)
if __name__=='__main__':
 addrs=[a for a in socket.gethostbyname_ex(socket.gethostname())[2] if ipaddress.ip_address(a).is_private]
 good=[a for a in addrs if not a.startswith(('198.18.','172.28.'))]
 ip=sys.argv[1] if len(sys.argv)>1 else (good or addrs)[0]
 if not ipaddress.ip_address(ip).is_private:raise SystemExit('Choose a private IPv4 address')
 with http.server.ThreadingHTTPServer((ip,8765),Companion) as server:
  server.link=Link()
  print(server.link.send('status'),flush=True)
  print('SoundKeeper  |  http://'+ip+':8765/',flush=True)
  threading.Thread(target=server.serve_forever,daemon=True).start()
  try:server.link.monitor()
  finally:server.link.port.close()
