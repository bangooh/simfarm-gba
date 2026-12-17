// DOS 0xc8f8 -> 0xbdbe -> 0xd2ea. One north-facing car per
// completed week at the town origin, using the first free record.
// Keep traffic's stream separate so previews and traffic cannot reroll weather.
static void streetSpawn89(void){
 for(int i=0;i<16;i++)if(!LOCAL.cars[i].type){
  int p=TOWNBASE;
  LOCAL.cars[i]=(StreetCar){8*(p/12),8*(p%12),0,1+(advance89(&LOCAL.stream)&3)};
  break;
 }
}
static int carHidden(int i){
 StreetCar*c=LOCAL.cars+i;
 for(int j=0;j<i;j++){StreetCar*t=LOCAL.cars+j;if(t->type&&t->x==c->x&&t->y==c->y)return 1;}
 return animalAt(c->x,c->y)>=0||vehicleHere(c->x,c->y,-1)>=0||stationAt(c->x,c->y)>=0;
}
// DOS 0xd6f4 calls 0xa254 before testing the destination. At an edge
// the forward candidate can be the current tile even without an exit bit.
// 0xd7a4 uses the ownership bit of the actual tile, including starting lots.
static int carRoad91(int x,int y,int road){
 if(!road)return 0;
 int p=x*96+y;
 if(owner(parcelIndex(x,y))!=1)return 1;
 if(workAt(p))return surface(p)!=1||bridgeAt(p);
 return (unsigned)(baseAt(p)-161)>=11;
}
static void streetStep(void){
 // MAP and the road cache share RAM. Read the same four street exits
 // directly while MAP owns the buffer, so traffic cannot erase the map.
 int onMap=mode==ATLAS;
 if(!onMap)prepareNav();
 for(int i=0;i<16;i++){
  StreetCar*c=LOCAL.cars+i;if(!c->type)continue;
  int mask=onMap?streetExits104(c->x,c->y):exitsAt(c->x,c->y),h=c->dir>>1;
  // 0xd61a..0xd7f3. A failed approach retries the roll clockwise.
  // Random exits avoid a U-turn unless there is only one way out.
  int origin=h,moved=0;
  for(int turn=0;turn<5;turn++){
   int choices=mask;
   if(choices&(choices-1))choices&=~(1<<(origin^2));
   if((advance89(&LOCAL.stream)&1)&&choices){
    h=advance89(&LOCAL.stream)&3;
    while(!(choices&(1<<h)))h=(h+1)&3;
    origin=h;
   }
   int x=c->x+stepX[h*2],y=c->y+stepY[h*2],road=mask&(1<<h);
   if((unsigned)x>=96||(unsigned)y>=96){
    x=c->x;y=c->y;road=streetTile(x,y);
   }
   if(!carRoad91(x,y,road)){
    h=(h+1)&3;
    if(h==origin)break;
    continue;
   }
   if(animalAt(x,y)>=0&&!carHidden(i))impact54(x,y);
   c->dir=h*2;c->x=x;c->y=y;moved=1;break;
  }
  if(!moved)c->type=0;
 }
 LOCAL.frame++;
}
static void paintHouse(void){
 int x=HOMESITE/12*8-X,y=HOMESITE%12*8-Y,t=LOCAL.tier;
 int id=t==0?252:t==1?272:274;
 for(int j=1;j<=3;j++)for(int i=1;i<=3;i++){
  if((unsigned)(x+i)>=30||(unsigned)(y+j)>=20)continue;
  int v=79;
  if(j>=2&&i<=2)v=id+i-1+40*(j-2);
  else if(j==1&&t>=(i==1?3:4))v=519+i;
  else if(i==3&&t>=5)v=521+j;
  view[(y+j)*32+x+i]=v;
 }
}
static void venueCells(void){
 if(!EVENT_WEEKS||EVENT_KIND==4)return;
 static const u16 parts[][4]={{3,2,9,526},{2,1,1,527},{1,3,14,528},{1,5,28,528},{3,3,16,529},{5,2,11,529}};
 for(int p=0;p<144;p++)if((townByte(p)&15)==4){
  int x=p/12*8-X,y=p%12*8-Y;
  for(int j=0;j<6;j++){
   int u=x+parts[j][0],v=y+parts[j][1];if((unsigned)u>=30||(unsigned)v>=20)continue;
   u16*q=&view[v*32+u];int old=483+parts[j][2],alt=parts[j][3];
   if(*q==old||*q==alt)*q=LOCAL.frame&4?alt:old;
  }
 }
}
