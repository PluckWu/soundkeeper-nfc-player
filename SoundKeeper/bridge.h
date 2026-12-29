#pragma once
#include <esp_crc.h>
// Computer-served phone page. Only the USB connection can populate this cache.
// Each binary block is length limited and checked before appending.
File staging;
String stageName;
uint32_t stageExpected,stageAt;
const char *usbTemp="/.sk-usb-part";
void abortStage(){
 if(staging)staging.close();
 stageName="";
}
bool cacheKey(const String &s){
 if(s.length()!=16)return false;
 for(char c:s)if(!isxdigit(c))return false;
 return true;
}
void usbReply(String s){Serial.println("@"+s);}
void usbCommand(String cmd){
 if(fatal.length()){usbReply("ERROR "+fatal);return;}
 if(cmd.startsWith("put ")){
  String hash=cmd.substring(4,20);
  if(!cacheKey(hash)||state==PLAYING||btMode||uploadBusy||pending){usbReply("BUSY");return;}
  abortStage();
  stageExpected=cmd.substring(21).toInt();
  stageName="/.sk-"+hash+".mp3";
  if(SD.exists(stageName)){
   auto f=SD.open(stageName);usbReply(f.size()==stageExpected?"EXISTS":"ERROR");return;
  }
  if(!stageExpected||stageExpected>4194304||freeKB<stageExpected/1024+128){usbReply("NO_SPACE");return;}
  staging=SD.open(usbTemp,FILE_WRITE);
  stageAt=millis();usbReply(staging?"SEND":"ERROR");return;
 }
 if(cmd.startsWith("block ")){
  unsigned pos=0,n=0,crc=0;
  if(!staging||sscanf(cmd.c_str(),"block %u %u %x",&pos,&n,&crc)!=3||pos!=staging.position()||!n||n>1024||pos+n>stageExpected){usbReply("ERROR");return;}
  usbReply("DATA");
  uint8_t b[1024];
  Serial.setTimeout(600);size_t count=Serial.readBytes(b,n);Serial.setTimeout(40);
  if(count!=n||esp_crc32_le(0,b,n)!=crc){usbReply("RETRY");return;}
  stageAt=millis();
  if(staging.write(b,n)!=n){abortStage();usbReply("ERROR");return;}
  if(pos+n==stageExpected){
   staging.close();auto f=SD.open(usbTemp);
   bool ok=f&&f.size()==stageExpected&&locate(f);f.close();
   if(!ok||SD.exists(stageName)||!SD.rename(usbTemp,stageName)){usbReply("ERROR");return;}
   freeKB-=stageExpected/1024+1;
  }
  usbReply("OK");return;
 }
 if(cmd=="status"||cmd=="claim"||cmd=="beat"||cmd=="release"){
  if(cmd=="claim"&&owner!="usb"){cancelPending();owner="usb";}
  if(owner=="usb"){
   if(cmd=="release"){cancelPending();owner="";}
   if(cmd=="claim"||cmd=="beat")heartbeat=millis();
  }
  auto o=cJSON_CreateObject();
  cJSON_AddBoolToObject(o,"mine",owner=="usb"&&!elapsed(heartbeat,6000));
  cJSON_AddStringToObject(o,"prompt",owner=="usb"&&pending?String(pending).c_str():"");
  cJSON_AddNumberToObject(o,"id",eventNo);
  cJSON_AddNumberToObject(o,"boot",boot);
  cJSON_AddStringToObject(o,"title",title.c_str());
  cJSON_AddStringToObject(o,"state",statuses[state]);
  cJSON_AddBoolToObject(o,"ack",ack);
  cJSON_AddBoolToObject(o,"learn",learning);
  usbReply(encode(o));return;
 }
 if(owner!="usb"||!pending||elapsed(heartbeat,6000)){usbReply("EXPIRED");return;}
 int k=cmd.indexOf(' ');
 if(k<0||cmd.substring(k+1).toInt()!=eventNo){usbReply("EXPIRED");return;}
 if(cmd.startsWith("ack ")&&!elapsed(issued,5000)){ack=true;blink();usbReply("OK");return;}
 if(cmd.startsWith("cancel ")){cancelPending();usbReply("OK");return;}
 if(ack&&cmd.startsWith("play ")){
  int j=cmd.indexOf(' ',k+1);String hash=cmd.substring(j+1,j+17);
  if(j>0&&cacheKey(hash)&&startFile(pending-'A',"/.sk-"+hash+".mp3",cmd.substring(j+18))){usbReply("OK");return;}
 }
 usbReply("ERROR");
}
