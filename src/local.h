static int homeTier(u32 cash,int last){
 return cash<60000?0:cash<200000?1:cash<400000?2:cash<550000?3:cash<750000?4:cash<999999?5:last;
}
static unsigned localRoll(Local*l){
 int x=l->stream;l->stream=(x>>1)^((x&1)?0x3500:0);return l->stream;
}
static void initLocal(Save*s,int n){
 Local*l=&s->local[n];Live*a=&s->sim[n];
 for(unsigned i=0;i<sizeof(Local);i++)((u8*)l)[i]=0;
 l->stream=a->rng?a->rng:1234;l->tier=homeTier(s->f[n].cash,0);
 // DOS preset farms initialize the current price only (EXE 0x466d0).
 // Preserve the cleared 29 older samples until each week advances.
 for(int i=0;i<16;i++){
  int c=l->active[i]=slots[n][i];
  a->market[i]=l->history[i][29]=biology[c][0];
  a->seed[i]=cropSeed90[c];
 }
 // Only the records marked active in SCEN*.SSM are present at load.
 for(int i=0;i<16;i++){
  const u8*r=townCars[n][i];
  if(r[3])l->cars[i]=(StreetCar){r[0],r[1],r[2],r[3]};
 }
}
static __attribute__((noinline)) int validLocal(const Save*s){
 for(int n=0;n<8;n++){
  const Local*l=s->local+n;unsigned mask=0;
  if(l->tier>5)return 0;
  for(int i=0;i<16;i++){
   int c=l->active[i];if(c>=24||(mask&(1u<<c)))return 0;mask|=1u<<c;
   const StreetCar*t=l->cars+i;if(t->x>95||t->y>95||t->dir>6||(t->dir&1)||t->type>4)return 0;
  }
 }
 return 1;
}
