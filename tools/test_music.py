import music,threading,http.client,json
server=music.http.server.ThreadingHTTPServer(('127.0.0.1',0),music.Music)
threading.Thread(target=server.serve_forever,daemon=True).start()
def call(method,path,data='',status=200):
 c=http.client.HTTPConnection(*server.server_address,timeout=4)
 c.request(method,path,data.encode('utf8'))
 r=c.getresponse()
 assert r.status==status,r.status
 b=r.read()
 assert len(b)==int(r.getheader('Content-Length'))
 c.close()
 return b
base='/'+music.key+'/'
for q,want in [('雨后的校园',0),('骑行',1),('晚安',2),('难过',3),('咖啡',4),('通勤',5)]:
 matches=json.loads(call('POST',base+'F',q))
 assert len(matches)==1 and matches[0]['id']==want
 assert call('GET',base+str(want)+'.mp3')==(music.root/'catalog'/f'{want}.mp3').read_bytes()
assert len(json.loads(call('POST',base+'E','记忆刻录')))==6
assert json.loads(call('POST',base+'F','xyz'))==[]
call('GET','/0.mp3',status=404)
call('GET',base+'../songs.json',status=404)
temp_mp3=music.catalog_dir/'测试歌手 - 测试晴天.mp3'
payload=b'ID3-auto-scan-test-bytes'
try:
 temp_mp3.write_bytes(payload)
 e_title=json.loads(call('POST',base+'E','晴天'))
 assert len(e_title)==1 and e_title[0]['title']=='测试晴天' and e_title[0]['artist']=='测试歌手',e_title
 e_artist=json.loads(call('POST',base+'E','测试歌手'))
 assert len(e_artist)==1 and e_artist[0]['id']==e_title[0]['id'],e_artist
 f_pick=json.loads(call('POST',base+'F','我想听测试晴天'))
 assert len(f_pick)==1 and f_pick[0]['id']==e_title[0]['id'],f_pick
 assert call('GET',base+f"{e_title[0]['id']}.mp3")==payload
finally:
 if temp_mp3.exists():temp_mp3.unlink()
assert json.loads(call('POST',base+'E','测试晴天'))==[]
server.shutdown()
print('PASS: search, 6 recommendations, MP3 bytes, auto-scan, no-match and private routes')
