#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#ifdef COUNT32
typedef uint32_t Count;
#else
typedef uint64_t Count;
#endif
typedef struct {float *data;} Buffer;typedef struct {float x,y,z,w;} F4;typedef struct {const float *data;Count len;} FloatSlice;
extern float read_bang(const Buffer*,Count),read_or(const Buffer*,Count,float),recover_forward(const Buffer*,Count),rethrow_read(const Buffer*,Count,int64_t*);
extern Count count_failures(const Buffer*,Count),recover_add(const Buffer*,const Buffer*,Buffer*),recover_add_full(const Buffer*,const Buffer*,Buffer*);extern float nested_bang(const Buffer*,Count,Buffer*);
extern float recover_lane(const FloatSlice*,Count);extern F4 load_bang(const FloatSlice*,Count);
int main(int argc,char **argv){float values[4]={1,2,3,4},output[6]={-99,-99,-99,-99,-99,-99};Buffer a={values},out={output+1},short_b={values};FloatSlice whole={values,4};(void)whole;
if(argc>1){if(atoi(argv[1])==0)read_bang(&a,4);else load_bang(&whole,1);return 99;}
assert(read_or(&a,1,99)==2 && read_or(&a,4,99)==99);
assert(recover_lane(&whole,0)==3 && recover_lane(&whole,1)==7);
assert(count_failures(&a,7)==3 && count_failures(&a,4)==0);assert(recover_add(&a,&short_b,&out)==2);assert(output[0]==-99 && output[1]==2 && output[2]==4 && output[3]==-99 && output[5]==-99);
assert(recover_add_full(&a,&a,&out)==4 && output[4]==8);assert(recover_forward(&a,4)==17 && recover_forward(&a,0)==1);int64_t error=0;rethrow_read(&a,4,&error);assert(error==1);
assert(nested_bang(&a,4,&out)==23 && output[1]==2);assert(nested_bang(&a,0,&out)==0 && output[1]==1);assert(read_bang(&a,2)==3);
F4 v=load_bang(&whole,0);assert(v.x==1 && v.w==4);
return 0;}
