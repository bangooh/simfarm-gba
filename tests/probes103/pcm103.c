#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <assert.h>
#include <stdlib.h>
#include "audio.h"
static int16_t samp[4000000];static int8_t bank[8000000];
static double corr(int off,int start,int n){
 double xx=0,yy=0,xy=0;
 for(int j=0;j<n;j++){
  double x=bank[off+j],y=samp[start+2*j];
  xx+=x*x;yy+=y*y;xy+=x*y;
 }
 return xy/sqrt(xx*yy+0.0001);
}
int main(int argc,char**argv){
 FILE*f=fopen("audio.bin","rb");assert(f);fread(bank,1,sizeof(bank),f);fclose(f);
 for(int i=0;i<8;i++){
  char name[160];snprintf(name,sizeof name,"qa/loop%s.pcm",argv[i+1]);
  f=fopen(name,"rb");assert(f);int n=fread(samp,2,4000000,f);fclose(f);
  snprintf(name,sizeof name,"qa/loop%s.csv",argv[i+1]);f=fopen(name,"r");assert(f);
  int pos=-1,r[11],count=0;
  while(fscanf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",r,r+1,r+2,r+3,r+4,r+5,r+6,r+7,r+8,r+9,r+10)==11){
   if(r[0]<901 || !r[7] || r[2]!=i+1)continue;
   int p=r[9]-songOffset[i];
   if(pos<0||p<pos){
    int base=r[1]-2*p,len=songTicks[i];if(base+len*2>n)len=(n-base)/2-512;
    int bestd=0;double best=-1;
    if(len<4096)break;
    for(int d=-240;d<=240;d++){
     double s=corr(songOffset[i],base+d,len>110000?110000:len);
     if(s>best){best=s;bestd=d;}
    }
    double c=corr(songOffset[i],base+bestd,len);
    printf("%s %s %d samples, shift %d, r %.5f\n",argv[i+1],count++?"restart":"first",len,bestd,c);
   }
   pos=p;
  }
  fclose(f);
 }
}
