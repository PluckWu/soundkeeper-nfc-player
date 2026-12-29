"""Build a one-time SD provisioning image only from observed cards and approved files."""
import json,sys,pathlib,re
root=pathlib.Path(__file__).resolve().parents[1]
dst=root/'seed'
dst.mkdir(exist_ok=True)
uids=sys.argv[1:7]
assert len(uids)==6 and len(set(u for u in uids if u!='-'))==len([u for u in uids if u!='-']) and all(re.fullmatch('[0-9A-F]{8}(?:[0-9A-F]{6}){0,2}',uid) for uid in uids if uid!='-')
paths=sys.argv[7:]
assert len(paths)==3
data={'version':2,'records':{}}
with (dst/'data.h').open('w',encoding='utf8') as fp:
 for i,uid in enumerate(uids):
  item={'slot':'ABCDEF'[i],'type':(['local']*3+['bluetooth','search','inspiration'])[i]}
  if i<3:
   path=paths[i]
   if path=='-':
    path='/music/'+['Campus','Coast','Stars'][i]+'.mp3'
    b=(root/'catalog'/f'{i}.mp3').read_bytes()
    fp.write(f'const uint8_t song{i}[] PROGMEM={{\n')
    for p in range(0,len(b),32):fp.write(','.join(map(str,b[p:p+32]))+',\n')
    fp.write('};\n')
   item['path']=path
  if uid=='-':data.setdefault('unpaired',{})[item['slot']]=item.get('path','')
  else:data['records'][uid]=item
 cfg=json.dumps(data,ensure_ascii=False,indent=2)
 (root/'first-bindings.json').write_text(cfg,'utf8')
 fp.write('const char configText[] PROGMEM=R"CFG('+cfg+')CFG";\n')
 fp.write('bool provision(){\n')
 for i,path in enumerate(paths):
  target=data['records'][uids[i]]['path'] if uids[i]!='-' else data['unpaired']['ABC'[i]]
  val=json.dumps(target,ensure_ascii=False)
  if path=='-':fp.write(f' if(!put({val},song{i},sizeof(song{i}))) return false;\n')
  else:fp.write(f' if(!SD.exists({val}))return false;\n')
 fp.write(' return put("/mappings.json",(const uint8_t*)configText,sizeof(configText)-1);\n}\n')
print(cfg)

