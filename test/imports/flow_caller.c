#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#ifdef COUNT32
typedef uint32_t Count;
#else
typedef uint64_t Count;
#endif
typedef struct {float a,b,c,d;} F4;
extern Count sum_to(Count),nested(Count),wrap(Count),checks(Count),snapshot(Count);
extern F4 repeat(F4,Count); extern int64_t early(int64_t),branch_local(bool),shadow(bool),once(int64_t); extern int32_t signed_wrap(int32_t); extern float drain(float);
extern bool choose(int64_t,int64_t),unsigned_choice(uint64_t,uint64_t),flip(bool,bool),combined(int64_t,int64_t),float_choice(float,float);
extern int64_t widen_assign(int32_t),widen_return(int32_t),widen_call(int32_t),widen_local(int32_t); extern uint64_t widen_unsigned(uint32_t);
int main(void){for(Count n=0;n<12;n++){Count expected=0; for(Count i=1;i<=n && i<5;i++){if(i!=2)expected+=i;} assert(sum_to(n)==expected);assert(nested(n)==4*n);assert(checks(n)==n); F4 v=repeat((F4){1,2,3,4},n);assert(v.a==n && v.b==2*n && v.c==3*n && v.d==4*n);}
assert(early(-7)==-1 && early(2)==0 && early(5)==30); assert(choose(INT64_MIN,1)); assert(!choose(INT64_MAX,-1)); assert(!unsigned_choice(UINT64_MAX,1));
assert(!flip(true,true) && flip(false,true) && flip(true,false)); assert(combined(-1,1) && !combined(1,-1)); assert(float_choice(NAN,1) && !float_choice(-0.0f,0.0f));
assert(wrap((Count)-1)==0); assert(sum_to((Count)-1)==8); assert(snapshot((Count)-1)==(Count)-1);
#ifndef COUNT32
assert(wrap(UINT64_C(4294967296))==UINT64_C(4294967297));
#endif
assert(widen_assign(-1)==-1 && widen_return(INT32_MIN)==INT32_MIN && widen_call(-9)==-9 && widen_local(-7)==-7); assert(widen_unsigned(UINT32_MAX)==UINT64_C(4294967295));
assert(signed_wrap(INT32_MAX)==INT32_MIN); assert(branch_local(true)==17 && branch_local(false)==23); assert(shadow(true)==28 && shadow(false)==38); assert(once(9)==9 && once(-1)==0); assert(drain(3.5f)==-0.5f && signbit(drain(-0.0f)) && isnan(drain(NAN))); assert(checks(100000)==100000); assert(nested(1000000)==4000000); return 0;}
