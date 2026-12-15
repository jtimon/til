#include <stdint.h>
#include <string.h>

#ifdef C_REFERENCE
#include "integer_ops.h"
#define API(name) til_integer_x5fops__##name
#define DECLARE(C,W,T,op)
#else
#define API(name) name
#define DECLARE(C,W,T,op) extern C num_##T##_##op(C,C), num_##T##_##op##_relay(C,C); extern W num_##T##_##op##_wide(C,C);
extern long long ordered_div(long long*), ordered_mod(long long*), ordered_shift(long long*), ordered_zero(long long*), discarded(long long*,long long);
extern unsigned long long size_div(unsigned long long,unsigned long long), ptr_shift(unsigned long long,unsigned long long);
#endif
#include <assert.h>

static uint64_t mask_for(unsigned bits) { return bits==64 ? UINT64_MAX : (UINT64_C(1)<<bits)-1; }
static int64_t signed_bits(uint64_t value, unsigned bits) {
    if (value & (UINT64_C(1) << (bits-1))) value |= ~mask_for(bits);
    int64_t result; memcpy(&result, &value, sizeof result); return result;
}
enum operation { division, remainder, left_shift, right_shift };
static uint64_t reference(uint64_t a, uint64_t b, unsigned bits, int sign, enum operation op) {
    uint64_t mask = mask_for(bits);
    if (op == division || op == remainder) {
        if (!b) return 0;
        if (sign) {
            int64_t x = signed_bits(a,bits), y = signed_bits(b,bits);
            if (x == INT64_MIN && y == -1) return op == remainder ? 0 : a;
            return (uint64_t)(op == remainder ? x % y : x / y) & mask;
        }
        return op == remainder ? a % b : a / b;
    }
    int negative = sign && (a & (UINT64_C(1) << (bits-1)));
    if (b >= bits) return op == right_shift && negative ? mask : 0;
    if (op == left_shift) return (a << b) & mask;
    return negative ? ((a >> b) | ~(mask >> b)) & mask : a >> b;
}
static const uint64_t input[] = {0,1,2,3,7,8,15,16,31,32,63,64,65,127,128,255,256,32767,32768,65535,0x7fffffffULL,0x80000000ULL,0xffffffffULL,0x7fffffffffffffffULL,0x8000000000000000ULL,UINT64_MAX};
#define INPUTS (sizeof input / sizeof *input)
#define CHECK_OP(C,W,T,sign,op,kind) do {                                    \
    DECLARE(C,W,T,op)                                                       \
    unsigned bits = sizeof(C)*8; uint64_t mask = mask_for(bits);             \
    uint64_t random = UINT64_C(0x123456789abcdef0);                          \
    for (unsigned i=0; i<1024; ++i) {                                       \
        random = random * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407); \
        uint64_t av = i<INPUTS ? input[i] : random;                          \
        for (unsigned j=0; j<INPUTS; ++j) {                                 \
            uint64_t bv=input[j], want=reference(av&mask,bv&mask,bits,sign,kind); \
            C a=(C)av, b=(C)bv;                                             \
            assert(((uint64_t)API(num_##T##_##op)(a,b)&mask)==want);         \
            assert(((uint64_t)API(num_##T##_##op##_relay)(a,b)&mask)==want); \
            W wide=API(num_##T##_##op##_wide)(a,b);                         \
            if (sign) assert((int64_t)wide==signed_bits(want,bits));        \
            else assert((uint64_t)wide==want);                              \
        }                                                                   \
    }                                                                       \
} while(0)
#define CHECK_TYPE(C,W,T,sign) do {                                         \
    CHECK_OP(C,W,T,sign,div,division); CHECK_OP(C,W,T,sign,mod,remainder);   \
    CHECK_OP(C,W,T,sign,shl,left_shift); CHECK_OP(C,W,T,sign,shr,right_shift); \
    extern C API(constant_##T)(C); assert(API(constant_##T)((C)-1)==0);     \
} while(0)
int main(void) {
    CHECK_TYPE(char,long long,I8,1); CHECK_TYPE(unsigned char,unsigned long long,U8,0);
    CHECK_TYPE(short,long long,I16,1); CHECK_TYPE(unsigned short,unsigned long long,U16,0);
    CHECK_TYPE(int,long long,I32,1); CHECK_TYPE(unsigned int,unsigned long long,U32,0);
    CHECK_TYPE(long long,long long,I64,1); CHECK_TYPE(unsigned long long,unsigned long long,U64,0);
    long long trace=0;
    assert(API(ordered_div)(&trace)==4 && trace==82); trace=0;
    assert(API(ordered_mod)(&trace)==2 && trace==83); trace=0;
    assert(API(ordered_shift)(&trace)==4 && trace==12); trace=0;
    assert(API(ordered_zero)(&trace)==0 && trace==80); trace=0;
    assert(API(discarded)(&trace,3)==33 && trace==33);
    assert(API(size_div)(UINT64_MAX,2)==UINT64_MAX/2 && API(size_div)(UINT64_MAX,0)==0);
    assert(API(ptr_shift)(UINT64_MAX,63)==1 && API(ptr_shift)(UINT64_MAX,64)==0);
    return 0;
}
