"""Original short pieces for SoundKeeper. Render with ffmpeg."""
from array import array
from math import pi,sin,exp
from pathlib import Path
import subprocess,json,random
root=Path(__file__).resolve().parents[1]/'catalog'
root.mkdir(exist_ok=True)
scores=[
 ('雨后的校园','下雨 雨后 校园 学校 杭州 清新 钢琴 回忆 骑车 放学 安静 雨天',88,[0,7,9,5],[76,79,83,81,79,74,72,74,76,74,71,69,67,72,76,74],4),
 ('沿海骑行','海边 骑行 夏日 开心 阳光 运动 跑步 清晨 海风 旅行 轻快',118,[5,7,4,9],[67,69,72,76,74,71,67,64,67,71,76,79,81,76,72,69],5),
 ('晚安星星','深夜 睡觉 夜晚 温柔 睡前 摇篮曲 音乐盒 星空 放松 晚安',106,[0,5,7,0],[84,79,76,79,81,77,72,77,79,74,71,74,76,72,67,72],1),
 ('月台来信','告别 思念 想家 难过 伤心 车站 黄昏 孤独 悲伤 怀念',73,[9,4,5,0],[69,72,76,83,79,76,71,67,65,69,72,76,79,76,72,67],2),
 ('周末咖啡','咖啡 周末 学习 工作 读书 舒服 下午 慵懒 爵士 轻松',105,[2,7,0,9],[65,69,72,76,77,74,71,69,71,72,76,79,83,81,76,72],3),
 ('日出列车','日出 早上 通勤 快乐 欢快 兴奋 活力 出发 热血 加油',126,[0,4,5,7],[72,76,79,84,83,79,76,71,72,77,81,84,86,83,79,74],3)]
R=22050
cache={}
def note(p,timbre):
 if (p,timbre) in cache:return cache[p,timbre]
 k=2*pi*440*2**((p-69)/12)/R
 a=array('f')
 for i in range(int(1.8*R)):
  t=i/R
  a.append((sin(i*k)+.31*sin(i*k*2.003)*exp(-t*5)+.16*sin(i*k*(3 if timbre==0 else 4.15))*exp(-t*7))*exp(-t*(3+timbre))*min(1,t*200))
 cache[p,timbre]=a
 return a
def render(idx,s):
 title,_,tempo,roots,mel,reps=s
 beat=60/tempo
 y=array('f',[0])*int(R*(16*reps*beat+1.2))
 def add(t,p,v,b=0):
  offset=int(t*beat*R)
  a=note(p,b)
  for i in range(min(len(a),len(y)-offset)):y[offset+i]+=v*a[i]
  echo=offset+int(.35*beat*R)
  for i in range(min(len(a)//2,len(y)-echo)):y[echo+i]+=.15*v*a[i]
 for j in range(reps*4):
  r=roots[j%4]+48
  chord=[r,r+7,r+(15 if r%12 in (2,4,9) else 16),r+19]
  add(j*4,r-12,.38)
  for n in range(8):
   add(j*4+n/2,chord[[0,1,2,1,3,2,1,2][n]],.19 if n%2 else .24,1)
  for n in range(4):
   m=mel[j%4*4+n]
   add(j*4+n,m,.5,idx%3)
   if j//4%2 and n%2:add(j*4+n+.5,m-12,.26)
 amp=24500/max(map(abs,y))
 data=array('h',(int(v*amp*min(1,(len(y)-i)/R)) for i,v in enumerate(y)))
 subprocess.run(['ffmpeg','-loglevel','error','-y','-f','s16le','-ar',str(R),'-ac','1','-i','pipe:0','-ar','44100','-ac','2','-b:a','128k','-write_xing','0','-map_metadata','-1',str(root/f'{idx}.mp3')],input=data.tobytes(),check=True)
 print(title,len(y)/R)
if __name__=='__main__':
 for i,s in enumerate(scores):render(i,s)
 (root/'songs.json').write_text(json.dumps([dict(id=i,title=s[0],tags=s[1],artist='记忆刻录小乐队') for i,s in enumerate(scores)],ensure_ascii=False,indent=2),'utf8')

