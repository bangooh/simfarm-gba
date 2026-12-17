// The layout choices are taken from GenerateTerrain, for a 12 by 12 parcel map.
static int dryPlot54(int i){
 for(int x=i/12*8;x<i/12*8+8;x++)for(int y=i%12*8;y<i%12*8+8;y++)if(wetCell(x*96+y))return 0;
 return 1;
}
typedef struct {int town,farm;} Layout54;
// Only the terrain inputs are staged. In particular, leave the selected
// farm and its pending events intact until both sites have been found.
static int planFresh54(int region,int seed,int water,int attempts,Layout54 *layout){
 int previous=N;N=region;
 int oldSeed=JOBS.seed0,oldFlags=JOBS.flags,oldFresh=EXTRA.fresh;
 JOBS.seed0=seed;JOBS.flags=water;EXTRA.fresh=1;
 terrainKey=hydroKey=0;ensureTerrain();
 int town=0,farm0=0,ok=0;
 for(int trial=0;trial<attempts;trial++){
  int c=trand()&3,a=trand(),b=c==0||c==3?0:trand(),x=trand(),y=trand();
  if(c==0){town=12*((a&7)+2);farm0=12*((x&7)+2)+(y&3)+6;}
  else if(c==1){town=12*(11-(a&3))+(b&7)+2;farm0=12*((x&3)+1)+(y&7)+2;}
  else if(c==2){town=12*((a&7)+2)+11-(b&3);farm0=12*((x&7)+2)+(y&3);}
  else{town=(a&7)+2;farm0=12*((x&3)+6)+(y&7)+2;}
  if(dryPlot54(town)&&dryPlot54(farm0)&&dryPlot54(farm0+1)&&dryPlot54(farm0+12)&&dryPlot54(farm0+13)){ok=1;break;}
 }
 JOBS.seed0=oldSeed;JOBS.flags=oldFlags;EXTRA.fresh=oldFresh;N=previous;
 if(!ok){terrainKey=hydroKey=0;return 0;}
 *layout=(Layout54){town,farm0};return 1;
}
#include "clock102.h"
static void installFresh54(Layout54 layout){
 StartClock102 clock=startClock102();
 int town=layout.town,farm0=layout.farm;
 EXTRA.fresh=1;EXTRA.house=farm0;EXTRA.hub0=town;
 E=(Estate){0};H=(Pasture){.landWet=8,.rate=15,.random=defaults[N][3],.turn=defaults[N][3]};
 // DOS 0x4061b..0x40634 initializes both town accounts on a designed farm.
 F=(Farm){.cash=40000};EXT=(Extension){.pot=4800,.carry=40000};EXT.town[1]=1;
 L.years=clock.year-year[N];L.now=12;L.day=0;L.profile=0;LOCAL.tier=0;
 JOBS.zone[town]=161;JOBS.assigned=town+1;
 for(int j=fleetOffset[N];j<fleetOffset[N+1];j++)state.usage[j]=state.wear[j]=255;
 static const u8 initial[]={4,23,2,13,9,14,15,16,5,10,22,8,3,17,18,12};
 // DOS only generates a price history for designed farms (0x4adfc).
 // Sample the clock when PLAY is confirmed, separately from GENERATE.
 LOCAL.stream=clock.seed;
 for(int j=0;j<16;j++){
  LOCAL.cars[j]=(StreetCar){0};L.beds[j]=(Plot){0};
  int c=G(j)=initial[j];
  u16 p=biology[c][0],q=p>>2;
  L.market[j]=p;L.seed[j]=cropSeed90[c];
  for(int k=0;k<30;k++){
   LOCAL.history[j][k]=p;
   int r=localRoll(&LOCAL)&7;
   int dir=L.trend==0?(r<=3?-1:1):L.trend==1?(r<=1?-1:1):(r>=6);
   if(dir&&(localRoll(&LOCAL)&1))p+=(dir+(int)(localRoll(&LOCAL)&1))*q;
  }
 }
 for(int a=0;a<3;a++)for(int b=0;b<3;b++)mark(H.land,farm0+12*a+b);
 for(int a=0;a<3;a++)for(int b=0;b<3;b++)fenceLot(farm0+12*a+b);
 evaluation54(0);center(farm0/12*8+6,farm0%12*8+8);homeField();invalidateNav();routesDirty=1;
}
#ifdef HOSTCHECK
static int fresh54(void){
 Layout54 layout;
 if(!planFresh54(N,JOBS.seed0,JOBS.flags,1000,&layout))return 0;
 installFresh54(layout);return 1;
}
#endif
