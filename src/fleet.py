# 56-byte vehicle records and object IDs.
fleet=[];mounted=[];cuts=[0];outdoor=[0]
for n in range(8):
 b=z.read(f'SimFarm/SCEN{n}.SSM')
 for j in range(10739,17851,56):
  if not b[j+2]&32:continue
  k=b[j];d=b[j+15];x,y=b[j+5:j+7]
  assert k in (0,1,2,3,4,5,7) and x<96 and y<96 and d in (0,2,4,6)
  if not b[j+2]&4:
   assert word(b,86726+5*(x*96+y))&2047==[848,852,856,868,860,876,0,896][k]
   mounted.append(len(fleet))
  fleet.append([k,x,y,d,b[j+17],b[j+18],0 if b[j+2]&4 else len(mounted)])
 assert len(fleet)-cuts[-1]==word(b,10737)
 cuts.append(len(fleet));outdoor.append(len(mounted))
assert len(fleet)==212 and len(mounted)==67
emit('unsigned char fleetData[212][7]',fleet)
emit('unsigned char outIndex[67]',mounted)
emit('unsigned char fleetOffset[9]',cuts)
emit('unsigned char outOffset[9]',outdoor)
