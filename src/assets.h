// Pick the category first. In the item list, A is the DOS SELL button.
static int assetList,saleFocus97; // 0 targets the type column, 1 the item list.
static void switchSale93(int delta){
 // DOS SELL buttons in display order: stored crops, machinery, livestock.
 int tab=wrap((sellHerd?2:assetList)+delta,3);
 assetList=tab==1;sellHerd=tab==2;cursor=saleFocus97=0;
}
// Pass -1 to count visible rows using the same inventory filters.
static int listEntry(int row0){
 int n=0;
 for(int j=fleetOffset[N];j<fleetOffset[N+1];j++)if(!retired(j)&&n++==row0)return j+1;
 for(int j=0;j<E.stores*12;j++)if(purchasedMachine87(j)&&n++==row0)return j+213;
 for(int j=0;j<yardCount102;j++)if(yard102[j].item&&n++==row0)return YARD_ID102+j;
 if(JOBS.hangar&&n++==row0)return 598;if(EXTRA.parked&&n++==row0)return 599;
 for(int j=0;j<planeCount102;j++)if(n++==row0)return PLANE_ID102+j;
 return row0<0?n:0;
}
static int refreshSale97(void){
 int count=sellHerd?H.size:assetList?listEntry(-1):saleBin93(-1);
 if(cursor>=count)cursor=0;
 if(!count)saleFocus97=0;
 return count;
}
static int assetType(int id){
 if(isYard102(id))return yard102[id-YARD_ID102].item-1;
 if(id>=598)return 7;
 if(id<=212){int t=fleetData[id-1][0];return t==7?6:t;}
 int j=id-213;return BIN(j/12)[j%12]-1;
}
static int planeIndex102(int id){return id>=PLANE_ID102?id-PLANE_ID102+2:id-598;}
static int assetGrade95(int id){
 if(isYard102(id))return machineGrade95(yard102[id-YARD_ID102].wear);
 if(id>=598)return machineGrade95(getPlane102(planeIndex102(id)).damage);
 return machineGrade95(id<=212?state.wear[id-1]:WEAR(id-213));
}
static int quoteAsset(int id){
 if(id>=598&&!isYard102(id))return saleValue(7,getPlane102(planeIndex102(id)).damage);
 return machinePrice(id);
}
static void sellAsset97(int id,int price0){
 if(id>=598&&!isYard102(id)){
  removePlane102(planeIndex102(id));machineSale81(price0);
 }else sellMachine(id,0);
 sound=FX_CLICK;
}
static void saleKey97(int k,int d){
 int count=refreshSale97();
 if(k&2){
  if(saleFocus97)saleFocus97=0;
  else{mode=PAUSE;windowRoot=0;}
  return;
 }
 if(!saleFocus97){
  if(d||(k&768)){switchSale93(d?d:k&256?1:-1);sound=FX_CLICK;}
  else if((k&17)&&count)saleFocus97=1;
  return;
 }
 if(k&32){saleFocus97=0;return;}
 if(d){cursor=wrap(cursor+d,count);sound=FX_CLICK;return;}
 if(!(k&1))return;
 int id=assetList?listEntry(cursor):0;
 int value=assetList?quoteAsset(id):0;
 if(value<0){sound=FX_UHOH;return;}
 if(assetList)sellAsset97(id,value);
 else if(sellHerd){
  int amount=livestockValue(cursor);
  EXTRA.ledger[0][11]+=amount;credit(amount);
  AN(cursor)=AN(H.size-1);H.size--;sound=FX_CLICK;
 }else{
  int bin=saleBin93(cursor),amount=lotPrice(bin);
  EXTRA.ledger[0][1]+=amount;credit(amount);LOT54(bin)=0;QUALITY54(bin)=0;
 }
 if(cursor==count-1&&cursor)cursor--;
 refreshSale97();
}
static void saleName101(const char*name){
 int end=0;while(name[end])end++;
 if(end<=10)text(6,4,name);
 else{int y=3,x=6;for(int t=0;t<end;t++){
  if(name[t]==' '&&y==3){y++;x=6;continue;}
  if(x==16){x=6;y++;}view[32*y+x++]=848+name[t];
 }}
}
