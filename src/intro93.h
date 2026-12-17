// Mode 4 uses 16-bit video writes. Render into the hidden page, then flip
// after the clock reaches vertical blank. No extra EWRAM framebuffer.
static volatile u16 *page93;
static void dot93(int x,int y,int c){
 volatile u16*p=page93+y*120+(x>>1);
 *p=(x&1)?(*p&255)|(c<<8):(*p&0xff00)|c;
}
static void bar93(int x,int y,int w,int h,int c){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)dot93(x+i,y+j,c);
}
static void box93(int x,int y,int w,int h,int c){
 bar93(x,y,w,1,c);bar93(x,y+h-1,w,1,c);
 bar93(x,y,1,h,c);bar93(x+w-1,y,1,h,c);
}
// Reuse the cartridge's DOS font, omitting only empty side bearings.
static int ink93(int x,int y,const char*t,int color,int drawText){
 int start=x;
 for(;*t;t++){
  const u8 *glyph=(const u8*)graphics+(848+*t)*64;
  int lo=8,hi=-1;
  for(int j=0;j<64;j++)if(glyph[j]){
   int i=j&7;if(i<lo)lo=i;if(i>hi)hi=i;
  }
  if(hi<0){x+=4;continue;}
  if(drawText)for(int j=0;j<8;j++)for(int i=lo;i<=hi;i++)
   if(glyph[j*8+i]&&x+i-lo<240)dot93(x+i-lo,y+j,color);
  x+=hi-lo+2;
 }
 return x-start;
}
static void center93(int mid,int y,const char*t,int c){
 int x=mid-ink93(0,0,t,0,0)/2;
 ink93(x<1?1:x,y,t,c,1);
}
static void button93(int x,int y,int w,const char*txt,int sel,int depressed){
 int face=sel?2:depressed?7:5;
 bar93(x,y,w,13,face);
 bar93(x,y,w,1,depressed?6:1);bar93(x,y,1,13,depressed?6:1);
 bar93(x,y+12,w,1,depressed?1:6);bar93(x+w-1,y,1,13,depressed?1:6);
 if(sel)box93(x-1,y-1,w+2,15,0);
 center93(x+w/2,y+3,txt,0);
}
static void regionView93(const Setup93*s){
 int page=!(R(0)&16);
 u32 dest=page?0x600a000:0x6000000;
 page93=(volatile u16*)dest;
 dma(dest,regionPixels93,19200);
 bar93(0,0,94,160,5);
 bar93(94,0,146,6,5);bar93(94,152,146,8,5);
 box93(0,0,240,160,6);
 static const char*const labels[]={"RAINFALL","TEMPERATURE","WIND SPEED"};
 center93(47,4,s->design?"DESIGN":"SELECT A",4);
 center93(47,13,s->design?"TERRAIN":"REGION",4);
 for(int i=0;i<3;i++){
  int y=25+18*i,active=s->design&&s->row==i;
  if(active)bar93(3,y-1,88,17,2);
  center93(47,y,labels[i],0);
  bar93(10,y+9,74,6,1);bar93(11,y+10,72,4,7);
  bar93(11,y+10,24*s->climate[i],4,4);
  if(active){ink93(2,y+8,"@",0,1);ink93(86,y+8,"_",0,1);}
 }
 if(s->design){
  button93(5,81,84,s->flags&1?"RIVER ON":"RIVER OFF",s->row==3,s->flags&1);
  button93(5,96,84,s->flags&2?"LAKE ON":"LAKE OFF",s->row==4,s->flags&2);
  button93(5,111,84,"GENERATE",s->row==5,0);
  button93(5,126,84,"PLAY!",s->row==6,0);
  bar93(94,5,146,147,5);
  box93(116,16,100,100,6);box93(117,17,98,98,1);
  if(s->ready){
   for(int y=0;y<96;y++)for(int x=0;x<96;x++){
    int t=terrain[x*96+y];
    if(t>=21&&t<=24)t+=s->previewSoil-21;
    dot93(118+x,18+y,terrainColor95[t]);
   }
   for(int i=0;i<2;i++){
    int v=i?s->layout.town:s->layout.farm;
    int x=118+8*(v/12),y=18+8*(v%12);
    // DOS 6x7 H/T glyphs sit one pixel inside the 8px parcel.
    ink93(x+1,y,i?"T":"H",0,1);
   }
   center93(166,122,"H FARM    T TOWN",0);
  }else center93(166,60,"GENERATE AGAIN",0);
  center93(118,146,"B BACK   A SET   @_ CHANGE",0);
 }else{
  static const char*const labels2[]={"USE REGION","DESIGN","LOAD GAME","QUIT"};
  for(int i=0;i<4;i++)button93(5,81+15*i,84,labels2[i],s->row==i,0);
  for(int i=0;i<8;i++){
   int x=regionCenters93[i][0],y=regionCenters93[i][1];
   box93(x-3,y-3,7,7,2);
  }
  int x=REGION_X93+8*s->x,y=REGION_Y93+8*s->y;
  box93(x-4,y-4,9,9,0);box93(x-3,y-3,7,7,3);box93(x-2,y-2,5,5,3);
  center93(47,142,s->row<0?"A MENU":"B MAP",0);
  center93(47,151,s->row<0?"D-PAD MOVE":"A OK",0);
 }
 frame();R(0)=0x404|(page<<4);
}
static int key93(void){return ~R(304)&1023;}
static void release93(void){while(key93()){frame();bgm();}}
static void slide93(const u16*pal,const u16*data){
 R(0)=128;dma(0x5000000,pal,256);dma(0x6000000,data,19200);
 frame();R(0)=0x404;
 release93();
 // DOS waits for 960 ticks at 50Hz. Round to 1147 GBA VBlanks.
 for(int t=0;t<1147;t++){frame();bgm();if(key93())break;}
 release93();
}
static void setupScreen93(int withSlides){
 static u8 loadX105,loadY105;
 Setup93 s;
 unsigned seed=1;
 R(0x10a)=0;R(0x108)=0;R(0x10a)=0x81;
 int theme=song;
 R(0)=128;R(0x20)=R(0x26)=256;R(0x22)=R(0x24)=0;W(0x28)=W(0x2c)=0;
 song=theme?SONG_AMAIN:0;silence103();
 if(!withSlides)release93();
 for(;;){
  if(withSlides){
   slide93(presentPalette,presentPixels);
   slide93(logoPalette,logoPixels);
  }
  initialRegion93(&s);
  if(bootLoad93){
   selectCell93(&s,loadX105,loadY105);s.row=2;bootLoad93=0;
  }
  R(0)=128;dma(0x5000000,regionPalette93,256);
  int last=0,repeat=0,drawPage=1;
  for(;;){
   if(drawPage){regionView93(&s);drawPage=0;}
   frame();bgm();seed++;
   int held=key93(),key=held&~last;last=held;
   if(key&240)repeat=16;
   else if((held&240)&&!--repeat){key|=held&240;repeat=6;}
   if(!key)continue;
   int dx=!!(key&16)-!!(key&32),dy=!!(key&128)-!!(key&64);
   drawPage=1;
   int start=0,load=0,scenario=-1;
   if(s.design){
    if(key&2){s.design=0;s.row=1;selectCell93(&s,s.x,s.y);continue;}
    if(dy)s.row=wrap(s.row+dy,7);
    if(s.row<3&&dx)s.climate[s.row]=clip(s.climate[s.row]+dx,3);
    if(!(key&1))continue;
    if(s.row<3){s.row++;continue;}
    if(s.row<5){s.flags^=1<<(s.row-3);continue;}
    if(s.row==5){
     // Only GENERATE commits the new rainfall band to the thumbnail.
     s.previewSoil=15+4*s.climate[0];previewWorld93(&s,seed);continue;
    }
    start=s.ready;
   }else if(s.row<0){
    moveCell93(&s,dx,dy);
    if(key&(1|8))s.row=0;
    continue;
   }else{
    if(key&2){s.row=-1;continue;}
    s.row=wrap(s.row+dy,4);
    if(!(key&1))continue;
    if(s.row==3){release93();withSlides=1;break;}
    if(s.row==2)load=1;
    else if(s.row==1){s.design=1;s.row=0;s.flags=1;previewWorld93(&s,seed);continue;}
    else{
     scenario=preset93(s.x,s.y);
     start=scenario>=0||previewWorld93(&s,seed);
     if(!start){s.design=1;s.row=5;}
    }
   }
   if(!start&&!load)continue;
   release93();R(0)=128;if(load)silence103();
   if(load){
    loadX105=s.x;loadY105=s.y;
    init();bootLoad93=1;pauseRow=LOAD93;fileSlots93(LOAD93);render();
   }else startFarm93(&s,scenario);
   song=theme;return;
  }
 }
}
