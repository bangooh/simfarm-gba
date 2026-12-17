static int badge(int i,int col){
 Plot*p=&PLOT54(i);u16*f=p->f;
 if(f[1]!=4||JOB54(i).kind)return 0;
 const u16*c=param[G(p->crop)];
 if(col==1)return f[6]<c[5]-2*f[13]?615:f[6]>c[6]+2*f[14]?607:0;
 if(col==2)return f[15]<128?631:0;
 int list[3],n=0;
 if(f[10]>52)list[n++]=623;
 if(f[8]>52)list[n++]=603;
 if(f[9]>52)list[n++]=619;
 return n?list[(2*NOW+(L.day>=3))%n]:0;
}
static void paintFields(int ox,int oy,int y0,int rows){
 for(int i=0;i<E.fields;i++){
  Plot*p=&PLOT54(i);int x=FIELD54(i)[0]-ox,y=FIELD54(i)[1]-oy;
  if(x>=30||x<=-8||y>=20||y<=-8)continue;
  for(int dx=0;dx<8;dx++)for(int dy=0;dy<8;dy++){
   if((unsigned)(x+dx)>=30||(unsigned)(y+dy)>=(unsigned)rows)continue;
   if(BARE54(i)[dy]&(1<<dx)){view[(y0+y+dy)*32+x+dx]=36;continue;}
   Job*job=&JOB54(i);
   if(mode==MAP&&job->hand&&job->stage==4){
    int k=dx*8+dy,v=(MARKERS(i)[k>>2]>>((k&3)*2))&3;
    if(v){view[(y0+y+dy)*32+x+dx]=955+v;continue;}
   }
   int pos=dy*10+((dy&1)?8-dx:1+dx);
   if(dx>=2&&dy<2){int t=badge(i,dx>>1);if(t){view[(y0+y+dy)*32+x+dx]=t+(dx&1)+2*dy;continue;}}
   if(!p->tile&&!(job->stage==3&&job->kind==5&&pos<job->step))continue;
   int v=p->tile;
   if(job->stage==3&&pos<job->step){
    if(job->kind==5)v=36;
    if(job->kind==3&&job->paid)v=688+8*p->crop;
   }
   if(dx<2&&dy<2&&p->f[1])v=539+p->crop*4+dx+2*dy;
   view[(y0+y+dy)*32+x+dx]=v;
  }
 }
}
static void paintBeds(void){paintFields(X,Y,0,20);}
static int livestockGrade95(int j){return 3-(AN(j).health>>6);}
static int livestockValue(int j){
 const Animal*a=&AN(j);static const u8 factor[]={3,5,3,2};
 return (P(17+a->sp)+a->age*factor[a->sp])>>livestockGrade95(j);
}
// SELL lists only harvested crops. Match the visible row to its storage slot.
static int saleBin93(int row){
 int n=0;
 for(int i=0;i<E.capacity;i++)if(LOT54(i)&&!BROKEN54(i)&&n++==row)return i;
 return row<0?n:-1;
}
static void control(int k){
 if(mode==REPORT){
  if(k&3){mode=PAUSE;windowRoot=0;}
 }else if(mode==WEATHER){
  if(k&2)mode=PAUSE;
 }
}
