// DOS 1c1aa, 1c24e, 1c4aa. Keep the word truncation between products.
typedef struct {int maturity,loss,sale;} Assessment;
static Assessment assess(int weeks,int netAge,int stress,int yield,int rate){
 unsigned a=(u16)netAge;
 int maturity=a>=(unsigned)weeks?65535:divide(a<<16,weeks);
 if(maturity<8192)maturity=0;
 int loss=clip(65535-maturity+stress,65535);
 u32 gross=(u16)(yield*(rate/10));
 Assessment v={maturity,loss,loss>51000?0:(int)((gross*(65535-loss))>>16)};
 return v;
}
