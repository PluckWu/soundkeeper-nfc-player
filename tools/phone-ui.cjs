const {chromium}=require(process.env.LOCALAPPDATA+'/npm-cache/_npx/e41f203b7505f1fb/node_modules/playwright-core')
const assert=require('node:assert/strict'), fs=require('node:fs')
;(async()=>{
 const b=await chromium.launch({headless:true})
 try{
  const p=await b.newPage({viewport:{width:390,height:844},isMobile:true,userAgent:'iPhone Mobile',hasTouch:true})
  p.setDefaultTimeout(4000)
  const errors=[]
  p.on('pageerror',e=>errors.push(String(e)))
  let trigger='',ack=false,id=0,title=''
  await p.route('http://companion.test/**',r=>{
   if(r.request().method()==='GET')return r.fulfill({body:fs.readFileSync('web/companion.html'),contentType:'text/html; charset=utf-8'})
   const q=JSON.parse(r.request().postData())
   if(q.op==='ack')ack=true
   if(q.op==='find'&&trigger==='E')return r.fulfill({json:{results:[{id:1,title:'沿海骑行',artist:'记忆刻录小乐队'}]}})
   if(q.op==='play'||q.op==='find'){
    title=trigger==='E'?'沿海骑行':'雨后的校园'
    trigger='';ack=false
    return r.fulfill({json:{played:title}})
   }
   return r.fulfill({json:{boot:20,prompt:trigger,title,id,ack,state:'READY'}})
  })
  await p.goto('http://companion.test/')
  await p.fill('#pass','test')
  await p.click('#login button')
  await p.waitForTimeout(750)
  assert.equal(await p.isVisible('dialog'),false)
  trigger='E';id++
  await p.waitForSelector('dialog[open]')
  await p.fill('#q','沿海')
  await p.click('#submit')
  await p.click('#results button')
  await p.waitForSelector('dialog[open]',{state:'hidden'})
  assert.equal(await p.textContent('#song'),'沿海骑行')
  trigger='F';id++
  await p.waitForSelector('dialog[open]')
  await p.fill('#q','雨后的校园')
  await p.click('#submit')
  await p.waitForSelector('dialog[open]',{state:'hidden'})
  assert.equal(await p.textContent('#song'),'雨后的校园')
  assert.deepEqual(errors,[])
  console.log('PASS: mobile companion claim / E / F with simulated responses')
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
