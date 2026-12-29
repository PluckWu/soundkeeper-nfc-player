#pragma once
struct LocalSong{int id;const char *title,*artist,*tags,*file;};
const LocalSong localSongs[6]={
 {0,"雨后的校园","记忆刻录小乐队","下雨 雨后 校园 学校 杭州 清新 钢琴 回忆 骑车 放学 安静 雨天","/.sk-f5e06f49fefe2cd5.mp3"},
 {1,"沿海骑行","记忆刻录小乐队","海边 骑行 夏日 开心 阳光 运动 跑步 清晨 海风 旅行 轻快","/.sk-92150fb7f2cbe88f.mp3"},
 {2,"晚安星星","记忆刻录小乐队","深夜 睡觉 夜晚 温柔 睡前 摇篮曲 音乐盒 星空 放松 晚安","/.sk-8cdc528af3d671e2.mp3"},
 {3,"月台来信","记忆刻录小乐队","告别 思念 想家 难过 伤心 车站 黄昏 孤独 悲伤 怀念","/.sk-0989e2cb546eb2f3.mp3"},
 {4,"周末咖啡","记忆刻录小乐队","咖啡 周末 学习 工作 读书 舒服 下午 慵懒 爵士 轻松","/.sk-3a4adbb4813283e5.mp3"},
 {5,"日出列车","记忆刻录小乐队","日出 早上 通勤 快乐 欢快 兴奋 活力 出发 热血 加油","/.sk-a87dc7c7373b7a56.mp3"}
};
WiFiClient client;
File cache;
String netFile,netTitle,result,netError,headers,lastQuery;
int content=-1,got=0,choice=-1;
unsigned sent;
bool loading=false,fetchSong=false;
struct SdTrack{String path,name;int score;};
int scanSdTracks(SdTrack *out,int limit){
 int cnt=0;
 for(auto dirPath:{"/","/music","/recordings"}){
  File dir=SD.open(dirPath);
  if(!dir)continue;
  for(File f=dir.openNextFile();f&&cnt<limit;f=dir.openNextFile()){
   if(!f.isDirectory()){
    String p=f.path();
    if(pathOk(p)){
     int slash=p.lastIndexOf('/');
     String base=slash>=0?p.substring(slash+1):p;
     if(base.length()>4)base.remove(base.length()-4);
     out[cnt++]={p,base,0};
    }
   }
   f.close();
  }
  dir.close();
 }
 return cnt;
}
int scoreSdTrack(const String &name,const String &qLower){
 if(!qLower.length())return 0;
 if(qLower=="*"||qLower=="全部"||qLower=="曲库"||qLower=="所有")return 5;
 String nl=name;nl.toLowerCase();
 int sc=0;
 if(nl.indexOf(qLower)>=0||qLower.indexOf(nl)>=0)sc+=200;
 int start=0;
 for(size_t i=0;i<=nl.length();i++){
  char c=i<nl.length()?nl[i]:' ';
  if(c==' '||c=='-'||c=='_'||c=='/'||c=='('||c==')'||c=='.'){
   if(i>size_t(start)){
    String tok=nl.substring(start,i);
    if(tok.length()>=2&&qLower.indexOf(tok)>=0)sc+=40;
   }
   start=i+1;
  }
 }
 static const char *stops[]={"的","了","在","是","我","你","他","与","和","一","不","有","这","那","想","听","歌","首"};
 for(size_t i=0;i<nl.length();){
  if((uint8_t(nl[i])&0xF0)==0xE0&&i+2<nl.length()){
   String ch=nl.substring(i,i+3);
   bool stop=false;
   for(auto st:stops)if(ch==st){stop=true;break;}
   if(!stop&&qLower.indexOf(ch)>=0)sc+=15;
   i+=3;
  }else i++;
 }
 return sc;
}
int sortSdMatches(SdTrack *tracks,int sdCount,const String &qLower,int *order){
 int cnt=0;
 for(int i=0;i<sdCount;i++){
  tracks[i].score=scoreSdTrack(tracks[i].name,qLower);
  if(tracks[i].score>0)order[cnt++]=i;
 }
 for(int i=0;i<cnt;i++)for(int j=i+1;j<cnt;j++){
  if(tracks[order[j]].score>tracks[order[i]].score){int tmp=order[i];order[i]=order[j];order[j]=tmp;}
 }
 return cnt;
}
bool isExactDemoTitle(const String &qLower){
 for(int i=0;i<6;i++){
  String t=localSongs[i].title;t.toLowerCase();
  if(qLower==t)return true;
 }
 return false;
}
int pickSdByMood(const SdTrack *tracks,int cnt,const String &qLower){
 uint32_t h=2166136261u;
 for(size_t i=0;i<qLower.length();i++){h^=uint8_t(qLower[i]);h*=16777619u;}
 int idx=int(h%uint32_t(cnt));
 if(cnt>1&&tracks[idx].path==activePath)idx=(idx+1)%cnt;
 return idx;
}
void addSdItem(cJSON *arr,const SdTrack &t){
 auto o=cJSON_CreateObject();
 cJSON_AddNumberToObject(o,"id",-1);
 cJSON_AddStringToObject(o,"title",t.name.c_str());
 cJSON_AddStringToObject(o,"artist","SD 曲库");
 cJSON_AddStringToObject(o,"file",t.path.c_str());
 cJSON_AddItemToArray(arr,o);
}
String buildSdListJson(int maxItems=12){
 SdTrack tracks[32];
 int sdCount=scanSdTracks(tracks,32);
 if(!sdCount)return "";
 auto arr=cJSON_CreateArray();
 for(int i=0;i<sdCount&&i<maxItems;i++)addSdItem(arr,tracks[i]);
 return encode(arr);
}
bool localSearch(String term,bool magic){
 netError="";loading=false;
 String q=term;q.trim();q.toLowerCase();
 if(!q.length()){netError="请输入关键词";result="";return false;}
 SdTrack tracks[32];int sdOrder[32]={};
 int sdCount=scanSdTracks(tracks,32);
 int sdMatched=sortSdMatches(tracks,sdCount,q,sdOrder);
 int scores[6]={},order[6]={},cnt=0;
 for(int i=0;i<6;i++){
  if(!SD.exists(localSongs[i].file))continue;
  String t=localSongs[i].title;t.toLowerCase();
  String a=localSongs[i].artist;a.toLowerCase();
  int sc=0;
  if(t.indexOf(q)>=0||q.indexOf(t)>=0)sc+=100;
  if(a.indexOf(q)>=0||q.indexOf(a)>=0)sc+=10;
  String tags=localSongs[i].tags;
  for(int st=0;st<tags.length();){
   int sp=tags.indexOf(' ',st);if(sp<0)sp=tags.length();
   String tag=tags.substring(st,sp);tag.toLowerCase();
   if(tag.length()&&(q.indexOf(tag)>=0||tag.indexOf(q)>=0))sc+=tag.length()*tag.length();
   st=sp+1;
  }
  if(sc>0){scores[i]=sc;order[cnt++]=i;}
 }
 for(int i=0;i<cnt;i++)for(int j=i+1;j<cnt;j++)if(scores[order[j]]>scores[order[i]]){int tmp=order[i];order[i]=order[j];order[j]=tmp;}
 if(magic){
  if(sdMatched>0){
   const auto &best=tracks[sdOrder[0]];
   netTitle=best.name+" · SD 曲库";
   return startFile(pending-'A',best.path,netTitle);
  }
  if(isExactDemoTitle(q)&&cnt>0){
   const auto &b=localSongs[order[0]];
   netTitle=String(b.title)+" · "+b.artist;
   return startFile(pending-'A',b.file,netTitle);
  }
  if(sdCount>0){
   const auto &pick=tracks[pickSdByMood(tracks,sdCount,q)];
   netTitle=pick.name+" · SD 曲库";
   return startFile(pending-'A',pick.path,netTitle);
  }
  if(!cnt){netError="没有匹配的歌曲，换个词试试";result="";return false;}
  const auto &b=localSongs[order[0]];
  netTitle=String(b.title)+" · "+b.artist;
  return startFile(pending-'A',b.file,netTitle);
 }
 if(!sdMatched&&!cnt){netError="没有匹配的歌曲，换个词试试";result="";return false;}
 auto arr=cJSON_CreateArray();
 for(int k=0;k<sdMatched&&cJSON_GetArraySize(arr)<10;k++)addSdItem(arr,tracks[sdOrder[k]]);
 for(int k=0;k<cnt&&cJSON_GetArraySize(arr)<10;k++){
  const auto &s=localSongs[order[k]];
  auto o=cJSON_CreateObject();
  cJSON_AddNumberToObject(o,"id",s.id);
  cJSON_AddStringToObject(o,"title",s.title);
  cJSON_AddStringToObject(o,"artist",s.artist);
  cJSON_AddStringToObject(o,"file",s.file);
  cJSON_AddItemToArray(arr,o);
 }
 result=encode(arr);
 return true;
}
void endRequest(){
 client.stop();if(cache)cache.close();
 loading=false;headers="";content=-1;got=0;
}
void cancelPending(){
 endRequest();pending=0;ack=false;result="";netError="";lastQuery="";
}
void netFail(String message){
 endRequest();netError=message;issued=millis();
}
bool localIp(IPAddress a){
 return a[0]==10||(a[0]==172&&a[1]>=16&&a[1]<32)||(a[0]==192&&a[1]==168);
}
bool requestPC(String term,int id){
 IPAddress ip;
 if(!ip.fromString(pc)||!localIp(ip)){netFail("请先设置电脑曲库地址");return false;}
 if(loading)return false;
 sent=millis();netError="";
 if(!client.connect(ip,8765,650)){netFail("连不上电脑曲库，请检查 Wi-Fi 和服务地址");return false;}
 fetchSong=id>=0;
 String route=String("/") + MUSIC_KEY + "/" + (fetchSong?String(id)+".mp3":String(pending));
 String req=String(fetchSong?"GET ":"POST ")+route+" HTTP/1.0\r\nHost: "+pc+"\r\nConnection: close\r\nContent-Length: "+term.length()+"\r\n\r\n"+term;
 if(client.print(req)!=req.length()){netFail("发送失败");return false;}
 loading=true;choice=id;
 if(fetchSong){
  netFile=activePath=="/.sk-cache-a"?"/.sk-cache-b":"/.sk-cache-a";
  cache=SD.open(netFile,FILE_WRITE);
  if(!cache){netFail("无法写入缓存");return false;}
 }else result="";
 return true;
}
void networkTick(){
 if(!pending)return;
 if(elapsed(heartbeat,15000)||(!ack&&elapsed(issued,10000))||elapsed(issued,120000)){
  cancelPending();blink("PHONE_INACTIVE");return;
 }
 if(!loading)return;
 if(elapsed(sent,15000)){netFail("请求超时，请重试");return;}
 if(!client.available()&&!client.connected()){netFail("传输中断，请重试");return;}
 if(content<0){
  while(client.available()){
   headers+=char(client.read());
   if(headers.length()>768){netFail("响应过长");return;}
   if(!headers.endsWith("\r\n\r\n"))continue;
   headers.toLowerCase();
   int k=headers.indexOf("content-length: ");
   content=k<0?0:headers.substring(k+16).toInt();
   if(headers.indexOf(" 200 ")<0||content<=0||content>(fetchSong?16000000:2400)){
    netFail("曲库拒绝请求或文件过大");return;
   }
   break;
  }
 }
 if(content<0)return;
 uint8_t buf[1024];
 for(int j=0;j<3&&client.available()&&got<content;j++){
  int n=client.read(buf,min(1024,content-got));if(n<=0)break;
  if(fetchSong){
   if(cache.write(buf,n)!=n){netFail("缓存空间不足");return;}
  }else result.concat((const char*)buf,n);
  got+=n;
 }
 if(got!=content)return;
 endRequest();issued=millis();
 if(fetchSong){
  if(!startFile(pending-'A',netFile,netTitle))netFail("无法播放该曲目");
 }else{
  auto pcSongs=cJSON_Parse(result.c_str());
  bool pcArr=cJSON_IsArray(pcSongs);
  int pcCount=pcArr?cJSON_GetArraySize(pcSongs):0;
  String qLower=lastQuery;qLower.trim();qLower.toLowerCase();
  SdTrack tracks[32];int sdOrder[32]={};
  int sdCount=scanSdTracks(tracks,32);
  int sdMatched=sortSdMatches(tracks,sdCount,qLower,sdOrder);
  if(pending=='F'){
   int userPcIdx=-1;
   for(int i=0;i<pcCount;i++){
    auto v=cJSON_GetArrayItem(pcSongs,i);
    if(int(cJSON_GetNumberValue(cJSON_GetObjectItem(v,"id")))>=6){userPcIdx=i;break;}
   }
   if(userPcIdx>=0){
    auto v=cJSON_GetArrayItem(pcSongs,userPcIdx);
    netTitle=field(v,"title")+" · "+field(v,"artist");
    requestPC("",int(cJSON_GetNumberValue(cJSON_GetObjectItem(v,"id"))));
   }else if(sdMatched>0){
    const auto &best=tracks[sdOrder[0]];
    netTitle=best.name+" · SD 曲库";
    if(!startFile(pending-'A',best.path,netTitle))netFail("无法播放该曲目");
   }else if(isExactDemoTitle(qLower)&&pcCount>0){
    auto v=cJSON_GetArrayItem(pcSongs,0);
    netTitle=field(v,"title")+" · "+field(v,"artist");
    requestPC("",int(cJSON_GetNumberValue(cJSON_GetObjectItem(v,"id"))));
   }else if(sdCount>0){
    const auto &pick=tracks[pickSdByMood(tracks,sdCount,qLower)];
    netTitle=pick.name+" · SD 曲库";
    if(!startFile(pending-'A',pick.path,netTitle))netFail("无法播放该曲目");
   }else if(pcCount>0){
    auto v=cJSON_GetArrayItem(pcSongs,0);
    netTitle=field(v,"title")+" · "+field(v,"artist");
    requestPC("",int(cJSON_GetNumberValue(cJSON_GetObjectItem(v,"id"))));
   }else{
    netFail("没有匹配的歌曲，换个词试试");result="";
   }
  }else{
   auto merged=cJSON_CreateArray();
   for(int k=0;k<sdMatched&&cJSON_GetArraySize(merged)<10;k++)addSdItem(merged,tracks[sdOrder[k]]);
   for(int i=0;i<pcCount&&cJSON_GetArraySize(merged)<10;i++){
    auto v=cJSON_GetArrayItem(pcSongs,i);
    if(int(cJSON_GetNumberValue(cJSON_GetObjectItem(v,"id")))>=6)cJSON_AddItemToArray(merged,cJSON_Duplicate(v,true));
   }
   for(int i=0;i<pcCount&&cJSON_GetArraySize(merged)<10;i++){
    auto v=cJSON_GetArrayItem(pcSongs,i);
    if(int(cJSON_GetNumberValue(cJSON_GetObjectItem(v,"id")))<6)cJSON_AddItemToArray(merged,cJSON_Duplicate(v,true));
   }
   if(!cJSON_GetArraySize(merged)){cJSON_Delete(merged);netFail("没有匹配的歌曲，换个词试试");result="";}
   else result=encode(merged);
  }
  cJSON_Delete(pcSongs);
 }
}
