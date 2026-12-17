from pathlib import Path
import re
import zipfile
import struct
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
for i,name in enumerate(re.search(r'fxName\[\]=\{(.*?)\}',h)[1].split(',')):
    voc=clips[name.strip('"').lower()+'.voc']
    assert voc[26]==1 and not voc[31] and len(voc)==31+int.from_bytes(voc[27:30],'little')
    if name.strip('"') == "THUNDER":
        # Validate the signed sample gain against the source with exact fractions.
        from fractions import Fraction
        pcm=bytes(round(Fraction(17*(b-128),32))%256 for b in voc[32:-1])
    else:
        pcm=bytes(b^128 for b in voc[32:-1])
    a=arr('fxOffset')[i]
    period=arr('fxPeriod')[i]
    assert bank[a:a+len(pcm)]==pcm and period==round(16.777216*(256-voc[30]))
    assert arr('fxTicks')[i]==(len(pcm)*period+1023)//1024
    length.append(len(pcm))
for a,b,n in zip(offs,offs[1:],length):
    assert a%4==0 and b-a-n>=4093 and not any(bank[a+n:b])
print('PASS 8 loop points, 24 unchanged VOC clips, calibrated thunder, timer rates and 33 zero-padded audio boundaries')
