// Replacements for the platform layer the Android builds of the Rockstar "War" games expect from their Java side: logging, stubs, movies,
// device queries, private storage, threads, screenshots, vibration. Moved out of the Max Payne port unchanged (the hook calls are collected in
// war_platform_install; a symbol a game does not have is logged by hook() and skipped).

#include "war_platform.h"

#include <android/log.h>
#include <android/looper.h>
#include <android_native_app_glue.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "host.h"
#include "runtime.h"

static WarPlatformConfig g_cfg;

// ---- logging ------------------------------------------------------------------------------------

static void hk_debug_out(const char* s) { __android_log_write(ANDROID_LOG_INFO, WARVR_LOG_TAG "-game", s ? s : "(null)"); }

static void hk_nv_log(int level, const char* a, const char* b, const char* fmt, ...) {
    char msg[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt ? fmt : "", ap);
    va_end(ap);
    __android_log_print(ANDROID_LOG_INFO, WARVR_LOG_TAG "-game", "[%d %s %s] %s", level, a ? a : "", b ? b : "", msg);
}
// ---- stubs ------------------------------------------------------------------------------------

static int stub_ret0() { return 0; }
static int stub_ret1() { return 1; }
static void stub_void() {}

static void* stub_jni_env() {
    LOG("!! game asked for a JNIEnv (NVThreadGetCurrentJNIEnv)");
    return nullptr;
}


// ---- movies (not played yet: report them as already finished so the game carries on) --------------

static void hk_movie_play(const char* name, bool, bool, float) { LOG("movie requested: %s (skipped)", name ? name : "(null)"); }
static void hk_movie_play_window(const char* name, int, int, int, int, bool, bool, float) {
    LOG("windowed movie requested: %s (skipped)", name ? name : "(null)");
}
static int hk_movie_is_playing(int* out) {
    if (out) *out = 0;
    return 0;
}


// ---- platform commands the game sends (logged so unknown ones can be implemented) -----------------

static int hk_service_command(const char* a, const char* b) {
    LOG("OS_ServiceAppCommand('%s', '%s')", a ? a : "(null)", b ? b : "(null)");
    return 0;
}
static int hk_service_command_int(const char* a, int v) {
    LOG("OS_ServiceAppCommandInt('%s', %d)", a ? a : "(null)", v);
    return 0;
}
static int hk_open_link(const char* url) {
    LOG("OS_ServiceOpenLink('%s')", url ? url : "(null)");
    return 0;
}
static int hk_vibrate(int ms) {
    static int logged;
    if (logged++ < 20) LOG("vibrate %d", ms);
    if (g_xr) host_haptic(ms);
    return 0;
}

// ---- platform replacements ----------------------------------------------------------------------

static int hk_screen_w() { return g_w; }
static int hk_screen_h() { return g_h; }

static int hk_process_events(bool) {
    // Keep the Android activity alive and notice when it is being destroyed.
    for (;;) {
        int events = 0;
        android_poll_source* src = nullptr;
        if (ALooper_pollOnce(0, nullptr, &events, (void**)&src) < 0) break;
        if (src) src->process(g_app, src);
    }
    return (g_app->destroyRequested || g_exit) ? 1 : 0;
}
static int hk_device_type() {
    // bit0 phone, bit1 tegra, bits 6.. = memory in MB (<256 means low-memory device)
    return (g_cfg.memoryMB << 6) | (3 << 2) | 0x1;
}
int war_platform_device_type() { return hk_device_type(); }

static int *g_deviceChip, *g_deviceForm, *g_definedDevice;
static int hk_system_initialize() {
    // Present as a plain phone (not a Tegra) so the mobile-only bloom path stays off.
    *g_deviceForm = g_cfg.deviceForm;
    *g_deviceChip = g_cfg.deviceChip;
    *g_definedDevice = g_cfg.definedDevice;
    return 0;
}

static char* hk_archive_name(int mode) {
    char* out = (char*)malloc(16);
    out[0] = 0;
    if (mode == 1) strcpy(out, "main.obb");
    return out;
}

static int hk_read_private(const char* file, void** data, int* size) {
    char path[600];
    snprintf(path, sizeof path, "%s/%s", g_root, file);
    FILE* f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    int ret = 0;
    if (sz > 0) {
        void* buf = malloc(sz);
        if (buf && fread(buf, sz, 1, f) == 1) { *data = buf; *size = (int)sz; ret = 1; }
        else free(buf);
    }
    fclose(f);
    return ret;
}
static int hk_write_private(const char* file, const void* data, int size) {
    char path[600];
    snprintf(path, sizeof path, "%s/%s", g_root, file);
    return write_file_atomic(path, data, size > 0 ? (size_t)size : 0) ? 1 : 0;
}

// ---- threads and screenshots that normally go through Java --------------------------------------------
// NVThreadSpawnJNIThread starts a thread whose entry code attaches it to the JVM and names it through
// java.lang.Thread; with no JVM that code dereferences a null JNIEnv (this is what crashed the pause screenshot).
// Spawn a plain pthread instead and only apply the name.
struct SpawnArgs { void* (*fn)(void*); void* arg; char name[16]; };
static void* spawn_entry(void* p) {
    SpawnArgs a = *(SpawnArgs*)p;
    delete (SpawnArgs*)p;
    if (a.name[0]) pthread_setname_np(pthread_self(), a.name);
    return a.fn(a.arg);
}
static int hk_spawn_jni_thread(long* thread, const pthread_attr_t* attr, const char* name, void* (*fn)(void*), void* arg) {
    if (!fn) return -1;
    auto* s = new SpawnArgs{fn, arg, {0}};
    if (name) strncpy(s->name, name, sizeof s->name - 1);
    LOG("thread spawn: '%s'", s->name);
    pthread_t tmp;
    int r = pthread_create(thread ? (pthread_t*)thread : &tmp, attr, spawn_entry, s);
    if (r != 0) delete s;
    return r;
}

// The pause menu takes a screenshot (JPEG) and hands it to the Java layer to store. Keep the file for reference and
// raise the "done" flag the Java side would set.
static uint8_t* g_screenshotDone;
static void hk_save_screenshot(const uint8_t* data, int size) {
    LOG("screenshot: %d bytes", size);
    if (data && size > 0) {
        char path[600];
        snprintf(path, sizeof path, "%s/screenshot.jpg", g_root);
        if (FILE* f = fopen(path, "wb")) { fwrite(data, 1, (size_t)size, f); fclose(f); }
    }
    if (g_screenshotDone) *g_screenshotDone = 1;
}

static void hk_exit_game(int) { LOG("ExitAndroidGame"); g_exit = true; }

void war_platform_install(const WarPlatformConfig& cfg) {
    g_cfg = cfg;
    g_deviceChip = (int*)sym("deviceChip");
    g_deviceForm = (int*)sym("deviceForm");
    g_definedDevice = (int*)sym("definedDevice");
    g_screenshotDone = (uint8_t*)sym("ScreenshotIsDone");

    if (!cfg.keepJniEnv) hook("_Z24NVThreadGetCurrentJNIEnvv", (void*)stub_jni_env);
    hook("_Z11OS_DebugOutPKc", (void*)hk_debug_out);
    hook("_Z12NVDefaultLog11ENVLogLevelPKcS1_S1_z", (void*)hk_nv_log);
    hook("_Z20OS_ServiceAppCommandPKcS0_", (void*)hk_service_command);
    hook("_Z23OS_ServiceAppCommandIntPKci", (void*)hk_service_command_int);
    hook("_Z25OS_ServiceIsWifiAvailablev", (void*)stub_ret0);
    hook("_Z28OS_ServiceIsNetworkAvailablev", (void*)stub_ret0);
    hook("_Z12AND_OpenLinkPKc", (void*)hk_open_link);  // OS_ServiceOpenLink is a 4-byte jump to this
    hook("_Z12OS_MoviePlayPKcbbf", (void*)hk_movie_play);
    hook("_Z13AND_StopMoviev", (void*)stub_ret0);  // OS_MovieStop etc. are 4-byte jumps to the AND_ versions
    hook("_Z20AND_MovieIsSkippableb", (void*)stub_ret0);
    hook("_Z18AND_MovieTextScalei", (void*)stub_ret0);
    hook("_Z17OS_MovieIsPlayingPi", (void*)hk_movie_is_playing);
    hook("_Z20OS_MoviePlayinWindowPKciiiibbf", (void*)hk_movie_play_window);
    hook("_Z17OS_ScreenGetWidthv", (void*)hk_screen_w);
    hook("_Z18OS_ScreenGetHeightv", (void*)hk_screen_h);
    hook("_Z9NvAPKOpenPKc", (void*)stub_ret0);
    hook("_Z13ProcessEventsb", (void*)hk_process_events);
    int mpvr_game_language();   // MPVR_SPANISH_DEV31: games/maxpayne/src/game.cpp (VR menu GAME LANGUAGE)
    hook("_Z25GetAndroidCurrentLanguagev", (void*)mpvr_game_language);
    hook("_Z25SetAndroidCurrentLanguagei", (void*)stub_void);
    hook("_Z14AND_DeviceTypev", (void*)hk_device_type);
    hook("_Z16AND_DeviceLocalev", (void*)stub_ret0);
    hook("_Z20AND_SystemInitializev", (void*)hk_system_initialize);
    hook("_Z21AND_ScreenSetWakeLockb", (void*)stub_ret0);
    hook("_Z22AND_FileGetArchiveName13OSFileArchive", (void*)hk_archive_name);
    hook("_Z26ReadDataFromPrivateStoragePKcRPcRi", (void*)hk_read_private);
    hook("_Z25WriteDataToPrivateStoragePKcS0_i", (void*)hk_write_private);
    hook("_Z12VibratePhonei", (void*)hk_vibrate);
    hook("_Z14Mobile_Vibratei", (void*)hk_vibrate);
    hook("_Z15ExitAndroidGamev", (void*)hk_exit_game);
    hook("_Z22NVThreadSpawnJNIThreadPlPK14pthread_attr_tPKcPFPvS5_ES5_", (void*)hk_spawn_jni_thread);
    hook("_Z29WarGameService_SaveScreenshotPKhi", (void*)hk_save_screenshot);
    hook("_Z14NVEventEGLInitv", (void*)stub_ret1);
    hook("_Z21NVEventEGLMakeCurrentv", (void*)stub_void);
    hook("_Z23NVEventEGLUnmakeCurrentv", (void*)stub_void);
}
