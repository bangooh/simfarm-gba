"""Offline GBA art conversion. All shapes and sampled colors come from DOS data."""
from PIL import Image,ImageFilter,ImageEnhance
from collections import Counter
from functools import lru_cache
from math import isqrt
from map import tile,files,planar,z
from inspectart import pal as ega
import struct
EGA=list(dict.fromkeys(struct.iter_unpack('BBB',ega[:48])))
def cropArt(src,key,j):
 # Filter the rolled furrow texture horizontally, but not the tree crowns
 # or the four quadrants of the crop portrait. Preserve crop-row spacing.
 if j>=8 or key.split('/')[-1].upper() in ('GRAPES.CRP','ALMONDS.CRP','APPLES.CRP','ORANGES.CRP'):
  return down(src,(8,8),'crop')
 strip=Image.new('RGB',(48,16))
 for pos in (0,16,32):strip.paste(src,(pos,0))
 reduced=strip.filter(ImageFilter.GaussianBlur((.86,.34))).resize((24,8),Image.Resampling.LANCZOS)
 clean=reduced.crop((8,0,16,8))
 return Image.blend(clean,down(src,(8,8),'crop'),.34)

def down(src,size,kind='scene'):
 # No sampling across frame boundaries. Integrate fine DOS dithering before
 # restoring edges at the target resolution, with no output dithering.
 if src.size==size:return src
 if kind=='soil':
  # Infinite repeating soil: wrap kernel across tile edges.
  a=Image.new('RGB',(48,48))
  for y in range(3):
   for x in range(3):a.paste(src,(16*x,16*y))
  a=a.filter(ImageFilter.GaussianBlur(.91)).resize((24,24),Image.Resampling.BICUBIC)
  return a.crop((8,8,16,16))
 box=src.resize(size,Image.Resampling.BOX)
 if kind=='scene':
  # Exact 2:1 area coverage without transparent seams on adjacent buildings.
  a=Image.blend(box,src.resize(size,Image.Resampling.LANCZOS),.38)
  a=a.filter(ImageFilter.UnsharpMask(.82,54,10))
 elif kind=='crop':
  a=Image.blend(box,src.resize(size,Image.Resampling.LANCZOS),.52)
  a=a.filter(ImageFilter.UnsharpMask(.78,45,14))
  # Keep the brightest leaf in each 2x2 footprint where the soil dominates.
  if src.size==(16,16):
   pix=list(a.getdata())
   for j,(r,g,b) in enumerate(pix):
    x=2*(j%8);y=2*(j//8)
    block=[src.getpixel((x+dx,y+dy)) for dy in (0,1) for dx in (0,1)]
    if all(c in ((146,113,57),(130,65,4)) for c in block):
     pix[j]=tuple((v+2*w)//3 for v,w in zip(box.getpixel((j%8,j//8)),tuple((2*u+v)//3 for u,v in zip(EGA[7],EGA[10]))))
     continue
    greens=[c for c in block if c[1]>c[0]+65 and c[1]>c[2]+65]
    if len(greens)>=2:
     peak=max(greens,key=lambda c:c[1])
     pix[j]=tuple((v*4+w)//5 for v,w in zip((r,g,b),peak))
   a.putdata(pix)
 elif kind=='portrait':
  # Drop isolated checkerboard noise, then restore the subject silhouette.
  a=src.filter(ImageFilter.GaussianBlur(.51)).resize(size,Image.Resampling.LANCZOS)
  a=a.filter(ImageFilter.UnsharpMask(1.05,72,8))
 elif kind=='ui':
  a=src.resize(size,Image.Resampling.LANCZOS).filter(ImageFilter.UnsharpMask(.72,52,9))
 else:raise ValueError(kind)
 return ImageEnhance.Color(a).enhance({'crop':1.06,'scene':1.06,'portrait':1.025,'ui':1.04}[kind])
def rgb5(c):return tuple(min(31,(v+4)//8)*8 for v in c)
def fitPalette(images,quota,required):
 # Reserve exact EGA entries and flatten frequencies to protect small details.
 hist=Counter()
 for a in images:
  for n,c in a.getcolors(a.width*a.height):hist[rgb5(c)]+=n
 colors=list(dict.fromkeys(tuple(v&248 for v in c) for c in required))
 for c in colors:hist.pop(c,None)
 samples=[c for c,n in sorted(hist.items()) for _ in range(1+isqrt(n))]
 train=Image.new('RGB',(len(samples),1));train.putdata(samples)
 reduced=train.quantize(quota-len(colors),method=Image.Quantize.MEDIANCUT,dither=0)
 for n,i in sorted(reduced.getcolors(),reverse=True):
  c=rgb5(tuple(reduced.getpalette()[i*3:i*3+3]))
  if c not in colors:colors.append(c)
 for c,n in hist.most_common():
  if len(colors)==quota:break
  if c not in colors:colors.append(c)
 assert len(colors)==quota
 return colors
def mapper(colors):
 @lru_cache(None)
 def nearest(c):
  r,g,b=c
  return min(range(len(colors)),key=lambda i:3*(r-colors[i][0])**2+4*(g-colors[i][1])**2+2*(b-colors[i][2])**2)
 @lru_cache(None)
 def index(c):return nearest(tuple(v&248 for v in c) if c in EGA else rgb5(c))
 return index
def background():
 world=[down(tile(i),(8,8),'soil' if 21<=i<=31 else 'scene') for i in range(880)]
 crops=[]
 for k in sorted(z.namelist()):
  if k.upper().endswith('.CRP'):
   b=z.read(k)
   crops.extend(cropArt(planar(b[j*128:],16,16),k,j) for j in [*range(8),36,37,38,39,40,41])
 portraits=[down(planar(files['alltiles.btl'][22+3586*i:],112,64),(96,40),'portrait') for i in range(80)]
 # Preserve the actual soil tones even when they occupy few unique source tiles.
 required=EGA+[(v,v,v) for v in range(0,256,16)]
 for i in (21,24,27,28,29):
  required.extend(rgb5(c) for n,c in sorted(world[i].getcolors(),reverse=True)[:5])
 colors=fitPalette(world*3+crops*4+portraits,254,required)
 return world,portraits,colors,mapper(colors)
