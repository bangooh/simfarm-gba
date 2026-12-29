enum {BUY_STORE101=500};
static int delivery;
// MOVE reserves 8..262 for live animals and 300+ for vehicle orders.
static int holdingAnimal(void){return delivery>=8&&delivery<300;}
static const u8 voices[]={FX_HORSE1,FX_COW1,FX_PIG,FX_SHEEP1};
static void drawStations(int,int,int,int);
