// 3x5, one-pixel strokes. Figures use a fixed four-pixel advance.
static const u8 micro79[][5]={
 {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
 {7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7},
 {2,5,7,5,5},{6,5,6,5,6},{7,4,4,4,7},{6,5,5,5,6},{7,4,6,4,7},
 {7,4,6,4,4},{7,4,5,5,7},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,7},
 {5,5,6,5,5},{4,4,4,4,7},{17,27,21,17,17},{9,13,11,9,9},{7,5,5,5,7},
 {7,5,7,4,4},{2,5,5,7,3},{6,5,6,5,5},{7,4,7,1,7},{7,2,2,2,2},
 {5,5,5,5,7},{5,5,5,5,2},{17,17,21,27,17},{5,5,2,5,5},{5,5,2,2,2},{7,1,2,4,7},
 {0,0,0,0,0},{3,6,7,3,6},{0,0,7,0,0},{1,1,2,4,4}
};
static void dot79(int x,int y,int ink){
 packedBank[((y/8)*30+x/8)*64+(y&7)*8+(x&7)]=ink;
}
// Reuse the panel scratch buffer before VBlank. Crop and map windows
// never coexist. Keep every DOS separator visible on top of the red bars.
static void marketArt98(void){
 routesDirty=1;
 const Word91 *src=(const Word91*)frames74[BG74_HISTORY-70];
 for(int k=0;k<34560/4;k++)((Word91*)packedBank)[k]=src[k];
 for(int i=0;i<30;i++){
  int top=marketCell101(LOCAL.history[row][i],biology[G(row)][0]);
  for(int y=top;y<105;y++)if(y%3){
   int x=9+4*i;
   for(int j=0;j<3;j++)dot79(x+j,16+y,ink77[2]);
  }
 }
 for(int x=8;x<=128;x++)dot79(x,70,ink77[3]);
 for(int i=0;i<16;i++){
  int x0=136+24*(i%4),y0=8+24*(i/4);
  const u8 *icon=fieldCrop108[G(i)];
  for(int y=0;y<24;y++)for(int x=0;x<24;x++){
   int edge=!x||x==23||!y||y==23;
   dot79(x0+x,y0+y,edge?marketSoil98:icon[y*24+x]);
  }
 }
 const u8 *name=marketName98[G(row)];
 for(int i=0;i<8*64;i++)packedBank[(14*30+21)*64+i]=name[i];
}
static int glyph79(int x,int y,int c,int ink){
 if(c=='$'){
  const u8 sign[]={2,7,4,7,1,7,2};
  for(int i=0;i<7;i++)for(int j=0;j<3;j++)if(sign[i]&(4>>j))dot79(x+j,y-1+i,ink);
  return x+4;
 }
 int n=c>='A'?10+c-'A':c>='0'?c-'0':c=='$'?37:c=='-'?38:c=='/'?39:36;
 int w=c=='M'||c=='W'?5:c=='N'?4:3;
 for(int i=0;i<5;i++)for(int j=0;j<w;j++)if(micro79[n][i]&(1<<(w-j-1)))dot79(x+j,y+i,ink);
 return x+w+1;
}
static int label79(int x,int y,const char*s,int ink){
 while(*s)x=glyph79(x,y,*s++,ink);
 return x;
}
static int amount79(int end,int y,Amount81 v,int ink,int dollars){
 int x=end;
 do{x-=4;glyph79(x,y,'0'+v%10,ink);v/=10;}while(v);
 if(dollars){x-=5;glyph79(x,y,'$',ink);}
 return x;
}
// The DOS status strip scrolls through five years in a three-month window.
// Use the same first week for the strip, selected cell and scrollbar.
// Coordinates here exclude the wood title bar.
static void portrait108(int top,const u8 *src){
 for(int y=0;y<24;y++)for(int x=0;x<24;x++)dot79(8+x,top+y,*src++);
}
static void calendar107(void){
 static const char*const months[]={"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
 int base=clip(week/4*4,228);
 int tool=actions72==TOOLS101?cmd72:actions72==HARVEST102?10:actions72==CONTRACT101?5:armed111;
 portrait108(2,fieldCrop108[G(CROP)]);
 int preview=tool>=FIRST_CROP110?tool-FIRST_CROP110:pick;
 portrait108(39,tool>=5&&tool<=10?fieldTool108[tool-5]:fieldCrop108[G(preview)]);
 for(int i=0;i<16;i++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)
  dot79(79+9*(i&7)+x,6+9*(i>>3)+y,crp[G(i)][13][8*y+x]);
 for(int i=0;i<6;i++){
  const u8 *icon=i<2?(const u8*)(graphics+32*(i?198:440)):inside54[7+i-2];
  for(int y=0;y<8;y++)for(int x=0;x<8;x++)dot79(158+10*(i%3)+x,6+9*(i/3)+y,icon[y*8+x]);
 }
 if(fieldTool72){
  int x=fieldTool72==1?35:55;
  for(int i=0;i<20;i++)for(int j=0;j<16;j++)if(!i||i==19||!j||j==15)dot79(x+j,5+i,ink77[3]);
 }
 for(int j=0;j<3;j++){
  const char *name=months[(base/4+j)%12];
  for(int i=0;i<3;i++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)
   if(fieldFont108[name[i]-32][y]&(128>>x))dot79(57+64*j+8*i+x,30+y,ink77[6]);
 }
 for(int j=0;j<12;j++){
  int x=38+j*16,c=scheduleCode107[j];
  const u8 *icon=(unsigned)(c-688)<128?strip107[G((c-688)>>3)][c&7]:
     (unsigned)(c-832)<16?strip107[G(c-832)][9]:marks107[c==440?0:c==198?1:2];
  for(int y=0;y<16;y++)for(int u=0;u<16;u++)dot79(x+u,49+y,icon[y*16+u]);
  // DOS 2D4B0..2D535 draws white text over the tile, staggered by six pixels.
  if(fieldTool72){
   int n=weekValue78[j],top=51+6*(j&1);
   int digits=n>=100?3:n>=10?2:1;
   for(int i=digits-1;i>=0;i--,n/=10){
    const u8 *glyph=fieldFont108['0'-32+n%10];
    int w=digits==3?5:8;
    for(int y=0;y<7;y++)for(int u=0;u<w;u++)
     if(glyph[y]&(128>>(w==5?(u*8+4)/5:u)))dot79(x+i*w+u,top+y,ink77[5]);
   }
  }
  if(base+j==NOW)for(int y=40;y<48;y++)for(int u=7;u<=8;u++)dot79(x+u,y,ink77[5]);
 }
 int pos=53+(base*149+114)/228;
 for(int y=0;y<8;y++)for(int x=0;x<13;x++)
  dot79(pos+x,65+y,ink77[!x||!y?5:x==12||y==7?4:0]);
 for(int y=0;y<8;y++)for(int x=0;x<56;x++)dot79(80+x,90+y,ink77[x<maturity77?1:0]);
}
// DOS CASHFLOW.BMP bands, two columns, 8-pixel DOS rows mapped to 5–6 pixels.
static void entry80(int side,int row,const char*label,int tone,int known,Amount81 amount,int neg){
 int left=side==1?123:14,end=side==0?121:226;
 int y=2+row*6-(row>=2)-(row>=14);
 int ink=tone==2?ink77[5]:ink77[6];
 for(int j=y;j<y+6;j++)for(int x=left;x<end;x++)dot79(x,j,paper78[tone]);
 label79(left+1,y,label,ink);
 if(tone==2)return;
 if(!known){label79(end-10,y,"--",ink);return;}
 int start=amount79(end-1,y,amount,ink,0);
 if(neg)glyph79(start-4,y,'-',ink);
}
static const void*book79(void){
 routesDirty=1;
 for(int k=0;k<34560;k++)packedBank[k]=frames74[BG74_BAL-70][k];
 Report81 r=report81();
 FarmAssets105 a=farmAssets105();
 Amount81 sales=r.sales,spent=r.spent;
 const char *asset[]={"CASH","MACHINERY","LAND","FUTURES","LIVESTOCK"};
 const u32 val[]={F.cash,a.machinery,a.land,0,a.herd};
 const char *rev[]={"CROP SALES","MACHINERY SALES","LAND SALES","FUTURES SOLD","ANIMAL SALES"};

 // ledger[0][4] records actual repayments, including principal, never interest alone.
 const char *cost[]={"SEED","MACHINERY","LAND PURCHASES","FUTURE LOSSES","STRUCTURES","LIVESTOCK","CHEMICALS","LOAN PAYMENTS","LEASED MACHINES","TAXES","MISCELLANEOUS"};

 entry80(0,0,"ASSETS",2,0,0,0);
 entry80(1,0,"EXPENDITURES",2,0,0,0);
 entry80(0,12,"ANNUAL REVENUE",2,0,0,0);
 for(int i=0;i<5;i++){
  entry80(0,2+i,asset[i],!(i&1),1,val[i],0);
  entry80(0,14+i,rev[i],!(i&1),1,r.earned[i],0);
 }
 for(int i=0;i<11;i++)entry80(1,2+i,cost[i],!(i&1),1,r.cost[i],0);
 entry80(0,10,"TOTAL ASSETS",3,1,(Amount81)F.cash+propertyValue105(a),0);
 entry80(0,20,"TOTAL REVENUE",3,1,sales,0);
 entry80(1,18,"TOTAL EXPENSES",3,1,spent,0);
 entry80(1,20,"PROFIT/LOSS",3,1,spent>sales?spent-sales:sales-spent,spent>sales);
 entry80(2,21,DOS_TAX_ESTIMATE,1,1,taxes(),0);
 entry80(2,22,"QUARTERLY LOAN PAYMENT",0,1,H.installment,0);
 return packedBank;
}
// Centre each full raster inside the recessed weather boxes.
static void weatherTile79(int x,int y,const u8 *pixels){
 for(int j=0;j<8;j++)for(int k=0;k<8;k++)dot79(x+k,y+j,pixels[j*8+k]);
}
static void panelText79(int mid,int y,const char*s){
 int n=0;while(s[n])n++;
 for(int i=0;i<n;i++)weatherTile79(mid-4*n+8*i,y,(const u8*)shopFont[s[i]-32]);
}
static void weatherNumber79(int mid,int y,int value,int unit){
 char b[7];int k=6;b[k]=0;if(unit)b[--k]='F';
 if(value<0)value=0;
 do{b[--k]='0'+value%10;value/=10;}while(value&&k);
 panelText79(mid,y,b+k);
}
static const void*weather79(void){
 routesDirty=1;
 for(int i=0;i<34560;i++)packedBank[i]=frames74[BG74_WEATHER-70][i];
 // Paste only the interior. Preserve the top bevel of the row below at y=86.
 for(int j=3;j<59;j++)for(int i=2;i<94;i++)
  dot79(72+i,24+j,sky79[skyArt][((j/8)*12+i/8)*64+(j&7)*8+i%8]);
 panelText79(204,24,"WIND");weatherNumber79(204,64,L.wind,0);panelText79(204,72,"MPH");
 const char*names[]={"SUN","MIX","CLD","RNY","SNW"};
 for(int j=0;j<5;j++){
  int mid=40+j*40,c=outlookIcons[j];
  weatherTile79(mid-4,104,(const u8*)(graphics+(204+c)*32));
  panelText79(mid,112,names[c]);weatherNumber79(mid,120,outlookTemp[j],1);
 }
 return packedBank;
}

static const void*airPanel80(void){
 routesDirty=1;
 for(int k=0;k<34560;k++)packedBank[k]=airFrame[k];
 for(int i=0;i<3;i++){
  int y=toolY80(i)-8;
  const u8*im=airButtons76[2*i+(jet.row==i)];
  for(int j=0;j<26;j++)for(int x=7;x<33;x++)
   dot79(24+x,y+j,im[((j/8)*5+x/8)*64+(j&7)*8+x%8]);
  int n=airCost(i),x=62;
  do{x-=8;weatherTile79(x,y+29,shopFont[16+n%10]);n/=10;}while(n);
 }
 return packedBank;
}
