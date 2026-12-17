from map import *
from reduce21 import cropArt,down,background,fitPalette,mapper,EGA
world,portraits,colors,indexColor=background()
p=bytes(3)+bytes(v for c in colors for v in c)+bytes([255]*3)
gfx=bytearray(1+indexColor(c) for a in world for c in a.getdata())
# Four unused HUD characters carry the solid arrows of the DOS scroll controls.
hudFont=bytearray(files['egafont.fnt'])
# Take only the triangle from the 16px DOS up button, without its shaft.
tip=tile(4).crop((4,3,11,7)).convert('L').point(lambda p:255 if p==0 else 0)
tip=tip.resize((7,6),Image.Resampling.BOX)
for ch,angle in zip("[]@_",[0,180,90,270]):
 mask=Image.new("L",(7,7));mask.paste(tip,(0,1));mask=mask.rotate(angle)
 pos=(ord(ch)-32)*32
 hudFont[pos:pos+8]=bytes([sum(128>>x for x in range(7) if mask.getpixel((x,y))>=120) for y in range(7)]+[0])
for i in range(64):
 for v in hudFont[32*i:32*i+8]:
  gfx.extend(255 if v&(128>>j) else 0 for j in range(8))
maps=[v for n in range(8) for v in ids(n)]
assert max(maps)<880
pal=[(r>>3)|((g>>3)<<5)|((b>>3)<<10) for r,g,b in struct.iter_unpack('BBB',p)]
with open('rom.h','w') as f:
 for name,vals in [('palette',pal),('graphics',struct.unpack('<%dH'%(len(gfx)//2),gfx)),('maps',maps)]:
  print('const unsigned short '+name+'[]={'+','.join(map(str,vals))+'};',file=f)
