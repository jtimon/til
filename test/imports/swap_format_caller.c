#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char *data; uint64_t count, cap; } Text;
typedef struct { Text *data; } Parts;
extern void swap_raw(void *, void *, uint64_t), drop_array(Parts *);
extern Text cleanup_str(const Text *, bool, uint64_t);
extern Parts cleanup_array(const Parts *, bool, uint64_t);

static void check_text(Text text, const char *expected, int n) {
    assert(n > 0 && text.count == (uint64_t)n && text.cap == text.count);
    assert(!memcmp(text.data, expected, (size_t)n + 1));
    free(text.data);
}

#define CHECK_INTEGER(name, type, spec, promotion) do {                       \
    extern Text render_##name(type), forward_##name(type);                    \
    uint64_t seed = UINT64_C(0x83e2b719ac6504df);                             \
    const uint64_t high = UINT64_C(1) << (sizeof(type) * 8 - 1);              \
    const uint64_t edges[] = {0, 1, UINT64_MAX, high, high - 1};              \
    for (unsigned k = 0; k < 1024; ++k) {                                    \
        seed = seed * UINT64_C(6364136223846793005) + 1;                      \
        uint64_t raw = k < 5 ? edges[k] : seed;                              \
        type value;                                                          \
        memcpy(&value, &raw, sizeof value);                                  \
        char expected[64];                                                   \
        int n = snprintf(expected, sizeof expected, spec, (promotion)value); \
        check_text(render_##name(value), expected, n);                       \
        check_text(forward_##name(value), expected, n);                      \
    }                                                                        \
} while (0)

static void check_swap(void) {
    unsigned char a[80], b[80], saved_a[80], saved_b[80], expected_a[80], expected_b[80];
    for (unsigned n = 0; n <= 64; ++n) {
        for (unsigned i = 0; i < 80; ++i) { a[i] = i * 7; b[i] = 255 - i * 3; }
        memcpy(saved_a, a, 80); memcpy(saved_b, b, 80);
        memcpy(expected_a, a, 80); memcpy(expected_b, b, 80);
        memcpy(expected_a + 1, saved_b + 3, n); memcpy(expected_b + 3, saved_a + 1, n);
        swap_raw(a + 1, b + 3, n);
        assert(!memcmp(a, expected_a, 80) && !memcmp(b, expected_b, 80));
        swap_raw(a + 1, b + 3, n);
        assert(!memcmp(a, saved_a, 80) && !memcmp(b, saved_b, 80));
        swap_raw(a + 1, a + 1, n);
        assert(!memcmp(a, saved_a, 80));
    }
    swap_raw(NULL, NULL, 0);
}

static void check_cleanup(void) {
    char first[] = {'a', 0, 'b'}, second[] = {'x', 'y', 'z'};
    Text items[] = {{first, 3, UINT64_MAX-1}, {second, 3, UINT64_MAX-1}};
    Parts input = {items};
    for (unsigned k = 0; k < 256; ++k) {
        bool flag = k % 2;
        uint64_t count = k % 9;
        Text text = cleanup_str(items, flag, count);
        if (flag || !count) assert(text.count == 3 && !memcmp(text.data, first, 3));
        else assert(text.count == 7 && text.cap == UINT64_MAX-1 && !memcmp(text.data, "literal", 7));
        if (text.cap < UINT64_MAX-1) free(text.data);
        Parts result = cleanup_array(&input, flag, count);
        for (unsigned i = 0; i < 2; ++i) {
            assert(result.data[i].data != items[i].data && result.data[i].count == 3);
            assert(!memcmp(result.data[i].data, items[i].data, 3));
        }
        Parts *box = malloc(sizeof *box);
        assert(box); *box = result; drop_array(box);
        assert(items[0].data == first && items[1].data == second && !memcmp(first, "a\0b", 3));
    }
}

int main(void) {
    CHECK_INTEGER(I8, int8_t, "%lld", long long);
    CHECK_INTEGER(U8, uint8_t, "%llu", unsigned long long);
    CHECK_INTEGER(I16, int16_t, "%lld", long long);
    CHECK_INTEGER(U16, uint16_t, "%llu", unsigned long long);
    CHECK_INTEGER(I32, int32_t, "%lld", long long);
    CHECK_INTEGER(U32, uint32_t, "%llu", unsigned long long);
    CHECK_INTEGER(I64, int64_t, "%lld", long long);
    CHECK_INTEGER(U64, uint64_t, "%llu", unsigned long long);
    CHECK_INTEGER(USize, uint64_t, "%llu", unsigned long long);
    CHECK_INTEGER(UPtr, uint64_t, "%llu", unsigned long long);
    check_swap();
    check_cleanup();
    return 0;
}
