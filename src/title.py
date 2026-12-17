"""Convert the two supplied planar DOS title cards to 4:3 GBA Mode 4 images."""
from read import files
from version import stamp_version
import struct
from PIL import Image

def emit(f, name, stem):
 b = files[stem+'.int']
 assert len(b)==153600
 pal = bytes(min(255,round(v*255/63)) for v in files[stem+'.pal'])
 a=Image.new('P',(640,480))
 a.putpalette(pal)
 a.putdata([sum(((b[(i//640*4+k)*80+i//8%80]>>(7-i%8))&1)<<k for k in range(4)) for i in range(640*480)])
 pic=Image.new('RGB',(240,160))
 pic.paste(a.convert('RGB').resize((212,159),Image.Resampling.LANCZOS),(14,0))
 a=pic.quantize(256,dither=Image.Dither.NONE)
 palette=[(r>>3)|((g>>3)<<5)|((b>>3)<<10) for r,g,b in struct.iter_unpack('BBB',bytes(a.getpalette()).ljust(768,b'\0'))]
 if name == 'logo':
  stamp_version(a, palette)
 for suffix,array in [('Palette',palette),('Pixels',struct.unpack('<19200H',a.tobytes()))]:
  print('static const unsigned short '+name+suffix+'[] __attribute__((aligned(4)))={'+','.join(map(str,array))+'};',file=f)
with open('titledata.h','w',encoding='ascii') as f:
 emit(f,'present','prsnt480')
 emit(f,'logo','sftitle')
