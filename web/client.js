const $=id=>document.getElementById(id), put=(id,value)=>$(id).textContent=value
const sid=Array.from(crypto.getRandomValues(new Uint32Array(4))).join('-')
const esc=v=>String(v).replace(/[&<>"']/g,c=>'&#'+c.charCodeAt(0)+';')
let pass=sessionStorage.box||'',s={},lib={},online=false,busy=false,edit,folder,shown='',sending=false,beat=0,owned=false
const names=['','','','蓝牙音箱','联网搜歌','灵感唱片']
async function api(op,args={},keepalive=false){
 const controller=new AbortController(),t=setTimeout(()=>controller.abort(),4500)
 try{
  const r=await fetch('/api',{method:'POST',headers:{'X-SoundKeeper':pass},body:new URLSearchParams({op,sid,...args}),keepalive,signal:controller.signal})
  if(r.status===403){pass='';sessionStorage.removeItem('box');login()}
  if(!r.ok)throw Error(await r.text())
  return await r.json()
 }finally{clearTimeout(t)}
}
function login(){if(!$('login').open)$('login').showModal()}
$('login').oncancel=e=>e.preventDefault()
$('auth').onsubmit=async e=>{
 e.preventDefault();pass=$('passcode').value
 try{await api('state');sessionStorage.box=pass;$('login').close();await refresh()}
 catch(err){put('loginErr',err.message)}
}
function render(){
 $('disks').innerHTML=lib.discs.map(({path,uid},i)=>{
  const c=LABEL_COLORS[i],f=lib.files.find(x=>x.path===path)
  return '<article class="warm-card disc-card"><div class="visual"><div class="vinyl-sleeve" style="background:'+c.sleeve+';color:'+c.ink+'">'+('ABCDEF'[i])+'<small>NO. 0'+(i+1)+'</small></div><div class="vinyl-disc"><div class="vinyl-label" style="background:'+c.hex+'"><div class="vinyl-spindle"></div></div></div></div><div class="meta"><h3>'+esc(names[i]||path.split('/').pop())+'</h3><code>'+esc(uid||'待录入')+'</code>'+(!uid?'<button onclick="pairCard('+i+')">录入唱片</button>':'')+(i<3?'<div><button onclick="bind('+i+')">改绑曲目</button> '+(f?'':'文件缺失')+'</div>':'')+'</div></article>'
 }).join('')
 $('files').innerHTML=lib.files.map(({path,size},i)=>{
  const refs=lib.discs.map((d,k)=>d.path===path?'ABC'[k]:'').join(' ')
  return '<div class="row file"><div class="meta"><h3>'+esc(path.split('/').pop())+'</h3><p>'+(size/1048576).toFixed(2)+' MB · '+(refs.trim()?'唱片 '+refs:'未绑定')+'</p></div><button onclick="renameFile('+i+')">改名</button><button onclick="removeFile('+i+')">删除</button></div>'
 }).join('')||'<p>还没有 MP3 文件</p>'
}
const errMap={PHONE_INACTIVE:'请先打开本页并保持亮屏（或点「接管点歌」），再放上 E/F 唱片',UNKNOWN_UID:'未识别的唱片',MULTIPLE_CARDS:'检测到多张唱片重叠'}
function draw(){
 put('link',s.device+' · '+(s.fatal?'需检查':s.mine?'本机控制中':'已连接'))
 put('summary','SD 剩余 '+(s.freeKB/1024).toFixed(0)+' MB · '+(s.ip==='0.0.0.0'?'热点模式':s.ip))
 $('claim').hidden=!!s.mine||!!s.fatal
 put('notice',s.fatal||errMap[s.error]||s.error||'')
 $('box').setAttribute('aria-busy',!!s.fatal)
 put('status',s.slot===3?(s.bt?'蓝牙已连接':'等待蓝牙连接'):({PLAYING:'正在播放',READY:'准备就绪',ENDED:'播放结束',PAUSED:'已暂停'}[s.state]))
 put('title',s.title||'放一张唱片，开始播放')
 put('time',Math.floor(s.seconds/60)+':'+String(s.seconds%60).padStart(2,'0')+'　旋钮 '+s.volume+'%')
 put('key',s.state==='ENDED'?'重播':s.state==='PLAYING'?'暂停':'继续')
 $('key').disabled=s.slot<0||(s.slot===3&&!s.bt);$('stop').disabled=s.slot<0
 put('scan',s.scan?'退出识别':'读 UID')
 put('read',s.scan?'请移开旧唱片，等一秒再放新唱片':s.read?'识别结果　'+s.read:'')
 document.querySelectorAll('article').forEach((a,i)=>a.classList.toggle('active',i===s.slot))
}
async function refresh(){
 if(busy||!pass||document.hidden||sending)return
 busy=true
 try{
  const due=owned&&Date.now()-beat>1500
  s=await api(due?'beat':'state');if(due)beat=Date.now()
  if(!s.fatal&&!s.mine&&!s.taken&&!document.hidden){s=await api('claim');beat=Date.now()}
  owned=!!s.mine;online=true
  if(!s.fatal&&s.rev!==lib.rev){lib=await api('list');render()}
  draw()
  if(!s.prompt||document.hidden){$('promptBox').close();return}
  if(!s.ack){s=await api('ack',{id:s.id});if(!s.ack||document.hidden)return}
  const ident=s.boot+'-'+s.id
  if(ident!==shown){
   shown=ident;const magic=s.prompt==='F'
   put('headline',magic?'输入灵感':'可以联网搜歌了');put('submit',magic?'为我选一首':'搜索')
   $('q').value='';$('q').placeholder=magic?'输入此刻的心情、场景或想听的歌':'输入歌名、歌手或关键词（SD 卡与电脑曲库）'
   $('results').replaceChildren()
   document.querySelectorAll('dialog[open]').forEach(d=>d.close())
  }
  if(!$('promptBox').open)$('promptBox').showModal()
  put('why',s.loading?'正在连接曲库与准备音频…':s.why||'')
  $('submit').disabled=!!s.loading
  const rows=(s.results||[]).map((r,i)=>'<button type="button" onclick="chooseSong('+i+')">'+esc(r.title)+' · '+esc(r.artist)+'</button>').join('')
  if(rows!==$('results').innerHTML)$('results').innerHTML=rows
 }catch(err){
  if(err.message.includes('控制权'))owned=false
  online=false;put('link','连接中断 · 数据已过期');$('box').setAttribute('aria-busy',true)
  $('key').disabled=$('stop').disabled=true;$('promptBox').close()
 }finally{busy=false}
}
async function act(op,args={}){
 if(!online||sending)return
 try{await api(op,args);await refresh();return true}catch(err){alert(err.message);await refresh();return false}
}
async function claim(){if(!s.taken||confirm('接管这台音乐盒？'))await act('claim')}
function transport(op){return act(op,{gen:s.gen,state:s.state})}
function openNet(){
 const solo=!!s.standalone
 document.querySelectorAll('#wifi label,#wifi .primary').forEach(el=>el.hidden=solo)
 put('address',solo?'独立脱机模式 · 内置 6 首演示曲库 · 热点 192.168.4.1 / soundkeeper.local':'热点 192.168.4.1 / soundkeeper.local　局域网 '+s.ip)
 $('pc').value=s.pc;$('net').showModal()
}
$('wifi').onsubmit=async e=>{e.preventDefault();if(await act('wifi',{pc:$('pc').value,ssid:$('ssid').value,pass:$('pass').value})){$('pass').value='';$('net').close()}}
function bind(i){
 edit={i,rev:lib.rev};put('bindTitle','唱片 '+'ABC'[i]+' · 改绑曲目')
 $('select').innerHTML=lib.files.map(f=>'<option>'+esc(f.path)+'</option>').join('')
 $('select').value=lib.discs[i].path;$('bind').showModal()
}
$('binding').onsubmit=async e=>{e.preventDefault();if(await act('bind',{...edit,path:$('select').value}))$('bind').close()}
function renameFile(i){
 const path=lib.files[i].path,k=path.lastIndexOf('/')+1,n=prompt('新文件名（保留 .mp3）',path.slice(k))
 if(n&&n!==path.slice(k))act('rename',{path,to:path.slice(0,k)+n,rev:lib.rev})
}
function removeFile(i){
 const path=lib.files[i].path,refs=lib.discs.map((x,k)=>x.path===path?'ABC'[k]:'').join('')
 if(refs)return alert('请先改绑唱片 '+refs)
 if(confirm('确认从 SD 卡删除 '+path+'？'))act('delete',{path,rev:lib.rev})
}
function cancelPrompt(){shown='';act('cancel',{id:s.id});$('promptBox').close()}
$('promptBox').oncancel=cancelPrompt
$('search').onsubmit=e=>{e.preventDefault();const q=$('q').value.trim();if(q&&!s.loading){$('submit').disabled=true;act('find',{id:s.id,q})}}
function chooseSong(index){if(!s.loading){$('results').replaceChildren();act('select',{id:s.id,index})}}
async function choose(dir){
 if(s.slot>=0&&(!confirm('上传前需要停止当前播放，继续吗？')||!await transport('stop')))return
 folder=dir;$('file').click()
}
$('file').onchange=()=>{
 const f=$('file').files[0];$('file').value=''
 if(!f)return
 if(!/\.mp3$/i.test(f.name)||f.size>33554432)return alert('请选择不超过 32 MB 的 MP3 文件')
 const x=new XMLHttpRequest(),d=new FormData();d.append('file',f)
 x.open('POST','/upload?'+new URLSearchParams({path:'/'+folder+'/'+f.name,size:f.size,rev:lib.rev}))
 x.setRequestHeader('X-SoundKeeper',pass);sending=true
 x.upload.onprogress=e=>put('progress','正在上传 '+Math.round(e.loaded/e.total*100)+'%')
 x.onloadend=()=>{sending=false;put('progress',x.status===200?'上传完成':x.responseText||'上传中断');refresh()}
 x.send(d)
}
document.onvisibilitychange=()=>{
 if(document.hidden){$('promptBox').close();if(owned){owned=false;api('release',{},true).catch(()=>{})}}
 else refresh()
}
if(!pass)login();else refresh()
setInterval(refresh,700)

function pairCard(i){
 if(!s.read)return alert('请先点「读 UID」，再放上要录入的唱片。')
 if(confirm('将 '+s.read+' 录入唱片 '+'ABCDEF'[i]+'？'))act('pair',{i,uid:s.read,rev:lib.rev})
}
