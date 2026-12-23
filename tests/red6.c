// Standalone host test. No cartridge files are opened.
#define main original_save93_tests
#include "save93.c"
#undef main

static void cutEveryByte(void){
 empty93();
 strcpy(label90[0],"TEST");
 F.cash=11500;
 assert(store84(0));
 int old=entries84[0].page;
 F.cash+=333;
 strcpy(label90[0],"TEST2");
 assert(store84(0));
 int next=entries84[0].page;
 assert(next==(old^2));
 u8 *dest=flash84+next*PAGE84;
 assert(redHasPadding(read32(dest+4))&&dest[4095]==RED_DONE);
 memcpy(buf93,dest,RED_SECTOR);
 memset(dest,255,RED_SECTOR);
 for(int n=0;n<RED_SECTOR;n++){
  RedView v;assert(redScan(&v)&&v.mask==(1u<<old));
  dest[n]=buf93[n];
 }
 boot93();assert(recall84(0)&&F.cash==11833);
 readName90(0);assert(!strcmp("TEST2",label90[0]));
 puts("4096 interrupted prefixes of one named, single-sector save: only the previous generation was visible. Full record reloaded with new name.");
}

static void cycles(void){
 empty93();
 u32 cash[3]={0},serial[3]={0},farm[3]={0};
 for(int n=0;n<96;n++){
  int id=n%3;
  N=farm[id]=n%8;
  F.cash=cash[id]=250000+n;
  label90[id][0]='A'+id;label90[id][1]=0;
  assert(store84(id)&&state.seq==(u32)n+1);serial[id]=state.seq;
  boot93();
  for(int k=0;k<3;k++)if(serial[k]){
   assert(recall84(k)&&N==farm[k]&&F.cash==cash[k]&&state.seq==serial[k]);
   readName90(k);assert(label90[k][0]=='A'+k&&!label90[k][1]);
  }
 }
 puts("96 save / simulated restart cycles, 285 loads across 3 slots and 8 scenarios, names, cash and serials OK.");
}
static void boundaries(void){
 // These synthetic envelopes test the transport, not the game decoder.
 const int sizes[]={4079,4080,4095,4096,4097,8191,8192,8193,26578,32752};
 empty93();
 for(int page=0;page<4;page++)for(unsigned j=0;j<sizeof sizes/sizeof *sizes;j++){
  int n=sizes[j];
  for(int i=0;i<n;i++)packedBank[i]=next93();
  write32(packedBank,SLOT102);write32(packedBank+4,n);
  write32(packedBank+16,1);write32(packedBank+20,1);
  rehash93(packedBank);strcpy(label90[1],"BOUNDARY");
  int len=appendName84(1,n);assert(len==n+LABEL90);
  memcpy(buf93,packedBank,len);memcpy(old93,flash84,sizeof old93);
  assert(program84(page,len));
  assert(!memcmp(buf93,flash84+page*PAGE84,len));
  RedView v;assert(redScan(&v)&&(v.mask&(1u<<page)));
  assert(redStage(page,v.h[page],BANK_BYTES-n));
  assert(!redStage(page,v.h[page],BANK_BYTES-n+1)&&redError==916);
  for(int p=0;p<4;p++)if(p!=page)assert(!memcmp(old93+p*PAGE84,flash84+p*PAGE84,PAGE84));
 }
 puts("40 synthetic envelope writes at sector/label boundaries up to 32768 bytes. All pages, peer bytes and staging bounds OK.");
}
int main(void){
 cutEveryByte();
 cycles();
 boundaries();
 return 0;
}
