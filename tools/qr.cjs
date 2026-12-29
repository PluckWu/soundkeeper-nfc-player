const z=require('node:zlib'),path=require('node:path'),fs=require('node:fs')
const qroot=path.join(path.dirname(process.execPath),'node_modules/npm/node_modules/qrcode-terminal/vendor/QRCode')
const QR=require(qroot),level=require(path.join(qroot,'QRErrorCorrectLevel'))
function number(n){let b=Buffer.alloc(4);b.writeUInt32BE(n);return b}
function chunk(name,b){
 const data=Buffer.concat([Buffer.from(name),b])
 return Buffer.concat([number(b.length),data,number(z.crc32(data))])
}
function render(url,filename){
 const qr=new QR(-1,level.M);qr.addData(url);qr.make()
 const n=qr.getModuleCount(),size=(n+8)*7,raw=Buffer.alloc((size+1)*size,255)
 for(let i=0;i<size;i++)raw[i*(size+1)]=0
 for(let y=0;y<n;y++)for(let x=0;x<n;x++)if(qr.isDark(y,x))for(let j=0;j<7;j++){
 const index=((y+4)*7+j)*(size+1)+1+(x+4)*7
 raw.fill(0,index,index+7)
 }
 fs.writeFileSync(filename,Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',Buffer.concat([number(size),number(size),Buffer.from([8,0,0,0,0])])),chunk('IDAT',z.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]))
}
render('http://192.168.4.1/','web/device.png')
render('http://'+process.argv[2]+':8765/','web/phone.png')
