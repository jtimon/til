#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct { void *data; } Buffer;

#define INTEGER_BITS(C) do { C v = (C)(i * 37 + 129); memcpy(dst, &v, sizeof v); } while (0)
#define BOOL_BITS(C) do { C v = i % 2 != 0; memcpy(dst, &v, sizeof v); } while (0)
#define FLOAT_BITS(C) memcpy(dst, &patterns32[i], sizeof(C))
#define DOUBLE_BITS(C) memcpy(dst, &patterns64[i], sizeof(C))
static const uint32_t patterns32[] = {0x7f800001, 0xffc12345, 0x80000000, 1, 0x7f800000, 0xff800000, 0, 0x3f800000};
static const uint64_t patterns64[] = {0x7ff0000000000001ULL, 0xfff8123456789abcULL, 0x8000000000000000ULL, 1, 0x7ff0000000000000ULL, 0xfff0000000000000ULL, 0, 0x3ff0000000000000ULL};

#define ARRAY_CASE(T, C, bits, floating)                                                 \
extern uint64_t length_##T(const Buffer *);                                              \
extern const Buffer *borrow_##T(const Buffer *);                                         \
extern const C *element_##T(const Buffer *, uint64_t, long long *);                      \
extern const C *forward_##T(const Buffer *, uint64_t, long long *);                      \
extern C read_##T(const Buffer *, uint64_t, long long *), recover_##T(const Buffer *);   \
extern void write_##T(Buffer *, uint64_t, C, long long *);                               \
extern void copy_##T(const Buffer *, Buffer *, uint64_t, long long *);                   \
extern void *data_##T(const Buffer *);                                                   \
extern C unsafe_read_##T(const Buffer *, uint64_t);                                      \
extern void unsafe_write_##T(Buffer *, uint64_t, C);                                     \
static void check_##T(void) {                                                            \
    C direct[8] = {0}, second[8] = {0};                                                  \
    Buffer left = {direct}, right = {second};                                            \
    assert(data_##T(&left) == direct);                                                   \
    for (unsigned i = 0; i < 3; i++) {                                                   \
        C value = (C)(i + 1);                                                            \
        unsafe_write_##T(&left, i, value);                                               \
        assert(!memcmp(direct + i, &value, sizeof value));                               \
        C got = unsafe_read_##T(&left, i);                                               \
        assert(!memcmp(&got, &value, sizeof value));                                     \
        unsafe_write_##T(&right, i, got);                                                \
        assert(!memcmp(second + i, &value, sizeof value));                               \
    }                                                                                    \
    unsigned char raw[128], out[128], want[128];                                         \
    memset(raw, 0x5a, sizeof raw);                                                       \
    for (unsigned i = 0; i < 8; i++) { unsigned char *dst = raw + 1 + i*sizeof(C); bits(C); } \
    Buffer a = {raw + 1}, b = {out + 1};                                                 \
    assert(length_##T(&a) == 8 && borrow_##T(&a) == &a);                                 \
    const uint64_t indices[] = {0, 1, 7, 8, 9, UINT64_MAX, UINT64_MAX-1};                 \
    long long error;                                                                     \
    for (unsigned k = 0; k < sizeof indices / sizeof *indices; k++) {                    \
        uint64_t index = indices[k];                                                     \
        error = 0; const C *p = forward_##T(&a, index, &error);                          \
        assert(error == (index >= 8));                                                   \
        if (index < 8) {                                                                 \
            assert((const unsigned char *)p == raw + 1 + index*sizeof(C));               \
            C got = read_##T(&a, index, &error);                                         \
            assert(!error && !memcmp(&got, p, sizeof got));                              \
        }                                                                                \
        memset(out, 0x5a, sizeof out); memcpy(want, out, sizeof out);                     \
        C value = (C)-1; if (floating) memcpy(&value, raw + 1, sizeof value);            \
        error = 0; write_##T(&b, index, value, &error);                                  \
        assert(error == (index >= 8));                                                   \
        if (index < 8) memcpy(want + 1 + index*sizeof(C), &value, sizeof value);         \
        assert(!memcmp(out, want, sizeof out));                                          \
    }                                                                                    \
    error = 0; element_##T(&a, 8, &error); assert(error == 1);                           \
    error = 0; write_##T(&b, 8, (C)7, &error); assert(error == 1);                       \
    error = 0; element_##T(&a, UINT64_MAX, &error); assert(error == 1);                  \
    C got = recover_##T(&a); assert(!memcmp(&got, raw + 1, sizeof got));                 \
    for (uint64_t n = 0; n <= 9; n++) {                                                  \
        memset(out, 0x5a, sizeof out); memcpy(want, out, sizeof out);                     \
        memcpy(want + 1, raw + 1, (n < 8 ? n : 8)*sizeof(C));                            \
        error = 0; copy_##T(&a, &b, n, &error);                                          \
        assert(error == (n > 8) && !memcmp(out, want, sizeof out));                      \
    }                                                                                    \
    memcpy(out, raw, sizeof out); memcpy(want, raw, sizeof out);                         \
    Buffer shifted = {out + 1 + sizeof(C)};                                              \
    for (unsigned i = 0; i < 7; i++)                                                     \
        memcpy(want + 1 + (i+1)*sizeof(C), want + 1 + i*sizeof(C), sizeof(C));           \
    error = 0; copy_##T(&b, &shifted, 7, &error);                                        \
    assert(!error && !memcmp(out, want, sizeof out));                                    \
}

#define INTEGER_CASE(T, C, Wide)                                      \
ARRAY_CASE(T, C, INTEGER_BITS, 0)                                     \
extern Wide wide_##T(const Buffer *, uint64_t, long long *);          \
static void test_##T(void) {                                          \
    check_##T();                                                      \
    C values[8] = {(C)-1}; Buffer b = {values}; long long error = 0;   \
    assert(wide_##T(&b, 0, &error) == (Wide)values[0] && !error);     \
}
INTEGER_CASE(I8, char, long long)
INTEGER_CASE(U8, unsigned char, unsigned long long)
INTEGER_CASE(I16, short, long long)
INTEGER_CASE(U16, unsigned short, unsigned long long)
INTEGER_CASE(I32, int, long long)
INTEGER_CASE(U32, unsigned int, unsigned long long)
INTEGER_CASE(I64, long long, long long)
INTEGER_CASE(U64, unsigned long long, unsigned long long)
INTEGER_CASE(USize, unsigned long long, unsigned long long)
INTEGER_CASE(UPtr, unsigned long long, unsigned long long)
INTEGER_CASE(Byte, char, long long)
ARRAY_CASE(Bool, bool, BOOL_BITS, 0)
ARRAY_CASE(F32, float, FLOAT_BITS, 1)
ARRAY_CASE(F64, double, DOUBLE_BITS, 1)

extern short bang_I16(const Buffer *, uint64_t);
int main(int argc, char **argv) {
    (void)argv;
    if (argc > 1) { Buffer unset = {0}; bang_I16(&unset, UINT64_MAX); return 99; }
    test_I8(); test_U8(); test_I16(); test_U16(); test_I32(); test_U32(); test_I64(); test_U64();
    test_USize(); test_UPtr(); test_Byte(); check_Bool(); check_F32(); check_F64();
    return 0;
}
