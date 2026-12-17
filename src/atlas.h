// Overhead map scratch lives in the same 64 KiB as routing and flash I/O.
// Normal writers set routesDirty=1, prepareNav clears it. Only an intact
// atlas has the tag 2. Never reuse a snapshot across an open or a day tick.
enum { ATLAS_TAG97=2, ATLAS_BG97=34560, ATLAS_GRID97=9216,
       ATLAS_UNDER97=ATLAS_BG97+2*ATLAS_GRID97,
       ATLAS_LEGEND101=ATLAS_UNDER97+4*(2*(40+27)+2*(11+11)) };
_Static_assert(ATLAS_LEGEND101+64*80<=BANK_BYTES,"atlas scratch");
// 16-bit tile IDs stay cached across layer switches. Levels are transient
// and share their space with undo / legend only after the layer is painted.
_Static_assert(ATLAS_UNDER97+ATLAS_GRID97<=BANK_BYTES,"atlas levels");
static int atlasMarks97;
static int atlasLegendSaved101;
static unsigned atlasDay97;
static int atlasLayer97;

// Map (x,y) to a pixel within the window's 16x16 block of 8x8 tiles.
static int atlasPixel97(int x,int y){
 return (36+(y>>3)*30+(x>>3))*64+8*(y&7)+(x&7);
}
static void dot79(int,int,int);
static int label79(int,int,const char*,int);
// DOS MAP '?' overlays four pairs of icon labels on the map while held.
// Save just these 8 x 10 tiles above the cursor undo list.
static void atlasLegend101(int show){
 Word91 *saved=(Word91*)(packedBank+ATLAS_LEGEND101);
 for(int row=0;row<10;row++){
  Word91 *map=(Word91*)(packedBank+atlasPixel97(0,row*8));
  for(int j=0;j<8*16;j++){
   if(show)*saved=map[j];else map[j]=*saved;
   saved++;
  }
 }
 atlasLegendSaved101=show;
 if(!show)return;
 static const char*const labels[]={"PROPERTY","WEEDS","TOXICITY","WATER",
                                 "NUTRIENTS","FIELD PROFIT","DISEASE","PESTS"};
 int black=ink77[6];
 for(int y=8;y<88;y++)for(int x=48;x<112;x++)
  dot79(x,y,x==48||x==111||y==87?black:ink77[0]);
 for(int j=0;j<4;j++){
  int y=21+j*19;
  for(int x=48;x<60;x++){
   if(x<53)dot79(x,y,black);
   else{dot79(x,y-4,black);dot79(x,y+4,black);}
  }
  for(int k=-4;k<=4;k++)dot79(53,y+k,black);
  label79(61,y-6,labels[j*2],black);
  label79(61,y+2,labels[j*2+1],black);
 }
}
// One physical pixel per border. Record every overwritten pixel, including
// intersections, and unwind in reverse order before the next cursor move.
static void atlasInk101(int x,int y,u8 ink){
 if((unsigned)x>=128||(unsigned)y>=128)return;
 int i=atlasPixel97(x,y);
 Word91 *undo=(Word91*)(packedBank+ATLAS_UNDER97);
 undo[atlasMarks97++]=(unsigned)i|((unsigned)packedBank[i]<<16);
 if(!ink){
  // The DOS frame inverts the four EGA planes, including areas under H/T.
  // Both brown entries map to one GBA color. Ground uses EGA 11.
  static const u8 ega[]={0,0,1,2,3,4,5,6,11,8,9,10,12,13,14,15};
  ink=atlasEGA102[15^ega[packedBank[i]]];
 }
 packedBank[i]=ink;
}
static void atlasFrame101(int x,int y,int w,int h,u8 ink){
 int left=(4*x+2)/3,top=(4*y+2)/3;
 int right=(4*(x+w)+2)/3-1,bottom=(4*(y+h)+2)/3-1;
 for(int i=left;i<=right;i++){atlasInk101(i,top,ink);atlasInk101(i,bottom,ink);}
 for(int j=top+1;j<bottom;j++){atlasInk101(left,j,ink);atlasInk101(right,j,ink);}
}
static void atlasCursor97(void){
 // The 30x20 background includes the forecast, date and shortcut rows.
 // The toolbar hides four more columns unless the pointer is under it.
 int left=ui&&tx-X>=4?4:0;
 atlasFrame101(atlasOriginX104()+left,atlasOriginY104()+(ui?fieldTop105():0),30-left,ui?17:20,0);
 if(atlasFocus98&&layer72==1)atlasFrame101(mx72&~7,my72&~7,8,8,2);
}

// Preserve the old paint order. Most of the world is unmodified, so visit
// changed parcels and nonzero masks instead of running every test per tile.
static void atlasGround97(u16 *grid){
 if(!JOBS.seed0){
  const u16 *base=maps+N*9216;
  for(int p=0;p<9216;p++)grid[p]=base[p];
 }else if(EXTRA.fresh){
  ensureTerrain();int band=soilBand102();
  for(int p=0;p<9216;p++){
   int t=terrain[p];grid[p]=t>=200?535+t-200:soilTile102(t,band);
  }
 }else for(int p=0;p<9216;p++)grid[p]=baseAt(p);
 // Resolve the active masks once, matching dryAt and floodAt. Keep the
 // ordinary map path identical under drought. Isolated water gets tile 25.
 int generated=JOBS.seed0&&(EXTRA.fresh||JOBS.flags);
 if(generated&&(HAZ[2]||HAZ[3]))prepareHydro();
 const u8 *dry=generated?dryGenerated:dryTiles[N];
 if(HAZ[2]){
  u8 *wet=packedBank+ATLAS_UNDER97; // Temporary until the overlay levels are built.
  for(int q=0;q<1152;q++)wet[q]=EXTRA.fresh?0:waterEdge[N][q];
  if(JOBS.seed0)for(int p=0;p<9216;p++)
   if((unsigned)(terrain[p]-39)<30&&(EXTRA.fresh||wetCell(p)))mark(wet,p);
  for(int q=0;q<1152;q++)wet[q]&=~dry[q];
  // Each byte is one vertical strip of eight cells. At the farm boundary
  // the missing neighbor cannot contribute to a four-sided coast.
  for(int q=12;q<1140;q++)if(wet[q]){
   int m=wet[q],column=q%12;
   int near=(m<<1)|(m>>1)|wet[q-12]|wet[q+12]|
            (column?wet[q-1]>>7:1)|(column<11?wet[q+1]<<7:128);
   m&=~near;
   for(int p=q*8;m;m>>=1,p++)if((m&1)&&(unsigned)(baseAt(p)-39)<30)grid[p]=coast[15];
  }
 }
 const u8 *soil=bareSoil[N];
 int base=soilBand102();
 if(E.pad){
  u8 retained[64]={1};
  for(int j=0;j<E.fields;j++){
   int id=FIELD54(j)[2];if(id<64)retained[id]=1;
  }
  for(int p=0;p<9216;p++)if(!retained[soil[p]>>2])grid[p]=base+(soil[p]&3);
 }
 for(int q=0;q<1152;q++)if(JOBS.cleared[q]){
  int m=JOBS.cleared[q];
  for(int p=q*8;m;p++,m>>=1)if(m&1)grid[p]=base+(soil[p]&3);
 }
 for(int q=0;q<144;q++)if(JOBS.zone[q]){
  int l=q/12*8,t=q%12*8;
  for(int x=l;x<l+8;x++)for(int y=t;y<t+8;y++){
   int v=townTile(x,y);if(v>=0)grid[x*96+y]=v;
  }
 }
 const u8 *work=state.works[N];
 for(int q=0;q<1152;q++){
  int cut=CUT[q],w=work[q*2]|(work[q*2+1]<<8);
  if(!(cut|w))continue;
  for(int p=q*8;cut|w;p++,cut>>=1,w>>=2){
   int s=w&3;
   if(cut&1)grid[p]=s==3?131:s?172:87;
   else if(s)grid[p]=baseTile[s];
  }
 }
 if(HAZ[2])for(int q=0;q<1152;q++)if(dry[q]){
  int m=dry[q];
  for(int p=q*8;m;p++,m>>=1)if(m&1)grid[p]=28;
 }
 if(HAZ[3]){
  const u8 *pass=generated?floodGenerated:floodPass[N];
  for(int p=0;p<9216;p++)if(pass[p]&&pass[p]<=EXT.town[0])grid[p]=55;
 }
 for(int i=0;i<E.fields;i++){
  int t=PLOT54(i).tile;if(!t)continue;
  int p=FIELD54(i)[0]*96+FIELD54(i)[1];
  for(int x=0;x<8;x++)for(int y=0;y<8;y++)
   grid[p+x*96+y]=BARE54(i)[y]&(1<<x)?36:t;
 }
 for(int i=0;i<E.stores;i++)if(customDepot(i)&&!LOST(i)){
  int k=D(i)[0]-63;for(int x=0;x<widths[k];x++)for(int y=0;y<heights[k];y++)
   grid[(D(i)[1]+x)*96+D(i)[2]+y]=bases[k]+x+y*widths[k];
 }
 for(int i=0;i<E.capacity;i++)if(customSilo(i)&&!BROKEN54(i)){
  int s=lotSize(i);for(int x=0;x<s;x++)for(int y=0;y<s;y++)
   grid[(SILO54(i)[0]+x)*96+SILO54(i)[1]+y]=bases[s]+x+y*s;
 }
}
static void atlasLevels97(u8 *levels){
 if(layer72==1){
  for(int q=0;q<144;q++){
   int i=owner(q),v=i==1?4:i==2?5:i?9:255,p=(q/12)*768+(q%12)*8;
   for(int x=0;x<8;x++)for(int y=0;y<8;y++)levels[p+x*96+y]=v;
  }
 }else if(layer72==4){
  // The DOS water ramp uses the complete soil value, independent of
  // which rainfall band or tree/rock graphic covers that cell.
  for(int p=0;p<9216;p++){
   if(wetCell(p)){levels[p]=32;continue;}
   int soil=EXTRA.fresh&&JOBS.seed0?terrainSoil103(p):JOBS.seed0?(baseAt(p)&3):soil72[N][p];
   levels[p]=clip(4+H.landWet+soil,32);
  }
 }else{
  u8 v0=layer72==5?32:layer72==6?255:1;
  for(int p=0;p<9216;p++)levels[p]=v0;
  static const u8 attr[]={0,0,9,11,0,7,12,10,8};
  for(int i=0;i<E.fields;i++){
   int v=PLOT54(i).f[attr[layer72]];v=layer72==6?32-(v>>11):1+clip(v>>3,31);
   int p=FIELD54(i)[0]*96+FIELD54(i)[1];
   for(int x=0;x<8;x++)for(int y=0;y<8;y++)levels[p+x*96+y]=v;
  }
 }
}
static void atlasMarker102(int cell,int offset,int glyph){
 int x=clip((16*(cell/12)+offset)*2/3,121),y=clip((16*(cell%12)+offset)*2/3,121);
 const u8 *ink=(const u8*)graphics+(848+glyph)*64;
 for(int v=0;v<7;v++)for(int u=1;u<7;u++)
  if(ink[8*v+u])packedBank[atlasPixel97(x+u,y+v)]=ink77[6];
}
static void atlasPaint97(void){
 u8 *out=packedBank,*levels=out+ATLAS_UNDER97;
 const u16 *grid=(const u16*)(out+ATLAS_BG97);
 const Word91 *frame0=(const Word91*)frames74[BG74_MINIMAP-70];
 // The center 16x16 tiles are replaced below.
 for(int y=0;y<18;y++){
  int b=y*30*16;
  for(int j=0;j<30*16;j++){
   if(y>0&&y<17&&j==6*16)j=22*16;
   ((Word91*)out)[b+j]=frame0[b+j];
  }
 }
 if(layer72)atlasLevels97(levels);
 for(int y=0;y<128;y++)for(int x=0;x<128;x+=8){
  int p=(x*3/4)*96+y*3/4;
  u8 *row0=out+atlasPixel97(x,y);
  for(int j=0;j<8;j++){
   int k=p+(j*3/4)*96,v=layer72?levels[k]:255;
   // Terrain and intensity ramps share the 192-to-128 DOS sample phase.
   int sub=((3*j/2)&1)+2*((3*y/2)&1);
   if(layer72==1){
    // Each eighth cell starts one thin grid line, including at x/y=0.
    if(((x+j)*3&31)<3||(y*3&31)<3)v=1;
    if(v!=255){row0[j]=atlasEGA102[v];continue;}
   }else if(v<=32){
    row0[j]=ramp72[v][sub];continue;
   }
   // Sample the 2x2 color minimap from FAR_MAPC, not the EDIT artwork.
   row0[j]=atlasEGA102[atlasMini102[grid[k]][sub]];
  }
 }
 atlasMarker102(HOMESITE,0,'H');
 atlasMarker102(TOWNBASE,8,'T');
 if(layer72>=2){
  label79(185,34,"LOW",ink77[6]);label79(213,34,"HIGH",ink77[6]);
  for(int y=0;y<12;y++)for(int x=0;x<44;x++)
   dot79(x+185,y+41,ramp72[1+x*31/43][(x&1)+2*(y&1)]);
 }
}
static void liveAtlas(int sameView){
 unsigned day=(unsigned)L.years*512+NOW*8+L.day;
 if(!sameView||routesDirty!=ATLAS_TAG97||atlasDay97!=day){
  routesDirty=ATLAS_TAG97;
  atlasDay97=day;atlasLayer97=-1;
  atlasGround97((u16*)(packedBank+ATLAS_BG97));
 }
 if(atlasLayer97!=layer72){
  atlasPaint97();atlasLayer97=layer72;atlasMarks97=atlasLegendSaved101=0;
 }else{
  if(atlasLegendSaved101)atlasLegend101(0);
  Word91 *undo=(Word91*)(packedBank+ATLAS_UNDER97);
  while(atlasMarks97){u32 v=undo[--atlasMarks97];packedBank[v&65535]=v>>16;}
 }
 // The type highlight is a sprite, so entering the map never repaints its base.
 atlasCursor97();
 if(mapHelp72)atlasLegend101(1);
}
