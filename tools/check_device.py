"""Loopback HTTP and real UART / SD smoke test, with simulated card events."""
import http.client,threading,time,json
from companion import Companion,password,http
from linkbox import Link
def test():
 with http.server.ThreadingHTTPServer(('127.0.0.1',0),Companion) as s:
  link=s.link=Link()
  threading.Thread(target=s.serve_forever,daemon=True).start()
  def emit(c):
   with link.lock:link.port.write((c+'\n').encode())
   time.sleep(.35)
  def phone(op,**kwargs):
   c=http.client.HTTPConnection(*s.server_address,timeout=8)
   body=json.dumps(dict(sid='b'*24,op=op,**kwargs)).encode()
   c.request('POST','/phone',body,{'X-SoundKeeper':password})
   r=c.getresponse()
   o=json.loads(r.read())
   c.close()
   print(op,o,flush=True)
   if 'error' in o:raise RuntimeError(o['error'])
   return o
  def choose(kind,q):
   emit('test '+kind)
   state=phone('beat')
   assert state['prompt']==kind
   ids={k:state[k] for k in ['boot','id']}
   phone('ack',**ids)
   answer=phone('find',q=q,**ids)
   if kind=='E':
    assert answer['results']
    answer=phone('play',song=answer['results'][0]['id'],**ids)
   time.sleep(1.4)
   state=phone('beat')
   assert state['title']==answer['played'] and state['state']=='PLAYING'
  try:
   state=json.loads(link.send('status'))
   print('initial',state,flush=True)
   emit('stop')
   emit('test D')
   time.sleep(1.5)
   emit('test E')
   state=phone('claim')
   assert not state['prompt'] and state['title']=='蓝牙音箱'
   choose('E','沿海')
   choose('F','雨后的校园')
   phone('release')
   print('PASS: phone API -> USB -> ESP32, D to E to F, cached playback states')
  finally:
   emit('stop')
   link.port.close()
   s.shutdown()
if __name__=='__main__':test()
