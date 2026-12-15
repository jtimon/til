#include <assert.h>
#include <stdint.h>
typedef struct{char*data;uint64_t count,cap;}Text;extern void empty_once(void),healthy(int64_t,const Text*),emit(const Text*),ordered(const Text*);extern int64_t fatal_value(int64_t);
int main(void){char bytes[3]={'A',0,'B'};Text s={bytes,3,UINT64_MAX-1};for(int i=0;i<32;i++){empty_once();healthy(0,&s);emit(&s);ordered(&s);assert(fatal_value(0)==9);}return 0;}
