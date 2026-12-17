# Key only the two DOS soil colors at 16x16. The foreground stays independent
# of any ground palette until after the final 8x8 RGBA image has been built.
from map import tile,ids
from PIL import Image
features=list(range(131,147))+list(range(535,539))
soilPaint={(146,113,57),(130,65,4)}
def cutout16(t):
 src=tile(t)
 foreground=src.convert('RGBA')
 foreground.putalpha(Image.frombytes('L',src.size,bytes(0 if c in soilPaint else 255 for c in src.getdata())))
 assert all(c[:3]==orig and c[3]==(0 if orig in soilPaint else 255)
            for orig,c in zip(src.getdata(),foreground.getdata()))
 return foreground

def silhouette(t,src):
 # Separate small ground flecks from foliage at source resolution.
 im=src.copy()
 def green(p):return p[1]>max(p[0],p[2])
 unseen={(x,y) for y in range(16) for x in range(16) if src.getpixel((x,y))[3]}
 for foliage in (True,False):
  group={p for p in unseen if green(src.getpixel(p))==foliage}
  while group:
   comp=[group.pop()]
   for x,y in comp:
    for p in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
     if p in group:
      group.remove(p)
      comp.append(p)
   if len(comp)<=(3 if foliage else 1) or (foliage and t>=535):
    for p in comp:
     col=src.getpixel(p)
     if not foliage and (min(col[:3])>=130 or col[2]>100):continue
     im.putpixel(p,(*col[:3],0))
 # The DOS tree shadow is a black/gray dither truncated at the cell border.
 # Keep contact shadows near the canopy, discard the trailing dither.
 if t<535:
  leaves=[p for p in unseen if green(im.getpixel(p)) and im.getpixel(p)[3]]
  for x,y in unseen:
   r,g,b,a=im.getpixel((x,y))
   if not a or not (r==g==b and r<=65):continue
   d=min((x-u)**2+(y-v)**2 for u,v in leaves)
   if d> (25 if r else 36) or (r and d>10 and (y>=14 or x>=14)):
    im.putpixel((x,y),(r,g,b,0))
 return im

def reduceForeground(t,src):
 # Use premultiplied RGB and area coverage so no keyed brown can leak into edges.
 src=silhouette(t,src)
 premul=src.convert('RGBa')
 box=premul.resize((8,8),Image.Resampling.BOX)
 sharp=premul.resize((8,8),Image.Resampling.LANCZOS)
 scaled=Image.blend(box,sharp,.42).convert('RGBA')
 scaled.putalpha(box.getchannel('a'))
 for y in range(8):
  for x in range(8):
   r,g,b,a=scaled.getpixel((x,y))
   if not a:continue
   group=[p[:3] for p in src.crop((2*x,2*y,2*x+2,2*y+2)).getdata() if p[3]]
   if t>=535:
    # Keep the small specular facets on the original stones.
    light=max(group,key=lambda c:min(c))
    if min(light)>=130:
     r,g,b=[(u+2*v)//3 for u,v in zip((r,g,b),light)]
   else:
    leaf=max(group,key=lambda c:c[1]-max(c[0],c[2]))
    if leaf[1]>max(leaf[0],leaf[2])+70:
     r,g,b=[(3*u+v)//4 for u,v in zip((r,g,b),leaf)]
   if a==64 and t<535 and not any(min(c)>=130 or c[2]>100 for c in group):a=0
   scaled.putpixel((x,y),(r,g,b,a))
 return scaled

def composite(foreground,soil):
 bg=Image.new('RGBA',(8,8))
 bg.putdata([(*colors[k-1],255) for k in soil])
 combined=Image.alpha_composite(bg,foreground).convert('RGB')
 out=[1+indexColor(c) if px[3] else k for c,px,k in zip(combined.getdata(),foreground.getdata(),soil)]
 assert all(a[3] or o==s for a,o,s in zip(foreground.getdata(),out,soil))
 return out
originals=[cutout16(t) for t in features]
masks=[reduceForeground(t,src) for t,src in zip(features,originals)]
scenery=[]
for n in range(8):
 assert all(not (635<=v<683 or 848<=v<880) for v in ids(n))
 variants=[]
 for s in range(4):
  b=bases[n]+s
  assert 21<=b<=31
  variants.extend(composite(mask,gfx[b*64:(b+1)*64]) for mask in masks)
 scenery.append(variants)
emit('unsigned char terrainArt[8][80][64] __attribute__((aligned(4)))',scenery)
for t,original,small in zip(features,originals,masks):
 original=silhouette(t,original)
 for y in range(8):
  for x in range(8):
   coverage=sum(original.getpixel((2*x+i,2*y+j))[3] for i in range(2) for j in range(2))
   assert (coverage==255 and not small.getpixel((x,y))[3]) or abs(4*small.getpixel((x,y))[3]-coverage)<=4
