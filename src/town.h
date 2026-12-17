// Persist deviations only. 0 = original, 255 = abandoned, 254 = pending vote.
static int townByte(int i){
 int v=JOBS.zone[i];return !v?(EXTRA.fresh?255:openingTown[N][i]):v>=254?255:v-1;
}
static int townIndex(void){return JOBS.assigned?JOBS.assigned-1:townStart[N][0];}
#ifdef HOSTCHECK
static int townLevel(void){int b=townByte(townIndex());return b==255?0:b>>4;}
#endif
static int townTile(int x,int y){
 int i=(x>>3)*12+(y>>3);
 if(!JOBS.zone[i])return -1;
 int b=townByte(i);if(b==255)return 21+(bareSoil[N][x*96+y]&3);
 int type=b&15,level=b>>4;
 x&=7;y&=7;
 int t=townTiles[type][8*x+y];
 if(t>=161&&t<=171){
  int q=(x>=4)+2*(y>=4);
  return t-11*(type==0||type==5||(type!=4&&level>=9+q));
 }
 if(!level&&type!=4)return 21;
 if(level<8&&type>=6&&((t>=252&&t<=280)||(t>=292&&t<=320))){
  int k=t>=292?40:0;
  int seed=defaults[N][3]^(i*97+level*31+(x-(t&1))*7+(y-!!k));
  return 252+(level/2)*2+2*(seed&3)+(t&1)+k;
 }
 return t;
}
// DOS 0x3be91 calls 0x3c4f8 after a parcel is abandoned. The search
// excludes both central axes, and the upper edges of each square.
static int nextTown103(int old){
 int cx=old/12,cy=old%12,bx=TOWNBASE/12,by=TOWNBASE%12;
 for(int d=1;d<7;d++)for(int x=cx-d;x<cx+d;x++)for(int y=cy-d;y<cy+d;y++){
  // Never follow DOS's one-past-map addresses.
  if((unsigned)x>=12||(unsigned)y>=12||x==bx||y==by)continue;
  if(owner(x*12+y)==2)return x*12+y;
 }
 return TOWNBASE;
}
static void develop(void){
 invalidateNav();
 int i=townIndex();
 if(!EXT.town[1]){EXT.pot+=townStart[N][2];EXT.town[1]=1;}
 if(EXT.town[2]){JOBS.zone[i]=1+openingTown[N][i]+16*EXT.town[2];EXT.town[2]=0;}
 int b=townByte(i);if(b==255||JOBS.vote)return;
 // A level-zero airport returns success without changing the town byte
 // at 0x3b3cb. Both budget paths still apply the 25-unit adjustment.
 if(b==5){
  if((int)EXT.pot>=25)EXT.pot-=25;
  else if((int)EXT.pot<0)EXT.pot=(int)EXT.pot<-25?EXT.pot+25:0;
 }else if((int)EXT.pot>=25){
  if((b>>4)<13){JOBS.zone[i]=1+b+16;EXT.pot-=25;}
 }else if((int)EXT.pot<0){
  if(b>>4){JOBS.zone[i]=1+b-16;EXT.pot=(int)EXT.pot<-25?EXT.pot+25:0;}
  else if(i!=TOWNBASE){JOBS.zone[i]=255;JOBS.assigned=1+nextTown103(i);}
 }
}
static int townCandidate(void){
 int cx=TOWNBASE/12,cy=TOWNBASE%12;
 for(int d=1;d<12;d++)for(int a=cx-d;a<=cx+d;a++)for(int b=cy-d;b<=cy+d;b++){
  if((unsigned)a>=12||(unsigned)b>=12)continue;
  int i=a*12+b;if(owner(i)||(!EXTRA.fresh&&parcelInfo[N][i][2]))continue;
  int wet=0;
  for(int x=a*8;x<a*8+8;x++)for(int y=b*8;y<b*8+8;y++)wet|=wetCell(x*96+y);
  if(!wet)return i;
 }
 return -1;
}
static void annualTown(int tax){
 int levels=0;
 for(int i=0;i<144;i++){int t=townByte(i);if(t!=255)levels+=t>>4;}
 // 0x1d5fe multiplies into AX and zeroes the high word at 0x1d608.
 int cost=(u16)(levels*200),available=(int)EXT.pot-cost;
 if(available<0){
  if(available+(int)EXT.carry>=0){EXT.carry+=available;EXT.pot=0;}
  else{EXT.pot=available+EXT.carry;EXT.carry=0;}
  return;
 }
 EXT.carry+=tax>>2;EXT.pot=available-(tax>>2);
 if(EXT.carry<15000||JOBS.vote)return;
 int i=townCandidate();if(i<0)return;
 EXT.carry-=15000;JOBS.zone[i]=254;JOBS.assigned=i+1;JOBS.vote=1;running=0;
 invalidateNav();
}
static int groundAllowed75(void){
 int lots=0,parks=0;
 // DOS 0x3b21a counts town parcels before the new site's ownership changes.
 for(int i=0;i<144;i++)if(owner(i)==2&&JOBS.zone[i]!=254){lots++;parks+=((townByte(i)&15)==4);}
 return parks<7&&parks*16<lots;
}
static void timeout75(void){
 // G3 advances its stored byte once. Rejection steps are local.
 unsigned v=townRandom75=(townRandom75>>1)^((townRandom75&1)?184:0);
 while(v>14)v=(v>>1)^((v&1)?184:0);
 int t=v==14?1:v+1;
 int i=townIndex();
 if(t!=4||groundAllowed75())JOBS.zone[i]=1+(t==5?165:t);
 else if(JOBS.zone[i]==254){
  // 0x3abdf..0x3ac34 exits before 0x3adbc. Release the reservation
  // even when it replaced an abandoned scenario parcel.
  JOBS.zone[i]=!EXTRA.fresh&&parcelInfo[N][i][0]?255:0;
  JOBS.assigned=TOWNBASE+1;
 }
 JOBS.vote=0;invalidateNav();
}
static void townKey(int k,int d){
 if(k&2){JOBS.vote=1;return;}
 JOBS.vote=1+wrap(JOBS.vote-1+d,4);if(!(k&1))return;
 int n=JOBS.vote-1,t=5;
 if(!n)t=6+(nextHeading()&7);
 if(n==1)t=1+clip(nextHeading()&3,2);
 if(n==3){
  if(!groundAllowed75()){sound=FX_UHOH;return;}
  t=4;
 }
 JOBS.zone[townIndex()]=1+(t==5?165:t);JOBS.vote=0;sound=FX_CHEERS;invalidateNav();
 int p=townIndex();center(p/12*8+4,p%12*8+4);seek(p/12*8+4,p%12*8+4);
}
static void townView(void){
 panel(3,4,24,11);text(5,5,"TOWN DEVELOPMENT");
 const char*choices0[]={"RESIDENTIAL","COMMERCIAL","AIRPORT","RECREATION"};
 for(int i=0;i<4;i++){if(JOBS.vote==1+i)line78(5,7+i,26);text(7,7+i,choices0[i]);}
 text(4,13,UD ":PICK B:TOP A:VOTE");
}
