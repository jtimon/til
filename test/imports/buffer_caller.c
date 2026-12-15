#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

typedef struct { float *data; } Array8;
typedef struct { float *data; uint64_t len; } Slice;
typedef struct { float x, y, z, w; } F4;

extern uint64_t buffer_len(const Array8 *), alias_len(const Array8 *);
extern float read_checked(const Array8 *, uint64_t, int64_t *);
extern void write_checked(Array8 *, uint64_t, float, int64_t *);
extern void increment_checked(Array8 *, uint64_t, int64_t *);
extern F4 load4_checked(const Slice *, uint64_t, int64_t *);
extern F4 forward_load(const Slice *, uint64_t, int64_t *);
extern float lane_checked(const Slice *, uint64_t, int64_t *);
extern void store4_checked(Slice *, uint64_t, F4, int64_t *);
extern void add_buffers(const Slice *, const Slice *, Slice *, int64_t *);
extern float dot_buffers(const Slice *, const Slice *, int64_t *);

static void equal(float a, float b) {
    if (isnan(b)) assert(isnan(a));
    else assert(memcmp(&a, &b, sizeof a) == 0);
}

static float dot(Slice a, Slice b) {
    float s[4] = {0};
    for (uint64_t i = 0; i < a.len; ++i) {
        float p = a.data[i] * b.data[i];
        s[i % 4] += p;
    }
    return (s[0] + s[2]) + (s[1] + s[3]);
}

int main(void) {
    float aa[24], bb[24], oo[24];
    int64_t err = 0;
    Slice empty = {0};
    add_buffers(&empty, &empty, &empty, &err);
    assert(!err);
    equal(dot_buffers(&empty, &empty, &err), 0);
    assert(!err);
    for (uint64_t n = 0; n <= 17; ++n) {
        for (unsigned j = 0; j < 24; ++j) {
            aa[j] = (float)j * 0.25f;
            bb[j] = 3.0f - (float)j * 0.125f;
            oo[j] = -99;
        }
        Slice a = {aa + 1, n}, b = {bb + 1, n}, out = {oo + 1, n};
        float before_a[24], before_b[24];
        memcpy(before_a, aa, sizeof aa);
        memcpy(before_b, bb, sizeof bb);
        add_buffers(&a, &b, &out, &err);
        assert(!err);
        for (uint64_t i = 0; i < n; ++i) equal(out.data[i], a.data[i] + b.data[i]);
        equal(oo[0], -99);
        equal(oo[n + 1], -99);
        equal(dot_buffers(&a, &b, &err), dot(a, b));
        assert(!err && !memcmp(aa, before_a, sizeof aa) && !memcmp(bb, before_b, sizeof bb));
    }

    Array8 fixed = {aa + 1}, dest = {oo + 1};
    Slice a = {fixed.data, 8}, out = {dest.data, 8};
    assert(buffer_len(&fixed) == 8 && alias_len(&fixed) == 8);
    uint64_t starts[] = {0, 1, 4, 5, 7, 8, 9, UINT64_MAX, UINT64_MAX-1, UINT64_MAX-2, UINT64_MAX-3};
    F4 value = {7, 8, 9, 10};
    for (unsigned k = 0; k < sizeof starts / sizeof starts[0]; ++k) {
        uint64_t i = starts[k];
        int fits = i <= 4;
        err = 0;
        F4 got = forward_load(&a, i, &err);
        assert(err == !fits);
        if (fits) assert(!memcmp(&got, a.data + i, sizeof got));
        for (unsigned j = 0; j < 24; ++j) oo[j] = -99;
        float before[24];
        memcpy(before, oo, sizeof oo);
        err = 0;
        store4_checked(&out, i, value, &err);
        assert(err == !fits);
        if (fits) memcpy(before + 1 + i, &value, sizeof value);
        assert(!memcmp(before, oo, sizeof oo));
        err = 0;
        float scalar = read_checked(&fixed, i, &err);
        assert(err == (i >= 8));
        if (i < 8) equal(scalar, a.data[i]);
        err = 0;
        write_checked(&dest, i, 23, &err);
        assert(err == (i >= 8));
        if (i < 8) before[1 + i] = 23;
        assert(!memcmp(before, oo, sizeof oo));
    }
    err = 0;
    equal(lane_checked(&a, 1, &err), a.data[3]);
    assert(!err);
    lane_checked(&empty, 0, &err);
    assert(err == 1);
    err = 0;
    load4_checked(&empty, 0, &err);
    assert(err == 1);
    err = 0;
    store4_checked(&empty, UINT64_MAX, value, &err);
    assert(err == 1);

    const uint32_t bits[] = {0x7f800001u, 0xffc12345u, 0x80000000u, 1u};
    memcpy(a.data, bits, sizeof bits);
    err = 0;
    F4 raw = load4_checked(&a, 0, &err);
    assert(!err && !memcmp(&raw, bits, sizeof bits));
    store4_checked(&out, 1, raw, &err);
    assert(!err && !memcmp(out.data + 1, bits, sizeof bits));
    float single = read_checked(&fixed, 0, &err);
    assert(!err && !memcmp(&single, bits, 4));
    write_checked(&dest, 7, a.data[1], &err);
    assert(!err && !memcmp(dest.data + 7, bits + 1, 4));
    float cancel[] = {1e20f, 1, -1e20f, 3, 0}, ones[] = {1, 1, 1, 1, 1};
    Slice c = {cancel, 5}, one = {ones, 5};
    equal(dot_buffers(&c, &one, &err), 4);
    assert(!err);

    // A failed operation preserves writes from earlier complete chunks.
    for (unsigned j = 0; j < 24; ++j) { aa[j] = (float)j; bb[j] = 1; oo[j] = -99; }
    Slice long_a = {aa + 1, 9}, short_b = {bb + 1, 4}, long_out = {oo + 1, 9};
    add_buffers(&long_a, &short_b, &long_out, &err);
    assert(err == 1);
    for (unsigned j = 0; j < 9; ++j) equal(long_out.data[j], j < 4 ? long_a.data[j] + 1 : -99);
    long_a.len = 5;
    err = 0;
    add_buffers(&long_a, &short_b, &long_out, &err);
    assert(err == 1 && long_out.data[4] == -99);
    err = 0;
    dot_buffers(&long_a, &short_b, &err);
    assert(err == 1);
    Slice b = {bb + 1, 9};
    long_a.len = 9;
    long_out.len = 6;
    for (unsigned j = 0; j < 24; ++j) oo[j] = -99;
    err = 0;
    add_buffers(&long_a, &b, &long_out, &err);
    assert(err == 1 && oo[5] == -99 && oo[6] == -99);
    err = 0;
    increment_checked(&fixed, 1, &err);
    assert(!err && fixed.data[1] == 3);
    increment_checked(&fixed, 8, &err);
    assert(err == 1 && aa[9] == 9);

    // Aliased descriptors must preserve source-order snapshots.
    float old[9];
    memcpy(old, long_a.data, sizeof old);
    err = 0;
    add_buffers(&long_a, &b, &long_a, &err);
    assert(!err);
    for (unsigned j = 0; j < 9; ++j) equal(long_a.data[j], old[j] + 1);
    float overlap[12], expected[12], first[4];
    for (unsigned j = 0; j < 12; ++j) overlap[j] = expected[j] = (float)j;
    for (unsigned j = 0; j < 4; ++j) first[j] = expected[j] + 1;
    memcpy(expected + 1, first, sizeof first);
    for (unsigned j = 4; j < 7; ++j) expected[j + 1] = expected[j] + 1;
    Slice source = {overlap, 7}, shifted = {overlap + 1, 7};
    add_buffers(&source, &b, &shifted, &err);
    assert(!err && !memcmp(overlap, expected, sizeof overlap));
    return 0;
}
