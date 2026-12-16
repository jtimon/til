#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
typedef struct {char *data;uint64_t count,cap;} Text;extern Text render(bool);
int main(void){Text a=render(true),b=render(false);assert(a.count==4 && b.count==5 && a.cap==UINT64_MAX-1 && b.cap==UINT64_MAX-1);assert(!memcmp(a.data,"true",4) && !memcmp(b.data,"false",5));return 0;}
