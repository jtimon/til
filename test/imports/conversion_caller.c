#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef COUNT32
typedef uint32_t Count;
#else
typedef uint64_t Count;
#endif
typedef struct{float v[4];}F4;typedef struct{int32_t v[4];}S4;typedef struct{uint32_t v[4];}U4;typedef struct{int32_t *data;}Buffer;extern U4 to_unsigned(S4),float_unsigned(F4),forward(S4);extern S4 to_signed(U4),float_signed(F4);extern F4 signed_float(S4),unsigned_float(U4),once(Buffer*,S4,int64_t*);extern float scalar_signed(int32_t),scalar_unsigned(uint32_t);extern int32_t scalar_i(float);extern uint32_t scalar_u(float);extern int64_t scalar_i64(float);extern uint64_t scalar_u64(float);
int main(int argc,char**argv){if(argc>1){uint32_t patterns[]={0x7fc01234,0x7f800000,0xff800000,0x4f000000,0xcf000001,0x4f800000,0xbf800000};uint32_t raw=patterns[atoi(argv[1])];float f;memcpy(&f,&raw,4);F4 v={{1,2,3,4}};unsigned kind=(unsigned)atoi(argv[2]);unsigned lane=(unsigned)atoi(argv[3]);v.v[lane]=f;if(kind==0)float_signed(v);else if(kind==1)float_unsigned(v);else if(kind==2)scalar_i(f);else scalar_u(f);return 99;}
const uint32_t integers[]={0,1,0xffffffff,0x80000000,0x7fffffff,16777215,16777216,16777217,16777219,0x80000001,0xffffff00};for(unsigned i=0;i<11;i++){U4 u;for(unsigned k=0;k<4;k++)u.v[k]=integers[(i+k)%11];S4 s;memcpy(&s,&u,16);U4 r=to_unsigned(s),q=forward(s);S4 t=to_signed(u);assert(memcmp(&r,&u,16)==0 && memcmp(&q,&u,16)==0 && memcmp(&t,&s,16)==0);F4 a=signed_float(s),b=unsigned_float(u);for(unsigned k=0;k<4;k++){float expected_s=(float)s.v[k],expected_u=(float)u.v[k];assert(memcmp(&a.v[k],&expected_s,4)==0 && memcmp(&b.v[k],&expected_u,4)==0);assert(scalar_signed(s.v[k])==expected_s && scalar_unsigned(u.v[k])==expected_u);}}
const float sv[]={0,-0.0f,1.75f,-1.75f,-0.75f,-2147483648.0f,2147483520.0f,0x1p-149f,-0x1p-149f};const float uv[]={0,-0.0f,1.75f,-0.75f,4294967040.0f,2147483648.0f,0x1p-149f};for(unsigned i=0;i<9;i++){F4 f;for(unsigned k=0;k<4;k++)f.v[k]=sv[(i+k)%9];S4 s=float_signed(f);for(unsigned k=0;k<4;k++)assert(s.v[k]==(int32_t)f.v[k] && scalar_i(f.v[k])==s.v[k]);}for(unsigned i=0;i<7;i++){F4 f;for(unsigned k=0;k<4;k++)f.v[k]=uv[(i+k)%7];U4 u=float_unsigned(f);for(unsigned k=0;k<4;k++)assert(u.v[k]==(uint32_t)f.v[k] && scalar_u(f.v[k])==u.v[k]);}
assert(scalar_i64(-0x1p63f)==INT64_MIN);assert(scalar_i64(0x1.fffffep62f)==(int64_t)0x1.fffffep62f);assert(scalar_u64(0x1.fffffep63f)==(uint64_t)0x1.fffffep63f);int32_t count=0;Buffer b={&count};S4 v={{1,2,3,4}};int64_t error=0;F4 result=once(&b,v,&error);assert(error==0 && count==1 && result.v[3]==4);
return 0;}
