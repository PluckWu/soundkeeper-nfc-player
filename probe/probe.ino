#include "pins.h"
#include <SPI.h>
#include <SD.h>
#include <MFRC522.h>
#include <ESP_I2S.h>
MFRC522 reader(PIN_NFC_CS,PIN_NFC_RST);
I2SClass out;
bool mounted;
void listDir(const char *path){
 File dir=SD.open(path);
 if(!dir) return;
 for(File f=dir.openNextFile(); f; f=dir.openNextFile()){
  Serial.printf("%s %u %s\n",f.isDirectory()?"DIR":"FILE",unsigned(f.size()),f.path());
 }
}
void status(){
 Serial.printf("SD %d free=%llu MB RC522=%02X ADC=%d BTN=%d\n",mounted,mounted?(SD.totalBytes()-SD.usedBytes())>>20:0,reader.PCD_ReadRegister(MFRC522::VersionReg),analogRead(PIN_POT_VOL),digitalRead(PIN_BTN_PLAY));
 if(mounted){
  listDir("/");
  for(auto d:{"/music","/recordings"})if(SD.exists(d))listDir(d);
  if(SD.exists("/mappings.json")){
   auto f=SD.open("/mappings.json");
   if(f && f.size()<4096)while(f.available()) Serial.write(f.read());
   Serial.println();
  }
 }
 Serial.println("END");
}
void setup(){
 pinMode(PIN_NFC_CS,OUTPUT); digitalWrite(PIN_NFC_CS,HIGH);
 pinMode(PIN_SD_CS,OUTPUT); digitalWrite(PIN_SD_CS,HIGH);
 Serial.begin(115200);
 pinMode(PIN_BTN_PLAY,INPUT_PULLUP);
 for(int p:{PIN_LED_R,PIN_LED_G,PIN_LED_B}){pinMode(p,OUTPUT); digitalWrite(p,HIGH);delay(230);digitalWrite(p,LOW);}
 SPI.begin(PIN_SPI_SCK,PIN_SPI_MISO,PIN_SPI_MOSI);
 mounted=SD.begin(PIN_SD_CS,SPI,8000000);
 reader.PCD_Init();reader.PCD_SetAntennaGain(MFRC522::RxGain_max);
 delay(50);
 out.setPins(PIN_I2S_BCLK,PIN_I2S_LRC,PIN_I2S_DOUT);
 Serial.printf("I2S=%d\n",out.begin(I2S_MODE_STD,44100,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO));
 status();
}
void loop(){
 static int last=-1,btn=-1;
 static String seen;
 static unsigned stamp=0;
 if(Serial.available()){
  String s=Serial.readStringUntil('\n'); s.trim();
  if(s=="info")status();
  if(s=="tone"){
   for(int k=0;k<3;++k){
    int16_t buf[256];
    for(int i=0;i<120;++i){
     for(int j=0;j<128;j++){
      int n=i*128+j;
      buf[j*2]=buf[j*2+1]=2400*sin(n*(k==0?523:k==1?659:784)*2*PI/44100)*sin(PI*n/15360);
     }
     out.write((uint8_t*)buf,sizeof(buf));
    }
   }
   Serial.println("TONE END");
  }
 }
 int a=analogRead(PIN_POT_VOL),b=digitalRead(PIN_BTN_PLAY);
 if(abs(last-a)>75||btn!=b){Serial.printf("ADC=%d BTN=%d\n",a,b);last=a;btn=b;}
 byte atqa[2],len=2;
 if(reader.PICC_WakeupA(atqa,&len)==MFRC522::STATUS_OK && reader.PICC_ReadCardSerial()){
  String uid;
  for(byte i=0;i<reader.uid.size;i++){char v[3];snprintf(v,3,"%02X",reader.uid.uidByte[i]);uid+=v;}
  reader.PICC_HaltA();
  if(uid!=seen){
  Serial.println("UID "+uid);seen=uid;
  digitalWrite(PIN_LED_G,HIGH);
  digitalWrite(PIN_LED_B,HIGH);
  for(int i=0;i<60;i++){
    int16_t buf[256];
    for(int j=0;j<128;j++){
     int n=i*128+j;
     buf[2*j]=buf[2*j+1]=3800*sin(n*784*2*PI/44100)*sin(PI*n/7680);
    }
    out.write((uint8_t*)buf,sizeof(buf));
  }
 }
  stamp=millis();
 }else if(millis()-stamp>450){seen="";digitalWrite(PIN_LED_G,LOW);digitalWrite(PIN_LED_B,LOW);}
 delay(55);
}

