from pathlib import Path
import sys,os,subprocess,re
from concurrent.futures import ThreadPoolExecutor
root=Path('qa')
names=['amain','genfarm','dfarm','ffarm','cowman','rodeo','carnival','alien']
pre='w90 1 1 32 32 1 1 w220 '
def play(j):
 song=names[j-1];out=root/('loop'+song)
 # Pause simulation, stop the title, then select one already-converted song
 # in the emulator. No test keys or code changes in the production ROM.
 cmd=pre+'8 64 16 16 1 128 128 1 s0 w20 s%d w4090'%j
 env=dict(os.environ)
 subprocess.run(['qa/mix103','field.gba',str(out),*cmd.split()],env=env,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
def check():
 ticks=list(map(int,re.search(r'songTicks\[\]=\{(.*?)\}',Path('audio.h').read_text())[1].split(',')))
 add=list(map(int,re.search(r'songOffset\[\]=\{(.*?)\}',Path('audio.h').read_text())[1].split(',')))
 for i,song in enumerate(names):
  path=root/('loop'+song+'.csv')
  last=0;start=None;clock=[];loops=[];over=[];maximum=0;final=0
  for row in path.read_text().splitlines():
   fr,samp,s,m,r,x,ae,be,a,b,base=map(int,row.split(','))
   if fr<901 or not be or not s:continue
   assert s==i+1,(song,fr,s)
   pos=b-add[i]
   assert 0<=pos<ticks[i]+4090
   if not start or pos<last:
    if start:loops.append(fr-start)
    start=fr
    clock.append((samp*.5-pos)/16384.)
   last=pos;maximum=max(pos,maximum);final=fr
  assert loops and max(abs((x-y)-ticks[i]/16384.) for x,y in zip(clock[1:],clock))<0.012,(song,loops,clock)
  print('%-9s %.4f s data | %.4f s mGBA | %d full loops | overread 0'%(song,ticks[i]/16384.,clock[1]-clock[0],len(loops)))
if not sys.argv[1:]:
 with ThreadPoolExecutor(3) as pool:list(pool.map(play,range(1,9)))
check()
