# DOS species tables and SSM records. Keep slot headings independent of cell art.
for offset,name in [(0x86980,'adultWeeks'),(0x86984,'gestation'),(0x86988,'foodStep'),(0x8698c,'drinkStep'),(0x869c8,'drinkLimit'),(0x869cc,'foodLimit')]:
 emit('unsigned char '+name+'[4]',list(exe[offset:offset+4]))
emit('unsigned short lifeWeeks[4]',list(struct.unpack_from('<4H',exe,0x86978)))
flocks=[];stations=[];retail=[]
for n in range(8):
 b=z.read(f'SimFarm/SCEN{n}.SSM')
 rows=[]
 for j in range(3,8195,32):
  if b[j+2]&32:
   rows.append([word(b,j+10),b[j],b[j+1],b[j+6]-160,b[j+4]&7,b[j+5],b[j+13],b[j+14],b[j+8],b[j+2]&3,b[j+28]])
 flocks.append(rows or [[0]*11])
 feed=[]
 for j in range(33411,39555,12):
  if b[j+10]&32 and word(b,j) in (299,300):
   feed.append([word(b,j+2),b[j+8],b[j+9]+128*(word(b,j)==300)])
 assert len(feed)<=96
 stations.append(feed or [[0]*3])
 prices0={t:c for i,t,q,c in struct.iter_unpack('<4H10x',b[133524:135378]) if i}
 retail.append([prices0[k] for k in (300,299,303,304)])
emit('unsigned short openingFlock[8][57][11]',flocks)
emit('unsigned short openingFeed[8][96][3]',stations)
emit('unsigned short supplyCost[8][4]',retail)
levels=[];shore=[]
for n in range(8):
 b=z.read(f'SimFarm/SCEN{n}.SSM')
 levels.append([[b[j+4],b[j+5],word(b,j+10)] for j in range(24589,24589+126*70,70) if word(b,j)==72 and b[j+2]&32] or [[0]*3])
 edge=[int(bool(word(b,86724+5*i)&8192)) for i in range(9216)]
 shore.append([sum(edge[i+j]<<j for j in range(8)) for i in range(0,9216,8)])
emit('unsigned char towerStart[8][12][3]',levels)
emit('unsigned char waterEdge[8][1152]',shore)
properties=[];reach=[]
for n in range(8):
 raw=z.read(f'SimFarm/SCEN{n}.SSM')
 parcels=[];flags=[]
 for idx in range(144):
  x,y=idx//12*8,idx%12*8
  owner=raw[135796+7*idx];level=raw[135801+7*idx]>>4
  cells=[(x+i)*96+y+j for i in range(8) for j in range(8)]
  assert all((owner==1)==bool(raw[86727+5*p]&8) for p in cells)
  water=sum(bool(raw[86725+5*p]&16) for p in cells)
  parcels.append([owner,level,water])
 owned=sum(r[0]!=0 for r in parcels)
 value=sum(15000+16*(8+l)+100*owned+500*w for t,l,w in parcels if t==1)
 if n==2:assert value==475404 and value//3==158468
 properties.append(parcels)
emit('unsigned char parcelInfo[8][144][3]',properties)
dryMasks=[];floodMasks=[]
for n in range(8):
 raw=z.read(f'SimFarm/SCEN{n}.SSM')
 w=[word(raw,86724+i*5) for i in range(9216)]
 dry=[0]*1152;flood=[0]*9216
 for i,t in enumerate(w):
  x,y=divmod(i,96)
  if t&0x3000 and t&2047 not in (120,121,172,173):
   if sum(0<=a<96 and 0<=b<96 and bool(w[a*96+b]&0x3000) for a in range(x-1,x+2) for b in range(y-1,y+2))<=6:
    dry[i//8]|=1<<(i%8);w[i]&=~8192
  if t&4096 and x<94 and y<94:
   for a in range(max(0,x-2),x+1):
    for b in range(max(0,y-1),y+2):
     j=a*96+b
     if not flood[j] and w[j]&2047 not in (172,173):flood[j]=1+(x*94+y)//64
 dryMasks.append(dry);floodMasks.append(flood)
emit('unsigned char dryTiles[8][1152]',dryMasks)
emit('unsigned char floodPass[8][9216]',floodMasks)
emit('unsigned char shocks[24][5]',[[z.read('SimFarm/CROPS/'+k)[5396+j] for j in (50,51,52,16,18)] for k in keys])
