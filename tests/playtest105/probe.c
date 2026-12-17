#include <mgba/core/core.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <assert.h>
#include "symbols.h"
#include "layout.h"
static struct mCore *c;
static color_t pix[240*160];
#define V(a) c->busRead32(c,LOC_##a)
#define U16(a) c->busRead16(c,LOC_state+offsetof(Save,a))
#define U8(a) c->busRead8(c,LOC_state+offsetof(Save,a))
static int frame;
static FILE *logfile;
static void run(int keys,int count){
  c->setKeys(c,keys);
  for(int i=0;i<count;i++){c->runFrame(c);frame++;}
}
static void tap(int k){run(k,9);run(0,29);}
static void shot(const char*tag){
  char path[240];snprintf(path,sizeof(path),"%s.ppm",tag);
  FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");
  for(int i=0;i<240*160;i++)fwrite(&pix[i],3,1,f);
  fclose(f);
  int farm=c->busRead32(c,LOC_state+offsetof(Save,map))&7;
  fprintf(logfile,"%s,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u\n",
    tag,frame,V(mode),V(running),V(week),V(actions72),V(cmd72),V(alert),V(tx),V(ty),V(delivery),V(tool),
    V(active84),V(pick84),V(confirm84),V(error84),farm,U16(sim[farm].now),U8(sim[farm].day),
    c->busRead32(c,LOC_state+offsetof(Save,f[farm].cash)),U8(f[farm].x),U8(f[farm].y),V(event72),V(quitAsk90),V(drop));
}
int main(int argc,char**argv){
  assert(argc>2&&sizeof(pix)==153600);
  c=mCoreFind(argv[1]);assert(c&&c->init(c));mCoreInitConfig(c,NULL);c->setVideoBuffer(c,pix,240);
  assert(mCoreLoadFile(c,argv[1]));assert(mCoreLoadSaveFile(c,"farm.sav",false));c->reset(c);
  logfile=fopen("checkpoint.csv","w");assert(logfile);fprintf(logfile,"tag,frame,mode,running,week,actions,cmd,alert,x,y,delivery,tool,active,slot,confirm,error,farm,now,day,cash,originX,originY,event,ask,drop\n");
  const char*table="ABSM><^vRL";
  for(int i=2;i<argc;i++){
    const char*s=argv[i];
    if(*s=='@')shot(s+1);
    else if(*s=='w')run(0,atoi(s+1));
    else if(*s=='+')run(1<<(strchr(table,s[1])-table),atoi(s+2));
    else if(!strcmp(s,"IFSTOP")){if(!V(running)){tap(64);tap(64);}}
    else if(!strcmp(s,"EVENT")){if(V(event72)||V(alert)==24)tap(2);}
    else if(!strcmp(s,"CONFIRM")){if(V(confirm84))tap(1);}
    else for(;*s;s++){const char*p=strchr(table,*s);assert(p);tap(1<<(p-table));}
  }
  c->deinit(c);fclose(logfile);return 0;
}
