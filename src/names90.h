// Optional cartridge label. This lives after the checksummed record. A torn or
// unrecognised name cannot invalidate a farm. Bind labels to packet and sequence.
enum { TAG90=0x314d4653 };
static char label90[3][9],draft90[9];
static int editing90,cursor90;
static const char chars90[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
static int alphabet90(unsigned c){
 for(unsigned i=0;i<sizeof(chars90)-1;i++)if((unsigned)chars90[i]==c)return (int)i;
 return -1;
}
static u32 checkName90(const volatile u8*p,u32 n){
 return streamHash(p+n,12)^read32(p+8)^read32(p+12);
}
static int appendName84(int id,int n){
 if((unsigned)id>=3||n<=HDR84||n>PAGE84)return 0;
 if(!label90[id][0])return n;
 if(n>PAGE84-LABEL90)return 0;
 u8*p=packedBank;
 write32(p+n,TAG90);
 for(int i=0;i<8;i++)p[n+4+i]=label90[id][i];
 write32(p+n+12,checkName90(p,n));
 return n+LABEL90;
}
static void readName90(int id){
 int pg=entries84[id].page;char*s=label90[id];
 for(int i=0;i<9;i++)s[i]=0;
 if((unsigned)pg>=4)return;
 u8 h[HDR84],tag[LABEL90];
 const volatile u8*p=page84(pg);
 redCopy(p,h,sizeof h);
 u32 n=read32(h+4);
 if(read32(h)==SLOT102&&read32(h+16)==(u32)id&&read32(h+12)==entries84[id].seq&&
    n>BODY93&&n<=PAGE84-LABEL90){
  redCopy(p+n,tag,sizeof tag);
  if(read32(tag)==TAG90&&read32(tag+12)==(streamHash(tag,12)^read32(h+8)^read32(h+12))){
   for(int i=0;i<8;i++){
    int c=tag[4+i];if(!c)break;
    if(alphabet90(c)<0){s[0]=0;break;}s[i]=(char)c;
   }
  }
 }
 restore84();
}
static void nameKey90(int k,int d,int h){
 char*s=label90[pick84];
 if(!editing90){
  for(int i=0;i<8;i++)draft90[i]=s[i]?s[i]:' ';
  editing90=1;cursor90=0;return;
 }
 if(k&2){editing90=0;return;}
 if(k&1){
  int first=0,last=8;
  while(first<8&&draft90[first]==' ')first++;
  while(last>first&&draft90[last-1]==' ')last--;
  for(int i=0;i<8;i++)s[i]=i<last-first?draft90[first+i]:0;
  editing90=0;error84=0;return;
 }
 if(k&4)for(int i=0;i<8;i++)draft90[i]=' ';
 int a=alphabet90(draft90[cursor90]),n=sizeof(chars90)-1;
 if(k&768)d=(k&256)?-5:5;
 if(d)draft90[cursor90]=chars90[(a+n-d)%n];
 if(h&&!(k&768))cursor90=(cursor90+h+8)%8;
}
