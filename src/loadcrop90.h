// DOS files retain their stable slot IDs. The left grid selects a slot.
// confirmCrop90 means that slot is fixed while browsing all 24 DOS files.
static int fileCrop90,confirmCrop90;
static void openCrop90(void){
 row=candidate=0;fileCrop90=1;confirmCrop90=0;
 windowRoot=0;mode=MARKET;marketPage=2;
}
static void cropKey90(int k,int h,int d){
 if(k&2){
  if(confirmCrop90)confirmCrop90=0;
  else{fileCrop90=marketPage=0;mode=PAUSE;}
  return;
 }
 if(!confirmCrop90){
  if(k&1){
   if(slotLock(row))sound=FX_UHOH;else confirmCrop90=1;
  }else row=wrap(row/4+d,4)*4+wrap(row%4+h,4);
  return;
 }
 if(k&1){
  // Recheck locks at commit. Only the second A can change the farm.
  confirmCrop90=0;
  if(!swapCrop(row,candidate)){sound=FX_UHOH;return;}
  sound=FX_COMPBEEP;fileCrop90=marketPage=0;mode=PAUSE;return;
 }
 if(d)candidate=wrap(candidate+d,24);
}
static void cropView90(void){
 head("LOAD CROP");pair(13,0,"NO ",row+1);
 text(2,2,"REPLACE");text(16,2,"WITH");
 text(2,4,cropName[G(row)]);text(16,4,cropFiles90[candidate]);
 for(int i=0;i<16;i++){
  int x=3+(i%4)*3,y=6+2*(i/4);
  block72(x,y,2,2,680+i*4);if(!confirmCrop90&&i==row)ring78(x*8,y*8,16,16);
 }
 int first=candidate<8?0:candidate-7;
 for(int j=0;j<8;j++){
  int i=first+j;
  if(confirmCrop90&&i==candidate)line78(15,6+j,29);
  text(16,6+j,cropName[i]);
 }
 const char *reason=slotLock(row);
 if(reason)text(2,15,reason);
 text(0,19,confirmCrop90?UD ":FILE     B:BACK A:REPLACE":UD LR ":SLOT   B:BACK A:SELECT");
}
