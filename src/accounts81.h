// Annual report only. Cash movement and loan principal remain independent.
typedef unsigned long long Amount81;
typedef struct {Amount81 earned[5],cost[11],sales,spent;} Report81;
static Report81 report81(void){
 const u32*t=EXTRA.ledger[0];
 Report81 r={
  .earned={(Amount81)t[0]+t[1],BOOK81.machines,t[2],BOOK81.gains,t[11]},
  .cost={t[5],t[7],t[8],BOOK81.losses,t[9],BOOK81.animals,t[6],t[4],BOOK81.leases,(Amount81)t[10]+EXTRA.ledger[1][10],BOOK81.misc}
 };
 for(int i=0;i<5;i++)r.sales+=r.earned[i];
 for(int i=0;i<11;i++)if(i!=7)r.spent+=r.cost[i];
 return r;
}
