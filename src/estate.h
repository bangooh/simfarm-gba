// SSM building types 64..69. 0 = field, 7 = remove a plot.
static int waterAt(int x,int y){
 for(int i=0;i<H.siteN;i++){
  const u8*s=H.sites[i];
  if((unsigned)(x-s[1])<1+(s[0]==15)&&(unsigned)(y-s[2])<1+(s[0]==15))return i;
 }
 return -1;
}
static const u8 widths[]={8,1,2,3,3,3,4},heights[]={8,1,2,2,3,3,3};
static const u16 bases[]={12,440,441,445,451,460,469};
static int project,seedSlot,blueprint,armed;
static int song;
static const char* buildingName(int i){return i==7?"BULLDOZE":i?label[i+7]:"NEW FIELD";}
static int lotSize(int j){
 int x=SILO54(j)[0],y=SILO54(j)[1];
 // Deleted slots can share coordinates with a replacement of another size.
 if(BROKEN54(j)||x>=95||y>=95)return 1;
 return (j&&!BROKEN54(j-1)&&SILO54(j-1)[0]==x&&SILO54(j-1)[1]==y)||
  (j+1<E.capacity&&!BROKEN54(j+1)&&SILO54(j+1)[0]==x&&SILO54(j+1)[1]==y)?2:1;
}
static int inside(int x,int y,int l,int t,int w,int h){
 return (unsigned)(x-l)<(unsigned)w&&(unsigned)(y-t)<(unsigned)h;
}
static int reclaimed(int p){
 if(bit(JOBS.cleared,p))return 1;
 if(!E.pad)return 0;
 int id=bareSoil[N][p]>>2;if(!id)return 0;
 for(int j=0;j<E.fields;j++)if(FIELD54(j)[2]==id)return 0;
 return 1;
}
static int customDepot(int i){return i>=nstore[N]||RELEASED(i)[1]==255;}
static int customSilo(int j){
 return EXTRA.fresh||j>=siloMax[N]||SILO54(j)[0]!=siloXY[N][j][0]||SILO54(j)[1]!=siloXY[N][j][1]||bit(JOBS.cleared,SILO54(j)[0]*96+SILO54(j)[1]);
}
static int occupied(int x,int y){
 if(EXTRA.fresh&&inside(x,y,HOMESITE/12*8+1,HOMESITE%12*8+1,3,3))return 1;
 if(waterAt(x,y)>=0)return 1;
 for(int i=0;i<E.fields;i++)if(!FIELD54(i)[2]&&inside(x,y,FIELD54(i)[0],FIELD54(i)[1],8,8))return 1;
 for(int i=(JOBS.pad&1)?0:nstore[N];i<E.stores;i++){
  int k=D(i)[0]-63;
  if(customDepot(i)&&!LOST(i)&&inside(x,y,D(i)[1],D(i)[2],widths[k],heights[k]))return 1;
 }
 for(int j=(JOBS.pad&2)?0:siloMax[N];j<E.capacity;j++){
  int s=lotSize(j);if(customSilo(j)&&!BROKEN54(j)&&inside(x,y,SILO54(j)[0],SILO54(j)[1],s,s))return 1;
 }
 return 0;
}
static void stamp(int x,int y,int k){
 for(int i=0;i<widths[k];i++)for(int j=0;j<heights[k];j++)
  if(inside(x+i,y+j,X,Y,30,20))
   view[(y+j-Y)*32+x+i-X]=bases[k]+(k?i+widths[k]*j:0);
}
static void paintEstate(void){
 for(int i=(JOBS.pad&1)?0:nstore[N];i<E.stores;i++)if(customDepot(i)&&!LOST(i))stamp(D(i)[1],D(i)[2],D(i)[0]-63);
 for(int i=(JOBS.pad&2)?0:siloMax[N];i<E.capacity;){
  int s=lotSize(i);if(customSilo(i)&&!BROKEN54(i))stamp(SILO54(i)[0],SILO54(i)[1],s);i+=s*s;
 }
}
static int projectCost(int p){
 if(p==7)return 25;
 return p?P(p+7):Q(seedSlot+25)>0?0:P(seedSlot+25)+20;
}
