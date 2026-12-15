#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef struct{float v[4];}F4;typedef struct{int32_t v[4];}I4;typedef struct{uint8_t v[4];}M4;typedef struct{int32_t *data;}Buffer;typedef struct{char *data;uint64_t count,cap;}Str;
extern F4 f0(F4,F4,float,int64_t),relay_f0(F4,F4,float,int64_t);
extern F4 f1(float,F4,F4,float,int64_t),relay_f1(float,F4,F4,float,int64_t);
extern F4 f2(float,float,F4,F4,float,int64_t),relay_f2(float,float,F4,F4,float,int64_t);
extern F4 f3(float,float,float,F4,F4,float,int64_t),relay_f3(float,float,float,F4,F4,float,int64_t);
extern F4 f4(float,float,float,float,F4,F4,float,int64_t),relay_f4(float,float,float,float,F4,F4,float,int64_t);
extern F4 f5(float,float,float,float,float,F4,F4,float,int64_t),relay_f5(float,float,float,float,float,F4,F4,float,int64_t);
extern F4 f6(float,float,float,float,float,float,F4,F4,float,int64_t),relay_f6(float,float,float,float,float,float,F4,F4,float,int64_t);
extern F4 f7(float,float,float,float,float,float,float,F4,F4,float,int64_t),relay_f7(float,float,float,float,float,float,float,F4,F4,float,int64_t);
extern F4 f8(float,float,float,float,float,float,float,float,F4,F4,float,int64_t),relay_f8(float,float,float,float,float,float,float,float,F4,F4,float,int64_t);
extern F4 f9(float,float,float,float,float,float,float,float,float,F4,F4,float,int64_t),relay_f9(float,float,float,float,float,float,float,float,float,F4,F4,float,int64_t);
extern F4 f10(float,float,float,float,float,float,float,float,float,float,F4,F4,float,int64_t),relay_f10(float,float,float,float,float,float,float,float,float,float,F4,F4,float,int64_t);
extern I4 i0(I4,I4,int32_t,float),relay_i0(I4,I4,int32_t,float);
extern I4 i1(int32_t,I4,I4,int32_t,float),relay_i1(int32_t,I4,I4,int32_t,float);
extern I4 i2(int32_t,int32_t,I4,I4,int32_t,float),relay_i2(int32_t,int32_t,I4,I4,int32_t,float);
extern I4 i3(int32_t,int32_t,int32_t,I4,I4,int32_t,float),relay_i3(int32_t,int32_t,int32_t,I4,I4,int32_t,float);
extern I4 i4(int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float),relay_i4(int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float);
extern I4 i5(int32_t,int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float),relay_i5(int32_t,int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float);
extern I4 i6(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float),relay_i6(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float);
extern I4 i7(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float),relay_i7(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float);
extern I4 i8(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float),relay_i8(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,I4,I4,int32_t,float);
extern I4 error_spill(int32_t,int32_t,int32_t,int32_t,int32_t,I4,Buffer*,int64_t*),error_relay(int32_t,int32_t,int32_t,int32_t,int32_t,I4,Buffer*,int64_t*),late_error(I4,I4,I4,Buffer*,int64_t*),late_relay(I4,I4,I4,Buffer*,int64_t*);extern Str sret_spill(int32_t,int32_t,int32_t,int32_t,I4,int32_t),sret_relay(int32_t,int32_t,int32_t,int32_t,I4,int32_t);
extern F4 mixed(int32_t,int32_t,int32_t,int32_t,int32_t,float,float,float,float,float,float,float,F4,I4,int32_t,float,M4),mixed_relay(int32_t,int32_t,int32_t,int32_t,int32_t,float,float,float,float,float,float,float,F4,I4,int32_t,float,M4),copy_bits(float,float,float,float,float,float,float,F4,float),copy_relay(float,float,float,float,float,float,float,F4,float);extern float bounded_stack(uint64_t);
extern I4 snapshot(Buffer*,int64_t*);
int main(void){F4 fa={{1,2,3,4}},fb={{10,20,30,40}};I4 ia={{INT32_MIN,-1,INT32_MAX,7}},ib={{1,2,3,4}};
{F4 first=f0(fa,fb,17,23),second=relay_f0(fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+40;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f1(1,fa,fb,17,23),second=relay_f1(1,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+41;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f2(1,2,fa,fb,17,23),second=relay_f2(1,2,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+43;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f3(1,2,3,fa,fb,17,23),second=relay_f3(1,2,3,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+46;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f4(1,2,3,4,fa,fb,17,23),second=relay_f4(1,2,3,4,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+50;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f5(1,2,3,4,5,fa,fb,17,23),second=relay_f5(1,2,3,4,5,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+55;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f6(1,2,3,4,5,6,fa,fb,17,23),second=relay_f6(1,2,3,4,5,6,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+61;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f7(1,2,3,4,5,6,7,fa,fb,17,23),second=relay_f7(1,2,3,4,5,6,7,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+68;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f8(1,2,3,4,5,6,7,8,fa,fb,17,23),second=relay_f8(1,2,3,4,5,6,7,8,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+76;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f9(1,2,3,4,5,6,7,8,9,fa,fb,17,23),second=relay_f9(1,2,3,4,5,6,7,8,9,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+85;assert(first.v[k]==expected && second.v[k]==expected);}}
{F4 first=f10(1,2,3,4,5,6,7,8,9,10,fa,fb,17,23),second=relay_f10(1,2,3,4,5,6,7,8,9,10,fa,fb,17,23);for(unsigned k=0;k<4;k++){float expected=fa.v[k]+fb.v[k]+95;assert(first.v[k]==expected && second.v[k]==expected);}}
{I4 first=i0(ia,ib,17,1),second=relay_i0(ia,ib,17,1);for(unsigned k=0;k<4;k++){uint32_t expected=(uint32_t)ia.v[k]+(uint32_t)ib.v[k]+18;assert((uint32_t)first.v[k]==expected && (uint32_t)second.v[k]==expected);}}
{I4 first=i1(1,ia,ib,17,1),second=relay_i1(1,ia,ib,17,1);for(unsigned k=0;k<4;k++){uint32_t expected=(uint32_t)ia.v[k]+(uint32_t)ib.v[k]+19;assert((uint32_t)first.v[k]==expected && (uint32_t)second.v[k]==expected);}}
{I4 first=i2(1,2,ia,ib,17,1),second=relay_i2(1,2,ia,ib,17,1);for(unsigned k=0;k<4;k++){uint32_t expected=(uint32_t)ia.v[k]+(uint32_t)ib.v[k]+21;assert((uint32_t)first.v[k]==expected && (uint32_t)second.v[k]==expected);}}
{I4 first=i3(1,2,3,ia,ib,17,1),second=relay_i3(1,2,3,ia,ib,17,1);for(unsigned k=0;k<4;k++){uint32_t expected=(uint32_t)ia.v[k]+(uint32_t)ib.v[k]+24;assert((uint32_t)first.v[k]==expected && (uint32_t)second.v[k]==expected);}}
{I4 first=i4(1,2,3,4,ia,ib,17,1),second=relay_i4(1,2,3,4,ia,ib,17,1);for(unsigned k=0;k<4;k++){uint32_t expected=(uint32_t)ia.v[k]+(uint32_t)ib.v[k]+28;assert((uint32_t)first.v[k]==expected && (uint32_t)second.v[k]==expected);}}
{I4 first=i5(1,2,3,4,5,ia,ib,17,1),second=relay_i5(1,2,3,4,5,ia,ib,17,1);for(unsigned k=0;k<4;k++){uint32_t expected=(uint32_t)ia.v[k]+(uint32_t)ib.v[k]+33;assert((uint32_t)first.v[k]==expected && (uint32_t)second.v[k]==expected);}}
{I4 first=i6(1,2,3,4,5,6,ia,ib,17,1),second=relay_i6(1,2,3,4,5,6,ia,ib,17,1);for(unsigned k=0;k<4;k++){uint32_t expected=(uint32_t)ia.v[k]+(uint32_t)ib.v[k]+39;assert((uint32_t)first.v[k]==expected && (uint32_t)second.v[k]==expected);}}
{I4 first=i7(1,2,3,4,5,6,7,ia,ib,17,1),second=relay_i7(1,2,3,4,5,6,7,ia,ib,17,1);for(unsigned k=0;k<4;k++){uint32_t expected=(uint32_t)ia.v[k]+(uint32_t)ib.v[k]+46;assert((uint32_t)first.v[k]==expected && (uint32_t)second.v[k]==expected);}}
{I4 first=i8(1,2,3,4,5,6,7,8,ia,ib,17,1),second=relay_i8(1,2,3,4,5,6,7,8,ia,ib,17,1);for(unsigned k=0;k<4;k++){uint32_t expected=(uint32_t)ia.v[k]+(uint32_t)ib.v[k]+54;assert((uint32_t)first.v[k]==expected && (uint32_t)second.v[k]==expected);}}
int32_t data[4]={2,3,4,5};Buffer input={data};int64_t error=0;I4 a=error_spill(1,2,3,4,5,ib,&input,&error),b=error_relay(1,2,3,4,5,ib,&input,&error);assert(error==0 && memcmp(&a,&b,16)==0 && a.v[0]==18);error=0;a=late_error(ib,ib,ib,&input,&error);b=late_relay(ib,ib,ib,&input,&error);assert(error==0 && a.v[3]==14 && memcmp(&a,&b,16)==0);
for(int r=0;r<100;r++){Str a=sret_spill(1,2,3,4,ib,17),b=sret_relay(1,2,3,4,ib,17);assert(a.count==2 && b.count==2 && memcmp(a.data,"37",2)==0 && memcmp(b.data,"37",2)==0);free(a.data);free(b.data);}
for(unsigned mask=0;mask<16;mask++){M4 m;for(unsigned k=0;k<4;k++)m.v[k]=(mask>>k)&1;F4 a=mixed(1,2,3,4,5,1,2,3,4,5,6,7,fa,ib,17,13,m),b=mixed_relay(1,2,3,4,5,1,2,3,4,5,6,7,fa,ib,17,13,m);for(unsigned k=0;k<4;k++)assert(a.v[k]==fa.v[k]+ib.v[k]+73+(mask!=0));assert(memcmp(&a,&b,16)==0);}
const uint32_t raw[4]={0x7f800001,0xffc12345,0x80000000,1};F4 value;memcpy(&value,raw,16);F4 copied=copy_bits(1,2,3,4,5,6,7,value,17),relayed=copy_relay(1,2,3,4,5,6,7,value,17);assert(memcmp(&copied,raw,16)==0 && memcmp(&relayed,raw,16)==0);assert(bounded_stack(1000000)==1000000);
error=0;a=snapshot(&input,&error);assert(error==0 && data[0]==99 && a.v[0]==134 && a.v[3]==43);
return 0;}
