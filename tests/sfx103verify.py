"""Check the compact capture log and the supplied DOS executable. Host only."""
import hashlib, os, sys, zipfile
from pathlib import Path
from collections import Counter, defaultdict
here=Path(__file__).resolve().parent
archive=Path(sys.argv[1]) if len(sys.argv)>1 else here.parent/'dos.zip'
with zipfile.ZipFile(archive) as z:
 exe=z.read('SimFarm/SIMFARM.EXE')
def word(i):
 return int.from_bytes(exe[i:i+2],'little')
def far(i):
 assert exe[i]==0x9a
 return word(8)*16+16*word(i+3)+word(i+1)
def near(i):
 assert exe[i]==0xe8
 return i+3+int.from_bytes(exe[i+1:i+3],'little',signed=True)
assert hashlib.sha256(exe).hexdigest()=='8b86a2d3d07e0b6f77ce491e27e538feeccf5d1af149f42bc0f6a0631c3e58ce'
assert far(0xc16b)==0x82a0 and exe[0xc171]==127 and exe[0xc173]==75
assert far(0xc179)==near(0x11c3c)==0x135f8 and word(0x11c26)==640
for offset,species in [(0x1361f,'cow%d'),(0x1363f,'pig'),(0x1364f,'sheep%d'),(0x13655,'horse1')]:
 assert exe[offset]==0x68
 address=0x846f0+word(offset+1)
 assert exe[address:].startswith((species+'.voc').encode()+b'\0')
assert far(0x13614)==far(0x13644)==0x824d
assert word(0x1361a)==word(0x1364a)==1
print('DOS animal calls, trigger, four species and two voice variants verified')
expected=[]
for case in (here/'sfx103cases.txt').read_text().splitlines():
 name,*points=case.split(':')
 for i,xy in enumerate(points):
  x,y=map(int,xy.split(','));expected.append((name,915+61*i,x,y))
results=defaultdict(list)
lines=(here/'sfx103results.txt').read_text().splitlines()
assert len(lines)==len(expected)
for line,event in zip(lines,expected):
 name,frame,x,y,peak,fx,score,dt,other=line.split()
 assert (name,int(frame),int(x),int(y))==event
 assert (fx!='-')==(float(score)>=0.8)
 results[name].append(fx)
assert results['icon']==['click']*9
assert results['closers']==['click']*13+['compbeep']+['click']*2
assert results['sell']==['click']*8
assert results['evalX']==['click']*2
assert results['market'][1:6]==['click']*3+['-']*2
assert results['map'][1:6]==['click']*4+['-']
assert results['truck'][5:9]==['uhoh','plopitem','plopitem','-']
assert results['tractor'][3:7]==['plopitem']*3+['-']
assert results['seed']==results['supply']==['click']*3+['uhoh','plopitem','plopitem','-']
for animal in ['cow','horse','pig','sheep']:
 assert results[animal+'Inspect'][-5:]==['plopitem','click','-','-','-']
for role in ['road','ditch','fence']:
 assert results[role]==['click','ploptool','uhoh','ploptool','uhoh']
print(len(results),'SCEN0 replays,',len(lines),'pointer presses,',dict(Counter(v for group in results.values()for v in group)))
