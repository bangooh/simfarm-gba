from inspectart import *
tiles=sheet('ega16til.til',16,16,32)
def tile(i):
 x,y=i%32*16,i//32*16
 return tiles.crop((x,y,x+16,y+16))
def ids(n):
 b=z.read('SimFarm/SCEN%d.SSM'%n)
 return [int.from_bytes(b[i:i+2],'little')&1023 for i in range(86724,132804,5)]
