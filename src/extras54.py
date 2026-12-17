from townart import *
import json,textwrap
out=open('content54.h','w')
def emit54(t,v):
 print("static const "+t+"="+json.dumps(v).replace('[','{').replace(']','}')+";",file=out)
cards=[]
for k in [1,2,*range(5,9),*range(10,38),*range(40,49)]:
 b=files['card%d.hc'%k]
 lines=[]
 for a in re.findall(b'\x87.{6}([^\x00]*)',b,re.S):
  for s in a.decode('cp437').upper().replace('@','').split('~'):
   lines+=textwrap.wrap(' '.join(s.split()),28)
 assert len(lines)<=15,(k,lines)
 cards.append(lines+['']*(15-len(lines)))
emit54('char help54[][15][29]',cards)
def art54(src):
 return [color(c) for y in range(0,src.height,8) for x in range(0,src.width,8) for c in src.crop((x,y,x+8,y+8)).getdata()]
cow=[]
for f in range(1,4):
 raw=files[f'cowman{f}.spr']
 for j in range(5):
  frame=raw[10+j*3520:]
  src=planar(frame[704:],64,88)
  dst=Image.new('RGB',src.size,(195,195,195))
  dst.paste(src,(0,0),Image.frombytes('1',src.size,frame[:704]))
  cow.append(art54(dst))
emit54('unsigned char cow54[15][5632] __attribute__((aligned(4)))',cow)
def indoor54(ix,base):
 a=planar(files['mskdtile.til'][ix*128:],16,16).convert('RGBA')
 a.putdata([(*c[:3],0 if c[:3]==(146,113,57) else 255)for c in a.getdata()])
 floor=tile(base);floor.paste(a,(0,0),a)
 return art54(down(floor,(8,8)))
emit54('unsigned char inside54[][64] __attribute__((aligned(4)))',[indoor54(i,217) for i in [0,4,8,20,12,28,48,67,66,65,64,14,32,52]]+[indoor54(i,36) for i in [188,189]])

# RGB brown represents two different EGA indices. Replace only index 7 before downsampling.
import inspectart
old=inspectart.pal
for name in ['rainpal','frostpal']:
 inspectart.pal=bytes(round(i*255/63) for i in files[name+'.pal'])
 frames54=[]
 for i in range(539):
  src=inspectart.planar(files['ega16til.til'][128*i:],16,16)
  frames54.append(art54(down(src,(8,8),'soil' if 21<=i<=31 else 'scene')))
 emit54('unsigned char '+name+'54[539][64] __attribute__((aligned(4)))',frames54)
inspectart.pal=old
# R72 native panels and scripts
def data72(key,a):
 emit54('unsigned char '+key+'[%d][%d] __attribute__((aligned(4)))'%(len(a),len(a[0])),a)
def art72(k,w,h):return art54(down(planar(files['alltiles.btl'][22+3586*k:],112,64),(w,h),'portrait'))
data72('thumb72',[art72(i,48,24) for i in range(80)])
def bmp72(k):
 b=files[k+'.bmp'];w,h=struct.unpack('<HH',b[:4]);return planar(b[8:],w*8,h)
town72=bmp72('twnchoic')
data72('vote72',[art54(down(town72.crop((14+90*i,34,86+90*i,102)),(48,40),'ui')) for i in range(4)])
data72('sign72',[art54(down(tile(i),(8,8),'ui')) for i in range(539,663)])
# FLDGRPH only updates the inner rectangle. The top and left 8 px live in FDSTATUS.
def complete73(i):
 fd=bmp72('fdstatus')
 x=(16,208,264)[i//5]
 shell=fd.crop((x,168,x+56,200))
 shell.paste(planar(files['fldgrph.til'][576*i:],48,24),(8,8))
 return down(shell,(35,20),'ui')
data72('face79',[[color(p) for p in complete73(i).getdata()] for i in range(15)])
def split72(k,width,n,start=0):
 lines=files[k+'.dat'].decode('cp437').splitlines()[start:]
 out=[]
 for i in range(n):
  a=' '.join(s.rstrip('@ ') for s in lines[8*i:8*i+7]).strip().replace('`','').replace('~',' ').upper()
  a=re.sub('[^ -_]', ' ',a)
  z=textwrap.wrap(' '.join(a.split()),width)
  assert len(z)<=10,(k,i,z)
  out.append(z+['']*(10-len(z)))
 return out
emit54('char events72[][10][28]',split72('events',27,63))
emit54('char inspect72[][10][28]',split72('itemtext',27,88)+split72('itemtext',27,1,1026))
data72('soil72',[list(z.read(f'SimFarm/SCEN{i}.SSM')[86728:132804:5]) for i in range(8)])
def mapcolors(i):
 return [color(tuple(ega[3*idx:3*idx+3])) for r in range(2) for c in range(2) for idx in [sum(((files['far_mapc.mbm'][2*i+r]>>(7-2*q-c))&1)<<q for q in range(4))]]
data72('ramp72',[mapcolors(i) for i in range(463,496)])
# DOS color minimap. Keep the original EGA indices for XOR outlines.
mbm102=files['far_mapc.mbm']
assert len(mbm102)==2*960
data72('atlasMini102',[[sum(((v>>(7-2*q-col))&1)<<q for q in range(4))
                        for v in mbm102[i:i+2] for col in range(2)] for i in range(0,len(mbm102),2)])
# Only the first 15 palette slots are the DOS EGA colors. Do not match
# against a nearby 15-bit scene sample. EGA indices 7 and 11 share RGB.
emit54('unsigned char atlasEGA102[16]',[1+EGA.index(tuple(ega[3*i:3*i+3])) for i in range(16)])

# Grid-safe regions built exclusively from the original frame and recessed boxes.
def base72():
 a=bmp72('popup').resize((240,144),Image.Resampling.NEAREST)
 a.paste(a.crop((30,30,40,40)).resize((230,138)),(5,1))
 return a
def recess(a,x,y,w,h):
 b=bmp72('fdstatus').crop((30,6,66,42))
 for i,j in ((0,2),(2,34),(34,36)):
  for k,l in ((0,2),(2,34),(34,36)):
   dx={0:0,2:2,34:w-2,36:w}
   dy={0:0,2:2,34:h-2,36:h}
   a.paste(b.crop((i,k,j,l)).resize((dx[j]-dx[i],dy[l]-dy[k]),0),(x+dx[i],y+dy[k]))
def panel72(*items):
 a=base72()
 for x,y,w,h in items:recess(a,8*x-2,8*(y-1)-2,8*w+4,8*h+4)
 return a
fd=bmp72('fdstatus')
a=panel72((2,2,2,2),(8,2,14,2),(26,2,3,2),(1,5,24,5))
# Preserve both sides of the original partition and the recessed readouts.
def section73(a,x,y,w,h):
 recess(a,x,y,w,h)
section73(a,8,74,134,64)
section73(a,142,74,90,64)
recess(a,78,78,60,20)
recess(a,206,78,20,20)
for x in (22,86,150):recess(a,x,30,36,12)
for x,box in [(38,(82,13,100,36)),(185,(236,13,254,36))]:
 a.paste(fd.crop(box).resize((16,20),0),(x,6))
a.paste(fd.crop((72,62,264,77)).resize((192,8),0),(8,40))
for iy,rect in enumerate([(272,61,322,78),(272,78,322,95),(272,101,322,118)]):
 a.paste(fd.crop(rect).resize((30,12),Image.Resampling.LANCZOS),(202,33+iy*13))
# Original continuous timeline, with a separate row below for the crops.
a.paste(fd.crop((72,76,264,84)),(8,48))
# Thin DOS glyphs by collapsing columns in the original EGA capitals.
def caption78(s):
 glyphs=[]
 for ch in s:
  k=(ord(ch)-32)*32
  m=Image.frombytes('1',(8,8),files['egafont.fnt'][k:k+8])
  cols=[tuple(m.crop((x,0,x+1,8)).getdata()) for x in range(8)]
  unique=[]
  for col in cols:
   if not unique or col!=unique[-1]:unique.append(col)
  while unique and not any(unique[0]):unique.pop(0)
  while unique and not any(unique[-1]):unique.pop()
  # Preserve letter width by sampling a full five-column face where needed.
  if len(unique)<4 or len(unique)>5:
   r=m.crop(m.getbbox()).resize((5,7),0)
   unique=[tuple(r.crop((x,0,x+1,7)).getdata()) for x in range(5)]
  glyphs.extend(unique+[(0,)*7])
 return glyphs[:-1]
for j,title in enumerate(['DISEASE','PESTS','WEEDS','WATER','SOIL']):
 glyphs=caption78(title)
 x0=[33,74,115,166,208][j]-len(glyphs)//2
 for i,col in enumerate(glyphs):
  for y,v in enumerate(col[:7]):
   if v:a.putpixel((x0+i,126+y),(0,0,0))
data72('field72' ,[art54(a)])
# Use the selected tick from the DOS calendar instead of printing over its ruler.
data72('tick72',[art54(fd.crop((132,62,140,77)).resize((8,8),0))])
data72('panelArt72',[art54(a) for a in [
 panel72((10,5,10,6),(2,5,7,6),(21,5,7,6),(2,13,26,4)),
 panel72((2,5,15,8),(18,5,10,8),(2,15,26,2)),
 panel72((2,2,26,8),(2,12,26,5)),
 panel72((2,3,26,5),(2,10,26,7)),
 panel72((2,2,26,10),(2,13,12,5)),
 panel72((2,2,26,8),(2,11,26,6)),
 panel72((2,3,26,2),(2,6,26,11)),
 panel72(*[(1+j*7,4,6,5) for j in range(4)]),
 base72(),panel72((9,2,12,5)),panel72((2,2,12,5)),
 panel72(*[(5+14*(i%2),2+5*(i//2),6,3) for i in range(6)]),
 panel72((2,2,26,1),(2,4,26,4),(2,9,26,1),(2,11,12,7),(16,11,12,7)),
 panel72((2,2,26,1),(2,4,26,12),(2,17,26,1)),
 panel72((2,2,26,1),(2,4,26,5),(2,10,26,7)),
 panel72((2,2,26,1),(2,4,26,14)),
 panel72((2,2,26,3),(2,6,26,5),(9,13,12,5)),
 panel72(*[(2+9*(i%3),4+3*(i//3),8,2) for i in range(12)]),
 panel72((2,2,26,1),(6,7,18,5)),
 panel72((2,2,26,1),(2,4,26,4),(2,9,12,8),(16,9,12,8))
]])
raw=z.read('SimFarm/SCEN0.SSM')
def preview72(code):
 j=next(j for j in range(133524,135378,18) if raw[j] and raw[j+2]==code)
 w,h=raw[j+8:j+10]
 base=[848,852,856,868,860,876,0,896,1028][code] if code<9 else [440,441,445,451,460,469,120,1010,481][code-64] if code<73 else [946,962,978,994][code-160] if code<164 else [915,914,913,912][code-220]
 a=Image.new('RGB',(64,48))
 for k in range(12):a.paste(tile(19+k%4),(16*(k%4),16*(k//4)))
 for k in range(w*h):
  t=base+k
  if t<848:b=tile(t).convert('RGBA')
  else:
   b=planar(files['mskdtile.til'][(t-848)*128:],16,16).convert('RGBA')
   b.putdata([(*c[:3],0 if c[:3]==(146,113,57) else 255) for c in b.getdata()])
  a.paste(b,((4-w)*8+16*(k%w),(3-h)*8+16*(k//w)),b)
 if w==1 and h==1:
  return art54(down(a.crop((16,8,48,40)),(32,24),'scene'))
 return art54(down(a,(32,24),'scene'))
data72('preview72',[preview72(i) for i in [0,1,2,3,4,5,7,8,*range(64,73),*range(160,164),*range(220,224)]])
