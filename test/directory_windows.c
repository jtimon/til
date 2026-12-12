#include <windows.h>
#include <stdbool.h>

static HANDLE held;

bool hold_directory(const signed char *path) {
    // An attributes-only handle is exempt from delete-sharing checks.
    held = CreateFileA((const char *)path, GENERIC_READ,
                       FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                       FILE_FLAG_BACKUP_SEMANTICS, NULL);
    return held != INVALID_HANDLE_VALUE;
}

bool release_directory(void) {
    return CloseHandle(held) != 0;
}
