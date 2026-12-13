// ext.c uses the large-file ABI. Let libc supply the real entries of
// the one-file fixture, then replace EOF with EIO. The dirent stays
// opaque: link_c's preincluded header has already selected feature macros.
//
// libc's readdir64 comes from libc's own handle, not RTLD_NEXT: glibc
// before 2.34 declares RTLD_NEXT only under _GNU_SOURCE, which the
// preincluded header does not select, so the pinned linux sysroots (#504)
// rejected it (CI run 3432). dlopen and RTLD_LAZY are POSIX.
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <stdlib.h>

struct dirent64 *readdir64(DIR *dir) {
    static struct dirent64 *(*read_entry)(DIR *);
    if (!read_entry) {
        void *libc = dlopen("libc.so.6", RTLD_LAZY);
        if (!libc) abort();
        read_entry = (struct dirent64 *(*)(DIR *))dlsym(libc, "readdir64");
        if (!read_entry) abort();
    }
    errno = 0;
    struct dirent64 *entry = read_entry(dir);
    if (!entry && !errno) errno = EIO;
    return entry;
}
