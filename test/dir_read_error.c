// ext.c uses the large-file ABI. Let libc supply the real entries of
// the one-file fixture, then replace EOF with EIO. The dirent stays
// opaque: link_c's preincluded header has already selected feature macros.
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <stdlib.h>

struct dirent64 *readdir64(DIR *dir) {
    struct dirent64 *(*read_entry)(DIR *) = dlsym(RTLD_NEXT, "readdir64");
    if (!read_entry) abort();
    errno = 0;
    struct dirent64 *entry = read_entry(dir);
    if (!entry && !errno) errno = EIO;
    return entry;
}
