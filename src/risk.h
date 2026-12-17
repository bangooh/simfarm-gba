// A single weekly growth calculation, given a field at the start of its pass.
// The DOS water test uses an RNG word & 31. Retain the entire set of outcomes.
static int risk(int crop,const u16 *f,const u8 *roll,int draw){
 const u16 *p=param[crop];
 const u8 *r=pressure[crop];
 int sum=255-f[15]+f[11];
 for(int j=0;j<3;j++)sum+=clip(f[8+j]+(roll[j]>>(r[j]?2:0)),255);
 int low=p[5]-2*f[13],high=p[6]+2*f[14];
 if(f[6]<low)sum+=(128+(draw&31)*r[4])&255;
 else if(f[6]>=high)sum+=(128+(draw&31)*r[3])&255;
 int add=((sum/6)*(2*divide(65535,p[0])))>>8;
 return clip(f[12]+(u16)add,65535);
}
