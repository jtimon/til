#include <assert.h>
#include <stdint.h>
extern int64_t link_probe(void);
int main(void) { assert(link_probe() == 21); return 0; }
