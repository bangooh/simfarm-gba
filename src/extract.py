from pack import *
import json,textwrap,re
def c(x):return json.dumps(x).replace('[','{').replace(']','}')
db=open('db.h','w')
def emit(t,x):print('static const '+t+'='+c(x)+';',file=db)
keys=sorted(s.rsplit('/',1)[1] for s in z.namelist() if s.endswith('.CRP'))
assert len(keys)==24
names=[];cards=[];art=[]
def encode(img):
 if img.size!=(8,8):img=down(img,(8,8),'crop')
 return [1+indexColor(c) for c in img.getdata()]
for key in keys:
 b=z.read('SimFarm/CROPS/'+key)
 names.append(b[5376:5391].decode().strip().upper())
 lines=[]
 for line in b[5632:].decode('cp437').replace('@','').replace('\r\n',' ').split('~')[1:]:
  lines+=textwrap.wrap(' '.join(line.upper().split()),27)
 cards.append(lines)
 art.append([encode(cropArt(planar(b[j*128:],16,16),key,j)) for j in [36,37,38,39,0,1,2,3,4,5,6,7,40,41]])
assert max(map(len,cards))<=13
emit('char cropName[24][18]',names);emit('char notes[24][13][28]',cards)
emit('unsigned char crp[24][14][64] __attribute__((aligned(4)))',art)
# SCHEDULE uses each full DOS week tile and the four portrait quadrants.
def fieldPixels108(im):
 return [1+indexColor(c) for c in im.getdata()]
def portrait108(parts):
 im=Image.new('RGB',(32,32))
 for i,t in enumerate(parts):im.paste(t,((i%2)*16,(i//2)*16))
 return fieldPixels108(im.resize((24,24),Image.Resampling.LANCZOS))
def crop108(key):
 b=z.read('SimFarm/CROPS/'+key)
 return portrait108([planar(b[j*128:],16,16) for j in range(36,40)])
emit('unsigned char fieldCrop108[24][576]',[crop108(k) for k in keys])
emit('unsigned char fieldTool108[6][576]',[portrait108([tile(i+j) for j in range(4)]) for i in (655,631,603,619,623,659)])
emit('unsigned char fieldFont108[64][8]',[list(hudFont[i*32:i*32+8]) for i in range(64)])
def phases107(key):
 b=z.read('SimFarm/CROPS/'+key)
 return [fieldPixels108(planar(b[j*128:],16,16)) for j in [*range(8),40,41]]
emit('unsigned char strip107[24][10][256]', [phases107(k) for k in keys])
emit('unsigned char marks107[3][256]',[fieldPixels108(tile(i)) for i in (440,198,209)])
sc=[];fields=[];items=[];cash=[];years=[]
codes=[0,1,2,3,4,5,7,8,*range(64,73),*range(160,164),*range(220,224),*range(192,208)]
for n in range(8):
 b=z.read('SimFarm/SCEN%d.SSM'%n)
 slots=[keys.index(b[i:i+14].split(b'\0')[0].decode().upper()) for i in range(135571,135795,14)]
 sc.append(slots)
 a=[list(b[i:i+5]) for i in range(17931,17931+68*64,68) if b[i+2:i+4]==bytes([8,8])]
 for x,y,w,h,s in a:
  assert ids(n)[x*96+y]==539+4*s
 fields.append(a)
 cash.append(struct.unpack_from('<I',b,136932)[0]);years.append(struct.unpack_from('<H',b,136947)[0])
 rec={}
 for j in range(133524,135378,18):
  it,ty,q,cost=struct.unpack_from('<4H',b,j)
  if it and ty not in rec:rec[ty]=[it,q,cost]
 items.append([rec[k][1:] for k in codes])
emit('unsigned char slots[8][16]',sc);emit('unsigned char farm[8][16][5]',fields);emit('unsigned char count[8]',list(map(len,fields)))
emit('unsigned int startCash[8]',cash);emit('unsigned short year[8]',years)
emit('unsigned short stock[8][41][2]',items)
def name(it):return files['itemtext.dat'][128*it:128*it+18].decode('latin1').strip().split('~')[0].split('@')[0].splitlines()[0].upper()
labels=[name(rec[i][0]) for i in codes[:25]]
print(labels,names,sum(map(len,fields)))
emit('char label[25][20]',labels)
b=files['click.voc'];assert b[26]==1 and b[31]==0
emit('unsigned char click[4096] __attribute__((aligned(4)))',[i^128 for i in b[32:30+int.from_bytes(b[27:30],'little')]])
print('#define PERIOD',round(16777216*(256-b[30])/1000000),file=db)
stores=[]
for n in range(8):
 b=z.read('SimFarm/SCEN%d.SSM'%n)
 st=[]
 for j in range(24589,24589+70*99,70):
  t=b[j]
  if t in range(66,70) and b[j+1]==0:
   size=[6,9,9,12][t-66]
   mask=sum(1<<i for i in range(size) if b[j+58+i] or struct.unpack_from('<H',b,j+10+2*i)[0]!=217)
   st.append([t,b[j+4],b[j+5],size,mask])
 assert len(st)==sum(x[0] for x in items[n][10:14]),(n,st)
 stores.append(st)
print('stores',list(map(len,stores)))
emit('unsigned short depot[8][24][5]',stores)
emit('unsigned char nstore[8]',list(map(len,stores)))
contents=[]
for n in range(8):
 b=z.read('SimFarm/SCEN%d.SSM'%n)
 records=[]
 for j in range(24589,24589+70*99,70):
  if b[j] in range(66,70) and b[j+1]==0:
   # Livestock in a stall also has a live SSM animal record. Its position
   # must follow the herd, never a second permanent item in the depot.
   slots=struct.unpack_from('<12H',b,j+34)
   records.append([codes.index(k)+1 if k in codes and not 160<=k<=163 else 0 for k in slots])
 contents.append(records)
emit('unsigned char contents[8][24][12]',contents)
def detail(i):
 p=rec[i][0]*128
 s=files['itemtext.dat'][p+32:p+128].decode('cp437').replace('@','').replace('~',' ')
 return textwrap.wrap(' '.join(s.upper().split()),27)
emit('char about[25][8][28]',[detail(i) for i in codes[:25]])
