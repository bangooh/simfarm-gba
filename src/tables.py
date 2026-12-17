from read import *
import json
def table(f,k,x): print('static const '+k+'='+json.dumps(x).replace('[','{').replace(']','}')+';',file=f)
t=struct.unpack('<960H',files['townly0.cmp'])
layout=[[t[(y+8*(v//5))*40+8*(v%5)+x] for x in range(8) for y in range(8)] for v in range(15)]
town=[];farmhouse=[];origin=[]
for i in range(8):
 b=z.read(f'SimFarm/SCEN{i}.SSM')
 town.append([b[135795+j*7] if b[135796+j*7]==2 else 255 for j in range(144)])
 farmhouse.append(12*b[136928]+b[136930])
 origin.append([b[136971],b[136973]])
 for j,v in enumerate(town[-1]):
  if v==255:continue
  same=sum((struct.unpack_from('<H',b,86724+5*((j//12*8+x)*96+j%12*8+y))[0]&1023)==layout[v&15][8*x+y] for x in range(8) for y in range(8))
  assert same>=20,(i,j,same)
with open('worlddata.h','w') as f:
 table(f,'unsigned short townTiles[15][64]',layout)
 table(f,'unsigned char openingTown[8][144]',town)
 table(f,'unsigned char homeLot[8]',farmhouse)
 table(f,'unsigned char hub[8][2]',origin)
with open('worlddata.h','a') as f:
 cars=[]
 for n in range(8):
  b=z.read('SimFarm/SCEN%d.SSM'%n)
  rows=[[x,y,d,t+1] if flags&1 else [0]*4 for flags,x,y,d,t in struct.iter_unpack('<HHHBB',b[39556:39684])]
  assert sum(r[3]>0 for r in rows)==b[39555]
  cars.append(rows)
 table(f,'unsigned char townCars[8][16][4]',cars)
