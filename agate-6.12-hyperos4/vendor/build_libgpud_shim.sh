#!/usr/bin/env bash
set -euo pipefail
# Point CLANG at your Android clang toolchain (tested with clang-r547379).
CLANG="${CLANG:-clang}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

cat > "$TMP/s_libc.c" <<'C'
int pthread_mutex_lock(void *p){(void)p;return 0;}
int pthread_mutex_unlock(void *p){(void)p;return 0;}
void *memcpy(void *d,const void *s,unsigned long n){(void)d;(void)s;(void)n;return d;}
C
cat > "$TMP/s_libdl.c" <<'C'
void *dlopen(const char *f,int fl){(void)f;(void)fl;return 0;}
void *dlsym(void *h,const char *s){(void)h;(void)s;return 0;}
char *dlerror(void){return 0;}
C
cat > "$TMP/s_liblog.c" <<'C'
int __android_log_print(int p,const char *t,const char *f,...){(void)p;(void)t;(void)f;return 0;}
C
cat > "$TMP/s_libnw.c" <<'C'
void AHardwareBuffer_describe(const void *b,void *d){(void)b;(void)d;}
int AHardwareBuffer_lockPlanes(void *b,unsigned long u,int f,const void *r,void *p){(void)b;(void)u;(void)f;(void)r;(void)p;return 0;}
int AHardwareBuffer_unlock(void *b,int *f){(void)b;(void)f;return 0;}
C

"$CLANG" --target=aarch64-linux-android31 -shared -fPIC -nostdlib -Wl,-soname,libc.so -o "$TMP/libc.so" "$TMP/s_libc.c"
"$CLANG" --target=aarch64-linux-android31 -shared -fPIC -nostdlib -Wl,-soname,libdl.so -o "$TMP/libdl.so" "$TMP/s_libdl.c"
"$CLANG" --target=aarch64-linux-android31 -shared -fPIC -nostdlib -Wl,-soname,liblog.so -o "$TMP/liblog.so" "$TMP/s_liblog.c"
"$CLANG" --target=aarch64-linux-android31 -shared -fPIC -nostdlib -Wl,-soname,libnativewindow.so -o "$TMP/libnativewindow.so" "$TMP/s_libnw.c"

"$CLANG" --target=aarch64-linux-android31 -shared -fPIC -O2 -nostdlib \
    -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables \
    -Wl,-soname,libgpud_shim.so -Wl,--hash-style=sysv -Wl,-z,noexecstack \
    -L"$TMP" -lnativewindow -llog -ldl -lc \
    -o "${1:-libgpud_shim.so}" "$(dirname "$0")/libgpud_shim.c"
