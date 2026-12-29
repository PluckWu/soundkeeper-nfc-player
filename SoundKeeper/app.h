#pragma once
#include "keys.h"
#include <esp_system.h>
#include <esp32-hal-bt.h>
#include <freertos/stream_buffer.h>
#include "page.h"
const char *device="SoundKeeper-8684";
const char *types[]={"local","local","local","bluetooth","search","inspiration"};
const char *cfg="/mappings.json", *bak="/sk-backup.json", *tempCfg="/sk-candidate.json";
MFRC522 nfc(PIN_NFC_CS,PIN_NFC_RST);
i2s_chan_handle_t i2sTx=nullptr;
SemaphoreHandle_t i2sMux=nullptr;
WebServer web(80);
Preferences prefs;
struct Disk{String uid,path;} disc[6];
enum Transport {READY,PLAYING,PAUSED,ENDED};
const char* statuses[]={"READY","PLAYING","PAUSED","ENDED"};
Transport state=READY;
String fatal,error,physical,activePath,title,scanned,owner,pc;
int slot=-1,volume=0;
unsigned rev,gen,boot,flashAt,absent,heartbeat,issued,eventNo,scanAt;
bool goodFlash,absentFlag,scanning,ack,ledAnode=false;
char pending=0;
bool elapsed(unsigned then,unsigned limit){return millis()-then>=limit;}
void lights(int r,int g,int b){
 if(ledAnode){r=255-r;g=255-g;b=255-b;}
 ledcWrite(PIN_LED_R,r);ledcWrite(PIN_LED_G,g);ledcWrite(PIN_LED_B,b);
}
void blink(String msg=""){
 error=msg;goodFlash=msg.isEmpty();flashAt=millis();
 Serial.printf("%lu %s %s gen=%u heap=%u largest=%u min=%u\n",millis(),goodFlash?"OK":"ERR",msg.c_str(),gen,ESP.getFreeHeap(),ESP.getMaxAllocHeap(),ESP.getMinFreeHeap());
}
String field(cJSON* o,const char*k){
 const char* p=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(o,k));return p?String(p):String();
}
String encode(cJSON* o){
 char*p=cJSON_PrintUnformatted(o);String s=p?p:"";cJSON_free(p);cJSON_Delete(o);return s;
}
bool uidOk(String &u){
 u.replace(" ","");u.replace(":","");u.replace("-","");u.toUpperCase();
 for(char c:u)if(!isxdigit(c))return false;
 return u.length()==8||u.length()==14||u.length()==20;
}
bool mp3(String s){s.toLowerCase();return s.endsWith(".mp3");}
bool pathOk(String s,bool allowRoot=true){
 if(s.startsWith("/music/"))s.remove(0,7);
 else if(s.startsWith("/recordings/"))s.remove(0,12);
 else if(allowRoot&&s.startsWith("/"))s.remove(0,1);
 else return false;
 if(s.length()<5||s.length()>110||s[0]=='.'||s[0]==' '||s.indexOf("..")>=0||!mp3(s))return false;
 for(char c:s)if(uint8_t(c)<32||strchr("/\\:*?\"<>|",c))return false;
 return true;
}
bool parseConfig(const char* name,Disk *out){
 File f=SD.open(name);if(!f||f.size()>4096)return false;
 String raw=f.readString();f.close();
 cJSON*root=cJSON_ParseWithOpts(raw.c_str(),nullptr,true);
 cJSON*items=cJSON_GetObjectItemCaseSensitive(root,"records");
 auto openSlots=cJSON_GetObjectItemCaseSensitive(root,"unpaired");
 bool ok=cJSON_GetNumberValue(cJSON_GetObjectItem(root,"version"))==2&&cJSON_IsObject(items)&&cJSON_GetArraySize(items)>0;
 int mask=0;
 if(ok)for(cJSON* v=items->child;v;v=v->next){
  String u=v->string,s=field(v,"slot"),p=field(v,"path");
  int i=s[0]-'A';
  if(!uidOk(u)||s.length()!=1||i<0||i>=6||(mask&(1<<i))||field(v,"type")!=types[i]||(i<3&&!pathOk(p))){ok=false;break;}
  for(int k=0;k<6;k++)if((mask&(1<<k))&&out[k].uid==u)ok=false;
  mask|=1<<i;out[i]={u,p};
 }
 if(ok&&cJSON_IsObject(openSlots))for(auto v=openSlots->child;v;v=v->next){
  String key=v->string,p=v->valuestring?v->valuestring:"";
  int i=key[0]-'A';
  if(key.length()!=1||i<0||i>=6||(mask&(1<<i))||!cJSON_IsString(v)||(i<3&&!pathOk(p))){ok=false;break;}
  mask|=1<<i;out[i]={"",p};
 }
 cJSON_Delete(root);
 return ok&&mask==63;
}
bool saveConfig(){
 cJSON*root=cJSON_CreateObject();cJSON_AddNumberToObject(root,"version",2);
 auto items=cJSON_AddObjectToObject(root,"records");
 cJSON* unpaired=nullptr;
 for(int i=0;i<6;i++){
  if(!disc[i].uid.length()){
   if(!unpaired)unpaired=cJSON_AddObjectToObject(root,"unpaired");
   cJSON_AddStringToObject(unpaired,String(char('A'+i)).c_str(),disc[i].path.c_str());
   continue;
  }
  auto v=cJSON_AddObjectToObject(items,disc[i].uid.c_str());
  cJSON_AddStringToObject(v,"slot",String(char('A'+i)).c_str());
  cJSON_AddStringToObject(v,"type",types[i]);
  if(i<3)cJSON_AddStringToObject(v,"path",disc[i].path.c_str());
 }
 String body=encode(root);
 auto f=SD.open(tempCfg,FILE_WRITE);if(!f)return false;
 size_t n=f.print(body);f.close();
 Disk check[6];
 if(n!=body.length()||!parseConfig(tempCfg,check))return false;
 for(int i=0;i<6;i++)if(disc[i].uid!=check[i].uid||disc[i].path!=check[i].path)return false;
 if(SD.exists(bak)&&!SD.remove(bak))return false;
 if(!SD.rename(cfg,bak))return false;
 if(!SD.rename(tempCfg,cfg)){SD.rename(bak,cfg);return false;}
 rev++;return true;
}
bool pairAt(int index,String uid){
 if(index<0||index>=6||disc[index].uid.length()||!uidOk(uid))return false;
 for(auto &d:disc)if(d.uid==uid)return false;
 disc[index].uid=uid;
 if(!saveConfig()){disc[index].uid="";return false;}
 Serial.printf("PAIRED %c %s\n",index+'A',uid.c_str());scanned="";return true;
}
#include "player.h"
#include "catalog_client.h"
#include "control.h"
#include "runtime.h"

