#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#ifdef COUNT32
typedef uint32_t Count;
#else
typedef uint64_t Count;
#endif
typedef struct{float v[4];}F4;typedef struct{float *data;}Buffer;extern float divide(float,float),fused(float,float,float),separate(float,float,float),ordered_fma(Buffer*,int64_t*),ordered_div(Buffer*,int64_t*);extern F4 divide4(F4,F4),fused4(F4,F4,F4),separate4(F4,F4,F4);
static void same(float a,float b){if(isnan(b))assert(isnan(a));else assert(memcmp(&a,&b,4)==0);}
int main(void){const float v[]={0.0f,-0.0f,1,-1,INFINITY,-INFINITY,NAN,0x1p-149f,0x1p-126f,0x1.fffffep127f,4097,-16785408};
for(unsigned i=0;i<12;i++)for(unsigned j=0;j<12;j++){same(divide(v[i],v[j]),v[i]/v[j]);F4 a,b;for(unsigned n=0;n<4;n++){a.v[n]=v[(i+n)%12];b.v[n]=v[(j+n*2)%12];}F4 q=divide4(a,b);for(unsigned n=0;n<4;n++)same(q.v[n],a.v[n]/b.v[n]);for(unsigned k=0;k<12;k++){same(fused(v[i],v[j],v[k]),fmaf(v[i],v[j],v[k]));float product=v[i]*v[j];same(separate(v[i],v[j],v[k]),product+v[k]);F4 c;for(unsigned n=0;n<4;n++)c.v[n]=v[(k+n)%12];F4 f=fused4(a,b,c),s=separate4(a,b,c);for(unsigned n=0;n<4;n++){same(f.v[n],fmaf(a.v[n],b.v[n],c.v[n]));float p=a.v[n]*b.v[n];same(s.v[n],p+c.v[n]);}}}
same(fused(4097,4097,-16785408),1);same(separate(4097,4097,-16785408),0);float trace=0;Buffer b={&trace};int64_t error=0;same(ordered_fma(&b,&error),1);assert(error==0 && trace==123);trace=0;same(ordered_div(&b,&error),3);assert(error==0 && trace==12);
return 0;}
