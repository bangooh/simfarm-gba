from pathlib import Path
import re,sys
ver=sys.argv[1]
def bank(addr):
 text=Path('../r102/audio.h' if ver=='102' else 'audio.h').read_text()
 return list(map(int,re.search(addr+r'Offset\[\]=\{(.*?)\}',text)[1].split(',')))
songs,fx=bank('song'),bank('fx')
ends=songs[1:]+[fx[0]]
fends=fx[1:]+[Path('audio.bin').stat().st_size]
def read(n):
 high=[-10**8]*8;sbad=fbad=0;worst=0;per={};spans=[]
 for row in Path('qa/'+n+ver+'.csv').read_text().splitlines():
  fr,samp,s,m,r,x,ae,be,a,b,base=map(int,row.split(','))
  if be and 0<s<=8:
   end=ends[s-1];high[s-1]=max(high[s-1],b-end)
   if b>end:sbad+=1
   if not spans or b<spans[-1][2] or s!=spans[-1][3]:spans.append([fr,fr,b,s])
   spans[-1][1:3]=[fr,b]
  if ae and base in fx:
   idx=fx.index(base)
   if a>fends[idx]:fbad+=1;worst=max(worst,a-fends[idx])
   per[idx+1]=max(per.get(idx+1,0),a-base)
 print(n,[(i+1,x)for i,x in enumerate(high)if x>-100000000], 'BGM bad frames',sbad,'FX bad frames',fbad,'FX over',worst, 'spans',spans[:6],'effects',str(per)[:105])
 return sbad+fbad
bad=sum(read(n)for n in sys.argv[2:] or ['map','title','play','market','pause'])
if ver!='102':assert not bad
