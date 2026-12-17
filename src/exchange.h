static void block72(int,int,int,int,int);
static int marketPage,candidate;
static const char* slotLock(int s){
 for(int i=0;i<E.fields;i++){
  for(int k=0;k<15;k++)if(LATER(i)[k]&&!(LATER(i)[k]&CUT72)&&(LATER(i)[k]&15)==s)return "SCHEDULED";
  if(PLOT54(i).crop==s)return DEAL54(i)?"CONTRACT":"FIELD IN USE";
  if(PLOT54(i).rotation==s||(PLAN54(i)&&!(PLAN54(i)&CUT72)&&(PLAN54(i)&15)==s))return "SCHEDULED";
 }
 if(Q(25+s)>0)return "SEED IN STOCK";
 for(int k=0;k<E.capacity;k++)if(LOT54(k)==s+1)return "IN STORAGE";
 return 0;
}
static int listed(int c){for(int i=0;i<16;i++)if(G(i)==c)return 1;return 0;}
static int swapCrop(int s,int c){
 if((unsigned)s>=16||(unsigned)c>=24||listed(c)||slotLock(s))return 0;
 int p=biology[c][0];
 // DOS 466D0 and 46712 update this week only. Seed cost uses CRP+5414
 // until the next market tick recomputes it from the trading price.
 G(s)=c;L.market[s]=LOCAL.history[s][29]=p;L.seed[s]=cropSeed90[c];
 return 1;
}
// The DOS MARKET VALUE window combines a 30-week chart and a 4x4 crop selector.
static int marketDirty98;
static u16 marketPrice98(int s){
 return (u16)(param[G(s)][8]*(L.market[s]/10));
}
// OVL26 measures the price in eighths of its base. Map a four-pixel
// vertical interval to three pixels so the entire chart fits the GBA.
static int marketTop98(int price,int base){
 int step=base>>3;if(!step)step=1;
 // The overlay compares the 16-bit absolute screen row before clipping.
 u16 top=(u16)(287-4*(16+(price-base)/step));
 if(top<148)top=150;
 if(top>286)top=284;
 return (top-148)*3/4;
}
// Snap the top of each bar to the first interior pixel of a 3x2 cell.
static int marketCell101(int price,int base){
 return 1+3*(marketTop98(price,base)/3);
}
static void exchangeView(void){
 head("MARKET VALUE");
 ring78(136+24*(row%4),16+24*(row/4),24,24);
 number(14,17,contracts(row));
 number(21,17,marketPrice98(row));
 text(1,19,UD LR ":CROP           B:CLOSE");
 marketDirty98=1;
}
