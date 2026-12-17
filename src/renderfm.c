#include "opl3.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
int main(void){
#ifdef _WIN32
 if(_setmode(_fileno(stdout), _O_BINARY)<0)return 3;
#endif
 opl3_chip chip;
 OPL3_Reset(&chip,49152);
 int t,a,v,j=0,peak=1;
 int *pcm=calloc(600*16384,sizeof(int));
 if(!pcm)return 4;
 while(scanf("%d %d %d",&t,&a,&v)==3){
  if(t>=600*120)return 1;
  while(j<t*16384/120){
   int16_t s[6];OPL3_GenerateStream(&chip,s,3);
   int n=(s[0]+s[2]+s[4])/3;
   if(abs(n)>peak)peak=abs(n);
   pcm[j++]=n;
  }
  OPL3_WriteReg(&chip,a,v);
 }
 if(peak<64)return 2;
 for(int i=0;i<j;i++)putchar((pcm[i]*102/peak)&255);
 free(pcm);
}
