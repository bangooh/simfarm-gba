from PIL import ImageFilter
from extract import *
import hashlib
exe=z.read('SimFarm/SIMFARM.EXE')
# Offsets below apply only to this exact English DOS executable. Its digest
# also covers the instructions used to initialize the weather tables.
if hashlib.sha256(exe).hexdigest()!='8b86a2d3d07e0b6f77ce491e27e538feeccf5d1af149f42bc0f6a0631c3e58ce':
 raise ValueError("Unsupported version of SIMFARM.EXE")
from dos_text import write_notices
write_notices(db, exe, files)
def word(b,i):return int.from_bytes(b[i:i+2],'little')
params=[]
for name in keys:
 p=z.read('SimFarm/CROPS/'+name)[5396:5466]
 assert p[6]==0 and p[46]==7
 params.append([p[36],p[56],word(p,10),p[47],word(p,8),word(p,20),word(p,22),p[37],word(p,12)])
emit('unsigned short param[24][9]',params)
climate=[];traits=[];dates=[];markets=[];total=0;diffs=[]
for n in range(8):
 b=z.read(f'SimFarm/SCEN{n}.SSM')
 now=4*b[136949]+b[136945]
 dates.append(now)
 climate.append(list(b[132806:133524:3]))
 market=[]
 for s in range(16):
  r=133524+(21+s)*18
  assert word(b,r+2)==128+s and word(b,r+4)==0
  market.append(word(b,r+6))
  p=z.read('SimFarm/CROPS/'+keys[sc[n][s]])[5396:]
  if max(5,word(p,18)//4)!=items[n][25+s][1]:diffs.append([n+1,s])
 markets.append(market)
 rows=[]
 for j,a in enumerate(fields[n]):
  f=b[17923+j*68:17923+j*68+66]
  assert f[5]&1 and list(f[8:13])==a and word(f,46)==0
  s=a[4];w,hw,*_=params[sc[n][s]]
  t=[word(b,39684+196*r+2*j) for r in range(240)]
  first=t.index(832+s)
  rows.append([first,f[0],f[31],f[32],word(f,36),word(f,38),word(f,22),f[26],f[18],f[19],f[20],f[30],word(f,16),f[49],f[50],f[27]])
  for r,v in enumerate(t):
   k=(r-first)%(w+2)
   if r<first:code=209
   elif r==first:code=832+s
   elif hw:code=440 if r%48==hw else 688+s*8+((r-hw)%48)//6
   elif not k:code=832+s
   elif k>w:code=440
   else:code=688+s*8+(k-1)//((w+5)//7)
   assert code==v,(n,j,r,v,code)
   total+=1
 traits.append(rows)
print('schedule',total,'price exceptions',diffs,'states',set(f[1] for rows in traits for f in rows))
emit('unsigned short facts[8][16][16]',traits)
emit('unsigned char today[8]',dates)
emit('unsigned char temps[8][240]',climate)
emit('unsigned short price[8][16]',markets)

def paramRecord(k):
 p=z.read('SimFarm/CROPS/'+k)[5396:]
 return [p[38],p[39],p[40],p[50],p[51],p[30]]
emit('unsigned char pressure[24][6]',list(map(paramRecord,keys)))
rolls=[]
for n in range(8):
 b=z.read('SimFarm/SCEN%d.SSM'%n)
 rolls.append([[b[17923+68*i+j] for j in [58,59,60]] for i in range(len(fields[n]))])
emit('unsigned char rates[8][16][3]',rolls)
# Scenario setup for the native day loop.
opts=[];capacity=[];cells=[];meta=[]
for k in keys:
 c=z.read('SimFarm/CROPS/'+k)
 meta.append([word(c,5410),c[5394],c[5438]&1])
for n in range(8):
 b=z.read(f'SimFarm/SCEN{n}.SSM')
 opts.append([b[136941],b[136981],b[137009],word(b,136951)])
 a=[]
 for j in range(24589,24589+126*70,70):
  if word(b,j) in [64,65] and b[j+2]&32:
   for d in ([0] if b[j]==64 else [0,1,3,4]):
    assert word(b,j+34+d*2)==65535
    a.append([b[j+4],b[j+5]])
 capacity.append(len(a));cells.append(a or [[0,0]])
print(opts,capacity)
assert max(capacity)<=28
emit('unsigned short defaults[8][4]',opts)
emit('unsigned short biology[24][3]',meta)
emit('unsigned char siloMax[8]',capacity)
emit('unsigned char siloXY[8][28][2]',cells)
# Read the two seven-day tables initialized by the DOS weather routine.
p=0x1e648
table={}
while p<0x1e7a1:
 op=exe[p]
 if op==42: val=0;p+=2
 elif op==176: val=exe[p+1];p+=2
 elif op==136: table[exe[p+2]]=val;p+=3
 elif op==198: table[exe[p+2]]=exe[p+3];p+=4
 else:break
assert p==0x1e7a1 and len(table)==112
rain=[]
for r in range(8):
 days=[d for d in range(7) if table[188+7*r+d]==3]
 assert len(days)==r and days==[d for d in range(7) if table[128+7*r+d]==4]
 rain.append(sum(1<<d for d in days))
print('rain masks',rain)
emit('unsigned char rainy[8]',rain)
for i,key in enumerate(['winds','rainfall']):
 emit('unsigned char '+key+'[8][240]',[list(z.read('SimFarm/SCEN%d.SSM'%n)[132804+i:133524:3]) for n in range(8)])
# The DOS executable supplies the normal pointer. CURSORS.TIL supplies the
# magnifier, hand and spray can as pairs of 16x16 mask and image tiles.
cursors=sheet('cursors.til',16,16,12)
def pointer101(pair):
 def dot(x,y):
  if pair<0:
   bit=0x8000>>x
   if not int.from_bytes(exe[0x85f82+2*y:0x85f84+2*y],'big')&bit:return 0
   return 1+bool(int.from_bytes(exe[0x85fa2+2*y:0x85fa4+2*y],'big')&bit)
  if not cursors.getpixel((32*pair+x,y))[0]:return 0
  return 1+bool(cursors.getpixel((32*pair+16+x,y))[0])
 return [dot(x,y)+16*dot(x+1,y) for by in (0,8) for bx in (0,8)
         for y in range(by,by+8) for x in range(bx,bx+8,2)]
emit('unsigned char pointer[6][128] __attribute__((aligned(4)))',[pointer101(i) for i in (2,0,-1,5,4,1)])
# DOS scenario tile flag and inventory records for the three linear tools.
for n in range(8):
 raw=z.read('SimFarm/SCEN%d.SSM'%n)
 costs={t:c for i,t,q,c in struct.iter_unpack('<4H10x',raw[133524:135378]) if i}
 assert [costs[t] for t in (288,293,297,289)]==[20,30,50,80]
 land=[int(21<=v<=31 and bool(raw[86727+j*5]&8)) for j,v in enumerate(ids(n))]
 if not n: plats=[];prices=[]
 plats.append([sum(land[j+k]<<k for k in range(8)) for j in range(0,9216,8)])
 prices.append([0]+[costs[t] for t in (288,293,297,289)])
emit('unsigned char openLand[8][1152]',plats)
emit('unsigned char worksPrice[8][5]',prices)
# Derive the bare surface from the scenario's own uncovered soil samples.
from collections import Counter
bare=[]
for n in range(8):
 raw=z.read(f'SimFarm/SCEN{n}.SSM')
 soil=raw[86728:132804:5]
 region=ids(n)
 ref=Counter(v-(soil[i]>>2) for i,v in enumerate(region) if 21<=v<=31)
 first=ref.most_common(1)[0][0]
 cells=[(soil[i]>>2)&3 if 131<=v<=146 or 535<=v<=538 else 0 for i,v in enumerate(region)]
 for j,(x,y,w,h,_) in enumerate(fields[n]):
  for u in range(8):
   for v in range(8):
    p=(x+u)*96+y+v
    cells[p]=((j+1)<<2)|(soil[p]>>2)
    assert soil[p]<16
 bare.append(cells)
 if not n:bases=[]
 bases.append(first)
exec(open('scenery24.py',encoding='utf-8').read())
emit('unsigned char bareBase[8]',bases)
emit('unsigned char bareSoil[8][9216]',bare)
water=[]
for n in range(8):
 raw=z.read(f'SimFarm/SCEN{n}.SSM')
 m=ids(n)
 entries=[]
 for i in range(24589,24589+126*70,70):
  t=word(raw,i)
  if t in (70,71,72) and raw[i+2]&32:
   x,y=raw[i+4:i+6]
   assert t==71 or m[x*96+y] in ({120,121} if t==70 else {481})
   entries.append([t-56,x,y])
 assert 0<len(entries)<=16
 water.append(sorted(entries))
emit('unsigned char waterCount[8]',list(map(len,water)))
emit('unsigned char waterSites[8][16][3]',water)
# Source records ordered by SSM structure slots. Validate pump radius and prices.
sources=[]
for n in range(8):
 b=z.read(f'SimFarm/SCEN{n}.SSM')
 assert word(b,133524+18*next(i for i in range(103) if word(b,133526+i*18)==289)+6)==80
 a=[]
 for i in range(24589,24589+126*70,70):
  t=word(b,i)
  if t not in (70,71) or not b[i+2]&32:continue
  x,y=b[i+4:i+6]
  wet=any(word(b,86724+5*(u*96+v))&8192 for u in range(x-1,x+2) for v in range(y-1,y+2))
  a.append([x,y,48 if t==71 else 64 if wet else 0])
 assert len(a)==b[135378]
 raw=b[135379:135571]
 packed=bytes(raw[3*i+k] for i in range(64) for k in range(2))
 order=[list(packed[i:i+3]) for i in range(0,len(a)*3,3)]
 assert sorted(order)==sorted([x,y,p or 64] for x,y,p in a)
 sources.append([next(row for row in a if row[:2]==r[:2]) for r in order])
emit('unsigned char feeds[8][10][3]',sources)
emit('unsigned char feedCount[8]',list(map(len,sources)))
# Original animal slots and paired masked images, DOS version.
herds=[]
for n in range(8):
 b=z.read(f'SimFarm/SCEN{n}.SSM')
 herd=[]
 for i in range(3,8195,32):
  if not b[i+2]&32:continue
  x,y=b[i:i+2];sp=word(b,i+6)-160
  pic=word(b,86726+5*(x*96+y))&2047
  assert 0<=sp<4 and 946+16*sp<=pic<962+16*sp and not pic%2
  herd.append([x,y,sp,(pic-946)//2,b[i+13],b[i+14]])
 assert len(herd)==word(b,1)
 herds.append(herd or [[0]*6])
emit('unsigned char herdN[8]',[word(z.read(f'SimFarm/SCEN{n}.SSM'),1) for n in range(8)])
emit('unsigned char stockAtStart[8][57][6]',herds)
exec(open('livestock.py',encoding='utf-8').read())
exec(open('fleet.py',encoding='utf-8').read())
imgs=[]
for j in list(range(98,162,2))+list(range(172,178,2))+list(range(162,172))+list(range(99,162,2))+list(range(64)):
 im=planar(files['mskdtile.til'][128*j:],16,16)
 bg=(146,113,57)
 a=im.convert('RGBA');a.putdata([(*c,255 if c!=bg else 0) for c in im.getdata()])
 a=a.resize((8,8),Image.Resampling.LANCZOS)
 q=encode(a.convert('RGB').filter(ImageFilter.UnsharpMask(.8,45,8)))
 imgs.append([q[i] if c[3]>=92 else 0 for i,c in enumerate(a.getdata())])
used=sorted(set(sum(imgs[:77],[]))-{0})
from collections import Counter
for dot0,freq in Counter(sum(imgs[77:],[])).most_common():
 if dot0 and dot0 not in used and len(used)<110:used.append(dot0)
assert len(used)<=110
lookup={v:min(used,key=lambda w:sum(((pal[v]>>k&31)-(pal[w]>>k&31))**2 for k in (0,5,10))) for v in set(sum(imgs[77:],[])) if v and v not in used}
imgs[77:]=[[lookup.get(v,v) for v in row] for row in imgs[77:]]
emit("unsigned short animalPalette["+str(len(used))+"]",[pal[i] for i in used])
imgs=[[used.index(v)+3 if v else 0 for v in row] for row in imgs]
emit('unsigned char stockArt[141][64] __attribute__((aligned(4)))',imgs)
from decode import decode
def bmp(k):
 b=files[k+'.bmp'];w,h=struct.unpack('<HH',b[:4]);return planar(b[8:],w*8,h)
bar=bmp('cntlbtnh')
ed=planar(decode(files['editeasy.lzs'])[8:],48,208)
def cells(im):
 return [im.crop((x,y,x+8,y+8)) for y in range(0,im.height,8) for x in range(0,im.width,8)]
def obj(im):
 return [[uiIndex(c) for c in tile.getdata()] for tile in cells(im)]
palcolors=[tuple(pal0) for pal0 in struct.iter_unpack('BBB',__import__('inspectart').pal[:48])]
# Five GBA-specific 8x8 weather glyphs. Dots are transparent.
# Retain the approved 8x8 masks, sourcing all ink from SIMFARM.PAL.
# Retain the approved 8x8 masks, sourcing all ink from SIMFARM.PAL.
weatherInk = dict(zip('.YOWBSC',[palcolors[i] for i in (0,1,4,15,12,13,2)]))
weatherPixels = [
 # Clear
 ['...OO...','.O....O.','..OYYO..','O.YYYY.O','O.YYYY.O','..OYYO..','.O....O.','...OO...'],
 # Partly cloudy
 ['....OYY.','...OYYYY','...YYYYY','..W.OYYO','.WWW..O.','WWWWWW..','WWWWWWW.','.BBBBB..'],
 # Overcast
 ['........','....BB..','...BBBB.','.WW.SBBB','WWWW.SS.','WWWWWWW.','.BBBBB..','........'],
 # Rain
 ['..WW....','.WWWWWW.','WWWWWWWW','BBBBBBBB','........','..C.C.C.','.C.C.C..','C.C.C...'],
 # Snow
 ['C..WW..C','.W.WW.W.','..W..W..','WW.WW.WW','WW.WW.WW','..W..W..','.W.WW.W.','C..WW..C']]
assert all(len(rows)==8 and all(len(row)==8 for row in rows) for rows in weatherPixels)
emit('unsigned short weatherPal[7]',[(r>>3)|((g>>3)<<5)|((b>>3)<<10) for r,g,b in weatherInk.values()])
emit('unsigned char weatherIcons[5][64] __attribute__((aligned(4)))',
 [[0 if c=="." else 225+list(weatherInk).index(c) for c in ''.join(rows)] for rows in weatherPixels])
# Reserve OBJ palette slots 113..208 for intermediate tones. The control
# palette and HUD fonts remain in their original slots beginning at 209.
icons=[down(bar.crop((32*i,0,32*i+32,32)),(24,24),'ui') for i in range(9)]
sidebar=ed.resize((32,136),Image.Resampling.NEAREST)
for j in range(6):
 for col in range(2):
  x=16*col;y=round(j*24*136/208);stop=round((j+1)*24*136/208)
  src=ed.crop((24*col+3,24*j+3,24*col+21,24*j+21))
  sidebar.paste(down(src,(12,stop-y-4),'ui'),(x+2,y+2))
uiColors=fitPalette(icons+[sidebar]+portraits[::7],96,EGA)
nearestUI=mapper(uiColors)
emit('unsigned short uiPalette[96]',[(r>>3)|((g>>3)<<5)|((b>>3)<<10) for r,g,b in uiColors])
def uiIndex(c):
 if c in palcolors:return palcolors.index(c)+209
 return nearestUI(c)+113
uiart=[]
for i in range(9):
 a=icons[i]
 v=obj(a)
 for y in range(4):
  for x in range(4):uiart.append(v[y*3+x] if x<3 and y<3 else [0]*64)
# split at 128 pixels for the final 8px object
# GBA-only lettering for the two 32px sidebar buttons.
# Each row is a 5-bit mask. The shorter L and S leave room for the bevel.
buttonGlyphs={
 'P':(30,17,17,30,16,16,16),
 'L':(16,16,16,16,16,16,30),
 'A':(14,17,17,31,17,17,17),
 'N':(17,25,25,21,19,19,17),
 'T':(31,4,4,4,4,4,4),
 'S':(14,16,16,12,2,2,28),
 'R':(30,17,17,30,20,18,17),
 'Y':(17,17,17,10,4,4,4)}
for word16,y in [('PLANT',98),('SPRAY',113)]:
 x=2
 sidebar.paste(palcolors[12],(2,y,30,y+7))
 for ch in word16:
  width=4 if ch in 'LS' else 5
  for j,bits in enumerate(buttonGlyphs[ch]):
   for k in range(width):
    if bits&(16>>k):sidebar.putpixel((x+k,y+j),palcolors[0])
  x+=width+1
 assert x==31
# Extend the DOS Help bevel over the final two padding rows. Center the
# original question mark in the taller button without resampling its pixels.
sidebar.paste(sidebar.crop((0,131,32,134)),(0,133))
sidebar.paste(sidebar.crop((0,125,32,132)),(0,126))
uiart+=obj(sidebar)
emit('unsigned char controls[212][64] __attribute__((aligned(4)))',uiart)
emit('unsigned short controlPal[16]',[(r>>3)|((g>>3)<<5)|((b>>3)<<10) for r,g,b in palcolors])
# grey EGA status panels and text
out=[]
for background,ink in [(14,15),(12,0)]:
 for i in range(64):
  out.append([ink+1 if v&(128>>j) else background+1 for v in hudFont[32*i:32*i+8] for j in range(8)])
# Use a separate gray bank for DATE/FUNDS. Leave the original menu and
# forecast fonts alone, and leave the shortcut row's first pixel visible.
out.extend([[13]*8+glyph[:56] for glyph in out[64:128]])
emit('unsigned char statusFont[192][64] __attribute__((aligned(4)))',[[v+208 for v in a] for a in out])
buySource=bmp('buywndo')
base=buySource.resize((240,144),Image.Resampling.NEAREST)
for j,top in enumerate((4,23,42,62,81)):
 base.paste(down(buySource.crop((14,10+30*j,34,30+30*j)),(19,13),'ui'),(13,top+2))
# Align the original recessed value frames to full 8px font rows.
base.paste(palcolors[12],(156,67,232,137))
for y in (86,118):
 base.paste(buySource.crop((168,125,242,139)).resize((72,12),Image.Resampling.NEAREST),(159,y))
for x0 in (167,196):
 arrow=base.crop((x0,48,x0+22,62)).transpose(Image.Transpose.ROTATE_90)
 base.paste(arrow.resize((22,14),Image.Resampling.NEAREST),(x0,48))
arrows=base.crop((164,45,224,66))
base.paste(palcolors[12],(164,45,224,66))
base.paste(arrows,(164,49))
# Fit the inner picture and map preview to the exact 8px tile rectangles.
empty=bmp('fdstatus').crop((30,6,66,42))
for x,y,w,h in ((48,8,96,40),(176,16,32,24)):
 base.paste(palcolors[12],(42,2,155,54) if w==96 else (161,1,231,45))
 for a,b in ((0,2),(2,34),(34,36)):
  for c,d in ((0,2),(2,34),(34,36)):
   dx={0:-2,2:0,34:w,36:w+2}
   dy={0:-2,2:0,34:h,36:h+2}
   base.paste(empty.crop((a,c,b,d)).resize((dx[b]-dx[a],dy[d]-dy[c]),0),(x+dx[a],y+dy[c]))
emit('unsigned char shopFrame[540][64] __attribute__((aligned(4)))',[encode(t) for t in cells(base)])
# BUY: invert the DOS bevel, lower the untouched icon by one pixel.
buyPressed=[]
buyRows=[]
for top in (4,23,42,62,81):
 im=base.copy()
 for y in range(top,top+18):
  for x in range(9,36):
   if x in (9,35) or y in (top,top+17):tone=1
   elif x<=11 or y<=top+1:tone=14
   elif x>=33 or y==top+16:tone=15
   else:tone=13
   im.putpixel((x,y),palcolors[tone])
 im.paste(base.crop((13,top+2,32,top+15)),(14,top+3))
 y0=top//8*8
 buyRows.append(y0//8)
 buyPressed.append([encode(t) for t in cells(im.crop((8,y0,40,y0+32)))])
emit('unsigned char buyRows[5]',buyRows)
emit('unsigned char buyPressed[5][16][64] __attribute__((aligned(4)))',buyPressed)
silver=encode(Image.new('RGB',(8,8),palcolors[12]))[0]
emit('unsigned char shopFont[64][64] __attribute__((aligned(4)))',[[1+pal[1:].index(min(pal[1:])) if x==1 else silver for x in a] for a in out[64:128]])
def card13(i):
 return [encode(t) for t in cells(portraits[i])]
emit('unsigned char pictures[80][60][64] __attribute__((aligned(4)))',[card13(i) for i in range(80)])
# DOS window wood trim and EGA typography in the temporary tile bank
frame=bmp('popup')
def cutout(x,y):return encode(frame.crop((x,y,x+8,y+8)))
letters=' ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789$><'
black=1+pal[1:].index(min(pal[1:]))
font=[[black if x==1 else silver for x in out[64+ord(ch)-32]] for ch in letters]
emit('unsigned char panelTiles[48][64] __attribute__((aligned(4)))',font+[cutout(x,y) for x,y in [(0,0),(8,0),(248,0),(0,32),(248,32),(0,184),(8,184),(248,184)]])
# Retain original pixels, darken only the selected DOS control using EGA greys.
# The three full-width DOS buttons are 22, 22 and 20 pixels high.
sidebarEdges=[round(v*136/208) for v in (0,24,48,72,96,120,144,166,188,208)]
emit('unsigned char editEdges106[10]',sidebarEdges)
pressed=[]
for idx in range(15):
 a=sidebar.copy()
 x=16*(idx%2) if idx<12 else 0
 row=idx//2 if idx<12 else idx-6
 y,h=sidebarEdges[row:row+2]
 for j in range(y,h):
  for i in range(x,x+(16 if idx<12 else 32)):
   if i in (x,x+(15 if idx<12 else 31)) or j in (y,h-1):
    a.putpixel((i,j),palcolors[1])
    continue
   if idx==0:continue  # Preserve the white hand and its shaded outline.
   c=a.getpixel((i,j))
   if c==palcolors[12]:a.putpixel((i,j),palcolors[13])
   elif c==palcolors[15]:a.putpixel((i,j),palcolors[14])
 pressed.append(obj(a))
emit('unsigned char pressed[15][68][64] __attribute__((aligned(4)))',pressed)
exec(open('art14.py',encoding='utf-8').read())
# The DOS window bar uses tiles 0, 1 and 2 of EGA16TIL.TIL.
def trim16(n):return tile(n).resize((8,8),Image.Resampling.NEAREST)
def mask16(c):
 p=(ord(c)-32)*32
 return Image.frombytes('1',(8,8),bytes(hudFont[p:p+8]))
def wood16(c):
 a=trim16(1);a.paste(palcolors[15],(0,0,8,8),mask16(c));return a
emit('unsigned char woodFont[60][64] __attribute__((aligned(4)))',[encode(wood16(' ' if i==33 else chr(i))) for i in range(33,91)]+[encode(trim16(0)),encode(trim16(2))])
bar16=Image.new('RGB',(240,8))
for i in range(30):bar16.paste(trim16(0 if i==0 else 2 if i==29 else 1),(8*i,0))
for i,c in enumerate("BUY"):bar16.paste(palcolors[15],(108+8*i,0,116+8*i,8),mask16(c))
line16=Image.new('L',(240,8));x=0
for c in '[]:TYPE @_:ITEM  B:CLOSE A:BUY':
 line16.paste(255,(x,0,x+8,8),mask16(c));x+=8
assert x==240
emit('unsigned char buyBars[60][64] __attribute__((aligned(4)))',[encode(t) for t in cells(bar16)]+[list(t.getdata()) for t in cells(line16)])
stormPics=[]
for name in ['tornado','swarm']:
 raw=files[name+'.spr'];frames,height,stride,size,key=struct.unpack_from('<5H',raw)
 assert frames==4 and len(raw)==10+frames*5*size
 for i in range(frames):
  src=raw[10+i*size*5:]
  a=planar(src[size:],stride*8,height).convert('RGBA')
  a.putalpha(Image.frombytes('1',a.size,src[:size]).convert('L'))
  a=a.resize((stride*4,height//2),Image.Resampling.LANCZOS)
  pic=Image.new('RGBA',(32,32));pic.paste(a,(0,0))
  dots=[]
  for yy in range(0,32,8):
   for xx in range(0,32,8):
    part=pic.crop((xx,yy,xx+8,yy+8))
    for r,g,b,alpha in part.getdata():
     dots.append(0 if alpha<75 else 209+min(range(16),key=lambda t:sum((u-v)**2 for u,v in zip((r,g,b),palcolors[t]))))
  stormPics.append(dots)
emit('unsigned char stormPic[8][1024] __attribute__((aligned(4)))',stormPics)
townStart=[]
for n in range(8):
 raw=z.read(f'SimFarm/SCEN{n}.SSM')
 j=raw[136975]*12+raw[136976]
 assert raw[135796+j*7]==2
 townStart.append([j,raw[135795+7*j],word(raw,137020)])
emit('unsigned short townStart[8][3]',townStart)
