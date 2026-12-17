"""Replay SCEN0 clicks in a local DOSBox Pure audio probe (48 kHz, left channel).
PROBE is the local recorder binary, DOS the emulator directory with mounted/SimFarm,
T a scratch directory outside the release. A capture records only frames >=780.
"""
import concurrent.futures, os, subprocess, sys
from pathlib import Path
DOS=Path(os.environ['DOS'])
base='245:32:4 360:32:4 440:-2:-64 440:-3:-128 454:-4:1 460:-4:0 492:-2:-90 492:-3:136 514:-4:1 521:-4:0 690:-2:162 690:-3:100 711:-4:1 720:-4:0'
pause='789:-2:-168 789:-3:-572 803:-4:1 820:-1:0 829:-3:128 858:-4:0 893:-1:0'
def replay(line):
 name,*actions=line.split(':')
 args=base.split()
 if name.startswith('live'):
  x,y,t=328,294,789
 else:
  args+=pause.split();x,y,t=160,72,901
 events=[]
 for a in actions:
  u,v=map(int,a.split(','))
  args.extend([f'{t}:-2:{u-x}',f'{t}:-3:{(v-y)*2}',f'{t+14}:-4:1',f'{t+33}:-4:0',f'{t+54}:-1:0'])
  events.append(f'{t+14},{t+33},{u},{v}')
  t+=61;x,y=u,v
 c=Path(os.environ['T'])/name;(c/'sys').mkdir(exist_ok=True,parents=True)
 (c/'events.csv').write_text('press,release,x,y\n'+'\n'.join(events)+'\n')
 env={**os.environ,'DYLD_LIBRARY_PATH':str(DOS),'dosbox_pure_cycles':'7800','dosbox_pure_sblaster_type':'sbpro2'}
 with (c/'frames.csv').open('w') as out,(c/'log').open('w') as err:
  subprocess.run([os.environ['PROBE'],str(DOS/'mounted/SimFarm/SIMFARM.EXE'),str(t+6),'2000',*args],env=env,cwd=c,stdout=out,stderr=err,check=True)
if __name__=='__main__':
 with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(replay,sys.argv[1:]))
