// The DOS toolbar shows these labels only during a mouse press.
static int toolHelp99;
static const char *const toolLabels99[]={
 "MOVE OBJECT","VIEW OBJECT","PLOP PAVED ROAD","PLOP DIRT ROAD",
 "PLOP FENCE","PLOP GATE","PLOP DITCH","PLOP VALVE","PLOP HAY",
 "PLOP TROUGH","PLOP TREE","BULLDOZE","FIELD","FUNCTIONS","HELP"
};
#ifndef HOSTCHECK
// Four 64x64 4bpp sprites reuse START's icon slots 128..383.
// Each eight-pixel scanline occupies one aligned word in tile order.
static void toolPanel99(void){
 volatile u16 *pal99=(volatile u16*)0x5000200;
 pal99[241]=controlPal[0];pal99[242]=controlPal[12];
 volatile unsigned *tiles=(volatile unsigned*)0x6011000;
 for(int row=0;row<16;row++){
  const char *s=row==14?"":toolLabels99[row==15?14:row];
  for(int col=0;col<16;col++){
   int ch=col&&*s?*s++:' ';
   int base=512*((row/8)*2+col/8)+64*(row%8)+8*(col%8);
   for(int y=0;y<8;y++){
    unsigned v=0x22222222;
    if(col){
     const u8 *glyph=statusFont[64+ch-32]+8*y;
     for(int x=0;x<8;x++)if(glyph[x]==209)v-=1u<<(4*x);
    }else if(y==3&&row!=14)v=0x11111111;
    else if((row==12&&y>3)||row==13||row==14)v=0x22212222;
    tiles[base+y]=v;
   }
  }
 }
}
#endif
