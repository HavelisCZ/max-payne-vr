// MPVR_DYNRES_1189: dynamic resolution of the game's 3D picture. The engine draws the world into one target (BackBuffer) and copies it over the whole eye image, so
// only that target gets smaller: 100 / 90 / 80 / 70 / 60 % of GAME RESOLUTION. Every size is made ONCE and only swapped (nothing is allocated while playing), always
// between two frames, the same for both eyes. The copy to the eye, the HUD and the headset's layer keep their full size. The measure is the GPU time of the app.
#pragma once
extern float g_dynRes1189;   // settings.cpp: 0 off, 1..3 = down to 80 / 70 / 60 %
float host_gpu_ms1189();     // core/main.cpp: the headset's own measure (XR_META_performance_metrics), < 0 = none
static void (*orig_gen_back_buffer)(int, int);
static bool g_targetEye;             // the 3D target has the eye picture's proportions (g_fullAspect) and not the game's own 16:9
static int g_gameBBw, g_gameBBh;     // the size the game last asked for
extern float g_scale3d, g_fullAspect, g_hostHz1483; float g_gpuLast1189 = -1.f; bool g_gpuNeed1189 = false;   // gfx1483.h: the GL timer, when the headset gives no measure
namespace dyn1189 {
struct BB { unsigned w, h, tex, fbo, rb, drb; unsigned char depth, pad[3]; }; static_assert(sizeof(BB) == 28, "PPRenderTarget");
static const float kS[5] = {1.f, .9f, .8f, .7f, .6f};
static BB* bb; static int *bw, *bh; static BB s_c[2][5]; static int s_l, s_want; static bool s_made;
static bool usable() { static int st = -1; if (st < 0) { bb = (BB*)dlsym(g_lib, "BackBuffer"); bw = (int*)dlsym(g_lib, "BackBufferWidth"); bh = (int*)dlsym(g_lib, "BackBufferHeight"); auto ub = (bool (*)())dlsym(g_lib, "_Z8UseBloomv"); const bool bloom = !ub || ub(); st = bb && bw && bh && !bloom;
        LOG("MPVR_DYNRES_1189: the game's 3D target %s (bloom %d)", st ? "can be swapped" : "CANNOT be swapped: the old way", (int)bloom); }
    return st && g_fullAspect > 0.5f && g_scale3d > 0.f && orig_gen_back_buffer; }
static void size(int kind, int l, int* w, int* h) { const float k = g_scale3d * kS[l]; float H = kind ? (float)g_h : (float)g_w * (float)g_gameBBh / (float)(g_gameBBw > 0 ? g_gameBBw : 1);
    *w = (int)((float)g_w * k + 0.5f); *h = (int)(H * k + 0.5f); if (l) { *w &= ~7; *h &= ~7; } }
static void select(int kind, int l) {   // kind 1 = the eye's proportions, 0 = the game's 16:9
    BB& c = s_c[kind][l]; int w, h; size(kind, l, &w, &h); if (c.tex && (!glIsTexture(c.tex) || !glIsFramebuffer(c.fbo))) c = BB{};   /* the engine deleted it */
    if (c.tex && ((int)c.w != w || (int)c.h != h)) { glDeleteTextures(1, &c.tex); glDeleteFramebuffers(1, &c.fbo); if (c.drb) glDeleteRenderbuffers(1, &c.drb); c = BB{}; }
    if (!c.tex) { memset((void*)bb, 0, sizeof(BB)); orig_gen_back_buffer(w, h); if (bb->rb) { glDeleteRenderbuffers(1, &bb->rb); bb->rb = 0; }   /* the engine's colour buffer it never uses */
        c = *bb; LOG("MPVR_DYNRES_1189: 3D target %dx%d made once (%s, %.0f %%), gl %x", w, h, kind ? "eye" : "game proportions", kS[l] * 100.f, (unsigned)glGetError()); }
    else *bb = c;
    *bw = w; *bh = h; s_l = l; }
static int tw() { return g_targetEye && usable() && bb->w ? (int)bb->w : g_w; }
static int th() { return g_targetEye && usable() && bb->w ? (int)bb->h : g_h; }
static int pct() { return g_dynRes1189 > 0.5f ? (int)(kS[s_l] * 100.f + 0.5f) : 0; }
static void tick() {   // once a frame, before the first eye
    const int set = (int)(g_dynRes1189 + 0.5f), lo = set < 1 ? 0 : set > 3 ? 4 : set + 1; static double tCh, tUp, tLog, tDown, tRose, hold = 1.5; static float ema; static int nCh, was = -1;
    if (set != was) { was = set; s_want = 0; ema = 0; tCh = tUp = now_s(); LOG("MPVR_DYNRES_1189: %s, down to %.0f %%", set ? "ON" : "off", kS[lo] * 100.f); }
    if (!set) { g_gpuNeed1189 = false; return; } if (!s_made && g_gameBBw) { s_made = true; const int k = s_l; for (int l = 4; l >= 0; l--) select(1, l); select(g_targetEye ? 1 : 0, g_targetEye ? k : 0); }
    const double t = now_s(); float g = host_gpu_ms1189(); const bool sys = g > 0.f; if (!sys) g = g_gpuLast1189; g_gpuNeed1189 = !sys; if (g <= 0.f || t - tCh < 0.12) return;   /* the measure is a few frames late */
    ema = ema > 0.f ? ema + (g - ema) * 0.2f : g; const float bud = 1000.f / (g_hostHz1483 > 1.f ? g_hostHz1483 : 72.f) - 2.f;   /* the headset itself takes about 2 ms: measured on the Quest 3 at 90 Hz, frames are lost from 9.0-9.5 ms of 11.1 */
    auto cost = [&](int l) { const float r = kS[l] / kS[s_want]; return ema * (0.3f + 0.7f * r * r); };
    if (s_want > lo) { s_want = lo; tCh = t; ema = 0; return; }
    if (ema > bud - 0.3f && s_want < lo) { int l = s_want + 1; while (l < lo && cost(l) > bud - 0.9f) l++; if (tRose > 0 && t - tRose < 4.0) hold = fmin(12.0, hold * 2.0); tDown = t; nCh++; s_want = l; tCh = t; tUp = t; ema = 0; }
    else if (s_want > 0 && cost(s_want - 1) < bud - 1.1f) { if (t - tUp > hold) { nCh++; s_want--; tCh = t; tUp = t; tRose = t; ema = 0; } }
    else { tUp = s_want > 0 ? t : tUp; if (t - tDown > 20.0) hold = 1.5; }
    if (t - tLog > 5.0) { tLog = t; LOG("MPVR_DYNRES_1189: %.0f %% (%dx%d), GPU %.1f of %.1f ms (%s), %d changes", kS[s_want] * 100.f, tw(), th(), ema, bud, sys ? "headset" : "timer", nCh); } }
}
int dyn_w1189() { return dyn1189::tw(); } int dyn_h1189() { return dyn1189::th(); }
