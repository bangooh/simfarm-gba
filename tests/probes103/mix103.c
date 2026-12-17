#include <mgba/core/core.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "symbols103.h"
#define W(x) c->busRead32(c,LOC_##x)
static struct mCore*c;
static FILE *out;
static int fr,samp;
static uint32_t *ss;
static color_t px[240*160];
static void sample(struct mAVStream*a, int16_t l,int16_t r){if(out)fwrite(&l,2,1,out);samp++;}
static struct mAVStream st={.postAudioFrame=sample};
int main(int argc,char**argv){
 assert(argc>=4);
 c=mCoreFind(argv[1]);assert(c&&c->init(c));mCoreInitConfig(c,NULL);
 c->setVideoBuffer(c,px,240);assert(mCoreLoadFile(c,argv[1]));c->setAVStream(c,&st);
 char name[1024];snprintf(name,1024,"%s.sav",argv[2]);assert(mCoreLoadSaveFile(c,name,false));c->reset(c);
 ss=malloc(c->stateSize(c));assert(ss);snprintf(name,1024,"%s.pcm",argv[2]);
 if(!getenv("SKIPPCM")){out=fopen(name,"wb");assert(out);}
 snprintf(name,1024,"%s.csv",argv[2]);FILE*log=fopen(name,"w");assert(log);
 for(int j=3;j<argc;j++){
  int n=1,k=0;char*p=argv[j];
  if(*p=='s'){c->busWrite32(c,LOC_song,atoi(p+1));continue;}
  if(*p=='r'){c->busWrite32(c,LOC_running,atoi(p+1));continue;}
  if(*p=='w')n=atoi(p+1);else if(*p=='h'){assert(sscanf(p+1,"%d,%d",&k,&n)==2);}
  else {k=atoi(p);n=38;}
  for(int i=0;i<n;i++){
   c->setKeys(c,(*p!='h'&&i>=9)?0:k);c->runFrame(c);fr++;
   assert(c->saveState(c,ss));
   if(getenv("DUMP")&&fr%4==0&&c->busRead16(c,0x40000c6)){
    printf("%d %d:",fr,samp);for(int a=0;a<1024;a++)if(ss[a]>=LOC_audioBank&&ss[a]-LOC_audioBank<7100000)printf(" %x=%d",4*a,ss[a]-LOC_audioBank);puts("");
   }
   fprintf(log,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",fr,samp,W(songNow),W(mode),W(running),W(sound),c->busRead16(c,0x40000c6),c->busRead16(c,0x40000d2),ss[0x260/4]-LOC_audioBank,ss[0x270/4]-LOC_audioBank,ss[0x4bc/4]-LOC_audioBank);
  }
 }
 if(out)fclose(out);fclose(log);free(ss);c->deinit(c);
}
