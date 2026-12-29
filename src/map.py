from inspectart import *
from collections import Counter
tiles=sheet('ega16til.til',16,16,32)
def tile(i):
 x,y=i%32*16,i//32*16
 return tiles.crop((x,y,x+16,y+16))
def ids(n):
 b=z.read('SimFarm/SCEN%d.SSM'%n)
 region=[int.from_bytes(b[i:i+2],'little')&1023 for i in range(86724,132804,5)]

 # DOS stores each starting trough both in the map and in the supply list.
 # Only drawStations owns the visible trough. Restore its underlying soil
 # here so the ROM map and the buildable-land mask agree, even on old saves.
 soil=b[86728:132804:5]
 base=soil_base(region,soil)
 for i,t in enumerate(region):
  if t in (175,176):
   region[i]=base+(soil[i]>>2)
 return region

def soil_base(region,soil):
 return Counter(v-(soil[i]>>2) for i,v in enumerate(region) if 21<=v<=31).most_common(1)[0][0]
