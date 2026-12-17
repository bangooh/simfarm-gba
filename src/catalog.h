 static const u8 crops[]={22,23,2,12,0,8,16,20,11,4,9,21,15,3,5,6,7,13,14,19,17,18,10,1};
// DOS BUY toolbar order, top to bottom. Water facilities follow the barns.
enum { BUY_MACHINERY, BUY_CROPS, BUY_ANIMALS, BUY_STRUCTURES, BUY_SUPPLIES };
static int buyIndex(void){
 static const u8 start[]={0,25,17,8,21};
 return start[buyTab]+buyChoice;
}
static const u8 pics[]={34,35,36,37,38,39,40,41,42,42,43,43,44,44,51,45,50,30,32,28,26,52,53,54,55};
static void catalogView(void){
 int i=buyIndex();art=i>=25?crops[G(buyChoice)]:pics[i];
 clear(0,20);
 for(int x=0;x<30;x++)view[x]=540+x;
 for(int j=0;j<540;j++)view[(1+j/30)*32+j%30]=j;
 for(int j=0;j<60;j++)view[(2+j/12)*32+6+j%12]=680+j;
 int right=27;for(u32 cash=F.cash;cash>=10;cash/=10)right--;money(right,0,F.cash);for(int j=right;j<29;j++)view[j]=800+view[j]-881;
 for(int k=0;k<12;k++)view[(3+k/4)*32+22+k%4]=756+k;
 for(int j=0;j<16;j++)view[(1+buyRows[buyTab]+j/4)*32+1+j%4]=740+j;
 for(int y=9;y<=16;y++)for(int x=6;x<18;x++)view[y*32+x]=600;
 text(6,9,item(i));
 const char*s=i>=25?notes[G(buyChoice)][0]:about[i][0];
 int x=6,y=10,line=0;
 do{
 while(*s&&y<=16){
  if(*s==' '){s++;continue;}
  int n=0;while(s[n]&&s[n]!=' ')n++;
  if(x>6&&x+n>18){x=6;y++;if(y>16)break;}
  for(int j=0;j<n&&x<18;j++)view[y*32+x++]=848+(unsigned char)s[j];
  s+=n;x++;
 }
 if(++line>=(i>=25?3:8))break;
 s=i>=25?notes[G(buyChoice)][line]:about[i][line];if(!*s)break;
 }while(y<=16);

 dollars79(28,12,P(i));int stockQty=Q(i);
 if(buyTab==BUY_ANIMALS){stockQty=0;for(int j=0;j<H.size;j++)if(AN(j).sp==buyChoice)stockQty++;}
 rightNumber79(28,16,stockQty);
 for(int j=32;j<19*32;j++)if(view[j]>=880&&view[j]<944)view[j]-=280;
 if(alert)text(0,19,msg[alert]);
 else for(int x=0;x<30;x++)view[19*32+x]=570+x;

}
static void catalogKey(int k,int h,int d){
 static const int sizes[]={8,16,4,9,4};
 if(d||h)sound=FX_CLICK;
 if(d){buyTab=wrap(buyTab+d,5);buyChoice=buyTab==BUY_ANIMALS;}
 buyChoice=wrap(buyChoice+h,sizes[buyTab]);
 if(k&2){mode=PAUSE;windowRoot=0;return;}
 if(!(k&1))return;
 if(buyTab==BUY_STRUCTURES){
  int id=buyIndex();
  target=armed=windowRoot=0;mode=MAP;
  if(id>=14)engineering=id;
  else{repeatBuy72=1;project=id-7;blueprint=1;}
  return;
 }
 if(buyTab==BUY_ANIMALS){repeatBuy72=1;delivery=1+buyChoice;mode=MAP;return;}
 if(buyIndex()==7){buyPlane101();return;}
 part=buyTab==BUY_CROPS?0:buyTab==BUY_MACHINERY?1:2;row=buyChoice;
 if(F.cash<P(product())){alert=6;return;}
 if(!E.stores&&product()>=7){alert=5;return;}
 delivery=BUY_STORE101;target=held54=0;mode=MAP;
}
