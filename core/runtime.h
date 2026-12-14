// Process-wide state and small helpers every port shares: where the game's files are, the offscreen target size, developer mode, the
// game library handle and the helpers that look up and hook its functions. The port sets these up in game_run(); nothing here is
// specific to one game. Declared extern: the library is built with -fvisibility=hidden, so they are not exported.
#pragma once
#include <GLES3/gl3.h>
#include <android/log.h>
#include <android_native_app_glue.h>
#include <stddef.h>
#include <stdint.h>

#include "identity.h"
#define TAG WARVR_LOG_TAG
#define LOG(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)

extern const char* g_libName;   // the game library's file name as it appears in /proc/self/maps; set before anything is hooked
extern void* g_lib;             // the dlopen'ed game library
extern char g_root[512];        // <app files>/<game folder>: the game's data and this port's files
extern bool g_dev;              // developer mode: the debug properties are polled and the trace hooks installed; off in normal play
extern bool g_xr;               // present through the OpenXR host instead of running headless
extern uint64_t g_frame;        // frames presented
extern int g_w, g_h;            // size of the game's offscreen picture
extern GLuint g_fbo;            // the offscreen target
extern GLuint g_boundFbo_fwd;   // the framebuffer the game last asked to bind (0 = "the screen")
extern android_app* g_app;
extern bool g_exit;             // the game asked to quit

bool hookable(const char* name);           // false for a function too short to patch
void* sym(const char* name);               // dlsym in the game library; logs a missing symbol
void hook(const char* name, void* repl);   // inline-hooks a game function (logs when it is missing, too short or fails)
double now_s();
bool write_file_atomic(const char* path, const void* data, size_t size);   // temp file + rename
void redirect_stdio();                     // the game's stdout/stderr go to logcat (tag <log tag>-game)

// `debug.mpvr.pad` (developer mode): a pad the game and the panel see in addition to the controllers.
//   adb shell setprop debug.mpvr.pad <buttons hex>,<lx>,<ly>,<rx>,<ry>,<l2>,<r2>     (empty value = off)
// Lets the game be driven without wearing the headset (headless mode). poll_inject() reads it once per frame.
struct InjectedPad { bool active; uint32_t buttons; float axes[6]; };
extern InjectedPad g_inject;
void poll_inject();
