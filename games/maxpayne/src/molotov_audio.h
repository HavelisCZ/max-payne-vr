// MPVR_MOLOTOV_SOUND_DEV618: the Molotov's fire (a flare-up, then a seamless loop), its flight and its glass. Clips: <root>/ragnarock/mol_*.pcm (tools_ragnarock/molotov_audio.py).
// Loaded on a worker thread that opens an AAudio stream of its own; the game thread only sets a voice's gains and a command; the callback mixes.
#pragma once
#include <aaudio/AAudio.h>
#include <atomic>
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <vector>

extern float g_vrTimeMul;   // DEV623: gun.cpp: the game's time (bullet time < 1)
namespace molsnd {
enum { FIRE, FLY, GLASS, LT_STRIKE, LT_OPEN, LT_CLOSE, PILL_SOFT, PILL_HARD, CAP1, CAP2, CAP3, CAP4, CAP5, SL1, SL2, SL3, SL4, SL5, SL6, SM1, SM2, SM3, SM4, SH1, SH2, SH3, SLOOP, BREAK, WD_P1, WD_P2, WD_P3, WD_U1, WD_U2, WD_U3, WD_S1, WD_S2, WD_S3, AMMO_PICK, AMMO_BODY, ITEM_STOW, UZI_TAP, UZI_S1, UZI_S2, UZI_S3, UZI_S4, UZI_S5, UZI_S6, RAIN, TH1, TH2, TH3, TH4, THB, INTRO_R, INTRO_D, ANTON, AKM_RACK, AKM_SHOT, AKM_MAGOUT, AKM_MAGIN, AKM_DRY, AKM_SHOT2, AKM_SHOT3, HEARTH, HEARTH2, VOICES };   /* MPVR_FIRE_SOUND_1195 */   /* DEV1202 */   /* DEV1201 */   /* DEV1200 */   /* DEV1166 */   /* DEV950: the rain and the thunders of the menu */   /* DEV810: the weapons' landings */   /* DEV666 */   /* DEV653: + the liquid */   // DEV632: + the painkillers   // DEV624: + the lighter
static const char* const kClip[VOICES] = {"mol_fire.pcm", "mol_fly.pcm", "mol_glass.pcm", "lt_click.pcm", "lt_open.pcm", "lt_close.pcm", "pk_soft.pcm", "pk_hard.pcm", "pk_cap1.pcm", "pk_cap2.pcm", "pk_cap3.pcm", "pk_cap4.pcm", "pk_cap5.pcm", "mol_sl1.pcm", "mol_sl2.pcm", "mol_sl3.pcm", "mol_sl4.pcm", "mol_sl5.pcm", "mol_sl6.pcm", "mol_sm1.pcm", "mol_sm2.pcm", "mol_sm3.pcm", "mol_sm4.pcm", "mol_sh1.pcm", "mol_sh2.pcm", "mol_sh3.pcm", "mol_sloop.pcm", "mol_break.pcm", "wd_p1.pcm", "wd_p2.pcm", "wd_p3.pcm", "wd_u1.pcm", "wd_u2.pcm", "wd_u3.pcm", "wd_s1.pcm", "wd_s2.pcm", "wd_s3.pcm", "ammo_pick.pcm", "ammo_body.pcm", "item_stow.pcm", "uzi_tap.pcm", "uzi_l1.pcm", "uzi_l2.pcm", "uzi_l3.pcm", "uzi_l4.pcm", "uzi_l5.pcm", "uzi_l6.pcm", "rain.pcm", "th1.pcm", "th2.pcm", "th3.pcm", "th4.pcm", "thb.pcm", "intro_rain.pcm", "intro_drone.pcm", "anton_shot2.pcm", "akm_rack.pcm", "akm_shot.pcm", "akm_magout.pcm", "akm_magin.pcm", "akm_dry.pcm", "akm_shot.pcm", "akm_shot.pcm", "fireplace.pcm", "fireplace.pcm"};
static std::atomic<long long> g_introSeen1023{0};   /* DEV1023 */
struct Voice { std::vector<int16_t> pcm; int loop = -1; std::atomic<int> cmd{0}; std::atomic<bool> restart{false}; std::atomic<float> tp{0.f}, tb{0.f}; float cp = 0.f, lp = 0.f, cb = 0.f, bl = 0.f, br = 0.f;   /* DEV633: where it is: -1 left, 1 right */ std::atomic<float> tl{0.f}, tr{0.f}; bool on = false, stopping = false; int pos = 0; float fr = 0.f; float cl = 0.f, cr = 0.f; };   // cmd: 1 start, 2 stop
static Voice g_v[VOICES];
static AAudioStream* g_stream;
static std::atomic<bool> g_ready{false}, g_busy{false}, g_dead{false};
static std::atomic<long long> g_fireSeen{0}, g_landSeen{0}, g_pillSeen{0}, g_sloshSeen{0}, g_rainSeen{0}, g_hearthSeen{0};
static char g_dir[600]; static long long g_tried;
static long long ms_now() { timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000; }

static aaudio_data_callback_result_t on_cb(AAudioStream*, void*, void* data, int32_t frames) {
    int16_t* out = (int16_t*)data; memset(out, 0, size_t(frames) * 4); const long long now = ms_now(); const float k = 1.f / (48000.f * 0.02f); static float rate = 1.f; const float tm = g_vrTimeMul, rt = tm > 0.02f && tm < 1.f ? sqrtf(tm) < 0.4f ? 0.4f : sqrtf(tm) : 1.f; rate += (rt - rate) * 0.15f;   // DEV623: deeper and slower in bullet time
    for (int c = 0; c < VOICES; c++) { Voice& v = g_v[c]; const int cmd = v.cmd.exchange(0);
        if (cmd == 1 && !v.on && !v.pcm.empty()) { v.on = true; v.stopping = false; v.pos = 0; v.cl = v.tl.load(); v.cr = v.tr.load(); }
        if (cmd == 2) v.stopping = true;
        if (cmd == 4 && !v.on && !v.pcm.empty() && v.loop >= 0) { v.on = true; v.stopping = false; v.pos = v.loop; v.cl = v.tl.load(); v.cr = v.tr.load(); }   // DEV621: back from a menu: in the loop
        if (v.restart.exchange(false) && !v.pcm.empty()) { v.on = true; v.stopping = false; v.pos = 0; v.cl = v.tl.load(); v.cr = v.tr.load(); }   // DEV620: from the top even if it still plays
        if (!v.on) continue;
        const bool quiet = v.stopping || ((c == HEARTH || c == HEARTH2) && now - g_hearthSeen.load() > 300) || ((c == INTRO_R || c == INTRO_D) && now - g_introSeen1023.load() > 300) || (c == RAIN && now - g_rainSeen.load() > 300) || (c == FIRE && now - g_fireSeen.load() > 250) || (c == GLASS && v.pos > 105600 && now - g_landSeen.load() > 250) || ((c == PILL_SOFT || c == PILL_HARD) && now - g_pillSeen.load() > 250) || (c == SLOOP && now - g_sloshSeen.load() > 250);   // DEV621: the break always plays, the burning only while it burns   // nothing burns on the screen any more (the burn time, a menu, another room)
        const float tp = v.tp.load(), tbk = v.tb.load(); const float tl = quiet ? 0.f : v.tl.load(), tr = quiet ? 0.f : v.tr.load(); const int len = (int)v.pcm.size(); const int16_t* d = v.pcm.data();
        for (int i = 0; i < frames; i++) {
            if (v.pos >= len) { if (v.loop < 0) { v.on = false; break; } v.pos = v.loop; }
            v.cl += (tl - v.cl) * k; v.cr += (tr - v.cr) * k; const int nx = v.pos + 1 < len ? v.pos + 1 : v.loop >= 0 ? v.loop : v.pos; const float s = d[v.pos] + (d[nx] - d[v.pos]) * v.fr;
            v.cp += (tp - v.cp) * 0.0007f; const float ap = fabsf(v.cp), bk = fmaxf(0.f, (float)v.pos + v.fr - ap * 28.f); const int i0 = (int)bk < len - 1 ? (int)bk : len - 1, i1 = i0 + 1 < len ? i0 + 1 : i0; const float ff = bk - floorf(bk), sf = d[i0] + (d[i1] - d[i0]) * ff; v.lp += (sf - v.lp) * (1.f - 0.6f * ap);   // DEV633: the far ear: later (0.6 ms at most) and shaded
            v.fr += rate; while (v.fr >= 1.f) { v.fr -= 1.f; v.pos++; } const float sl = v.cp > 0.f ? v.lp : s, sr = v.cp < 0.f ? v.lp : s; v.cb += (tbk - v.cb) * 0.0007f; const float kb = 1.f - 0.55f * v.cb, lv = 1.f - 0.25f * v.cb; v.bl += (sl - v.bl) * kb; v.br += (sr - v.br) * kb;   /* DEV634: behind the head: duller */ const int l = out[i * 2] + (int)(v.bl * lv * v.cl), r = out[i * 2 + 1] + (int)(v.br * lv * v.cr);
            out[i * 2] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l); out[i * 2 + 1] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r); }
        if (quiet && v.cl < 0.002f && v.cr < 0.002f) { v.on = false; v.stopping = false; } }
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void on_err(AAudioStream*, void*, aaudio_result_t) { g_ready.store(false); g_dead.store(true); }
static void* worker(void*) {
    for (int c = 0; c < VOICES; c++) if (g_v[c].pcm.empty()) { char p[700]; snprintf(p, sizeof p, "%s/ragnarock/%s", g_dir, kClip[c]); if (FILE* f = fopen(p, "rb")) { char mg[8]; int32_t h[2]; if (fread(mg, 1, 8, f) == 8 && !memcmp(mg, "MPSND1", 6) && fread(h, 4, 2, f) == 2 && h[0] > 0 && h[0] < 4000000) { std::vector<int16_t> s((size_t)h[0]); if (fread(s.data(), 2, s.size(), f) == s.size()) { g_v[c].loop = h[1]; g_v[c].pcm.swap(s); } } fclose(f); } else LOG("MPVR_MOLOTOV_SOUND_DEV618: %s missing", p); }
    if (g_stream) { AAudioStream_requestStop(g_stream); AAudioStream_close(g_stream); g_stream = nullptr; }
    g_dead.store(false); AAudioStreamBuilder* b = nullptr;
    if (AAudio_createStreamBuilder(&b) == AAUDIO_OK) {
        AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT); AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_NONE); AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED); AAudioStreamBuilder_setSampleRate(b, 48000); AAudioStreamBuilder_setChannelCount(b, 2); AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16); AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME); AAudioStreamBuilder_setContentType(b, AAUDIO_CONTENT_TYPE_SONIFICATION); AAudioStreamBuilder_setDataCallback(b, on_cb, nullptr); AAudioStreamBuilder_setErrorCallback(b, on_err, nullptr);
        const aaudio_result_t r = AAudioStreamBuilder_openStream(b, &g_stream); AAudioStreamBuilder_delete(b);
        if (r == AAUDIO_OK && AAudioStream_requestStart(g_stream) == AAUDIO_OK) { g_ready.store(true); LOG("MPVR_MOLOTOV_SOUND_DEV618: ready, fire %d samples, loop from %d", (int)g_v[FIRE].pcm.size(), g_v[FIRE].loop); } else LOG("MPVR_MOLOTOV_SOUND_DEV618: AAudio failed %d", (int)r); }
    g_busy.store(false); return nullptr;
}
static void ensure(const char* root) {   // a Molotov is on the screen
    if (g_ready.load() || g_busy.load()) return; const long long now = ms_now(); if (g_tried && now - g_tried < 5000) return; g_tried = now; snprintf(g_dir, sizeof g_dir, "%s", root); g_busy.store(true);
    pthread_t th; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); if (pthread_create(&th, &a, worker, nullptr) != 0) g_busy.store(false); pthread_attr_destroy(&a);
}
static void fire(float gl, float gr) { g_fireSeen.store(ms_now()); g_v[FIRE].tl.store(gl); g_v[FIRE].tr.store(gr); g_v[FIRE].cmd.store(1); }
static void clip(int c, float gl, float gr) { g_v[c].tl.store(gl); g_v[c].tr.store(gr); g_v[c].restart.store(true); }
static void land(float gl, float gr) { g_landSeen.store(ms_now()); g_v[GLASS].tl.store(gl); g_v[GLASS].tr.store(gr); g_v[GLASS].cmd.store(4); }
static void pills(float sl, float sr, float hl, float hr) { g_pillSeen.store(ms_now()); g_v[PILL_SOFT].tl.store(sl); g_v[PILL_SOFT].tr.store(sr); g_v[PILL_HARD].tl.store(hl); g_v[PILL_HARD].tr.store(hr); g_v[PILL_SOFT].cmd.store(1); g_v[PILL_HARD].cmd.store(1); }   // DEV632
static void slosh(float gl, float gr) { g_sloshSeen.store(ms_now()); g_v[SLOOP].tl.store(gl); g_v[SLOOP].tr.store(gr); g_v[SLOOP].cmd.store(1); }   // DEV653
static float g_backNow; static void pan(int c, float p) { g_v[c].tp.store(p); g_v[c].tb.store(g_backNow); } static void gains(int c, float gl, float gr) { g_v[c].tl.store(gl); g_v[c].tr.store(gr); }   // DEV633
static void stop(int c) { g_v[c].cmd.store(2); }
}

// ===== DEV952: the rain and the thunder of the VR menu house, heard from the windows (the rain: Freesound 417616 'gentle rain mix 2018' by esh9419, CC BY; the lightning: the user's recordings) ===
// The 30 window panes of the house (GLASS001 of the source model, scene coordinates, x y z and the area in m2). Each frame in the house menu the rain loop is placed by the
// panes: silent far from them, louder near them, panned to the nearest ones, duller behind. When the menu starts, after 1.3 s, a loud lightning: the flash and the thunder together;
// then about every 4 minutes another: the flash first, the thunder 0.5 - 1.7 s later (the distance), from the direction of a pane. With each flash the house lights flicker, the windows
// light up and the light comes in through the windows: its shadows are real (a shadow map of the house, cinemenu_house.h).
extern float g_allSounds, g_lightVol, g_bassVol, g_introLen; extern bool g_lightTest;
extern float g_menuFlash, g_menuFlashDir[3], g_menuFlashAim[3]; extern bool g_menuFlashNew;
namespace menu_rain {
static const float kPane[30][4] = {
    {-0.74f, -0.45f, 2.85f, 2.40f},
    {1.90f, -0.45f, 2.85f, 2.40f},
    {0.10f, 3.49f, 0.18f, 0.48f},
    {3.80f, -0.45f, -1.75f, 3.09f},
    {0.10f, 3.49f, -2.77f, 0.48f},
    {-3.05f, 2.30f, -2.40f, 2.18f},
    {-4.32f, -0.45f, 2.85f, 2.10f},
    {-3.05f, 3.62f, -2.40f, 2.53f},
    {3.80f, -0.45f, -4.45f, 2.90f},
    {-4.73f, 2.28f, -4.22f, 2.70f},
    {-4.73f, 3.65f, -4.22f, 3.11f},
    {-6.73f, -0.45f, 2.85f, 2.10f},
    {3.80f, -0.45f, -7.16f, 3.09f},
    {-7.59f, 2.48f, 1.98f, 2.76f},
    {-10.06f, 2.48f, 1.98f, 2.40f},
    {-12.52f, 2.48f, 1.98f, 2.76f},
    {-10.69f, -0.34f, -11.08f, 3.25f},
    {-1.43f, 2.78f, -15.10f, 0.87f},
    {-3.58f, 2.78f, -15.10f, 0.87f},
    {-6.01f, 2.78f, -15.10f, 0.85f},
    {-8.14f, 2.78f, -15.10f, 0.85f},
    {-17.13f, 2.48f, 1.98f, 2.96f},
    {-14.08f, -0.34f, -11.08f, 3.25f},
    {-11.12f, 2.48f, -15.10f, 2.86f},
    {-16.15f, -0.34f, 10.96f, 3.25f},
    {-13.79f, 2.48f, -15.10f, 2.86f},
    {-17.47f, -0.18f, -11.06f, 1.10f},
    {-18.87f, -0.34f, 10.97f, 0.62f},
    {-19.23f, -0.18f, -11.06f, 0.99f},
    {-20.99f, -0.18f, -11.06f, 1.10f}
};
static const float kCx = -9.5f, kCz = -2.5f;   // the middle of the house: the outside of a window is away from it
static double s_next = 0.0, s_last = -100.0, s_start = 0.0, s_flash = -100.0, s_soundAt = 0.0; static float s_flashAmt = 0.f, s_soundG = 0.f, s_soundP = 0.f, s_soundB = 0.f; static int s_soundK = -1; static bool s_first = true; static double s_stopAt = 0.0, s_introG = 1.0; static bool s_intro = false;
static inline float pulse(double t, double t0, double rise, double fall, float amp) { if (t < t0) return 0.f; if (t < t0 + rise) return amp * (float)((t - t0) / rise); return amp * (float)exp(-(t - t0 - rise) / fall); }
static inline float flash_curve(double t) { if (t < 0.0 || t > 3.0) return 0.f; const float f = pulse(t, 0.0, 0.02, 0.22, 1.0f) + pulse(t, 0.30, 0.02, 0.08, 0.9f) + pulse(t, 0.52, 0.03, 0.12, 1.0f) + pulse(t, 0.85, 0.04, 0.2, 0.7f) + pulse(t, 1.3, 0.05, 0.3, 0.5f) + pulse(t, 1.9, 0.08, 0.3, 0.25f); return f > 1.f ? 1.f : f; }
static inline void tick(const float* h, float yaw, const char* root) {
    using namespace molsnd;
    if (g_allSounds < 0.5f) { g_menuFlash = 0.f; return; }   // the rain fades out: no call for 300 ms
    ensure(root); if (!g_ready.load()) return;
    const double now = ms_now() * 0.001;
    if (now - s_last > 2.0) { s_start = now; s_first = true; s_next = 0.0; s_soundK = -1; }   // the menu has just started
    s_last = now;
    const float fx = -sinf(yaw), fz = -cosf(yaw), rx = cosf(yaw), rz = -sinf(yaw);
    float W = 0.f, Pn = 0.f, Bk = 0.f, Wp = 0.f; float wi[30], pi[30], bi[30];
    for (int i = 0; i < 30; i++) {
        const float dx = kPane[i][0] - h[0], dy = kPane[i][1] - h[1], dz = kPane[i][2] - h[2], dh = sqrtf(dx * dx + dz * dz), d3 = sqrtf(dh * dh + dy * dy);
        const float ux = dh > 0.05f ? dx / dh : 0.f, uz = dh > 0.05f ? dz / dh : 0.f;
        wi[i] = sqrtf(kPane[i][3]) / (1.f + d3 * d3 * 0.10f); pi[i] = ux * rx + uz * rz; bi[i] = fmaxf(0.f, -(ux * fx + uz * fz));
        const float wp = wi[i] * wi[i]; W += wi[i]; Wp += wp; Pn += wp * pi[i]; Bk += wp * bi[i];   // the loudness from all panes, the direction from the nearest ones
    }
    if (Wp < 1e-9f) return; Pn /= Wp; Bk /= Wp;
    float L = (1.f - expf(-W * 0.9f)) * 0.75f; if (L < 0.02f) L = 0.f;   // no floor: far from the windows it is quiet
    g_rainSeen.store(ms_now()); (void)L; (void)Pn; (void)Bk; /* DEV953: the rain is not played */
    int a = 0; for (int i = 1; i < 30; i++) if (wi[i] * (1.f - 0.6f * bi[i]) > wi[a] * (1.f - 0.6f * bi[a])) a = i;   // the strongest pane, in front if possible
    int b = a; { float wb = -1.f; for (int i = 0; i < 30; i++) if (i != a && wi[i] > wb) { wb = wi[i]; b = i; } }
    bool boom = false; int pick = a, k = TH1; float g = 1.0f, fa = 1.0f; double delay = 0.0;
    if (s_first) { if (now - s_start > 1.0) { s_first = false; boom = true; s_next = now + 200.0 + (rand() % 600) * 0.1; } }   // the menu has just started: the loud one, flash and thunder together
    else if (now >= s_next) {
        boom = true; s_next = now + 210.0 + (rand() % 600) * 0.1; k = TH1 + (rand() % 4); g = 0.78f + 0.2f * (rand() % 100) * 0.01f; fa = 0.9f; delay = 0.5 + (rand() % 120) * 0.01;
        if ((rand() % 3) == 0) pick = b;
    }
    if (g_lightTest) { g_lightTest = false; boom = true; k = TH1; g = 1.0f; fa = 1.0f; delay = 0.0; pick = a; }   /* DEV956: the TEST LIGHTNING row */
    if (boom) {
        s_flash = now; s_flashAmt = fa; s_soundAt = now + delay; s_intro = delay == 0.0; s_soundK = k; s_soundG = g; s_soundP = delay == 0.0 ? 0.f : pi[pick]; s_soundB = delay == 0.0 ? 0.f : bi[pick];   /* DEV954: the intro thunder is in the middle */
        float ox = kPane[pick][0] - kCx, oz = kPane[pick][2] - kCz; const float ol = sqrtf(ox * ox + oz * oz); if (ol > 1e-3f) { ox /= ol; oz /= ol; } else { ox = 0.f; oz = -1.f; }
        g_menuFlashDir[0] = -ox * 0.82f; g_menuFlashDir[1] = -0.57f; g_menuFlashDir[2] = -oz * 0.82f;   // the light comes in from outside, from above
        { float t = (kPane[pick][1] - (h[1] - 1.6f)) / 0.57f; if (t < 1.f) t = 1.f; if (t > 6.f) t = 6.f; g_menuFlashAim[0] = kPane[pick][0] + g_menuFlashDir[0] * t; g_menuFlashAim[1] = kPane[pick][1] + g_menuFlashDir[1] * t; g_menuFlashAim[2] = kPane[pick][2] + g_menuFlashDir[2] * t; }   /* DEV953: the beam through the window onto the floor */ g_menuFlashNew = true;
    }
    if (s_soundK >= 0 && now >= s_soundAt) { g_backNow = s_soundB; pan(s_soundK, s_soundP); { const float lv = g_lightVol * 0.01f, bv = g_bassVol * 0.01f, bg = (s_soundK == TH1 ? 1.0f : 0.65f) * s_soundG; clip(s_soundK, s_soundG * lv, s_soundG * lv); g_backNow = 0.f; pan(THB, 0.f); clip(THB, bg * bv, bg * bv); s_introG = s_soundG; if (s_intro) s_stopAt = now + (double)g_introLen; } s_soundK = -1; }
    if (s_stopAt > 0.0) { const double rm = s_stopAt - now; if (rm <= 0.0) { stop(TH1); stop(THB); s_stopAt = 0.0; } else if (rm < 1.2) { const float f = (float)(rm / 1.2), q = f * f, lv = g_lightVol * 0.01f, bv = g_bassVol * 0.01f; g_v[TH1].tl.store((float)s_introG * lv * q); g_v[TH1].tr.store((float)s_introG * lv * q); g_v[THB].tl.store((float)s_introG * bv * q); g_v[THB].tr.store((float)s_introG * bv * q); } }   /* DEV956: the intro thunder is cut after INTRO THUNDER LENGTH with a 1.2 s fade */
    g_menuFlash = flash_curve(now - s_flash) * s_flashAmt;
    { const double th = now - s_soundAt; if (s_soundAt > 0.0 && th >= 0.0 && th < 2.6 && g_bassVol > 1.f) { static double lt = 0.0; if (now - lt > 0.012) { lt = now; const float a = fminf(1.f, 0.95f * expf((float)-th / 0.9f) * (0.65f + 0.35f * sinf((float)th * 58.f)) * g_bassVol * 0.01f); if (a > 0.04f) { host_haptic_tick(0, 16.f, a); host_haptic_tick(1, 16.f, a); } } } }   /* DEV956: the thunder shakes the body */
}
}  // namespace menu_rain
float g_fireMenuOn1296 = 1.f;   /* MPVR_FIRE_MENU_1353: on again */   /* MPVR_FIRE_MENU_SET_1296: 0 = the fireplace menu hidden (SETTINGS > PLAYER > FIREPLACE MENU) */
float g_fireMenu1196 = 1.f;   /* MPVR_FIRE_MENU_HIDE_1196 */ float g_fireBoost1195 = 1.f;   /* MPVR_FIRE_LOGS_1195: 1 = the fire alone, more with logs on it */
static void hearth1195(const float* h, float yaw, const char* root) {   /* MPVR_FIRE_SOUND_1195: the crackling comes from the fire itself: the direction (time + shade between the ears), the distance, duller behind the head, far away and on the upper floor */
    using namespace molsnd; ensure(root); if (!g_ready.load()) return; const float d[3] = {1.15f - h[0], -1.25f - h[1], -8.62f - h[2]}; const float dh = sqrtf(d[0] * d[0] + d[2] * d[2]), r = sqrtf(dh * dh + d[1] * d[1]);
    const float fx = -sinf(yaw), fz = -cosf(yaw), rx = cosf(yaw), rz = -sinf(yaw), near = fminf(1.f, dh / 0.5f), ux = dh > 0.01f ? d[0] / dh * near : 0.f, uz = dh > 0.01f ? d[2] / dh * near : 0.f; const float el = r > 0.01f ? dh / r : 0.f, p = (ux * rx + uz * rz) * el, back = fmaxf(0.f, -(ux * fx + uz * fz)) * el;
    const bool up = h[1] > 1.2f; const bool wall = h[0] < -5.2f || h[2] > 2.9f; float g = 1.15f / (1.f + 0.11f * r * r) * (0.75f + 0.45f * fminf(1.6f, g_fireBoost1195 - 1.f)); if (up) g *= 0.40f; if (wall) g *= 0.55f;
    g_hearthSeen.store(ms_now()); g_backNow = fminf(1.f, 0.75f * back + 0.035f * r + (up ? 0.6f : 0.f) + (wall ? 0.45f : 0.f)); pan(HEARTH, fmaxf(-1.f, fminf(1.f, p))); pan(HEARTH2, fmaxf(-1.f, fminf(1.f, p))); g_backNow = 0.f;
    { const float g2 = g * fminf(1.f, fmaxf(0.f, g_fireBoost1195 - 1.f) * 1.1f); static float was2; if (was2 <= 0.02f && g2 > 0.02f) g_v[HEARTH2].restart.store(true); was2 = g2; gains(HEARTH2, g2 * sqrtf(1.f - 0.62f * p), g2 * sqrtf(1.f + 0.62f * p)); }   /* MPVR_FIRE_BLAZE_1196: wood on the fire: a second crackle in the same place */
    gains(HEARTH, g * sqrtf(1.f - 0.62f * p) * 0.9f, g * sqrtf(1.f + 0.62f * p) * 0.9f); g_v[HEARTH].cmd.store(1);
    static double lt; const double t = ms_now() * 0.001; if (t - lt > 20.0) { lt = t; LOG("MPVR_FIRE_SOUND_1195: the fireplace %.1f m away, side %.2f (-1 left, 1 right), behind %.2f, loudness %.2f, the fire x%.2f, clip %d samples", r, p, back, g, g_fireBoost1195, (int)g_v[HEARTH].pcm.size()); } }
void menu_rain_tick(const float* h, float yaw, const char* root) { hearth1195(h, yaw, root); menu_rain::tick(h, yaw, root); }   // DEV952: global, called from cinemenu_scene.h
void menu_audio_prewarm(const char* root) { molsnd::ensure(root); }   /* DEV955: called while the mode choice is on screen */

/* DEV1002: the sound of the mode choice */
void intro_audio(const char* root, float rainG, float droneG, int thunder) { using namespace molsnd; ensure(root); if (!g_ready.load()) return; g_backNow = 0.f; pan(INTRO_R, 0.f); pan(INTRO_D, 0.f); gains(INTRO_R, rainG, rainG); gains(INTRO_D, droneG, droneG); if (rainG > 0.f || droneG > 0.f) { g_introSeen1023.store(ms_now()); g_v[INTRO_R].cmd.store(1); g_v[INTRO_D].cmd.store(1); } if (thunder > 0) { const int k = thunder == 1 ? TH1 : TH2; const float g = thunder == 1 ? 0.9f : 0.45f; pan(k, 0.f); clip(k, g, g); if (thunder == 1) { pan(THB, 0.f); clip(THB, 0.9f, 0.9f); } } }
void intro_audio_stop() { using namespace molsnd; stop(INTRO_R); stop(INTRO_D); }
