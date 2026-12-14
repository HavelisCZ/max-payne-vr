// Developer diagnostics that know Max Payne's engine: graphic-novel and frame-structure logging, camera inspection and the input probes.
// The game-neutral ones (GL state, draw tracing, dumps, file access) are core/devtrace.cpp. Nothing here runs in normal play: game.cpp installs
// it only in developer mode (`debug.mpvr.dev 1`, or headless).

#include "trace.h"

#include <dlfcn.h>
#include <stdlib.h>
#include <sys/system_properties.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "hook.h"
#include "internal.h"

// ---- graphic novel diagnostics ------------------------------------------------------------------------

static uintptr_t (*orig_gn_render)(void*);
static uintptr_t hk_gn_render(void* self) {
    static int n;
    if (n++ % 120 == 0) LOG("graphic novel renderMode (call #%d)", n);
    return orig_gn_render(self);
}
static uintptr_t (*orig_gn_cache)(void*, bool);
static uintptr_t hk_gn_cache(void* self, bool b) {
    LOG("graphic novel updatePageCache(%d)", (int)b);
    return orig_gn_cache(self, b);
}



// ---- frame structure tracing (which engine calls happen in a frame, in order) ---------------------------
// Pass-through hooks that log a call/return line while a draw trace is running (`debug.mpvr.gltrace`), so the
// engine's rendering calls can be read in between the GL draw lines.
typedef uintptr_t (*Fn6)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
struct TraceFn { const char* sym; Fn6 orig; };
static TraceFn g_tfn[] = {
    {"_ZN12X_ModeSwitch6renderEv", nullptr},
    {"_ZN16MaxPayne_HUDMode10renderModeEv", nullptr},
    {"_ZN14X_MenuModeBase10renderModeEv", nullptr},
    {"_ZN7P_Scene6renderEP8P_Camera", nullptr},
    {"_Z10ApplyBloomv", nullptr},
    {"_Z11DrawPPImageR11P_ES2ShaderRK14PPRenderTargetjj", nullptr},
    {"_Z15PostProcessTickf", nullptr},
    {"_ZN8P_Driver10beginSceneEv", nullptr},
    {"_ZN8P_Driver8endSceneEv", nullptr},
    {"_ZN8P_Driver10swapScreenEP8P_Camera", nullptr},
    {"_ZN8P_Driver11clearScreenENS_12ClearingModeERK7G_Color", nullptr},
    {"_ZN8P_Driver11clearScreenEP8P_CameraNS_12ClearingModeERK7G_Color", nullptr},
    {"_ZN8P_Driver15setRenderTargetEP5P_Map", nullptr},
    {"_ZN11P_ES2Driver19DRV_setRenderTargetEP5P_Map", nullptr},
    {"_ZN8P_Driver11setViewportEP8P_Camera", nullptr},
    {"_ZN14P_ES2RenderMap9SetTargetEb", nullptr},
};
template <int N>
static uintptr_t trace_hook(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d, uintptr_t e, uintptr_t f) {
    TraceFn& t = g_tfn[N];
    bool on = g_traceFrames > 0;
    if (on) LOG("[call] %s  %lx %lx %lx %lx %lx", t.sym, (unsigned long)a, (unsigned long)b, (unsigned long)c, (unsigned long)d, (unsigned long)e);
    uintptr_t r = t.orig(a, b, c, d, e, f);
    if (on) LOG("[ret ] %s", t.sym);
    return r;
}
#define TH(n) (void*)trace_hook<n>
static void install_frame_trace() {
    void* hooks[] = {TH(0), TH(1), TH(2), TH(3), TH(4), TH(5), TH(6), TH(7), TH(8), TH(9), TH(10),
                     TH(11), TH(12), TH(13), TH(14), TH(15)};
    static_assert(sizeof hooks / sizeof hooks[0] == sizeof g_tfn / sizeof g_tfn[0], "hook table size");
    for (size_t i = 0; i < sizeof g_tfn / sizeof g_tfn[0]; i++) {
        void* p = dlsym(g_lib, g_tfn[i].sym);
        if (!p) { LOG("frame trace: missing %s", g_tfn[i].sym); continue; }
        if (!hookable(g_tfn[i].sym)) { g_tfn[i].orig = nullptr; continue; }
        if (!hook_trampoline(p, hooks[i], (void**)&g_tfn[i].orig)) LOG("frame trace: cannot hook %s", g_tfn[i].sym);
    }
}


// ---- camera inspection (engine structure recon for the stereo work) ---------------------------------------
// P_Camera / P_BaseObject field offsets found by disassembly: local rotation 3x3 at 0x58, local position 0x7c,
// world rotation 0x88, world position 0xac, parent 0x130, flags (u16) 0x10c, FOV (radians) 0x150, projection matrix 0x154,
// viewport 0x204.., front plane 0x214, back plane 0x218.
static void dump_camera(const uint8_t* cam) {
    auto f = [&](int off) { float v; memcpy(&v, cam + off, 4); return v; };
    LOG("  camera %p flags=0x%04x parent=%p fov=%.4f planes=%.3f..%.3f", cam, *(const uint16_t*)(cam + 0x10c),
        *(void* const*)(cam + 0x130), f(0x150), f(0x214), f(0x218));
    for (int r = 0; r < 4; r++) LOG("  cam local  [0x%02x] %9.4f %9.4f %9.4f", 0x58 + r * 12, f(0x58 + r * 12), f(0x5c + r * 12), f(0x60 + r * 12));
    LOG("  cam local pos %9.4f %9.4f %9.4f", f(0x7c), f(0x80), f(0x84));
    for (int r = 0; r < 3; r++) LOG("  cam world  [0x%02x] %9.4f %9.4f %9.4f", 0x88 + r * 12, f(0x88 + r * 12), f(0x8c + r * 12), f(0x90 + r * 12));
    LOG("  cam world pos %9.4f %9.4f %9.4f", f(0xac), f(0xb0), f(0xb4));
    for (int r = 0; r < 4; r++) LOG("  cam proj row%d %9.4f %9.4f %9.4f %9.4f", r, f(0x154 + r * 16), f(0x158 + r * 16), f(0x15c + r * 16), f(0x160 + r * 16));
    LOG("  cam viewport-ish 0x200..0x24c:");
    for (int o = 0x200; o < 0x250; o += 16) LOG("    [0x%03x] %9.4f %9.4f %9.4f %9.4f", o, f(o), f(o + 4), f(o + 8), f(o + 12));
}

static uintptr_t (*orig_render_scene)(void*, void*, void*, uintptr_t, uintptr_t, const void*);
static uintptr_t hk_render_scene(void* self, void* scene, void* camera, uintptr_t flag, uintptr_t mode, const void* color) {
    if (g_traceFrames > 0) {
        LOG("[renderScene] self=%p scene=%p camera=%p flag=%d mode=%d", self, scene, camera, (int)flag, (int)mode);
        dump_camera((const uint8_t*)camera);
        trace_log_matrices(3);
    }
    return orig_render_scene(self, scene, camera, flag, mode, color);
}

// ---- input readers (what the game thinks the player is pressing) ----------------------------------------------
// Pass-through hooks on MaxPayne_ConfiguredInput's bool readers that log every change of their answer, so the gamepad bits and axes the port supplies can be
// matched to the game's own actions (dodge modifier, jump, bullet time, ...).
struct ProbeFn { const char* sym; const char* name; bool (*orig)(void*); int last; };
static ProbeFn g_probe[] = {
    {"_ZNK24MaxPayne_ConfiguredInput17readDodgeModifierEv", "DodgeModifier", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput16readDodgeForwardEv", "DodgeForward", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput17readDodgeBackwardEv", "DodgeBackward", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput13readDodgeLeftEv", "DodgeLeft", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput14readDodgeRightEv", "DodgeRight", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput8readJumpEv", "Jump", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput14readBulletTimeEv", "BulletTime", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput14readSlowMotionEv", "SlowMotion", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput10readCrouchEv", "Crouch", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput7readUseEv", "Use", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput9readShootEv", "Shoot", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput22readShootSingleClickedEv", "ShootSingleClicked", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput17readShootReleasedEv", "ShootReleased", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput14readPainkillerEv", "Painkiller", nullptr, -1},
    {"_ZNK24MaxPayne_ConfiguredInput27readPainkillerSingleClickedEv", "PainkillerSingleClicked", nullptr, -1},
    // What the character's input evaluator reads: a dodge is the jump with a sideways/forward/back stick push (a few lines of its own, not a tail call)
    {"_ZNK20MaxPayne_PlayerInput13readDodgeLeftEv", "Player.DodgeLeft", nullptr, -1},
    {"_ZNK20MaxPayne_PlayerInput14readDodgeRightEv", "Player.DodgeRight", nullptr, -1},
    {"_ZNK20MaxPayne_PlayerInput16readDodgeForwardEv", "Player.DodgeForward", nullptr, -1},
    {"_ZNK20MaxPayne_PlayerInput17readDodgeBackwardEv", "Player.DodgeBackward", nullptr, -1},
};
template <int N>
static bool input_probe(void* self) {
    ProbeFn& p = g_probe[N];
    bool r = p.orig(self);
    if ((int)r != p.last) { p.last = r; LOG("input: %s = %d", p.name, (int)r); }
    return r;
}
// The stick readers: logged when the answer moves by more than 0.25 since the last logged value.
struct StickProbe { const char* sym; const char* name; float (*orig)(void*); float last; };
static StickProbe g_stick[] = {
    {"_ZNK24MaxPayne_ConfiguredInput19readForwardBackwardEv", "ForwardBackward", nullptr, 0.f},
    {"_ZNK24MaxPayne_ConfiguredInput13readLeftRightEv", "LeftRight", nullptr, 0.f},
};
template <int N>
static float stick_probe(void* self) {
    StickProbe& p = g_stick[N];
    float r = p.orig(self);
    if (fabsf(r - p.last) > 0.25f) { p.last = r; LOG("input: %s = %.2f", p.name, (double)r); }
    return r;
}
#define PH(n) (void*)input_probe<n>
// Why a dive is, or is not, a shoot-dodge: the weapon's own permission, the bullet-time flag, and the evaluator's classification of the dive animation.
static bool (*orig_ssd_allowed)(void*);
static bool hk_ssd_allowed(void* self) { bool r = orig_ssd_allowed(self); static int last = -1; if ((int)r != last) { last = r; LOG("input: weapon isShootDodgeAllowed = %d", (int)r); } return r; }
static bool (*orig_has_bt_left)(void*);
static bool hk_has_bt_left(void* self) { bool r = orig_has_bt_left(self); static int last = -1; if ((int)r != last) { last = r; LOG("input: hasBulletTimeLeftToShootDodge = %d", (int)r); } return r; }
static bool (*orig_is_shoot_dodge)(void*, unsigned);
static bool hk_is_shoot_dodge(void* self, unsigned anim) { bool r = orig_is_shoot_dodge(self, anim); static int last = -1; if ((int)r != last) { last = r; LOG("input: isShootDodge(anim %u) = %d", anim, (int)r); } return r; }
static void install_ssd_probe() {
    struct { const char* sym; void* hk; void** orig; } t[] = {
        {"_ZNK16X_SharedDBWeapon19isShootDodgeAllowedEv", (void*)hk_ssd_allowed, (void**)&orig_ssd_allowed},
        {"_ZNK21X_CharacterProperties29hasBulletTimeLeftToShootDodgeEv", (void*)hk_has_bt_left, (void**)&orig_has_bt_left},
        {"_ZNK22X_PlayerInputEvaluator19State_DodgeSpecific12isShootDodgeEj", (void*)hk_is_shoot_dodge, (void**)&orig_is_shoot_dodge},
    };
    for (auto& e : t) {
        void* f = dlsym(g_lib, e.sym);
        if (!f || !hookable(e.sym)) { LOG("input probe: missing %s", e.sym); continue; }
        if (!hook_trampoline(f, e.hk, e.orig)) LOG("input probe: cannot hook %s", e.sym);
    }
}
static void install_input_probe() {
    install_ssd_probe();
    void* hooks[] = {PH(0), PH(1), PH(2), PH(3), PH(4), PH(5), PH(6), PH(7), PH(8), PH(9), PH(10), PH(11), PH(12), PH(13), PH(14), PH(15), PH(16), PH(17), PH(18)};
    static_assert(sizeof hooks / sizeof hooks[0] == sizeof g_probe / sizeof g_probe[0], "probe table size");
    for (size_t i = 0; i < sizeof g_probe / sizeof g_probe[0]; i++) {
        void* f = dlsym(g_lib, g_probe[i].sym);
        if (!f) { LOG("input probe: missing %s", g_probe[i].sym); continue; }
        if (!hookable(g_probe[i].sym)) continue;
        if (!hook_trampoline(f, hooks[i], (void**)&g_probe[i].orig)) LOG("input probe: cannot hook %s", g_probe[i].sym);
    }
    void* shooks[] = {(void*)stick_probe<0>, (void*)stick_probe<1>};
    for (size_t i = 0; i < 2; i++) {
        void* f = dlsym(g_lib, g_stick[i].sym);
        if (!f || !hookable(g_stick[i].sym)) { LOG("input probe: missing %s", g_stick[i].sym); continue; }
        if (!hook_trampoline(f, shooks[i], (void**)&g_stick[i].orig)) LOG("input probe: cannot hook %s", g_stick[i].sym);
    }
}

static void log_game_state() {
    LOG("state: isInMenu=%d isInGame=%d MovieCount=%d waitingForMovie=%d nextPlayingMovie=%d",
        g_isInMenu ? *g_isInMenu : -1, g_isInGame ? *g_isInGame : -1,
        g_MovieCount ? *g_MovieCount : -1, g_waitingForMovie ? *g_waitingForMovie : -1,
        g_nextPlayingMovie ? *g_nextPlayingMovie : -1);
}
static void log_shot_state() { LOG("menu=%d game=%d", g_isInMenu ? *g_isInMenu : -1, g_isInGame ? *g_isInGame : -1); }

void trace_install_engine_hooks() {
    trace_install_size_hooks();
    trace_set_hooks({log_game_state, log_shot_state});
    install_input_probe();
    install_frame_trace();
    if (void* rs = dlsym(g_lib, "_ZN10X_ModeBase11renderSceneEP7P_SceneP8P_CamerabN8P_Driver12ClearingModeERK7G_Color"))
        hook_trampoline(rs, (void*)hk_render_scene, (void**)&orig_render_scene);
    if (void* r = dlsym(g_lib, "_ZN25MaxPayne_GraphicNovelMode10renderModeEv"))
        hook_trampoline(r, (void*)hk_gn_render, (void**)&orig_gn_render);
    if (void* c = dlsym(g_lib, "_ZN25MaxPayne_GraphicNovelMode15updatePageCacheEb"))
        hook_trampoline(c, (void*)hk_gn_cache, (void**)&orig_gn_cache);
}

// The game's aspect-ratio globals (data symbols of the library): logged every 120 frames in developer mode, and settable with test properties to find which
// one makes the game draw its 3D view in a 16:9 band and size its internal 3D target: `debug.mpvr.ws` (IsWideScreen), `.x4x3` (Use4x3), `.hack`
// (WideScreenRenderHack), `.adj` (AdjustAspectRatio), `.rt=<w>x<h>` (RenderTargetWidth / Height). An empty property leaves the value alone.
void trace_aspect_poll() {
    static int* pWide = (int*)dlsym(g_lib, "IsWideScreen");
    static uint8_t* p43 = (uint8_t*)dlsym(g_lib, "Use4x3");
    static uint8_t* pHack = (uint8_t*)dlsym(g_lib, "WideScreenRenderHack");
    static uint8_t* pAdj = (uint8_t*)dlsym(g_lib, "AdjustAspectRatio");
    static float* pXm = (float*)dlsym(g_lib, "AspectRatioXMult");
    static float* pYm = (float*)dlsym(g_lib, "AspectRatioYMult");
    static uint32_t* pRtW = (uint32_t*)dlsym(g_lib, "RenderTargetWidth");
    static uint32_t* pRtH = (uint32_t*)dlsym(g_lib, "RenderTargetHeight");
    if (!pWide || !p43 || !pHack || !pAdj || !pXm || !pYm || !pRtW || !pRtH) return;
    if (g_frame % 120 == 0)
        LOG("aspect: IsWideScreen=%d Use4x3=%u WideScreenRenderHack=%u AdjustAspectRatio=%u RenderTarget=%ux%u AspectRatioMult=%g,%g", *pWide, *p43, *pHack, *pAdj, *pRtW, *pRtH, (double)*pXm, (double)*pYm);
    if (g_frame % 15 != 0) return;
    char v[PROP_VALUE_MAX];
    auto get = [&](const char* name) { v[0] = 0; __system_property_get(name, v); return v[0] != 0; };
    if (get(WARVR_PROP("ws"))) *pWide = atoi(v);
    if (get(WARVR_PROP("x4x3"))) *p43 = (uint8_t)atoi(v);
    if (get(WARVR_PROP("hack"))) *pHack = (uint8_t)atoi(v);
    if (get(WARVR_PROP("adj"))) *pAdj = (uint8_t)atoi(v);
    if (get(WARVR_PROP("rt"))) { unsigned w = 0, h = 0; if (sscanf(v, "%ux%u", &w, &h) == 2) { *pRtW = w; *pRtH = h; } }
}

// What size does the game give its render targets, and where does it put its viewport? Pass-through hooks, developer mode only.
static void (*orig_pp_init)(void*, unsigned, unsigned, bool);
static void hk_pp_init(void* self, unsigned w, unsigned h, bool b) {
    static int n; if (n++ < 30) LOG("PPRenderTarget::Initialize(%p, %u, %u, %d)", self, w, h, (int)b);
    orig_pp_init(self, w, h, b);
}
void trace_install_size_hooks() {
    if (void* f = dlsym(g_lib, "_ZN14PPRenderTarget10InitializeEjjb")) hook_trampoline(f, (void*)hk_pp_init, (void**)&orig_pp_init);
}
