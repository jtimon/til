# til Makefile -- the bootstrap seam, and nothing else.
#
# make          Build bin/til (self-hosted compiler) + regenerate boot/
# make test     Build + run all tests
# make help     List every goal there is
#
# Build POLICY does not live here. It is make.til, compiled to bin/make
# (issue #345): which artifact depends on what, which command produces
# it, and what differs per host are ordinary til code, not a second
# language embedded in this file. What is left is the chicken-and-egg
# part a til program cannot do for itself -- produce the compiler that
# compiles it -- plus handing the requested goals over:
#
#   1. build the vendored libffi that the checked-in compiler C links
#   2. copy HEAD's boot/ and C runtime (src/self/codegen/) out of git,
#      compile bin/til_boot
#   3. compile make.til into bin/make with it
#   4. run bin/make ONCE with every requested goal
#
# `make <goals>` and `bin/make <goals>` are therefore the same build.
# bin/make is the direct interface (and takes real options, e.g. -j4);
# make stays the compatibility and clean-checkout interface.
#
# bin/til_boot  Built from the last commit via git (boot/ + the C runtime from
#               HEAD). Completely isolated from uncommitted changes.
#               Always safe. Rebuilt on every invocation, because its
#               real input is a commit, not a file make can stat.
# bin/til       Built by til_boot from ALL current sources (.til +
#               src/self/codegen/). Most .til and C changes take effect
#               immediately. Emit-side changes (e.g. new auto-gen
#               methods) need a preparation commit -- see doc/self.org.
# boot/         Generated C checked into the repo. Regenerated every
#               build so the next commit's til_boot has current code.
#
# Recovery: git checkout HEAD boot/ && make test

UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)

LIBFFI_DIR := vendor/libffi
# The host's --target name (linux-x64, macos-arm64, ...), the spelling
# make.til's Host.target_name gives the same machine. The native libffi
# is configured out of tree into vendor/libffi/build-<host target>
# (issue #422), the directory every target's libffi build uses, so
# src/self/interpreter.til's per-target link() lines name the host's
# archive like any other target's.
ifeq ($(UNAME_S),Linux)
HOST_OS := linux
else ifeq ($(UNAME_S),Darwin)
HOST_OS := macos
else ifneq ($(filter MINGW% MSYS% UCRT%,$(UNAME_S)),)
# Windows, from an MSYS2 shell (issue #483): its make, sh and coreutils
# run this file. til is built by the pinned llvm-mingw, as the windows
# targets are on every host: `make llvm_mingw` downloads it into
# vendor/llvm-mingw, whose bin then goes first on PATH, where its gcc is
# clang. Getting it needs bin/make, so that one goal runs with any gcc
# for the universal C runtime (MSYS2 UCRT64's); its bootstrap outputs
# are then removed (README.org, "Windows host").
HOST_OS := windows
ifeq ($(MAKECMDGOALS),llvm_mingw)
ifeq ($(shell echo 'int x;' | gcc -dM -E -x c -include stdio.h - 2>/dev/null | grep -cw _UCRT),0)
$(error the gcc on PATH does not target the universal C runtime: run make llvm_mingw from an MSYS2 UCRT64 shell (pacman -S mingw-w64-ucrt-x86_64-gcc))
endif
else ifneq ($(shell command -v gcc),$(CURDIR)/vendor/llvm-mingw/bin/gcc)
$(error the gcc on PATH is not the pinned llvm-mingw's: run make llvm_mingw, then put $(CURDIR)/vendor/llvm-mingw/bin first on PATH)
endif
else
$(error unsupported build host '$(UNAME_S)': til builds on Linux, macOS and Windows (an MSYS2 UCRT64 shell))
endif
ifneq ($(filter x86_64 amd64,$(UNAME_M)),)
HOST_ARCH := x64
else ifneq ($(filter aarch64 arm64,$(UNAME_M)),)
HOST_ARCH := arm64
else ifeq ($(UNAME_M),riscv64)
HOST_ARCH := riscv64
else ifneq ($(filter i386 i686,$(UNAME_M)),)
HOST_ARCH := x86
else ifneq ($(filter armv6l armv7l,$(UNAME_M)),)
HOST_ARCH := arm32
else ifeq ($(UNAME_M),riscv32)
HOST_ARCH := riscv32
else
$(error unsupported build host architecture '$(UNAME_M)')
endif
HOST_TARGET := $(HOST_OS)-$(HOST_ARCH)
LIBFFI_HOST_DIR := $(LIBFFI_DIR)/build-$(HOST_TARGET)
# The archive by path, never -L/-lffi: the build also leaves a loadable
# twin (libffi.so, no soname) beside it, which -lffi would prefer. A
# bin/til_boot linked that way loads whatever "libffi.so" the SYSTEM
# has at run time instead of the vendored release, so it cannot fold
# ext_funcs the system copy lacks (ffi_get_closure_size) and its boot/
# output stops matching bin/til's.
LIBFFI_FLAGS = $(LIBFFI_HOST_DIR)/.libs/libffi.a

CORE := $(wildcard src/core/*.til)
STD := $(wildcard src/std/*.til)
EXT_C := $(wildcard src/self/codegen/*.c) $(wildcard src/self/codegen/*.h)

# What bin/til_boot links, and all it links. The checked-in compiler C
# calls libffi directly (the interpreter's ext_func dispatch), and
# nothing else vendored: no raylib, tinyfd or nng function appears in
# boot/til.c or the C runtime, so their archives contribute nothing to this
# link and their system dependencies (-lrt, -latomic, the macOS desktop
# frameworks) are not needed either. Verified by linking without them.
# make.til builds those libraries, because bin/til (which links nng)
# and the programs it builds are its business, not the bootstrap's.
BOOT_LD_FLAGS := -rdynamic -ldl -lm -lpthread
BOOT_CC := cc
# What an executable is called here; make.til names its own with the
# same suffix (EXE there).
EXE :=
ifeq ($(HOST_OS),windows)
# What every til program links on Windows (targets.til
# target_system_libs, and the export of its symbols the interpreter's
# DLL twins import from the running til.exe); MinGW has no libdl, and
# its libm and pthreads come with the C runtime. The 8MB stack is the
# one every til program gets on Windows (targets.til
# target_link_extra_args), a Linux main thread's.
BOOT_LD_FLAGS := -Wl,--export-all-symbols -Wl,--stack,8388608 -lpsapi
BOOT_CC := gcc
EXE := .exe
endif

# --- Goal delegation ---
#
# At parse time make already knows what was asked for, so there is no
# need for a catch-all pattern rule (which would need source-file guards
# and would swallow typos): the requested goals become phony frontends
# for one delegation target, which runs bin/make once with the whole
# list. Arbitrary path goals -- `make vendor/raylib/build-linux-x86/libraylib.a`
# -- and multi-goal invocations both keep working, and no registry of
# til targets is duplicated here.
BOOTSTRAP_GOALS := bin/make bin/til_boot $(LIBFFI_HOST_DIR)/.built
DELEGATED := $(filter-out $(BOOTSTRAP_GOALS),$(MAKECMDGOALS))
ifeq ($(MAKECMDGOALS),)
DELEGATED := all
endif

# Command-line variables reach the build program unchanged. J and
# NO_JVM are passed as the options bin/make spells them; the rest
# (RISCV32_CC, LINUX_X64_CC, EMCC, EMAR, EMRANLIB) bin/make reads from
# the environment, where make already puts every command-line variable
# (bin/make also takes --riscv32-cc=<path> and --linux-x64-cc=<path>
# directly).

# A sudo invocation must bootstrap as the caller too: otherwise it leaves
# root-owned bin/, gen/ and tmp/boot files before make.til can take over.
BOOTSTRAP_AS_USER :=
ifneq ($(filter-out 0,$(SUDO_UID)),)
ifeq ($(shell id -u),0)
BOOTSTRAP_AS_USER := sudo -u "\#$(SUDO_UID)" -g "\#$(SUDO_GID)" --
endif
endif

ifneq ($(DELEGATED),)
.PHONY: .til-delegate $(DELEGATED)
# A real (silent) no-op recipe, not an empty one: without it make
# reports "Nothing to be done for 'bin/tests'" for every goal after the
# first, all of which the single delegation has already built.
$(DELEGATED): .til-delegate
	@:

ifneq ($(BOOTSTRAP_AS_USER),)
.til-delegate:
	$(BOOTSTRAP_AS_USER) $(MAKE) bin/make
	bin/make $(if $(J),-j$(J)) $(if $(NO_JVM),--no-jvm) $(DELEGATED)
else
.til-delegate: bin/make
	bin/make $(if $(J),-j$(J)) $(if $(NO_JVM),--no-jvm) $(DELEGATED)
endif
endif

# --- Bootstrap ---

# REM vendored libffi is release v3.7.1, vendored from the upstream git
# tag (the release-tarball hosts are unreachable from bot sessions) with
# `configure` and friends generated by autogen.sh (autoconf 2.71,
# automake 1.16, libtool 2.4.7 + libltdl-dev for ltdl.m4) -- issue #304.
# The 3.4.6-era local sysv.S cfi backport is upstream since 3.4.7;
# nothing local is patched into this tree anymore.
#
# This is the one vendored library the bootstrap needs, so it is the one
# that stays here: the host's own build. The other targets' libffi builds
# are make.til's (its LibffiCross table). --with-pic because make.til
# relinks this archive into the interpreter's loadable twin, as for every
# archive a program links (issue #422). --without-gcc-arch: otherwise
# configure adds a -march for the CPU it runs on (cpuid on x86; -march=core2
# on one host, whatever the CI runner has on another), so the archive, and
# til linked with it, would depend on the build machine and could need
# instructions other machines lack. A cross configure never adds one, and
# every host has to build the same bytes for a target (#472).
#
# On a mac host the archive must be built for the deployment target til
# links its programs at (targets.til: macos11 on arm64, macos10.12 on
# x64). configure's default is the SDK's own version, and every link of
# a program that embeds the interpreter then warns per object -- "was
# built for newer 'macOS' version (26.0) than being linked (11.0)" --
# which lands in the output a golden test compares (interp_session).
ifeq ($(UNAME_S),Darwin)
ifeq ($(UNAME_M),arm64)
LIBFFI_ENV := MACOSX_DEPLOYMENT_TARGET=11.0
else
LIBFFI_ENV := MACOSX_DEPLOYMENT_TARGET=10.12
endif
endif
# llvm-mingw's clang writes the compile time into every object unless
# told not to (make.til WINDOWS_CFLAGS, #472). Not for the bootstrap
# `make llvm_mingw`, whose gcc has no such flag and whose libffi is
# removed afterwards (README.org, "Windows host").
ifeq ($(HOST_OS),windows)
ifneq ($(MAKECMDGOALS),llvm_mingw)
LIBFFI_ENV := CC="gcc -mno-incremental-linker-compatible"
endif
endif
$(LIBFFI_HOST_DIR)/.built: $(LIBFFI_DIR)/src/prep_cif.c $(LIBFFI_DIR)/include/ffi.h.in $(LIBFFI_DIR)/libffi.map.in
	mkdir -p $(LIBFFI_HOST_DIR)
	cd $(LIBFFI_HOST_DIR) && $(LIBFFI_ENV) ../configure --disable-shared --enable-static --with-pic --without-gcc-arch --disable-docs --quiet
	$(LIBFFI_ENV) $(MAKE) -C $(LIBFFI_HOST_DIR)
	touch $@

# The recovery compiler: HEAD's committed boot/ and C runtime, extracted
# with git so no uncommitted edit can reach it, compiled here. .PHONY
# because its input is a commit and make cannot stat one -- a new HEAD
# has to reconstruct it, which worktree mtimes would not notice.
.PHONY: bin/til_boot
bin/til_boot: $(LIBFFI_HOST_DIR)/.built
	mkdir -p bin tmp/boot/boot
	rm -rf tmp/boot/src
	mkdir -p tmp/boot/src/self/codegen
	for f in $$(git ls-tree --name-only HEAD boot/ 2>/dev/null); do \
		git show "HEAD:$$f" > "tmp/boot/$$f" 2>/dev/null || true; \
	done
	for f in $$(git ls-tree --name-only HEAD src/self/codegen/ | grep '\.[ch]$$'); do \
		git show "HEAD:$$f" > "tmp/boot/$$f" || exit 1; \
	done
	$(BOOT_CC) -Wall -Wextra -Werror -fsigned-char -g -Itmp/boot/src/self/codegen -Itmp/boot/boot tmp/boot/src/self/codegen/*.c tmp/boot/boot/til.c $(BOOT_LD_FLAGS) $(LIBFFI_FLAGS) -o bin/til_boot$(EXE)

# The build program itself: a generated artifact under the already
# ignored bin/ tree, never committed and never installed. bin/til_boot
# is an ORDER-ONLY prerequisite: bin/make must be built with it, but the
# bootstrap compiler is relinked on every invocation, so keying on its
# mtime would recompile the build program every time for nothing.
# Prerequisites otherwise mirror make.til's own self_sources(), so both
# entry points agree on when bin/make is stale.
bin/make: make.til $(wildcard src/self/*.til) $(wildcard src/self/codegen/*.til) $(wildcard examples/lib/*.til) $(wildcard vendor/bindings/*.til) $(CORE) $(STD) $(EXT_C) | bin/til_boot
	bin/til_boot build -o bin/make$(EXE) make.til
