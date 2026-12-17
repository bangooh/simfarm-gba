// SFZ1. Little-endian size, unpacked size, FNV of compressed payload. Byte 0 is committed last.
enum {BANK_BYTES=65536,HEADER_BYTES=16};
static unsigned terrainKey,hydroKey;
// No encoder output is live when decoding, resetting or drawing the atlas.
// The selected bank has been programmed completely before read-back.
typedef struct {u16 from,goal;u8 farm,n,path[96];} Leg;
enum { PATH_CAP=68+2*FIELD_CAP };
static int routesDirty;
_Alignas(4) static union { struct {u16 chain0[9216],bucket0[191];u8 back0[9216],roads[9216];Leg routes[PATH_CAP];} search; u8 encoded[BANK_BYTES]; } transfer;
#define packedBank (transfer.encoded)
_Static_assert(sizeof(transfer)==BANK_BYTES,"workspace size");
static void write32(u8*p,u32 v){for(int j=0;j<4;j++){p[j]=(u8)v;v>>=8;}}
static u32 read32(const volatile u8*p){u32 n=0;for(int j=3;j>=0;j--)n=(n<<8)|p[j];return n;}
static SAVEFAST91 u32 streamHash(const volatile u8*p,u32 n){
 u32 h=2166136261u;for(u32 i=0;i<n;i++)h=(h^p[i])*16777619u;return h;
}
static SAVEFAST91 int packRecord(const u8*src,u32 len){
 routesDirty=1;u8*out=packedBank;u32 pos=HEADER_BYTES,i=0;
 while(i<len){
  u32 start=i++;
  int zero=!src[start]&&i<len&&!src[i];
  if(zero){
   u32 end=len-start>128?start+128:len;
   while(i<end&&((__UINTPTR_TYPE__)(src+i)&3)&&!src[i])i++;
   if(!((__UINTPTR_TYPE__)(src+i)&3)){
    while(i+4<=end&&!*(const Word91*)(src+i))i+=4;
   }
   while(i<end&&!src[i])i++;
  }
  else while(i<len&&i-start<128&&(src[i]||i+1==len||src[i+1]))i++;
  u32 n=i-start;
  if(pos+1+(zero?0:n)>BANK_BYTES)return 0;
  out[pos++]=(zero?128:0)|(n-1);
  if(!zero)for(u32 j=start;j<i;j++)out[pos++]=src[j];
 }
 if(pos>=len)return 0;
 write32(out,0x315a4653);write32(out+4,pos);write32(out+8,len);
 write32(out+12,streamHash(out+16,pos-16));return pos;
}
static SAVEFAST91 int unpackRecord(u8*dst,u32 limit,const volatile u8*src){
 routesDirty=1;if(read32(src)!=0x315a4653)return 0;
 u32 end=read32(src+4),len=read32(src+8),pos=16,j=0;
 if(end<=16||end>BANK_BYTES||!len||len>limit||streamHash(src+16,end-16)!=read32(src+12))return 0;
 while(pos<end){
  int token=src[pos++];u32 run=(token&127)+1;
  if(run>len-j||(!(token&128)&&run>end-pos))return 0;
  if(token&128){
   while(run&&((__UINTPTR_TYPE__)(dst+j)&3)){dst[j++]=0;run--;}
   while(run>=4){*(Word91*)(dst+j)=0;j+=4;run-=4;}
   while(run--)dst[j++]=0;
  }
  else while(run--)dst[j++]=src[pos++];
 }
 return j==len?(int)len:0;
}
static int newerSeq(u32 a,u32 b){return a!=b&&a-b<0x80000000u;}
