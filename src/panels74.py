"""Adapt DOS panels. Rectangles are measured in GBA cells, excluding the bevel."""
from inspectart import *
from dos_text import evaluation_titles
from functools import lru_cache
from pathlib import Path
import json
@lru_cache(None)
def bmp(k):
 b=files[k+'.bmp'];w,h=struct.unpack('<HH',b[:4]);return planar(b[8:],w*8,h)
pal0=[int(v) for v in open('rom.h').readline().split('{')[1].split('}')[0].split(',') if v.strip()]
@lru_cache(None)
def color(c):
 return min(range(1,len(pal0)),key=lambda i:sum((((pal0[i]>>s)&31)*8-u)**2 for s,u in zip((0,5,10),c)))
def tilebytes(im):
 return bytes(color(c) for y in range(0,im.height,8) for x in range(0,im.width,8) for c in im.crop((x,y,x+8,y+8)).getdata())
def paste(im,key,box,x,y,w,h):
 im.paste(bmp(key).crop(box).resize((w,h),0),(x,y))
def box(im,x,y,w,h,src='fdstatus',rect=(30,6,66,42)):
 bounds.setdefault(next(n for n,v in frames.items() if v is im),[]).append((x,y,w,h))
 a=bmp(src).crop(rect)
 dx=[8*x-2,8*x,8*(x+w),8*(x+w)+2];dy=[8*y-10,8*y-8,8*(y+h)-8,8*(y+h)-6]
 assert dx[0]>=6 and dx[-1]<=234 and dy[0]>=0 and dy[-1]<=139
 sx=[0,2,a.width-2,a.width];sy=[0,2,a.height-2,a.height]
 for i in range(3):
  for j in range(3):
   r=a.crop((sx[i],sy[j],sx[i+1],sy[j+1]))
   im.paste(r.resize((dx[i+1]-dx[i],dy[j+1]-dy[j]),0),(dx[i],dy[j]))
frames={}
bounds={}
def panel(name,*areas):
 im=bmp('popup').resize((240,144),0)
 paste(im,'popup',(30,30,40,40),5,1,230,138)
 frames[name]=im
 for a in areas:box(im,*a)
 return im
def rows(name,*areas):
 return panel(name,*[(1,y,28,h) for y,h in areas])
# The DOS EXAMINE template separates the portrait and caption.
for name,photo in [('ILLUS',(9,2,12,5)),('DETAIL',(12,2,6,5)),('BOOK',(2,2,12,5))]:
 a=panel(name)
 box(a,*photo,'examine',(46,22,162,90))
 box(a,1,8,28,10,'examine',(22,94,186,194))
 if name=='BOOK':box(a,16,3,12,3)
panel('EXPERT102')
panel('INDEX',(2,2,4,16),(7,2,21,16))
panel('NOTICE',(9,3,12,5),(2,10,26,5))
panel('HOUSE',(4,2,12,5),(1,8,18,5),(21,4,8,11))
panel('HOUSELOW',(2,2,26,1),(8,16,14,2))
panel('CONTEST',(9,2,12,5),(1,8,28,7))
def ink75(im,s,x,y,w):
 # Trim side bearings, retaining the DOS character raster.
 glyphs=[]
 for ch in s:
  p=(ord(ch)-32)*32
  m=Image.frombytes('1',(8,8),files['egafont.fnt'][p:p+8]).convert('L')
  b=m.getbbox()
  glyphs.append(m.crop((b[0],0,b[2],8)) if b else Image.new('L',(3,8)))
 line=Image.new('L',(sum(g.width+1 for g in glyphs)-1,8))
 pos=0
 for g in glyphs:line.paste(g,(pos,0));pos+=g.width+1
 if line.width>w:line=line.resize((w,8),Image.Resampling.LANCZOS)
 x+=(w-line.width)//2
 im.paste((0,0,0),(x,y,x+line.width,y+8),line)
a=panel('VOTE',*[(1+j*7,2,6,6) for j in range(4)],(2,10,26,8))
for j,name in enumerate(['Residential','Commercial','Airport','Recreational']):
 ink75(a,name,6+j*56,59,52)
for j,s in enumerate(['The town is purchasing a new','plot of land. The mayor is','asking voters to vote on what','kind of plot should be built.','Choose what kind of plot','the town should build.']):
 ink75(a,s,18,75+j*10,204)
def option75(i,state):
 t=bmp('twnchoic')
 x=16+88*i
 a=t.crop((x,32,x+72,104)).resize((48,48),Image.Resampling.LANCZOS)
 if state:
  # Invert the DOS bevel on press, keep all picture pixels inside it.
  a=t.crop((x,32,x+72,104)).resize((48,48),0)
  a.paste(t.crop((x,32,x+72,104)).resize((42,42),Image.Resampling.LANCZOS),(3,3))
  hi,lo=[tuple(pal[3*k:3*k+3]) for k in ((15,0) if state==1 else (13,15))]
  a.paste(hi,(0,0,48,3));a.paste(hi,(0,0,3,48))
  a.paste(lo,(0,45,48,48));a.paste(lo,(45,0,48,48))
 return a
a=panel('EVAL',(1,14,13,4),(16,14,13,4))
# Leave four pixels above the meters. Their interiors start at y=6.
for j in range(5):
 a.paste(bmp('evaluate').crop((14,5,64,17)),(6,4+16*j))
 a.paste(bmp('evaluate').crop((126,5,176,17)),(56,4+16*j))
for j,s in enumerate(evaluation_titles(z.read("SimFarm/SIMFARM.EXE"))):
 ink75(a,s,9,6+j*16,94)
 paste(a,'evaluate',(190,6,274,18),110,4+16*j,84,12)
# Keep the DOS text at 1:1. Use all eight glyph rows between the last
# bar and the headers. Exclude the source padding, including the empty
# row above Low, so the crossbar of H and the tail of g survive.
evaluation=bmp('evaluate')
a.paste(evaluation.crop((185,84,207,92)),(110,82))
a.paste(evaluation.crop((249,84,279,92)),(164,82))
for j,s in enumerate(['Problems','Suggested Crops']):
 x=8+j*120
 paste(a,'evaluate',(14,97,146,113),x-2,91,108,11)
 a.paste(a.getpixel((10,30)),(x,92,x+104,101))
 ink75(a,s,x,93,104)
paste(a,'evaluate',(286,38,338,50),198,38,36,12)
def season75(s):
 im=Image.new('RGB',(32,8),bmp('popup').getpixel((30,30)))
 ink75(im,s,0,0,32)
 return im
panel('MAPKEY',(2,3,26,9),(2,14,26,3))

panel('CREATE',(3,5,24,1),(3,7,24,6),(3,14,24,2))
panel('RESET',(3,7,24,1),(3,9,24,2),(3,12,24,1))
panel('PLANT',(2,4,12,1),(16,4,12,1),(2,7,12,5),(15,6,14,8),(2,14,12,1))
box(frames['PLANT'],2,16,26,1)
a=panel('SELL',(5,2,23,5),(5,8,23,8))
paste(a,'sellwndo',(16,2,44,90),10,3,25,68)
# Only resize the arrow buttons. Cropping the track keeps the 1px
# checkerboard at native resolution, with the original left/right edges.
paste(a,'sellwndo',(16,96,32,112),14,71,16,10)
a.paste(bmp('sellwndo').crop((16,113,32,143)),(14,81))
paste(a,'sellwndo',(16,176,32,192),14,111,16,10)
# Original FUTURES.BMP, keeping the 4 px horizontal step and one
# separator per week. A 3 px vertical step preserves all 36 grid rows.
a=panel('HISTORY')
fut=bmp('futures')
paste(a,'futures',(13,6,156,171),5,3,128,124)
a.paste(fut.getpixel((16,18)),(7,5,131,125))
# All eight ink rows, including the descender of History.
a.paste(fut.crop((28,10,141,18)),(12,6))
# Preserve one separator pixel all the way to the last row.
grid101=fut.getpixel((24,20))
cell101=fut.getpixel((25,21))
for y in range(109):
 for x in range(121):
  a.putpixel((8+x,16+y),grid101 if x%4==0 or y%3==0 else cell101)
a.paste(fut.crop((12,180,114,192)),(8,126))
box(a,14,17,2,1)
box(a,17,2,12,12)
box(a,21,15,8,1)
box(a,21,17,8,1)
ink75(a,'Crop',135,112,30)
ink75(a,'Price',135,128,30)
def marketName98(s):
 im=Image.new('RGB',(64,8),fut.getpixel((16,18)))
 ink75(im,s.title(),0,0,64)
 return im
names98=json.loads('['+Path('db.h').read_text().split('cropName[24][18]={',1)[1].split('};',1)[0]+']')
assert len(names98)==24
a=panel('SWAP',(2,4,12,1),(16,4,13,1),(2,6,12,8),(16,6,13,8),(2,15,26,2))
# Original weather wood surround. Keep the opening exactly 80x48 pixels.
a=panel('WEATHER',(2,2,12,1),(16,2,12,1),(2,4,5,7),(23,4,5,7),(2,12,26,1),*[(3+5*i,14,4,3) for i in range(5)])
w=bmp('weather')
# Compose the complete DOS weather window before scaling so every pane is clipped.
def glass79(i):
 im=w.crop((89,36,241,132))
 for j,k in enumerate(['wethsky','wethgrnd']):
  im.paste(planar(files[k+'.btl'][22+1794*i:],112,32),(23,12+32*j))
 # Leave a clear grey margin above the rainfall row.
 out=Image.new('RGB',(96,64),aWeather79)
 # Exclude adjacent temperature and rain graduations outside the sill.
 clean=Image.new('RGB',im.size,aWeather79)
 for box79 in [(11,3,143,81),(8,81,147,83),(0,83,152,87),(7,87,146,94)]:
  clean.paste(im.crop(box79),box79[:2])
 out.paste(clean.resize((92,56),Image.Resampling.LANCZOS),(2,3))
 return out
aWeather79=a.getpixel((60,60))
def side79(src):
 im=Image.new('RGB',(40,32),aWeather79)
 im.paste(src,(4,0))
 return im
# One DOS balance sheet, with printed labels rendered at native resolution.
a=panel('BAL')
paper=bmp("cashflow")
a.paste(paper.resize((240,144),0))
a.paste(paper.getpixel((193,18)),(14,0,226,136))
rows('GROWTH',(2,2),(5,3),(9,2),(12,6))
rows('CONDITIONS',(2,3),(6,2),(9,4),(14,3))
rows('VALUEWIN',(2,3),(6,4),(11,1),(13,1),(15,2))
rows('NEXT',(2,2),(6,3),(10,3),(15,3))
rows('CONTRACT',(2,2),(5,3),(10,1),(13,1))
rows('CARESET',(2,1),(4,6),(11,5),(17,1))
rows('CLOCKWIN',(2,1),(4,2),(7,3),(11,3),(15,3))
rows('GUIDE',(3,3),(7,3),(11,5),(17,1))
rows('MUSIC',(3,3),(8,3),(13,2),(16,1))
rows('STORAGE',(2,1),(4,12))
a=panel('TERMINAL')
paste(a,'bankterm',(0,0,288,224),0,0,240,144)
# Clear the whole raster of the original terminal, including its green input rectangle.
paste(a,'bankterm',(33,22,34,23),29,14,183,79)
paste(a,'bankterm',(33,22,34,23),30,15,180,76)

# Redraw the legends at native resolution inside the DOS button bevels.
def bankKeys112(im):
 glyphs={
  '0':(14,17,19,21,25,17,14),'1':(4,12,4,4,4,4,14),
  '2':(14,17,1,2,4,8,31),'3':(30,1,1,14,1,1,30),
  '4':(2,6,10,18,31,2,2),'5':(31,16,16,30,1,1,30),
  '6':(6,8,16,30,17,17,14),'7':(31,1,2,4,8,8,8),
  '8':(14,17,17,14,17,17,14),'9':(14,17,17,15,1,2,12),
  '?':(14,17,1,2,4,0,4),'C':(14,17,16,16,16,17,14),
  'R':(30,17,17,30,20,18,17),'E':(31,16,16,30,16,16,31),
  'P':(30,17,17,30,16,16,16),'A':(14,17,17,31,17,17,17),
  'Y':(17,17,10,4,4,4,4),'O':(14,17,17,17,17,17,14),
  'K':(17,18,20,24,20,18,17),'L':(16,16,16,16,16,16,31),
  'S':(15,16,16,14,1,1,30)}
 def key(x,y,w,h,label):
  y-=8
  face=tuple(pal[36:39])
  im.paste(face,(x,y,x+w,y+h))
  im.paste((255,255,255),(x,y,x+w,y+1))
  im.paste((255,255,255),(x,y,x+1,y+h))
  im.paste((0,0,0),(x+w-1,y,x+w,y+h))
  im.paste((0,0,0),(x,y+h-1,x+w,y+h))
  left=x+(w-6*len(label)+1)//2
  for n,c in enumerate(label):
   for j,bits in enumerate(glyphs[c]):
    for i in range(5):
     if bits&(16>>i):im.putpixel((left+6*n+i,y+(h-7)//2+j),(0,0,0))
 for j,row in enumerate(('789C','456?','1230')):
  for i,c in enumerate(row):key((40,53,66,80)[i],106+j*10,14 if i==2 else 13,10,c)
 key(120,106,73,15,'REPAY')
 key(120,121,33,15,'OK')
 key(153,121,40,15,'CLOSE')
bankKeys112(a)

# Both moving parts are subrectangles of weather.bmp, never standalone sprites.
def rim79(im):
 # Preserve the original coloured outline, including the offset vane centre.
 bg=bmp('fdstatus').getpixel((32,16))
 for y in range(im.height):
  span=[x for x in range(im.width) if (lambda c:max(c)-min(c)>24)(im.getpixel((x,y)))]
  if span:
   im.paste(bg,(0,y,min(span),y+1));im.paste(bg,(max(span)+1,y,im.width,y+1))
  else:im.paste(bg,(0,y,im.width,y+1))
 return im
def dial74(i):
 im=w.crop((16,96,72,152))
 im.paste(planar(files['fldgrph.til'][576*(15+i):],48,24),(8,8))
 return rim79(im).resize((32,32),Image.Resampling.LANCZOS)
def vane74(i):
 im=w.crop((260,92,316,148))
 im.paste(planar(files['wethvane.til'][i*512:],32,32),(12,12))
 return rim79(im).resize((32,32),Image.Resampling.LANCZOS)
def tube74(i,rain):
 im=w.copy()
 if rain:
  if i:im.paste(tuple(pal[18:21]),(250,91-i,256,92))
  return im.crop((248,30,258,94)).resize((8,48),0)
 level=min(105,i)*42//100
 im.paste(tuple(pal[9:12]),(74,79-level,79,80))
 return im.crop((68,30,85,94)).resize((8,48),0)
def output74(f,key,images):
 print('static const unsigned char '+key+'[]['+str(images[0].width*images[0].height)+'] __attribute__((aligned(4)))={',file=f)
 for im in images:print('{'+','.join(map(str,tilebytes(im)))+'},',file=f)
 print('};',file=f)

a=panel('MINIMAP',(6,2,16,16),(23,2,6,1),(23,5,6,3))
paste(a,'mapwndo',(8,0,70,153),7,3,38,97)
box(a,1,16,4,1)

for name,k in [('ABOUT','about'),('LOGO','lzrdlogo')]:
 a=panel(name)
 art=bmp(k).copy()
 art.thumbnail((228,136),Image.Resampling.LANCZOS)
 a.paste(art,((240-art.width)//2,(138-art.height)//2))
# Restore the continuous printer paper behind every ledger row.
paper=bmp("cashflow")
swatches=[paper.getpixel(xy) for xy in [(193,18),(193,26),(193,10),(193,90)]]
# The first card and 13 groups of 12 original lines cycle inside ABOUT.
# Keep leading blank lines. They position the credits vertically.
credit=files['creditz.txt'].decode('cp437').replace(chr(96)*2,'').splitlines()
base78=frames['ABOUT']
# The original ABOUT artwork is 400x224, at (6,5) after scaling.
sheet78=bmp("about")
w78,h78=sheet78.size
h78=round(228*h78/w78)
y78=(138-h78)//2
back78=sheet78.getpixel((184,104))
logo=bmp("lzrdlogo"); logo.thumbnail((51,52),Image.Resampling.LANCZOS)
base78.paste(logo,(158,42))
for j,line in enumerate(['Concept','Programming','and','Design','By','Eric Albers','Leaping Lizard','Software']):
 ink75(base78,line,83,42+7*j,70)
pages=[]
for chunk in range(0,len(credit),12):
 a=base78.copy()
 a.paste(back78,(81,40,212,98))
 for j,line in enumerate(credit[chunk:chunk+12]):
  if not line.strip(): continue
  # Fit 12 source rows on a 60px band without disturbing the apple or frame.
  band=Image.new('RGB',(132,8),back78)
  ink75(band,line.strip(),0,0,132)
  a.paste(band.resize((128,5),Image.Resampling.LANCZOS),(82,40+5*j))
 pages.append(a)
# Append the GBA acknowledgments after the complete DOS credit sequence.
a=base78.copy()
a.paste(back78,(26,43,214,102))
a.paste(a.crop((16,100,26,101)).resize((10,59),0),(16,43))
for y,line in [(42,'Special thanks to'),(51,'Team MUPUNG'),
               (64,'Very special thanks to'),(73,'Camilla and Marie Stella'),
               (88,'GBA port by Bangoo')]:
 ink75(a,line,26,y,188)
pages.append(a)
def small78(t):
 im=Image.new('RGB',(16,8),swatches[1])
 ink75(im,str(t),0,0,16)
 return im
def celsius105(f):
 # Nearest whole degree, including temperatures below freezing.
 # No half-degree tie is possible with an integer numerator divided by 9.
 return ((f-32)*5+4)//9

def thermo78(t):
 im=Image.new("RGB",(40,16),swatches[1])
 for j,label in enumerate([f"{t}",f"{celsius105(t)}"]):
  ink75(im,label,0,j*8,24)
  ink75(im,'FC'[j],29,j*8,10)
  for u,v in [(0,1),(1,0),(2,1),(1,2)]:im.putpixel((25+u,8*j+v),(0,0,0))
 return im
print(swatches,len(pages))
with open('frames74.h','w') as f:
 print('enum { '+','.join('BG74_'+k+'='+str(70+i) for i,k in enumerate(frames))+' };',file=f)
 ink=bmp('bankterm')
 green=max(ink.crop((40,20,210,115)).getdata(),key=lambda p:p[1]-p[0]-p[2])
 print('static const unsigned char terminalColors74[]={%d,%d};'%(color(ink.getpixel((33,22))),color(green)),file=f)
 print("static const unsigned char ink77[]={"+",".join(str(color(tuple(pal[i*3:i*3+3]))) for i in (12,6,3,1,13,15,0,8))+"};",file=f)
 print('#define PAGE78 '+str(len(pages)),file=f)
 # Repeated EXAMINE tiles share one slot to keep both transfers in VBlank.
 unique96={}
 print('static const unsigned char examMap96[2][540]={',file=f)
 for key in ('ILLUS','DETAIL'):
  b=tilebytes(frames[key])
  ids=[unique96.setdefault(b[i:i+64],len(unique96)) for i in range(0,len(b),64)]
  print('{'+','.join(map(str,ids))+'},',file=f)
 assert len(unique96)<=256
 print('};',file=f)
 print('enum {EXAM_BASE96='+str(len(unique96))+', EXAM_PHOTO96=EXAM_BASE96+140, EXAM_END96=EXAM_PHOTO96+60};',file=f)
 print('static const unsigned char examArt96[] __attribute__((aligned(4)))={'+','.join(map(str,b''.join(unique96)))+'};',file=f)
 print('#ifndef HOSTCHECK\nstatic const unsigned char frames74[][34560] __attribute__((aligned(4)))={',file=f)
 for im in frames.values(): print('{'+','.join(map(str,tilebytes(im)))+'},',file=f)
 print('};',file=f)
 town=bmp('twnchoic')
 output74(f,'town74',[option75(i,s) for s in range(3) for i in range(4)])
 print('static const unsigned char marketSoil98=%d;'%color(tuple(pal[33:36])),file=f)
 output74(f,'marketName98',[marketName98(s) for s in names98])
 output74(f,'season75',[season75(s) for s in ('Winter','Spring','Summer','Fall')])
 print('static const unsigned char bar75[]={'+','.join(str(color(tuple(pal[3*i:3*i+3]))) for i in (14,8,3))+'};',file=f)
 output74(f,'sky79',[glass79(i) for i in range(4)])
 output74(f,'dial74',[side79(dial74(i)) for i in range(5)])
 output74(f,'vane74',[side79(vane74(i)) for i in range(2)])
 output74(f,'temp74',[tube74(i,False) for i in range(106)])
 output74(f,'rain74',[tube74(i,True) for i in range(61)])
 evap=[]
 for state in ['Slow','Avg','Fast']:
  im=Image.new('RGB',(40,8),swatches[1]);ink75(im,'Evap '+state,0,0,40);evap.append(im)
 output74(f,'evap78',evap)
 output74(f,'digits78',[small78(i) for i in range(256)])
 output74(f,'credits78',pages)
 output74(f,'degrees78',[thermo78(i) for i in range(161)])
 print('static const unsigned char paper78[]={'+','.join(str(color(c)) for c in swatches)+'};',file=f)

 print('#endif',file=f)
