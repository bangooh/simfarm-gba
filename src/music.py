from read import *
import subprocess,sys,os
from pathlib import Path
# The supplied English SBP2FM driver selects OPL, including four-operator
# records. Do not interpret these as the two-operator AdLib bank.
bankdata=z.read('SimFarm/SOUND/SIMFARM.OPL')
patch={}
for i in range(0,1086,6):
 p,b,o=struct.unpack_from('<BBI',bankdata,i)
 size=struct.unpack_from('<H',bankdata,o)[0]
 assert size in (14,25) and o+size<=len(bankdata)
 patch[p,b]=bankdata[o+2:o+size]
def events(data):
 a=data.index(b'EVNT');end=a+8+int.from_bytes(data[a+4:a+8],'big')
 it=iter(data[a+8:end]);tick=0;vol=[127]*16;prog=[0]*16;ev=[]
 def var():
  v=0
  while 1:
   t=next(it);v=v*128+(t&127)
   if t<128:return v
 for t in it:
  if t<128:tick+=t;continue
  if t==255 or t in (240,247):
   if t==255:next(it)
   for _ in range(var()):next(it)
   continue
  ch=t&15;op=t>>4;u=next(it);v=next(it) if op not in (12,13) else 0
  if op==12:prog[ch]=u
  if op==11 and u==7:vol[ch]=v
  # GENFARM uses XMIDI FOR 0 at tick zero and NEXT at 7199.
  # The next iteration starts here, before the trailing EVNT delay.
  if op==11 and u==117 and v>=64:break
  if op==9:
   dur=var()
   if not v:continue
   inst=patch[(u,127) if ch==9 else (prog[ch],0)]
   key=inst[0] if ch==9 else u+int.from_bytes(inst[:1],'little',signed=True)
   # SBP2FM 0x2598 maps velocity to the 16 values 82,85,...127.
   volume=(vol[ch]*127)//128
   if volume:volume+=1
   velocity=volume*(82+3*(v>>3))//128
   ev.append((tick,tick+dur,inst,key,velocity+bool(velocity)))
 return ev,tick
def compile_seq(data):
 ev,end=events(data)
 # OPL3 0+3,1+4,2+5 in both banks. The six unpaired channels
 # can play the 14-byte percussion patches at the same time.
 pairs=[bank+i for bank in (0,256) for i in range(3)]
 singles=[a+6 for a in pairs]
 avail=dict.fromkeys(pairs+singles,-1)
 pending={}
 cmd=[]
 def reg(t,a,v):cmd.append((t,a,v))
 reg(0,0x105,1)
 reg(0,0x104,63)
 for t,off,p,n,vel in ev:
  four=len(p)==23
  slot=min(pairs if four else singles,key=avail.get)
  if avail[slot]>t:cmd[pending[slot]]=None
  avail[slot]=off
  reg(t,0xb0+slot,0)
  # SBP2FM 0x2390 / 0x22A5 and 0x1D26. Bit 7 controls the second
  # operator pair's connection. Scale just the audible carriers.
  alg=(p[6]&1)|((p[6]>>6)&2 if four else 0)
  masks=((0,1,2,1)[alg],(2,2,2,3)[alg]) if four else (2+alg,)
  for pair,mask in enumerate(masks):
   ch=slot+pair*3
   feedback=(p[6]&15) if not pair else (p[6]>>7)
   reg(t,0xc0+ch,48|feedback)
   r=(ch//256)*256+(ch%256)//3*8+ch%3
   for op in range(2):
    for h,base in enumerate((32,64,96,128,224)):
     val=p[1+11*pair+6*op+h]
     if h==1 and mask&(1<<op):
      val=(val&192)|(63-((63-(val&63))*vel//127))
     reg(t,base+r+3*op,val)
  # SBP2FM 0x2092..0x210b. None of the eight tracks bend pitch.
  note=n-12
  while note<0:note+=12
  while note>95:note-=12
  octave,semi=divmod(note,12)
  f=(690,731,774,820,869,921,975,517,547,580,615,651)[semi]
  block=octave-int(semi<7)
  if block<0:block=0;f//=2
  reg(t,160+slot,f&255);reg(t,176+slot,32+block*4+(f>>8))
  pending[slot]=len(cmd);reg(off,176+slot,block*4+(f>>8))
 seq=sorted((i for i in cmd if i and i[0]<end),key=lambda x:x[0])
 # Only render up to the DOS loop point. The old extra 60 ticks
 # inserted a half-second delay between repetitions.
 seq.append((end,1,32))
 return ''.join('%d %d %d\n'%r for r in seq)
renderer=Path('renderfm.exe' if os.name=='nt' else 'renderfm').resolve()
tracks=['amain','genfarm','dfarm','ffarm','cowman','rodeo','carnival','alien']
sounds=[k[:-4] for k in files if k.endswith('.voc')]
with open('audio.bin','wb') as out,open('audio.h','w') as h:
 def pack(names,group):
  pos=[];length=[];period=[]
  for name in names:
   if group=='song':
    inp=compile_seq(files[name+'.xmi'])
    data=subprocess.run([str(renderer)],input=inp.encode(),stdout=subprocess.PIPE,check=True).stdout
    rate=1024
   else:
    b=files[name+'.voc'];assert b[26]==1 and not b[31]
    pcm=b[32:30+int.from_bytes(b[27:30],'little')]
    rate=round(16.777216*(256-b[30]))
    if name=='rooster':
     data=bytes(round((q-128)/2)&255 for q in pcm)
    elif name=='thunder':
     # In the opening farm, thunder was 20.6 dB above AMAIN on GBA
     # versus 15.2 dB on DOS/SB Pro. Trim 5.5 dB around unsigned silence.
     data=bytes(round((q-128)*17/32)&255 for q in pcm)
    else:
     data=bytes(q^128 for q in pcm)
   print(name,len(data),out.tell())
   pos.append(out.tell());period.append(rate);length.append((len(data)*rate+1023)//1024)
   out.write(data);out.write(bytes(4096-out.tell()%4))
  for typ,tag,values in [('unsigned','Offset',pos),('unsigned short','Period',period),('unsigned','Ticks',length)]:
   print('static const '+typ+' '+group+tag+'[]={'+','.join(map(str,values))+'};',file=h)
  print('static const char *const '+group+'Name[]={'+','.join('"'+k.upper()+'"' for k in names)+'};',file=h)
  for j,k in enumerate(names):print('#define '+group.upper()+'_'+k.upper(),j+1,file=h)
 pack(tracks,'song');pack(sounds,'fx')
