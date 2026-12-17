import os, tempfile, struct, subprocess, hashlib,zipfile
from pathlib import Path
pack=bytearray()
def write(*v):
 pack.extend(struct.pack('<'+'H'*len(v),*v))
def u16(b,i):return struct.unpack_from('<H',b,i)[0]
with zipfile.ZipFile(os.environ.get('SIMFARM_TEST_INPUT', Path.home()/'Downloads/Sim-Farm_DOS_EN.zip')) as z:
 exe=z.read('SimFarm/SIMFARM.EXE')
 assert hashlib.sha256(exe).hexdigest()=='8b86a2d3d07e0b6f77ce491e27e538feeccf5d1af149f42bc0f6a0631c3e58ce'
 for k in range(4):write(u16(exe,0x86978+2*k),*[exe[i+k] for i in (0x86980,0x86984,0x86988,0x8698c,0x869c8,0x869cc)])
 for n in range(8):
  b=z.read(f'SimFarm/SCEN{n}.SSM')
  plots=[j for j in range(64) if b[17933+68*j:17935+68*j]==bytes([8,8])]
  write(len(plots))
  for j in plots:write(*[u16(b,39684+196*t+2*j) for t in range(240)])
  animals=[i for i in range(3,8195,32) if b[i+2]&32]
  write(len(animals))
  for j in animals:write(u16(b,j+10),b[j],b[j+1],b[j+6]-160,b[j+4]&7,b[j+5],b[j+13],b[j+14],b[j+8],b[j+2]&3,b[j+28])
  sites=sorted((u16(b,j)-56,b[j+4],b[j+5],j) for j in range(24589,24589+126*70,70) if b[j+2]&32 and 70<=u16(b,j)<=72)
  write(len(sites))
  for kind,x,y,j in sites:
   write(kind,x,y)
   if kind==16:write(u16(b,j+10))
with tempfile.TemporaryDirectory() as d:
 subprocess.run([os.environ.get('CC','clang'),'-I.','-O1','-fsanitize=undefined','-fno-sanitize-recover=all',str(Path(__file__).resolve().with_suffix('.c')),'-o',d+'/test'],check=True)
 subprocess.run([d+'/test'],input=pack,check=True)
