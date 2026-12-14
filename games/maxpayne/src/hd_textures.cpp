#include "hd_textures.h"
#include "comic_textures.h"
#include "hd_texture_policy.h"
#include "runtime.h"
#include "hook.h"
#include "sha256.h"
#include <android/asset_manager.h>
#include <dlfcn.h>
#include <cstring>
#include <sys/stat.h>
#include <string>
#include <vector>

#include <unistd.h>
// DEV795: 4K TEXTURES: the engine opens a loose file first, then its archives: off = the original from the archive
float g_tex4k;
static int (*orig_os_open)(int, void**, const char*, int);
static bool s_mp25Off1496;   /* MPVR_LAUNCHER_MOD_ONOFF_DEV1496: the launcher switched the Remaster off */
static void (*search_file)(void*, const char*);
static int hk_os_open(int area, void** out, const char* name, int mode) {
    if (mode == 0 && name && search_file) {
        char low[512]; size_t n = 0; for (; name[n] && n + 1 < sizeof low; n++) { const char c = name[n] == '\\' ? '/' : name[n]; low[n] = c >= 'A' && c <= 'Z' ? c + 32 : c; } low[n] = 0;
        const char* d = strstr(low, "data/database/");
        if (d) { const char* rel = d + 14; const char* dot = strrchr(rel, '.');
            const bool wav = dot && !strcmp(dot, ".wav") && !strncmp(rel, "sounds/weapons/", 15);
            const bool tex = dot && (!strcmp(dot, ".jpg") || !strcmp(dot, ".tga") || !strcmp(dot, ".pcx") || !strcmp(dot, ".ldb") || !strcmp(dot, ".ai"));
            const bool proj884 = tex && !strncmp(rel, "projectiles/", 12);   /* DEV884: the projectiles always from the archive */
            if (proj884 && g_tex4k > 0.5f) { static int t884; if (t884 < 20) { t884++; LOG("MPVR_4K_DEV884: %s from the archive (projectiles without 4K)", rel); } }
            if (wav || (tex && (g_tex4k <= 0.5f || s_mp25Off1496 || proj884))) { void* find[16] = {}; search_file(find, name); if (find[0]) { static int told; if (told < 40) { told++; LOG("MPVR_4K_DEV795: %s from the archive", rel); } return 1; } }
            else if (tex) { static int told; if (told < 40 || !strcmp(dot, ".ldb")) { told++; LOG("MPVR_4K_DEV795: %s from the loose file", rel); } } }
    }
    return orig_os_open(area, out, name, mode);
}
static void tex4k_install() { { struct stat st; s_mp25Off1496 = stat((std::string(g_root) + "/mpvr_mod_mp25.off").c_str(), &st) == 0; LOG("MPVR_LAUNCHER_MOD_ONOFF_DEV1496: 25th Anniversary Remaster %s", s_mp25Off1496 ? "OFF in the launcher: the game textures from the archive" : "on (when installed and 4K TEXTURES is on)"); } search_file = reinterpret_cast<void (*)(void*, const char*)>(dlsym(g_lib, "_ZN6R_File10searchFileEPNS_9R_RASFindEPKc")); void* t = dlsym(g_lib, "_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType"); const bool ok = t && search_file && hook_trampoline(t, reinterpret_cast<void*>(hk_os_open), reinterpret_cast<void**>(&orig_os_open)); LOG("MPVR_4K_DEV795: hook %s, 4K %s", ok ? "ENABLED" : "FAILED", g_tex4k > 0.5f ? "on" : "off"); LOG("MPVR_LAUNCHER_MODS_DEV1492: 4K TEXTURES (NEXUS): the Remaster files are installed by the launcher (3. MODS) to data/Database"); } /* MPVR_LAUNCHER_MODS_TAB_DEV1493 */ /* MPVR_LAUNCHER_CZ_MOD_DEV1494 */ /* MPVR_LAUNCHER_NO_AUTOSTART_DEV1495 */

namespace hd_textures {
float requested = 0.f;
static RestartState state;
static void (*original_construct)(void*, const char*);
static void (*construct_buffer)(void*, int, char*, int);
static const char* (*full_path)(void*, const char*);
static void** file_instance;
static int jpg_format;
static std::vector<uint8_t> images[2];
static const char* names[] = {"hd_textures/beretta.jpg", "hd_textures/desert_eagle.jpg"};
static const char* hashes[] = {
    "270a505cbd4bf5c376fa7efc95227cf0f78285c7b9c073ce116b76c3922b5209",
    "1b931c2de2d14262ee8a83986c8e1a4e98c3ec229af18e2ff6c243aa6eef5f35"
};

static bool load_asset(int i) {
    AAsset* asset = AAssetManager_open(g_app->activity->assetManager, names[i], AASSET_MODE_BUFFER);
    if (!asset) return false;
    const off_t size = AAsset_getLength(asset);
    if (size < 4 || size > 2*1024*1024) { AAsset_close(asset); return false; }
    images[i].resize(static_cast<size_t>(size));
    size_t offset = 0;
    while (offset < images[i].size()) {
        int got = AAsset_read(asset, images[i].data()+offset, images[i].size()-offset);
        if (got <= 0) break;
        offset += static_cast<size_t>(got);
    }
    AAsset_close(asset);
    if (offset != images[i].size()) return false;
    char hash[65]; sha256_hex(images[i].data(), images[i].size(), hash);
    return !strcmp(hash, hashes[i]);
}

static void construct_image(void* image, const char* name) {
    // Preserve the caller's name before R_File touches its shared path scratch buffer.
    const std::string original_name = name ? name : "";
    std::string resolved = canonical_path(name);
    int index = match_path(resolved);
    if (index < 0 && !comic_textures::matches(resolved) && name && file_instance && *file_instance) {
        resolved = canonical_path(full_path(*file_instance, original_name.c_str()));
        index = match_path(resolved);
    }
    const std::string root = canonical_path(g_root) + "/";
    if (resolved.compare(0, root.size(), root) == 0) resolved.erase(0, root.size());
    if (comic_textures::construct(image, resolved, construct_buffer, jpg_format)) return;
    if (state.applied && index >= 0) {
        // Native decoder and native upload/mipmap path: no private object layout or GL state changes.
        // Give the decoder a disposable copy; a legacy decoder must not mutate our verified master.
        std::vector<uint8_t> bytes = images[index];
        construct_buffer(image, jpg_format, reinterpret_cast<char*>(bytes.data()), static_cast<int>(bytes.size()));
        LOG("HD TEXTURE applied: %s (1024x1024)", names[index]);
        return;
    }
    original_construct(image, name ? original_name.c_str() : nullptr);
}

void start() {
    { static bool once; if (!once) { once = true; tex4k_install(); } }   // DEV794
    if (state.started) return;
    const bool wantHD = requested > 0.5f;
    if (!wantHD && !comic_textures::wanted()) { state.start(false, true); LOG("HD TEXTURE OFF; native loader unchanged"); return; }
    auto target = dlsym(g_lib, "_ZN7G_Image9constructEPKc");
    construct_buffer = reinterpret_cast<decltype(construct_buffer)>(dlsym(g_lib, "_ZN7G_Image9constructENS_6FormatEPci"));
    auto format = reinterpret_cast<int (*)(const char*)>(dlsym(g_lib, "_ZN7G_Image20determineImageFormatEPKc"));
    full_path = reinterpret_cast<decltype(full_path)>(dlsym(g_lib, "_ZN6R_File15getFullPathNameEPKc"));
    file_instance = reinterpret_cast<void**>(dlsym(g_lib, "File"));
    // Verified against the supported Mobile 1.7 arm64 implementation; fail closed on another ABI.
    const uint32_t prologue[] = {0xd10103ff, 0xa9015bf5, 0xaa0003f5, 0xa90053f3};
    bool ready = target && construct_buffer && format && full_path && file_instance &&
                 !memcmp(target, prologue, sizeof prologue);
    const bool hdReady = !wantHD || (load_asset(0) && load_asset(1));
    if (ready) {
        jpg_format = format("texture.jpg");
        ready = hook_trampoline(target, reinterpret_cast<void*>(construct_image), reinterpret_cast<void**>(&original_construct));
    }
    state.start(wantHD, ready && hdReady);
    comic_textures::hook_ready(ready);
    if (!ready) { for (auto& image : images) std::vector<uint8_t>().swap(image); }
    LOG("MPVR_CZ_HD_TEXTURE_0922_RESTART_20261019: %s", ready ? "ON / two verified weapon textures" : "UNAVAILABLE / original textures retained");
}
bool active() { return state.applied; }
bool pending() { return state.pending(requested); }
bool unavailable() { return state.failed; }
}
