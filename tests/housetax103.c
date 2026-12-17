#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>

// Read the composed panel. Every unused cell must still be a background tile.
static int line103(int y,const char*expected){
 int length=0;
 for(int x=0;x<30;x++){
  int v=view[32*y+x],blank=(y-1)*30+x;
  if(sheet==BG74_HOUSE&&x>=21&&x<29&&y>=4&&y<15){assert(!*expected);continue;}
  if(x==0||x==29||!*expected){assert(v==blank);continue;}
  char c=*expected++;if(c=='@')c=' ';
  assert(v==(c==' '?blank:568+c));
  if(c!=' ')length++;
 }
 assert(!*expected);
 return length;
}
static void photo103(int x,int w,int h){
 for(int i=0;i<w*h;i++)assert(view[(2+i/w)*32+x+i%w]==680+i);
}
static void notices103(void){
 // De-referenced 0x3035C jump table entries 31..42.
 static const int pics[]={76,76,74,74,76,76,75,74,76,75,74,75};
 for(int id=31;id<=42;id++){
  init();mode=MAP;EXTRA.notice=id;render();
  assert(sheet==BG74_ILLUS&&portrait==pics[id-31]);
  photo103(9,12,5);
  int n=0,y=8;
  for(int i=0;i<10;i++){
   const char *p=events72[id][i];
   if(!*p)continue;
   if(id==35&&(i==3||i==4))line103(y++,"");
   assert(y<18);n+=line103(y++,p);
  }
  assert(n>20);while(y<18)line103(y++,"");
  action(1);assert(!EXTRA.notice);
 }
}
static void housing103(int up){
 init();mode=REMODEL;houseNotice=up?1:-1;render();
 if(up){
  assert(sheet==BG74_HOUSE&&portrait==75&&sizeof cow54==15*64*88);
  photo103(4,12,5);
  for(int k=0;k<88;k++)assert(view[32*(4+k/8)+21+k%8]==740+k);
  line103(8,DOS_HOME_UP_1);
  line103(9,DOS_HOME_UP_2);
  line103(10,DOS_HOME_UP_3);
  line103(11,DOS_HOME_UP_4);
  line103(12,DOS_HOME_UP_5);
 }else{
  assert(sheet==BG74_ILLUS&&portrait==74);
  photo103(9,12,5);
  line103(8,DOS_HOME_DOWN_1);
  line103(9,DOS_HOME_DOWN_2);
  line103(10,DOS_HOME_DOWN_3);
  line103(11,DOS_HOME_DOWN_4);
 }
 action(2);assert(mode==MAP&&!houseNotice);
}
static void cow103(void){
 static const char *const seq[]={"012210344310","0112330","0123332100"};
 static const int count[]={12,7,10};
 for(int roll=0;roll<4;roll++){
  LOCAL.stream=roll<<8;u16 seed=LOCAL.stream;advance89(&seed);beginCow103();
  int branch=roll?roll-1:0;assert(seed==LOCAL.stream&&cowSeries103==branch);
  for(int n=1;n<=300;n++){
   int step=n*4389*50/(9*262144),prev=(n-1)*4389*50/(9*262144);
   int frame=cowFrame103(1);
   if(n==1||step!=prev)assert(frame==branch*5+seq[branch][step%count[branch]]-'0');
   else assert(frame==-1);
  }
 }
}
int main(void){
 notices103();housing103(0);housing103(1);cow103();
 puts("PASS 12 DOS notices and both home changes: all text cells, margins, receipt spacing, portraits, 64x88 Cowman area and close.");
}
