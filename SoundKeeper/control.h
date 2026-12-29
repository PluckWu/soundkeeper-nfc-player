#pragma once
const char *journal="/sk-rename.json", *part="/sk-upload.part";
File upload;
String destination,uploadError;
bool uploadBusy=false;
unsigned freeKB=0,uploadSize;
String arg(const char* name){return web.arg(name);}
bool auth(){return web.header("X-SoundKeeper")==BOX_PASS;}
bool validRev(){return arg("rev")==String(rev);}
bool locked(String p){return p.equalsIgnoreCase(activePath);}
bool referenced(String p){
 for(int i=0;i<3;i++)if(disc[i].path.equalsIgnoreCase(p))return true;
 return false;
}
void recover(){
 if(!SD.exists(journal))return;
 File f=SD.open(journal);String j=f.readString();f.close();
 auto o=cJSON_Parse(j.c_str());String a=field(o,"a"),b=field(o,"b");cJSON_Delete(o);
 if(!pathOk(a)||!pathOk(b)||!a.substring(0,a.lastIndexOf('/')+1).equalsIgnoreCase(b.substring(0,b.lastIndexOf('/')+1))){
  fatal="RECOVERY_NEEDED";return;
 }
 if(SD.exists(b)&&!SD.exists(a)&&referenced(a)&&!SD.rename(b,a)){fatal="RECOVERY_NEEDED";return;}
 SD.remove(journal);
}
void answer(String msg="",int code=200){
 web.sendHeader("Cache-Control","no-store");
 web.send(code,msg.length()?"text/plain; charset=utf-8":"application/json",msg.length()?msg:String("{}"));
}
void jsonOut(cJSON* o){web.sendHeader("Cache-Control","no-store");web.send(200,"application/json; charset=utf-8",encode(o));}
void snapshot(){
 auto o=cJSON_CreateObject();
 auto add=[&](const char*k,String s){cJSON_AddStringToObject(o,k,s.c_str());};
 auto num=[&](const char*k,double n){cJSON_AddNumberToObject(o,k,n);};
 add("device",device);add("fatal",fatal);add("error",error);add("state",statuses[state]);add("title",title);
 add("uid",physical);add("read",scanned);add("ip",WiFi.localIP().toString());add("pc",pc);
 num("boot",boot);num("rev",rev);num("gen",gen);num("slot",slot);num("volume",volume);num("bt",btConnected);
 num("seconds",frames/rate);num("freeKB",freeKB);num("scan",scanning);num("standalone",STANDALONE_MODE);
 bool mine=owner.length()&&owner==arg("sid")&&!elapsed(heartbeat,15000);
 num("mine",mine);num("taken",owner.length()&&!elapsed(heartbeat,15000));
 if(mine&&pending){
  add("prompt",String(pending));num("id",eventNo);num("ack",ack);num("loading",loading);add("why",netError);
  if(ack&&!loading&&pending=='E'&&result.length())cJSON_AddItemToObject(o,"results",cJSON_Parse(result.c_str()));
 }
 jsonOut(o);
}
void library(){
 auto o=cJSON_CreateObject();auto list=cJSON_AddArrayToObject(o,"files");auto disks=cJSON_AddArrayToObject(o,"discs");
 for(auto &d:disc){
  auto x=cJSON_CreateObject();cJSON_AddStringToObject(x,"uid",d.uid.c_str());cJSON_AddStringToObject(x,"path",d.path.c_str());cJSON_AddItemToArray(disks,x);
 }
 for(auto path:{"/","/music","/recordings"}){
  File dir=SD.open(path);
  for(File f=dir.openNextFile();f;f=dir.openNextFile()){
   if(f.isDirectory()||!pathOk(f.path()))continue;
   auto x=cJSON_CreateObject();cJSON_AddStringToObject(x,"path",f.path());cJSON_AddNumberToObject(x,"size",f.size());cJSON_AddItemToArray(list,x);
   if(cJSON_GetArraySize(list)>=64){cJSON_Delete(o);answer("演示曲库上限 63 首",409);return;}
  }
 }
 cJSON_AddNumberToObject(o,"rev",rev);jsonOut(o);
}
void action(){
 String op=arg("op"),sid=arg("sid");
 if(!auth()){answer("请输入设备密码",403);return;}
 if(op=="state"){if(owner.length()&&sid==owner)heartbeat=millis();snapshot();return;}
 if(fatal.length()){answer(fatal,503);return;}
 if(op=="list"){library();return;}
 if(op=="claim"||op=="beat"||op=="release"){
  if(sid.length()<8||sid.length()>64||(op!="claim"&&sid!=owner)){answer("控制权已变更",409);return;}
  if(op=="claim"&&sid!=owner){cancelPending();owner=sid;}
  if(op=="release"){owner="";cancelPending();}
  heartbeat=millis();snapshot();return;
 }
 if(op=="ack"||op=="cancel"||op=="find"||op=="select"){
  if(sid!=owner||!pending||arg("id")!=String(eventNo)||elapsed(heartbeat,15000)){answer("会话已过期",409);return;}
  if(op=="cancel"){cancelPending();answer();return;}
  if(op=="ack"){
   if(!ack&&!elapsed(issued,10000)){ack=true;issued=millis();if(pending=='E')result=buildSdListJson(12);blink();}
  }else if(ack&&!loading){
   if(op=="find"){
    String q=arg("q");q.trim();
    if(!q.length()||q.length()>800){answer("请检查输入长度",400);return;}
    lastQuery=q;issued=millis();
#if STANDALONE_MODE
    localSearch(q,pending=='F');
#else
    if(!requestPC(q,-1))localSearch(q,pending=='F');
#endif
   }else if(pending=='E'){
    auto a=cJSON_Parse(result.c_str());
    auto s=cJSON_GetArrayItem(a,arg("index").toInt());
    if(s){
     netTitle=field(s,"title")+" · "+field(s,"artist");
     String f=field(s,"file");
     int idx=int(cJSON_GetNumberValue(cJSON_GetObjectItem(s,"id")));
     if(f.length()){netError="";startFile(pending-'A',f,netTitle);}
     else if(!requestPC("",idx)&&idx>=0&&idx<6&&SD.exists(localSongs[idx].file)){netError="";startFile(pending-'A',localSongs[idx].file,netTitle);}
    }
    cJSON_Delete(a);
   }
  }
  snapshot();return;
 }
 if(op=="wifi"){
  IPAddress ip;
  String pcv=arg("pc");pcv.trim();
  if(!ip.fromString(pcv)||!localIp(ip)){answer("请填写电脑的局域网 IPv4 地址",400);return;}
  pc=pcv;prefs.putString("pc",pc);
  String ssid=arg("ssid"),pw=arg("pass");ssid.trim();
  if(ssid.length()){prefs.putString("ssid",ssid);prefs.putString("pass",pw);}
  answer();
  if(ssid.length()){delay(150);WiFi.disconnect(false);WiFi.begin(ssid,pw);}
  return;
 }
 if(op=="key"||op=="stop"){
  if(arg("gen")!=String(gen)||arg("state")!=statuses[state]){answer("播放状态已变更",409);return;}
  if(op=="key")press();else{cancelPending();stopSource();}
  answer();return;
 }
 if(op=="scan"){scanned="";scanning=arg("on")=="1";scanAt=millis();answer();return;}
 if(!validRev()||uploadBusy||loading){answer("配置变更或设备忙，请刷新",409);return;}
 if(op=="pair"){
  if(scanned!=arg("uid")||!pairAt(arg("i").toInt(),scanned)){answer("请重新读卡，或检查是否已绑定",409);return;}
  blink();answer();return;
 }
 String p=arg("path"),to=arg("to");
 if(!pathOk(p)||!SD.exists(p)){answer("文件无效",400);return;}
 if(op=="bind"){
  int i=arg("i").toInt();
  File f=SD.open(p);
  if(i<0||i>2||!locate(f)){answer("只支持 A/B/C 与兼容 MP3",400);return;}
  Disk before=disc[i];disc[i].path=p;
  if(!saveConfig()){disc[i]=before;answer("保存失败",500);return;}
 }else if(locked(p)){answer("请先停止当前曲目",409);return;}
 else if(op=="delete"){
  if(referenced(p)){answer("请先解除关联",409);return;}
  if(!SD.remove(p)){answer("删除失败",500);return;}
  rev++;freeKB=(SD.totalBytes()-SD.usedBytes())/1024;
 }else if(op=="rename"){
  if(!pathOk(to)||SD.exists(to)||p.substring(0,p.lastIndexOf('/')+1)!=to.substring(0,to.lastIndexOf('/')+1)){answer("名称无效或已存在",409);return;}
  auto o=cJSON_CreateObject();cJSON_AddStringToObject(o,"a",p.c_str());cJSON_AddStringToObject(o,"b",to.c_str());
  String text=encode(o);auto f=SD.open(journal,FILE_WRITE);
  if(!f||f.print(text)!=text.length()){answer("无法写入事务",500);return;}
  f.close();
  if(!SD.rename(p,to)){SD.remove(journal);answer("改名失败",500);return;}
  for(int i=0;i<3;i++)if(disc[i].path.equalsIgnoreCase(p))disc[i].path=to;
  if(!saveConfig()){
   for(int i=0;i<3;i++)if(disc[i].path==to)disc[i].path=p;
   recover();answer("配置保存失败",500);return;
  }
  SD.remove(journal);
 }else{answer("未知操作",400);return;}
 answer();
}
void uploadData(){
 if(!auth())return;
 auto &u=web.upload();
 if(u.status==UPLOAD_FILE_START){
  uploadError="";uploadBusy=true;destination=arg("path");uploadSize=arg("size").toInt();
  if(fatal.length()||state==PLAYING||state==PAUSED||btMode||pending||!validRev())uploadError="请停止播放后刷新";
  else if(!pathOk(destination,false)||SD.exists(destination))uploadError="文件名无效或已存在";
  else if(!uploadSize||uploadSize>32*1024*1024||uploadSize/1024+128>freeKB)uploadError="空间不足或超过 32 MB";
  else if(!(upload=SD.open(part,FILE_WRITE)))uploadError="无法写入";
 }else if(u.status==UPLOAD_FILE_WRITE){
  if(!uploadError.length()&&(u.totalSize+u.currentSize>uploadSize||upload.write(u.buf,u.currentSize)!=u.currentSize))uploadError="写入失败";
 }else{
  if(upload)upload.close();
  if(u.status==UPLOAD_FILE_ABORTED||u.totalSize!=uploadSize)uploadError="上传中断";
  if(!uploadError.length()){
   auto f=SD.open(part);if(!locate(f)||f.size()!=uploadSize)uploadError="仅支持 44.1/48 kHz MP3";
   f.close();
   if(!uploadError.length()){
    if(SD.exists(destination)||!SD.rename(part,destination))uploadError="提交失败";
    else{rev++;freeKB-=uploadSize/1024+1;}
   }
  }
  if(uploadError.length()&&!fatal.length()&&SD.exists(part))SD.remove(part);
  uploadBusy=false;
 }
}
void routes(){
 const char*headers[]={"X-SoundKeeper"};web.collectHeaders(headers,1);
 web.on("/",HTTP_GET,[]{Serial.println("HTTP GET /");web.sendHeader("Cache-Control","no-store");web.sendHeader("Content-Encoding","gzip");web.send_P(200,"text/html; charset=utf-8",(const char*)page,sizeof(page));});
 web.on("/ping",HTTP_GET,[]{Serial.println("HTTP GET /ping");answer("OK");});
 web.on("/api",HTTP_POST,action);
 web.on("/upload",HTTP_POST,[]{
  if(!auth())answer("需要登录",403);else answer(uploadError,uploadError.length()?409:200);
 },uploadData);
 web.onNotFound([]{Serial.println("HTTP 404 "+web.uri());answer("Not found",404);});
}
