from inspectart import *
colors=list(struct.iter_unpack('BBB',pal[:48]))
with open('flightdata.h','w') as out:
 print('static const unsigned char flightPic[18][256] __attribute__((aligned(4)))={',file=out)
 for name in ['airplane','apshadow','cropdust']:
  raw=files[name+'.spr']
  n,h,w,size,key=struct.unpack_from('<5H',raw)
  assert (h,w,size)==(32,4,128)
  for i in range(n):
   src=raw[10+i*size*5:]
   a=planar(src[size:],32,32).convert('RGBA')
   a.putalpha(Image.frombytes('1',a.size,src[:size]).convert('L'))
   a=a.resize((16,16),Image.Resampling.LANCZOS)
   dots=[]
   for y in (0,8):
    for x in (0,8):
     for r,g,b,v in a.crop((x,y,x+8,y+8)).getdata():
      dots.append(0 if v<75 else 209+min(range(16),key=lambda k:sum((m-l)**2 for m,l in zip((r,g,b),colors[k]))))
   print('{'+','.join(map(str,dots))+'},',file=out)
 print('};',file=out)
# AIRPWNDO owns the stationary gauge shell. Only the original 48x24 opening changes.
base=planar(files['airpwndo.bmp'][8:],256,176)
a=base.resize((240,144),0)
gray=base.getpixel((65,12))
a.paste(gray,(8,0,232,137))
a.paste(base.crop((83,3,165,156)).resize((82,133),0),(75,3))
a.paste(gray,(77,5,155,134))
buttons=[]
def key(src,top,size):
 im=Image.new('RGB',(40,32),gray)
 im.paste(src.resize((size,size),Image.Resampling.LANCZOS),((40-size)//2,top))
 # Use the DOS inset border on the selected tool and active chemical.
 on=im.copy()
 x=(40-size)//2
 for k in range(2):
  for r,col in [((x+k,top+k,x+size-k,top+k+1),13),((x+k,top+k,x+k+1,top+size-k),13),((x+k,top+size-k-1,x+size-k,top+size-k),15),((x+size-k-1,top+k,x+size-k,top+size-k),15)]:
   on.paste(colors[col],r)
 buttons.extend([im,on])
for i in range(3):
 y=6+43*i
 a.paste(base.crop((96,8+48*i,152,40+48*i)),(88,y))
 a.paste(base.crop((96,42+48*i,152,50+48*i)),(88,y+34))
 a.paste(base.crop((22,42,58,54)).resize((44,12),0),(22,31+44*i))
for i in range(3):key(base.crop((21,3+55*i,59,41+55*i)),0,26)
for i in range(3):key(base.crop((197,5+40*i,235,43+40*i)),1,30)
def command(y):
 im=base.crop((197,y,241,y+20)).resize((40,16),0)
 im.paste(gray,(2,3,38,13))
 if y==125:im.paste(base.crop((206,131,236,140)),(5,4))
 else:im.paste(base.crop((200,152,239,161)).resize((36,9),Image.Resampling.LANCZOS),(2,4))
 return im
commands=[]
for y in (125,146):
 im=command(y)
 pressed=im.copy()
 for r,c in [((1,1,39,3),13),((1,1,3,15),13),((2,13,39,15),15),((37,1,39,15),15)]:pressed.paste(colors[c],r)
 commands.extend([im,pressed])
# The 24-pixel dynamic part begins at different offsets inside its 32-pixel tile block.
faces=[]
for i in range(3):
 y=(8,56,96)[i]
 for n in range(5):
  part=a.crop((96,y,144,y+32))
  part.paste(planar(files['fldgrph.til'][576*(n+(0 if i==2 else 10)):],48,24),(0,14+43*i-y))
  faces.append(part)
with open('rom.h') as f: rgb=[int(k) for k in f.readline().split('{')[1].split('}')[0].split(',') if k.strip()]
def closest(c):
 return min(range(1,len(rgb)),key=lambda i:sum((((rgb[i]>>s)&31)*255//31-u)**2 for s,u in zip((0,5,10),c)))
from functools import lru_cache
closest=lru_cache(None)(closest)
with open('flightdata.h','a') as out:
 print('static const unsigned char airFrame[34560] __attribute__((aligned(4)))={',file=out)
 for y in range(0,144,8):
  for x in range(0,240,8):
   print(','.join(str(closest(c)) for c in a.crop((x,y,x+8,y+8)).getdata())+',',file=out)
 print('};',file=out)

def emit76(name,images):
 with open('flightdata.h','a') as out:
  print('static const unsigned char '+name+'[]['+str(images[0].width*images[0].height)+'] __attribute__((aligned(4)))={',file=out)
  for im in images:
   print('{'+','.join(str(closest(c)) for y in range(0,im.height,8) for x in range(0,im.width,8) for c in im.crop((x,y,x+8,y+8)).getdata())+'},',file=out)
  print('};',file=out)
emit76('airButtons76',buttons)
emit76('airFly76',commands)
emit76('airFaces76',faces)
