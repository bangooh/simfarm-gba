static int moodSong(void){
 unsigned flags=0;
 for(int i=0;i<E.fields;i++){
  Plot*b=&PLOT54(i);if(b->f[1]!=4)continue;
  const u16*p=param[G(b->crop)];
  flags|=(b->f[6]<p[5]-2*b->f[13])|((b->f[6]>p[6]+2*b->f[14])<<1)|(b->f[15]<128?128:0)|(b->f[11]>128?64:0);
  for(int j=0;j<3;j++)if(b->f[8+j]>52)flags|=4<<j;
 }
 int n=0;while(flags){n+=flags&1;flags>>=1;}
 return n>3&&F.cash<5000?3:n<2&&F.cash>500000?4:2;
}
