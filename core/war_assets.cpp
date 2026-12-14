#include "war_assets.h"

#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

#include <string.h>

#include "hook.h"
#include "runtime.h"

// An open "asset": the file's descriptor, its size and the current position.
struct FakeAsset { int fd; off_t size; off_t pos; };

static int g_dummyManager;
static void* hk_manager_from_java(void*, void*) { return &g_dummyManager; }   // any non-null pointer: the other calls ignore it

extern bool mpvr_language_asset_path(const char*, char*, size_t) __attribute__((weak));

static void* hk_open(void*, const char* name, int) {
    static int logged;
    char path[640];
    snprintf(path, sizeof path, "%s/%s", g_root, name ? name : "");
    if (mpvr_language_asset_path) mpvr_language_asset_path(name, path, sizeof path);
    struct stat st;
    // an empty name, a missing file or a directory is "not found" (the game probes for assets that are not there)
    int fd = (name && name[0] && !strstr(name, "..") && stat(path, &st) == 0 && S_ISREG(st.st_mode)) ? open(path, O_RDONLY) : -1;   // no ".." out of the data folder
    if (fd < 0) {
        if (logged++ < 30) LOG("AAssetManager_open('%s') -> not found", name ? name : "(null)");
        return nullptr;
    }
    auto* a = new FakeAsset{fd, lseek(fd, 0, SEEK_END), 0};
    lseek(fd, 0, SEEK_SET);
    if (logged++ < 30) LOG("AAssetManager_open('%s') -> %lld bytes", name, (long long)a->size);
    return a;
}
static int hk_read(void* p, void* buf, size_t n) {
    auto* a = (FakeAsset*)p;
    ssize_t r = read(a->fd, buf, n);
    if (r > 0) a->pos += r;
    return (int)r;
}
static off_t hk_seek(void* p, off_t off, int whence) {
    auto* a = (FakeAsset*)p;
    off_t r = lseek(a->fd, off, whence);
    if (r >= 0) a->pos = r;
    return r;
}
static off_t hk_length(void* p) { return ((FakeAsset*)p)->size; }
static off_t hk_remaining(void* p) { auto* a = (FakeAsset*)p; return a->size - a->pos; }
static void hk_close(void* p) { auto* a = (FakeAsset*)p; close(a->fd); delete a; }

void war_assets_install() {
    got_patch(g_libName, "AAssetManager_fromJava", (void*)hk_manager_from_java);
    got_patch(g_libName, "AAssetManager_open", (void*)hk_open);
    got_patch(g_libName, "AAsset_read", (void*)hk_read);
    got_patch(g_libName, "AAsset_seek", (void*)hk_seek);
    got_patch(g_libName, "AAsset_getLength", (void*)hk_length);
    got_patch(g_libName, "AAsset_getRemainingLength", (void*)hk_remaining);
    got_patch(g_libName, "AAsset_close", (void*)hk_close);
    // the 64-bit named variants (a library may import these instead; off64_t is off_t on this ABI)
    got_patch(g_libName, "AAsset_seek64", (void*)hk_seek);
    got_patch(g_libName, "AAsset_getLength64", (void*)hk_length);
    got_patch(g_libName, "AAsset_getRemainingLength64", (void*)hk_remaining);
}
