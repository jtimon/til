#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
typedef struct{float v[4];}F4;typedef struct{uint8_t v[4];}M4;
extern M4 equal(F4,F4),unequal(F4,F4),less(F4,F4),less_equal(F4,F4),greater(F4,F4),greater_equal(F4,F4),forward(F4,F4);
extern F4 choose(M4,F4,F4);extern M4 choose_mask(M4,M4,M4),both(M4,M4),either(M4,M4),different(M4,M4),same_mask(M4,M4),different_mask(M4,M4),invert(M4),construct(uint8_t,uint8_t,uint8_t,uint8_t),splat(uint8_t),zero(void);
extern uint8_t every(M4),some(M4),lane(M4);
static void check(M4 m,unsigned bits){for(unsigned k=0;k<4;k++)assert(m.v[k]==((bits>>k)&1));}
int main(void){const float values[]={0.0f,-0.0f,1,-1,INFINITY,-INFINITY,NAN,0x1p-149f};
for(unsigned i=0;i<8;i++)for(unsigned j=0;j<8;j++){F4 a,b;for(unsigned k=0;k<4;k++){a.v[k]=values[(i+k)%8];b.v[k]=values[(j+k)%8];}M4 e=equal(a,b),n=unequal(a,b),l=less(a,b),le=less_equal(a,b),g=greater(a,b),ge=greater_equal(a,b);unsigned bits=0;for(unsigned k=0;k<4;k++){assert(e.v[k]==(a.v[k]==b.v[k]));assert(n.v[k]==(a.v[k]!=b.v[k]));assert(l.v[k]==(a.v[k]<b.v[k]));assert(le.v[k]==(a.v[k]<=b.v[k]));assert(g.v[k]==(a.v[k]>b.v[k]));assert(ge.v[k]==(a.v[k]>=b.v[k]));bits|=(unsigned)e.v[k]<<k;}check(forward(a,b),bits?bits^15:bits);}
const uint32_t abits[4]={0x7f800001,0xffc12345,0x80000000,1},bbits[4]={0x7fc12345,0x7f800001,0,0xff800000};F4 a,b;memcpy(&a,abits,16);memcpy(&b,bbits,16);
check(zero(),0);check(splat(0),0);check(splat(1),15);for(unsigned i=0;i<16;i++){M4 m;for(unsigned k=0;k<4;k++)m.v[k]=(i>>k)&1;check(construct(m.v[0],m.v[1],m.v[2],m.v[3]),i);assert(every(m)==(i==15)&&some(m)==(i!=0)&&lane(m)==m.v[2]);check(invert(m),i^15);F4 selected=choose(m,a,b);uint32_t got[4];memcpy(got,&selected,16);for(unsigned k=0;k<4;k++)assert(got[k]==(m.v[k]?abits[k]:bbits[k]));for(unsigned j=0;j<16;j++){M4 n;for(unsigned k=0;k<4;k++)n.v[k]=(j>>k)&1;check(both(m,n),i&j);check(either(m,n),i|j);check(different(m,n),i^j);check(same_mask(m,n),(i^j)^15);check(different_mask(m,n),i^j);check(choose_mask(m,n,invert(n)),(i&j)|((i^15)&(j^15)));}}return 0;}
