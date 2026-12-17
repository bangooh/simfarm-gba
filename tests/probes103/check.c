#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <assert.h>
#include <stdlib.h>
#include "audio.h"
static int16_t samp[4000000];static int8_t bank[8000000];
static double corr(int i,long origin,int n){
 double xx=0,yy=0,xy=0;
 for(int j=0;j<n;j++){
  double x=bank[fxOffset[i]+j],y=samp[(origin+(long)j*fxPeriod[i])/512];
  xx+=x*x;yy+=y*y;xy+=x*y;
 }
 return xy/sqrt(xx*yy+0.0001);
}
int main(void){
 FILE*f=fopen("audio.bin","rb");assert(f);long end=fread(bank,1,sizeof(bank),f);fclose(f);
 f=fopen("fx.pcm","rb");assert(f);int samples=fread(samp,2,4000000,f);fclose(f);
 f=fopen("fx.csv","r");assert(f);
 int r[11],pos[25]={0},count=0;
 while(fscanf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",r,r+1,r+2,r+3,r+4,r+5,r+6,r+7,r+8,r+9,r+10)==11){
  if(!r[6])continue;
  int i=r[5]-1;assert(i>=0&&i<25&&r[10]==fxOffset[i]);
  assert(r[8]>=(int)fxOffset[i]&&r[8]<(i<24?(long)fxOffset[i+1]:end));
  if(pos[i])continue;
  pos[i]=r[1];count++;
  long base=(long)r[1]*512-(long)(r[8]-r[10])*fxPeriod[i];int n=(unsigned long)fxTicks[i]*1024/fxPeriod[i];
  const int b=fxPeriod[i];
  long bestd=0;double best=-1;
  for(int d=-96;d<=320;d++){
   long s=base+512*d;double c=corr(i,s,n);
   if(c>best){best=c;bestd=s;}
  }
  long a=bestd;
  for(int t=-1024;t<1024;t+=8){
   double c=corr(i,a+t,n);
   if(c>best){best=c;bestd=a+t;}
  }
  int lim=(bestd+(long)b*n)/512;assert(lim+4000<samples);
  int peak=0;for(int k=lim+512;k<lim+4000;k++)if(abs(samp[k])>peak)peak=abs(samp[k]);
  printf("%-10s %d samples | r %.6f | post-tail peak %d | overread 0\n",fxName[i],n,best,peak);
 }
 assert(count==25);
}
