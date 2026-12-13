#include <assert.h>
#include <stdint.h>

typedef struct { uint16_t tag; } Kind;
typedef struct {
    uint8_t tag;
    union { void *align; int64_t n; } data;
} Small;
typedef struct {
    uint8_t tag;
    union {
        void *align;
        int64_t n;
        struct { char *data; uint64_t len, cap; } str;
    } data;
} Value;

extern Kind make_kind(void);
extern int64_t score_kind(Kind);
extern Small make_small(int64_t);
extern int64_t score_small(Small);
extern Value make_value(int64_t);
extern int64_t score_value(Value);
extern int64_t enum_ownership_probe(void);

int main(void) {
    assert(make_kind().tag == 511);
    assert(score_kind((Kind){9}) == 2);
    assert(score_small(make_small(-901)) == -901);
    assert(score_value(make_value(0x7000000000000011LL)) == 0x7000000000000011LL);
    for (int i = 0; i < 32; ++i) assert(enum_ownership_probe() == 7);
    return 0;
}
