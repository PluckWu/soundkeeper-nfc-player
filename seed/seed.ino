#include <SD.h>
#include <SPI.h>
#include "pins.h"
bool put(const char* name,const uint8_t *data,size_t len){
 Serial.printf("CHECK %s %u\n",name,len);
 bool exists=SD.exists(name);
 const char* temp="/sk-initial.tmp";
 if(!exists){
  if(SD.exists(temp))return false;
  File f=SD.open(temp,FILE_WRITE);
  if(!f)return false;
  for(size_t i=0;i<len;i+=4096){
   size_t n=min((size_t)4096,len-i);
   if(f.write(data+i,n)!=n)return false;
  }
  f.close();
 }
 File f=SD.open(exists?name:temp);
 if(!f||f.size()!=len)return false;
 uint8_t buf[1024];
 for(size_t i=0;i<len;i+=sizeof(buf)){
  size_t n=min(sizeof(buf),len-i);
  if(f.read(buf,n)!=n || memcmp(buf,data+i,n))return false;
 }
 f.close();
 return exists||SD.rename(temp,name);
}
#include "data.h"
void setup(){
 pinMode(PIN_NFC_CS,OUTPUT);digitalWrite(PIN_NFC_CS,HIGH);
 pinMode(PIN_SD_CS,OUTPUT);digitalWrite(PIN_SD_CS,HIGH);
 Serial.begin(115200);
 SPI.begin(PIN_SPI_SCK,PIN_SPI_MISO,PIN_SPI_MOSI);
 bool ok=SD.begin(PIN_SD_CS,SPI,8000000) && (SD.exists("/music")||SD.mkdir("/music")) && provision();
 Serial.println(ok?"SEED OK":"SEED FAILED / CONFLICT");
}
void loop(){delay(200);}
