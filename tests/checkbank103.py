from pathlib import Path
import re
import zipfile
import struct
from fractions import Fraction
with zipfile.ZipFile('dos.zip') as z:
    idx=list(struct.iter_unpack('<16sI',z.read('SimFarm/MEGADATA.IDX')))
    data=z.read('SimFarm/MEGADATA.EEA')
    clips={n.split(b'\0')[0].decode():data[i:j] for (n,i),(_,j) in zip(idx,idx[1:])}
h=Path('audio.h').read_text()
bank=Path('audio.bin').read_bytes()
def arr(name):
    return list(map(int,re.search(name+r'\[\]=\{(.*?)\}',h)[1].split(',')))
assert len(arr('fxOffset'))==25 and len(arr('songOffset'))==8
assert arr('songTicks')==[t*16384//120 for t in [7341,7199,7504,4304,7497,5320,5895,2863]]
offs=arr('songOffset')+arr('fxOffset')+[len(bank)]
length=arr('songTicks')
gains={"THUNDER": Fraction(17,32), "ROOSTER": Fraction(1,2)}
seen=set()
for i,name in enumerate(re.search(r'fxName\[\]=\{(.*?)\}',h)[1].split(',')):
    voc=clips[name.strip('"').lower()+'.voc']
    assert voc[26]==1 and not voc[31] and len(voc)==31+int.from_bytes(voc[27:30],'little')
    clip=name.strip('"')
    if clip in gains:
        # Validate the signed sample gain against the source with exact fractions.
        seen.add(clip)
        pcm=bytes(round(gains[clip]*(b-128))%256 for b in voc[32:-1])
    else:
        pcm=bytes(b^128 for b in voc[32:-1])
    a=arr('fxOffset')[i]
    period=arr('fxPeriod')[i]
    assert bank[a:a+len(pcm)]==pcm and period==round(16.777216*(256-voc[30]))
    assert arr('fxTicks')[i]==(len(pcm)*period+1023)//1024
    length.append(len(pcm))
assert seen==set(gains)
for a,b,n in zip(offs,offs[1:],length):
    assert a%4==0 and b-a-n>=4093 and not any(bank[a+n:b])
print('PASS 8 loop points, 23 unchanged VOC clips, calibrated thunder and rooster, timer rates and 33 zero-padded audio boundaries')
