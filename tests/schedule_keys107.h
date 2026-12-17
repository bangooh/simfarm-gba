// Navigate from the week strip using physical directions.
static void focus107(int index){
 static const char *const paths[]={"D",0,"ULLLLLLLLLLL","ULLLLLLLLLL","DD","U","UR","ULD","UD","URD","UL"};
 assert(index!=1);
 for(const char *p=paths[index];*p;p++)action(*p=='U'?64:*p=='D'?128:*p=='R'?16:32);
 assert(mode==FIELD&&actions72==TOOLS101&&cmd72==index);
}
