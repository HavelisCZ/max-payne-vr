// The shared runtime state and helpers declared in runtime.h. Moved out of game.cpp, platform.cpp and controls.cpp unchanged
// (the game library's name is a variable now).

#include "runtime.h"

#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/system_properties.h>
#include <time.h>
#include <unistd.h>

#include "hook.h"

const char* g_libName = "";
android_app* g_app;
void* g_lib;
char g_root[512];
bool g_exit;
bool g_dev;
bool g_xr;
uint64_t g_frame;
GLuint g_boundFbo_fwd;

// Offscreen render target the game draws into instead of the (nonexistent) window surface.
int g_w = 1920, g_h = 1080;
GLuint g_fbo;

void* sym(const char* name) {
    void* p = dlsym(g_lib, name);
    if (!p) LOG("MISSING SYMBOL %s", name);
    return p;
}

// A patch is 16 bytes; refuse functions shorter than that so the next function in memory is never overwritten.
bool hookable(const char* name) {
    unsigned long sz = hook_symbol_size(g_libName, name);
    if (sz != 0 && sz < 16) { LOG("hook: REFUSED %s (only %lu bytes)", name, sz); return false; }
    return true;
}

void hook(const char* name, void* repl) {
    void* p = dlsym(g_lib, name);
    if (!p) { LOG("hook: missing %s", name); return; }
    if (!hookable(name)) return;
    if (!hook_inline(p, repl)) LOG("hook: failed %s", name);
}



double now_s() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

// Writes through a temporary file and renames it over the target, so a crash or power-off in the middle leaves the old file, not half of a new one.
bool write_file_atomic(const char* path, const void* data, size_t size) {
    char tmp[640];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE* f = fopen(tmp, "wb");
    if (!f) return false;
    bool ok = size == 0 || fwrite(data, size, 1, f) == 1;
    ok = fflush(f) == 0 && ok;
    if (ok) fsync(fileno(f));
    ok = fclose(f) == 0 && ok;
#ifdef _WIN32
    if (ok) remove(path);   /* 7. 11. 2026: Windows rename does not replace an existing file (PC: "settings: cannot write") */
#endif
    if (ok) ok = rename(tmp, path) == 0;
    if (!ok) remove(tmp);
    return ok;
}

// ---- logging ------------------------------------------------------------------------------------

// Route the game's stdout/stderr (including libstdc++'s "terminate called after throwing ...") to logcat.
static void* stdio_pump(void* arg) {
    int fd = (int)(intptr_t)arg;
    char buf[2048];
    size_t n = 0;
    for (;;) {
        ssize_t r = read(fd, buf + n, sizeof buf - n - 1);
        if (r <= 0) break;
        n += (size_t)r;
        char* nl;
        buf[n] = 0;
        char* start = buf;
        while ((nl = strchr(start, '\n'))) {
            *nl = 0;
            __android_log_write(ANDROID_LOG_WARN, WARVR_LOG_TAG "-game", start);
            start = nl + 1;
        }
        n = strlen(start);
        memmove(buf, start, n);
        if (n >= sizeof buf - 1) { buf[n] = 0; __android_log_write(ANDROID_LOG_WARN, WARVR_LOG_TAG "-game", buf); n = 0; }
    }
    return nullptr;
}

void redirect_stdio() {
    int p[2];
    if (pipe(p) != 0) return;
    setvbuf(stdout, nullptr, _IOLBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    dup2(p[1], 1);
    dup2(p[1], 2);
    pthread_t t;
    pthread_create(&t, nullptr, stdio_pump, (void*)(intptr_t)p[0]);
    pthread_detach(t);
}


// Synthetic controller for scripted testing: `adb shell setprop debug.mpvr.pad <buttons hex>,<lx>,<ly>,<rx>,<ry>,<l2>,<r2>`
// (empty value = off). Lets the game be driven without wearing the headset (headless mode).
InjectedPad g_inject;
void poll_inject() {
    if (!g_dev) { g_inject.active = false; return; }
    char p[PROP_VALUE_MAX] = {0};
    __system_property_get(WARVR_PROP("pad"), p);
    if (!p[0]) { g_inject.active = false; return; }
    unsigned b = 0;
    float a[6] = {0};
    sscanf(p, "%x,%f,%f,%f,%f,%f,%f", &b, &a[0], &a[1], &a[2], &a[3], &a[4], &a[5]);
    g_inject.active = true;
    g_inject.buttons = b;
    for (int i = 0; i < 6; i++) g_inject.axes[i] = a[i];
}

