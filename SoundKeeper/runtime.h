#pragma once
unsigned buttonEdge,buttonDown;
bool rawBtn,stableBtn,armed=false;
int adc;
bool keyTick(){
 bool raw=digitalRead(PIN_BTN_PLAY);
 if(raw!=rawBtn){buttonEdge=millis();rawBtn=raw;}
 if(stableBtn==raw||!elapsed(buttonEdge,30))return false;
 stableBtn=raw;
 if(!stableBtn){buttonDown=millis();armed=true;return false;}
 bool ok=armed&&elapsed(buttonDown,30)&&!elapsed(buttonDown,801);
 armed=false;return ok;
}
void knob(){
 static int prev=-1;
 int v=0;for(int i=0;i<4;i++)v+=analogRead(PIN_POT_VOL);
 adc=(adc*3+v/4)/4;
 int pct=constrain((adc-45)*100/3970,0,100);
 if(abs(prev-pct)>=2||pct==0||pct==100){volume=pct;prev=pct;}
}
void paint(){
 unsigned t=millis()-flashAt;
 if(fatal.length())lights(millis()%1000<500?130:0,0,0);
 else if(flashAt&&!goodFlash&&t<480)lights(t%240<120?170:0,0,0);
 else if(flashAt&&goodFlash&&t<120)lights(0,155,0);
 else if(btMode)lights(0,0,btConnected?75:(millis()%1600<800?110:0));
 else if(state==PLAYING)lights(0,72,0);
 else if(state==PAUSED)lights(110,48,0);
 else lights(42,32,26);
}
bool learning=false;
#include "bridge.h"
void toneOK(int k){
 for(int i=0;i<60;i++){
  for(int j=0;j<128;j++){
   int n=i*128+j;
   pcm[j*2]=pcm[j*2+1]=3400*sin(n*(530+85*k)*2*PI/rate)*sin(PI*n/7680);
  }
  soundWrite(pcm,512);
 }
}
void toneBtConnect(){
 int amp=volume?max(volume,35)*48:0;
 const float notes[]={659.25f,987.77f};
 const int lens[]={4864,6912};
 for(int k=0;k<2;k++){
  int total=lens[k];
  for(int base=0;base<total;base+=512){
   int cnt=min(512,total-base);
   for(int j=0;j<cnt;j++){
    int n=base+j;
    float s=sinf(n*notes[k]*2.f*PI/rate)*sinf(PI*n/total);
    pcm[j*2]=pcm[j*2+1]=int16_t(amp*s);
   }
   soundWrite(pcm,cnt*4);
  }
 }
 memset(pcm,0,512*4);soundWrite(pcm,512*4);
}
bool selectSlot(int i);
bool acceptUid(const String &uid){
 Serial.println("CARD "+uid);
 if(scanning){scanned=uid;scanning=false;blink();return true;}
 int i=0;while(i<6&&disc[i].uid!=uid)i++;
 if(learning){
  if(i<6){Serial.println("ALREADY PAIRED");return false;}
  int k=0;while(k<6&&disc[k].uid.length())k++;
  if(k==6||!pairAt(k,uid)){blink("PAIR_FAILED");return false;}
  if(k==5)learning=false;
  blink();paint();toneOK(k);return true;
 }
 return selectSlot(i);
}
bool selectSlot(int i){
 if(i==6){blink("UNKNOWN_UID");return false;}
 if(uploadBusy){blink("BUSY");return false;}
 if(i<3)return startFile(i,disc[i].path,disc[i].path.substring(disc[i].path.lastIndexOf('/')+1));
 if(i==3){
  bool restore=decoder&&!btReady;
  if(restore){MP3FreeDecoder(decoder);decoder=nullptr;if(input){free(input);input=nullptr;}}
  if(!startBt()){
   endBt();
   if(restore){decoder=MP3InitDecoder();input=(uint8_t*)malloc(4096);if(!decoder||!input)stopSource();}
   blink("BT_UNAVAILABLE");return false;
  }
  cancelPending();
  if(!btMode){stopSource();btMode=true;slot=3;title="蓝牙音箱";}
  blink();return true;
 }
 if(!owner.length()||elapsed(heartbeat,15000)){blink("PHONE_INACTIVE");return false;}
 cancelPending();pending='A'+i;issued=millis();eventNo++;return true;
}
bool verboseRF=false;
int rfSetting=0;
const uint8_t rxLevels[]={0x40,0x50,0x60,0x70,0x10,0};
void tune(int idx){
 rfSetting=idx;
 nfc.PCD_SetAntennaGain(rxLevels[rfSetting]);
}
void cycleField(){
 nfc.PCD_AntennaOff();delay(12);nfc.PCD_AntennaOn();delay(8);
}
void rfTimeout(uint16_t ticks){
 nfc.PCD_WriteRegister(MFRC522::TReloadRegH,ticks>>8);
 nfc.PCD_WriteRegister(MFRC522::TReloadRegL,ticks&0xFF);
}
bool readCard(){
 static bool conflict=false;
 static int misses=0;
 byte atqa[2]={},n=2;
 rfTimeout(160);
 auto r=nfc.PICC_WakeupA(atqa,&n);
 int selectCode=-1;
 if(r==MFRC522::STATUS_OK){rfTimeout(1000);selectCode=int(nfc.PICC_Select(&nfc.uid));}
 if(verboseRF)Serial.printf("POLL g=%02X r=%d atqa=%02X%02X select=%d err=%02X irq=%02X ver=%02X\n",
  nfc.PCD_ReadRegister(MFRC522::RFCfgReg),r,atqa[0],atqa[1],selectCode,nfc.PCD_ReadRegister(MFRC522::ErrorReg),nfc.PCD_ReadRegister(MFRC522::ComIrqReg),nfc.PCD_ReadRegister(MFRC522::VersionReg));
 if(r==MFRC522::STATUS_COLLISION){
  if(!conflict)blink("MULTIPLE_CARDS");
  conflict=true;absentFlag=false;return false;
 }
 if(selectCode!=MFRC522::STATUS_OK){
  if(++misses==4){
   misses=0;
   if(state!=PLAYING)cycleField();
   tune((rfSetting+1)%sizeof(rxLevels));
  }
  if(!absentFlag){absentFlag=true;absent=millis();}
  if(elapsed(absent,1000)){physical="";conflict=false;}
  return false;
 }
 misses=0;
 String u;
 for(int j=0;j<nfc.uid.size;j++){
  char tmp[3];snprintf(tmp,sizeof tmp,"%02X",nfc.uid.uidByte[j]);u+=tmp;
 }
 nfc.PICC_HaltA();
 conflict=false;
 if(absentFlag&&elapsed(absent,1000))physical="";
 absentFlag=false;
 if(u==physical)return false;
 physical=u;return acceptUid(u);
}
void setup(){
 pinMode(PIN_NFC_CS,OUTPUT);digitalWrite(PIN_NFC_CS,HIGH);
 pinMode(PIN_SD_CS,OUTPUT);digitalWrite(PIN_SD_CS,HIGH);
 Serial.setRxBufferSize(1536);Serial.begin(115200);Serial.setTimeout(40);
 boot=esp_random()&0x7fffffff;rev=boot;
 for(int p:{PIN_LED_R,PIN_LED_G,PIN_LED_B})ledcAttach(p,5000,8);
 prefs.begin("sk2",false);ledAnode=prefs.getBool("anode",false);pc=prefs.getString("pc","");
 lights(150,120,100);
 SPI.begin(PIN_SPI_SCK,PIN_SPI_MISO,PIN_SPI_MOSI);
 if(!(SD.begin(PIN_SD_CS,SPI,20000000)||SD.begin(PIN_SD_CS,SPI,10000000)))fatal="SD_UNAVAILABLE";
 else{
  if(!SD.exists(cfg)&&SD.exists(tempCfg)&&SD.exists(bak))SD.rename(bak,cfg);
  if(!SD.exists(cfg)||!parseConfig(cfg,disc))fatal="CONFIG_INVALID";
  else{
   recover();
   if(SD.exists(part))SD.remove(part);
   for(auto d:{"/music","/recordings"})if(!SD.exists(d))SD.mkdir(d);
   freeKB=(SD.totalBytes()-SD.usedBytes())/1024;
  }
 }
 int ver=0;
 for(int attempt=0;attempt<4&&(!ver||ver==255);attempt++){
  if(attempt){
   digitalWrite(PIN_NFC_CS,HIGH);digitalWrite(PIN_SD_CS,HIGH);
   SPI.beginTransaction(SPISettings(400000,MSBFIRST,SPI_MODE0));SPI.transfer(255);SPI.transfer(255);SPI.endTransaction();
   pinMode(PIN_NFC_RST,OUTPUT);digitalWrite(PIN_NFC_RST,LOW);delay(10);
   digitalWrite(PIN_NFC_RST,HIGH);delay(100);
   nfc.PCD_Init(PIN_NFC_CS,255);
  }else nfc.PCD_Init();
  tune(0);delay(35);
  ver=nfc.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.printf("RF%d version=%02X Tx=%02X Rx=%02X reset=%d\n",attempt,ver,nfc.PCD_ReadRegister(MFRC522::TxControlReg),nfc.PCD_ReadRegister(MFRC522::RFCfgReg),digitalRead(PIN_NFC_RST));
 }
 if(!fatal.length()&&(!ver||ver==255))fatal="NFC_INIT_FAILED";
 i2sMux=xSemaphoreCreateMutex();
 if((!i2sMux||!soundBegin(44100))&&!fatal.length())fatal="I2S_FAILED";
 pinMode(PIN_BTN_PLAY,INPUT_PULLUP);
 rawBtn=stableBtn=digitalRead(PIN_BTN_PLAY);
 adc=analogRead(PIN_POT_VOL);knob();
 Serial.printf("BOOT %lu reset=%d RC=%02X SD=%uKB %s\n",millis(),esp_reset_reason(),ver,freeKB,fatal.c_str());
 routes();
 if(!fatal.length())readCard();
 paint();
 if(!btMode)startWifi();
}
void startWifi(){
 if(owner!="usb")owner="";
 WiFi.persistent(false);
#if STANDALONE_MODE
 WiFi.mode(WIFI_AP);
#else
 WiFi.mode(WIFI_AP_STA);
#endif
 WiFi.setSleep(false);
 WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));
 bool apOk=WiFi.softAP(device,BOX_PASS,6);
 delay(200);
#if !STANDALONE_MODE
 String ssid=prefs.getString("ssid","");
 if(ssid.length())WiFi.begin(ssid,prefs.getString("pass",""));
 WiFi.setAutoReconnect(true);
#endif
 MDNS.end();
 if(MDNS.begin("soundkeeper"))MDNS.addService("http","tcp",80);
 web.begin(80);
 Serial.printf("AP ok=%d ip=%s clients=%d (soundkeeper.local)\n",apOk,WiFi.softAPIP().toString().c_str(),WiFi.softAPgetStationNum());
}
void loop(){
 if(staging&&elapsed(stageAt,8000))abortStage();
 static unsigned poll,report,lastKnob;
 if(!fatal.length()){
  bool changed=false;
  if(elapsed(poll,state==PLAYING?(btMode?500:250):90)){poll=millis();changed=readCard();}
  if(keyTick()&&!changed)press();
  if(elapsed(lastKnob,40)){lastKnob=millis();knob();}
  if(scanning&&elapsed(scanAt,30000))scanning=false;
  networkTick();audioTick();
 }
 paint();if(btChime&&!btAudio&&elapsed(btChimeAt,150)){btChime=false;toneBtConnect();}
#if !STANDALONE_MODE
 static IPAddress lastSta;
 if(!btMode){
  IPAddress sta=WiFi.localIP();
  if(sta!=lastSta){
   lastSta=sta;
   if(sta!=IPAddress(0,0,0,0)){
    Serial.println("STA "+sta.toString());
    MDNS.end();if(MDNS.begin("soundkeeper"))MDNS.addService("http","tcp",80);
   }
  }
 }
#endif
 if(!btMode)web.handleClient();
 if(Serial.available()){
  String cmd=Serial.readStringUntil('\n');cmd.trim();
  if(cmd.startsWith("@"))usbCommand(cmd.substring(1));
  if(cmd=="info")report=millis()-6000;
  if(cmd=="showwifi")Serial.printf("WIFI pc=%s ssid=%s sta=%s\n",pc.c_str(),prefs.getString("ssid","").c_str(),WiFi.localIP().toString().c_str());
  if(cmd=="chime")toneBtConnect();
  if(cmd=="test local"&&!fatal.length()){pending='F';localSearch("雨后的校园",true);}
  if(cmd=="led anode"){ledAnode=true;prefs.putBool("anode",true);paint();Serial.println("LED ANODE");}
  if(cmd=="led cathode"){ledAnode=false;prefs.putBool("anode",false);paint();Serial.println("LED CATHODE");}
  if(cmd=="led test"){lights(255,0,0);delay(400);lights(0,255,0);delay(400);lights(0,0,255);delay(400);paint();Serial.println("LED TEST DONE");}
  if(cmd=="trace")verboseRF=true;
  if(cmd=="quiet")verboseRF=false;
  if(cmd=="field")cycleField();
  if(cmd=="wifi off"&&!btMode)suspendWifi();
  if(cmd=="wifi on"&&!btMode)startWifi();
  if(cmd=="reset rf"&&!btMode){
   nfc.PCD_Init(PIN_NFC_CS,PIN_NFC_RST);tune(0);delay(40);
   auto v=nfc.PCD_ReadRegister(MFRC522::VersionReg);
   if(v!=0&&v!=255&&fatal=="NFC_INIT_FAILED")fatal="";
   Serial.printf("Reset RF %02X\n",v);
  }
  if(cmd=="radio")Serial.printf("RF %02X %02X %02X\n",nfc.PCD_ReadRegister(MFRC522::VersionReg),nfc.PCD_ReadRegister(MFRC522::TxControlReg),nfc.PCD_ReadRegister(MFRC522::RFCfgReg));
  if(cmd=="diagnose BT"&&fatal=="NFC_INIT_FAILED"){bool ok=startBt();Serial.printf("BT driver check: %d heap=%u\n",ok,ESP.getFreeHeap());delay(500);endBt();}
  if(cmd=="stop"){learning=false;cancelPending();stopSource();}
  if(cmd=="learn"&&!fatal.length()){cancelPending();stopSource();scanning=false;learning=true;Serial.println("PAIR MODE");}
  if(cmd=="list")for(int i=0;i<6;i++)Serial.printf("%c %s %s\n",'A'+i,disc[i].uid.c_str(),disc[i].path.c_str());
  if(cmd.startsWith("pair ")&&!fatal.length()&&cmd.length()>=15)blink(pairAt(cmd[5]-'A',cmd.substring(7))?"":"PAIR_FAILED");
  if(cmd=="key"&&!fatal.length())press();
  if(cmd.length()==6&&cmd.startsWith("test ")&&!fatal.length()&&cmd[5]>='A'&&cmd[5]<='F')selectSlot(cmd[5]-'A');
 }
 if(elapsed(report,5000)){
  report=millis();
  Serial.printf("%lu %s %c pos=%u vol=%d adc=%d uid=%s ip=%s ap=%d bt=%d drop=%u heap=%u max=%u min=%u %s\n",millis(),fatal.length()?"ERROR":statuses[state],slot<0?'-':slot+'A',frames,volume,adc,physical.c_str(),WiFi.localIP().toString().c_str(),WiFi.softAPgetStationNum(),btConnected,drops,ESP.getFreeHeap(),ESP.getMaxAllocHeap(),ESP.getMinFreeHeap(),fatal.length()?fatal.c_str():error.c_str());
 }
 if(state!=PLAYING)delay(1);
}

