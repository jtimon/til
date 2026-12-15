#include <assert.h>
#include <dlfcn.h>
#include <stdint.h>
int main(void) { for (int i = 0; i < 16; ++i) {
    void *lib = dlopen("./gen/lib/libglobal_storage.so", RTLD_NOW | RTLD_LOCAL); assert(lib);
    int64_t (*sample)(void) = dlsym(lib, "sample"); assert(sample);
    assert(sample() == -4 && sample() == -2);
    assert(dlclose(lib) == 0);
} return 0; }
