#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

extern int64_t compare_bool(bool, bool);

#define CHECK_UNITY(T, C) do {                       \
    extern C unity_##T(C);                           \
    assert(unity_##T((C)0) == 1);                    \
    assert(unity_##T((C)-1) == 1);                   \
} while (0)

// Compute negation on unsigned bits so the signed minimum is well-defined.
#define CHECK_SIGNED(T, C, U, MAXIMUM) do {                                  \
    extern C neg_##T(C), abs_##T(C);                                         \
    extern int64_t forward_neg_##T(C), forward_abs_##T(C);                   \
    CHECK_UNITY(T, C);                                                       \
    uint64_t seed = UINT64_C(0x4e91ca735b2806df);                            \
    const U edges[] = {0, 1, (U)-1, MAXIMUM >> 1, (MAXIMUM >> 1) + 1};       \
    for (unsigned k = 0; k < 1024; ++k) {                                   \
        seed = seed * UINT64_C(6364136223846793005) + 1;                     \
        U raw = k < 5 ? edges[k] : (U)seed;                                  \
        U negbits = (U)(UINT64_C(0) - (uint64_t)raw);                        \
        C value, negative;                                                   \
        memcpy(&value, &raw, sizeof value);                                  \
        memcpy(&negative, &negbits, sizeof negative);                        \
        C absolute = value < 0 ? negative : value;                           \
        assert(neg_##T(value) == negative && abs_##T(value) == absolute);    \
        assert(forward_neg_##T(value) == (int64_t)negative);                  \
        assert(forward_abs_##T(value) == (int64_t)absolute);                  \
    }                                                                        \
} while (0)

int main(void) {
    assert(compare_bool(false,true) == -1 && compare_bool(true,false) == 1);
    assert(compare_bool(true,true) == 0 && compare_bool(false,false) == 0);
    CHECK_SIGNED(I8, int8_t, uint8_t, UINT8_MAX);
    CHECK_SIGNED(I16, int16_t, uint16_t, UINT16_MAX);
    CHECK_SIGNED(I32, int32_t, uint32_t, UINT32_MAX);
    CHECK_SIGNED(I64, int64_t, uint64_t, UINT64_MAX);
    CHECK_UNITY(U8, uint8_t); CHECK_UNITY(U16, uint16_t);
    CHECK_UNITY(U32, uint32_t); CHECK_UNITY(U64, uint64_t);
    return 0;
}
