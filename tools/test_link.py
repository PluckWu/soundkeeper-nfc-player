from linkbox import Link,json,threading,tag,song_data
from companion import Companion,http,password
class TestLink(Link):
 def __init__(self):
  self.owner='';self.beat=0;self.lock=threading.Lock()
  self.results={};self.calls=[]
  self.device=dict(mine=True,boot=31,id=42,prompt='',ack=False,title='',state='READY')
 def send(self,cmd):
  self.calls.append(cmd)
  if cmd in ['claim','beat']:return json.dumps(self.device)
  if cmd=='release' or cmd.startswith('cancel '):self.device.update(prompt='',ack=False)
  if cmd.startswith('ack '):self.device.update(ack=True)
  if cmd.startswith('play '):
   self.device.update(prompt='',ack=False,title=cmd.split(' ',3)[3],state='PLAYING')
  return 'OK'
def test():
 link=TestLink()
 def rpc(op,**kv):return link.rpc(dict(sid='a'*24,op=op,id=42,boot=31,**kv))
 assert not rpc('claim')['prompt']
 try:rpc('find',q='雨后的校园');raise AssertionError()
 except ValueError:pass
 link.device['prompt']='E'
 rpc('ack')
 matches=rpc('find',q='记忆刻录')['results']
 assert len(matches)==6
 try:rpc('play',song=32);raise AssertionError()
 except ValueError:pass
 assert rpc('play',song=1)['played'].startswith('沿海骑行')
 assert link.calls[-1].startswith('play 42 '+tag(song_data(1)))
 link.device['prompt']='F'
 rpc('ack')
 assert rpc('find',q='雨后的校园')['played'].startswith('雨后的校园')
 try:rpc('find',q='雨后的校园');raise AssertionError()
 except ValueError:pass
 assert len([c for c in link.calls if c.startswith('play ')])==2
 print('PASS simulated serial sessions: claim, missing event, search, invalid selection, playback, inspiration, stale requests')
if __name__=='__main__':test()
