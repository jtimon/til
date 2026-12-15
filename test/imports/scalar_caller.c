#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#define DECLARE(P,C,Wide) \
    extern C P##_add(C,C); \
    extern C P##_sub(C,C); \
    extern C P##_mul(C,C); \
    extern C P##_band(C,C); \
    extern C P##_bor(C,C); \
    extern C P##_bxor(C,C); \
    extern bool P##_eq(C,C); \
    extern bool P##_neq(C,C); \
    extern bool P##_lt(C,C); \
    extern bool P##_lte(C,C); \
    extern bool P##_gt(C,C); \
    extern bool P##_gte(C,C); \
    extern int64_t P##_cmp(C,C); \
    extern C P##_not(C),P##_from_double(double),P##_legacy(int64_t),P##_forward(C,C),P##_cycle(C,uint64_t); \
    extern Wide P##_wide(C); \
    extern double P##_float(C);
DECLARE(s8,int8_t,int64_t)
DECLARE(u8,uint8_t,uint64_t)
DECLARE(s16,int16_t,int64_t)
DECLARE(u16,uint16_t,uint64_t)
extern int8_t ns_byte(int8_t);extern uint16_t ns_half(uint16_t);extern uint8_t ns_constant(void);extern double double_add(double,double),double_sub(double,double),double_mul(double,double),double_div(double,double),double_fma(double,double,double),double_separate(double,double,double),double_identity(double),float_wide(float),double_literal(void),double_negative_zero(void);extern int64_t double_cmp(double,double),double_i64(double);extern uint64_t double_u64(double);extern bool double_lt(double,double),double_neq(double,double);extern float double_narrow(double),double_legacy(double);
typedef struct{float v[4];}F4;extern double double_stack(double,double,double,double,double,double,double,F4,double,int16_t),double_stack_relay(double,double,double,double,double,double,double,F4,double,int16_t);typedef struct{double value;}SmallDouble;typedef struct{int8_t a;uint8_t b;int16_t c;uint16_t d;float f;double g;}MixedScalar;extern SmallDouble make_double(double),copy_double(SmallDouble);extern MixedScalar make_mixed(int8_t,uint8_t,int16_t,uint16_t,float,double),copy_mixed(MixedScalar);extern void change_mixed(MixedScalar*);extern int64_t wide_field(const MixedScalar*);
static void same(double a,double b){if(isnan(b))assert(isnan(a));else assert(memcmp(&a,&b,8)==0);}
int main(int argc,char**argv){if(argc>1){double bad;uint64_t raw=0x7ff8000000001234ULL;memcpy(&bad,&raw,8);if(atoi(argv[1])==0)s8_from_double(bad);else if(atoi(argv[1])==1)u16_from_double(65536.0);else if(atoi(argv[1])==2)double_i64(0x1p63);else double_u64(0x1p64);return 99;}

static const uint32_t bytes[]={0,1,2,127,128,129,254,255};
static const uint32_t halves[]={0,1,2,127,128,255,256,32767,32768,32769,65534,65535};
#define CHECK(P,C,U,Wide,inputs,mask) \
    {for(unsigned i=0; \
    i<sizeof(inputs)/sizeof(*inputs);i++){C a=(C)inputs[i]; \
    uint32_t ab=(U)a; \
    assert(P##_wide(a)==(Wide)a && P##_float(a)==(double)a); \
    assert((U)P##_not(a)==((~ab)&mask)); \
    for(unsigned n=0;n<260;n+=37)assert((U)P##_cycle(a,n)==((ab+n-1)&mask)); \
    for(unsigned j=0; \
    j<sizeof(inputs)/sizeof(*inputs);j++){C b=(C)inputs[j]; \
    uint32_t bb=(U)b; \
    assert((U)P##_add(a,b)==((ab+bb)&mask)); \
    assert((U)P##_forward(a,b)==((ab+bb)&mask)); \
    assert((U)P##_sub(a,b)==((ab-bb)&mask)); \
    assert((U)P##_mul(a,b)==((ab*bb)&mask)); \
    assert((U)P##_band(a,b)==(ab&bb)); \
    assert((U)P##_bor(a,b)==(ab|bb)); \
    assert((U)P##_bxor(a,b)==(ab^bb)); \
    assert(P##_eq(a,b)==(a==b) && P##_neq(a,b)==(a!=b) && P##_lt(a,b)==(a<b) && P##_lte(a,b)==(a<=b) && P##_gt(a,b)==(a>b) && P##_gte(a,b)==(a>=b)); \
    assert(P##_cmp(a,b)==(a>b)-(a<b)); \
    }}for(int64_t v=-70000;v<70000;v+=997)assert((U)P##_legacy(v)==((uint64_t)v&mask)); \
    }
CHECK(s8,int8_t,uint8_t,int64_t,bytes,255);
CHECK(u8,uint8_t,uint8_t,uint64_t,bytes,255);
CHECK(s16,int16_t,uint16_t,int64_t,halves,65535);
CHECK(u16,uint16_t,uint16_t,uint64_t,halves,65535);
for(unsigned v=0;v<256;v++)assert(ns_byte((int8_t)v)==(int8_t)v);assert(ns_half(65535)==65535 && ns_constant()==255);assert(s8_from_double(-128.99)==-128 && s8_from_double(127.99)==127 && u8_from_double(-0.75)==0 && u8_from_double(255.99)==255);assert(s16_from_double(-32768.99)==-32768 && s16_from_double(32767.99)==32767 && u16_from_double(65535.99)==65535);assert(double_i64(-0x1p63)==INT64_MIN && double_i64(0x1.fffffffffffffp62)==(int64_t)0x1.fffffffffffffp62 && double_u64(0x1.fffffffffffffp63)==(uint64_t)0x1.fffffffffffffp63);
const double values[]={0,-0.0,1,-1,INFINITY,-INFINITY,NAN,0x1p-1074,0x1p-1022,0x1.fffffffffffffp1023,134217729,-18014398777917440.0};for(unsigned i=0;i<12;i++){same(double_identity(values[i]),values[i]);float narrowed=(float)values[i];if(isnan(narrowed)){assert(isnan(double_narrow(values[i])) && isnan(double_legacy(values[i])));}else{float n=double_narrow(values[i]),l=double_legacy(values[i]);assert(memcmp(&n,&narrowed,4)==0 && memcmp(&l,&narrowed,4)==0);}for(unsigned j=0;j<12;j++){same(double_add(values[i],values[j]),values[i]+values[j]);same(double_sub(values[i],values[j]),values[i]-values[j]);same(double_mul(values[i],values[j]),values[i]*values[j]);same(double_div(values[i],values[j]),values[i]/values[j]);assert(double_cmp(values[i],values[j])==(values[i]>values[j])-(values[i]<values[j]));assert(double_lt(values[i],values[j])==(values[i]<values[j]) && double_neq(values[i],values[j])==(values[i]!=values[j]));for(unsigned k=0;k<12;k++){same(double_fma(values[i],values[j],values[k]),fma(values[i],values[j],values[k]));double p=values[i]*values[j];same(double_separate(values[i],values[j],values[k]),p+values[k]);}}}
same(double_literal(),0.1);same(double_negative_zero(),-0.0);same(double_fma(134217729,134217729,-18014398777917440.0),1);same(double_separate(134217729,134217729,-18014398777917440.0),0);same(float_wide(0.1f),(double)0.1f);F4 v={{1,2,3,4}};assert(double_stack(1,2,3,4,5,6,7,v,17,-3)==52 && double_stack_relay(1,2,3,4,5,6,7,v,17,-3)==52);
const uint64_t raw[]={0x7ff0000000000001ULL,0xfff8123456789abcULL,0x8000000000000000ULL,1};for(unsigned i=0;i<4;i++){double value;memcpy(&value,&raw[i],8);double identity=double_identity(value);assert(memcmp(&identity,&raw[i],8)==0);SmallDouble a=make_double(value),b=copy_double(a);assert(memcmp(&a.value,&raw[i],8)==0 && memcmp(&b.value,&raw[i],8)==0);MixedScalar m=make_mixed(-128,255,32767,65535,-0.0f,value),n=copy_mixed(m);assert(n.a==-128 && n.b==255 && n.c==32767 && n.d==65535 && memcmp(&n.g,&raw[i],8)==0);}
MixedScalar m=make_mixed(127,255,32767,65535,2,3);change_mixed(&m);assert(m.a==-128 && m.b==0 && m.c==-32768 && m.d==0 && m.f==2 && m.g==3.5 && wide_field(&m)==-32896);return 0;}
