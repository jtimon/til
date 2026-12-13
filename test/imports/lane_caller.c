#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#ifdef COUNT32
typedef uint32_t Count;
#else
typedef uint64_t Count;
#endif
typedef struct{float v[4];}F4;typedef struct{uint8_t v[4];}M4;extern float read_float(F4,Count,int64_t*),bang_float(F4,Count);extern uint8_t read_mask(M4,Count,int64_t*),bang_mask(M4,Count);extern F4 write_float(F4,Count,float),bang_set_float(F4,Count);extern M4 write_mask(M4,Count,uint8_t),bang_set_mask(M4,Count);extern Count repeated(F4);
int main(int argc,char **argv){const uint32_t bits[]={0x7f800001,0xffc12345,0x80000000,1};F4 a;memcpy(&a,bits,16);M4 m={{1,0,1,0}};if(argc>1){switch(atoi(argv[1])){case 0:bang_float(a,4);break;case 1:bang_mask(m,4);break;case 2:bang_set_float(a,4);break;default:bang_set_mask(m,4);}return 99;}assert(repeated(a)==4);
const Count indices[]={0,1,2,3,4,7,(Count)-1};for(unsigned q=0;q<7;q++){Count i=indices[q];int64_t error=0;float f=read_float(a,i,&error);assert(error==(i>=4));if(i<4){uint32_t got;memcpy(&got,&f,4);assert(got==bits[i]);}F4 out=write_float(a,i,a.v[1]);uint32_t got[4],seventeen;float value=17;memcpy(&seventeen,&value,4);memcpy(got,&out,16);for(unsigned k=0;k<4;k++)assert(got[k]==(i==k?bits[1]:(k==0?seventeen:bits[k])));
for(unsigned pattern=0;pattern<16;pattern++){for(unsigned k=0;k<4;k++)m.v[k]=(pattern>>k)&1;error=0;uint8_t b=read_mask(m,i,&error);assert(error==(i>=4));if(i<4)assert(b==m.v[i]);for(unsigned x=0;x<2;x++){M4 n=write_mask(m,i,x);for(unsigned k=0;k<4;k++)assert(n.v[k]==(i==k?x:(k==0?1:m.v[k])));}}}return 0;}
