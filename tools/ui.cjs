const { chromium }=require(process.env.LOCALAPPDATA+'/npm-cache/_npx/e41f203b7505f1fb/node_modules/playwright-core')
const assert=require('node:assert/strict')
const fs=require('node:fs')
;(async()=>{
 const browser=await chromium.launch({headless:true})
 try{
 const p=await browser.newPage({isMobile:true,viewport:{width:390,height:844},userAgent:'Android Mobile',hasTouch:true})
 const errors=[]
 p.on('pageerror',e=>errors.push(String(e)))
 const state={state:'READY',device:'SoundKeeper-8684',ip:'0.0.0.0',slot:-1,gen:1,freeKB:3850000,seconds:0,volume:42,rev:5}
 const files=['/01.mp3','/music/Coast.mp3','/music/Stars.mp3'].map(path=>({path,size:1234000}))
 const discs=Array.from({length:6},(_,i)=>({uid:'DEMO000000000'+i,path:files[i]?.path||''}))
 await p.route('http://box.test/**',async r=>{
 if(r.request().method()==='GET')return r.fulfill({body:fs.readFileSync('web/index.html'),contentType:'text/html; charset=utf-8'})
 const q=Object.fromEntries(new URLSearchParams(r.request().postData()))
 if(q.op==='claim')state.mine=1
 if(q.op==='bind'){discs[q.i].path=q.path;state.rev++}
 if(q.op==='ack')state.ack=1
 if(q.op==='cancel')delete state.prompt
 await r.fulfill({json:q.op==='list'?{files,discs,rev:state.rev}:state})
 })
 await p.goto('http://box.test')
 await p.fill('#passcode','test')
 await p.click('#auth button')
 await p.locator('article').first().waitFor({timeout:4000})
 assert.equal(await p.locator('article').count(),6)
 assert.equal(await p.evaluate(()=>document.body.scrollWidth),390)
 await p.screenshot({path:'web/mobile-test.png'})
 await p.locator('article button').first().click()
 await p.selectOption('#select','/music/Stars.mp3')
 await p.click('#binding .primary')
 await p.waitForTimeout(300)
 assert.equal(discs[0].path,'/music/Stars.mp3')
 await p.locator('#claim').waitFor({state:'hidden',timeout:4000})
 state.prompt='E';state.id=1
 await p.waitForSelector('#promptBox[open]',{timeout:4000})
 assert.equal(await p.textContent('#headline'),'可以联网搜歌了')
 await p.click('#promptBox [type=button]')
 await p.waitForTimeout(700)
 state.prompt='F';state.id=2;state.ack=0
 await p.waitForSelector('#promptBox[open]',{timeout:4000})
 assert.equal(await p.textContent('#headline'),'输入灵感')
 assert.deepEqual(errors,[])
 console.log('PASS mobile UI (simulated device): login, six slots, bind, auto-claim, E/F')
 const d=await browser.newPage({viewport:{width:1280,height:800},userAgent:'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36'})
 const dErrors=[]
 d.on('pageerror',e=>dErrors.push(String(e)))
 const dState={state:'READY',device:'SoundKeeper-8684',ip:'172.20.10.5',slot:-1,gen:1,freeKB:3850000,seconds:0,volume:50,rev:5}
 await d.route('http://box.test/**',async r=>{
  if(r.request().method()==='GET')return r.fulfill({body:fs.readFileSync('web/index.html'),contentType:'text/html; charset=utf-8'})
  const q=Object.fromEntries(new URLSearchParams(r.request().postData()))
  if(q.op==='claim'){dState.mine=1;dState.taken=1}
  if(q.op==='ack')dState.ack=1
  if(q.op==='cancel')delete dState.prompt
  await r.fulfill({json:q.op==='list'?{files,discs,rev:dState.rev}:dState})
 })
 dState.taken=1
 await d.goto('http://box.test')
 await d.fill('#passcode','test')
 await d.click('#auth button')
 await d.locator('#claim').waitFor({state:'visible',timeout:4000})
 await d.click('#claim')
 dState.prompt='E';dState.id=10
 await d.waitForSelector('#promptBox[open]',{timeout:4000})
 assert.equal(await d.textContent('#headline'),'可以联网搜歌了')
 await d.evaluate(()=>$('promptBox').close())
 await d.waitForSelector('#promptBox[open]',{timeout:4000})
 await d.click('#promptBox [type=button]')
 await d.waitForTimeout(700)
 dState.prompt='F';dState.id=11;dState.ack=0
 await d.waitForSelector('#promptBox[open]',{timeout:4000})
 assert.equal(await d.textContent('#headline'),'输入灵感')
 assert.deepEqual(dErrors,[])
 console.log('PASS desktop UI (simulated device): login, takeover when occupied, E/F reopen')
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
