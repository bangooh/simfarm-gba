from reduce21 import *
import re
def palette(f,key):
 line=next(s for s in open(f) if key in s)
 return [tuple(((int(v)>>k)&31)*8 for k in (0,5,10)) for v in re.findall(r'\d+',line.split('={')[1])]
bg=palette('rom.h',' palette[')
obj=palette('db.h',' animalPalette[')
def remap(colors,start):
 @lru_cache(None)
 def find(c):
  return start+min(range(len(colors)),key=lambda i:sum((a-b)**2 for a,b in zip(colors[i],c)))
 return find
color=remap(bg[1:],1);sprite=remap(obj,3)
def mask(i):
 a=planar(files['mskdtile.til'][i*128:],16,16).convert('RGBA')
 a.putdata([(*c[:3],0 if c[:3]==(146,113,57) else 255) for c in a.getdata()])
 return [sprite(c[:3]) if c[3]>=92 else 0 for c in a.resize((8,8),Image.Resampling.LANCZOS).getdata()]
def emit(f,k,data):
 print('static const unsigned char '+k+'[%d][64] __attribute__((aligned(4)))={'%len(data),file=f)
 for row in data:print('{'+','.join(map(str,row))+'},',file=f)
 print('};',file=f)
with open('townart.h','w') as f:
 emit(f,'streetArt',[mask(i) for i in [*range(68,84),*range(89,97)]])
 emit(f,'venueArt',[[color(c) for c in down(planar(files['twnevent.til'][i*128:],16,16),(8,8)).getdata()] for i in range(35,105)])
