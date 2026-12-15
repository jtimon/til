#include <stdint.h>
_Static_assert(sizeof(USize) == 8, "wrong runtime layout");
extern int64_t link_bias(int8_t);
int8_t link_bridge_update(int64_t *slot, int8_t delta) {
    *slot += link_bias(delta);
    return (int8_t)(delta - 1);
}
