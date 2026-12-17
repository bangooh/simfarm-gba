// DOS 17310..175dc and 17b40..17cf8. One filling pass at a calendar boundary.
#define CUT state.cut[N]
#define WET state.filled[N]
static int bit(const u8*a,int p){return (a[p>>3]>>(p&7))&1;}
static void mark(u8*a,int p){a[p>>3]|=1<<(p&7);}
#include "terrain.h"
static int surface(int p){return (state.works[N][p>>2]>>((p&3)*2))&3;}
static int plantedTree(int p){return bit(CUT,p)&&surface(p)==3;}
static int bridgeAt(int p){return bit(CUT,p)&&(unsigned)(surface(p)-1)<2;}
static int ditch(int p){return bit(CUT,p)?!plantedTree(p):(!bit(JOBS.cleared,p)&&(unsigned)(baseAt(p)-87)<22);}
static int flooded(int p){return L.pad?bit(WET,p):(unsigned)(baseAt(p)-98)<11;}
static int switchTile(int p){
 for(int j=0;j<H.links;j++)if(H.switches[j][0]*96+H.switches[j][1]==p)return H.switches[j][2];
 if(bit(JOBS.cleared,p))return 0;int v=baseAt(p);
 return (v>=122&&v<=125)||(v>=188&&v<=191)?v:0;
}
static int originalSite101(int i){
 if(EXTRA.fresh)return 0;
 const u8*s=H.sites[i];
 if(bit(JOBS.cleared,s[1]*96+s[2]))return 0;
 for(int j=0;j<waterCount[N];j++){
  const u8*w=waterSites[N][j];
  if(w[0]==s[0]&&w[1]==s[1]&&w[2]==s[2])return 1;
 }
 return 0;
}
static int newPump(int p){
 for(int i=0;i<H.siteN;i++)if(H.sites[i][0]==14&&H.sites[i][1]*96+H.sites[i][2]==p)return !originalSite101(i);
 return 0;
}
static int conducts(int p){
 int val=switchTile(p);if(val)return val==122||val==124;
 if(newPump(p))return 1;if(bit(CUT,p))return !plantedTree(p);
 if(bit(JOBS.cleared,p))return 0;int v=baseAt(p);
 return bit(CUT,p)||(unsigned)(v-87)<=35||v==124||v==172||v==173;
}
typedef struct{u16 pos;u8 power;} Parcel;
static Parcel pipeQ[128];
static int qRead,qWrite;
static void sendWater(int p,int power){
 mark(WET,p);pipeQ[qWrite].pos=p;pipeQ[qWrite].power=power;qWrite=(qWrite+1)&127;
}
static void tally(int j){
 int x=FIELD54(j)[0],y=FIELD54(j)[1];u16*f=PLOT54(j).f;
 f[13]=f[14]=0;
 for(int side=0;side<4;side++)for(int k=0;k<(side<2?9:8);k++){
  int u=x+(side<2?k:side==2?-1:8),v=y+(side>=2?k:side?-1:8);
  if((unsigned)u>=96||(unsigned)v>=96)continue;
  int p=u*96+v;if(ditch(p))f[14-flooded(p)]++;
 }
}
static int pumpSource(int p){
 if(!EXT.danger[2]&&!EXT.danger[3])return 1;
 int x=p/96,y=p%96;
 for(int a=x-1;a<=x+1;a++)for(int b=y-1;b<=y+1;b++){
  if((unsigned)a>=96||(unsigned)b>=96)continue;
  int k=a*96+b;
  if(EXT.danger[3]){int at=floodAt(k);if(at&&at<=EXT.town[0])return 1;}
  if(presentWater97(k))return 1;
 }
 return 0;
}
static void flow(void){
 qRead=qWrite=0;L.pad=1+(L.wind>=9);
 for(int i=0;i<1152;i++)WET[i]=0;
 for(int j=0;!EXTRA.fresh&&j<feedCount[N];j++){
  const u8*s=feeds[N][j];int p=s[0]*96+s[1];
  if(bit(JOBS.cleared,p))continue;
  if(s[2]==64&&pumpSource(p))sendWater(p,64);
  else if(s[2]==48&&L.wind>=9&&s[1]<95)sendWater(p+1,48);
 }
 int stalled=0;
 for(int j=0;j<H.siteN;j++){
  if(originalSite101(j))continue;
  int p=H.sites[j][1]*96+H.sites[j][2];
  if(H.sites[j][0]==14&&pumpSource(p))sendWater(p,64);
  if(H.sites[j][0]==15&&L.wind>=9)sendWater(p+1,48);
 }
 while(qRead!=qWrite){
  int p=pipeQ[qRead].pos,w=pipeQ[qRead].power;qRead=(qRead+1)&127;
  if(!w){sendWater(p,0);if(++stalled>=128)break;continue;}
  stalled=0;
  int dest[4],n=0;
  for(int k=0;k<4;k++){
   int t=p+(k==0?-1:k==1?96:k==2?1:-96);
   if((unsigned)t>=9216||(k==0&&p%96==0)||(k==2&&p%96==95))continue;
   if(!bit(WET,t)&&conducts(t))dest[n++]=t;
  }
  if(n>1){int part=divide(w,n);for(int i=0;i<n;i++)sendWater(dest[i],part);}
  else if(n){
   int v=baseAt(dest[0]);
   if((v==120||v==121||newPump(dest[0]))&&pumpSource(dest[0]))sendWater(dest[0],64);
   else if(w>1)sendWater(dest[0],w-1);
  }else if(qRead!=qWrite){
   int t=pipeQ[qRead].pos,b=pipeQ[qRead].power;qRead=(qRead+1)&127;
   sendWater(t,(clip(w+b,255)+b)&255);
  }
 }
 for(int j=0;j<E.fields;j++)tally(j);
}
