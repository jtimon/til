#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
typedef struct { float lane0,lane1,lane2,lane3; } F4;
extern F4 add4(F4,F4); extern F4 twice(F4,F4); extern F4 four(F4,F4,F4,F4); extern float scalar_add(float,float); extern float constant(void);
extern F4 make4(float,float,float,float), splat4(float), zero4(void), literal4(void), reverse4(F4), mul4(F4,F4), madd4(F4,F4,F4);
extern float reduce4(F4), dot4(F4,F4), scalar_madd(float,float,float);
static void equal(float a,float b) { if (isnan(a)) assert(isnan(b)); else assert(memcmp(&a,&b,4)==0); }
int main(void) { const float v[]={0.0f,-0.0f,1.0f,-2.5f,0x1p-149f,0x1p-126f,0x1p24f,INFINITY,-INFINITY,NAN};
equal(constant(),0.1f);
for(unsigned i=0;i<10;i++) {
for(unsigned j=0;j<10;j++) {
F4 a={v[i],v[(i+1)%10],v[(i+2)%10],v[(i+3)%10]}, b={v[j],v[(j+2)%10],v[(j+4)%10],v[(j+6)%10]};
F4 r=add4(a,b), s=twice(a,b), t=four(a,b,b,a); float aa[4],bb[4],rr[4],ss[4],tt[4]; memcpy(aa,&a,16); memcpy(bb,&b,16); memcpy(rr,&r,16); memcpy(ss,&s,16); memcpy(tt,&t,16);
F4 m=mul4(a,b), ma=madd4(a,b,a); float mm[4],maa[4]; memcpy(mm,&m,16); memcpy(maa,&ma,16);
for(unsigned k=0;k<4;k++){float once=aa[k]+bb[k], product=aa[k]*bb[k]; equal(rr[k],once); equal(ss[k],once+bb[k]); equal(tt[k],once+(bb[k]+aa[k])); equal(mm[k],product); equal(maa[k],product+aa[k]);}
equal(scalar_add(v[i],v[j]),v[i]+v[j]);
equal(reduce4(a),(aa[0]+aa[2])+(aa[1]+aa[3])); equal(dot4(a,b),(mm[0]+mm[2])+(mm[1]+mm[3]));
}
}
F4 cancel={1e20f,1,-1e20f,3}, ones=splat4(1); equal(reduce4(cancel),4); equal(dot4(cancel,ones),4); equal(reduce4(splat4(-0.0f)),-0.0f);
equal(scalar_madd(4097,4097,-16785408),0); F4 unfused=madd4(splat4(4097),splat4(4097),splat4(-16785408)); equal(unfused.lane0,0);
const uint32_t raw[4]={0x7f800001u,0xffc12345u,0x80000000u,1u}; F4 rawv; memcpy(&rawv,raw,16); F4 copy=make4(rawv.lane0,rawv.lane1,rawv.lane2,rawv.lane3), rev=reverse4(rawv), spl=splat4(rawv.lane0); uint32_t revbits[4],splbits[4]; memcpy(revbits,&rev,16); memcpy(splbits,&spl,16); assert(memcmp(&copy,raw,16)==0);
for(unsigned k=0;k<4;k++){assert(revbits[k]==raw[3-k]); assert(splbits[k]==raw[0]);}
F4 z=zero4(),lit=literal4(); const uint32_t zeros[4]={0}; assert(memcmp(&z,zeros,16)==0); equal(lit.lane0,0.1f); equal(lit.lane1,-0.0f); equal(lit.lane2,3); equal(lit.lane3,4);
return 0;
}
