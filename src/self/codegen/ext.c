// REM Before any header. On a 32-bit glibc target readdir, stat and the
// file offsets are otherwise the 32-bit ones, and readdir then stops with
// EOVERFLOW at the first entry whose inode or directory offset does not
// fit, which is every entry on ext4 under qemu-user. File.remove_tree then
// left the directory full and failed with "Directory not empty" (issue
// #472, CI run 3341: til for linux-arm32 as a host). A 64-bit target and
// the other C libraries ignore the macro.
#define _FILE_OFFSET_BITS 64
#ifndef TIL_LIBRARY_BUILD
#include "../../../boot/til_forward.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <time.h>
#include <limits.h>
#include <stdint.h>
#include <errno.h>
#include <math.h>
#include <fenv.h>
#include <locale.h>
#include <fcntl.h>
#if defined(__linux__)
#include <linux/kcmp.h>
#include <sys/syscall.h>
#include <sys/mman.h>
#endif

/* A shared runtime cannot retain relocations to one generated library's
 * CAP globals. These are ABI constants, already emitted as TIL_CAP_* in
 * generated C, so keep ext.c's copies local and value-identical. */
#undef CAP_LIT
#undef CAP_VIEW
#define CAP_LIT ((USize)-1)
#define CAP_VIEW ((USize)-2)

/* #442: MLIR still stamps its program-specific runtime. C executables
 * carry the marker in the generated C so they can share this object. */
#ifdef TIL_BUILD_STAMP
#define TIL_BUILD_STAMP_STR2(x) #x
#define TIL_BUILD_STAMP_STR(x) TIL_BUILD_STAMP_STR2(x)
__attribute__((used)) const char til_build_stamp[] = "til-build-stamp:" TIL_BUILD_STAMP_STR(TIL_BUILD_STAMP) ";";
#endif

#ifdef __APPLE__
#include <mach-o/dyld.h>
// The process environment (ccmd_env's child block). macOS does not
// export `environ` itself; _NSGetEnviron() is its documented address.
#include <crt_externs.h>
#define TIL_ENVIRON (*_NSGetEnviron())
#elif !defined(_WIN32) && !defined(__EMSCRIPTEN__)
extern char **environ;
#define TIL_ENVIRON environ
#endif

#ifdef _WIN32
#define TIL_DUP _dup
#define TIL_DUP2 _dup2
#define TIL_CLOSE _close
#define TIL_OPEN _open
#define TIL_FILENO _fileno
#define TIL_O_WRONLY _O_WRONLY
#define TIL_O_CREAT _O_CREAT
#define TIL_O_TRUNC _O_TRUNC
#define TIL_O_BINARY _O_BINARY
// fseek/ftell take and return `long`, which is 32-bit on Windows even in
// 64-bit builds, so a cursor past 2GB truncates silently. The 64-bit
// variants take the same arguments til already passes as I64.
#define TIL_FSEEK _fseeki64
#define TIL_FTELL _ftelli64
#else
#define TIL_DUP dup
#define TIL_DUP2 dup2
#define TIL_CLOSE close
#define TIL_OPEN open
#define TIL_FILENO fileno
#define TIL_O_WRONLY O_WRONLY
#define TIL_O_CREAT O_CREAT
#define TIL_O_TRUNC O_TRUNC
#define TIL_O_BINARY 0
// fseeko/ftello carry off_t rather than long: 64-bit wherever the host is.
#define TIL_FSEEK fseeko
#define TIL_FTELL ftello
#endif

static int stdio_capture_stdout_fd = -1;
static int stdio_capture_stderr_fd = -1;
static char *stdio_capture_path = NULL;
static int stdio_capture_atexit_armed = 0;

// #474: code mappings are native OS resources, never cage allocations. The
// til-side module owner pairs every successful map with one checked unmap.
I32 fasm_jit_map(UPtr bytes, UPtr *address) {
#if defined(__linux__) && defined(__x86_64__)
    void *mapped = mmap(NULL, (size_t)bytes, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mapped == MAP_FAILED) return errno;
    *address = (UPtr)(uintptr_t)mapped;
    return 0;
#else
    (void)bytes; (void)address;
    return ENOSYS;
#endif
}

I32 fasm_jit_seal(const void *address, UPtr bytes) {
#if defined(__linux__) && defined(__x86_64__)
    __builtin___clear_cache((char *)address, (char *)address + bytes);
    if (mprotect((void *)address, (size_t)bytes, PROT_READ | PROT_EXEC) != 0) return errno;
    return 0;
#else
    (void)address; (void)bytes;
    return ENOSYS;
#endif
}

I32 fasm_jit_unmap(const void *address, UPtr bytes) {
#if defined(__linux__) && defined(__x86_64__)
    if (munmap((void *)address, (size_t)bytes) != 0) return errno;
    return 0;
#else
    (void)address; (void)bytes;
    return ENOSYS;
#endif
}

#if defined(__linux__) && defined(__x86_64__)
static void fasm_jit_abi_fail(void) __attribute__((used, noreturn));
static void fasm_jit_abi_fail(void) {
    fputs("FASM JIT: callee-saved register corrupted\n", stderr);
    abort();
}

// Exact SysV I64(I64,I64) entry, with all six callee-saved registers checked.
// An assembly boundary also avoids function-type sanitizers reading metadata
// BEFORE an entry in a freshly mapped page. Emitted code is not instrumented.
#define TIL_JIT_SYMBOL_TEXT2(name) #name
#define TIL_JIT_SYMBOL_TEXT(name) TIL_JIT_SYMBOL_TEXT2(name)
__asm__(
    ".text\n"
    ".globl " TIL_JIT_SYMBOL_TEXT(fasm_jit_call_i64_2) "\n"
    ".type " TIL_JIT_SYMBOL_TEXT(fasm_jit_call_i64_2) ",@function\n"
    TIL_JIT_SYMBOL_TEXT(fasm_jit_call_i64_2) ":\n"
    "push %rbp\n push %rbx\n push %r12\n push %r13\n push %r14\n push %r15\n"
    "sub $24,%rsp\n"
    "mov %rdi,(%rsp)\n mov %rsi,%rdi\n mov %rdx,%rsi\n"
    "mov $0x1729,%ebp\n mov $0x273a,%ebx\n mov $0x374b,%r12d\n"
    "mov $0x475c,%r13d\n mov $0x576d,%r14d\n mov $0x677e,%r15d\n"
    "call *(%rsp)\n"
    "cmp $0x1729,%rbp\n jne .Lfasm_jit_bad_abi\n"
    "cmp $0x273a,%rbx\n jne .Lfasm_jit_bad_abi\n"
    "cmp $0x374b,%r12\n jne .Lfasm_jit_bad_abi\n"
    "cmp $0x475c,%r13\n jne .Lfasm_jit_bad_abi\n"
    "cmp $0x576d,%r14\n jne .Lfasm_jit_bad_abi\n"
    "cmp $0x677e,%r15\n jne .Lfasm_jit_bad_abi\n"
    "add $24,%rsp\n"
    "pop %r15\n pop %r14\n pop %r13\n pop %r12\n pop %rbx\n pop %rbp\n ret\n"
    ".Lfasm_jit_bad_abi:\n"
    "add $24,%rsp\n"
    "pop %r15\n pop %r14\n pop %r13\n pop %r12\n pop %rbx\n pop %rbp\n"
    "jmp " TIL_JIT_SYMBOL_TEXT(fasm_jit_abi_fail) "\n"
    ".size " TIL_JIT_SYMBOL_TEXT(fasm_jit_call_i64_2) ",.-" TIL_JIT_SYMBOL_TEXT(fasm_jit_call_i64_2) "\n"
);
#undef TIL_JIT_SYMBOL_TEXT
#undef TIL_JIT_SYMBOL_TEXT2
#else
I64 fasm_jit_call_i64_2(const void *address, I64 a, I64 b) {
    (void)address; (void)a; (void)b;
    fputs("FASM JIT: native calls require Linux x64\n", stderr);
    exit(1);
}
#endif

// #346: ext.c's exported functions retain their pointer-return ABI across
// bootstrap generations, while ordinary til Str.clone now returns a value.
// Keep this boundary self-contained instead of compiling ext.c against either
// generation's Str_clone prototype: ext_str_box_bytes builds the returned box
// straight from C bytes, which may be a stack buffer, a literal or a C
// library's string. (A Str view of those, cloned, could not be stored under
// TIL_CPTR32 -- issue #313 -- whose own fields are cage offsets.) The empty
// Str is a view of "" natively and NULL in the cage.
static Str *ext_str_box_bytes(const char *bytes, size_t n) {
    Str *out = malloc(sizeof(Str));
    out->count = (USize)n;
    if (n == 0) {
#ifdef TIL_CPTR32
        TIL_OWN_SET(out->c_str, NULL);
#else
        out->c_str = (I8 *)"";
#endif
        out->cap = CAP_VIEW;
        return out;
    }
    I8 *data = malloc(n + 1);
    memcpy(data, bytes, n);
    data[n] = '\0';
    TIL_OWN_SET(out->c_str, data);
    out->cap = (USize)n;
    return out;
}

static void stdio_capture_fail(const char *op) {
    perror(op);
    exit(1);
}


#ifdef _WIN32
// winnt.h declares 'TokenType' as an enum constant inside
// TOKEN_INFORMATION_CLASS, which collides with our 'TokenType' typedef from
// boot/til_forward.h. ext.c never references the Windows token enum, so rename it
// via the preprocessor for the duration of the Windows headers.
// wingdi.h declares a 'Rectangle' GDI function, which collides with our
// 'Rectangle' struct (from the raylib bindings) in boot/til_forward.h.
// ext.c never calls the GDI function, so rename it the same way.
#define TokenType _WinTokenType_Conflict
#define Rectangle _WinRectangle_Conflict
#include <windows.h>
#undef TokenType
#undef Rectangle
#include <direct.h>
#include <io.h>
#include <psapi.h>
#include <sys/stat.h>
#ifndef PATH_MAX
#define PATH_MAX MAX_PATH
#endif
#else
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#ifndef __EMSCRIPTEN__
#include <sys/wait.h>
#include <sys/resource.h>
#include <spawn.h>
#include <dlfcn.h>
#ifdef __linux__
#include <elf.h>
#endif
// REPL line editor (issue #332): raw mode, the ESC follow-up timeout,
// the window size, and the cleanup signals.
#include <termios.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <signal.h>
// RTLD_DEFAULT is a GNU/Darwin extension the header only exposes at the right
// feature level: glibc hides it without _GNU_SOURCE and some cross toolchains
// targeting linux do not expose it, while macOS gates it behind __DARWIN_C_FULL.
// ext.c deliberately avoids _GNU_SOURCE (see the dladdr lookup below), so supply
// the platform-correct value when the header did not (glibc/musl: 0, macOS: -2).
#ifndef RTLD_DEFAULT
#  ifdef __APPLE__
#    define RTLD_DEFAULT ((void *)-2)
#  else
#    define RTLD_DEFAULT ((void *)0)
#  endif
#endif
#endif
#endif

#ifdef TIL_ANDROID_GUI
// APK builds redirect InitWindow here, leaving the raylib archive unchanged.
// Legacy Android Back events must reach NativeActivity's default handler:
// raylib consumes them without requesting activity destruction.
#undef InitWindow
#include <android_native_app_glue.h>
#include <android/log.h>
#include <EGL/egl.h>
extern void InitWindow(int width, int height, const char *title);
extern bool IsWindowReady(void);
extern struct android_app *GetAndroidApp(void);

static int32_t (*til_android_raylib_input)(struct android_app *, AInputEvent *);
static void (*til_android_raylib_command)(struct android_app *, int32_t);
static __thread bool til_android_initializing_window;
static EGLDisplay til_android_display;
static EGLContext til_android_context;
static EGLConfig til_android_config;
// No GUI activity is registered on other threads, before initialization, or
// after its final poll. API 28 uses the runtime's existing emulated TLS.
static __thread struct android_app *til_android_poll_app;

static void til_android_egl_fail(const char *operation) {
    __android_log_print(ANDROID_LOG_FATAL, "til", "Android GUI %s failed (EGL error 0x%x)", operation, eglGetError());
    exit(1);
}

// Linker interposition belongs to the application, not the upstream archive.
// The ABI spellings are fixed by --wrap; C identifiers stay descriptive.
extern EGLBoolean EGLAPIENTRY til_android_real_choose_config(EGLDisplay display, const EGLint *attributes,
    EGLConfig *configs, EGLint capacity, EGLint *count) __asm__("__real_eglChooseConfig");
EGLBoolean EGLAPIENTRY til_android_choose_config(EGLDisplay display, const EGLint *attributes,
    EGLConfig *configs, EGLint capacity, EGLint *count) __asm__("__wrap_eglChooseConfig");
extern int til_android_real_poll_once(int timeout, int *fd, int *events, void **data) __asm__("__real_ALooper_pollOnce");
int til_android_poll_once(int timeout, int *fd, int *events, void **data) __asm__("__wrap_ALooper_pollOnce");

int til_android_poll_once(int timeout, int *fd, int *events, void **data) {
    // Destruction has completed event delivery for this GUI activity. Its
    // loop must return to CloseWindow rather than wait again while paused.
    // Timeout ends the ordinary poll loop without inventing an input event.
    if (til_android_poll_app != NULL && til_android_poll_app->destroyRequested) {
        til_android_poll_app = NULL;
        return ALOOPER_POLL_TIMEOUT;
    }
    return til_android_real_poll_once(timeout, fd, events, data);
}

EGLBoolean EGLAPIENTRY til_android_choose_config(EGLDisplay display, const EGLint *attributes,
    EGLConfig *configs, EGLint capacity, EGLint *count) {
    // Calls outside the primary window's initialization retain EGL's normal
    // contract; raylib's initialization supplies an attribute list and outputs.
    if (!til_android_initializing_window) return til_android_real_choose_config(display, attributes, configs, capacity, count);
    int size = 0;
    while (attributes[size] != EGL_NONE) size += 2;
    EGLint augmented[size + 3];
    bool surface_type = false;
    for (int i = 0; i < size; i += 2) {
        augmented[i] = attributes[i];
        augmented[i + 1] = attributes[i + 1];
        if (attributes[i] == EGL_SURFACE_TYPE) {
            augmented[i + 1] |= EGL_PBUFFER_BIT;
            surface_type = true;
        }
    }
    if (!surface_type) {
        augmented[size++] = EGL_SURFACE_TYPE;
        augmented[size++] = EGL_WINDOW_BIT | EGL_PBUFFER_BIT;
    }
    augmented[size] = EGL_NONE;
    EGLBoolean result = til_android_real_choose_config(display, augmented, configs, capacity, count);
    if (result != EGL_TRUE || *count == 0) til_android_egl_fail("window/pbuffer configuration");
    return result;
}

static void til_android_command(struct android_app *app, int32_t command) {
    til_android_raylib_command(app, command);
    // A program may already have called CloseWindow before finishing its
    // activity. Only a live window still owns GL resources to unload.
    if (command == APP_CMD_DESTROY && IsWindowReady()) {
        const EGLint attributes[] = { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
        EGLSurface surface = eglCreatePbufferSurface(til_android_display, til_android_config, attributes);
        if (surface == EGL_NO_SURFACE) til_android_egl_fail("cleanup surface creation");
        if (!eglMakeCurrent(til_android_display, surface, surface, til_android_context)) til_android_egl_fail("cleanup context binding");
        // EGL defers deletion of a current surface until it is unbound.
        // CloseWindow can unload GL objects, then ClosePlatform unbinds and
        // releases it before destroying the context/display. No extra owner
        // or downstream raylib surface-field patch is required.
        if (!eglDestroySurface(til_android_display, surface)) til_android_egl_fail("cleanup surface release");
        __android_log_print(ANDROID_LOG_DEBUG, "til", "Android GUI cleanup context restored");
    }
}

static int32_t til_android_input(struct android_app *app, AInputEvent *event) {
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY &&
            AKeyEvent_getKeyCode(event) == AKEYCODE_BACK) return 0;
    return til_android_raylib_input(app, event);
}

void til_android_init_window(int width, int height, const char *title) {
    struct android_app *app = GetAndroidApp();
    til_android_poll_app = app;
    til_android_initializing_window = true;
    InitWindow(width, height, title);
    til_android_initializing_window = false;
    til_android_raylib_input = app->onInputEvent;
    app->onInputEvent = til_android_input;
    // Failed initialization is part of InitWindow's contract. There is no
    // GL ownership to capture until the platform reports a ready window.
    if (IsWindowReady()) {
        til_android_display = eglGetCurrentDisplay();
        til_android_context = eglGetCurrentContext();
        EGLint id, count;
        if (!eglQueryContext(til_android_display, til_android_context, EGL_CONFIG_ID, &id)) til_android_egl_fail("context configuration query");
        const EGLint attributes[] = { EGL_CONFIG_ID, id, EGL_NONE };
        if (!til_android_real_choose_config(til_android_display, attributes, &til_android_config, 1, &count) || count != 1) {
            til_android_egl_fail("context configuration lookup");
        }
        til_android_raylib_command = app->onAppCmd;
        app->onAppCmd = til_android_command;
    }
}
#endif

// Every Windows build is the pinned llvm-mingw's (make.til
// LLVM_MINGW_RELEASE, on every host; issue #483), which has the universal C
// runtime only. The msvcrt that Ubuntu's and older MinGW gccs default to is
// not supported: til's runtime and the vendored archives are all UCRT, and
// a program mixing the two runtimes does not load on real Windows.
#if defined(_WIN32) && !defined(_UCRT)
#error "til's Windows runtime needs the universal C runtime: compile with the pinned llvm-mingw (bin/make llvm_mingw, then vendor/llvm-mingw/bin first on PATH)"
#endif

#ifdef _WIN32
static HMODULE ffi_handle;
#elif defined(__EMSCRIPTEN__)
#else
static void *ffi_handle;
#endif

#ifdef TIL_CPTR32
// ---------------------------------------------------------------------------
// Issue #313: the pointer-compression cage (ext.h routes malloc, calloc,
// realloc and free here).
//
// One reservation of 4GB holds every til allocation, so a pointer into the
// cage -- the start of a block or any byte inside it, as a Str view is -- is
// a 32-bit byte offset from the base (ext.h's TIL_OWN_GET / TIL_OWN_SET).
// The first TIL_CAGE_META_PAGES pages hold the allocator's bookkeeping and
// are never handed out, so offset 0 can stand for NULL; the last page is
// never handed out either, so a one-past-the-end pointer of the highest
// block still encodes. 4GB is a hard per-process heap cap.
//
// ONE cage per process. An offset means nothing without its base, and a
// process can hold several copies of this file: a program's own, plus the
// shared runtime of every mode-lib library it loads (a TilVm plugin, a
// library-namespaced .so), and those copies exchange Str/Vec/... values. So
// the base lives in a process-wide slot: the executable's til_cage_base. A
// program's copy keeps that plain name (programs are not namespaced); a
// library runtime's copy is renamed per library like the rest of its
// symbols, so a process holds at most ONE definition of the plain name and
// the copies never clash (ASAN's ODR check rejected two plain definitions).
// Attaching looks the plain name up across every loaded image --
// dlsym(RTLD_DEFAULT), which finds the executable since every til program
// links -rdynamic; a module walk on Windows -- reserves the cage if the slot
// is still empty, and caches the base in this copy's own variable. A copy
// with no til executable around it (a .so a foreign host loaded, say
// Python's ctypes) finds nothing and uses its own slot, which is right:
// nothing can hand it a pointer from another cage. The bookkeeping
// (TilCageState) sits inside the cage, at the base, so every copy that
// shares the base shares the allocator; its magic word rejects a cage laid
// out by another til revision's allocator instead of corrupting it.
//
// The reservation is inaccessible until the allocator reaches it, then it is
// committed in TIL_CAGE_COMMIT_STEP steps. Memory is carved into 64KB pages.
// A page holds blocks of one small size class (<= 32KB), carved by a
// per-class bump cursor and recycled through a per-class free list; small
// pages are never returned. A larger request takes a run of whole pages (a
// span). A freed span gives its memory back to the OS, is coalesced with its
// free neighbours (or with the unused top) and is reused first-fit. The
// page map is the only metadata: no header precedes a block.
//
// A request the cage cannot satisfy panics: falling back to libc would hand
// out a pointer that cannot be compressed, so the cap is a hard per-process
// limit and these functions never return NULL. free of a pointer the cage
// did not hand out panics too: that is the audit that finds foreign buffers
// reaching til's ownership. til programs are single-threaded, so there is no
// lock. ASAN cannot see a custom allocator, so the cage poisons every byte it
// has not handed out: overflows past a block, use after free and reads of
// uncarved memory still fault. Nor can LeakSanitizer see it: it knows only
// libc's chunks, so a leaked til object would go unreported. The cage keeps
// its own live count (block bytes handed out and not freed; the copies of
// string literals counted apart, since they live as long as the process),
// and in an ASAN build the copy that owns the cage reports, when the process
// exits, the live blocks nothing reaches any more -- the same conservative
// reachability LeakSanitizer applies, the same exit status, silenced by the
// same detect_leaks=0 (til_cage_leak_report). --prof's byte accounting (TIL_PROF_ALLOC) is
// charged here, since the -Wl,--wrap'd libc entry points are never reached;
// the allocator's own functions stay out of the instrumented set, as libc's
// malloc was.
// ---------------------------------------------------------------------------
#ifndef _WIN32
#include <sys/mman.h>
#endif
#if defined(__SANITIZE_ADDRESS__)
#define TIL_CAGE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define TIL_CAGE_ASAN 1
#endif
#endif
#ifdef TIL_CAGE_ASAN
#include <sanitizer/asan_interface.h>
#define TIL_CAGE_POISON(p, n) ASAN_POISON_MEMORY_REGION((p), (n))
#define TIL_CAGE_UNPOISON(p, n) ASAN_UNPOISON_MEMORY_REGION((p), (n))
#else
// The shadow belongs to the cage, not to the copy of this file that touches
// it: a copy built without ASAN shares the cage of an ASAN process (an ASAN
// interpreter loading a non-ASAN library's runtime), and a block it hands
// out still poisoned faults the instrumented copy's first access. So it
// keeps the shadow through the sanitizer's own entry points, which
// til_cage_attach looks up in the process; NULL -- no ASAN runtime loaded,
// nobody reads the shadow -- is the ordinary case.
typedef void (*TilCageShadowFn)(void const volatile *, size_t);
static TilCageShadowFn til_cage_poison_fn;
static TilCageShadowFn til_cage_unpoison_fn;
#define TIL_CAGE_POISON(p, n) (til_cage_poison_fn ? til_cage_poison_fn((p), (n)) : (void)0)
#define TIL_CAGE_UNPOISON(p, n) (til_cage_unpoison_fn ? til_cage_unpoison_fn((p), (n)) : (void)0)
#endif
#define TIL_CAGE_FN __attribute__((no_instrument_function))
#ifdef TIL_PROF_ALLOC
static void til_prof_charge(unsigned long long bytes) TIL_CAGE_FN;
#define TIL_CAGE_CHARGE(n) til_prof_charge((unsigned long long)(n))
#else
#define TIL_CAGE_CHARGE(n) ((void)(n))
#endif

#define TIL_CAGE_BYTES ((UPtr)1 << 32)
#define TIL_CAGE_PAGE_SHIFT 16
#define TIL_CAGE_PAGE ((UPtr)1 << TIL_CAGE_PAGE_SHIFT)
#define TIL_CAGE_PAGES (TIL_CAGE_BYTES >> TIL_CAGE_PAGE_SHIFT)
#define TIL_CAGE_COMMIT_STEP ((UPtr)1 << 21)
#define TIL_CAGE_SMALL_MAX 32768
#define TIL_CAGE_CLASSES 44
// The bookkeeping pages at the base: never handed out.
#define TIL_CAGE_META_PAGES ((UPtr)8)
// Pages that can be handed out: all but the bookkeeping and the last page.
#define TIL_CAGE_USABLE_PAGES (TIL_CAGE_PAGES - 1)
// "tilcage2": the layout of TilCageState and of the page map. Bump it with
// any change to either, so copies of this allocator from two til revisions
// in one process refuse to share a cage instead of corrupting it.
#define TIL_CAGE_MAGIC 0x74696c6361676532ULL
// Page kinds. 1..TIL_CAGE_CLASSES: a small page of class (kind - 1).
#define TIL_CAGE_UNUSED 0     // at or above the top: never handed out
#define TIL_CAGE_SPAN 0xFF    // first page of an allocated span
#define TIL_CAGE_FREE 0xFE    // first or last page of a free span
#define TIL_CAGE_INNER 0xFD   // any other page of a span, allocated or free

typedef struct TilCageSpan {
    struct TilCageSpan *prev;
    struct TilCageSpan *next;
} TilCageSpan;

typedef struct {
    U64 magic;
    UPtr top;          // first page that was never handed out
    UPtr committed;    // bytes from the base that are read/write
    UPtr live_bytes;   // block bytes handed out and not yet freed
    UPtr live_allocs;  // blocks handed out and not yet freed
    UPtr lit_bytes;    // of those, the literal copies (til_cage_lit): process-lifetime
    UPtr lit_allocs;
    TilCageSpan *free_spans;
    void *free_list[TIL_CAGE_CLASSES];
    U8 *cursor[TIL_CAGE_CLASSES];
    U8 *cursor_end[TIL_CAGE_CLASSES];
    U8 kind[TIL_CAGE_PAGES];
    U32 span_len[TIL_CAGE_PAGES];  // pages, at span head (and free-span tail)
} TilCageState;
_Static_assert(sizeof(TilCageState) <= TIL_CAGE_META_PAGES * TIL_CAGE_PAGE,
    "the cage's bookkeeping must fit its reserved pages");

static const U32 til_cage_class_size[TIL_CAGE_CLASSES] = {
    16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240, 256,
    320, 384, 448, 512, 640, 768, 896, 1024, 1280, 1536, 1792, 2048,
    2560, 3072, 3584, 4096, 5120, 6144, 7168, 8192,
    10240, 12288, 14336, 16384, 20480, 24576, 28672, 32768,
};

// This copy's base (the process-wide slot itself in the executable's copy,
// see above): NULL until attached, then the cage's base, where the
// bookkeeping starts.
U8 *til_cage_base;
static TilCageState *til_cage;

static void til_cage_die(const char *what, const void *ptr) __attribute__((noreturn)) TIL_CAGE_FN;
static void til_cage_die(const char *what, const void *ptr) {
    fflush(stdout);
    fprintf(stderr, "til: allocation cage: %s (%p)\n", what, ptr);
    exit(1);
}

static void til_cage_commit_range(U8 *from, UPtr len) TIL_CAGE_FN;
static void til_cage_commit_range(U8 *from, UPtr len) {
#ifdef _WIN32
    if (!VirtualAlloc(from, len, MEM_COMMIT, PAGE_READWRITE)) til_cage_die("cannot commit memory", from);
#else
    if (mprotect(from, len, PROT_READ | PROT_WRITE) != 0) til_cage_die("cannot commit memory", from);
#endif
    TIL_CAGE_POISON(from, len);
}

// Reserve a fresh cage and lay out its bookkeeping.
static U8 *til_cage_reserve(void) TIL_CAGE_FN;
static U8 *til_cage_reserve(void) {
    U8 *base;
#ifdef _WIN32
    base = VirtualAlloc(NULL, TIL_CAGE_BYTES, MEM_RESERVE, PAGE_NOACCESS);
    if (!base) til_cage_die("cannot reserve 4GB of address space", NULL);
#else
    int flags = MAP_PRIVATE | MAP_ANONYMOUS;
#ifdef MAP_NORESERVE
    flags |= MAP_NORESERVE;
#endif
    void *m = mmap(NULL, TIL_CAGE_BYTES, PROT_NONE, flags, -1, 0);
    if (m == MAP_FAILED) til_cage_die("cannot reserve 4GB of address space", NULL);
    base = m;
#endif
    UPtr committed = ((TIL_CAGE_META_PAGES << TIL_CAGE_PAGE_SHIFT) + TIL_CAGE_COMMIT_STEP - 1)
        & ~(TIL_CAGE_COMMIT_STEP - 1);
    til_cage_commit_range(base, committed);
    TilCageState *s = (TilCageState *)base;
    TIL_CAGE_UNPOISON(s, sizeof(*s));
    s->magic = TIL_CAGE_MAGIC;
    s->top = TIL_CAGE_META_PAGES;
    s->committed = committed;
    return base;
}

// The process-wide slot: the plain til_cage_base of the image that exports
// it (the executable, for a til program), else this copy's own.
static U8 **til_cage_slot(void) TIL_CAGE_FN;
static U8 **til_cage_slot(void) {
#ifdef _WIN32
    HMODULE mods[256];
    DWORD needed = 0;
    if (EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &needed)) {
        DWORD count = needed / sizeof(HMODULE);
        if (count > 256) count = 256;
        for (DWORD i = 0; i < count; i++) {
            U8 **slot = (U8 **)GetProcAddress(mods[i], "til_cage_base");
            if (slot) return slot;
        }
    }
#else
    U8 **slot = (U8 **)dlsym(RTLD_DEFAULT, "til_cage_base");
    if (slot) return slot;
#endif
    return &til_cage_base;
}

#ifndef TIL_CAGE_ASAN
// A symbol of any image loaded in the process, NULL when none exports it:
// dlsym(RTLD_DEFAULT) on POSIX, every loaded module's export table on
// Windows (where llvm-mingw's libclang_rt.asan_dynamic exports the
// sanitizer's entry points).
static void *til_cage_process_symbol(const char *name) TIL_CAGE_FN;
static void *til_cage_process_symbol(const char *name) {
#ifdef _WIN32
    HMODULE mods[256];
    DWORD needed = 0;
    if (EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &needed)) {
        DWORD count = needed / sizeof(HMODULE);
        if (count > 256) count = 256;
        for (DWORD i = 0; i < count; i++) {
            FARPROC p = GetProcAddress(mods[i], name);
            if (p) return (void *)p;
        }
    }
    return NULL;
#else
    return dlsym(RTLD_DEFAULT, name);
#endif
}
#endif

static void til_cage_attach(void) TIL_CAGE_FN;
static void til_cage_attach(void) {
    // Keyed on this copy's own state pointer, not on til_cage_base: on ELF
    // hosts a shared runtime's til_cage_base reference binds to the
    // executable's variable, already set by the executable's own attach.
    if (til_cage != NULL) return;
    // REM On Windows too (CI run 3217: ffi_cage_shadow's use-after-poison in
    // a non-ASAN library's til_cage_lit, under the ASAN interpreter).
#ifndef TIL_CAGE_ASAN
    til_cage_poison_fn = (TilCageShadowFn)til_cage_process_symbol("__asan_poison_memory_region");
    til_cage_unpoison_fn = (TilCageShadowFn)til_cage_process_symbol("__asan_unpoison_memory_region");
#endif
    U8 **slot = til_cage_slot();
    if (*slot == NULL) *slot = til_cage_reserve();
    til_cage_base = *slot;
    til_cage = (TilCageState *)til_cage_base;
    if (til_cage->magic != TIL_CAGE_MAGIC) {
        til_cage_die("the process's cage was laid out by another til runtime", til_cage_base);
    }
}

// Attach when this image loads, so a copy can decode offsets another copy
// produced before it allocates anything itself.
static void til_cage_attach_at_load(void) __attribute__((constructor)) TIL_CAGE_FN;
static void til_cage_attach_at_load(void) {
    til_cage_attach();
}

static U8 *til_cage_page_addr(UPtr page) TIL_CAGE_FN;
static U8 *til_cage_page_addr(UPtr page) {
    return til_cage_base + (page << TIL_CAGE_PAGE_SHIFT);
}

static UPtr til_cage_page_of(const void *p) TIL_CAGE_FN;
static UPtr til_cage_page_of(const void *p) {
    return (UPtr)((const U8 *)p - til_cage_base) >> TIL_CAGE_PAGE_SHIFT;
}

static void til_cage_commit_to(UPtr end_page) TIL_CAGE_FN;
static void til_cage_commit_to(UPtr end_page) {
    UPtr need = end_page << TIL_CAGE_PAGE_SHIFT;
    if (need <= til_cage->committed) return;
    UPtr target = (need + TIL_CAGE_COMMIT_STEP - 1) & ~(TIL_CAGE_COMMIT_STEP - 1);
    til_cage_commit_range(til_cage_base + til_cage->committed, target - til_cage->committed);
    til_cage->committed = target;
}

// Give a free span's pages back to the OS; the reservation stays committed.
static void til_cage_discard(UPtr page, UPtr len) TIL_CAGE_FN;
static void til_cage_discard(UPtr page, UPtr len) {
    U8 *p = til_cage_page_addr(page);
    UPtr bytes = len << TIL_CAGE_PAGE_SHIFT;
#ifdef _WIN32
    VirtualAlloc(p, bytes, MEM_RESET, PAGE_READWRITE);
#else
    madvise(p, bytes, MADV_DONTNEED);
#endif
    TIL_CAGE_POISON(p, bytes);
}

static void til_cage_span_link(UPtr head, UPtr len) TIL_CAGE_FN;
static void til_cage_span_link(UPtr head, UPtr len) {
    TilCageSpan *s = (TilCageSpan *)til_cage_page_addr(head);
    TIL_CAGE_UNPOISON(s, sizeof(*s));
    s->prev = NULL;
    s->next = til_cage->free_spans;
    if (til_cage->free_spans) til_cage->free_spans->prev = s;
    til_cage->free_spans = s;
    til_cage->kind[head] = TIL_CAGE_FREE;
    til_cage->kind[head + len - 1] = TIL_CAGE_FREE;
    til_cage->span_len[head] = (U32)len;
    til_cage->span_len[head + len - 1] = (U32)len;
}

static void til_cage_span_unlink(UPtr head) TIL_CAGE_FN;
static void til_cage_span_unlink(UPtr head) {
    TilCageSpan *s = (TilCageSpan *)til_cage_page_addr(head);
    UPtr len = til_cage->span_len[head];
    if (s->prev) s->prev->next = s->next; else til_cage->free_spans = s->next;
    if (s->next) s->next->prev = s->prev;
    TIL_CAGE_POISON(s, sizeof(*s));
    til_cage->kind[head] = TIL_CAGE_INNER;
    til_cage->kind[head + len - 1] = TIL_CAGE_INNER;
}

// Release pages [page, page + len): merge with free neighbours, lower the
// top when the run reaches it, otherwise keep it as a free span.
static void til_cage_release(UPtr page, UPtr len) TIL_CAGE_FN;
static void til_cage_release(UPtr page, UPtr len) {
    til_cage_discard(page, len);
    if (page > TIL_CAGE_META_PAGES && til_cage->kind[page - 1] == TIL_CAGE_FREE) {
        UPtr left_len = til_cage->span_len[page - 1];
        UPtr left = page - left_len;
        til_cage_span_unlink(left);
        page = left;
        len += left_len;
    }
    UPtr end = page + len;
    if (end == til_cage->top) {
        for (UPtr i = page; i < end; i++) til_cage->kind[i] = TIL_CAGE_UNUSED;
        til_cage->top = page;
        return;
    }
    if (til_cage->kind[end] == TIL_CAGE_FREE) {
        UPtr right_len = til_cage->span_len[end];
        til_cage_span_unlink(end);
        len += right_len;
    }
    for (UPtr i = page; i < page + len; i++) til_cage->kind[i] = TIL_CAGE_INNER;
    til_cage_span_link(page, len);
}

// A run of n pages: the first free span that fits, else fresh pages at the
// top.
static UPtr til_cage_take_pages(UPtr n) TIL_CAGE_FN;
static UPtr til_cage_take_pages(UPtr n) {
    for (TilCageSpan *s = til_cage->free_spans; s; s = s->next) {
        UPtr head = til_cage_page_of(s);
        UPtr len = til_cage->span_len[head];
        if (len < n) continue;
        til_cage_span_unlink(head);
        if (len > n) til_cage_span_link(head + n, len - n);
        return head;
    }
    if (n > TIL_CAGE_USABLE_PAGES - til_cage->top) til_cage_die("cage exhausted (4GB)", NULL);
    UPtr head = til_cage->top;
    til_cage->top += n;
    til_cage_commit_to(til_cage->top);
    return head;
}

static unsigned til_cage_class_of(size_t n) TIL_CAGE_FN;
static unsigned til_cage_class_of(size_t n) {
    if (n <= 256) return n == 0 ? 0 : (unsigned)((n - 1) >> 4);
    size_t m = n - 1;
    unsigned p = 63u - (unsigned)__builtin_clzll((unsigned long long)m);
    return 16u + (p - 8u) * 4u + (unsigned)((m >> (p - 2u)) - 4u);
}

static void *til_cage_small(unsigned c) TIL_CAGE_FN;
static void *til_cage_small(unsigned c) {
    UPtr size = til_cage_class_size[c];
    til_cage->live_bytes += size;
    til_cage->live_allocs++;
    U8 *p = til_cage->free_list[c];
    if (p) {
        TIL_CAGE_UNPOISON(p, sizeof(void *));
        til_cage->free_list[c] = *(void **)p;
        TIL_CAGE_POISON(p, sizeof(void *));
        return p;
    }
    p = til_cage->cursor[c];
    if (p == NULL || p + size > til_cage->cursor_end[c]) {
        UPtr page = til_cage_take_pages(1);
        til_cage->kind[page] = (U8)(c + 1);
        p = til_cage_page_addr(page);
        til_cage->cursor_end[c] = p + TIL_CAGE_PAGE;
    }
    til_cage->cursor[c] = p + size;
    return p;
}

static void *til_cage_large(size_t n) TIL_CAGE_FN;
static void *til_cage_large(size_t n) {
    UPtr pages = ((UPtr)n + TIL_CAGE_PAGE - 1) >> TIL_CAGE_PAGE_SHIFT;
    UPtr head = til_cage_take_pages(pages);
    til_cage->live_bytes += pages << TIL_CAGE_PAGE_SHIFT;
    til_cage->live_allocs++;
    til_cage->kind[head] = TIL_CAGE_SPAN;
    for (UPtr i = 1; i < pages; i++) til_cage->kind[head + i] = TIL_CAGE_INNER;
    til_cage->span_len[head] = (U32)pages;
    return til_cage_page_addr(head);
}

// The usable size of a block the cage handed out; panics on anything else.
static UPtr til_cage_block_size(const void *ptr, const char *op) TIL_CAGE_FN;
static UPtr til_cage_block_size(const void *ptr, const char *op) {
    const U8 *p = ptr;
    if (til_cage == NULL) til_cage_attach();
    if (p < til_cage_base || p >= til_cage_base + TIL_CAGE_BYTES) {
        til_cage_die(op, ptr);
    }
    UPtr page = til_cage_page_of(p);
    U8 kind = til_cage->kind[page];
    UPtr in_page = (UPtr)(p - til_cage_page_addr(page));
    if (kind >= 1 && kind <= TIL_CAGE_CLASSES) {
        UPtr size = til_cage_class_size[kind - 1];
        if (in_page % size != 0) til_cage_die(op, ptr);
        return size;
    }
    if (kind == TIL_CAGE_SPAN && in_page == 0) {
        return (UPtr)til_cage->span_len[page] << TIL_CAGE_PAGE_SHIFT;
    }
    til_cage_die(op, ptr);
}

void *til_malloc(size_t n) {
    if (til_cage == NULL) til_cage_attach();
    if ((UPtr)n > TIL_CAGE_BYTES) til_cage_die("allocation larger than the cage (4GB)", NULL);
    TIL_CAGE_CHARGE(n);
    void *p = n <= TIL_CAGE_SMALL_MAX ? til_cage_small(til_cage_class_of(n)) : til_cage_large(n);
    TIL_CAGE_UNPOISON(p, n);
    return p;
}

void *til_calloc(size_t nmemb, size_t size) {
    if (size != 0 && nmemb > (size_t)-1 / size) til_cage_die("calloc size overflows", NULL);
    void *p = til_malloc(nmemb * size);
    memset(p, 0, nmemb * size);
    return p;
}

void til_free(void *ptr) {
    // free(NULL) is a no-op by contract, not a guard.
    if (ptr == NULL) return;
    UPtr size = til_cage_block_size(ptr, "free of a pointer the cage did not allocate");
    UPtr page = til_cage_page_of(ptr);
    U8 kind = til_cage->kind[page];
    til_cage->live_bytes -= size;
    til_cage->live_allocs--;
    if (kind == TIL_CAGE_SPAN) {
        til_cage_release(page, size >> TIL_CAGE_PAGE_SHIFT);
        return;
    }
    unsigned c = (unsigned)kind - 1u;
    TIL_CAGE_POISON(ptr, size);
    TIL_CAGE_UNPOISON(ptr, sizeof(void *));
    *(void **)ptr = til_cage->free_list[c];
    TIL_CAGE_POISON(ptr, sizeof(void *));
    til_cage->free_list[c] = ptr;
}

void *til_realloc(void *ptr, size_t n) {
    if (ptr == NULL) return til_malloc(n);
    TIL_CAGE_CHARGE(n);
    UPtr old = til_cage_block_size(ptr, "realloc of a pointer the cage did not allocate");
    UPtr page = til_cage_page_of(ptr);
    if ((UPtr)n <= old && ((UPtr)n > old / 2 || old <= 16)) {
        // Shrinking by less than half: keep the block.
        TIL_CAGE_POISON(ptr, old);
        TIL_CAGE_UNPOISON(ptr, n);
        return ptr;
    }
    if (til_cage->kind[page] == TIL_CAGE_SPAN && (UPtr)n > old && (UPtr)n <= TIL_CAGE_BYTES) {
        // A growing span extends in place into the top or a free neighbour.
        UPtr len = old >> TIL_CAGE_PAGE_SHIFT;
        UPtr want = ((UPtr)n + TIL_CAGE_PAGE - 1) >> TIL_CAGE_PAGE_SHIFT;
        UPtr end = page + len;
        UPtr extra = want - len;
        Bool grown = false;
        if (end == til_cage->top && extra <= TIL_CAGE_USABLE_PAGES - til_cage->top) {
            til_cage->top += extra;
            til_cage_commit_to(til_cage->top);
            grown = true;
        } else if (end < til_cage->top && til_cage->kind[end] == TIL_CAGE_FREE && til_cage->span_len[end] >= extra) {
            UPtr right_len = til_cage->span_len[end];
            til_cage_span_unlink(end);
            if (right_len > extra) til_cage_span_link(end + extra, right_len - extra);
            grown = true;
        }
        if (grown) {
            for (UPtr i = end; i < page + want; i++) til_cage->kind[i] = TIL_CAGE_INNER;
            til_cage->span_len[page] = (U32)want;
            til_cage->live_bytes += extra << TIL_CAGE_PAGE_SHIFT;
            TIL_CAGE_UNPOISON(ptr, n);
            return ptr;
        }
    }
    void *q = n <= TIL_CAGE_SMALL_MAX ? til_cage_small(til_cage_class_of(n)) : til_cage_large(n);
    TIL_CAGE_UNPOISON(q, n);
    // Under ASAN only the bytes last requested are unpoisoned; the old block
    // is going away, so read all of it.
    TIL_CAGE_UNPOISON(ptr, old);
    memcpy(q, ptr, (UPtr)n < old ? (size_t)n : (size_t)old);
    til_free(ptr);
    return q;
}

void til_cptr_encode_fail(const void *p) {
    til_cage_die("an own pointer outside the cage cannot be compressed", p);
}

U32 til_cage_lit(const char *s, UPtr n) {
    char *copy = til_malloc((size_t)n + 1);
    memcpy(copy, s, (size_t)n);
    copy[n] = '\0';
    til_cage->lit_bytes += til_cage_block_size(copy, "literal copy");
    til_cage->lit_allocs++;
    return til_cptr_encode(copy);
}

// Live blocks other than the literal copies: what a program leaked.
// Read by the ASAN leak report below and by --prof's glibc-only byte
// accounting; a plain build on another host reads neither, and clang
// (every macOS job) rejects an unused static function under -Werror where
// gcc stays quiet -- hence the attribute.
static inline UPtr til_cage_leaked_bytes(void) TIL_CAGE_FN __attribute__((unused));
static inline UPtr til_cage_leaked_bytes(void) { return til_cage->live_bytes - til_cage->lit_bytes; }
static inline UPtr til_cage_leaked_allocs(void) TIL_CAGE_FN __attribute__((unused));
static inline UPtr til_cage_leaked_allocs(void) { return til_cage->live_allocs - til_cage->lit_allocs; }

#ifdef TIL_CAGE_ASAN
#if defined(__linux__)
// LeakSanitizer's switch silences this report too.
static Bool til_cage_leak_check_off(void) TIL_CAGE_FN;
static Bool til_cage_leak_check_off(void) {
    const char *options = getenv("ASAN_OPTIONS");
    return options != NULL && strstr(options, "detect_leaks=0") != NULL;
}

// LeakSanitizer parity. A live block nothing reaches at exit is a leak; one
// still reachable -- a global's storage, a sequence template built on first
// use, a literal copy -- is not, and LeakSanitizer never reported those
// either. The scan is conservative the way LeakSanitizer's is: an aligned
// 8-byte word that addresses a live block, or an aligned 4-byte word that is
// a live block's offset, reaches it, interior addresses included (a Str view
// points inside its buffer); a reached block's bytes are scanned the same
// way. Roots are the writable PT_LOAD segments (data and bss) of every
// loaded image, the stack of the thread that is exiting (a program that
// calls exit() from deep inside still has every frame's locals there), the
// callee-saved registers, spilled into a jmp_buf, and ASAN's fake frames:
// with use-after-return detection on, an address-taken local lives in a
// frame on ASAN's own heap, which the API does not list -- but the real
// frame keeps that fake frame's address in a slot, so the stack scan asks
// __asan_addr_is_in_fake_stack about each word it finds and scans the
// live frame it names (and the frames those name). dl_iterate_phdr is
// declared by hand because glibc's link.h exposes it and dl_phdr_info only
// under _GNU_SOURCE, which this file avoids (see the dladdr note); the four
// leading fields read here are the stable part of that ABI.
struct til_phdr_info { Elf64_Addr addr; const char *name; const Elf64_Phdr *phdr; Elf64_Half phnum; };
extern int dl_iterate_phdr(int (*cb)(struct til_phdr_info *info, size_t size, void *data), void *data);

// One bit per 16-byte unit of the committed cage.
static U8 *til_cage_free_bits;   // the block at this unit is on a free list
static U8 *til_cage_mark_bits;   // the block at this unit was reached
static U8 **til_cage_work;       // blocks reached and not yet scanned
static UPtr til_cage_work_len, til_cage_work_cap;

static UPtr til_cage_unit_of(const U8 *p) TIL_CAGE_FN;
static UPtr til_cage_unit_of(const U8 *p) { return (UPtr)(p - til_cage_base) >> 4; }
static Bool til_cage_bit(const U8 *bits, UPtr unit) TIL_CAGE_FN;
static Bool til_cage_bit(const U8 *bits, UPtr unit) { return (bits[unit >> 3] >> (unit & 7)) & 1; }
static void til_cage_set_bit(U8 *bits, UPtr unit) TIL_CAGE_FN;
static void til_cage_set_bit(U8 *bits, UPtr unit) { bits[unit >> 3] |= (U8)(1u << (unit & 7)); }

// The start and size of the live block holding address p, or NULL.
static U8 *til_cage_live_block_of(const U8 *p, UPtr *size_out) TIL_CAGE_FN;
static U8 *til_cage_live_block_of(const U8 *p, UPtr *size_out) {
    if (p < til_cage_base || p >= til_cage_base + til_cage->committed) return NULL;
    UPtr page = til_cage_page_of(p);
    if (page < TIL_CAGE_META_PAGES) return NULL;
    U8 kind = til_cage->kind[page];
    if (kind >= 1 && kind <= TIL_CAGE_CLASSES) {
        unsigned c = (unsigned)kind - 1u;
        UPtr size = til_cage_class_size[c];
        U8 *page_start = til_cage_page_addr(page);
        U8 *block = page_start + ((UPtr)(p - page_start) / size) * size;
        // The uncarved tail of the class's current page.
        if (page_start + TIL_CAGE_PAGE == til_cage->cursor_end[c] && block >= til_cage->cursor[c]) return NULL;
        if (til_cage_bit(til_cage_free_bits, til_cage_unit_of(block))) return NULL;
        *size_out = size;
        return block;
    }
    if (kind == TIL_CAGE_SPAN || kind == TIL_CAGE_INNER) {
        // Back to the span's first page: SPAN for an allocated one, FREE for
        // a free one (its inner pages are INNER too).
        while (til_cage->kind[page] == TIL_CAGE_INNER) page--;
        if (til_cage->kind[page] != TIL_CAGE_SPAN) return NULL;
        *size_out = (UPtr)til_cage->span_len[page] << TIL_CAGE_PAGE_SHIFT;
        return til_cage_page_addr(page);
    }
    return NULL;
}

static void til_cage_reach(const U8 *p) TIL_CAGE_FN;
static void til_cage_reach(const U8 *p) {
    UPtr size;
    U8 *block = til_cage_live_block_of(p, &size);
    if (block == NULL) return;
    UPtr unit = til_cage_unit_of(block);
    if (til_cage_bit(til_cage_mark_bits, unit)) return;
    til_cage_set_bit(til_cage_mark_bits, unit);
    if (til_cage_work_len == til_cage_work_cap) {
        til_cage_work_cap = til_cage_work_cap ? til_cage_work_cap * 2 : 1024;
        til_cage_work = (realloc)(til_cage_work, til_cage_work_cap * sizeof(U8 *));
        if (!til_cage_work) til_cage_die("leak scan out of memory", NULL);
    }
    til_cage_work[til_cage_work_len++] = block;
}

// Not instrumented: a block's bytes past what was requested are poisoned,
// and the scan must read them -- it reads nothing that is not mapped.
// follow_fake: this range is stack (real or fake), so a word may be the
// address of a live fake frame to scan in turn; heap and data never hold
// one. Frames already scanned are remembered so a cycle ends.
static const U8 **til_cage_fake_seen;
static UPtr til_cage_fake_seen_len, til_cage_fake_seen_cap;
static void til_cage_scan_range(const U8 *lo, const U8 *hi, Bool follow_fake) TIL_CAGE_FN __attribute__((no_sanitize_address));
static void til_cage_scan_range(const U8 *lo, const U8 *hi, Bool follow_fake) {
    void *fake_stack = follow_fake ? __asan_get_current_fake_stack() : NULL;
    const U8 *p = (const U8 *)(((UPtr)lo + 3) & ~(UPtr)3);
    for (; p + 4 <= hi; p += 4) {
        U32 off = *(const U32 *)p;
        if (off != 0 && off < til_cage->committed) til_cage_reach(til_cage_base + off);
        if (((UPtr)p & 7) != 0 || p + 8 > hi) continue;
        const U8 *word = *(const U8 *const *)p;
        til_cage_reach(word);
        if (fake_stack == NULL) continue;
        void *beg, *end;
        if (__asan_addr_is_in_fake_stack(fake_stack, (void *)word, &beg, &end) == NULL) continue;
        Bool seen = false;
        for (UPtr i = 0; i < til_cage_fake_seen_len; i++) if (til_cage_fake_seen[i] == (const U8 *)beg) { seen = true; break; }
        if (seen) continue;
        if (til_cage_fake_seen_len == til_cage_fake_seen_cap) {
            til_cage_fake_seen_cap = til_cage_fake_seen_cap ? til_cage_fake_seen_cap * 2 : 256;
            til_cage_fake_seen = (realloc)(til_cage_fake_seen, til_cage_fake_seen_cap * sizeof(const U8 *));
            if (!til_cage_fake_seen) til_cage_die("leak scan out of memory", NULL);
        }
        til_cage_fake_seen[til_cage_fake_seen_len++] = (const U8 *)beg;
        til_cage_scan_range((const U8 *)beg, (const U8 *)end, true);
    }
}

static int til_cage_scan_image(struct til_phdr_info *info, size_t size, void *data) TIL_CAGE_FN;
static int til_cage_scan_image(struct til_phdr_info *info, size_t size, void *data) {
    (void)size; (void)data;
    for (Elf64_Half i = 0; i < info->phnum; i++) {
        const Elf64_Phdr *ph = &info->phdr[i];
        if (ph->p_type != PT_LOAD || (ph->p_flags & PF_W) == 0) continue;
        const U8 *lo = (const U8 *)(info->addr + ph->p_vaddr);
        til_cage_scan_range(lo, lo + ph->p_memsz, false);
    }
    return 0;
}

// Leaked blocks: live, not reached from any image's data. Sets *bytes.
// Uninstrumented, so its own locals (the jmp_buf) stay on the real stack
// instead of a fake frame; the real stack's extent is taken from the frame
// address, which is on it whatever ASAN does with the locals.
static UPtr til_cage_unreached(UPtr *bytes) TIL_CAGE_FN __attribute__((no_sanitize_address));
static UPtr til_cage_unreached(UPtr *bytes) {
    UPtr bitmap_bytes = (til_cage->committed >> 7) + 1;
    til_cage_free_bits = (calloc)(bitmap_bytes, 1);
    til_cage_mark_bits = (calloc)(bitmap_bytes, 1);
    if (!til_cage_free_bits || !til_cage_mark_bits) til_cage_die("leak scan out of memory", NULL);
    for (unsigned c = 0; c < TIL_CAGE_CLASSES; c++) {
        for (U8 *f = til_cage->free_list[c]; f; ) {
            til_cage_set_bit(til_cage_free_bits, til_cage_unit_of(f));
            TIL_CAGE_UNPOISON(f, sizeof(void *));
            U8 *next = *(U8 **)f;
            TIL_CAGE_POISON(f, sizeof(void *));
            f = next;
        }
    }
    dl_iterate_phdr(til_cage_scan_image, NULL);
    // Registers, then the stack from this frame to its top ([stack] in
    // /proc/self/maps: the exiting thread is the main one, til being
    // single-threaded).
    jmp_buf regs;
    if (setjmp(regs) == 0) til_cage_scan_range((const U8 *)&regs, (const U8 *)&regs + sizeof(regs), true);
    FILE *maps = fopen("/proc/self/maps", "r");
    if (maps) {
        char line[512];
        while (fgets(line, sizeof(line), maps)) {
            if (strstr(line, "[stack]") == NULL) continue;
            unsigned long long lo = 0, hi = 0;
            if (sscanf(line, "%llx-%llx", &lo, &hi) != 2) break;
            const U8 *frame = (const U8 *)__builtin_frame_address(0);
            if (frame >= (const U8 *)lo && frame < (const U8 *)hi) til_cage_scan_range(frame, (const U8 *)hi, true);
            break;
        }
        fclose(maps);
    }
    while (til_cage_work_len > 0) {
        U8 *block = til_cage_work[--til_cage_work_len];
        UPtr size;
        til_cage_live_block_of(block, &size);
        til_cage_scan_range(block, block + size, false);
    }
    UPtr count = 0;
    *bytes = 0;
    for (UPtr page = TIL_CAGE_META_PAGES; page < til_cage->top; page++) {
        U8 kind = til_cage->kind[page];
        U8 *page_start = til_cage_page_addr(page);
        if (kind >= 1 && kind <= TIL_CAGE_CLASSES) {
            unsigned c = (unsigned)kind - 1u;
            UPtr size = til_cage_class_size[c];
            U8 *end = page_start + TIL_CAGE_PAGE;
            if (end == til_cage->cursor_end[c]) end = til_cage->cursor[c];
            for (U8 *block = page_start; block + size <= end; block += size) {
                UPtr unit = til_cage_unit_of(block);
                if (til_cage_bit(til_cage_free_bits, unit) || til_cage_bit(til_cage_mark_bits, unit)) continue;
                count++;
                *bytes += size;
            }
        } else if (kind == TIL_CAGE_SPAN) {
            if (!til_cage_bit(til_cage_mark_bits, til_cage_unit_of(page_start))) {
                count++;
                *bytes += (UPtr)til_cage->span_len[page] << TIL_CAGE_PAGE_SHIFT;
            }
        }
    }
    (free)(til_cage_free_bits);
    (free)(til_cage_mark_bits);
    (free)(til_cage_work);
    (free)(til_cage_fake_seen);
    return count;
}

// Defined before til_leak_probe and til_flush_stdout: same-priority
// destructors run in reverse order of definition, so this runs after both,
// once the probe has measured and stdout is flushed. Only the copy that owns
// the process's slot reports, so a program and its library runtimes report
// the shared cage once. Exit status 1 is LeakSanitizer's under ASAN. Linux
// only, with the scan: without reachability a live count would flag every
// global's storage, so no other host reports (macOS runs with
// detect_leaks=0 anyway, see builder.til; a Windows ASAN build does not
// exist).
static void til_cage_leak_report(void) __attribute__((destructor)) TIL_CAGE_FN;
static void til_cage_leak_report(void) {
    if (til_cage == NULL || til_cage_slot() != &til_cage_base) return;
    if (til_cage_leaked_allocs() == 0 || til_cage_leak_check_off()) return;
    UPtr bytes = 0;
    UPtr allocs = til_cage_unreached(&bytes);
    if (allocs == 0) return;
    fflush(NULL);
    fprintf(stderr, "\n==ERROR: til cage: detected memory leaks\n\n"
        "SUMMARY: til cage: %llu byte(s) leaked in %llu allocation(s) "
        "(block sizes; LeakSanitizer cannot see til's allocations).\n",
        (unsigned long long)bytes, (unsigned long long)allocs);
    _exit(1);
}
#endif // __linux__
#endif // TIL_CAGE_ASAN
#endif // TIL_CPTR32

// Portable strndup replacement -- MSVC toolchains don't ship one and mingw's
// availability varies by _GNU_SOURCE. This is tiny, so inline it.
static char *dup_n(const char *s, size_t n) {
    char *r = malloc(n + 1);
    if (!r) return NULL;
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

static char *path_join(const char *a, const char *b) {
    size_t na = strlen(a);
    size_t nb = strlen(b);
    int need_sep = na > 0 && a[na - 1] != '/' && a[na - 1] != '\\';
    char *out = malloc(na + nb + (need_sep ? 2 : 1));
    if (!out) return NULL;
    memcpy(out, a, na);
    if (need_sep) out[na++] = '/';
    memcpy(out + na, b, nb + 1);
    return out;
}

static char *path_dirname(const char *path) {
    const char *slash = strrchr(path, '/');
#ifdef _WIN32
    const char *backslash = strrchr(path, '\\');
    if (backslash && (!slash || backslash > slash)) slash = backslash;
#endif
    if (!slash) return NULL;
    return dup_n(path, (size_t)(slash - path));
}

#ifdef _WIN32
static void normalize_windows_path(char *path) {
    for (char *p = path; *p; p++) {
        if (*p == '/') *p = '\\';
    }
}
#endif

static int mkdir_one(const char *path) {
#ifdef _WIN32
    if (_mkdir(path) == 0 || errno == EEXIST) return 0;
#else
    if (mkdir(path, 0777) == 0 || errno == EEXIST) return 0;
#endif
    return 1;
}

static int mkdir_p_cstr(const char *path) {
    if (!path || !*path) return 0;
    char *tmp = dup_n(path, strlen(path));
    if (!tmp) return 1;
#ifdef _WIN32
    normalize_windows_path(tmp);
#endif
    size_t start = 0;
    if (tmp[0] == '/' || tmp[0] == '\\') start = 1;
#ifdef _WIN32
    if (strlen(tmp) >= 2 && tmp[1] == ':') {
        start = 2;
        if (tmp[2] == '\\' || tmp[2] == '/') start = 3;
    }
#endif
    for (size_t i = start; tmp[i]; i++) {
        if (tmp[i] != '/' && tmp[i] != '\\') continue;
        char saved = tmp[i];
        tmp[i] = '\0';
        if (tmp[0] && mkdir_one(tmp) != 0) {
            tmp[i] = saved;
            free(tmp);
            return 1;
        }
        tmp[i] = saved;
    }
    if (mkdir_one(tmp) != 0) {
        free(tmp);
        return 1;
    }
    free(tmp);
    return 0;
}

// Says which step of a copy failed and why; a bare status left the caller
// guessing between an unreadable source and a refused destination.
static int copy_file_fail(const char *step, const char *path, const char *tmp) {
    fprintf(stderr, "copy_file: cannot %s '%s': %s\n", step, path, strerror(errno));
    if (tmp) remove(tmp);
    return 1;
}

// The destination is replaced, never rewritten in place: the bytes go to a
// sibling temporary that is renamed over it once complete. Truncating the
// destination instead fails with ETXTBSY while that file is a running
// executable (installing til over the til that is in use), leaves a
// half-written file behind when the copy dies midway, and writes THROUGH a
// symlink sitting at the destination -- which matters when root installs.
static int copy_file_cstr(const char *src, const char *dst) {
    char *parent = path_dirname(dst);
    if (parent) {
        if (mkdir_p_cstr(parent) != 0) {
            int rc = copy_file_fail("create directory", parent, NULL);
            free(parent);
            return rc;
        }
        free(parent);
    }

    FILE *in = fopen(src, "rb");
    if (!in) return copy_file_fail("read", src, NULL);

    size_t tmp_len = strlen(dst) + 32;
    char *tmp = malloc(tmp_len);
    if (!tmp) {
        fclose(in);
        return 1;
    }
#ifdef _WIN32
    snprintf(tmp, tmp_len, "%s.tmp.%lu", dst, (unsigned long)GetCurrentProcessId());
    FILE *out = fopen(tmp, "wb");
#else
    snprintf(tmp, tmp_len, "%s.tmp.%ld", dst, (long)getpid());
    // A leftover of a killed copy with this pid; O_EXCL below then proves
    // the file is ours, and O_NOFOLLOW refuses a symlink planted there.
    // Private until complete: the source's mode is applied before the rename.
    unlink(tmp);
    FILE *out = NULL;
    int out_fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (out_fd >= 0) {
        out = fdopen(out_fd, "wb");
        if (!out) {
            int saved = errno;
            close(out_fd);
            unlink(tmp);
            errno = saved;
        }
    }
#endif
    if (!out) {
        int rc = copy_file_fail("create", tmp, NULL);
        fclose(in);
        free(tmp);
        return rc;
    }

    char buf[65536];
    size_t n = 0;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            int saved = errno;
            fclose(in);
            fclose(out);
            errno = saved;
            int rc = copy_file_fail("write", tmp, tmp);
            free(tmp);
            return rc;
        }
    }
    // A read error ends the loop exactly the way a clean EOF does, so
    // without ferror a half-read source copies as a complete file.
    if (ferror(in)) {
        int saved = errno;
        fclose(in);
        fclose(out);
        errno = saved;
        int rc = copy_file_fail("read", src, tmp);
        free(tmp);
        return rc;
    }
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
    // The mode of the file that was read, not of whatever the path names
    // by now.
    struct stat st;
    if (fstat(fileno(in), &st) != 0 || fchmod(fileno(out), st.st_mode & 0777) != 0) {
        int saved = errno;
        fclose(in);
        fclose(out);
        errno = saved;
        int rc = copy_file_fail("set the mode of", tmp, tmp);
        free(tmp);
        return rc;
    }
#endif
    // fclose(in) is not checked: the bytes were already read, and ferror
    // above is what says whether they were all of them.
    fclose(in);
    // The destination is where a failure actually lands. Writes are
    // buffered, so a full disk typically leaves every fwrite above happy
    // and fails here at the flush -- which is how a truncated copy used to
    // be reported as success.
    if (fclose(out) != 0) {
        int rc = copy_file_fail("write", tmp, tmp);
        free(tmp);
        return rc;
    }
#ifdef _WIN32
    if (!MoveFileExA(tmp, dst, MOVEFILE_REPLACE_EXISTING)) {
        fprintf(stderr, "copy_file: cannot replace '%s': error %lu\n", dst, (unsigned long)GetLastError());
        remove(tmp);
        free(tmp);
        return 1;
    }
#else
    if (rename(tmp, dst) != 0) {
        int rc = copy_file_fail("replace", dst, tmp);
        free(tmp);
        return rc;
    }
#endif
    free(tmp);
    return 0;
}

static int copy_tree_cstr(const char *src, const char *dst) {
    if (mkdir_p_cstr(dst) != 0) return 1;
#ifdef _WIN32
    char *src_norm = dup_n(src, strlen(src));
    if (!src_norm) return 1;
    normalize_windows_path(src_norm);
    char *pattern = path_join(src_norm, "*");
    free(src_norm);
    if (!pattern) return 1;
    normalize_windows_path(pattern);

    WIN32_FIND_DATAA data;
    HANDLE h = FindFirstFileA(pattern, &data);
    free(pattern);
    if (h == INVALID_HANDLE_VALUE) return 1;
    int rc = 0;
    do {
        if (strcmp(data.cFileName, ".") == 0 || strcmp(data.cFileName, "..") == 0) continue;
        char *child_src = path_join(src, data.cFileName);
        char *child_dst = path_join(dst, data.cFileName);
        if (!child_src || !child_dst) {
            free(child_src);
            free(child_dst);
            rc = 1;
            break;
        }
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) rc = copy_tree_cstr(child_src, child_dst);
        else rc = copy_file_cstr(child_src, child_dst);
        free(child_src);
        free(child_dst);
        if (rc != 0) break;
    } while (FindNextFileA(h, &data));
    FindClose(h);
    return rc;
#else
    DIR *dir = opendir(src);
    if (!dir) return 1;
    struct dirent *ent = NULL;
    int rc = 0;
    while ((ent = readdir(dir)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
        char *child_src = path_join(src, ent->d_name);
        char *child_dst = path_join(dst, ent->d_name);
        if (!child_src || !child_dst) {
            free(child_src);
            free(child_dst);
            rc = 1;
            break;
        }
        // lstat, and a symlink is refused: following one copies whatever it
        // points at, anywhere on the host, into the destination -- as root
        // when the copy is an installation.
        struct stat st;
        if (lstat(child_src, &st) != 0) {
            fprintf(stderr, "copy_tree: cannot stat '%s': %s\n", child_src, strerror(errno));
            free(child_src);
            free(child_dst);
            rc = 1;
            break;
        }
        if (S_ISLNK(st.st_mode)) {
            fprintf(stderr, "copy_tree: refusing to follow symlink '%s'\n", child_src);
            free(child_src);
            free(child_dst);
            rc = 1;
            break;
        }
        if (S_ISDIR(st.st_mode)) rc = copy_tree_cstr(child_src, child_dst);
        else rc = copy_file_cstr(child_src, child_dst);
        free(child_src);
        free(child_dst);
        if (rc != 0) break;
    }
    closedir(dir);
    return rc;
#endif
}

// Internal helper for heap-allocating scalar values. The per-type
// new_u8/new_i8/.../new_bool helpers were dropped when CLI argument
// parsing moved into til and got inlined by the builder. new_i64 survives
// because the process-spawn helpers below still box a pid/handle into
// I64* -- on every platform except emscripten, whose spawn branch has no
// processes to box, leaving this unused (-Werror=unused-function).
#ifndef __EMSCRIPTEN__
static I64 *new_i64(I64 v) { I64 *r = malloc(sizeof(I64)); *r = v; return r; }
#endif

// --- Small libc wrappers ---

// Avoid declaring libc symbols directly in generated C (signature mismatches
// vs stdlib.h can cause compile errors). Provide stable wrappers instead.
I32 til_setenv(const I8 *name, const I8 *value, I32 overwrite)
{
#ifdef _WIN32
    // The C runtime has no setenv. A Windows process holds two environments:
    // the OS's (SetEnvironmentVariableA, inherited by child processes) and
    // the C runtime's copy taken at startup, which getenv reads -- and so
    // get_env and every C library til calls. _putenv_s updates both;
    // SetEnvironmentVariableA alone left getenv answering the old value.
    // An empty value removes the variable, which get_env reads as "" too.
    // Python's os.environ does the same; Rust, Go and Odin use the Win32
    // calls for both directions instead (#515).
    if (!overwrite && getenv((const char *)name)) return 0;
    return _putenv_s((const char *)name, (const char *)value) == 0 ? 0 : 1;
#else
    return (I32)setenv((const char *)name, (const char *)value, overwrite);
#endif
}

// I64 clone
I64 I64_clone(const I64 *v) { return *v; }

// I64 arithmetic (shallow params, shallow return)

// I64 comparisons
I64 I64_cmp(I64 a, I64 b) { return (a > b) ? 1 : (a < b) ? -1 : 0; }


// U8 arithmetic

// U8 comparisons
I64 U8_cmp(U8 a, U8 b) { return (a > b) ? 1 : (a < b) ? -1 : 0; }

// U8 conversions
I64 U8_to_i64(U8 a) { return (I64)a; }
I32 U8_to_i32(U8 a) { return (I32)a; }
USize U8_to_usize(U8 a) { return (USize)a; }
F32 U8_to_f32(U8 a) { return (F32)a; }
U8 I64_to_u8(I64 a) { return (U8)a; }
I8 I64_to_i8(I64 a) { return (I8)a; }
I16 I64_to_i16(I64 a) { return (I16)a; }
U16 I64_to_u16(I64 a) { return (U16)a; }
I32 I64_to_i32(I64 a) { return (I32)a; }
U32 I64_to_u32(I64 a) { return (U32)a; }
USize I64_to_usize(I64 a) { return (USize)a; }
F32 I64_to_f32(I64 a) { return (F32)a; }
U8 U8_from_i64(I64 v) { return (U8)v; }
U8 U8_from_i64_ext(const I64 *a) { return (U8)*a; }

// U8 clone
U8 U8_clone(const U8 *v) { return *v; }

// I8 arithmetic

// I8 comparisons
I64 I8_cmp(I8 a, I8 b) { return (a > b) ? 1 : (a < b) ? -1 : 0; }

// I8 conversions
U64 I8_to_u64(I8 a) { return (U64)(I64)a; }
I8 I8_from_i64(I64 v) { return (I8)v; }
I8 I8_from_i64_ext(const I64 *a) { return (I8)*a; }

// I8 clone
I8 I8_clone(const I8 *v) { return *v; }


// I16 arithmetic

// I16 comparisons
I64 I16_cmp(I16 a, I16 b) { return (a > b) ? 1 : (a < b) ? -1 : 0; }

// I16 conversions
U64 I16_to_u64(I16 a) { return (U64)(I64)a; }
U32 I16_to_u32(I16 a) { return (U32)(I32)a; }
F32 I16_to_f32(I16 a) { return (F32)a; }
I16 I16_from_i64(I64 v) { return (I16)v; }
I16 I16_from_i64_ext(const I64 *a) { return (I16)*a; }


// I16 clone
I16 I16_clone(const I16 *v) { return *v; }

// U16 arithmetic

// U16 comparisons
I64 U16_cmp(U16 a, U16 b) { return (a > b) ? 1 : (a < b) ? -1 : 0; }

// U16 conversions
I64 U16_to_i64(U16 a) { return (I64)a; }
F32 U16_to_f32(U16 a) { return (F32)a; }
U16 U16_from_i64(I64 v) { return (U16)v; }
U16 U16_from_i64_ext(const I64 *a) { return (U16)*a; }

// U16 clone
U16 U16_clone(const U16 *v) { return *v; }

// I32 arithmetic

// I32 comparisons
I64 I32_cmp(I32 a, I32 b) { return (a > b) ? 1 : (a < b) ? -1 : 0; }

// I32 conversions
U64 I32_to_u64(I32 a) { return (U64)(I64)a; }
USize I32_to_usize(I32 a) { return (USize)a; }
F32 I32_to_f32(I32 a) { return (F32)a; }
I32 I32_from_i64(I64 v) { return (I32)v; }
I32 I32_from_i64_ext(const I64 *a) { return (I32)*a; }


// I32 clone
I32 I32_clone(const I32 *v) { return *v; }

// F32 arithmetic

// F32 comparisons
I64 F32_cmp(F32 a, F32 b) { return (a > b) ? 1 : (a < b) ? -1 : 0; }

// F32 conversions
I64 F32_to_i64(F32 a) { return (I64)a; }
F32 F32_from_i64_ext(const I64 *a) { return (F32)*a; }

// #472: nonfinite values are spelled here, not by the host's printf, whose
// text for them differs between C libraries ("inf" or "1.#INF"; a NaN with
// its sign bit set is "-nan" in glibc and "nan" in others). Text folded at
// compile time ends up in the generated source.
//
// A NaN is "nan" whatever its sign bit (#489). The sign of a NaN an
// operation produces is the CPU's choice -- set on x86, clear on ARM -- so
// showing it gave the same program different text by CPU, and a folded
// to_str() different generated source by the compiler's host. The bit is
// still in the value. The other runtimes (ext.HC, ext.fasm) spell it the
// same, and test/templeos/script_str_runtime.expected holds HolyC to it.
// NULL for a finite value.
static const char *float_nonfinite_text(double v) {
    if (isnan(v)) return "nan";
    if (isinf(v)) return v < 0 ? "-inf" : "inf";
    return NULL;
}

// F32 to_str
Str *F32_to_str(F32 v) {
    char buf[32];
    const char *nonfinite = float_nonfinite_text((double)v);
    if (nonfinite) snprintf(buf, 32, "%s", nonfinite);
    else snprintf(buf, 32, "%g", (double)v);
    USize len = (USize)strlen(buf);
    Str *s = malloc(sizeof(Str));
    TIL_OWN_SET(s->c_str, malloc(len + 1));
    memcpy(TIL_OWN_GET(I8, s->c_str), buf, len + 1);
    s->count = len;
    s->cap = len;
    return s;
}

// Round-trippable F32 repr: 9 significant digits uniquely identify any
// IEEE-754 single, so strtof(F32_to_repr(x)) == x. Used by constfolder to bake
// folded F32 results as source literals (F32_to_str's %g loses precision).
Str *F32_to_repr(F32 v) {
    char buf[32];
    const char *nonfinite = float_nonfinite_text((double)v);
    if (nonfinite) snprintf(buf, 32, "%s", nonfinite);
    else snprintf(buf, 32, "%.9g", (double)v);
    USize len = (USize)strlen(buf);
    Str *s = malloc(sizeof(Str));
    TIL_OWN_SET(s->c_str, malloc(len + 1));
    memcpy(TIL_OWN_GET(I8, s->c_str), buf, len + 1);
    s->count = len;
    s->cap = len;
    return s;
}

static int float_hex_digit(unsigned char c) {
    if (c >= '0' && c <= '9') return c - '0';
    c |= 0x20;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

// Some libcs round a hex significand before shifting it into the subnormal
// range (for example strtof("0x1.000001p-150") -> 0). Round the exact hex
// prefix once in the default environment, including during constant folding.
// Other rounding modes/radix locales keep libc's result; the caller invokes libc
// first to retain its errno/floating-environment side effects.
static Bool float_hex_nearest_bits(const Str *s, int precision, uint64_t *bits) {
    if (fegetround() != FE_TONEAREST) return 0;
    if (strcmp(localeconv()->decimal_point, ".") != 0) return 0;
    const unsigned char *text = (const unsigned char *)TIL_OWN_GET(I8, s->c_str);
    USize i = 0;
    while (i < s->count && (text[i] == ' ' || (text[i] >= 9 && text[i] <= 13))) i++;
    uint64_t sign = 0;
    if (i < s->count && (text[i] == '+' || text[i] == '-')) sign = text[i++] == '-';
    if (s->count - i < 2 || text[i] != '0' || (text[i+1] | 0x20) != 'x') return 0;
    i += 2;
    uint64_t coefficient = 0;
    int kept = 0, dot = 0, sticky = 0;
    int64_t fractional = 0, discarded = 0, exponent = 0;
    while (i < s->count) {
        int digit = float_hex_digit(text[i]);
        if (digit < 0) {
            if (text[i] == '.' && !dot) { dot = 1; i++; continue; }
            break;
        }
        i++;
        if (dot) fractional++;
        if (!kept && !digit) continue;
        if (kept < 16) { coefficient = coefficient * 16 + (unsigned)digit; kept++; }
        else { discarded++; sticky |= digit != 0; }
    }
    if (i < s->count && (text[i] | 0x20) == 'p') {
        i++;
        int negative = 0;
        if (i < s->count && (text[i] == '+' || text[i] == '-')) negative = text[i++] == '-';
        int64_t bound = (int64_t)s->count * 4 + 4096;
        while (i < s->count && text[i] >= '0' && text[i] <= '9') {
            exponent = exponent * 10 + text[i++] - '0';
            if (exponent > bound) exponent = bound;
        }
        if (negative) exponent = -exponent;
    }
    int mantissa = precision - 1;
    int bias = precision == 24 ? 127 : 1023;
    int minimum = 1 - bias;
    int unit_minimum = minimum - mantissa;
    uint64_t sign_word = sign << (precision == 24 ? 31 : 63);
    uint64_t infinity = (uint64_t)(2*bias + 1) << mantissa;
    *bits = sign_word;
    if (!coefficient) return 1;
    int length = 0;
    for (uint64_t word = coefficient; word; word >>= 1) length++;
    int64_t scale = exponent + (discarded - fractional) * 4;
    int64_t binary_exponent = scale + length - 1;
    if (binary_exponent > bias) { *bits |= infinity; return 1; }
    if (binary_exponent < unit_minimum - 1) return 1;
    int64_t unit = binary_exponent < minimum ? unit_minimum : binary_exponent - mantissa;
    int64_t shift = unit - scale;
    uint64_t rounded;
    if (shift > 0) {
        uint64_t halfway = UINT64_C(1) << (shift - 1);
        uint64_t remainder;
        if (shift == 64) { rounded = 0; remainder = coefficient; }
        else { rounded = coefficient >> shift; remainder = coefficient & ((UINT64_C(1) << shift) - 1); }
        if (remainder > halfway || (remainder == halfway && (sticky || (rounded & 1)))) rounded++;
    } else { rounded = coefficient << -shift; }
    if (binary_exponent < minimum) { *bits |= rounded; return 1; }
    if (rounded == (UINT64_C(1) << precision)) {
        rounded >>= 1;
        if (++binary_exponent > bias) { *bits |= infinity; return 1; }
    }
    *bits |= (uint64_t)(binary_exponent + bias) << mantissa;
    *bits |= rounded & ((UINT64_C(1) << mantissa) - 1);
    return 1;
}

// The C library's decimal parsers, correctly rounded on every host. The
// Windows C runtime's strtod/strtof are not: they read a bounded number of
// digits, so a value just above a rounding midpoint, decided hundreds of
// digits in, rounds down (CI run 3129, test/float_literals.til). MinGW-w64
// ships David Gay's correctly rounded gdtoa beside it as __mingw_strtod and
// __mingw_strtof, which agree with glibc's and Apple's on the digits.
#ifdef __MINGW32__
// stdlib.h declares them only inside its inline strtod/strtof, under
// __USE_MINGW_STRTOX.
double __cdecl __mingw_strtod(const char *__restrict__, char **__restrict__);
float __cdecl __mingw_strtof(const char *__restrict__, char **__restrict__);
#define TIL_STRTOD __mingw_strtod
#define TIL_STRTOF __mingw_strtof
#else
#define TIL_STRTOD strtod
#define TIL_STRTOF strtof
#endif

// The sign is til's, not the C library's: MinGW-w64 releases disagree on
// it at zero (one turned "-0" into +0, CI run 3133; another turns "-x",
// which holds no number, into -0). Leading space and one sign are read
// here, the library parses the unsigned rest, and text with no number
// after them is +0 -- what glibc answers.
static const char *float_text_unsigned(const char *p, int *negative) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\v' || *p == '\f' || *p == '\r') p++;
    *negative = 0;
    if (*p == '+' || *p == '-') {
        *negative = (*p == '-');
        p++;
    }
    return p;
}

static double til_parse_double(const char *text) {
    int negative;
    const char *p = float_text_unsigned(text, &negative);
    if (*p == '+' || *p == '-') return 0.0;
    char *end;
    double v = TIL_STRTOD(p, &end);
    if (end == p) return 0.0;
    return negative ? -v : v;
}

static float til_parse_float(const char *text) {
    int negative;
    const char *p = float_text_unsigned(text, &negative);
    if (*p == '+' || *p == '-') return 0.0f;
    char *end;
    float v = TIL_STRTOF(p, &end);
    if (end == p) return 0.0f;
    return negative ? -v : v;
}

// Faithful decimal/scientific float parse (strtof) -- handles exponents
// and full precision, unlike the old hand-rolled Str.to_f32. Backs
// Str.to_f32 so folded F32 literals round-trip in interp and codegen.
F32 str_parse_f32(const Str *s) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, s->c_str), s->count);
    float v = til_parse_float(p);
    uint64_t bits;
    if (float_hex_nearest_bits(s, 24, &bits)) {
        uint32_t word = (uint32_t)bits;
        memcpy(&v, &word, sizeof(v));
    }
    free(p);
    return (F32)v;
}



// F32 clone
F32 F32_clone(const F32 *v) { return *v; }

// F64 comparisons
I64 F64_cmp(F64 a, F64 b) { return (a > b) ? 1 : (a < b) ? -1 : 0; }

// F64 conversions
I64 F64_to_i64(F64 a) { return (I64)a; }
F32 F64_to_f32(F64 a) { return (F32)a; }
F64 F32_to_f64(F32 a) { return (F64)a; }
F64 I64_to_f64(I64 a) { return (F64)a; }
F64 U64_to_f64(U64 a) { return (F64)a; }
F64 F64_from_i64_ext(const I64 *a) { return (F64)*a; }

Str *F64_to_str(F64 v) {
    char buf[40];
    const char *nonfinite = float_nonfinite_text(v);
    if (nonfinite) snprintf(buf, 40, "%s", nonfinite);
    else snprintf(buf, 40, "%g", v);
    USize len = (USize)strlen(buf);
    Str *s = malloc(sizeof(Str));
    TIL_OWN_SET(s->c_str, malloc(len + 1));
    memcpy(TIL_OWN_GET(I8, s->c_str), buf, len + 1);
    s->count = len;
    s->cap = len;
    return s;
}

// Round-trippable F64 repr: 17 significant digits uniquely identify any
// IEEE-754 double, so strtod(F64_to_repr(x)) == x. The constfolder bakes
// folded F64 results as source literals through this (mirrors F32_to_repr).
Str *F64_to_repr(F64 v) {
    char buf[40];
    const char *nonfinite = float_nonfinite_text(v);
    if (nonfinite) snprintf(buf, 40, "%s", nonfinite);
    else snprintf(buf, 40, "%.17g", v);
    USize len = (USize)strlen(buf);
    Str *s = malloc(sizeof(Str));
    TIL_OWN_SET(s->c_str, malloc(len + 1));
    memcpy(TIL_OWN_GET(I8, s->c_str), buf, len + 1);
    s->count = len;
    s->cap = len;
    return s;
}

// Faithful decimal/scientific parse (strtod), F64 twin of str_parse_f32.
F64 str_parse_f64(const Str *s) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, s->c_str), s->count);
    double v = til_parse_double(p);
    uint64_t bits;
    if (float_hex_nearest_bits(s, 53, &bits)) memcpy(&v, &bits, sizeof(v));
    free(p);
    return (F64)v;
}

// F64 clone
F64 F64_clone(const F64 *v) { return *v; }

// U32 arithmetic

// U32 conversions
I64 U32_to_i64(U32 a) { return (I64)a; }
I32 U32_to_i32(U32 a) { return (I32)a; }
U32 U32_to_u32(U32 a) { return a; }
U64 U32_to_u64(U32 a) { return (U64)a; }
USize U32_to_usize(U32 a) { return (USize)a; }
F32 U32_to_f32(U32 a) { return (F32)a; }
U32 U32_from_i64(I64 v) { return (U32)v; }
U32 U32_from_i64_ext(const I64 *a) { return (U32)*a; }


// U32 clone
U32 U32_clone(const U32 *v) { return *v; }

// U64 arithmetic

// U64 comparisons
I64 U64_cmp(U64 a, U64 b) { return (a > b) ? 1 : (a < b) ? -1 : 0; }

// U64 conversions
U32 U64_to_u32(U64 a) { return (U32)a; }
I32 U64_to_i32(U64 a) { return (I32)a; }
I64 U64_to_i64(U64 a) { return (I64)a; }
U64 U64_to_u64(U64 a) { return a; }
USize U64_to_usize(U64 a) { return (USize)a; }
F32 U64_to_f32(U64 a) { return (F32)a; }

// U64 to_str
Str *U64_to_str_ext(U64 v) {
    char buf[32];
    snprintf(buf, 32, "%llu", v);
    USize len = (USize)strlen(buf);
    Str *s = malloc(sizeof(Str));
    TIL_OWN_SET(s->c_str, malloc(len + 1));
    memcpy(TIL_OWN_GET(I8, s->c_str), buf, len + 1);
    s->count = len;
    s->cap = len;
    return s;
}


// U64 clone
U64 U64_clone(const U64 *v) { return *v; }

// The Bool ops that used to live here (Bool_eq, not, band, bor, bxor) are
// gone: eq and not are core_funcs (the backend inlines every call), and
// band/bor/bxor had no til declaration left. and/or never lived here --
// they are lazy_funcs whose bodies compile into the generated C itself.

// Bool clone
Bool Bool_clone(const Bool *v) { return *v; }

// Pointer primitives (custom, not in libc). See ext.h for why these
// keep non-const inputs. ptr_add used to live here; it is a core_func
// now (every call site, including the variadic-args template, emits the
// pointer arithmetic inline).
void *to_ptr(void *a) { return a; }
void *deref(void *slot) { return *(void **)slot; }
void write_ptr(void *dest, void *val) { *(void **)dest = val; }
void til_closure_slot_take(void *slot, void *closure) { *(void **)slot = closure; }
void *til_closure_slot_pop(void *slot) {
    void *closure = *(void **)slot;
    *(void **)slot = NULL;
    return closure;
}
typedef struct {
    void *call;
    void *env;
    void (*drop)(void *);
    void *(*clone)(void *);
} TilClosureExt;

void *til_closure_slot_clone(void *slot) {
    TilClosureExt *src = *(TilClosureExt **)slot;
    TilClosureExt **holder = malloc(sizeof(*holder));
    if (src == NULL || src->drop == NULL) {
        *holder = src;
        return holder;
    }
    TilClosureExt *dst = malloc(sizeof(*dst));
    dst->call = src->call;
    dst->env = src->clone(src->env);
    dst->drop = src->drop;
    dst->clone = src->clone;
    *holder = dst;
    return holder;
}
// Release a closure a callable slot held before it is overwritten. A
// capture-free function's closure is static storage with drop == NULL, so
// it is left alone. This lives here rather than inline in the emitted
// assignment: there GCC can see the slot holding &fn__til_closure (a
// non-const static) and rejects the guarded free(...) with
// -Werror=free-nonheap-object under the native layout's libc free
// (test/fn_ptr.til, --usize=64).
void til_closure_drop(void *closure) {
    TilClosureExt *old = closure;
    if (old && old->drop) {
        old->drop(old->env);
        free(old);
    }
}
/* #211 follow-up: write a typed primitive into raw bytes. Used by the
 * AST interpreter to mirror writes through a payload-aliased binding
 * into the underlying enum's payload memory. */
void write_i64(void *dest, I64 val) { *(I64 *)dest = val; }
void write_u8(void *dest, U8 val)   { *(U8 *)dest  = val; }
void write_i8(void *dest, I8 val)   { *(I8 *)dest  = val; }
void write_i16(void *dest, I16 val) { *(I16 *)dest = val; }
void write_u16(void *dest, U16 val) { *(U16 *)dest = val; }
void write_i32(void *dest, I32 val) { *(I32 *)dest = val; }
void write_u32(void *dest, U32 val) { *(U32 *)dest = val; }
void write_u64(void *dest, U64 val) { *(U64 *)dest = val; }
void write_f32(void *dest, F32 val) { *(F32 *)dest = val; }
void write_f64(void *dest, F64 val) { *(F64 *)dest = val; }
void write_bool(void *dest, Bool val) { *(Bool *)dest = val; }
Bool ptr_eq(void *a, void *b) { return a == b; }
// Inline-scalar value words (interpreter): reinterpret a pointer-sized
// word as its integer bits and back. A primitive-typed interpreter value
// is its bytes zero-extended into the word itself, not a heap block.
#if UINTPTR_MAX >= UINT64_MAX
U64 word_bits(const void *w) { return (U64)(uintptr_t)w; }
void *bits_word(U64 b) { return (void *)(uintptr_t)b; }
#else
// A host whose word is narrower than 64 bits (issue #472: til for a 32-bit
// target, run under qemu). A value that fits the word is the word, as
// above. One that does not -- an I64 of -1, an F64, a U64 past 2^32 -- is
// kept in an 8-byte cell and the word is the cell's address: without that
// the interpreter cut every such value to 32 bits (0 - 1 printed
// 4294967295 and was not less than 0; Str.find's -1 never ended
// Str.split). The cells are one reserved region, so "is this word a cell"
// is a range test, and a value that happens to equal an address inside
// the region is given a cell too: then every word in the range is a cell.
// Real pointers never are: nothing else allocates there. A value has one
// cell however often it is made (an open-addressed table of cell
// indexes); cells are never freed, a word being copied without an owner.
// REM sys/mman.h here, not only where the allocator has it: wasm32 has no
// allocator of ours and is a narrow host too (CI run 3340, "call to
// undeclared function 'mmap'").
#ifndef _WIN32
#include <sys/mman.h>
#endif
#define TIL_WORD_CELLS ((size_t)1 << 24)
static U64 *til_word_cells;
static size_t til_word_cell_count;
static U32 *til_word_index;
static size_t til_word_index_cap;
static void *til_word_reserve(size_t bytes) {
#ifdef _WIN32
    void *region = VirtualAlloc(NULL, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (region == NULL) { fprintf(stderr, "til: cannot reserve the 64-bit scalar cells\n"); exit(1); }
    return region;
#else
    void *region = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (region == MAP_FAILED) { fprintf(stderr, "til: cannot reserve the 64-bit scalar cells\n"); exit(1); }
    return region;
#endif
}
static int til_word_is_cell(uintptr_t w) {
    uintptr_t base = (uintptr_t)til_word_cells;
    return til_word_cells != NULL && w >= base && w < base + TIL_WORD_CELLS * sizeof(U64);
}
static size_t til_word_slot(U64 b, size_t cap) {
    U64 h = b * 0x9E3779B97F4A7C15ULL;
    return (size_t)(h >> 32) & (cap - 1);
}
static void til_word_index_grow(void) {
    size_t cap = til_word_index_cap == 0 ? 1024 : til_word_index_cap * 2;
    U32 *index = calloc(cap, sizeof(U32));
    if (index == NULL) { fprintf(stderr, "til: out of memory for the 64-bit scalar cells\n"); exit(1); }
    for (size_t i = 0; i < til_word_cell_count; i++) {
        size_t slot = til_word_slot(til_word_cells[i], cap);
        while (index[slot] != 0) slot = (slot + 1) & (cap - 1);
        index[slot] = (U32)(i + 1);
    }
    free(til_word_index);
    til_word_index = index;
    til_word_index_cap = cap;
}
U64 word_bits(const void *w) {
    if (til_word_is_cell((uintptr_t)w)) return *(const U64 *)w;
    return (U64)(uintptr_t)w;
}
void *bits_word(U64 b) {
    if (b <= (U64)UINTPTR_MAX && !til_word_is_cell((uintptr_t)b)) return (void *)(uintptr_t)b;
    if (til_word_cells == NULL) til_word_cells = til_word_reserve(TIL_WORD_CELLS * sizeof(U64));
    if (til_word_cell_count * 2 >= til_word_index_cap) til_word_index_grow();
    size_t slot = til_word_slot(b, til_word_index_cap);
    while (til_word_index[slot] != 0) {
        U64 *cell = &til_word_cells[til_word_index[slot] - 1];
        if (*cell == b) return cell;
        slot = (slot + 1) & (til_word_index_cap - 1);
    }
    if (til_word_cell_count == TIL_WORD_CELLS) {
        fprintf(stderr, "til: more than %llu distinct 64-bit scalars on a 32-bit host\n", (unsigned long long)TIL_WORD_CELLS);
        exit(1);
    }
    til_word_cells[til_word_cell_count] = b;
    til_word_index[slot] = (U32)(til_word_cell_count + 1);
    return &til_word_cells[til_word_cell_count++];
}
#endif
U64 f32_word(F32 f) { union { F32 f; U32 u; } x; x.f = f; return (U64)x.u; }
F32 word_f32(U64 b) { union { F32 f; U32 u; } x; x.u = (U32)b; return x.f; }
U64 f32_bits_fma(U64 a, U64 b, U64 c) {
    return f32_word(fmaf(word_f32(a), word_f32(b), word_f32(c)));
}
/* F64 <-> U64 bit words and operate-on-bits helpers: the interpreter's
 * F64 arithmetic. Its til source is compiled by the previous bootstrap
 * compiler (no F64 type there yet), so values travel as U64 words and
 * the actual double math happens here. */
U64 f64_word(F64 f) { union { F64 f; U64 u; } x; x.f = f; return x.u; }
F64 word_f64(U64 b) { union { F64 f; U64 u; } x; x.u = b; return x.f; }
U64 f64_bits_add(U64 a, U64 b) { return f64_word(word_f64(a) + word_f64(b)); }
U64 f64_bits_sub(U64 a, U64 b) { return f64_word(word_f64(a) - word_f64(b)); }
U64 f64_bits_mul(U64 a, U64 b) { return f64_word(word_f64(a) * word_f64(b)); }
U64 f64_bits_div(U64 a, U64 b) { return f64_word(word_f64(a) / word_f64(b)); }
U64 f64_bits_fma(U64 a, U64 b, U64 c) {
    return f64_word(fma(word_f64(a), word_f64(b), word_f64(c)));
}
I64 f64_bits_cmp(U64 a, U64 b) { return F64_cmp(word_f64(a), word_f64(b)); }
U64 str_parse_f64_bits(const Str *s) { return f64_word(str_parse_f64(s)); }
Str *f64_bits_to_str(U64 b) { return F64_to_str(word_f64(b)); }
Str *f64_bits_to_repr(U64 b) { return F64_to_repr(word_f64(b)); }
U64 f64_bits_from_i64(I64 v) { return f64_word((F64)v); }
// Ownership sink for inline-scalar words: consumes an own Dynamic that
// holds VALUE BITS (not a heap pointer), so nothing must be freed.
void word_drop(void *w) { (void)w; }
// Interpreter scalar-word arenas: fixed static storage so slot addresses
// are immortal (no realloc, no runtime teardown). Sizes mirror the til
// constants DISPATCH_SCRATCH_SLOTS / WORD_RING_SLOTS.
static U64 til_dispatch_scratch[4096];
void *dispatch_scratch_base(void) { return til_dispatch_scratch; }
static U64 til_word_ring[4096];
void *word_ring_base(void) { return til_word_ring; }
void eprint_single(const Str *s) { fwrite(TIL_OWN_GET(I8, s->c_str), 1, (size_t)s->count, stderr); }

// CLI arg parsing

// --- System primitives ---
// These use the codegen Str layout: { U8 *c_str, U64 count, U64 cap }.

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} DocBuf;

typedef struct {
    char **items;
    size_t len;
    size_t cap;
} DocPageList;

typedef struct {
    const char *since;
    size_t since_len;
    const char *deprecated;
    size_t deprecated_len;
    int hidden;
} DocProps;

static char *doc_org_cached_path = NULL;
static DocBuf doc_org_cached_info = {0};
static DocBuf doc_org_cached_docs = {0};

static void doc_die_alloc(const char *what) {
    fprintf(stderr, "%s: allocation failed\n", what);
    exit(1);
}

static Str *str_from_bytes(const char *data, size_t len, const char *what) {
    char *buf = malloc(len + 1);
    if (!buf) doc_die_alloc(what);
    memcpy(buf, data, len);
    buf[len] = '\0';
    Str *s = malloc(sizeof(Str));
    if (!s) doc_die_alloc(what);
    TIL_OWN_SET(s->c_str, (I8 *)buf);
    s->count = (USize)len;
    s->cap = (USize)len;
    return s;
}

static void doc_buf_free(DocBuf *buf) {
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

static void doc_buf_reserve(DocBuf *buf, size_t add) {
    if (add > SIZE_MAX - buf->len) doc_die_alloc("doc_buf_reserve");
    size_t need = buf->len + add;
    if (need <= buf->cap) return;
    size_t cap = buf->cap ? buf->cap : 4096;
    while (cap < need) {
        if (cap > SIZE_MAX / 2) {
            cap = need;
            break;
        }
        cap *= 2;
    }
    char *data = realloc(buf->data, cap);
    if (!data) doc_die_alloc("doc_buf_reserve");
    buf->data = data;
    buf->cap = cap;
}

static void doc_buf_append(DocBuf *buf, const char *data, size_t len) {
    if (len == 0) return;
    doc_buf_reserve(buf, len);
    memcpy(buf->data + buf->len, data, len);
    buf->len += len;
}

static void doc_buf_append_cstr(DocBuf *buf, const char *s) {
    doc_buf_append(buf, s, strlen(s));
}

static void doc_buf_append_ch(DocBuf *buf, char ch) {
    doc_buf_reserve(buf, 1);
    buf->data[buf->len++] = ch;
}

static void doc_pack_entry(DocBuf *packed, const char *name, size_t name_len, const char *value, size_t value_len) {
    if (name_len == 0 || value_len == 0) return;
    doc_buf_append(packed, name, name_len);
    doc_buf_append_ch(packed, 1);
    doc_buf_append(packed, value, value_len);
    doc_buf_append_ch(packed, 2);
}

static void trim_range(const char **start, const char **end) {
    while (*start < *end && ((*start)[0] == '\n' || (*start)[0] == '\r')) (*start)++;
    while (*end > *start && ((*end)[-1] == '\n' || (*end)[-1] == '\r')) (*end)--;
}

static void trim_spaces(const char **start, const char **end) {
    while (*start < *end && ((*start)[0] == ' ' || (*start)[0] == '\t')) (*start)++;
    while (*end > *start && ((*end)[-1] == ' ' || (*end)[-1] == '\t')) (*end)--;
}

static int range_starts_with(const char *start, const char *end, const char *prefix) {
    size_t n = strlen(prefix);
    return (size_t)(end - start) >= n && memcmp(start, prefix, n) == 0;
}

static int range_eq_cstr(const char *start, const char *end, const char *s) {
    size_t n = strlen(s);
    return (size_t)(end - start) == n && memcmp(start, s, n) == 0;
}

static const char *find_bytes_range(const char *start, const char *end, const char *needle) {
    size_t n = strlen(needle);
    if (n == 0) return start;
    for (const char *p = start; p + n <= end; p++) {
        if (memcmp(p, needle, n) == 0) return p;
    }
    return NULL;
}

static const char *find_line_prefix(const char *start, const char *end, const char *prefix) {
    size_t n = strlen(prefix);
    for (const char *p = start; p + n <= end; p++) {
        if ((p == start || p[-1] == '\n') && memcmp(p, prefix, n) == 0) return p;
    }
    return NULL;
}

static char *read_file_cstr_or_die(const char *path, size_t *len_out) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "doc_org_load: could not open '%s'\n", path);
        exit(1);
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fprintf(stderr, "doc_org_load: could not seek '%s'\n", path);
        exit(1);
    }
    long len = ftell(f);
    if (len < 0) {
        fprintf(stderr, "doc_org_load: could not tell '%s'\n", path);
        exit(1);
    }
    if (fseek(f, 0, SEEK_SET) != 0) {
        fprintf(stderr, "doc_org_load: could not rewind '%s'\n", path);
        exit(1);
    }
    char *buf = malloc((size_t)len + 1);
    if (!buf) doc_die_alloc("doc_org_load");
    if (fread(buf, 1, (size_t)len, f) != (size_t)len) {
        fprintf(stderr, "doc_org_load: could not read '%s'\n", path);
        exit(1);
    }
    fclose(f);
    buf[len] = '\0';
    *len_out = (size_t)len;
    return buf;
}

static char *dirname_dup_cstr(const char *path) {
    const char *slash = strrchr(path, '/');
#ifdef _WIN32
    const char *backslash = strrchr(path, '\\');
    if (backslash && (!slash || backslash > slash)) slash = backslash;
#endif
    if (!slash) return dup_n(".", 1);
    return dup_n(path, (size_t)(slash - path));
}

static int page_is_core_org(const char *page, size_t len) {
    const char *prefix = "src/core/";
    const char *suffix = ".org";
    size_t prefix_len = strlen(prefix);
    size_t suffix_len = strlen(suffix);
    return len > prefix_len + suffix_len
        && memcmp(page, prefix, prefix_len) == 0
        && memcmp(page + len - suffix_len, suffix, suffix_len) == 0;
}

static int page_list_has(DocPageList *pages, const char *page, size_t len) {
    for (size_t i = 0; i < pages->len; i++) {
        if (strlen(pages->items[i]) == len && memcmp(pages->items[i], page, len) == 0) return 1;
    }
    return 0;
}

static void page_list_add(DocPageList *pages, const char *page, size_t len) {
    if (page_list_has(pages, page, len)) return;
    if (pages->len == pages->cap) {
        size_t cap = pages->cap ? pages->cap * 2 : 32;
        char **items = realloc(pages->items, cap * sizeof(char *));
        if (!items) doc_die_alloc("page_list_add");
        pages->items = items;
        pages->cap = cap;
    }
    pages->items[pages->len++] = dup_n(page, len);
    if (!pages->items[pages->len - 1]) doc_die_alloc("page_list_add");
}

static void page_list_free(DocPageList *pages) {
    for (size_t i = 0; i < pages->len; i++) free(pages->items[i]);
    free(pages->items);
    pages->items = NULL;
    pages->len = 0;
    pages->cap = 0;
}

static void parse_index_pages(const char *index, size_t len, DocPageList *pages) {
    const char *end = index + len;
    const char *p = index;
    while ((p = find_bytes_range(p, end, "[[file:")) != NULL) {
        const char *page_start = p + 7;
        const char *page_end = find_bytes_range(page_start, end, "::#");
        if (!page_end) {
            fprintf(stderr, "doc_org_load: malformed file link in index\n");
            exit(1);
        }
        size_t page_len = (size_t)(page_end - page_start);
        if (page_is_core_org(page_start, page_len)) page_list_add(pages, page_start, page_len);
        p = page_end + 3;
    }
    if (pages->len == 0) {
        fprintf(stderr, "doc_org_load: no src/core org pages found in index\n");
        exit(1);
    }
}

static void parse_property_line(const char *line_start, const char *line_end, DocProps *props) {
    const char *start = line_start;
    const char *end = line_end;
    trim_spaces(&start, &end);
    if (range_starts_with(start, end, ":since:")) {
        start += 7;
        trim_spaces(&start, &end);
        props->since = start;
        props->since_len = (size_t)(end - start);
    } else if (range_starts_with(start, end, ":deprecated:")) {
        start += 12;
        trim_spaces(&start, &end);
        props->deprecated = start;
        props->deprecated_len = (size_t)(end - start);
    }
}

static void parse_properties(const char *start, const char *end, DocProps *props) {
    const char *p = start;
    while (p < end) {
        const char *line_end = memchr(p, '\n', (size_t)(end - p));
        if (!line_end) line_end = end;
        parse_property_line(p, line_end, props);
        p = line_end < end ? line_end + 1 : end;
    }
}

static int line_false_value(const char *start, const char *end) {
    trim_spaces(&start, &end);
    return range_eq_cstr(start, end, "false") || range_eq_cstr(start, end, "nil") || range_eq_cstr(start, end, "no");
}

static void parse_raw_doc_meta_line(const char *line_start, const char *line_end, DocProps *props, DocBuf *body) {
    const char *start = line_start;
    const char *end = line_end;
    trim_spaces(&start, &end);
    if (range_starts_with(start, end, "#+doc:")) {
        start += 6;
        if (line_false_value(start, end)) props->hidden = 1;
        return;
    }
    if (range_starts_with(start, end, "#+since:")) {
        start += 8;
        trim_spaces(&start, &end);
        props->since = start;
        props->since_len = (size_t)(end - start);
        return;
    }
    if (range_starts_with(start, end, "#+deprecated:")) {
        start += 13;
        trim_spaces(&start, &end);
        props->deprecated = start;
        props->deprecated_len = (size_t)(end - start);
        return;
    }
    if (range_starts_with(start, end, "#+group:")) return;
    if (body->len > 0) doc_buf_append_ch(body, '\n');
    doc_buf_append(body, line_start, (size_t)(line_end - line_start));
}

static void append_doc_value(DocBuf *value, DocProps props, const char *body_start, const char *body_end) {
    trim_range(&body_start, &body_end);
    if (props.since_len > 0) {
        doc_buf_append_cstr(value, "Since: ");
        doc_buf_append(value, props.since, props.since_len);
        doc_buf_append_ch(value, '\n');
    }
    if (props.deprecated_len > 0) {
        doc_buf_append_cstr(value, "Deprecated: ");
        doc_buf_append(value, props.deprecated, props.deprecated_len);
        doc_buf_append_ch(value, '\n');
    }
    if (value->len > 0 && body_start < body_end) doc_buf_append_ch(value, '\n');
    doc_buf_append(value, body_start, (size_t)(body_end - body_start));
}

static void pack_doc_from_body(DocBuf *docs, const char *name, size_t name_len, DocProps props, const char *body_start, const char *body_end) {
    if (props.hidden) return;
    DocBuf value = {0};
    append_doc_value(&value, props, body_start, body_end);
    doc_pack_entry(docs, name, name_len, value.data, value.len);
    doc_buf_free(&value);
}

static void pack_doc_from_raw(DocBuf *docs, const char *name, size_t name_len, const char *raw, size_t raw_len) {
    DocProps props = {0};
    DocBuf body = {0};
    const char *p = raw;
    const char *end = raw + raw_len;
    while (p < end) {
        const char *line_end = memchr(p, '\n', (size_t)(end - p));
        if (!line_end) line_end = end;
        parse_raw_doc_meta_line(p, line_end, &props, &body);
        p = line_end < end ? line_end + 1 : end;
    }
    if (!props.hidden) {
        DocBuf value = {0};
        const char *body_start = body.data ? body.data : "";
        const char *body_end = body_start + body.len;
        append_doc_value(&value, props, body_start, body_end);
        doc_pack_entry(docs, name, name_len, value.data, value.len);
        doc_buf_free(&value);
    }
    doc_buf_free(&body);
}

static int method_kind_len(const char *line, const char *end) {
    const char *kinds[] = {"func", "proc", "test", "macro", "ext_func", "ext_proc", "core_func", "core_proc"};
    for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
        size_t n = strlen(kinds[i]);
        if ((size_t)(end - line) > n && memcmp(line, kinds[i], n) == 0 && line[n] == ' ') return (int)n;
    }
    return 0;
}

static void pack_pending_member_doc(DocBuf *docs, const char *member_name, size_t member_name_len, DocBuf *pending_doc) {
    if (pending_doc->len > 0) {
        pack_doc_from_raw(docs, member_name, member_name_len, pending_doc->data, pending_doc->len);
        pending_doc->len = 0;
    }
}

static void append_qualified_info(DocBuf *out, const char *prefix, const char *type_name, size_t type_len, const char *member, size_t member_len, const char *suffix, size_t suffix_len) {
    doc_buf_append_cstr(out, prefix);
    doc_buf_append(out, type_name, type_len);
    doc_buf_append_ch(out, '.');
    doc_buf_append(out, member, member_len);
    doc_buf_append(out, suffix, suffix_len);
}

static void parse_struct_field_line(DocBuf *info, DocBuf *docs, const char *type_name, size_t type_len, const char *line, const char *line_end, DocBuf *pending_doc) {
    const char *name = line;
    while (name < line_end) {
        const char *word_end = name;
        while (word_end < line_end && *word_end != ' ' && *word_end != '\t' && *word_end != ':') word_end++;
        if ((range_eq_cstr(name, word_end, "own") || range_eq_cstr(name, word_end, "ref") || range_eq_cstr(name, word_end, "shallow") || range_eq_cstr(name, word_end, "mut")) && word_end < line_end) {
            name = word_end;
            while (name < line_end && (*name == ' ' || *name == '\t')) name++;
        } else {
            break;
        }
    }
    const char *name_end = name;
    while (name_end < line_end && *name_end != ' ' && *name_end != '\t' && *name_end != ':') name_end++;
    if (name == name_end) return;
    DocBuf qual = {0};
    append_qualified_info(&qual, "", type_name, type_len, name, (size_t)(name_end - name), "", 0);
    DocBuf value = {0};
    doc_buf_append_cstr(&value, "field ");
    doc_buf_append(&value, line, (size_t)(name - line));
    doc_buf_append(&value, qual.data, qual.len);
    doc_buf_append(&value, name_end, (size_t)(line_end - name_end));
    doc_pack_entry(info, qual.data, qual.len, value.data, value.len);
    pack_pending_member_doc(docs, qual.data, qual.len, pending_doc);
    doc_buf_free(&qual);
    doc_buf_free(&value);
}

static void parse_enum_variant_line(DocBuf *info, DocBuf *docs, const char *type_name, size_t type_len, const char *line, const char *line_end, DocBuf *pending_doc) {
    const char *name = line;
    const char *name_end = name;
    while (name_end < line_end && *name_end != ' ' && *name_end != '\t' && *name_end != ':') name_end++;
    if (name == name_end) return;
    DocBuf qual = {0};
    append_qualified_info(&qual, "", type_name, type_len, name, (size_t)(name_end - name), "", 0);
    DocBuf value = {0};
    append_qualified_info(&value, "variant ", type_name, type_len, name, (size_t)(name_end - name), name_end, (size_t)(line_end - name_end));
    doc_pack_entry(info, qual.data, qual.len, value.data, value.len);
    pack_pending_member_doc(docs, qual.data, qual.len, pending_doc);
    doc_buf_free(&qual);
    doc_buf_free(&value);
}

static void parse_namespace_member_line(DocBuf *info, DocBuf *docs, const char *type_name, size_t type_len, const char *line, const char *line_end, DocBuf *pending_doc) {
    int kind_len = method_kind_len(line, line_end);
    const char *name = line;
    const char *prefix = "member ";
    size_t prefix_len = strlen(prefix);
    if (kind_len > 0) {
        name = line + kind_len + 1;
        prefix = line;
        prefix_len = (size_t)kind_len + 1;
    }
    const char *name_end = name;
    while (name_end < line_end && *name_end != ' ' && *name_end != '\t' && *name_end != '(' && *name_end != ':') name_end++;
    if (name == name_end) return;
    DocBuf qual = {0};
    append_qualified_info(&qual, "", type_name, type_len, name, (size_t)(name_end - name), "", 0);
    DocBuf value = {0};
    doc_buf_append(&value, prefix, prefix_len);
    doc_buf_append(&value, type_name, type_len);
    doc_buf_append_ch(&value, '.');
    doc_buf_append(&value, name, (size_t)(name_end - name));
    doc_buf_append(&value, name_end, (size_t)(line_end - name_end));
    doc_pack_entry(info, qual.data, qual.len, value.data, value.len);
    pack_pending_member_doc(docs, qual.data, qual.len, pending_doc);
    doc_buf_free(&qual);
    doc_buf_free(&value);
}

static void append_members_from_info(DocBuf *info_blob, DocBuf *docs_blob, const char *entry_name, size_t entry_name_len, const char *info, size_t info_len) {
    const char *end = info + info_len;
    int is_struct = range_starts_with(info, end, "struct ");
    int is_enum = range_starts_with(info, end, "enum ");
    if (!is_struct && !is_enum) return;
    const char *p = memchr(info, '\n', info_len);
    if (!p) return;
    p++;
    int in_namespace = 0;
    DocBuf pending_doc = {0};
    while (p < end) {
        const char *line_end = memchr(p, '\n', (size_t)(end - p));
        if (!line_end) line_end = end;
        const char *line = p;
        trim_spaces(&line, &line_end);
        if (line < line_end) {
            if (range_eq_cstr(line, line_end, "}")) break;
            if (range_eq_cstr(line, line_end, "namespace:")) {
                in_namespace = 1;
            } else if (range_starts_with(line, line_end, "///")) {
                const char *doc_start = line + 3;
                if (doc_start < line_end && *doc_start == ' ') doc_start++;
                if (pending_doc.len > 0) doc_buf_append_ch(&pending_doc, '\n');
                doc_buf_append(&pending_doc, doc_start, (size_t)(line_end - doc_start));
            } else if (in_namespace) {
                parse_namespace_member_line(info_blob, docs_blob, entry_name, entry_name_len, line, line_end, &pending_doc);
            } else if (is_struct) {
                parse_struct_field_line(info_blob, docs_blob, entry_name, entry_name_len, line, line_end, &pending_doc);
            } else {
                parse_enum_variant_line(info_blob, docs_blob, entry_name, entry_name_len, line, line_end, &pending_doc);
            }
        }
        p = line_end < end ? line_end + 1 : end;
    }
    doc_buf_free(&pending_doc);
}

static const char *next_org_heading(const char *start, const char *end) {
    for (const char *p = start; p + 3 <= end; p++) {
        if (p[0] == '\n' && p[1] == '*' && p[2] == ' ') return p + 1;
    }
    return end;
}

static void parse_org_entry(DocBuf *info_blob, DocBuf *docs_blob, const char *name, size_t name_len, const char *section_start, const char *section_end) {
    DocProps props = {0};
    const char *body_start = section_start;
    if (range_starts_with(body_start, section_end, ":PROPERTIES:\n")) {
        const char *props_start = body_start + strlen(":PROPERTIES:\n");
        const char *props_end = find_line_prefix(props_start, section_end, ":END:");
        if (!props_end) {
            fprintf(stderr, "doc_org_load: unterminated property drawer for '%.*s'\n", (int)name_len, name);
            exit(1);
        }
        parse_properties(props_start, props_end, &props);
        const char *props_line_end = memchr(props_end, '\n', (size_t)(section_end - props_end));
        body_start = props_line_end ? props_line_end + 1 : section_end;
        if (body_start < section_end && *body_start == '\n') body_start++;
    }

    const char *last_begin = NULL;
    const char *last_end = NULL;
    const char *search = body_start;
    while (search < section_end) {
        const char *begin = find_line_prefix(search, section_end, "#+begin_src");
        if (!begin) break;
        const char *end_marker = find_line_prefix(begin, section_end, "#+end_src");
        if (!end_marker) {
            fprintf(stderr, "doc_org_load: unterminated source block for '%.*s'\n", (int)name_len, name);
            exit(1);
        }
        last_begin = begin;
        last_end = end_marker;
        const char *end_line = memchr(end_marker, '\n', (size_t)(section_end - end_marker));
        search = end_line ? end_line + 1 : section_end;
    }

    const char *body_end = last_begin ? last_begin : section_end;
    pack_doc_from_body(docs_blob, name, name_len, props, body_start, body_end);

    if (last_begin) {
        const char *begin_line_end = memchr(last_begin, '\n', (size_t)(section_end - last_begin));
        if (!begin_line_end) {
            fprintf(stderr, "doc_org_load: malformed source block for '%.*s'\n", (int)name_len, name);
            exit(1);
        }
        const char *info_start = begin_line_end + 1;
        const char *info_end = last_end;
        trim_range(&info_start, &info_end);
        doc_pack_entry(info_blob, name, name_len, info_start, (size_t)(info_end - info_start));
        append_members_from_info(info_blob, docs_blob, name, name_len, info_start, (size_t)(info_end - info_start));
    }
}

static void parse_org_page(const char *path, DocBuf *info_blob, DocBuf *docs_blob) {
    size_t len = 0;
    char *content = read_file_cstr_or_die(path, &len);
    const char *end = content + len;
    const char *p = content;
    while (p < end) {
        if ((p == content || p[-1] == '\n') && p + 2 <= end && p[0] == '*' && p[1] == ' ') {
            const char *line_end = memchr(p, '\n', (size_t)(end - p));
            if (!line_end) line_end = end;
            const char *name_start = p + 2;
            const char *name_end = line_end;
            trim_spaces(&name_start, &name_end);
            const char *section_start = line_end < end ? line_end + 1 : end;
            const char *section_end = next_org_heading(section_start, end);
            parse_org_entry(info_blob, docs_blob, name_start, (size_t)(name_end - name_start), section_start, section_end);
            p = section_end;
        } else {
            const char *line_end = memchr(p, '\n', (size_t)(end - p));
            p = line_end ? line_end + 1 : end;
        }
    }
    free(content);
}

static void doc_org_rebuild_cache(const char *index_path) {
    size_t index_len = 0;
    char *index = read_file_cstr_or_die(index_path, &index_len);
    DocPageList pages = {0};
    parse_index_pages(index, index_len, &pages);

    char *base_dir = dirname_dup_cstr(index_path);
    doc_buf_free(&doc_org_cached_info);
    doc_buf_free(&doc_org_cached_docs);
    for (size_t i = 0; i < pages.len; i++) {
        char *full = path_join(base_dir, pages.items[i]);
        if (!full) doc_die_alloc("doc_org_load");
        parse_org_page(full, &doc_org_cached_info, &doc_org_cached_docs);
        free(full);
    }
    free(base_dir);
    free(index);
    page_list_free(&pages);
}

static void doc_org_ensure_cache(const Str *index_path) {
    char *path = dup_n(TIL_OWN_GET(I8, index_path->c_str), index_path->count);
    if (!path) doc_die_alloc("doc_org_load");
    if (doc_org_cached_path && strcmp(doc_org_cached_path, path) == 0) {
        free(path);
        return;
    }
    free(doc_org_cached_path);
    doc_org_cached_path = path;
    doc_org_rebuild_cache(doc_org_cached_path);
}

Str *doc_org_load_core_info(const Str *index_path) {
    doc_org_ensure_cache(index_path);
    return str_from_bytes(doc_org_cached_info.data ? doc_org_cached_info.data : "", doc_org_cached_info.len, "doc_org_load_core_info");
}

Str *doc_org_load_core_docs(const Str *index_path) {
    doc_org_ensure_cache(index_path);
    return str_from_bytes(doc_org_cached_docs.data ? doc_org_cached_docs.data : "", doc_org_cached_docs.len, "doc_org_load_core_docs");
}

Str *doc_blob_lookup(const Str *blob, const Str *name) {
    USize i = 0;
    while (i < blob->count) {
        USize sep1 = i;
        while (sep1 < blob->count && (U8)TIL_OWN_GET(I8, blob->c_str)[sep1] != 1) sep1++;
        if (sep1 >= blob->count) return ext_str_box_bytes((const char *)"", (size_t)(0));

        USize sep2 = sep1 + 1;
        while (sep2 < blob->count && (U8)TIL_OWN_GET(I8, blob->c_str)[sep2] != 2) sep2++;

        if (sep1 - i == name->count && memcmp(TIL_OWN_GET(I8, blob->c_str) + i, TIL_OWN_GET(I8, name->c_str), (size_t)name->count) == 0) {
            USize len = sep2 - sep1 - 1;
            char *buf = malloc((size_t)len + 1);
            if (!buf) {
                fprintf(stderr, "doc_blob_lookup: allocation failed\n");
                exit(1);
            }
            memcpy(buf, TIL_OWN_GET(I8, blob->c_str) + sep1 + 1, (size_t)len);
            buf[len] = '\0';

            Str *s = malloc(sizeof(Str));
            if (!s) {
                fprintf(stderr, "doc_blob_lookup: Str allocation failed\n");
                exit(1);
            }
            TIL_OWN_SET(s->c_str, (I8 *)buf);
            s->count = len;
            s->cap = len;
            return s;
        }

        i = sep2 + 1;
    }
    return ext_str_box_bytes((const char *)"", (size_t)(0));
}

// A capture redirects BOTH stdout and stderr into a file, so anything that
// dies while it is active (a panic, an exit(1) out of the typer or the
// interpreter) writes its diagnostic into that file and takes the process
// down before the REPL ever reads it back -- the user just sees the prompt
// vanish with no message. That is how an ordinary interpreter panic on
// `"hi".c_str` presented: `til repl` silently exiting.
//
// Restore the real stderr on the way out and replay whatever the capture
// swallowed. On the normal path stdio_capture_end has already reset the fds,
// so this is a no-op; it only fires when a capture was still open at exit.
static void stdio_capture_atexit(void) {
    if (stdio_capture_stderr_fd == -1) return;
    fflush(stdout);
    fflush(stderr);
    if (TIL_DUP2(stdio_capture_stderr_fd, TIL_FILENO(stderr)) < 0) return;
    if (!stdio_capture_path) return;
    FILE *cap = fopen(stdio_capture_path, "rb");
    if (!cap) return;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, cap)) > 0) fwrite(buf, 1, n, stderr);
    fclose(cap);
    fflush(stderr);
}

void stdio_capture_begin(const Str *path) {
    if (stdio_capture_stdout_fd != -1 || stdio_capture_stderr_fd != -1) {
        fprintf(stderr, "stdio_capture_begin: capture already active\n");
        exit(1);
    }
    fflush(stdout);
    fflush(stderr);

    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    int fd = TIL_OPEN(p, TIL_O_WRONLY | TIL_O_CREAT | TIL_O_TRUNC | TIL_O_BINARY, 0666);
    if (fd < 0) { free(p); stdio_capture_fail("stdio_capture_begin: open"); }
    // Kept so stdio_capture_atexit can replay the file if we die mid-capture.
    free(stdio_capture_path);
    stdio_capture_path = p;
    if (!stdio_capture_atexit_armed) {
        stdio_capture_atexit_armed = 1;
        atexit(stdio_capture_atexit);
    }

    stdio_capture_stdout_fd = TIL_DUP(TIL_FILENO(stdout));
    if (stdio_capture_stdout_fd < 0) stdio_capture_fail("stdio_capture_begin: dup stdout");
    stdio_capture_stderr_fd = TIL_DUP(TIL_FILENO(stderr));
    if (stdio_capture_stderr_fd < 0) stdio_capture_fail("stdio_capture_begin: dup stderr");

    if (TIL_DUP2(fd, TIL_FILENO(stdout)) < 0) stdio_capture_fail("stdio_capture_begin: dup2 stdout");
    if (TIL_DUP2(fd, TIL_FILENO(stderr)) < 0) stdio_capture_fail("stdio_capture_begin: dup2 stderr");
    if (TIL_CLOSE(fd) != 0) stdio_capture_fail("stdio_capture_begin: close");
}

void stdio_capture_end(void) {
    if (stdio_capture_stdout_fd == -1 || stdio_capture_stderr_fd == -1) {
        fprintf(stderr, "stdio_capture_end: capture not active\n");
        exit(1);
    }
    fflush(stdout);
    fflush(stderr);
    if (TIL_DUP2(stdio_capture_stdout_fd, TIL_FILENO(stdout)) < 0) stdio_capture_fail("stdio_capture_end: restore stdout");
    if (TIL_DUP2(stdio_capture_stderr_fd, TIL_FILENO(stderr)) < 0) stdio_capture_fail("stdio_capture_end: restore stderr");
    if (TIL_CLOSE(stdio_capture_stdout_fd) != 0) stdio_capture_fail("stdio_capture_end: close stdout");
    if (TIL_CLOSE(stdio_capture_stderr_fd) != 0) stdio_capture_fail("stdio_capture_end: close stderr");
    stdio_capture_stdout_fd = -1;
    stdio_capture_stderr_fd = -1;
}

// --- File handle I/O ---

// Reserve an empty file in the caller's tmp/, never the system temp dir.
Str *cfile_temp_path(I32 *error) {
    char name[] = "tmp/til-XXXXXX";
#ifdef _WIN32
    int fd;
    do {
        memcpy(name, "tmp/til-XXXXXX", sizeof(name));
        *error = _mktemp_s(name, sizeof(name));
        if (*error) return ext_str_box_bytes("", 0);
        fd = _open(name, _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
    } while (fd < 0 && errno == EEXIST);
#else
    int fd = mkstemp(name);
#endif
    if (fd < 0) { *error = errno; return ext_str_box_bytes("", 0); }
    if (TIL_CLOSE(fd) != 0) {
        *error = errno;
        remove(name);
        return ext_str_box_bytes("", 0);
    }
    *error = 0;
    return ext_str_box_bytes(name, strlen(name));
}

Str *cfile_error_message(I32 error) {
    const char *msg = strerror(error);
    return ext_str_box_bytes(msg, strlen(msg));
}

void *cfile_open_checked(const Str *path, I32 mode, I32 *error) {
    static const char *const modes[] = { "rb", "wb", "r+b", "ab", "wbx" };
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    FILE *f = NULL;
    if (mode < 0 || (size_t)mode >= sizeof(modes)/sizeof(modes[0])) *error = EINVAL;
    else {
        f = fopen(p, modes[mode]);
        *error = f ? 0 : errno;
    }
    free(p);
    return (void *)f;
}

static void *file_open_or_exit(const Str *path, I32 mode, const char *operation) {
    I32 error;
    void *handle = cfile_open_checked(path, mode, &error);
    if (error) {
        fprintf(stderr, "%s: could not open '%.*s': %s\n", operation, (int)path->count,
                (const char *)TIL_OWN_GET(I8, path->c_str), strerror(error));
        exit(1);
    }
    return handle;
}

void *cfile_open(const Str *path, Bool is_write) {
    return file_open_or_exit(path, is_write ? 1 : 0, "cfile_open");
}

I32 cfile_close_checked(const void *handle) {
    return fclose((FILE *)handle) == 0 ? 0 : errno;
}

void cfile_close(const void *handle) {
    if (!handle) {
        fprintf(stderr, "cfile_close: file not open\n");
        exit(1);
    }
    // Where a failed write actually surfaces. Writes are buffered, so a
    // full disk or a quota limit usually leaves fwrite happy and fails at
    // the flush fclose performs -- checking only the write would miss it.
    // The buffer is gone either way: fclose frees the stream even when it
    // reports failure, so there is nothing to retry, only something to
    // report before the caller believes its data is on disk.
    I32 error = cfile_close_checked(handle);
    if (error) {
        fprintf(stderr, "cfile_close: %s\n", strerror(error));
        exit(1);
    }
}

I32 cfile_write_checked(const void *handle, const Str *s) {
    size_t put = fwrite(TIL_OWN_GET(I8, s->c_str), 1, (size_t)s->count, (FILE *)handle);
    return put == (size_t)s->count ? 0 : errno;
}

void cfile_write_str(const void *handle, const Str *s) {
    if (!handle) {
        fprintf(stderr, "cfile_write_str: file not open\n");
        exit(1);
    }
    // A short write means the bytes did not go out -- disk full, quota
    // exceeded, a broken pipe. Discarding fwrite's return let writefile
    // report success having written nothing (copy_file above already
    // compares it; this was the one write path that did not).
    I32 error = cfile_write_checked(handle, s);
    if (error) {
        fprintf(stderr, "cfile_write_str: %s\n", strerror(error));
        exit(1);
    }
}

// Open a file for in-place update ("r+b"): reads and writes are both
// allowed and the cursor can move freely with cfile_seek, so small
// regions can be patched without rewriting the whole file.
void *cfile_open_update(const Str *path) {
    return file_open_or_exit(path, 2, "cfile_open_update");
}

// Open a file for appending ("ab"): every write goes to the end of the
// file and existing contents are kept, unlike cfile_open's "wb" which
// truncates. The file is created when it does not exist.
void *cfile_open_append(const Str *path) {
    return file_open_or_exit(path, 3, "cfile_open_append");
}

// True when `path` names an existing directory entry. stat, not fopen:
// a directory or a file the process cannot read still exists.
Bool cfile_exists(const Str *path) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    struct stat st;
    int rc = stat(p, &st);
    free(p);
    return rc == 0;
}

// Current cursor position as a byte offset from the start of the file.
I64 cfile_tell(const void *handle) {
    I32 error;
    I64 pos = cfile_tell_checked(handle, &error);
    if (error) {
        fprintf(stderr, "cfile_tell: %s\n", strerror(error));
        exit(1);
    }
    return pos;
}

I64 cfile_tell_checked(const void *handle, I32 *error) {
    *error = 0;
    if (!handle) {
        fprintf(stderr, "cfile_tell: file not open\n");
        exit(1);
    }
    // -1 is ftell's error report, not a position. Passing it through made
    // File.tell answer "-1 bytes from the start", which callers then use
    // as a size (seek_end(0) + tell() is how a file's length is measured
    // here) or as a seek target.
#ifndef _WIN32
    // A file opened for append is written at its end whatever a seek said
    // (C11 7.21.5.3p6), and C libraries disagree about ftell after such a
    // write. glibc answers where the file ends. So does macOS for a program
    // linked without Apple's SDK; for one linked with it, the same library
    // answers the seek's position plus the bytes written: one test printed
    // 4 or 18 for one file on one Mac, by how the program was linked (CI
    // run 3186, test/templeos/script_str_runtime.til). The descriptor knows:
    // an O_APPEND write leaves its offset at the end of the file. Flushed
    // first, so that what was written has reached it.
    int flags = fcntl(fileno((FILE *)handle), F_GETFL);
    if (flags == -1) {
        *error = errno;
        return -1;
    }
    if (flags & O_APPEND) {
        if (fflush((FILE *)handle) != 0) {
            *error = errno;
            return -1;
        }
        I64 end = (I64)lseek(fileno((FILE *)handle), 0, SEEK_CUR);
        if (end < 0) *error = errno;
        return end;
    }
#endif
    I64 pos = (I64)TIL_FTELL((FILE *)handle);
    if (pos < 0) *error = errno;
    return pos;
}

I32 cfile_seek_checked(const void *handle, I64 offset, I32 origin) {
    int whence;
    switch (origin) {
    case 0: whence = SEEK_SET; break;
    case 1: whence = SEEK_CUR; break;
    case 2: whence = SEEK_END; break;
    default: return EINVAL;
    }
    return TIL_FSEEK((FILE *)handle, offset, whence) == 0 ? 0 : errno;
}

// Move the cursor to an absolute byte offset from the start of the file.
//
// A failed seek leaves the cursor exactly where it was, so discarding the
// return does not lose an error -- it turns it into a read of the wrong
// region. `f.seek(6); f.read(5)` would come back with five real bytes
// from offset 0 and no indication anything went wrong, which is why all
// three of these report and exit instead.
void cfile_seek(const void *handle, I64 pos) {
    if (!handle) {
        fprintf(stderr, "cfile_seek: file not open\n");
        exit(1);
    }
    if (TIL_FSEEK((FILE *)handle, pos, SEEK_SET) != 0) {
        fprintf(stderr, "cfile_seek: to %lld: %s\n",
                (long long)pos, strerror(errno));
        exit(1);
    }
}

// Move the cursor by `delta` bytes relative to its current position
// (delta may be negative).
void cfile_seek_cur(const void *handle, I64 delta) {
    if (!handle) {
        fprintf(stderr, "cfile_seek_cur: file not open\n");
        exit(1);
    }
    if (TIL_FSEEK((FILE *)handle, delta, SEEK_CUR) != 0) {
        fprintf(stderr, "cfile_seek_cur: by %lld: %s\n",
                (long long)delta, strerror(errno));
        exit(1);
    }
}

// Move the cursor to `delta` bytes relative to the end of the file
// (delta is typically <= 0; seek_end(0) puts the cursor at EOF, so a
// following tell() yields the file size).
void cfile_seek_end(const void *handle, I64 delta) {
    if (!handle) {
        fprintf(stderr, "cfile_seek_end: file not open\n");
        exit(1);
    }
    if (TIL_FSEEK((FILE *)handle, delta, SEEK_END) != 0) {
        fprintf(stderr, "cfile_seek_end: by %lld: %s\n",
                (long long)delta, strerror(errno));
        exit(1);
    }
}

// Read up to `count` bytes starting at the current cursor position. The
// returned Str's count reflects how many bytes were actually read (fewer
// than `count` near end-of-file).
Str *cfile_read_n(const void *handle, I64 count) {
    I32 error;
    Str *s = cfile_read_n_checked(handle, count, &error);
    if (error) {
        fprintf(stderr, "cfile_read_n: %s\n", strerror(error));
        exit(1);
    }
    return s;
}

Str *cfile_read_n_checked(const void *handle, I64 count, I32 *error) {
    *error = 0;
    if (!handle) {
        fprintf(stderr, "cfile_read_n: file not open\n");
        exit(1);
    }
    FILE *f = (FILE *)handle;
    if (count < 0) count = 0;
    char *buf = malloc((size_t)count + 1);
    size_t got = fread(buf, 1, (size_t)count, f);
    // A short read is the documented near-EOF result here, so it cannot
    // distinguish success from an I/O error on its own -- only ferror
    // separates the two. Without it a failing disk hands back a short Str
    // that reads exactly like a normal end-of-file.
    if (ferror(f)) {
        *error = errno;
        free(buf);
        return ext_str_box_bytes("", 0);
    }
    buf[got] = '\0';
    Str *s = malloc(sizeof(Str));
    TIL_OWN_SET(s->c_str, (I8 *)buf);
    s->count = (U32)got;
    s->cap = (U32)count;
    return s;
}

// Read a single line from stdin into *line (without trailing newline).
// Returns true on success, false on EOF. Flushes stdout first so prompts appear.
Bool in_read_line(Str *line) {
    fflush(stdout);
    size_t cap = 256;
    size_t len = 0;
    char *buf = malloc(cap);
    int c;
    while ((c = fgetc(stdin)) != EOF && c != '\n') {
        if (len + 1 >= cap) {
            cap *= 2;
            buf = realloc(buf, cap);
        }
        buf[len++] = (char)c;
    }
    if (c == EOF && len == 0) {
        free(buf);
        TIL_OWN_SET(line->c_str, NULL);
        line->count = 0;
        line->cap = 0;
        return 0;
    }
    buf[len] = '\0';
    if (TIL_OWN_GET(I8, line->c_str) && line->cap != CAP_LIT && line->cap != CAP_VIEW) {
        free(TIL_OWN_GET(I8, line->c_str));
    }
    TIL_OWN_SET(line->c_str, (I8 *)buf);
    line->count = (U32)len;
    line->cap = (U32)len;
    return 1;
}

/* --- REPL line editor bridge (issue #332) --------------------------------
 *
 * Everything policy-shaped -- key bindings, history rules, redraw, ANSI
 * decoding -- lives in src/self/repl_editor.til. What is here is what til
 * cannot express: whether the two standard streams are consoles, the
 * raw-mode interval with its saved state and signal cleanup, one input
 * event, the terminal width, and a permission-preserving atomic file
 * replacement. No readline, curses, terminfo or PTY is involved on any
 * target, and no new link flag is needed.
 */

/* Overwrite a til-side `mut s: Str` out-parameter with `len` bytes,
 * releasing whatever it held (same ownership rules as in_read_line:
 * a literal (CAP_LIT) or a view (CAP_VIEW) owns nothing to free). */
static void repl_str_assign(Str *dst, const char *data, size_t len) {
    char *buf = malloc(len + 1);
    if (!buf) {
        fprintf(stderr, "repl_str_assign: allocation failed\n");
        exit(1);
    }
    if (len > 0) memcpy(buf, data, len);
    buf[len] = '\0';
    if (TIL_OWN_GET(I8, dst->c_str) && dst->cap != CAP_LIT && dst->cap != CAP_VIEW) {
        free(TIL_OWN_GET(I8, dst->c_str));
    }
    TIL_OWN_SET(dst->c_str, (I8 *)buf);
    dst->count = (USize)len;
    dst->cap = (USize)len;
}

/* "<op> '<path>': <errno text>" into the til-side error out-parameter. */
static I64 repl_history_fail(Str *err, const char *op, const char *path, int code) {
    const char *why = strerror(code);
    size_t need = strlen(op) + strlen(path) + strlen(why) + 8;
    char *msg = malloc(need);
    if (!msg) {
        fprintf(stderr, "repl_history_fail: allocation failed\n");
        exit(1);
    }
    snprintf(msg, need, "%s '%s': %s", op, path, why);
    repl_str_assign(err, msg, strlen(msg));
    free(msg);
    return 2;
}

void repl_term_flush(void) {
    fflush(stdout);
}

#if defined(_WIN32)

/* Native Windows console. The same editor state machine drives it; only
 * the mode bits and the key decoding differ, and the console gives whole
 * key events so the arrows/Home/End/Delete are mapped to the TIL_KEY_*
 * codes here rather than being decoded from an escape sequence in til. */
static DWORD repl_term_saved_in_mode = 0;
static DWORD repl_term_saved_out_mode = 0;
static int repl_term_active = 0;
static int repl_term_atexit_armed = 0;
static int repl_term_ctrl_handler_armed = 0;
static volatile LONG repl_term_redraw = 0;

static HANDLE repl_term_in(void) { return GetStdHandle(STD_INPUT_HANDLE); }
static HANDLE repl_term_out(void) { return GetStdHandle(STD_OUTPUT_HANDLE); }

Bool repl_term_is_interactive(void) {
    DWORD in_mode = 0, out_mode = 0;
    return GetConsoleMode(repl_term_in(), &in_mode) &&
           GetConsoleMode(repl_term_out(), &out_mode);
}

static void repl_term_restore_modes(void) {
    SetConsoleMode(repl_term_in(), repl_term_saved_in_mode);
    SetConsoleMode(repl_term_out(), repl_term_saved_out_mode);
}

static void repl_term_atexit_restore(void) {
    if (repl_term_active) {
        repl_term_restore_modes();
        repl_term_active = 0;
    }
}

/* Ctrl-C / close / logoff terminate the process without unwinding, so the
 * console modes go back here before the default handler runs -- and the
 * row being edited is ended first, so whatever prints next does not land
 * on top of the prompt (the POSIX handler does the same). */
static BOOL WINAPI repl_term_ctrl_handler(DWORD type) {
    (void)type;
    if (repl_term_active) {
        DWORD written = 0;
        WriteFile(repl_term_out(), "\r\n", 2, &written, NULL);
    }
    repl_term_atexit_restore();
    return FALSE;
}

Bool repl_term_begin(void) {
    if (repl_term_active) return 1;
    HANDLE hin = repl_term_in();
    HANDLE hout = repl_term_out();
    if (!GetConsoleMode(hin, &repl_term_saved_in_mode)) return 0;
    if (!GetConsoleMode(hout, &repl_term_saved_out_mode)) return 0;
    /* Line input and echo off so the editor owns the line; PROCESSED_INPUT
     * stays on so Ctrl-C keeps raising the console control event it raises
     * today instead of arriving as byte 3. */
    DWORD in_mode = repl_term_saved_in_mode;
    in_mode &= ~(DWORD)(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
    in_mode |= ENABLE_PROCESSED_INPUT;
    if (!SetConsoleMode(hin, in_mode)) return 0;
    /* The redraw vocabulary is ANSI (CR, erase-line, cursor-left), so ask
     * for virtual terminal output; the original mode is restored exactly. */
    DWORD out_mode = repl_term_saved_out_mode;
#ifdef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    out_mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
#endif
    if (!SetConsoleMode(hout, out_mode)) {
        SetConsoleMode(hin, repl_term_saved_in_mode);
        return 0;
    }
    if (!repl_term_atexit_armed) {
        atexit(repl_term_atexit_restore);
        repl_term_atexit_armed = 1;
    }
    if (!repl_term_ctrl_handler_armed) {
        SetConsoleCtrlHandler(repl_term_ctrl_handler, TRUE);
        repl_term_ctrl_handler_armed = 1;
    }
    repl_term_active = 1;
    repl_term_redraw = 0;
    return 1;
}

void repl_term_end(void) {
    if (!repl_term_active) return;
    fflush(stdout);
    repl_term_restore_modes();
    repl_term_active = 0;
}

I64 repl_term_read_event(I64 timeout_ms) {
    HANDLE hin = repl_term_in();
    /* A DEADLINE, not a fresh timeout per record. The console signals this
     * handle for every input record -- mouse moves, focus changes, key-ups
     * -- and the arms below filter those with `continue`, which came back
     * here and waited the WHOLE timeout again. So any record arriving
     * inside the ESC follow-up window pushed the window out by another
     * timeout, without bound, and the next character typed was decoded as
     * part of the escape sequence instead of as itself. Issue #347's
     * windows console session caught exactly that: `1 + 41` typed after an
     * ESC reached the editor as ` + 41`. Moving the mouse across the
     * console while typing is enough to trigger it. The POSIX side
     * restarts its poll only on EINTR -- a signal -- which is why only
     * this side needed the deadline. */
    ULONGLONG deadline = 0;
    if (timeout_ms >= 0) deadline = GetTickCount64() + (ULONGLONG)timeout_ms;
    for (;;) {
        if (repl_term_redraw) {
            repl_term_redraw = 0;
            return TIL_KEY_REDRAW;
        }
        if (timeout_ms >= 0) {
            ULONGLONG now = GetTickCount64();
            DWORD left = 0;
            if (now < deadline) left = (DWORD)(deadline - now);
            DWORD w = WaitForSingleObject(hin, left);
            if (w == WAIT_TIMEOUT) return TIL_KEY_TIMEOUT;
            if (w != WAIT_OBJECT_0) return TIL_KEY_ERROR;
        }
        INPUT_RECORD rec;
        DWORD got = 0;
        if (!ReadConsoleInput(hin, &rec, 1, &got)) return TIL_KEY_ERROR;
        if (got == 0) return TIL_KEY_EOF;
        if (rec.EventType == WINDOW_BUFFER_SIZE_EVENT) return TIL_KEY_REDRAW;
        if (rec.EventType != KEY_EVENT) continue;
        if (!rec.Event.KeyEvent.bKeyDown) continue;   /* key-up records */
        switch (rec.Event.KeyEvent.wVirtualKeyCode) {
        case VK_UP:     return TIL_KEY_UP;
        case VK_DOWN:   return TIL_KEY_DOWN;
        case VK_RIGHT:  return TIL_KEY_RIGHT;
        case VK_LEFT:   return TIL_KEY_LEFT;
        case VK_HOME:   return TIL_KEY_HOME;
        case VK_END:    return TIL_KEY_END;
        case VK_DELETE: return TIL_KEY_DELETE;
        default: break;
        }
        /* Text and control keys still arrive as bytes, exactly like POSIX.
         * til's source language is ASCII, so anything above 127 is not a
         * source byte; drop it rather than feed the editor half a UTF-16
         * code unit. */
        {
            CHAR ch = rec.Event.KeyEvent.uChar.AsciiChar;
            unsigned char b = (unsigned char)ch;
            if (b == 0 || b > 127) continue;
            return (I64)b;
        }
    }
}

I64 repl_term_columns(void) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(repl_term_out(), &info)) {
        int cols = info.srWindow.Right - info.srWindow.Left + 1;
        if (cols > 0) return (I64)cols;
    }
    return 80;   /* conventional width when the console cannot say */
}

#elif defined(__EMSCRIPTEN__)

/* No console to put in raw mode: the REPL keeps the in_read_line path. */
Bool repl_term_is_interactive(void) { return 0; }
Bool repl_term_begin(void) { return 0; }
void repl_term_end(void) {}
I64 repl_term_read_event(I64 timeout_ms) { (void)timeout_ms; return TIL_KEY_EOF; }
I64 repl_term_columns(void) { return 80; }

#else

static struct termios repl_term_saved;
static int repl_term_saved_valid = 0;
static int repl_term_active = 0;
static int repl_term_atexit_armed = 0;
static volatile sig_atomic_t repl_term_redraw = 0;

/* Signals that must not leave the terminal in raw mode. Each is restored
 * to its previous disposition and re-delivered, so Ctrl-C and Ctrl-\ keep
 * meaning exactly what they mean without the editor. */
static const int repl_term_sig_list[] = {
    SIGINT, SIGQUIT, SIGTERM, SIGHUP, SIGTSTP
};
#define REPL_TERM_SIG_COUNT ((int)(sizeof(repl_term_sig_list) / sizeof(repl_term_sig_list[0])))
static struct sigaction repl_term_sig_prev[REPL_TERM_SIG_COUNT];
static struct sigaction repl_term_winch_prev;
static struct sigaction repl_term_cont_prev;
static int repl_term_sig_armed = 0;

Bool repl_term_is_interactive(void) {
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
}

static void repl_term_apply_raw(void) {
    struct termios raw = repl_term_saved;
    /* Software flow control off so Ctrl-Q/Ctrl-S reach the editor as
     * bytes, CR left untranslated (Enter arrives as 13), and the parity /
     * high-bit mangling off so a byte is a byte. */
    raw.c_iflag &= (tcflag_t)~(IXON | ICRNL | INPCK | ISTRIP | BRKINT);
    /* Canonical mode and echo off -- the editor draws the line. ISIG is
     * deliberately KEPT: Ctrl-C and Ctrl-\ stay process-level signals. */
    raw.c_lflag &= (tcflag_t)~(ECHO | ICANON | IEXTEN);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSADRAIN, &raw);
}

static void repl_term_apply_saved(void) {
    if (repl_term_saved_valid) {
        tcsetattr(STDIN_FILENO, TCSADRAIN, &repl_term_saved);
    }
}

static void repl_term_install_signals(void);

static void repl_term_restore_signals(void) {
    if (!repl_term_sig_armed) return;
    for (int i = 0; i < REPL_TERM_SIG_COUNT; i++) {
        sigaction(repl_term_sig_list[i], &repl_term_sig_prev[i], NULL);
    }
    sigaction(SIGWINCH, &repl_term_winch_prev, NULL);
    sigaction(SIGCONT, &repl_term_cont_prev, NULL);
    repl_term_sig_armed = 0;
}

static void repl_term_on_winch(int sig) {
    (void)sig;
    repl_term_redraw = 1;
}

/* Resumed from a stop that did NOT go through repl_term_on_signal -- an
 * uncatchable SIGSTOP, or the SIGTTIN/SIGTTOU a background read/write
 * earns. Whoever stopped us left the terminal in whatever state it
 * pleased (a job-control shell restores its own), so re-enter edit mode
 * and redraw rather than keep reading a tty that is canonical again while
 * the editor believes it is raw. The SIGTSTP path does its own resume
 * work after raise() returns, and it has already uninstalled this
 * handler by then, so the two never both fire. */
static void repl_term_on_cont(int sig) {
    (void)sig;
    if (repl_term_active) {
        repl_term_apply_raw();
        repl_term_redraw = 1;
    }
}

static void repl_term_on_signal(int sig) {
    /* End the row being edited before anything else claims it: whoever
     * comes next (the shell after SIGINT, the job-control notice after
     * SIGTSTP) would otherwise print on top of the prompt. write(2) is
     * async-signal-safe where the stdio the rest of this file uses is
     * not; the result is deliberately ignored, since a failed write
     * changes nothing about the restoration below. */
    ssize_t wrote = write(STDOUT_FILENO, "\r\n", 2);
    (void)wrote;
    /* Put the terminal back the way it was found, then let the signal do
     * what it would have done without the editor. Unblocking it around
     * the raise matters: inside its own handler the signal is blocked, so
     * a plain raise() would sit pending until this function returned --
     * i.e. until after raw mode had been re-entered below. */
    repl_term_apply_saved();
    repl_term_active = 0;
    repl_term_restore_signals();
    sigset_t one, prev;
    sigemptyset(&one);
    sigaddset(&one, sig);
    sigprocmask(SIG_UNBLOCK, &one, &prev);
    raise(sig);
    sigprocmask(SIG_SETMASK, &prev, NULL);
    /* Only reached when the re-delivered signal did not end the process --
     * SIGTSTP stopped it and SIGCONT resumed it here. Re-enter edit mode
     * and force the caller to redraw the line it was editing. */
    repl_term_install_signals();
    repl_term_apply_raw();
    repl_term_active = 1;
    repl_term_redraw = 1;
}

static void repl_term_install_signals(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = repl_term_on_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;   /* no SA_RESTART: a blocked read must see EINTR */
    for (int i = 0; i < REPL_TERM_SIG_COUNT; i++) {
        sigaction(repl_term_sig_list[i], &sa, &repl_term_sig_prev[i]);
    }
    struct sigaction wa;
    memset(&wa, 0, sizeof(wa));
    wa.sa_handler = repl_term_on_winch;
    sigemptyset(&wa.sa_mask);
    wa.sa_flags = 0;
    sigaction(SIGWINCH, &wa, &repl_term_winch_prev);
    struct sigaction ca;
    memset(&ca, 0, sizeof(ca));
    ca.sa_handler = repl_term_on_cont;
    sigemptyset(&ca.sa_mask);
    ca.sa_flags = 0;
    sigaction(SIGCONT, &ca, &repl_term_cont_prev);
    repl_term_sig_armed = 1;
}

/* Final backstop for a normal exit that skipped repl_term_end -- panic(),
 * exit(0) typed at the prompt. Every ordinary return path still ends
 * terminal mode explicitly. */
static void repl_term_atexit_restore(void) {
    if (repl_term_active) {
        repl_term_apply_saved();
        repl_term_active = 0;
    }
}

Bool repl_term_begin(void) {
    if (repl_term_active) return 1;
    if (!repl_term_is_interactive()) return 0;
    if (tcgetattr(STDIN_FILENO, &repl_term_saved) != 0) return 0;
    repl_term_saved_valid = 1;
    repl_term_apply_raw();
    struct termios check;
    if (tcgetattr(STDIN_FILENO, &check) != 0) return 0;
    if ((check.c_lflag & (tcflag_t)(ECHO | ICANON)) != 0) {
        repl_term_apply_saved();
        return 0;
    }
    if (!repl_term_atexit_armed) {
        atexit(repl_term_atexit_restore);
        repl_term_atexit_armed = 1;
    }
    repl_term_install_signals();
    repl_term_active = 1;
    repl_term_redraw = 0;
    return 1;
}

void repl_term_end(void) {
    if (!repl_term_active) return;
    fflush(stdout);
    repl_term_apply_saved();
    repl_term_restore_signals();
    repl_term_active = 0;
}

I64 repl_term_read_event(I64 timeout_ms) {
    for (;;) {
        if (repl_term_redraw) {
            repl_term_redraw = 0;
            return TIL_KEY_REDRAW;
        }
        if (timeout_ms >= 0) {
            struct pollfd pfd;
            pfd.fd = STDIN_FILENO;
            pfd.events = POLLIN;
            pfd.revents = 0;
            int r = poll(&pfd, 1, (int)timeout_ms);
            if (r == 0) return TIL_KEY_TIMEOUT;
            if (r < 0) {
                if (errno == EINTR) continue;
                return TIL_KEY_ERROR;
            }
        }
        unsigned char b = 0;
        ssize_t n = read(STDIN_FILENO, &b, 1);
        if (n == 1) return (I64)b;
        if (n == 0) return TIL_KEY_EOF;
        if (errno == EINTR) continue;
        return TIL_KEY_ERROR;
    }
}

I64 repl_term_columns(void) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0) {
        return (I64)ws.ws_col;
    }
    return 80;   /* conventional width when the tty cannot say */
}

#endif  /* _WIN32 / __EMSCRIPTEN__ / POSIX */

static I64 read_file_result(const Str *path, Str *out, Str *err, Bool missing_optional) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    if (!p) {
        fprintf(stderr, "repl_history_read: allocation failed\n");
        exit(1);
    }
    FILE *f = fopen(p, "rb");
    if (!f) {
        int code = errno;
        I64 r = (code == ENOENT && missing_optional) ? 1 : repl_history_fail(err, "read", p, code);
        free(p);
        return r;
    }
    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) {
        fprintf(stderr, "repl_history_read: allocation failed\n");
        exit(1);
    }
    for (;;) {
        if (len == cap) {
            cap *= 2;
            char *grown = realloc(buf, cap);
            if (!grown) {
                fprintf(stderr, "repl_history_read: allocation failed\n");
                exit(1);
            }
            buf = grown;
        }
        size_t got = fread(buf + len, 1, cap - len, f);
        len += got;
        if (got == 0) break;
    }
    int bad = ferror(f);
    int code = errno;
    fclose(f);
    if (bad) {
        I64 r = repl_history_fail(err, "read", p, code);
        free(buf);
        free(p);
        return r;
    }
    repl_str_assign(out, buf, len);
    free(buf);
    free(p);
    return 0;
}

I64 repl_history_read(const Str *path, Str *out, Str *err) {
    return read_file_result(path, out, err, 1);
}

I64 compiler_read_source(const Str *path, Str *out, Str *err) {
    return read_file_result(path, out, err, 0);
}

I64 repl_history_write(const Str *path, const Str *contents, Str *err) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    if (!p) {
        fprintf(stderr, "repl_history_write: allocation failed\n");
        exit(1);
    }
    /* Same-directory temporary, then an atomic replace: a REPL killed
     * mid-write never truncates the history it already had. */
    size_t tmp_len = strlen(p) + 32;
    char *tmp = malloc(tmp_len);
    if (!tmp) {
        fprintf(stderr, "repl_history_write: allocation failed\n");
        exit(1);
    }
#if defined(_WIN32)
    snprintf(tmp, tmp_len, "%s.tmp%lu", p, (unsigned long)GetCurrentProcessId());
#else
    snprintf(tmp, tmp_len, "%s.tmp%ld", p, (long)getpid());
#endif
    const char *data = (const char *)TIL_OWN_GET(I8, contents->c_str);
    size_t len = (size_t)contents->count;
#if defined(_WIN32)
    FILE *f = fopen(tmp, "wb");
    if (!f) {
        I64 r = repl_history_fail(err, "write", tmp, errno);
        free(tmp);
        free(p);
        return r;
    }
    if (len > 0 && fwrite(data, 1, len, f) != len) {
        I64 r = repl_history_fail(err, "write", tmp, errno);
        fclose(f);
        remove(tmp);
        free(tmp);
        free(p);
        return r;
    }
    if (fflush(f) != 0 || fclose(f) != 0) {
        I64 r = repl_history_fail(err, "write", tmp, errno);
        remove(tmp);
        free(tmp);
        free(p);
        return r;
    }
    if (!MoveFileExA(tmp, p, MOVEFILE_REPLACE_EXISTING)) {
        I64 r = repl_history_fail(err, "replace", p, EACCES);
        remove(tmp);
        free(tmp);
        free(p);
        return r;
    }
#else
    /* 0600 from the start: a shell history file is user-only, and
     * creating it with the mode avoids a window where it is not. */
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    if (fd < 0) {
        I64 r = repl_history_fail(err, "write", tmp, errno);
        free(tmp);
        free(p);
        return r;
    }
    size_t off = 0;
    while (off < len) {
        ssize_t w = write(fd, data + off, len - off);
        if (w < 0) {
            if (errno == EINTR) continue;
            I64 r = repl_history_fail(err, "write", tmp, errno);
            close(fd);
            unlink(tmp);
            free(tmp);
            free(p);
            return r;
        }
        off += (size_t)w;
    }
    /* Flush before the rename so a crash right after it cannot leave the
     * directory entry pointing at unwritten data. */
    if (fsync(fd) != 0 && errno != EINVAL) {
        I64 r = repl_history_fail(err, "write", tmp, errno);
        close(fd);
        unlink(tmp);
        free(tmp);
        free(p);
        return r;
    }
    if (close(fd) != 0) {
        I64 r = repl_history_fail(err, "write", tmp, errno);
        unlink(tmp);
        free(tmp);
        free(p);
        return r;
    }
    if (rename(tmp, p) != 0) {
        I64 r = repl_history_fail(err, "replace", p, errno);
        unlink(tmp);
        free(tmp);
        free(p);
        return r;
    }
#endif
    free(tmp);
    free(p);
    return 0;
}

Str *cfile_read_all(const void *handle) {
    I32 error;
    Str *s = cfile_read_all_checked(handle, &error);
    if (error) {
        fprintf(stderr, "cfile_read_all: read error: %s\n", strerror(error));
        exit(1);
    }
    return s;
}

Str *cfile_read_all_checked(const void *handle, I32 *error) {
    *error = 0;
    if (!handle) {
        fprintf(stderr, "cfile_read_all: file not open\n");
        exit(1);
    }
    FILE *f = (FILE *)handle;
    // "Entire contents" per File.read_all's contract: start at the top
    // whatever the cursor was. On a stream that cannot seek this fails and
    // leaves the cursor alone, which for a freshly opened handle is the
    // same place.
    fseek(f, 0, SEEK_SET);
    // Read to EOF instead of sizing one allocation from ftell. ftell only
    // answers correctly for a regular seekable file: it is -1 on a FIFO or
    // /dev/stdin and on a file past LONG_MAX (long is 32-bit on Windows),
    // and it reports 0 for a /proc entry that has content waiting. The
    // -1 cases produced a bogus malloc size; the 0 case silently returned
    // "" for a file that was not empty, which no amount of checking the
    // ftell result would have caught. Growing to EOF has none of those
    // cases -- the count is what fread delivered, by construction -- so
    // the failure mode is gone rather than guarded. 64K start: one
    // allocation covers most sources, and the final realloc trims to the
    // exact size so the Str keeps the usual cap == count.
    size_t cap = 65536, len = 0;
    char *buf = malloc(cap);
    if (!buf) {
        fprintf(stderr, "cfile_read_all: allocation failed\n");
        exit(1);
    }
    for (;;) {
        // One byte of headroom always stays reserved for the terminator.
        if (len + 1 == cap) {
            cap *= 2;
            char *grown = realloc(buf, cap);
            if (!grown) {
                fprintf(stderr, "cfile_read_all: allocation failed\n");
                exit(1);
            }
            buf = grown;
        }
        size_t got = fread(buf + len, 1, cap - len - 1, f);
        len += got;
        if (got == 0) break;
    }
    // fread reports a mid-file read error as a short read, which would
    // hand back a silently truncated file.
    if (ferror(f)) {
        *error = errno;
        free(buf);
        return ext_str_box_bytes("", 0);
    }
    char *exact = realloc(buf, len + 1);
    if (!exact) {
        fprintf(stderr, "cfile_read_all: allocation failed\n");
        exit(1);
    }
    buf = exact;
    // Every owned Str carries a NUL one byte past its count -- that is what
    // lets .c_str reach a C string API at all.
    buf[len] = '\0';
    Str *s = malloc(sizeof(Str));
    TIL_OWN_SET(s->c_str, (I8 *)buf);
    s->count = (USize)len;
    s->cap = (USize)len;
    return s;
}

Str *get_cwd_str(void) {
    char buf[PATH_MAX];
#ifdef _WIN32
    if (!_getcwd(buf, sizeof(buf))) return ext_str_box_bytes((const char *)"", (size_t)(0));
    for (char *q = buf; *q; q++) if (*q == '\\') *q = '/';
#else
    if (!getcwd(buf, sizeof(buf))) return ext_str_box_bytes((const char *)"", (size_t)(0));
#endif
    return ext_str_box_bytes((const char *)(buf), (size_t)((USize)strlen(buf)));
}

Str *realpath_str(const Str *path) {
    char *p = malloc(path->count + 1);
    memcpy(p, TIL_OWN_GET(I8, path->c_str), path->count);
    p[path->count] = '\0';
#ifdef _WIN32
    char *abs = _fullpath(NULL, p, 0);
    free(p);
    // _fullpath is a pure string normalizer: unlike POSIX realpath it
    // succeeds for paths that do NOT exist. Callers rely on "" meaning
    // "no such file" (e.g. the builder's libffi absence gate, which
    // otherwise links a nonexistent archive on a windows host), so
    // enforce the POSIX contract with an explicit existence check.
    if (abs && _access(abs, 0) != 0) { (free)(abs); abs = NULL; }
    if (!abs) return ext_str_box_bytes((const char *)"", (size_t)(0));
    // Normalize backslashes to forward slashes so path comparisons stay
    // consistent across Unix and Windows codepaths.
    for (char *q = abs; *q; q++) if (*q == '\\') *q = '/';
#else
    char *abs = realpath(p, NULL);
    free(p);
    if (!abs) return ext_str_box_bytes((const char *)"", (size_t)(0));
#endif
    Str *s = ext_str_box_bytes((const char *)(abs), (size_t)((USize)strlen((const char*)(abs))));
    // libc allocated abs (realpath / _fullpath with a NULL buffer), so libc
    // frees it: (free) bypasses ext.h's TIL_CPTR32 cage macro.
    (free)(abs);
    return s;
}

I32 system_cmd(const Str *cmd) {
#ifdef __EMSCRIPTEN__
    (void)cmd;
    return 1;
#else
    char *c = malloc(cmd->count + 1);
    memcpy(c, TIL_OWN_GET(I8, cmd->c_str), cmd->count);
    c[cmd->count] = '\0';
    int status = system(c);
    free(c);
#ifdef _WIN32
    return (I32)status;
#else
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return 1;
#endif
#endif
}

// The running executable's absolute path into buf (PATH_MAX bytes, '/'
// separators on every host); 0 when the host cannot say (wasm has no
// executable to speak of).
static int til_exe_path(char *buf, size_t size) {
#ifdef _WIN32
    DWORD len = GetModuleFileNameA(NULL, buf, (DWORD)size);
    if (len == 0 || len >= size) return 0;
    for (DWORD i = 0; i < len; i++) if (buf[i] == '\\') buf[i] = '/';
    return 1;
#elif defined(__EMSCRIPTEN__)
    (void)buf; (void)size;
    return 0;
#elif defined(__APPLE__)
    // No /proc on macOS; _NSGetExecutablePath may return a path with
    // symlinks or relative components, so resolve it before use.
    uint32_t bufsize = (uint32_t)size;
    if (_NSGetExecutablePath(buf, &bufsize) != 0) return 0;
    char resolved[PATH_MAX];
    if (realpath(buf, resolved) == NULL) return 0;
    snprintf(buf, size, "%s", resolved);
    return 1;
#else
    ssize_t len = readlink("/proc/self/exe", buf, size - 1);
    if (len <= 0) return 0;
    buf[len] = '\0';
    return 1;
#endif
}

// The running executable itself, "" when unknown. The interpreter's FFI
// module link on macOS names it as the -bundle_loader the module's
// undefined runtime references (til_malloc, til_cage_base, ...) resolve
// against at link time.
Str *get_exe_path(void) {
    char buf[PATH_MAX];
    if (!til_exe_path(buf, sizeof(buf))) return ext_str_box_bytes((const char *)"", (size_t)(0));
    return ext_str_box_bytes((const char *)(buf), (size_t)((USize)strlen((const char*)(buf))));
}

Str *get_bin_dir(void) {
    char buf[PATH_MAX];
    if (!til_exe_path(buf, sizeof(buf))) return ext_str_box_bytes((const char *)".", (size_t)(1));
    char *slash = strrchr(buf, '/');
    if (slash) *slash = '\0';
    for (int i = 0; i < 5; i++) {
        char test[PATH_MAX * 2];
        snprintf(test, sizeof(test), "%s/src/core/core.til", buf);
#ifdef _WIN32
        if (_access(test, 0) == 0) return ext_str_box_bytes((const char *)(buf), (size_t)((USize)strlen((const char*)(buf))));
#else
        if (access(test, F_OK) == 0) return ext_str_box_bytes((const char *)(buf), (size_t)((USize)strlen((const char*)(buf))));
#endif
        char *parent = strrchr(buf, '/');
        if (parent) {
            char install_root[PATH_MAX * 2];
            size_t parent_len = (size_t)(parent - buf);
            memcpy(install_root, buf, parent_len);
            install_root[parent_len] = '\0';
            const char *core_suffix = "/lib/til/src/core/core.til";
            size_t core_suffix_len = strlen(core_suffix);
            if (parent_len + core_suffix_len >= sizeof(test)) {
                break;
            }
            memcpy(test, install_root, parent_len);
            memcpy(test + parent_len, core_suffix, core_suffix_len + 1);
#ifdef _WIN32
            if (_access(test, 0) == 0) {
#else
            if (access(test, F_OK) == 0) {
#endif
                const char *root_suffix = "/lib/til";
                size_t root_suffix_len = strlen(root_suffix);
                if (parent_len + root_suffix_len >= sizeof(install_root)) {
                    break;
                }
                memcpy(install_root, buf, parent_len);
                memcpy(install_root + parent_len, root_suffix, root_suffix_len + 1);
                return ext_str_box_bytes((const char *)(install_root), (size_t)((USize)strlen((const char*)(install_root))));
            }
        }
        slash = strrchr(buf, '/');
        if (!slash) break;
        *slash = '\0';
    }
    return ext_str_box_bytes((const char *)".", (size_t)(1));
}

// Returns the OS family the running .exe is on. Mirrors target_to_str() OS
// segments so til source can compare against "linux" / "windows" / "macos" /
// "android" / "wasm" / "templeos". This is the host, not the build target.
Str *host_os(void) {
#if defined(__EMSCRIPTEN__)
    return ext_str_box_bytes((const char *)"wasm", (size_t)(4));
#elif defined(_WIN32)
    return ext_str_box_bytes((const char *)"windows", (size_t)(7));
#elif defined(__APPLE__)
    return ext_str_box_bytes((const char *)"macos", (size_t)(5));
#elif defined(__ANDROID__)
    return ext_str_box_bytes((const char *)"android", (size_t)(7));
#elif defined(__linux__)
    return ext_str_box_bytes((const char *)"linux", (size_t)(5));
#elif defined(__wasm__) || defined(__wasm32__)
    return ext_str_box_bytes((const char *)"wasm", (size_t)(4));
#else
    return ext_str_box_bytes((const char *)"unknown", (size_t)(7));
#endif
}

// A til program writes the same bytes on every host: '\n' is one LF. The
// Windows C runtime opens stdout and stderr in text mode, which writes each
// '\n' as CR LF -- every captured output, every RESULT line the suite reads
// back and every `til ast` observation then differed from the other hosts'
// (CI run 3128). Binary mode writes what the program wrote. Windows'
// consoles show a bare LF as a line end.
void til_stdio_binary(void) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
#endif
}

// Architecture this binary was COMPILED for, from predefined macros --
// deliberately NOT uname: under emulation (Rosetta, qemu-user) uname
// reports the kernel's arch while this binary, and the libffi linked
// into it, are the compiled arch, which is what FFI ABI selection
// needs. It also runs in hot paths (once per ext_func registration),
// so it must not spawn processes the way detect_current_target does.
// Names mirror target_to_str() arch segments.
Str *host_arch(void) {
#if defined(__x86_64__) || defined(_M_X64)
    return ext_str_box_bytes((const char *)"x64", (size_t)(3));
#elif defined(__aarch64__) || defined(_M_ARM64)
    return ext_str_box_bytes((const char *)"arm64", (size_t)(5));
#elif defined(__riscv) && defined(__riscv_xlen) && (__riscv_xlen == 64)
    return ext_str_box_bytes((const char *)"riscv64", (size_t)(7));
#elif defined(__riscv)
    return ext_str_box_bytes((const char *)"riscv32", (size_t)(7));
#elif defined(__arm__)
    return ext_str_box_bytes((const char *)"arm32", (size_t)(5));
#elif defined(__i386__) || defined(_M_IX86)
    return ext_str_box_bytes((const char *)"x86", (size_t)(3));
#else
    return ext_str_box_bytes((const char *)"unknown", (size_t)(7));
#endif
}

#ifdef _WIN32
I64 *spawn_cmd(const Str *cmd) {
    char *c = malloc(cmd->count + 1);
    memcpy(c, TIL_OWN_GET(I8, cmd->c_str), cmd->count);
    c[cmd->count] = '\0';

    char cmdline[8192];
    snprintf(cmdline, sizeof(cmdline), "cmd.exe /c %s", c);
    free(c);

    STARTUPINFOA si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);
    if (!CreateProcessA(NULL, cmdline, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        fprintf(stderr, "spawn_cmd: CreateProcess failed\n");
        exit(1);
    }
    CloseHandle(pi.hThread);
    return new_i64((I64)(intptr_t)pi.hProcess);
}

I64 check_cmd_status(I64 pid) {
    HANDLE h = (HANDLE)(intptr_t)pid;
    DWORD wait = WaitForSingleObject(h, 0);
    if (wait == WAIT_TIMEOUT) return -1;
    DWORD code = 0;
    GetExitCodeProcess(h, &code);
    CloseHandle(h);
    return (I64)code;
}

void sleep_ms(I64 ms) {
    Sleep((DWORD)ms);
}
#elif defined(__EMSCRIPTEN__)
I64 *spawn_cmd(const Str *cmd) {
    (void)cmd;
    return NULL;
}

I64 check_cmd_status(I64 pid) {
    (void)pid;
    return -1;
}

void sleep_ms(I64 ms) {
    (void)ms;
}
#else
// posix_spawn, not fork+exec: see cmd_start_impl for why a fork is not
// survivable in a sanitized process on macOS.
I64 *spawn_cmd(const Str *cmd) {
    char *c = dup_n((const char *)TIL_OWN_GET(I8, cmd->c_str), cmd->count);
    char *argv[] = {"sh", "-c", c, NULL};
    pid_t pid;
    fflush(NULL);
#ifdef __ANDROID__
    const char *shell = "/system/bin/sh";
#else
    const char *shell = "/bin/sh";
#endif
    int rc = posix_spawn(&pid, shell, NULL, NULL, argv, TIL_ENVIRON);
    free(c);
    if (rc != 0) {
        fprintf(stderr, "spawn_cmd: cannot execute %s: %s\n", shell, strerror(rc));
        exit(1);
    }
    return new_i64((I64)pid);
}

I64 check_cmd_status(I64 pid) {
    I32 status;
    pid_t result = waitpid((pid_t)pid, &status, WNOHANG);
    if (result == 0) return -1;  // still running
    if (result < 0) {
        // Treat waitpid errors as a hard failure so the runner doesn't spin.
        return 127;
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 127;
}

void sleep_ms(I64 ms) {
    usleep((useconds_t)(ms * 1000));
}
#endif

void noop_proc(void) {}

// Last modification time in nanoseconds since the Unix epoch, -1 when the
// path cannot be stat'ed. Whole seconds could not order an output written
// in the same second as its input (#442); each host keeps finer stamps.
I64 file_mtime(const Str *path) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
#ifdef _WIN32
    // FILETIME: 100 ns ticks since 1601-01-01.
    WIN32_FILE_ATTRIBUTE_DATA data;
    BOOL ok = GetFileAttributesExA(p, GetFileExInfoStandard, &data);
    free(p);
    if (!ok) return -1;
    ULARGE_INTEGER ticks;
    ticks.LowPart = data.ftLastWriteTime.dwLowDateTime;
    ticks.HighPart = data.ftLastWriteTime.dwHighDateTime;
    return ((I64)ticks.QuadPart - 116444736000000000LL) * 100;
#else
    struct stat st;
    int rc = stat(p, &st);
    free(p);
    if (rc != 0) return -1;
#ifdef __APPLE__
    return (I64)st.st_mtimespec.tv_sec * 1000000000LL + (I64)st.st_mtimespec.tv_nsec;
#else
    return (I64)st.st_mtim.tv_sec * 1000000000LL + (I64)st.st_mtim.tv_nsec;
#endif
#endif
}

I32 mkdir_p(const Str *path) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    int rc = mkdir_p_cstr(p);
    if (rc != 0) fprintf(stderr, "mkdir_p: failed for '%s'\n", p);
    free(p);
    return (I32)rc;
}

I32 copy_file(const Str *src, const Str *dst) {
    char *s = dup_n((const char *)TIL_OWN_GET(I8, src->c_str), src->count);
    char *d = dup_n((const char *)TIL_OWN_GET(I8, dst->c_str), dst->count);
    int rc = copy_file_cstr(s, d);
    if (rc != 0) fprintf(stderr, "copy_file: failed from '%s' to '%s'\n", s, d);
    free(s);
    free(d);
    return (I32)rc;
}

I32 copy_tree(const Str *src, const Str *dst) {
    char *s = dup_n((const char *)TIL_OWN_GET(I8, src->c_str), src->count);
    char *d = dup_n((const char *)TIL_OWN_GET(I8, dst->c_str), dst->count);
    int rc = copy_tree_cstr(s, d);
    if (rc != 0) fprintf(stderr, "copy_tree: failed from '%s' to '%s'\n", s, d);
    free(s);
    free(d);
    return (I32)rc;
}

// --- Directory reading, path types, tree removal, rename (issue #345) ---
//
// The pieces a build program needs that the cfile_* family does not
// cover: what a path IS (file or directory), what a directory CONTAINS,
// removing a tree, and replacing one path with another atomically. All
// of them exist as shell one-liners already (`test -d`, `ls`, `rm -rf`,
// `mv`), which is exactly why they belong here instead: reaching them
// through a shell means quoting every path back out of a command string
// on a host whose shell may not be sh at all.

// A directory being read. Windows' FindFirstFileA hands back the first
// entry with the handle, so the iterator has to carry one pending name;
// POSIX readdir does not, and the flag simply stays 0 there.
typedef struct TilDir {
#ifdef _WIN32
    HANDLE h;
    WIN32_FIND_DATAA data;
    int pending;
    int done;
#elif !defined(__EMSCRIPTEN__)
    DIR *d;
#else
    int unused;
#endif
} TilDir;

#if !defined(__EMSCRIPTEN__)
static int path_is_dot_entry(const char *name) {
    return strcmp(name, ".") == 0 || strcmp(name, "..") == 0;
}
#endif

#ifdef _WIN32
static int til_win32_errno(DWORD code);
#endif

void *cdir_open_checked(const Str *path, I32 *error) {
    *error = 0;
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    TilDir *dir = calloc(1, sizeof(TilDir));
    if (!dir) {
        fprintf(stderr, "cdir_open: allocation failed\n");
        exit(1);
    }
#ifdef _WIN32
    normalize_windows_path(p);
    char *pattern = path_join(p, "*");
    if (!pattern) {
        fprintf(stderr, "cdir_open: allocation failed\n");
        exit(1);
    }
    normalize_windows_path(pattern);
    dir->h = FindFirstFileA(pattern, &dir->data);
    DWORD status = dir->h == INVALID_HANDLE_VALUE ? GetLastError() : 0;
    free(pattern);
    if (dir->h == INVALID_HANDLE_VALUE) {
        DWORD attrs = GetFileAttributesA(p);
        if (status == ERROR_FILE_NOT_FOUND && attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY)) dir->done = 1;
        else *error = til_win32_errno(status);
    } else dir->pending = 1;
#elif defined(__EMSCRIPTEN__)
    *error = ENOSYS;
#else
    dir->d = opendir(p);
    if (!dir->d) *error = errno;
#endif
    free(p);
    if (*error) { free(dir); return NULL; }
    return (void *)dir;
}

void *cdir_open(const Str *path) {
    I32 code;
    void *dir = cdir_open_checked(path, &code);
    if (code) {
        fprintf(stderr, "cdir_open: could not read directory '%.*s': %s\n", (int)path->count,
                (const char *)TIL_OWN_GET(I8, path->c_str), strerror(code));
        exit(1);
    }
    return dir;
}

// The next entry's name, "" once the directory is exhausted. "." and ".."
// are skipped: no caller has ever wanted them, and every caller that
// forgot to skip them walked its own parent.
Str *cdir_next_checked(const void *handle, I32 *error) {
    *error = 0;
    if (!handle) {
        fprintf(stderr, "cdir_next: directory not open\n");
        exit(1);
    }
#ifdef _WIN32
    TilDir *dir = (TilDir *)handle;
    while (!dir->done) {
        if (!dir->pending) {
            if (!FindNextFileA(dir->h, &dir->data)) {
                DWORD status = GetLastError();
                if (status == ERROR_NO_MORE_FILES) dir->done = 1;
                else *error = til_win32_errno(status);
                break;
            }
        }
        dir->pending = 0;
        if (path_is_dot_entry(dir->data.cFileName)) continue;
        return ext_str_box_bytes((const char *)dir->data.cFileName, (size_t)((USize)strlen(dir->data.cFileName)));
    }
#elif !defined(__EMSCRIPTEN__)
    TilDir *dir = (TilDir *)handle;
    for (;;) {
        errno = 0;
        struct dirent *ent = readdir(dir->d);
        if (!ent) { *error = errno; break; }
        if (path_is_dot_entry(ent->d_name)) continue;
        return ext_str_box_bytes((const char *)ent->d_name, (size_t)((USize)strlen(ent->d_name)));
    }
#endif
    return ext_str_box_bytes((const char *)"", (size_t)(0));
}

Str *cdir_next(const void *handle) {
    I32 code;
    Str *name = cdir_next_checked(handle, &code);
    if (code) { fprintf(stderr, "cdir_next: %s\n", strerror(code)); exit(1); }
    return name;
}

void cdir_close(const void *handle) {
    if (!handle) {
        fprintf(stderr, "cdir_close: directory not open\n");
        exit(1);
    }
    TilDir *dir = (TilDir *)handle;
#ifdef _WIN32
    if (dir->h != INVALID_HANDLE_VALUE) FindClose(dir->h);
#elif !defined(__EMSCRIPTEN__)
    closedir(dir->d);
#endif
    free(dir);
}

Bool cpath_is_dir(const Str *path) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    struct stat st;
    int rc = stat(p, &st);
    free(p);
    if (rc != 0) return false;
    return (st.st_mode & S_IFMT) == S_IFDIR;
}

// A regular file: not a directory, and not a device/fifo/socket either.
Bool cpath_is_file(const Str *path) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    struct stat st;
    int rc = stat(p, &st);
    free(p);
    if (rc != 0) return false;
    return (st.st_mode & S_IFMT) == S_IFREG;
}

// The failing ENTRY, not the tree root: a `make clean` that died on
// `remove_tree: failed for 'bin/c': Permission denied` could not say which
// of bin/c's children was root-owned, and the reader had to go looking.
// Copy it before the walker frees the child name or closes the directory.
static int remove_failure(const char *path, int code, Str *failed) {
    if (failed) repl_str_assign(failed, path, strlen(path));
    else fprintf(stderr, "remove_tree: could not remove '%s': %s\n", path, strerror(code));
    return code;
}

static int remove_tree_cstr(const char *path, Str *failed) {
#ifdef _WIN32
    // A directory symlink must be removed, not walked into. Windows
    // reports one through the reparse-point attribute rather than stat.
    DWORD attrs = GetFileAttributesA(path);
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) return 0;
        return remove_failure(path, til_win32_errno(error), failed);
    }
    if ((attrs & FILE_ATTRIBUTE_REPARSE_POINT) || !(attrs & FILE_ATTRIBUTE_DIRECTORY)) {
        if ((attrs & FILE_ATTRIBUTE_DIRECTORY) ? RemoveDirectoryA(path) : DeleteFileA(path)) return 0;
        return remove_failure(path, til_win32_errno(GetLastError()), failed);
    }
#else
    // lstat, not stat: a symlink to a directory is unlinked, never
    // followed. `rm -rf link-to-tree` removes the link; walking through
    // it would delete somebody else's files.
    struct stat st;
    if (lstat(path, &st) != 0) return errno == ENOENT ? 0 : remove_failure(path, errno, failed);
    if (!S_ISDIR(st.st_mode)) {
        if (unlink(path) == 0) return 0;
        return remove_failure(path, errno, failed);
    }
#endif

    int rc = 0;
#ifdef _WIN32
    char *pattern = path_join(path, "*");
    if (!pattern) return remove_failure(path, ENOMEM, failed);
    normalize_windows_path(pattern);
    WIN32_FIND_DATAA data;
    HANDLE h = FindFirstFileA(pattern, &data);
    DWORD error = h == INVALID_HANDLE_VALUE ? GetLastError() : 0;
    free(pattern);
    if (h == INVALID_HANDLE_VALUE) {
        if (error != ERROR_FILE_NOT_FOUND) return remove_failure(path, til_win32_errno(error), failed);
    } else {
        do {
            if (path_is_dot_entry(data.cFileName)) continue;
            char *child = path_join(path, data.cFileName);
            if (!child) { rc = remove_failure(path, ENOMEM, failed); break; }
            rc = remove_tree_cstr(child, failed);
            free(child);
            if (rc != 0) break;
        } while (FindNextFileA(h, &data));
        error = GetLastError();
        FindClose(h);
        if (rc != 0) return rc;
        if (error != ERROR_NO_MORE_FILES) return remove_failure(path, til_win32_errno(error), failed);
    }
    if (RemoveDirectoryA(path)) return 0;
    return remove_failure(path, til_win32_errno(GetLastError()), failed);
#elif defined(__EMSCRIPTEN__)
    (void)rc;
    return remove_failure(path, ENOSYS, failed);
#else
    DIR *dir = opendir(path);
    if (!dir) return remove_failure(path, errno, failed);
    struct dirent *ent = NULL;
    // errno tells the end of the directory from a failed read.
    errno = 0;
    while ((ent = readdir(dir)) != NULL) {
        if (path_is_dot_entry(ent->d_name)) continue;
        char *child = path_join(path, ent->d_name);
        if (!child) { rc = remove_failure(path, ENOMEM, failed); break; }
        rc = remove_tree_cstr(child, failed);
        free(child);
        if (rc != 0) break;
        errno = 0;
    }
    if (rc == 0 && errno != 0) rc = remove_failure(path, errno, failed);
    if (closedir(dir) != 0 && rc == 0) rc = remove_failure(path, errno, failed);
    if (rc != 0) return rc;
    if (rmdir(path) == 0) return 0;
    return remove_failure(path, errno, failed);
#endif
}

// `rm -rf`: remove a file, or a directory with everything under it. A
// path that does not exist is already removed, so that is success --
// every other failure identifies the entry at which the walk stopped.
I32 cremove_tree_checked(const Str *path, Str *failed) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    int rc = remove_tree_cstr(p, failed);
    free(p);
    return (I32)rc;
}

I32 cremove_tree(const Str *path) {
    return cremove_tree_checked(path, NULL) != 0;
}

#ifdef _WIN32
// The errno for a Win32 error, for the calls made through the Win32 API
// and not the C library's. The C library has such a table (_dosmaperr)
// and does not export it: the UCRT import library has no such symbol and
// its headers no such declaration ("call to undeclared function
// '_dosmaperr'", CI run 3343, the Windows host). A code not listed is
// EINVAL, as it is there.
static int til_win32_errno(DWORD code) {
    switch (code) {
    case ERROR_FILE_NOT_FOUND: case ERROR_PATH_NOT_FOUND: case ERROR_INVALID_DRIVE:
    case ERROR_BAD_NETPATH: case ERROR_BAD_NET_NAME: case ERROR_BAD_PATHNAME:
    case ERROR_INVALID_NAME:
        return ENOENT;
    case ERROR_ACCESS_DENIED: case ERROR_SHARING_VIOLATION: case ERROR_LOCK_VIOLATION:
    case ERROR_CURRENT_DIRECTORY: case ERROR_WRITE_PROTECT: case ERROR_CANNOT_MAKE:
        return EACCES;
    case ERROR_ALREADY_EXISTS: case ERROR_FILE_EXISTS: return EEXIST;
    case ERROR_DIR_NOT_EMPTY: return ENOTEMPTY;
    case ERROR_NOT_SAME_DEVICE: return EXDEV;
    case ERROR_DISK_FULL: case ERROR_HANDLE_DISK_FULL: return ENOSPC;
    case ERROR_NOT_ENOUGH_MEMORY: case ERROR_OUTOFMEMORY: return ENOMEM;
    case ERROR_TOO_MANY_OPEN_FILES: return EMFILE;
    case ERROR_INVALID_HANDLE: return EBADF;
    case ERROR_DIRECTORY: return ENOTDIR;
    case ERROR_FILENAME_EXCED_RANGE: return ENAMETOOLONG;
    default: return EINVAL;
    }
}

static DWORD directory_identity(const char *path, BY_HANDLE_FILE_INFORMATION *info) {
    HANDLE h = CreateFileA(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (h == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD err = GetFileInformationByHandle(h, info) ? 0 : GetLastError();
    CloseHandle(h);
    return err;
}

static DWORD require_empty_directory(const char *path) {
    char *pattern = path_join(path, "*");
    if (!pattern) return ERROR_NOT_ENOUGH_MEMORY;
    normalize_windows_path(pattern);
    WIN32_FIND_DATAA data;
    HANDLE h = FindFirstFileA(pattern, &data);
    DWORD err = h == INVALID_HANDLE_VALUE ? GetLastError() : 0;
    free(pattern);
    if (h == INVALID_HANDLE_VALUE) return err == ERROR_FILE_NOT_FOUND ? 0 : err;
    do {
        if (!path_is_dot_entry(data.cFileName)) { err = ERROR_DIR_NOT_EMPTY; break; }
    } while (FindNextFileA(h, &data));
    if (!err) {
        err = GetLastError();
        if (err == ERROR_NO_MORE_FILES) err = 0;
    }
    FindClose(h);
    return err;
}

// MoveFileEx cannot replace a directory. Reserve the existing directory
// itself by moving it to a sibling (without REPLACE_EXISTING). A failed
// source move restores that directory, including its identity and ACL.
static DWORD replace_windows_directory(const char *src, const char *dst, Str *detail) {
    BY_HANDLE_FILE_INFORMATION a, b;
    DWORD err = directory_identity(src, &a);
    if (err) return err;
    err = directory_identity(dst, &b);
    if (err) return err;
    if (a.dwVolumeSerialNumber == b.dwVolumeSerialNumber && a.nFileIndexHigh == b.nFileIndexHigh &&
        a.nFileIndexLow == b.nFileIndexLow && (a.nFileIndexLow || a.nFileIndexHigh)) return 0;
    if (b.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) return ERROR_ACCESS_DENIED;
    err = require_empty_directory(dst);
    if (err) return err;
    DWORD cap = GetFullPathNameA(dst, 0, NULL, NULL);
    if (!cap) return GetLastError();
    char *saved = malloc((size_t)cap + 48);
    if (!saved) return ERROR_NOT_ENOUGH_MEMORY;
    DWORD len = GetFullPathNameA(dst, cap, saved, NULL);
    if (!len || len >= cap) { err = len ? ERROR_INSUFFICIENT_BUFFER : GetLastError(); free(saved); return err; }
    while (len && (saved[len-1] == '/' || saved[len-1] == '\\')) len--;
    for (unsigned attempt = 0;; attempt++) {
        snprintf(saved + len, 48, ".til-%lu-%u", (unsigned long)GetCurrentProcessId(), attempt);
        if (MoveFileExA(dst, saved, 0)) break;
        err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS && err != ERROR_FILE_EXISTS) { free(saved); return err; }
    }
    err = require_empty_directory(saved);
    if (!err && !MoveFileExA(src, dst, 0)) err = GetLastError();
    DWORD cleanup = 0;
    if (err) {
        if (!MoveFileExA(saved, dst, 0)) cleanup = GetLastError();
    } else if (!RemoveDirectoryA(saved)) cleanup = GetLastError();
    if (cleanup && detail) {
        size_t size = strlen(saved) + 128;
        char *msg = malloc(size);
        if (!msg) { fprintf(stderr, "rename: allocation failed\n"); exit(1); }
        snprintf(msg, size, "; %s '%s' (Win32 %lu)", err ? "could not restore directory from" : "move completed; could not remove", saved, (unsigned long)cleanup);
        repl_str_assign(detail, msg, strlen(msg));
        free(msg);
    }
    free(saved);
    return err ? err : cleanup;
}
#endif

// Move `src` onto `dst`, replacing whatever `dst` was. This is the
// self-rebuild primitive: on POSIX rename(2) is atomic, so a build
// program can compile its replacement beside itself and swap it in
// without ever leaving a half-written executable in place. Windows
// needs MOVEFILE_REPLACE_EXISTING to overwrite at all, and refuses
// outright while the target is a RUNNING executable -- callers rename
// the old binary out of the way first.
I32 crename_path_detail(const Str *src, const Str *dst, Str *detail) {
    char *s = dup_n((const char *)TIL_OWN_GET(I8, src->c_str), src->count);
    char *d = dup_n((const char *)TIL_OWN_GET(I8, dst->c_str), dst->count);
#ifdef _WIN32
    DWORD src_attr = GetFileAttributesA(s);
    DWORD dst_attr = GetFileAttributesA(d);
    int both_dirs = src_attr != INVALID_FILE_ATTRIBUTES && (src_attr & FILE_ATTRIBUTE_DIRECTORY) &&
        dst_attr != INVALID_FILE_ATTRIBUTES && (dst_attr & FILE_ATTRIBUTE_DIRECTORY);
    DWORD error = both_dirs ? replace_windows_directory(s, d, detail) :
                  (MoveFileExA(s, d, MOVEFILE_REPLACE_EXISTING) ? 0 : GetLastError());
    int rc = error ? til_win32_errno(error) : 0;
#else
    (void)detail;
    int rc = rename(s, d) == 0 ? 0 : errno;
#endif
    free(s);
    free(d);
    return (I32)rc;
}

I32 crename_path(const Str *src, const Str *dst) {
    return crename_path_detail(src, dst, NULL);
}

// Unlike _fullpath, resolve the last link too: rename must replace the
// file the editor read, not the directory entry for the link itself.
Str *cfile_replacement_target(const Str *path) {
#ifdef _WIN32
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    HANDLE h = CreateFileA(p, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, 0, NULL);
    free(p);
    if (h == INVALID_HANDLE_VALUE) return ext_str_box_bytes("", 0);
    // REM: the documentation says the too-small answer counts the
    // terminating NUL; if it does not, a buffer sized exactly by it is too
    // small again and this answers "" for a file that exists. That is the
    // likely cause of test/editor_desktop.til's first open_path failing on
    // the Windows host (CI runs 3467 and 3475; read from the code, not
    // confirmed there). One byte more fits either way.
    DWORD need = GetFinalPathNameByHandleA(h, NULL, 0, 0);
    DWORD cap = need ? need + 1 : 0;
    char *name = cap ? malloc(cap) : NULL;
    DWORD len = name ? GetFinalPathNameByHandleA(h, name, cap, 0) : 0;
    CloseHandle(h);
    Str *result = len && len < cap ? ext_str_box_bytes(name, len) : ext_str_box_bytes("", 0);
    free(name);
    return result;
#else
    return realpath_str(path);
#endif
}

// Publish a closed sibling without replacing any directory entry. A collision
// is distinct from other errors. Once link succeeds the save is committed,
// even if removing the staging name subsequently fails.
I32 cfile_publish_new(const Str *stage, const Str *path, I32 *cleanup) {
    char *s = dup_n((const char *)TIL_OWN_GET(I8, stage->c_str), stage->count);
    char *d = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    int error = 0;
    *cleanup = 0;
#ifdef _WIN32
    if (!MoveFileExA(s, d, 0)) error = til_win32_errno(GetLastError());
#else
    if (link(s, d) != 0) error = errno;
    else if (unlink(s) != 0) *cleanup = errno;
#endif
    free(s);
    free(d);
    return error == EEXIST ? -1 : error;
}

// Before writing any bytes, check the resolved target and copy its ordinary
// permission bits onto the open stage. Never rename over an unresolved link.
I32 cfile_prepare_replacement(const void *stage, const Str *path) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    int error = 0;
#ifdef _WIN32
    (void)stage;
    DWORD attr = GetFileAttributesA(p);
    if (attr == INVALID_FILE_ATTRIBUTES) {
        DWORD status = GetLastError();
        if (status != ERROR_FILE_NOT_FOUND) error = til_win32_errno(status);
    } else if (attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_READONLY)) {
        error = EACCES;
    }
#else
    struct stat st;
    if (lstat(p, &st) != 0) {
        if (errno != ENOENT) error = errno;
    } else if (!S_ISREG(st.st_mode)) error = EINVAL;
    else if (access(p, W_OK) != 0 || fchmod(fileno((FILE *)stage), st.st_mode & 0777) != 0) error = errno;
#endif
    free(p);
    return error;
}

// --- Argv-based process execution (issue #345) ---
//
// system_cmd/spawn_cmd above hand a STRING to /bin/sh (or cmd.exe /c):
// the shell re-splits it on whitespace, expands $VAR, globs, and the
// caller has to quote every argument back out of that -- differently
// per host. A build program cannot live with it: one path containing a
// space either breaks the command or, worse, quietly runs a different
// one. This family passes an argv VECTOR straight to posix_spawnp /
// CreateProcess, so an argument means exactly the bytes it holds. A
// shell is still reachable when the caller actually wants one, by
// asking for it: Cmd.new("sh", "-c", script).
//
// The command is accumulated on the C side (nob.h's Nob_Cmd) because a
// til Vec is a per-instantiation generated type that ext.c, compiled
// once for every program, cannot name.

typedef struct TilCmd {
    char **argv;            // NULL-terminated, argc entries used
    size_t argc;
    size_t argv_cap;
    char **env_pairs;       // "NAME=VALUE" overrides, in insertion order
    size_t envc;
    size_t env_cap;
    char *cwd;              // NULL: inherit the parent's
    char *out_path;         // NULL: inherit the parent's stdout
    char *err_path;
    int out_capture;
    int err_capture;
    int err_to_out;
    char *out_tmp;          // capture spool files, unlinked once read
    char *err_tmp;
    char *out_text;
    size_t out_len;
    char *err_text;
    size_t err_len;
    long long child;        // pid (POSIX) / HANDLE (Windows), -1 unstarted
    long long status;       // exit code, or -signal; valid once reaped
    int reaped;
} TilCmd;

static void cmd_oom(void) {
    fprintf(stderr, "cmd: allocation failed\n");
    exit(1);
}

static TilCmd *cmd_of(const void *handle, const char *who) {
    if (!handle) {
        fprintf(stderr, "%s: command already released\n", who);
        exit(1);
    }
    return (TilCmd *)handle;
}

static char *cmd_cstr(const Str *s) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, s->c_str), s->count);
    if (!p) cmd_oom();
    return p;
}

static void cmd_push(char ***vec, size_t *n, size_t *cap, char *s) {
    if (*n + 2 > *cap) {
        size_t next = *cap ? *cap * 2 : 8;
        char **grown = realloc(*vec, next * sizeof(char *));
        if (!grown) cmd_oom();
        *vec = grown;
        *cap = next;
    }
    (*vec)[(*n)++] = s;
    (*vec)[*n] = NULL;
}

// Growable byte buffer for the rendered command and, on Windows, for the
// command line and environment block handed to CreateProcess.
typedef struct CmdBuf {
    char *data;
    size_t len;
    size_t cap;
} CmdBuf;

static void cmd_buf_put(CmdBuf *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        size_t next = b->cap ? b->cap : 128;
        while (next < b->len + n + 1) next *= 2;
        char *grown = realloc(b->data, next);
        if (!grown) cmd_oom();
        b->data = grown;
        b->cap = next;
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}

static void cmd_buf_puts(CmdBuf *b, const char *s) {
    cmd_buf_put(b, s, strlen(s));
}

static char *read_file_bytes(const char *path, size_t *len_out) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "cmd: could not read captured output '%s': %s\n", path, strerror(errno));
        exit(1);
    }
    size_t cap = 65536, len = 0;
    char *buf = malloc(cap);
    if (!buf) cmd_oom();
    for (;;) {
        if (len + 1 == cap) {
            cap *= 2;
            char *grown = realloc(buf, cap);
            if (!grown) cmd_oom();
            buf = grown;
        }
        size_t got = fread(buf + len, 1, cap - len - 1, f);
        len += got;
        if (got == 0) break;
    }
    if (ferror(f)) {
        fprintf(stderr, "cmd: read error on captured output '%s'\n", path);
        exit(1);
    }
    fclose(f);
    buf[len] = '\0';
    *len_out = len;
    return buf;
}

void *ccmd_new(void) {
    TilCmd *c = calloc(1, sizeof(TilCmd));
    if (!c) cmd_oom();
    c->child = -1;
    c->status = -1;
    return (void *)c;
}

void ccmd_arg(const void *handle, const Str *arg) {
    TilCmd *c = cmd_of(handle, "ccmd_arg");
    cmd_push(&c->argv, &c->argc, &c->argv_cap, cmd_cstr(arg));
}

void ccmd_cwd(const void *handle, const Str *dir) {
    TilCmd *c = cmd_of(handle, "ccmd_cwd");
    free(c->cwd);
    c->cwd = cmd_cstr(dir);
}

void ccmd_env(const void *handle, const Str *name, const Str *value) {
    TilCmd *c = cmd_of(handle, "ccmd_env");
    char *pair = malloc(name->count + value->count + 2);
    if (!pair) cmd_oom();
    memcpy(pair, TIL_OWN_GET(I8, name->c_str), name->count);
    pair[name->count] = '=';
    memcpy(pair + name->count + 1, TIL_OWN_GET(I8, value->c_str), value->count);
    pair[name->count + 1 + value->count] = '\0';
    cmd_push(&c->env_pairs, &c->envc, &c->env_cap, pair);
}

void ccmd_stdout_file(const void *handle, const Str *path) {
    TilCmd *c = cmd_of(handle, "ccmd_stdout_file");
    free(c->out_path);
    c->out_path = cmd_cstr(path);
    c->out_capture = 0;
}

void ccmd_stderr_file(const void *handle, const Str *path) {
    TilCmd *c = cmd_of(handle, "ccmd_stderr_file");
    free(c->err_path);
    c->err_path = cmd_cstr(path);
    c->err_capture = 0;
    c->err_to_out = 0;
}

void ccmd_stderr_to_stdout(const void *handle) {
    TilCmd *c = cmd_of(handle, "ccmd_stderr_to_stdout");
    c->err_to_out = 1;
    c->err_capture = 0;
    free(c->err_path);
    c->err_path = NULL;
}

void ccmd_capture(const void *handle, Bool out, Bool err) {
    TilCmd *c = cmd_of(handle, "ccmd_capture");
    if (out) {
        c->out_capture = 1;
        free(c->out_path);
        c->out_path = NULL;
    }
    if (err) {
        c->err_capture = 1;
        c->err_to_out = 0;
        free(c->err_path);
        c->err_path = NULL;
    }
}

// The command as a human would type it. For LOGS ONLY -- nothing ever
// executes this string, which is why it can afford to be readable
// rather than round-trip exact.
Str *ccmd_render(const void *handle) {
    TilCmd *c = cmd_of(handle, "ccmd_render");
    CmdBuf b = {0};
    for (size_t i = 0; i < c->argc; i++) {
        if (i > 0) cmd_buf_puts(&b, " ");
        const char *a = c->argv[i];
        int quote = (*a == '\0');
        for (const char *p = a; *p && !quote; p++) {
            if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '"' || *p == '\'' ||
                *p == '$' || *p == '\\' || *p == '*' || *p == '&' || *p == '|' ||
                *p == ';' || *p == '<' || *p == '>' || *p == '(' || *p == ')') quote = 1;
        }
        if (!quote) {
            cmd_buf_puts(&b, a);
            continue;
        }
        cmd_buf_puts(&b, "'");
        for (const char *p = a; *p; p++) {
            if (*p == '\'') cmd_buf_puts(&b, "'\\''");
            else cmd_buf_put(&b, p, 1);
        }
        cmd_buf_puts(&b, "'");
    }
    if (c->cwd) {
        cmd_buf_puts(&b, "   [cwd ");
        cmd_buf_puts(&b, c->cwd);
        cmd_buf_puts(&b, "]");
    }
    Str *s = ext_str_box_bytes((const char *)(b.data ? b.data : ""), (size_t)((USize)b.len));
    free(b.data);
    return s;
}

static void cmd_slurp(TilCmd *c) {
    if (c->out_tmp) {
        c->out_text = read_file_bytes(c->out_tmp, &c->out_len);
        remove(c->out_tmp);
        free(c->out_tmp);
        c->out_tmp = NULL;
    }
    if (c->err_tmp) {
        c->err_text = read_file_bytes(c->err_tmp, &c->err_len);
        remove(c->err_tmp);
        free(c->err_tmp);
        c->err_tmp = NULL;
    }
}

#if defined(__EMSCRIPTEN__)

static void cmd_start_impl(TilCmd *c) {
    fprintf(stderr, "cmd: cannot run '%s': process execution is not available on wasm\n",
            c->argc ? c->argv[0] : "");
    exit(1);
}

static int cmd_reap_impl(TilCmd *c, int block) {
    (void)c;
    (void)block;
    fprintf(stderr, "cmd: process execution is not available on wasm\n");
    exit(1);
    return 0;
}

#elif defined(_WIN32)

// CommandLineToArgvW's rules, which every C runtime's startup code
// follows in reverse: a backslash run is literal unless a quote follows
// it, in which case the run is doubled and the quote escaped. An
// argument needs quoting when it is empty or holds a space, tab or
// quote. Getting this wrong is how a windows build silently passes
// C:\path\ as C:\path".
static char *win_quote_arg(const char *arg) {
    int needs = (*arg == '\0');
    for (const char *p = arg; *p && !needs; p++) {
        if (*p == ' ' || *p == '\t' || *p == '"') needs = 1;
        // A Cygwin or MSYS2 program (the echo, sh and coreutils of an
        // MSYS2 shell) started by a native one expands the wildcards of
        // every UNQUOTED argument itself, as its missing shell would have:
        // Cmd.new("echo", "*") printed the directory listing (CI run 3133,
        // test/process.til). Quoted, the argument arrives as written; a
        // native program's argv is the same either way. Such a program
        // also takes ' for a quote: an unquoted c'd opened one that took
        // the rest of the line (CI run 3139); inside "..." it is literal.
        if (*p == '*' || *p == '?' || *p == '[' || *p == '\'') needs = 1;
    }
    size_t len = strlen(arg);
    char *out = malloc(len * 2 + 3);
    if (!out) cmd_oom();
    if (!needs) {
        memcpy(out, arg, len + 1);
        return out;
    }
    size_t n = 0;
    size_t slashes = 0;
    out[n++] = '"';
    for (const char *p = arg;; p++) {
        if (*p == '\\') {
            slashes++;
            continue;
        }
        if (*p == '\0') {
            for (size_t i = 0; i < slashes * 2; i++) out[n++] = '\\';
            break;
        }
        if (*p == '"') {
            for (size_t i = 0; i < slashes * 2 + 1; i++) out[n++] = '\\';
            slashes = 0;
            out[n++] = '"';
            continue;
        }
        for (size_t i = 0; i < slashes; i++) out[n++] = '\\';
        slashes = 0;
        out[n++] = *p;
    }
    out[n++] = '"';
    out[n] = '\0';
    return out;
}

static char *win_env_block(TilCmd *c) {
    if (c->envc == 0) return NULL;
    char *parent = GetEnvironmentStringsA();
    if (!parent) {
        fprintf(stderr, "cmd: GetEnvironmentStrings failed\n");
        exit(1);
    }
    CmdBuf b = {0};
    for (const char *e = parent; *e; e += strlen(e) + 1) {
        const char *eq = strchr(e, '=');
        if (!eq) continue;
        size_t nlen = (size_t)(eq - e);
        int shadowed = 0;
        for (size_t j = 0; j < c->envc && !shadowed; j++) {
            const char *oeq = strchr(c->env_pairs[j], '=');
            size_t olen = (size_t)(oeq - c->env_pairs[j]);
            // Windows environment names are case-insensitive, so an
            // override of "path" must displace the inherited "Path".
            if (olen == nlen && _strnicmp(e, c->env_pairs[j], nlen) == 0) shadowed = 1;
        }
        if (shadowed) continue;
        cmd_buf_put(&b, e, strlen(e) + 1);
    }
    FreeEnvironmentStringsA(parent);
    for (size_t j = 0; j < c->envc; j++) {
        cmd_buf_put(&b, c->env_pairs[j], strlen(c->env_pairs[j]) + 1);
    }
    cmd_buf_put(&b, "", 1);
    return b.data;
}

static HANDLE win_out_handle(const char *path) {
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;
    HANDLE h = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        fprintf(stderr, "cmd: cannot open '%s' for output\n", path);
        exit(1);
    }
    return h;
}

static char *cmd_temp_path(void) {
    if (mkdir_one("tmp") != 0) {
        fprintf(stderr, "cmd: could not create local 'tmp' directory: %s\n", strerror(errno));
        exit(1);
    }
    // The POSIX spool's name (mkstemp's tmp/til_cmd_XXXXXX), made unique by
    // pid and a counter and claimed with CREATE_NEW: GetTempFileName's
    // three-letter prefix named it tmp\tilXXXX.tmp, which nothing that
    // looks for a capture spool recognises.
    static unsigned long spool_count = 0;
    char path[MAX_PATH];
    for (;;) {
        spool_count++;
        snprintf(path, sizeof(path), "tmp/til_cmd_%lu_%lu", (unsigned long)GetCurrentProcessId(), spool_count);
        HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
            return dup_n(path, strlen(path));
        }
        if (GetLastError() != ERROR_FILE_EXISTS) {
            fprintf(stderr, "cmd: cannot create the capture spool '%s' (Win32 error %lu)\n",
                    path, (unsigned long)GetLastError());
            exit(1);
        }
    }
}

static void cmd_start_impl(TilCmd *c) {
    // A relative program path with a directory in it names a file from
    // the child's directory, as posix_spawnp does after Cmd.cwd's chdir.
    // CreateProcess resolves it from this process's directory instead,
    // so `Cmd.new("../../bin/til").cwd(dir)` missed on Windows only.
    const char *prog = c->argv[0];
    char *prog_in_cwd = NULL;
    int prog_has_dir = strchr(prog, '/') != NULL || strchr(prog, '\\') != NULL;
    int prog_absolute = prog[0] == '/' || prog[0] == '\\' || (prog[0] != '\0' && prog[1] == ':');
    if (c->cwd && prog_has_dir && !prog_absolute) {
        size_t cwd_len = strlen(c->cwd);
        size_t prog_len = strlen(prog);
        prog_in_cwd = malloc(cwd_len + 1 + prog_len + 1);
        memcpy(prog_in_cwd, c->cwd, cwd_len);
        prog_in_cwd[cwd_len] = '/';
        memcpy(prog_in_cwd + cwd_len + 1, prog, prog_len + 1);
    }
    CmdBuf line = {0};
    for (size_t i = 0; i < c->argc; i++) {
        if (i > 0) cmd_buf_puts(&line, " ");
        char *q = win_quote_arg(i == 0 && prog_in_cwd ? prog_in_cwd : c->argv[i]);
        cmd_buf_puts(&line, q);
        free(q);
    }
    free(prog_in_cwd);

    HANDLE out = INVALID_HANDLE_VALUE;
    HANDLE err = INVALID_HANDLE_VALUE;
    if (c->out_capture) {
        c->out_tmp = cmd_temp_path();
        out = win_out_handle(c->out_tmp);
    } else if (c->out_path) {
        out = win_out_handle(c->out_path);
    }
    if (c->err_capture) {
        c->err_tmp = cmd_temp_path();
        err = win_out_handle(c->err_tmp);
    } else if (c->err_path) {
        err = win_out_handle(c->err_path);
    }

    STARTUPINFOA si = {0};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = out != INVALID_HANDLE_VALUE ? out : GetStdHandle(STD_OUTPUT_HANDLE);
    if (c->err_to_out) si.hStdError = si.hStdOutput;
    else si.hStdError = err != INVALID_HANDLE_VALUE ? err : GetStdHandle(STD_ERROR_HANDLE);

    char *envb = win_env_block(c);
    PROCESS_INFORMATION pi = {0};
    BOOL ok = CreateProcessA(NULL, line.data, NULL, NULL, TRUE, 0, envb, c->cwd, &si, &pi);
    free(envb);
    if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
    if (err != INVALID_HANDLE_VALUE) CloseHandle(err);
    if (!ok) {
        fprintf(stderr, "cmd: cannot execute '%s' (CreateProcess failed, error %lu)\n",
                c->argv[0], (unsigned long)GetLastError());
        free(line.data);
        exit(1);
    }
    free(line.data);
    CloseHandle(pi.hThread);
    c->child = (long long)(intptr_t)pi.hProcess;
}

static int cmd_reap_impl(TilCmd *c, int block) {
    HANDLE h = (HANDLE)(intptr_t)c->child;
    DWORD waited = WaitForSingleObject(h, block ? INFINITE : 0);
    if (waited == WAIT_TIMEOUT) return 0;
    DWORD code = 0;
    GetExitCodeProcess(h, &code);
    CloseHandle(h);
    c->status = (long long)code;
    return 1;
}

#else

static char *cmd_temp_file(int *fd_out) {
    // Capture belongs to the caller's working directory, just like
    // explicit redirections; Cmd.cwd only changes the child's directory.
    // mkstemp keeps each spool private (0600) and collision-free.
    if (mkdir("tmp", 0700) != 0 && errno != EEXIST) {
        fprintf(stderr, "cmd: could not create local 'tmp' directory: %s\n", strerror(errno));
        exit(1);
    }
    char tmpl[] = "tmp/til_cmd_XXXXXX";
    int fd = mkstemp(tmpl);
    if (fd < 0) {
        fprintf(stderr, "cmd: could not create a capture file in local 'tmp': %s\n", strerror(errno));
        exit(1);
    }
    *fd_out = fd;
    return dup_n(tmpl, strlen(tmpl));
}

static int cmd_out_fd(const char *path) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        fprintf(stderr, "cmd: cannot open '%s' for output: %s\n", path, strerror(errno));
        exit(1);
    }
    return fd;
}

// The child's environment, assembled as the envp posix_spawn takes.
// NULL means "inherit unchanged", which is the common case.
static char **cmd_child_env(TilCmd *c) {
    if (c->envc == 0) return NULL;
    char **parent = TIL_ENVIRON;
    size_t base = 0;
    while (parent[base]) base++;
    char **out = malloc((base + c->envc + 1) * sizeof(char *));
    if (!out) cmd_oom();
    size_t n = 0;
    for (size_t i = 0; i < base; i++) {
        int shadowed = 0;
        for (size_t j = 0; j < c->envc && !shadowed; j++) {
            const char *eq = strchr(c->env_pairs[j], '=');
            size_t nlen = (size_t)(eq - c->env_pairs[j]);
            if (strncmp(parent[i], c->env_pairs[j], nlen) == 0 && parent[i][nlen] == '=') shadowed = 1;
        }
        if (!shadowed) out[n++] = parent[i];
    }
    for (size_t j = 0; j < c->envc; j++) out[n++] = c->env_pairs[j];
    out[n] = NULL;
    return out;
}

static void cmd_action(int rc, const char *what) {
    if (rc == 0) return;
    fprintf(stderr, "cmd: %s: %s\n", what, strerror(rc));
    exit(1);
}

// The program never started. Reported the way the shell reports it and
// the way the fork-era child did after printing its reason: status 127.
// The Cmd counts as started and finished, so wait/poll/status answer
// without a process behind them; 0 is no child's pid.
static void cmd_never_ran(TilCmd *c) {
    c->child = 0;
    c->status = 127;
    c->reaped = 1;
    cmd_slurp(c);
}

// posix_spawnp, not fork+exec. A fork is not survivable in a sanitized
// process on macOS: libSystem's atfork child handlers (xpc_atfork_child)
// allocate before the exec ever happens, that allocation goes through
// ASAN's allocator, and whenever its stack depot has to grow right then
// the child dies in os_unfair_lock ("BUG IN CLIENT OF LIBPLATFORM:
// os_unfair_lock is corrupt", "crashed on child side of fork pre-exec",
// SIGKILL) -- which is what test/process.til's first `echo` did under
// bin/til_asan interpret on the arm64 runner, deterministically per
// commit and flipping with unrelated interpreter changes, because what
// decides it is how many stack traces the parent had recorded by then.
// posix_spawn is a syscall there and runs no handlers; glibc's is a
// vfork-style clone, so neither host duplicates the parent's locks.
static void cmd_start_impl(TilCmd *c) {
    int out_fd = -1;
    int err_fd = -1;
    if (c->out_capture) c->out_tmp = cmd_temp_file(&out_fd);
    else if (c->out_path) out_fd = cmd_out_fd(c->out_path);
    if (c->err_capture) c->err_tmp = cmd_temp_file(&err_fd);
    else if (c->err_path && !c->err_to_out) err_fd = cmd_out_fd(c->err_path);

    char **child_env = cmd_child_env(c);
    posix_spawn_file_actions_t actions;
    cmd_action(posix_spawn_file_actions_init(&actions), "spawn setup failed");
    if (out_fd >= 0) {
        cmd_action(posix_spawn_file_actions_adddup2(&actions, out_fd, STDOUT_FILENO), "spawn setup failed");
    }
    if (c->err_to_out) {
        cmd_action(posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO), "spawn setup failed");
    } else if (err_fd >= 0) {
        cmd_action(posix_spawn_file_actions_adddup2(&actions, err_fd, STDERR_FILENO), "spawn setup failed");
    }
    if (out_fd > STDERR_FILENO) cmd_action(posix_spawn_file_actions_addclose(&actions, out_fd), "spawn setup failed");
    if (err_fd > STDERR_FILENO) cmd_action(posix_spawn_file_actions_addclose(&actions, err_fd), "spawn setup failed");

    // Cmd.cwd: the one thing posix_spawn has no portable action for
    // (addchdir_np needs macOS 10.15, above the x64 target's 10.12), so
    // this process steps into the directory around the spawn and back.
    // The capture spools and redirections above were already opened
    // against the caller's directory, as documented. til programs are
    // single-threaded, so nothing else observes the excursion.
    int here = -1;
    if (c->cwd) {
        here = open(".", O_RDONLY);
        if (here < 0) {
            fprintf(stderr, "cmd: cannot open the current directory: %s\n", strerror(errno));
            exit(1);
        }
        if (chdir(c->cwd) != 0) {
            fprintf(stderr, "cmd: cannot enter '%s': %s\n", c->cwd, strerror(errno));
            close(here);
            posix_spawn_file_actions_destroy(&actions);
            free(child_env);
            if (out_fd >= 0) close(out_fd);
            if (err_fd >= 0) close(err_fd);
            cmd_never_ran(c);
            return;
        }
    }
    // Whatever this process has buffered must reach its fd before the
    // child writes to the same one, or the two interleave out of order.
    fflush(NULL);
    pid_t pid = -1;
    int rc = posix_spawnp(&pid, c->argv[0], &actions, NULL, c->argv,
                          child_env ? child_env : TIL_ENVIRON);
    if (here >= 0) {
        if (fchdir(here) != 0) {
            fprintf(stderr, "cmd: cannot return from '%s': %s\n", c->cwd, strerror(errno));
            exit(1);
        }
        close(here);
    }
    posix_spawn_file_actions_destroy(&actions);
    free(child_env);
    if (out_fd >= 0) close(out_fd);
    if (err_fd >= 0) close(err_fd);
    if (rc != 0) {
        fprintf(stderr, "cmd: cannot execute '%s': %s\n", c->argv[0], strerror(rc));
        cmd_never_ran(c);
        return;
    }
    c->child = (long long)pid;
}

// Exit code as it is, or -signal when the child was killed by one: a
// build that stops because the compiler was OOM-killed must not read as
// "exited with 137" and be mistaken for an ordinary compiler error.
static int cmd_reap_impl(TilCmd *c, int block) {
    int st = 0;
    pid_t r;
    do {
        r = waitpid((pid_t)c->child, &st, block ? 0 : WNOHANG);
    } while (r < 0 && errno == EINTR);
    if (r == 0) return 0;
    if (r < 0) {
        fprintf(stderr, "cmd: waitpid failed for '%s': %s\n", c->argv[0], strerror(errno));
        exit(1);
    }
    if (WIFEXITED(st)) c->status = (long long)WEXITSTATUS(st);
    else if (WIFSIGNALED(st)) c->status = -(long long)WTERMSIG(st);
    else c->status = 127;
    return 1;
}

#endif

// Start the command without waiting for it. Returns the child's pid
// (POSIX) or process handle (Windows) so a caller can report it; the
// Cmd itself remembers the child, so wait/poll take no pid.
I64 ccmd_start(const void *handle) {
    TilCmd *c = cmd_of(handle, "ccmd_start");
    if (c->argc == 0) {
        fprintf(stderr, "ccmd_start: no program to run -- the command has no arguments\n");
        exit(1);
    }
    if (c->child >= 0) {
        fprintf(stderr, "ccmd_start: '%s' is already running\n", c->argv[0]);
        exit(1);
    }
    cmd_start_impl(c);
    return (I64)c->child;
}

I64 ccmd_wait(const void *handle) {
    TilCmd *c = cmd_of(handle, "ccmd_wait");
    if (c->reaped) return (I64)c->status;
    if (c->child < 0) {
        fprintf(stderr, "ccmd_wait: command was never started\n");
        exit(1);
    }
    cmd_reap_impl(c, 1);
    c->reaped = 1;
    cmd_slurp(c);
    return (I64)c->status;
}

// True once the child has finished (and its captures have been read).
// False means still running -- deliberately NOT a status sentinel, since
// every I64 is a legal status once signals report as negatives.
Bool ccmd_poll(const void *handle) {
    TilCmd *c = cmd_of(handle, "ccmd_poll");
    if (c->reaped) return true;
    if (c->child < 0) {
        fprintf(stderr, "ccmd_poll: command was never started\n");
        exit(1);
    }
    if (!cmd_reap_impl(c, 0)) return false;
    c->reaped = 1;
    cmd_slurp(c);
    return true;
}

I64 ccmd_status(const void *handle) {
    TilCmd *c = cmd_of(handle, "ccmd_status");
    if (!c->reaped) {
        fprintf(stderr, "ccmd_status: '%s' has not finished yet\n", c->argc ? c->argv[0] : "");
        exit(1);
    }
    return (I64)c->status;
}

Str *ccmd_out(const void *handle) {
    TilCmd *c = cmd_of(handle, "ccmd_out");
    if (!c->out_capture) {
        fprintf(stderr, "ccmd_out: stdout of '%s' was not captured\n", c->argc ? c->argv[0] : "");
        exit(1);
    }
    if (!c->reaped) {
        fprintf(stderr, "ccmd_out: '%s' has not finished yet\n", c->argv[0]);
        exit(1);
    }
    return ext_str_box_bytes((const char *)c->out_text, (size_t)((USize)c->out_len));
}

Str *ccmd_err(const void *handle) {
    TilCmd *c = cmd_of(handle, "ccmd_err");
    if (!c->err_capture) {
        fprintf(stderr, "ccmd_err: stderr of '%s' was not captured\n", c->argc ? c->argv[0] : "");
        exit(1);
    }
    if (!c->reaped) {
        fprintf(stderr, "ccmd_err: '%s' has not finished yet\n", c->argv[0]);
        exit(1);
    }
    return ext_str_box_bytes((const char *)c->err_text, (size_t)((USize)c->err_len));
}

// Releasing a Cmd whose child is still running JOINS it first: the
// alternative is a zombie nobody can reap and a capture spool file
// nobody deletes. Callers that care about the status ask for it before
// dropping the command.
void ccmd_free(const void *handle) {
    if (!handle) {
        fprintf(stderr, "ccmd_free: command already released\n");
        exit(1);
    }
    TilCmd *c = (TilCmd *)handle;
    if (c->child >= 0 && !c->reaped) {
        cmd_reap_impl(c, 1);
        c->reaped = 1;
        cmd_slurp(c);
    }
    for (size_t i = 0; i < c->argc; i++) free(c->argv[i]);
    free(c->argv);
    for (size_t i = 0; i < c->envc; i++) free(c->env_pairs[i]);
    free(c->env_pairs);
    free(c->cwd);
    free(c->out_path);
    free(c->err_path);
    free(c->out_tmp);
    free(c->err_tmp);
    free(c->out_text);
    free(c->err_text);
    free(c);
}

I64 clock_ms(void) {
#ifdef _WIN32
    return (I64)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (I64)ts.tv_sec * 1000 + (I64)ts.tv_nsec / 1000000;
#endif
}

I64 get_thread_count(void) {
#ifdef _WIN32
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return (I64)si.dwNumberOfProcessors;
#else
    long count = sysconf(_SC_NPROCESSORS_ONLN);
    return count > 0 ? (I64)count : 1;
#endif
}

U64 peak_rss_bytes(void) {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (!GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) return 0;
    return (U64)pmc.PeakWorkingSetSize;
#elif defined(__EMSCRIPTEN__)
    return 0;
#else
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0) return 0;
#if defined(__APPLE__)
    return (U64)ru.ru_maxrss;
#else
    return (U64)ru.ru_maxrss * 1024ULL;
#endif
#endif
}

// __linux__, not just POSIX: these walk /proc, which macOS does not have.
// On macOS they would compile as unused static functions and trip
// -Werror=unused-function (current_rss_bytes only calls them on __linux__).
#if defined(__linux__)
static U64 proc_rss_bytes(pid_t pid) {
    char path[64];
    snprintf(path, sizeof(path), "/proc/%lld/statm", (long long)pid);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    unsigned long long total_pages = 0;
    unsigned long long resident_pages = 0;
    int scanned = fscanf(f, "%llu %llu", &total_pages, &resident_pages);
    fclose(f);
    if (scanned != 2) return 0;
    long page_size = sysconf(_SC_PAGESIZE);
    if (page_size <= 0) page_size = 4096;
    return (U64)resident_pages * (U64)page_size;
}

// A "child" in /proc/<pid>/task/<pid>/children can be either a real child
// process or (on some kernels, e.g. 4.4) a thread of another process. Threads
// share memory with their process leader, so summing their RSS double-counts.
// Return 1 iff tid is the thread-group leader of its own process.
static int is_process_leader(pid_t tid) {
    char path[64];
    snprintf(path, sizeof(path), "/proc/%lld/status", (long long)tid);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char line[128];
    int leader = 0;
    while (fgets(line, sizeof(line), f)) {
        long long tgid;
        if (sscanf(line, "Tgid: %lld", &tgid) == 1) {
            leader = (tgid == (long long)tid);
            break;
        }
    }
    fclose(f);
    return leader;
}

typedef struct {
    pid_t pid;
    U64 rss;
} ProcRssSpace;

typedef struct {
    ProcRssSpace *spaces;
    size_t count;
    size_t cap;
    U64 total;
} ProcRssSample;

static void proc_sample_rss(pid_t pid, ProcRssSample *sample) {
    size_t i = 0;
    while (i < sample->count) {
        long same_vm = syscall(SYS_kcmp, pid, sample->spaces[i].pid,
                               KCMP_VM, 0UL, 0UL);
        if (same_vm == 0) return;
        if (same_vm < 0) {
            if (errno == EINTR) continue;
            // Processes may exit while /proc is sampled. Remove a departed
            // representative rather than counting its surviving sharer twice.
            if (errno == ESRCH) {
                if (proc_rss_bytes(sample->spaces[i].pid) == 0) {
                    sample->total -= sample->spaces[i].rss;
                    sample->spaces[i] = sample->spaces[--sample->count];
                    continue;
                }
                if (proc_rss_bytes(pid) == 0) return;
                continue;
            }
            perror("current_rss_bytes: kcmp(KCMP_VM)");
            exit(1);
        }
        i++;
    }
    // Compare address spaces BEFORE reading RSS: a posix_spawn/vfork child
    // may exec between those operations. Reading first could retain its large
    // shared RSS and then mistake its new, independent address space for it.
    U64 rss = proc_rss_bytes(pid);
    if (rss == 0) return; // Exited, or a zombie with no address space.
    if (sample->count == sample->cap) {
        sample->cap = sample->cap ? sample->cap * 2 : 16;
        sample->spaces = realloc(sample->spaces, sample->cap * sizeof(*sample->spaces));
    }
    sample->spaces[sample->count++] = (ProcRssSpace){pid, rss};
    sample->total += rss;
}

static void proc_tree_rss_bytes(pid_t pid, ProcRssSample *sample) {
    // CLONE_VM without CLONE_THREAD creates distinct process leaders sharing
    // ONE address space (notably posix_spawn's pre-exec child). Tgid alone
    // cannot deduplicate them. Still walk their children: those may have exec'd.
    proc_sample_rss(pid, sample);
    char path[96];
    snprintf(path, sizeof(path), "/proc/%lld/task/%lld/children",
             (long long)pid, (long long)pid);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    char buf[4096];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    char *p = buf;
    while (*p) {
        while (*p == ' ' || *p == '\n' || *p == '\t') p++;
        if (!*p) break;
        char *end = p;
        long long child = strtoll(p, &end, 10);
        if (end == p) break;
        if (child > 0 && is_process_leader((pid_t)child)) {
            proc_tree_rss_bytes((pid_t)child, sample);
        }
        p = end;
    }
}
#endif  // __linux__

U64 current_rss_bytes(I64 pid) {
#if defined(__linux__)
    ProcRssSample sample = {0};
    proc_tree_rss_bytes((pid_t)pid, &sample);
    U64 total = sample.total;
    free(sample.spaces);
    return total;
#else
    (void)pid;
    return 0;
#endif
}

#ifdef TIL_CPTR32
// Interpreted code reaches the allocator through these names, and what it
// allocates is freed by compiled code (and vice versa): both sides must use
// the cage. A symbol search would find the C library's instead, through the
// user .so's handle too, since that searches the .so's own dependencies.
static U8 *ffi_cage_symbol(const Str *name) {
    if (name->count == 6 && memcmp(TIL_OWN_GET(I8, name->c_str), "malloc", 6) == 0) return (U8 *)til_malloc;
    if (name->count == 6 && memcmp(TIL_OWN_GET(I8, name->c_str), "calloc", 6) == 0) return (U8 *)til_calloc;
    if (name->count == 7 && memcmp(TIL_OWN_GET(I8, name->c_str), "realloc", 7) == 0) return (U8 *)til_realloc;
    if (name->count == 4 && memcmp(TIL_OWN_GET(I8, name->c_str), "free", 4) == 0) return (U8 *)til_free;
    return NULL;
}
#define TIL_FFI_CAGE_SYMBOL(name) do { U8 *cage_sym = ffi_cage_symbol(name); if (cage_sym) return cage_sym; } while (0)
#else
#define TIL_FFI_CAGE_SYMBOL(name) ((void)0)
#endif

#ifdef _WIN32
// Load a DLL so that its own directory is searched for the DLLs it
// imports -- a til library's shared core beside it in gen/lib, as the
// '$ORIGIN' rpath does on the ELF hosts. LoadLibrary searches the
// executable's directory and PATH instead, so such a library "could not
// be found" (CI run 3129, ffi_lib_layout). LOAD_WITH_ALTERED_SEARCH_PATH
// takes an absolute path; a bare name keeps the ordinary search.
static HMODULE til_load_library(const char *path) {
    if (strchr(path, '/') == NULL && strchr(path, '\\') == NULL) return LoadLibraryA(path);
    char *abs = _fullpath(NULL, path, 0);
    if (abs == NULL) return NULL;
    for (char *q = abs; *q; q++) if (*q == '/') *q = '\\';
    HMODULE h = LoadLibraryExA(abs, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    DWORD error = GetLastError();
    // _fullpath allocated with libc's malloc: (free) bypasses the cage macro.
    (free)(abs);
    SetLastError(error);
    return h;
}

// dup_n on every Str reaching a C string API here: only owned til Strs
// carry a NUL past count, views (substr/trim/from_c_str) do not.
Bool ffi_load_global_lib(const Str *soname) {
    char *s = dup_n((const char *)TIL_OWN_GET(I8, soname->c_str), soname->count);
    Bool ok = til_load_library(s) != NULL;
    free(s);
    return ok;
}

// Windows does not let go of a loaded module's file, so the bridge the
// interpreter built cannot be removed right after loading as on the other
// hosts: it goes when the module is closed, or when the process exits.
static char *ffi_user_so_path;
void ffi_close_user_so(void);

Bool ffi_open_user_so(const Str *path) {
    static Bool closes_at_exit;
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    ffi_handle = til_load_library(p);
    if (!ffi_handle) {
        DWORD error = GetLastError();
        free(p);
        SetLastError(error);
        return 0;
    }
    ffi_user_so_path = p;
    if (!closes_at_exit) {
        closes_at_exit = 1;
        atexit(ffi_close_user_so);
    }
    return 1;
}

// What this executable exports, written as a module-definition file: the
// input dlltool turns into the import library an interpreted link_c bridge
// links against (interpreter.til, ffi_init_user_so). A PE module resolves
// every name when it is linked, so the runtime's names the bridge uses
// (til_malloc, til_cage_base, ...) have to be imported from this image; an
// ELF host leaves them undefined until the bridge is loaded.
//
// LIBRARY is the file this process runs from, not the name the image was
// linked under: the loader resolves the bridge's import against the loaded
// module of that name, which is this one. An export outside the executable
// sections is marked DATA, so the import library gives it no call thunk and
// a reference to the variable reaches the variable.
Bool ffi_write_host_exports(const Str *path) {
    BYTE *base = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (dir.Size == 0) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    char image_path[MAX_PATH];
    DWORD image_len = GetModuleFileNameA(NULL, image_path, sizeof(image_path));
    if (image_len == 0 || image_len == sizeof(image_path)) return 0;
    const char *image_name = image_path;
    for (const char *c = image_path; *c; c++) {
        if (*c == '\\' || *c == '/') image_name = c + 1;
    }
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    HANDLE file = CreateFileA(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    free(p);
    if (file == INVALID_HANDLE_VALUE) return 0;
    IMAGE_EXPORT_DIRECTORY *exports = (IMAGE_EXPORT_DIRECTORY *)(base + dir.VirtualAddress);
    DWORD *names = (DWORD *)(base + exports->AddressOfNames);
    WORD *ordinals = (WORD *)(base + exports->AddressOfNameOrdinals);
    DWORD *addresses = (DWORD *)(base + exports->AddressOfFunctions);
    IMAGE_SECTION_HEADER *sections = IMAGE_FIRST_SECTION(nt);
    CmdBuf text = {0};
    cmd_buf_puts(&text, "LIBRARY \"");
    cmd_buf_puts(&text, image_name);
    cmd_buf_puts(&text, "\"\nEXPORTS\n");
    for (DWORD i = 0; i < exports->NumberOfNames; i++) {
        DWORD rva = addresses[ordinals[i]];
        Bool is_code = 0;
        for (WORD s = 0; s < nt->FileHeader.NumberOfSections; s++) {
            if (rva >= sections[s].VirtualAddress && rva - sections[s].VirtualAddress < sections[s].Misc.VirtualSize) {
                is_code = (sections[s].Characteristics & IMAGE_SCN_MEM_EXECUTE) != 0;
                break;
            }
        }
        cmd_buf_puts(&text, (const char *)(base + names[i]));
        cmd_buf_puts(&text, is_code ? "\n" : " DATA\n");
    }
    DWORD written = 0;
    DWORD length = (DWORD)text.len;
    BOOL ok = WriteFile(file, text.data, length, &written, NULL) && written == length;
    DWORD error = GetLastError();
    CloseHandle(file);
    free(text.data);
    SetLastError(error);
    return ok ? 1 : 0;
}

void ffi_close_user_so(void) {
    if (ffi_handle) {
        FreeLibrary(ffi_handle);
        ffi_handle = NULL;
    }
    if (ffi_user_so_path) {
        DeleteFileA(ffi_user_so_path);
        free(ffi_user_so_path);
        ffi_user_so_path = NULL;
    }
}

U8 *ffi_user_symbol(const Str *name) {
    if (!ffi_handle) return NULL;
    TIL_FFI_CAGE_SYMBOL(name);
    char *n = dup_n((const char *)TIL_OWN_GET(I8, name->c_str), name->count);
    U8 *sym = (U8 *)GetProcAddress(ffi_handle, n);
    free(n);
    return sym;
}

U8 *ffi_global_symbol(const Str *name) {
    TIL_FFI_CAGE_SYMBOL(name);
    // Walk loaded modules looking for the symbol. Mirrors RTLD_DEFAULT
    // semantics well enough for the built-in libs til links against.
    HMODULE mods[256];
    DWORD needed = 0;
    if (!EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &needed)) return NULL;
    DWORD count = needed / sizeof(HMODULE);
    if (count > 256) count = 256;
    char *n = dup_n((const char *)TIL_OWN_GET(I8, name->c_str), name->count);
    for (DWORD i = 0; i < count; i++) {
        FARPROC p = GetProcAddress(mods[i], n);
        if (p) {
            free(n);
            return (U8 *)p;
        }
    }
    free(n);
    return NULL;
}

Str *ffi_last_error(void) {
    DWORD err = GetLastError();
    if (!err) {
        return ext_str_box_bytes((const char *)"", (size_t)(0));
    }
    char buf[512];
    DWORD n = FormatMessageA(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, err, 0, buf, sizeof(buf), NULL);
    if (n == 0) {
        snprintf(buf, sizeof(buf), "Windows error %lu", (unsigned long)err);
        n = (DWORD)strlen(buf);
    }
    return ext_str_box_bytes((const char *)buf, (size_t)((USize)n));
}
#elif defined(__EMSCRIPTEN__)
Bool ffi_load_global_lib(const Str *soname) {
    (void)soname;
    return 0;
}

Bool ffi_open_user_so(const Str *path) {
    (void)path;
    return 0;
}

// Only a Windows host links a bridge against its executable (see the
// _WIN32 definition); interpreter.til calls this nowhere else.
Bool ffi_write_host_exports(const Str *path) {
    (void)path;
    fprintf(stderr, "ffi_write_host_exports: called on a host that is not Windows\n");
    exit(1);
}

void ffi_close_user_so(void) {
}

U8 *ffi_user_symbol(const Str *name) {
    (void)name;
    return NULL;
}

U8 *ffi_global_symbol(const Str *name) {
    (void)name;
    return NULL;
}

Str *ffi_last_error(void) {
    return ext_str_box_bytes((const char *)"", (size_t)(0));
}
#else
// dup_n on every Str reaching a C string API here: only owned til Strs
// carry a NUL past count, views (substr/trim/from_c_str) do not.
Bool ffi_load_global_lib(const Str *soname) {
    char *s = dup_n((const char *)TIL_OWN_GET(I8, soname->c_str), soname->count);
    Bool ok = dlopen(s, RTLD_NOW | RTLD_GLOBAL) != NULL;
    free(s);
    return ok;
}

Bool ffi_open_user_so(const Str *path) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
    ffi_handle = dlopen(p, RTLD_NOW);
    free(p);
    return ffi_handle != NULL;
}

// Only a Windows host links a bridge against its executable (see the
// _WIN32 definition); interpreter.til calls this nowhere else.
Bool ffi_write_host_exports(const Str *path) {
    (void)path;
    fprintf(stderr, "ffi_write_host_exports: called on a host that is not Windows\n");
    exit(1);
}

void ffi_close_user_so(void) {
    if (ffi_handle) {
        dlclose(ffi_handle);
        ffi_handle = NULL;
    }
}

U8 *ffi_user_symbol(const Str *name) {
    if (!ffi_handle) return NULL;
    TIL_FFI_CAGE_SYMBOL(name);
    char *n = dup_n((const char *)TIL_OWN_GET(I8, name->c_str), name->count);
    U8 *sym = dlsym(ffi_handle, n);
    free(n);
    return sym;
}

U8 *ffi_global_symbol(const Str *name) {
    TIL_FFI_CAGE_SYMBOL(name);
    char *n = dup_n((const char *)TIL_OWN_GET(I8, name->c_str), name->count);
    U8 *sym = dlsym(RTLD_DEFAULT, n);
    free(n);
    return sym;
}

Str *ffi_last_error(void) {
    char *msg = dlerror();
    if (!msg) {
        return ext_str_box_bytes((const char *)"", (size_t)(0));
    }
    return ext_str_box_bytes((const char *)msg, (size_t)((USize)strlen(msg)));
}
#endif

// dup_n, not a raw path->c_str cast: a til Str is a {ptr, count, cap}
// with no NUL terminator, so handing c_str straight to unlink() passes
// whatever bytes follow the string in memory as part of the path.
// Compiled code got away with it because emitted literals happen to be
// NUL-terminated; a Str built at runtime (the interpreter's path) did
// not, and the removal silently did nothing -- silently because the
// return code was dropped too. ENOENT stays non-fatal (removing an
// already-missing path is a no-op); any other failure is real and loud.
I32 cfile_remove_checked(const Str *path) {
    char *p = dup_n((const char *)TIL_OWN_GET(I8, path->c_str), path->count);
#ifdef _WIN32
    int rc = _unlink(p);
#else
    int rc = unlink(p);
#endif
    int code = rc != 0 && errno != ENOENT ? errno : 0;
    free(p);
    return code;
}

void cfile_remove(const Str *path) {
    I32 code = cfile_remove_checked(path);
    if (code) {
        fprintf(stderr, "cfile_remove: could not remove '%.*s': %s\n", (int)path->count,
                (const char *)TIL_OWN_GET(I8, path->c_str), strerror(code));
        exit(1);
    }
}

I32 process_id(void) {
#ifdef _WIN32
    return (I32)GetCurrentProcessId();
#else
    return (I32)getpid();
#endif
}

/* #299: true iff this binary was compiled with AddressSanitizer. The
 * interpreter uses it to compile a link_c() FFI library with the SAME
 * sanitizer flags as itself: under bin/til_asan the user .so must share the
 * ASAN allocator, otherwise an interpreter-side malloc/calloc that libffi
 * routes to the (non-ASAN) user .so's libc allocator gets freed by the
 * interpreter's ASAN free() -- a spurious bad-free. */
void *c_str_borrow_bytes(void *s, USize n) {
#ifdef TIL_CPTR32
    char *copy = malloc((size_t)n + 1);
    memcpy(copy, s, (size_t)n);
    copy[n] = '\0';
    return copy;
#else
    (void)n;
    return s;
#endif
}

USize c_str_borrow_cap(USize n) {
#ifdef TIL_CPTR32
    return n;
#else
    (void)n;
    return CAP_VIEW;
#endif
}

void *own_slot_load(const void *slot, USize size) {
    if (size == sizeof(void *)) return *(void *const *)slot;
#ifdef TIL_CPTR32
    if (size == sizeof(U32)) return til_cptr_decode(*(const U32 *)slot);
#endif
    fprintf(stderr, "panic: own_slot_load: a %llu-byte pointer slot\n", (unsigned long long)size);
    exit(1);
}

void own_slot_store(void *slot, const void *p, USize size) {
    if (size == sizeof(void *)) {
        *(const void **)slot = p;
        return;
    }
#ifdef TIL_CPTR32
    if (size == sizeof(U32)) {
        *(U32 *)slot = til_cptr_encode(p);
        return;
    }
#endif
    fprintf(stderr, "panic: own_slot_store: a %llu-byte pointer slot\n", (unsigned long long)size);
    exit(1);
}

Bool til_built_with_asan(void) {
#if defined(__SANITIZE_ADDRESS__)
    return 1;
#elif defined(__has_feature)
# if __has_feature(address_sanitizer)
    return 1;
# else
    return 0;
# endif
#else
    return 0;
#endif
}

// The compiler family this runtime was compiled by: what the interpreter
// asks before it compiles a module to load into itself under ASAN, whose
// runtime is the compiler's own (interpreter.til, ffi_init_user_so).
Bool til_built_with_clang(void) {
#if defined(__clang__)
    return 1;
#else
    return 0;
#endif
}

Str *til_str_left(const Str *s, U64 n) {
    if (!s || n == 0) return ext_str_box_bytes((const char *)"", (size_t)(0));
    USize len = (USize)s->count;
    if (n > len) n = len;
    char *buf = malloc(n + 1);
    memcpy(buf, TIL_OWN_GET(I8, s->c_str), n);
    buf[n] = '\0';
    Str *result = ext_str_box_bytes((const char *)buf, (size_t)(n));
    free(buf);
    return result;
}

// --- `til build --prof`: per-function CPU + allocation profiler ---
//
// Active only in binaries compiled with -finstrument-functions, which
// `til build --prof` adds (mirroring how --asan adds -fsanitize=address).
// gcc then inserts __cyg_profile_func_enter/exit at every function
// boundary; we accumulate per-function call counts and inclusive/self
// time, and dump a top-N table to stderr at exit (atexit). Exported names
// resolve through dladdr (looked up via dlsym(RTLD_DEFAULT), so this file
// does not need _GNU_SOURCE). Generated helpers are translation-unit-local
// static functions, which dladdr cannot see; on Linux the report maps the
// executable's existing ELF .symtab and binds those exact function addresses.
// The result reads back as til-level C names (Map_set, Vec_push, the typer_*
// helpers, ...). Set TIL_PROF_TOP=N to change the row count (0 = all).
//
// With -DTIL_PROF_ALLOC (added by --prof unless --asan, since asan owns
// malloc) the build also wraps malloc/calloc/realloc via -Wl,--wrap; the
// wrappers charge the bytes to whichever instrumented function is on top of
// the call stack, and a second "top by bytes allocated" table is printed.
// That answers "which callsite mallocs the most / which Vec reallocs worst".
//
// Not built on Windows; intended for the single-threaded self-host build,
// so the stats counters are not lock-protected (the call stack is
// per-thread, so multithreaded programs will not crash but their counters
// may race).
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)

typedef struct {
    const char *dli_fname;
    void       *dli_fbase;
    const char *dli_sname;
    void       *dli_saddr;
} TilDlInfo;

typedef int (*TilDladdrFn)(const void *, TilDlInfo *);

// Is p inside a loaded image (an executable's or shared object's mapped
// segments: its code, data, bss), as opposed to heap or stack? dladdr,
// looked up like the profiler's below so this file stays off _GNU_SOURCE,
// answers nonzero for any address a loaded object maps. The interpreter
// asks before freeing a library struct's own Str box whose cap is CAP_LIT:
// the constfolder hoists a literal into a STATIC box (`tail =
// &hoisted__Str_...`), which no one frees, while a heap box holding a
// literal value is freed like any other (test/ffi_pointer_field_width.til
// under make check_usize64, where no layout conversion stands in between).
Bool addr_in_loaded_image(void *p) {
    void *pd = dlsym(RTLD_DEFAULT, "dladdr");
    TilDladdrFn pdladdr = (TilDladdrFn)pd;
    TilDlInfo info;
    return pdladdr != NULL && pdladdr(p, &info) != 0;
}

#ifdef __linux__
#if UINTPTR_MAX == UINT64_MAX
typedef Elf64_Ehdr TilElfEhdr;
typedef Elf64_Shdr TilElfShdr;
typedef Elf64_Sym TilElfSym;
#define TIL_ELF_CLASS ELFCLASS64
#define TIL_ELF_ST_TYPE ELF64_ST_TYPE
#else
typedef Elf32_Ehdr TilElfEhdr;
typedef Elf32_Shdr TilElfShdr;
typedef Elf32_Sym TilElfSym;
#define TIL_ELF_CLASS ELFCLASS32
#define TIL_ELF_ST_TYPE ELF32_ST_TYPE
#endif

typedef struct {
    void *image;
    size_t image_size;
    const TilElfSym *symbols;
    size_t symbol_count;
    const char *strings;
    size_t strings_size;
    uintptr_t load_bias;
} TilProfSymbols;

static int til_prof_elf_range(size_t size, uint64_t off, uint64_t len) __attribute__((no_instrument_function));
static int til_prof_elf_range(size_t size, uint64_t off, uint64_t len) {
    return off <= size && len <= size - (size_t)off;
}

static void til_prof_symbols_close(TilProfSymbols *out) __attribute__((no_instrument_function));
static void til_prof_symbols_close(TilProfSymbols *out) {
    if (out->image) munmap(out->image, out->image_size);
    memset(out, 0, sizeof(*out));
}

static void til_prof_symbols_open(TilProfSymbols *out, void *pd) __attribute__((no_instrument_function));
static void til_prof_symbols_open(TilProfSymbols *out, void *pd) {
    memset(out, 0, sizeof(*out));
    int fd = open("/proc/self/exe", O_RDONLY);
    if (fd < 0) return;

    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size <= 0) {
        close(fd);
        return;
    }
    size_t size = (size_t)st.st_size;
    void *image = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (image == MAP_FAILED) return;

    out->image = image;
    out->image_size = size;
    if (size < sizeof(TilElfEhdr)) goto fail;

    const TilElfEhdr *eh = (const TilElfEhdr *)image;
    if (memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0 ||
        eh->e_ident[EI_CLASS] != TIL_ELF_CLASS ||
        eh->e_shentsize != sizeof(TilElfShdr) || eh->e_shnum == 0 ||
        !til_prof_elf_range(size, eh->e_shoff,
                            (uint64_t)eh->e_shnum * sizeof(TilElfShdr))) {
        goto fail;
    }

    if (eh->e_type == ET_DYN) {
        TilDladdrFn pdladdr = (TilDladdrFn)pd;
        TilDlInfo info;
        if (!pdladdr || !pdladdr((const void *)til_prof_symbols_open, &info)) goto fail;
        out->load_bias = (uintptr_t)info.dli_fbase;
    } else if (eh->e_type != ET_EXEC) {
        goto fail;
    }

    const TilElfShdr *sections = (const TilElfShdr *)((const char *)image + eh->e_shoff);
    for (size_t i = 0; i < eh->e_shnum; i++) {
        const TilElfShdr *symtab = &sections[i];
        if (symtab->sh_type != SHT_SYMTAB || symtab->sh_entsize != sizeof(TilElfSym) ||
            symtab->sh_link >= eh->e_shnum ||
            !til_prof_elf_range(size, symtab->sh_offset, symtab->sh_size)) {
            continue;
        }
        const TilElfShdr *strtab = &sections[symtab->sh_link];
        if (strtab->sh_type != SHT_STRTAB ||
            !til_prof_elf_range(size, strtab->sh_offset, strtab->sh_size)) {
            continue;
        }
        out->symbols = (const TilElfSym *)((const char *)image + symtab->sh_offset);
        out->symbol_count = (size_t)(symtab->sh_size / sizeof(TilElfSym));
        out->strings = (const char *)image + strtab->sh_offset;
        out->strings_size = (size_t)strtab->sh_size;
        return;
    }

fail:
    til_prof_symbols_close(out);
}
#else
typedef struct { int unused; } TilProfSymbols;

static void til_prof_symbols_open(TilProfSymbols *out, void *pd) __attribute__((no_instrument_function));
static void til_prof_symbols_open(TilProfSymbols *out, void *pd) {
    (void)out;
    (void)pd;
}

static void til_prof_symbols_close(TilProfSymbols *out) __attribute__((no_instrument_function));
static void til_prof_symbols_close(TilProfSymbols *out) { (void)out; }
#endif

#define TIL_PROF_SLOTS (1u << 17)   // open-addressed by function pointer
#define TIL_PROF_STACK (1u << 14)   // max instrumented call depth

typedef struct {
    void *fn;                       // NULL = empty slot
    const char *name;               // points into the mapped ELF string table
    unsigned long long calls;
    unsigned long long total_ns;    // inclusive (self + callees)
    unsigned long long self_ns;     // exclusive
    unsigned long long allocs;      // malloc/calloc/realloc calls (TIL_PROF_ALLOC)
    unsigned long long alloc_bytes; // bytes requested through them
} TilProfSlot;

typedef struct {
    unsigned idx;
    unsigned long long start;
    unsigned long long child_ns;
} TilProfFrame;

static TilProfSlot til_prof_slots[TIL_PROF_SLOTS];
static __thread TilProfFrame til_prof_stack[TIL_PROF_STACK];
static __thread unsigned til_prof_depth;
static int til_prof_registered;

static unsigned long long til_prof_now(void) __attribute__((no_instrument_function));
static unsigned long long til_prof_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000000000ULL + (unsigned long long)ts.tv_nsec;
}

static unsigned til_prof_slot(void *fn) __attribute__((no_instrument_function));
static unsigned til_prof_slot(void *fn) {
    unsigned h = (unsigned)(((uintptr_t)fn >> 4) * 2654435761u) & (TIL_PROF_SLOTS - 1u);
    for (unsigned i = 0; i < TIL_PROF_SLOTS; i++) {
        unsigned j = (h + i) & (TIL_PROF_SLOTS - 1u);
        if (til_prof_slots[j].fn == fn) return j;
        if (til_prof_slots[j].fn == NULL) { til_prof_slots[j].fn = fn; return j; }
    }
    return 0;   // table full: should not happen with the headroom above
}

// Lookup without insert, for naming slots that already exist. The ELF
// symbol walk below is the only caller and that walk is linux-only, so the
// definition has to carry the same guard: everywhere else it is a static
// nobody calls, which clang under -Werror rejects outright
// (-Wunused-function) on the mac natives and every mac cross-build.
#ifdef __linux__
static TilProfSlot *til_prof_find_slot(void *fn) __attribute__((no_instrument_function));
static TilProfSlot *til_prof_find_slot(void *fn) {
    unsigned h = (unsigned)(((uintptr_t)fn >> 4) * 2654435761u) & (TIL_PROF_SLOTS - 1u);
    for (unsigned i = 0; i < TIL_PROF_SLOTS; i++) {
        unsigned j = (h + i) & (TIL_PROF_SLOTS - 1u);
        if (til_prof_slots[j].fn == fn) return &til_prof_slots[j];
        if (til_prof_slots[j].fn == NULL) return NULL;
    }
    return NULL;
}
#endif

static void til_prof_bind_symbols(TilProfSymbols *symbols) __attribute__((no_instrument_function));
static void til_prof_bind_symbols(TilProfSymbols *symbols) {
#ifdef __linux__
    for (size_t i = 0; i < symbols->symbol_count; i++) {
        const TilElfSym *sym = &symbols->symbols[i];
        if (TIL_ELF_ST_TYPE(sym->st_info) != STT_FUNC || sym->st_value == 0 ||
            sym->st_name >= symbols->strings_size) {
            continue;
        }
        const char *name = symbols->strings + sym->st_name;
        if (!name[0] || !memchr(name, '\0', symbols->strings_size - sym->st_name)) continue;
        void *fn = (void *)(symbols->load_bias + (uintptr_t)sym->st_value);
        TilProfSlot *slot = til_prof_find_slot(fn);
        if (slot && !slot->name) slot->name = name;
    }
#else
    (void)symbols;
#endif
}

static int til_prof_cmp_self(const void *a, const void *b) __attribute__((no_instrument_function));
static int til_prof_cmp_self(const void *a, const void *b) {
    const TilProfSlot *x = *(const TilProfSlot *const *)a;
    const TilProfSlot *y = *(const TilProfSlot *const *)b;
    if (y->self_ns > x->self_ns) return 1;
    if (y->self_ns < x->self_ns) return -1;
    return 0;
}

static int til_prof_cmp_bytes(const void *a, const void *b) __attribute__((no_instrument_function));
static int til_prof_cmp_bytes(const void *a, const void *b) {
    const TilProfSlot *x = *(const TilProfSlot *const *)a;
    const TilProfSlot *y = *(const TilProfSlot *const *)b;
    if (y->alloc_bytes > x->alloc_bytes) return 1;
    if (y->alloc_bytes < x->alloc_bytes) return -1;
    return 0;
}

static const char *til_prof_name(const TilProfSlot *s, void *pd) __attribute__((no_instrument_function));
static const char *til_prof_name(const TilProfSlot *s, void *pd) {
    TilDladdrFn pdladdr = (TilDladdrFn)pd;
    TilDlInfo info;
    if (pdladdr && pdladdr(s->fn, &info) && info.dli_sname) return info.dli_sname;
    if (s->name) return s->name;
    return "(unknown)";
}

static void til_prof_report(void) __attribute__((no_instrument_function));
static void til_prof_report(void) {
    static const TilProfSlot *order[TIL_PROF_SLOTS];
    unsigned n = 0;
    unsigned long long total_allocs = 0;
    for (unsigned i = 0; i < TIL_PROF_SLOTS; i++) {
        if (til_prof_slots[i].fn && til_prof_slots[i].calls) {
            order[n++] = &til_prof_slots[i];
            total_allocs += til_prof_slots[i].allocs;
        }
    }

    unsigned want = 20;
    const char *env = getenv("TIL_PROF_TOP");
    if (env) want = (unsigned)strtoul(env, NULL, 10);
    if (want == 0 || want > n) want = n;

    void *pd = dlsym(RTLD_DEFAULT, "dladdr");
    TilProfSymbols symbols;
    til_prof_symbols_open(&symbols, pd);
    til_prof_bind_symbols(&symbols);

    qsort(order, n, sizeof(order[0]), til_prof_cmp_self);
    fprintf(stderr, "\n=== til --prof: %u functions instrumented, top %u by self time ===\n", n, want);
    fprintf(stderr, "%-48s %14s %12s %12s\n", "function", "calls", "self_ms", "total_ms");
    for (unsigned i = 0; i < want; i++) {
        const TilProfSlot *s = order[i];
        fprintf(stderr, "%-48s %14llu %12.3f %12.3f\n",
                til_prof_name(s, pd), s->calls, (double)s->self_ns / 1e6, (double)s->total_ns / 1e6);
    }

    if (total_allocs > 0) {
        qsort(order, n, sizeof(order[0]), til_prof_cmp_bytes);
        fprintf(stderr, "\n=== til --prof: top %u by bytes allocated ===\n", want);
        fprintf(stderr, "%-48s %14s %14s %14s\n", "function", "allocs", "alloc_kb", "calls");
        for (unsigned i = 0; i < want; i++) {
            const TilProfSlot *s = order[i];
            fprintf(stderr, "%-48s %14llu %14.1f %14llu\n",
                    til_prof_name(s, pd), s->allocs, (double)s->alloc_bytes / 1024.0, s->calls);
        }
    }
    til_prof_symbols_close(&symbols);
}

void __cyg_profile_func_enter(void *this_fn, void *call_site) __attribute__((no_instrument_function));
void __cyg_profile_func_enter(void *this_fn, void *call_site) {
    (void)call_site;
    if (!til_prof_registered) { til_prof_registered = 1; atexit(til_prof_report); }
    if (til_prof_depth >= TIL_PROF_STACK) return;
    unsigned idx = til_prof_slot(this_fn);
    til_prof_slots[idx].calls++;
    TilProfFrame *f = &til_prof_stack[til_prof_depth++];
    f->idx = idx;
    f->start = til_prof_now();
    f->child_ns = 0;
}

void __cyg_profile_func_exit(void *this_fn, void *call_site) __attribute__((no_instrument_function));
void __cyg_profile_func_exit(void *this_fn, void *call_site) {
    (void)this_fn;
    (void)call_site;
    if (til_prof_depth == 0) return;
    TilProfFrame *f = &til_prof_stack[--til_prof_depth];
    unsigned long long incl = til_prof_now() - f->start;
    til_prof_slots[f->idx].total_ns += incl;
    til_prof_slots[f->idx].self_ns  += incl - f->child_ns;
    if (til_prof_depth > 0) til_prof_stack[til_prof_depth - 1].child_ns += incl;
}

#ifdef TIL_PROF_ALLOC
// --prof (unless --asan) links -Wl,--wrap=malloc/calloc/realloc, so these
// wrappers see every heap allocation. They charge the bytes to whichever
// instrumented function is on top of the call stack (allocations before the
// first instrumented call, e.g. C runtime startup, are not attributed). free
// is left unwrapped: __real_malloc'd pointers are released by the real free.
static void til_prof_charge(unsigned long long bytes) __attribute__((no_instrument_function));
static void til_prof_charge(unsigned long long bytes) {
    if (til_prof_depth == 0) return;
    unsigned idx = til_prof_stack[til_prof_depth - 1].idx;
    til_prof_slots[idx].allocs++;
    til_prof_slots[idx].alloc_bytes += bytes;
}

// The wrap hooks exist for the native layout only: a cage program (#313)
// charges from the cage's entry points and is linked without --wrap, so
// __real_* would be undefined there.
#ifndef TIL_CPTR32
extern void *__real_malloc(size_t size);
extern void *__real_calloc(size_t nmemb, size_t size);
extern void *__real_realloc(void *ptr, size_t size);

void *__wrap_malloc(size_t size) __attribute__((no_instrument_function));
void *__wrap_malloc(size_t size) {
    til_prof_charge((unsigned long long)size);
    return __real_malloc(size);
}

void *__wrap_calloc(size_t nmemb, size_t size) __attribute__((no_instrument_function));
void *__wrap_calloc(size_t nmemb, size_t size) {
    til_prof_charge((unsigned long long)nmemb * (unsigned long long)size);
    return __real_calloc(nmemb, size);
}

void *__wrap_realloc(void *ptr, size_t size) __attribute__((no_instrument_function));
void *__wrap_realloc(void *ptr, size_t size) {
    til_prof_charge((unsigned long long)size);
    return __real_realloc(ptr, size);
}
#endif // !TIL_CPTR32
#endif // TIL_PROF_ALLOC

#else
// The Windows and wasm halves of addr_in_loaded_image above.
Bool addr_in_loaded_image(void *p) {
#ifdef _WIN32
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(p, &info, sizeof(info)) == 0) return false;
    return info.Type == MEM_IMAGE;
#else
    (void)p;
    return false;
#endif
}
#endif // !_WIN32 && !__EMSCRIPTEN__

// Leak measurement. Runs as a destructor -- after main() returns, i.e. after
// the program has finished tearing its data structures down -- and prints the
// sanitizer's live-allocated byte count. That is the true never-freed total.
// Unlike LeakSanitizer's "N byte(s) leaked", it is independent of ASAN config
// and immune to inter-leak false-reachability (leaked blocks pointing at each
// other), which makes the LSAN number under-report by orders of magnitude and
// swing several-fold with trivial option changes. Gated on TIL_LEAK_PROBE so
// normal runs are unaffected; examples/merge_commit.til sets it to record the
// ASAN baseline. The weak decl lets non-sanitizer builds link (symbol is NULL
// there, and the address check skips the call).
// glibc-only block: the undefined-weak + address-check idiom is an ELF
// linker feature -- Mach-O rejects the undefined symbols outright (issue
// #25), and the probe measures glibc internals anyway, so gate the whole
// probe on __GLIBC__ rather than declaring it weak everywhere.
#if defined(__GLIBC__)
__attribute__((weak)) unsigned long __sanitizer_get_current_allocated_bytes(void);
// glibc's "release every internal allocation" entry point (what mtrace and
// valgrind drive). Weak so non-glibc builds link with it NULL.
__attribute__((weak)) void __libc_freeres(void);
static void til_leak_probe(void) __attribute__((destructor));
static void til_leak_probe(void) {
    if (!getenv("TIL_LEAK_PROBE")) return;
    // Flush and release libc's own stdio write buffer before measuring: the
    // stdout st_blksize buffer (~4096B) is libc-owned and reclaimed at exit,
    // and is only live here because this destructor runs before libc's stdio
    // teardown -- it is not a til leak. (translate prints its success line to
    // stdout via println, so only the translate channel showed this 4096-byte
    // floor; interpret writes to stderr.)
    fflush(NULL);
    fclose(stdout);
    // Same reasoning, one layer deeper: glibc keeps process-lifetime internal
    // allocations live until ITS exit teardown, which runs AFTER this
    // destructor. The dominant one is the dynamic loader's _dl_find_object
    // mapping segment (~2.3KB), allocated by dlopen the first time any FFI .so
    // is loaded and kept for the whole process by glibc's lock-free design --
    // so dlclose (ffi_cleanup already does it) does not reclaim it, and it is
    // reachable via ld.so globals (LSAN never flags it) yet inflates the raw
    // allocated-bytes count below. __libc_freeres releases it (and the rest of
    // glibc's internal state) so TIL_TRUE_LEAK reflects only til-owned memory.
    // It frees ONLY glibc-internal allocations, never til's, so real til leaks
    // still count. stderr is unbuffered, so the print below survives it.
    if (&__libc_freeres) __libc_freeres();
    if (&__sanitizer_get_current_allocated_bytes) {
        unsigned long live = __sanitizer_get_current_allocated_bytes();
#ifdef TIL_CPTR32
        // #313: the sanitizer counts libc's chunks; til's own live bytes are
        // the cage's (block sizes, see til_cage_leak_report).
        if (til_cage != NULL) live += (unsigned long)til_cage_leaked_bytes();
#endif
        fprintf(stderr, "TIL_TRUE_LEAK=%lu\n", live);
    }
}

// A program's real output can still be sitting in libc's stdout buffer when
// main returns: the flush happens inside exit, after every til-level write
// has already reported success. If it fails -- a full disk or a quota on a
// redirected stdout -- those bytes are gone and the process would still
// exit 0, handing the caller a truncated file it believes is complete.
// Every write beneath a til-visible call is checked now (cfile_write_str,
// cfile_close, copy_file); this is the last unchecked one, and it belongs
// to libc rather than to any til call.
//
// Defined AFTER til_leak_probe deliberately: same-priority destructors run
// in reverse order of definition, so this one runs FIRST, while stdout is
// still open. The probe closes it, and fflush on a closed stream would be
// undefined.
static void til_flush_stdout(void) __attribute__((destructor));
static void til_flush_stdout(void) {
    if (fflush(stdout) == 0) return;
    fprintf(stderr, "til: could not write stdout: %s\n", strerror(errno));
    // A destructor runs after the exit status is decided, so replacing it is
    // the only way to report. _Exit (C99, unlike _exit) skips the remaining
    // destructors, which is right here: they only measure and diagnose.
    _Exit(1);
}
#endif  // __GLIBC__
