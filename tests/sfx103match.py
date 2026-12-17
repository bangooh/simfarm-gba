"""Run from r103 with T set to a scratch dir containing the DOS probe captures.
Inputs remain local. Only print compact labels and correlation coefficients.
"""
import csv,ctypes as c,sys,os,subprocess
from array import array
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from read import files
T=Path(os.environ['T'])
so=T/'similarity.so'
if not so.exists():
 subprocess.run(['cc','-shared','-fPIC','-O3','-ffast-math','-o',str(so),str(Path(__file__).with_suffix('.c')),'-lm'],check=True)
core=c.CDLL(str(so)).sfx103match
core.argtypes=[c.c_void_p,c.c_void_p,c.c_int,c.c_int,c.c_int,c.POINTER(c.c_int)]
core.restype=c.c_double
def voc(b):
 raw=b[32:30+int.from_bytes(b[27:30],'little')]
 scale=48000*(256-b[30])/1_000_000
 d=array('h',((raw[int(i/scale)]-128)*256 for i in range(min(5400,int(len(raw)*scale)))))
 start=max(range(0,len(d)-1560,120),key=lambda j:sum(x*x for x in d[j:j+1560]))
 return start,d[start:start+1560]
refs={k[:-4]:voc(b)for k,b in files.items() if k.endswith('.voc')}
def matches(w,start,end):
 for name,(offset,r)in refs.items():
  begin=max(0,start+offset); stop=min(len(w)-len(r),end+offset)
  best=c.c_int()
  if stop>begin:
   score=core(w.buffer_info()[0],r.buffer_info()[0],begin,stop,len(r),c.byref(best))
   yield score,name,best.value-offset
def inspect(root,ev=None):
 w=array('h',(root/'out.pcm').read_bytes())
 starts={};total=0
 for row in csv.DictReader((root/'frames.csv').open()):
  f=int(row['frame'])
  if f>=780: starts[f]=total;total+=int(row['samples'])
 if ev is None:ev=[tuple(map(int,r))for r in list(csv.reader((root/'events.csv').open()))[1:]]
 for pt,up,x,y in ev:
  start=starts[pt]
  end=starts.get(up+11,len(w))
  candidates=sorted(matches(w,start,end),reverse=True)
  score,n,at=candidates[0]
  peak=max(map(abs,w[start:end]))
  print(f'{root.name:12} {pt:4} {x:3} {y:3}  {peak:5} {n if score>=.80 else "-":10} {score:.3f} {(at-start)/800.8:5.1f} {n if score<.80 else candidates[1][1]}',flush=True)
if __name__=='__main__':
 for n in sys.argv[1:]:inspect(T/n)
