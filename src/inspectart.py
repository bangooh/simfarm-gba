from read import *
from PIL import Image
pal=bytes(round(v*255/63) for v in files['simfarm.pal'])
def planar(b,w,h):
 n=w*h//8
 a=Image.new('P',(w,h));a.putpalette(pal)
 a.putdata([sum(((b[k*n+i//8]>>(7-i%8))&1)<<k for k in range(4)) for i in range(n*8)])
 return a.convert('RGB')
def sheet(name,w,h,cols):
 b=files[name];l=w*h//2
 a=Image.new('RGB',(cols*w,((len(b)//l+cols-1)//cols)*h))
 for i in range(len(b)//l):a.paste(planar(b[l*i:],w,h),(i%cols*w,i//cols*h))
 return a
if __name__=='__main__':
 sheet('ega16til.til',16,16,32).save('/tmp/tiles.png')
 sheet('buttons.til',48,36,6).save('/tmp/buttons.png')
 print(files['alltiles.btl'][300:380].hex())
