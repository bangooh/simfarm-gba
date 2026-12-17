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
  int x0=152+16*(i%4),y0=8+16*(i/4);
  const u8 *icon=(const u8*)crp[G(i)];
  for(int y=0;y<16;y++)for(int x=0;x<16;x++){
   int edge=!x||x==15||!y||y==15;
   int p=((y/8)*2+x/8)*64+(y&7)*8+(x&7);
   dot79(x0+x,y0+y,edge?(i==row?ink77[7]:marketSoil98):icon[p]);
  }
 }
 const u8 *name=marketName98[G(row)];
 for(int i=0;i<8*64;i++)packedBank[(10*30+21)*64+i]=name[i];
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
// DOS CASHFLOW.BMP bands, two columns, 8-pixel DOS rows mapped to 5–6 pixels.
static void entry80(int side,int row,const char*label,int tone,int known,Amount81 amount,int neg){
 int left=side==1?123:14,end=side==0?121:side==1?226:192;
 int y=2+row*6-(row>=2)-(row>=14);
 int ink=tone==2?ink77[5]:ink77[6];
 for(int j=y;j<y+6;j++)for(int x=left;x<end;x++)dot79(x,j,paper78[tone]);
 label79(left+1,y,label,ink);
 if(tone==2)return;
 if(!known){label79(end-10,y,"--",ink);return;}
 int start=amount79(side==2?161:end-1,y,amount,ink,0);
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
