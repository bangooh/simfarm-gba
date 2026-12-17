// Independent of flash and atlas. Elevation sampling reads beyond the 96x96 edge
// into zero padding. Water mask is reused for flood timing after coast derivation.
static u8 terrain[21000],dryGenerated[1152];
// Keep the two low bits of the generated DOS soil value after the terrain
// pass. The unused gap and tail together fit all 9,216 samples. The high
// bits are encoded by the four soil tiles, tree species or rock band.
#define soilLow103 (terrain+9216)
#define floodGenerated (terrain+9216+2304)
_Static_assert(9216+2304+9216<=sizeof terrain,"generated ground cache");
static int terrainSoil103(int p){
 int t=terrain[p];
 if(t>=131&&t<147)return t-131;
 int hi=t>=200?4:(t-bareBase[N])*4;
 return hi+((soilLow103[p>>2]>>(2*(p&3)))&3);
}
static void ensureTerrain(void);
static const u8 coast[]={55,51,47,49,43,57,45,65,39,53,59,67,41,61,63,25};

static u16 terrainRng,history4[4];
static u8 smallState;
static int trand(void){
 for(int j=0;j<8;j++)terrainRng=(terrainRng>>1)|((((terrainRng>>1)^(terrainRng>>2))&1)<<15);
 return terrainRng;
}
static int bounded(int m){
 unsigned s=(history4[0]+history4[1]+history4[2]+history4[3])&65535;
 for(int j=3;j;j--)history4[j]=history4[j-1];
 history4[0]=s+(trand()&31);
 return clip((s&32767)/(32767/(m+1)),m);
}
static int smallTerrain(int m){
 int v=smallState=(smallState>>1)^((smallState&1)?184:0);
 while(v>m)v=(v>>1)^((v&1)?184:0);
 return v==m?0:v;
}
static int elevation(int x,int y){
 if(x<0)x=96-x;if(x>96)x-=96;
 if(y<0)y=96-y;if(y>96)y-=96;
 return (terrain[x*96+y]-15)&15;
}
static void waterPoint(int x,int y){
 if((unsigned)x<96&&(unsigned)y<96)floodGenerated[x*96+y]=1;
}
static void generateTerrain(void){
 terrainRng=JOBS.seed0;smallState=51;
 int r=terrainRng&7;history4[0]=1018+r;history4[1]=4521+r;history4[2]=202+r;history4[3]=419;
 for(int i=0;i<21000;i++)terrain[i]=0;
 for(int k=16;k;k>>=1){
  int mask=2*k-1;
  for(int x=0;x<96;x+=k)for(int y=0;y<96;y+=k){
   if(!(x&mask)&&!(y&mask))continue;
   int a;
   if(!(y&mask))a=(elevation(x+k,y)+elevation(x-k,y))/2;
   else if(!(x&mask))a=(elevation(x,y-k)+elevation(x,y+k))/2;
   else a=(elevation(x-k,y-k)+elevation(x+k,y-k)+elevation(x-k,y+k)+elevation(x+k,y+k))/4;
   terrain[x*96+y]=16+clip(a+bounded(mask)-k-1,14);
  }
 }
 for(int y=0;y<96;y++)for(int x=0;x<96;x++){
  int z=elevation(x,y),v=bareBase[N]+(z>>2);
  if(z>=10&&(trand()&15)<7)v=131+z;
  if(z>=4&&z<6&&(trand()&15)<2)v=200+(trand()&3);
  int p=x*96+y;
  soilLow103[p>>2]|=(z&3)<<(2*(p&3));
  terrain[p]=v;
 }
 for(int i=0;i<432;i++)trand();
 if(JOBS.flags&1){
  int vertical=trand()&1,pos=smallTerrain(94);
  for(int k=0;k<96;k++){
   if(pos>=0&&pos<96)for(int j=0;j<3;j++)waterPoint(vertical?pos+j:k,vertical?k:pos+j);
   int dir=trand()&1;pos+=(dir?1:-1)*(trand()&1);
  }
 }
 if(JOBS.flags&2){
  int x=smallTerrain(24);x+=smallTerrain(48);
  int y=smallTerrain(24);y+=smallTerrain(48);
  int h=4+(trand()&7);
  for(int a=0;a<2*h;a++){
   int row0=a<h?a:2*h-a,b=trand()&3,w=b+row0*2+1,start=x+b/2-w/2;
   for(int i=0;i<w;i++)waterPoint(start+i,y+a);
  }
 }
 const u8*w=floodGenerated;

 for(int p=0;p<9216;p++)if(w[p]){
  int x=p/96,y=p%96;
  int mask=8*(y&&!w[p-1])+4*(x<95&&!w[p+96])+2*(y<95&&!w[p+1])+(x&&!w[p-96]);
  terrain[p]=coast[mask]+(mask!=15?(trand()&1):0);
 }
}
static void ensureTerrain(void){
 unsigned key=(N<<20)|(JOBS.flags<<16)|JOBS.seed0;
 if(key!=terrainKey){generateTerrain();terrainKey=key;hydroKey=0;}
}
// DESIGN stores the soil palette selected at GENERATE, independently of
// subsequent changes to the rainfall slider. Only EDIT/MAP remap the four
// neutral soil IDs. The generator, water cache and path costs use the
// original seed and elevation.
// Addon.options bits 0..4 are the game options. Bit 7 records a new
// preview, bits 5..6 retain its soil band.
static int soilBand102(void){
 return EXTRA.fresh&&(EXTRA.options&128)?15+4*((EXTRA.options>>5)&3):bareBase[N];
}
static int soilTile102(int tile,int band){
 return (unsigned)(tile-21)<4?band+tile-21:tile;
}
static int baseAt(int p){
 int v=maps[N*9216+p];if(!JOBS.seed0)return v;
 if(!EXTRA.fresh)if(parcelInfo[N][(p/768)*12+p%96/8][0]||!((v>=15&&v<=30)||(v>=131&&v<=146)||(v>=535&&v<=538)))return v;
 ensureTerrain();
 int a=terrain[p];return a>=200?535+a-200:a;
}
static int wetCell(int p){
 if(EXTRA.fresh)return (unsigned)(baseAt(p)-39)<30;
 if(bit(waterEdge[N],p))return 1;
 if(!JOBS.seed0)return 0;
 int a=baseAt(p);return a>=39&&a<=68&&a!=maps[N*9216+p];
}

// Mirror livestock.py on the effective water surface, including template water.
static void prepareHydro(void){
 ensureTerrain();
 if(hydroKey==terrainKey)return;
 for(int p=0;p<9216;p++)floodGenerated[p]=0;
 for(int j=0;j<1152;j++)dryGenerated[j]=0;
 for(int p=0;p<9216;p++)if(wetCell(p)){
  int x=p/96,y=p%96,v=baseAt(p);
  if(v!=120&&v!=121&&v!=172&&v!=173){
   int count=0;
   for(int i=x-1;i<=x+1;i++)for(int j=y-1;j<=y+1;j++)
    if((unsigned)i<96&&(unsigned)j<96)count+=wetCell(i*96+j);
   if(count<=6)mark(dryGenerated,p);
  }
  if(x>=94||y>=94)continue;
  for(int i=x>1?x-2:0;i<=x;i++)for(int j=y?y-1:0;j<=y+1;j++){
   int k=i*96+j,t=baseAt(k);
   if(!floodGenerated[k]&&t!=172&&t!=173)floodGenerated[k]=1+(x*94+y)/64;
  }
 }
 hydroKey=terrainKey;
}
static int floodAt(int p){
 if(!JOBS.seed0||(!EXTRA.fresh&&!JOBS.flags))return floodPass[N][p];
 prepareHydro();return floodGenerated[p];
}
static int dryAt(int p){
 if(!JOBS.seed0||(!EXTRA.fresh&&!JOBS.flags))return bit(dryTiles[N],p);
 prepareHydro();return bit(dryGenerated,p);
}

// Drought exposes the banks. The permanent water mark survives in a save,
// so use the current shoreline for the field view, atlas and inspection.
static int presentWater97(int p){
 return wetCell(p)&&!(EXT.danger[2]&&dryAt(p));
}
static int waterTile97(int p,int v){
 if(!EXT.danger[2]||(unsigned)(v-39)>=30)return v;
 if(dryAt(p))return 28;
 if(!wetCell(p))return v;
 int x=p/96,y=p%96;
 int mask=8*(y&&!presentWater97(p-1))+4*(x<95&&!presentWater97(p+96))+
          2*(y<95&&!presentWater97(p+1))+(x&&!presentWater97(p-96));
 // Keep the paired tile's variation. Never draw a random number to repaint.
 return coast[mask]+(mask!=15&&!(v&1));
}
