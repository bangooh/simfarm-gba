# Extract panels from DOS resources, keeping bevels unscaled where possible.
def fit(a,w,h):return down(a,(w,h),"ui") if w<=100 or h>=100 and w>=230 else a.resize((w,h),Image.Resampling.NEAREST)
def surface(k='popup'):return fit(bmp(k),240,144)
def part(dst,k,box,x,y,w,h):
 dst.paste(fit(bmp(k).crop(box),w,h),(x,y))
def inset(a,x,y,w,h):
 part(a,'sellwndo',(54,6,170,74),x,y,w,h)
def add(a):frames.append([encode(t) for t in cells(a)])
def blank(a,x,y,w,h):part(a,'popup',(32,32,64,64),x,y,w,h)
frames=[]
# 2-9 MAP
for scenario in range(8):
 a=surface('mapwndo')
 blank(a,6,0,227,116)
 part(a,'mapwndo',(8,0,70,153),6,5,40,100)
 inset(a,46,5,132,132)
 part(a,'mapwndo',(224,200,272,226),184,115,42,20)
 v=ids(scenario)
 tiles0=[encode(t) for t in cells(a)]
 for y0 in range(128):
  for x0 in range(128):
   tiles0[(1+y0//8)*30+6+x0//8][8*(y0%8)+x0%8]=gfx[64*v[(x0*3//4)*96+y0*3//4]+27]
 frames.append(tiles0)
# 10 sell
a=surface('sellwndo')
blank(a,8,0,224,120)
part(a,'sellwndo',(16,2,44,90),9,3,26,67)
part(a,'sellwndo',(16,96,32,192),14,74,16,59)
inset(a,37,4,190,48);inset(a,37,54,190,61)
add(a)
# 11 evaluation
a=surface('farmburo')
part(a,'evaluate',(14,111,146,178),5,3,135,140)
part(a,'evaluate',(150,111,282,178),141,3,94,140)
add(a)
# 12 weather
a=surface('weather')
blank(a,6,0,228,19)
blank(a,6,99,228,39)
blank(a,6,20,37,38);blank(a,187,20,46,39)
blank(a,186,59,47,40)
add(a)
skyFrames=[]
forecastArt=[]
for i in range(4):
 a=Image.new('RGB',(112,64))
 for j,k in enumerate(['wethsky','wethgrnd']):
  a.paste(planar(files[k+'.btl'][22+1794*i:],112,32),(0,j*32))
 window=bmp('weather').crop((89,36,241,132))
 window.paste(a,(23,12))
 forecastArt.append(obj(fit(window,64,64)))
 skyFrames.append([encode(t) for t in cells(fit(a,80,48))])
emit('unsigned char forecastArt[4][64][64] __attribute__((aligned(4)))',forecastArt)
emit('unsigned char skyFrames[4][60][64] __attribute__((aligned(4)))',skyFrames)
# 13 accounts
a=surface('cashflow')
for j in range(8):
 part(a,'cashflow',(135,24,182,40),12,j*16+3,215,16)
add(a)
# 14 bank
a=surface('bankterm')
part(a,'bankterm',(204,25,234,33),33,15,175,76)
add(a)
# 15 edit
a=surface('choscrop')
blank(a,6,0,228,118)
part(a,'choscrop',(14,46,146,178),5,3,150,81)
part(a,'choscrop',(158,46,288,178),157,3,78,81)
blank(a,8,118,224,19)
inset(a,5,85,230,56)
add(a)
# 16 futures
a=surface('futures')
blank(a,6,0,228,138)
inset(a,5,3,230,89);inset(a,5,93,115,45)
part(a,'futures',(258,173,306,197),193,122,38,16)
add(a)
# 17 general and 18 farm bureau
part0=surface();blank(part0,6,8,228,134);add(part0);add(surface('farmburo'))
emit('unsigned char frames[17][540][64] __attribute__((aligned(4)))',frames)
a=surface('fdstatus')
# Retain original instrument groups, replace downscaled labels with EGA type.
blank(a,77,6,87,19);blank(a,8,81,127,25)
blank(a,144,81,73,25)
blank(a,61,31,106,8)
blank(a,64,64,111,16)
blank(a,7,96,226,42)
blank(a,72,5,96,20)
blank(a,7,39,37,38)
blank(a,46,54,132,10)
additions=[a]
a=surface('choscrop')
blank(a,8,2,222,30)
blank(a,8,116,124,22)
additions.append(a)
emit('unsigned char fieldFrames[2][540][64] __attribute__((aligned(4)))',[[encode(t) for t in cells(a)] for a in additions])
# Composite dial faces are generated in extras54.py.
