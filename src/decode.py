from inspectart import *
def decode(data):
 buf=bytearray(4096);out=bytearray();p=4078;it=iter(data)
 for mask in it:
  for i in range(8):
   x=next(it,None)
   if x==None:return out
   if mask&(1<<i):buf[p]=x;out.append(x);p=(p+1)%4096
   else:
    y=next(it);off=x+((y&240)<<4)
    for k in range((y&15)+3):
     v=buf[(off+k)%4096];out.append(v);buf[p]=v;p=(p+1)%4096
 return out
