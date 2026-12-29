#pragma once
File track;
HMP3Decoder decoder=nullptr;
int16_t pcm[2304];
uint8_t *input=nullptr;
int left=0,bad=0,rate=44100;
uint32_t frames=0,drops=0;
float gain=0;
bool streaming=false,btReady=false;
volatile bool btMode=false,btConnected=false,btAudio=false,remote=false,btChime=false;
volatile int btRate=44100;
esp_bd_addr_t peer;
float btGain=0;
StreamBufferHandle_t btRing=nullptr;
TaskHandle_t btTask=nullptr;
volatile bool btTaskRun=false;
unsigned btChimeAt=0;
void cancelPending();
void fail(String);
void startWifi();
void suspendWifi(){
 MDNS.end();web.stop();WiFi.mode(WIFI_OFF);delay(160);
 Serial.printf("WiFi suspended for classic BT heap=%u\n",ESP.getFreeHeap());
}
void soundEnd(){
 if(i2sMux)xSemaphoreTake(i2sMux,pdMS_TO_TICKS(50));
 if(i2sTx){i2s_channel_disable(i2sTx);i2s_del_channel(i2sTx);i2sTx=nullptr;}
 if(i2sMux)xSemaphoreGive(i2sMux);
}
bool soundBegin(uint32_t hz,uint32_t descNum=8,uint32_t frameNum=512){
 if(i2sMux)xSemaphoreTake(i2sMux,pdMS_TO_TICKS(50));
 i2s_chan_config_t cfg=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
 cfg.dma_desc_num=descNum;cfg.dma_frame_num=frameNum;cfg.auto_clear=true;
 bool ok=i2s_new_channel(&cfg,&i2sTx,nullptr)==ESP_OK;
 if(ok){
  i2s_std_config_t std={
   .clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(hz),
   .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO),
   .gpio_cfg={.mclk=I2S_GPIO_UNUSED,.bclk=(gpio_num_t)PIN_I2S_BCLK,.ws=(gpio_num_t)PIN_I2S_LRC,.dout=(gpio_num_t)PIN_I2S_DOUT,.din=I2S_GPIO_UNUSED,.invert_flags={false,false,false}}
  };
  ok=i2s_channel_init_std_mode(i2sTx,&std)==ESP_OK&&i2s_channel_enable(i2sTx)==ESP_OK;
  if(!ok&&i2sTx){i2s_del_channel(i2sTx);i2sTx=nullptr;}
 }
 if(ok)rate=hz;
 if(i2sMux)xSemaphoreGive(i2sMux);
 return ok;
}
bool soundSetRateUnlocked(uint32_t hz){
 if(!i2sTx)return false;
 i2s_std_clk_config_t clk=I2S_STD_CLK_DEFAULT_CONFIG(hz);
 if(i2s_channel_disable(i2sTx)!=ESP_OK)return false;
 bool ok=i2s_channel_reconfig_std_clock(i2sTx,&clk)==ESP_OK;
 if(i2s_channel_enable(i2sTx)!=ESP_OK)return false;
 if(ok)rate=hz;
 return ok;
}
bool soundSetRate(uint32_t hz){
 if(i2sMux&&xSemaphoreTake(i2sMux,pdMS_TO_TICKS(50))!=pdTRUE)return false;
 bool ok=soundSetRateUnlocked(hz);
 if(i2sMux)xSemaphoreGive(i2sMux);
 return ok;
}
size_t soundWrite(const void *buf,size_t len){
 size_t wrote=0;
 if(i2sMux&&xSemaphoreTake(i2sMux,pdMS_TO_TICKS(50))!=pdTRUE)return 0;
 if(i2sTx)i2s_channel_write(i2sTx,buf,len,&wrote,200);
 if(i2sMux)xSemaphoreGive(i2sMux);
 return wrote;
}
void output(int count,int channels,int hz){
 if(rate!=hz){
  if(!soundSetRate(hz)){fail("I2S");return;}
 }
 if(channels==1)for(int i=count-1;i>=0;i--)pcm[2*i]=pcm[2*i+1]=pcm[i];
 float v=volume*.01f,target=.64f*v*v;
 float step=(target-gain)/float(min(count,hz/50));
 for(int i=0;i<count;i++){
  if(frames+i<hz*15/100)gain=target*(frames+i)/(hz*.15f);
  else if(i<min(count,hz/50))gain=constrain(gain+step,0.f,.64f);
  int mono=(int(pcm[i*2])+pcm[i*2+1])/2;
  pcm[i*2]=pcm[i*2+1]=int16_t(mono*gain);
 }
 gain=target;
 if(soundWrite(pcm,count*4)!=count*4)drops++;
 frames+=count;
}
void btEvent(esp_a2d_cb_event_t e,esp_a2d_cb_param_t *p){
 if(e==ESP_A2D_CONNECTION_STATE_EVT){
  Serial.printf("BT conn=%d heap=%u\n",p->conn_stat.state,ESP.getFreeHeap());
  if(p->conn_stat.state==ESP_A2D_CONNECTION_STATE_CONNECTED){
   if(!btMode){esp_a2d_sink_disconnect(p->conn_stat.remote_bda);return;}
   memcpy(peer,p->conn_stat.remote_bda,6);btConnected=true;btChime=true;btChimeAt=millis();btGain=0;
   esp_bt_gap_set_scan_mode(ESP_BT_NON_CONNECTABLE,ESP_BT_NON_DISCOVERABLE);
  }else if(p->conn_stat.state==ESP_A2D_CONNECTION_STATE_DISCONNECTED){
   btConnected=false;btAudio=false;btChime=false;
   if(btMode)esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE,ESP_BT_GENERAL_DISCOVERABLE);
  }
 }else if(e==ESP_A2D_AUDIO_STATE_EVT){
  bool started=btMode&&p->audio_stat.state==ESP_A2D_AUDIO_STATE_STARTED;
  if(started)btGain=0;
  btAudio=started;
  Serial.printf("BT audio=%d rate=%d\n",p->audio_stat.state,btRate);
 }else if(e==ESP_A2D_AUDIO_CFG_EVT){
  btRate=(p->audio_cfg.mcc.cie.sbc[0]&16)?48000:44100;
  Serial.printf("BT cfg rate=%d\n",btRate);
 }
}
void btI2sTask(void*){
 int16_t buf[256];
 while(btTaskRun){
  if(!btMode||!btAudio||!btRing){vTaskDelay(pdMS_TO_TICKS(5));continue;}
  size_t n=xStreamBufferReceive(btRing,buf,sizeof(buf),pdMS_TO_TICKS(20));
  if(n<4)continue;
  if(!i2sTx||!i2sMux||xSemaphoreTake(i2sMux,pdMS_TO_TICKS(50))!=pdTRUE){drops++;continue;}
  if(rate!=btRate)soundSetRateUnlocked(btRate);
  uint32_t cnt=n/4;
  float v=volume*.01f,target=.64f*v*v;
  for(uint32_t i=0;i<cnt;i++){
   btGain+=constrain(target-btGain,-0.002f,0.002f);
   int mono=(int(buf[i*2])+buf[i*2+1])/2;
   buf[i*2]=buf[i*2+1]=int16_t(mono*btGain);
  }
  size_t wrote=0;
  i2s_channel_write(i2sTx,buf,cnt*4,&wrote,50);
  frames+=cnt;
  if(wrote!=cnt*4)drops++;
  xSemaphoreGive(i2sMux);
 }
 btTask=nullptr;
 vTaskDelete(nullptr);
}
void btData(const uint8_t *b,uint32_t n){
 if(!btMode||!btAudio||!btRing||!n)return;
 if(xStreamBufferSend(btRing,b,n,0)<n)drops++;
}
void avEvent(esp_avrc_ct_cb_event_t e,esp_avrc_ct_cb_param_t *p){
 if(e==ESP_AVRC_CT_CONNECTION_STATE_EVT)remote=p->conn_stat.connected;
}
bool startBt(){
 if(!btReady){
  suspendWifi();
  soundEnd();
  if(!soundBegin(44100,6,240))return false;
  Serial.printf("BT init heap %u\n",ESP.getFreeHeap());
  if(!btRing)btRing=xStreamBufferCreate(8192,1);
  if(!btRing||!btStartMode(BT_MODE_CLASSIC_BT))return false;
  Serial.printf("BT controller heap %u\n",ESP.getFreeHeap());
  if(esp_bluedroid_get_status()==ESP_BLUEDROID_STATUS_UNINITIALIZED&&esp_bluedroid_init()!=ESP_OK)return false;
  if(esp_bluedroid_get_status()==ESP_BLUEDROID_STATUS_INITIALIZED&&esp_bluedroid_enable()!=ESP_OK)return false;
  Serial.printf("BT host heap %u\n",ESP.getFreeHeap());
  esp_bt_gap_set_device_name(device);
  esp_bt_cod_t cod={};
  cod.major=ESP_BT_COD_MAJOR_DEV_AV;
  cod.minor=0x05;
  cod.service=ESP_BT_COD_SRVC_AUDIO|ESP_BT_COD_SRVC_RENDERING;
  esp_bt_gap_set_cod(cod,ESP_BT_INIT_COD);
  esp_avrc_ct_init();esp_avrc_ct_register_callback(avEvent);
  if(esp_a2d_register_callback(btEvent)||esp_a2d_sink_register_data_callback(btData)||esp_a2d_sink_init())return false;
  btTaskRun=true;
  if(!btTask&&xTaskCreatePinnedToCore(btI2sTask,"bti2s",2560,nullptr,5,&btTask,1)!=pdPASS)return false;
  delay(120);
  btReady=true;
 }
 if(!btConnected&&esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE,ESP_BT_GENERAL_DISCOVERABLE)!=ESP_OK)return false;
 return true;
}
void endBt(){
 btMode=false;btAudio=false;btChime=false;
 if(btReady){
  esp_bt_gap_set_scan_mode(ESP_BT_NON_CONNECTABLE,ESP_BT_NON_DISCOVERABLE);
  if(btConnected){esp_a2d_sink_disconnect(peer);delay(200);}
  esp_a2d_sink_deinit();esp_avrc_ct_deinit();delay(180);
 }
 btTaskRun=false;
 for(int i=0;i<40&&btTask;i++)delay(10);
 if(esp_bluedroid_get_status()==ESP_BLUEDROID_STATUS_ENABLED)esp_bluedroid_disable();
 if(esp_bluedroid_get_status()==ESP_BLUEDROID_STATUS_INITIALIZED)esp_bluedroid_deinit();
 if(btStarted())btStop();
 btReady=btConnected=remote=false;
 if(btRing){vStreamBufferDelete(btRing);btRing=nullptr;}
 soundEnd();soundBegin(44100,8,512);
 startWifi();
}
void releaseTrack(){
 if(track)track.close();
 if(decoder){MP3FreeDecoder(decoder);decoder=nullptr;}
 if(input){free(input);input=nullptr;}
 left=bad=0;
}
void stopSource(){
 if(btMode)endBt();
 releaseTrack();slot=-1;title="";activePath="";state=READY;frames=0;gain=0;gen++;
}
void fail(String reason){cancelPending();stopSource();fatal=reason;blink(reason);}
bool checkVolume(){
 File f=SD.open(cfg);
 if(!f||f.read()<0){fail("SD_UNAVAILABLE");return false;}
 return true;
}
// Skip ID3v2 artwork and require two adjacent MPEG-1 Layer III frames.
bool locate(File &f){
 if(!f||f.isDirectory()||f.size()<100)return false;
 uint8_t h[10];if(f.read(h,10)!=10)return false;
 size_t pos=memcmp(h,"ID3",3)?0:10+((h[6]&127)<<21)+((h[7]&127)<<14)+((h[8]&127)<<7)+(h[9]&127);
 if(pos>=f.size()||!f.seek(pos))return false;
 uint8_t buf[512];
 int bytes=f.read(buf,sizeof(buf));
 const int kb[]={0,32,40,48,56,64,80,96,112,128,160,192,224,256,320,0};
 for(int i=0;i+4<=bytes;i++){
  if(buf[i]!=255||(buf[i+1]&254)!=250)continue;
  int b=buf[i+2],sr=(b>>2)&3;
  if(sr>1||!kb[b>>4])continue;
  unsigned next=pos+i+144000*kb[b>>4]/(sr?48000:44100)+((b>>1)&1);
  if(next+4<f.size()&&f.seek(next)&&f.read()==255&&(f.read()&254)==250)return f.seek(pos+i);
 }
 return false;
}
bool startFile(int index,String path,String name){
 File f=SD.open(path);
 if(!locate(f)){if(checkVolume())blink("FILE_MISSING_OR_INVALID");return false;}
 if(btMode)endBt();
 cancelPending();stopSource();
 HMP3Decoder next=MP3InitDecoder();
 uint8_t *buf=(uint8_t*)malloc(4096);
 if(!next||!buf){if(next)MP3FreeDecoder(next);if(buf)free(buf);f.close();blink("NO_DECODER_MEMORY");return false;}
 decoder=next;input=buf;track=f;slot=index;activePath=path;title=name;state=PLAYING;
 Serial.printf("START %c %s\n",'A'+slot,title.c_str());blink();return true;
}
void press(){
 if(btMode){
  if(!remote||!btConnected){blink("PHONE_CONTROL");return;}
  uint8_t k=btAudio?ESP_AVRC_PT_CMD_PAUSE:ESP_AVRC_PT_CMD_PLAY;
  esp_avrc_ct_send_passthrough_cmd(0,k,ESP_AVRC_PT_CMD_STATE_PRESSED);
  esp_avrc_ct_send_passthrough_cmd(1,k,ESP_AVRC_PT_CMD_STATE_RELEASED);
 }else if(state==PLAYING)state=PAUSED;
 else if(state==PAUSED)state=PLAYING;
 else if(state==ENDED)startFile(slot,activePath,title);
 Serial.printf("KEY %s %u\n",statuses[state],frames);
}
void audioTick(){
 if(btMode){
  state=btAudio?PLAYING:(btConnected&&frames?PAUSED:READY);
  return;
 }
 if(state!=PLAYING||!decoder||!input)return;
 if(left<1800&&track.available()){
  int n=track.read(input+left,4096-left);
  if(n<=0){if(checkVolume()){stopSource();blink("READ_FAILED");}return;}
  left+=n;
 }
 int pos=MP3FindSyncWord(input,left);
 if(pos<0||left-pos<4){
  if(track.available()){input[0]=left?input[left-1]:0;left=1;bad++;}
  else if(frames&&bad<3){releaseTrack();state=ENDED;Serial.printf("ENDED %u frames\n",frames);return;}
  else bad=10;
 }else{
  uint8_t *p=input+pos;int remain=left-pos;
  int err=MP3Decode(decoder,&p,&remain,pcm,0);
  if(!err){
   MP3FrameInfo info;MP3GetLastFrameInfo(decoder,&info);
   if((info.samprate==44100||info.samprate==48000)&&info.nChans>=1&&info.nChans<=2){
    bad=0;output(info.outputSamps/info.nChans,info.nChans,info.samprate);
   }else bad=10;
  }else bad++;
  if(remain>=left-pos){p++;remain--;}
  left=max(0,remain);memmove(input,p,left);
 }
 if(bad>8){stopSource();blink("DECODE_FAILED");}
}
