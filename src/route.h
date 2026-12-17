// DOS movement only scores the next three candidate cells. The street
// traffic simulation retains a separate road-exit cache in nav.h.
#ifdef HOSTCHECK
static int distance1(int x,int y){return (x<0?-x:x)+(y<0?-y:y);}
#endif
static int depotFor(int x,int y){
 for(int i=0;i<E.stores;i++){
  int k=D(i)[0]-63;
  if(!LOST(i)&&(unsigned)k<7&&inside(x,y,D(i)[1],D(i)[2],widths[k],heights[k]))return i;
 }
 return -1;
}
#include "nav.h"
// Parked machines cannot be targeted by a new order. A moving machine
// uses the terrain beneath the sprites, independently of this check.
static int reserve88(int x,int y,int probe){
 if((unsigned)x>=96||(unsigned)y>=96||probe!=x*96+y)return 0;
 return depotFor(x,y)<0&&cropAt(x,y)<0;
}
static int workers91(int slot,int probe){
 if(slot!=PATH_CAP-1&&EXTRA.courier.ref&&reserve88(EXTRA.courier.x,EXTRA.courier.y,probe))return 1;
 for(int i=0;i<E.fields;i++){
  const Job*j=&JOB54(i);int lead=67+2*i;
  if(!j->kind)continue;
  // The tractor must reach its own tool to hook it, and the two then
  // travel together. They still block all other jobs and the courier.
  if(slot!=lead){
   if(j->lead.ref&&reserve88(j->lead.x,j->lead.y,probe))return 1;
   if(j->tool.ref&&reserve88(j->tool.x,j->tool.y,probe))return 1;
  }
  if(slot!=lead+1&&j->truck.ref&&reserve88(j->truck.x,j->truck.y,probe))return 1;
 }
 return 0;
}
// DOS 0xFBA2..0xFD3B. Prefer the larger displacement, vertical on
// ties. Side order is absolute (west then east, or north then south).
static int axis91(int dx,int dy){
 return (dx<0?-dx:dx)>(dy<0?-dy:dy)?(dx>0?2:6):(dy>0?4:0);
}
static int side91(int d){return d&2?0:6;}
static int direction91(int d,int j){
 return j?(side91(d)^(j==2?4:0)):d;
}
// DOS 0xFEFA..0xFFDD uses the underlying terrain, not the sprite
// occupancy map. The nearby-goal test precedes terrain and history.
// Return the least-cost of the three headings, or -1 for the 0xFCCB tow.
static int terrain92(int x,int y,int gx,int gy,const u8*hist){
 if((unsigned)x>=96||(unsigned)y>=96)return 20000;
 if(dist2(gx-x,gy-y)<=4)return 0;
 int tile=workTile(x,y),cost;
 if((unsigned)(tile-15)<=16)cost=85;
 else if((unsigned)(tile-150)<=22||(unsigned)(tile-188)<=4)cost=0;
 else return 20000;
 if(hist)for(int j=0;j<6;j+=2)if(hist[j]==x&&hist[j+1]==y)return cost+200;
 return cost;
}
static int steer92(int x,int y,int gx,int gy,const u8*hist){
 int first=axis91(gx-x,gy-y),score=1883,choice=-1;
 for(int k=0;k<3;k++){
  int d=direction91(first,k);
  int cost=terrain92(x+stepX[d],y+stepY[d],gx,gy,hist)+(k?5:0);
  if(cost<score){choice=d;score=cost;if(!cost)break;}
 }
 return choice;
}
