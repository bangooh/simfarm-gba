// mGBA key-only test with a disposable blank Flash image.
#include <mgba/core/core.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "sym93.h"
static struct mCore*c;
static color_t pixels[240*160];
#define U(x) c->busRead32(c,LOC_##x)
#define B(x) c->busRead8(c,LOC_##x)
#define S(i) c->busRead32(c,LOC_state+4*(i))
#define PG(i) c->busRead32(c,LOC_entries84+16*(i))
static void run(int key,int n){c->setKeys(c,key);while(n-->0)c->runFrame(c);}
static void tap(int k){run(k,10);run(0,26);}
static void boot(void){
 c=mCoreFind("check.gba");assert(c&&c->init(c));mCoreInitConfig(c,NULL);
 c->setVideoBuffer(c,pixels,240);assert(mCoreLoadFile(c,"check.gba"));
 assert(mCoreLoadSaveFile(c,"check.sav",false));c->reset(c);
 run(0,115);tap(1);tap(1);assert(!U(active84)); // introduction and title
}
static int pressUntil(int key,int mode){
 assert(U(mode)!=(unsigned)mode);int f=0;
 while(f++<3600){run(f<=10||key==2?key:0,1);if(U(mode)==(unsigned)mode)break;}
 run(0,44);assert(U(mode)==(unsigned)mode&&!U(error84));return f;
}
static void choose(int id){
 for(int i=0;i<3&&U(pick84)!=(unsigned)id;i++)tap(128);
 assert(U(pick84)==(unsigned)id&&!U(error84));
}
static int load(int id){
 boot();tap(1);tap(128);tap(128);pressUntil(1,9);run(0,60);choose(id);
 tap(1);assert(B(confirm84));int wait=pressUntil(1,0);
 assert(U(alert)==3&&U(active84)==(unsigned)(id+1));
 return wait;
}
static void saveMenu(void){
 tap(8);tap(128);tap(1);tap(128);tap(128);
 assert(U(mode)==23&&U(tab)==1&&B(drop)&&U(pauseRow)==2);
}
static void blank(void){
 boot();tap(32);tap(32);tap(1);tap(1);run(0,100);
 assert(U(mode)==0&&U(running)==2&&!S(2)); // first scenario opens EDIT
 tap(8);tap(64);tap(16);tap(16);tap(1);tap(128);tap(128);tap(1);assert(U(running)==0);saveMenu();pressUntil(1,9);
 assert(!U(pick84));tap(4);tap(64);tap(1); // label A
 int first=pressUntil(1,0);assert(U(active84)==1&&U(alert)==1&&S(1)==1);
 saveMenu();int quick=pressUntil(1,0);assert(U(active84)==1&&U(alert)==1&&S(1)==2);
 unsigned sum=S(159940/4-1);c->deinit(c);
 int loaded=load(0);
 assert(!S(2)&&S(1)==2&&S(159940/4-1)==sum&&B(label90)=='A');c->deinit(c);
 fprintf(stderr,"S102 blank Flash: named write %df, quick save %df, reboot LOAD %df; scenario, checksum, sequence and name OK\n",first,quick,loaded);
}
int main(void){blank();return 0;}
