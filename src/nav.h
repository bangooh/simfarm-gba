// Navigation does not depend on the rendered road corner or animation frame.
// The high nibble caches passability and the low nibble caches road exits.
#define nav transfer.search.roads
static u32 navKey;
static void invalidateNav(void){navKey=0;}
// New structures are overlays on walkable ground. Cache their footprints
// once per rebuild, leaving entrances to the source/target depots to canPass.
static void footprint88(int x,int y,int w,int h){
 for(int i=0;i<w&&x+i<96;i++)for(int j=0;j<h&&y+j<96;j++)nav[(x+i)*96+y+j]=128;
}
static void prepareNav(void){
 if(routesDirty){navKey=0;routesDirty=0;}
 unsigned key=1+N+16*E.fields+1024*E.stores+65536*H.links+
   (EXT.danger[2]?1u<<21:0)+(EXT.danger[3]?(1u+EXT.town[0])<<22:0);
 if(navKey==key)return;
 navKey=key;
 for(int i=0;i<9216;i++)nav[i]=0;
 if(EXTRA.fresh)footprint88(HOMESITE/12*8+1,HOMESITE%12*8+1,3,3);
 for(int i=0;i<H.siteN;i++){
  int size=1+(H.sites[i][0]==15);
  footprint88(H.sites[i][1],H.sites[i][2],size,size);
 }
 for(int i=(JOBS.pad&1)?0:nstore[N];i<E.stores;i++)if(customDepot(i)&&!LOST(i)){
  int k=D(i)[0]-63;
  footprint88(D(i)[1],D(i)[2],widths[k],heights[k]);
 }
 for(int i=(JOBS.pad&2)?0:siloMax[N];i<E.capacity;i++)if(customSilo(i)&&!BROKEN54(i)){
  int size=lotSize(i);
  footprint88(SILO54(i)[0],SILO54(i)[1],size,size);
 }
}
#ifdef HOSTCHECK
static int navInfo(int x,int y){
 int p=96*x+y;
 if(nav[p]&128)return nav[p];
 int v;
 if((EXT.danger[2]||EXT.danger[3])&&(v=weatherTile(p))){}
 else if(JOBS.zone[(x>>3)*12+(y>>3)])v=townTile(x,y);
 else if(E.pad||H.links||bit(JOBS.cleared,p)||workAt(p))v=workTile(x,y);
 else v=baseAt(p);
 int road=(unsigned)(v-150)<24||v==118||v==119||(unsigned)(v-188)<4;
 int ok=road||(unsigned)(v-15)<16||v==36||cropAt(x,y)>=0;
 return nav[p]=128+64*road+32*ok+(nav[p]&31);
}
#endif
static int streetTile(int x,int y){
 int p=x*96+y;
 if((EXT.danger[2]||EXT.danger[3])&&weatherTile(p))return 0;
 if(JOBS.zone[(x>>3)*12+(y>>3)])return (unsigned)(townTile(x,y)-150)<24;
 int w=workAt(p);if(w)return w<=2;
 if(bit(JOBS.cleared,p))return 0;
 return (unsigned)(baseAt(p)-150)<24;
}
static int streetExits104(int x,int y){
 int m=0;
 if(y&&streetTile(x,y-1))m|=1;
 if(x<95&&streetTile(x+1,y))m|=2;
 if(y<95&&streetTile(x,y+1))m|=4;
 if(x&&streetTile(x-1,y))m|=8;
 return m;
}
static int exitsAt(int x,int y){
 int p=x*96+y;
 if(nav[p]&16)return nav[p]&15;
 int m=streetExits104(x,y);
 nav[p]|=16+m;return m;
}
