/* RELEASE 1338 MPVR_TV_1338: the page on the television: everything of the book on the table on ONE page that scrolls (PART I + its chapters, PART II, PART III, the game's own menu, the settings).
   Only the page and its logic: what it shows / does comes from the x_...() functions (tv1338.h in the game, the test on the PC). Pixels 1024 x 600, y down. */
#pragma once
namespace tv1338 {
static const int kW = 1024, kH = 600, kRow = 49, kTop = 64, kVis = 10;
enum { M_LIST, M_DETAIL, M_GAME, M_SETS }; enum { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_BACK };
enum { T_HEAD, T_CH, T_RESUME, T_LOAD, T_SAVE, T_SETS, T_KC };   /* T_KC: MPVR_TV_IDLE_1352: the videos on / off */
struct It { int t, i; };
struct Vi { int n = 0, sel = 0, state = 0; bool has[3] = {false, false, false}; };   /* the recorded firefights of a chapter; state 0 none marked, 1 not recorded, 2 recorded */
/* what the game gives */
static bool x_open(int m); static bool x_done(int m); static bool x_paused(); static int x_next(); static bool x_start(int m); static void x_resume(); static bool x_pick(const char* key); static const cinemenu_bridge::Page& x_page(); static bool x_req(int row, int act);
static void x_vid(int m, int sel, Vi* v); static void x_replay(); static void x_delete(); static int x_sp(); static int x_srows(); static int x_sopts(int r); static int x_sval(int r); static void x_sact(int tg); static double x_t(); static bool x_kc(); static void x_kcset(); static bool s_idle1352;   /* s_idle1352: nobody holds the remote and a video fills the glass */
static void d_rect(float x0, float y0, float x1, float y1, float r, float g, float b, float a); static float d_text(const char* s, float x, float y, float h, bool bright, float op, int align, float w);   /* h = the letter cell's height; align 0 left, 1 centre in w, 2 right in w; returns the width */

static int s_mode = M_LIST, s_sel = -1, s_btn, s_gsel, s_sr = -1, s_sk, s_vsel = -1, s_vm = -1; static bool s_dirty = true; static int s_pausedWas; static Vi s_vi; static uintptr_t s_pid; static int s_pn = -1;
static const char* s_want; static double s_wantT = -99.0, s_enterT = -99.0, s_armT = -99.0, s_msgT = -99.0; static int s_armB = -1; static char s_msg[64]; static double s_selT;
static void msg(const char* m) { snprintf(s_msg, sizeof s_msg, "%s", m); s_msgT = x_t(); s_dirty = true; }
static int resume_k() { const int m = x_next(); return m >= 0 ? 2 + m : x_paused() ? 1 : 0; }   /* 1339: after a finished chapter RESUME = the next chapter */
static int items(It* o) { int n = 0; auto put = [&](int t, int i) { o[n].t = t; o[n].i = i; n++; };
    if (resume_k()) put(T_RESUME, 0); put(T_LOAD, 0); if (x_paused()) put(T_SAVE, 0); put(T_SETS, 0); put(T_KC, 0);
    int part = 0; for (int m = 0; m < (int)kMissionCount; m++) { if (kMissions[m].part != part) { part = kMissions[m].part; put(T_HEAD, part); } put(T_CH, m); } return n; }
static const int kMaxIt = 48;
static const char* ch_name(int m) { const char* c = strstr(kMissions[m].label, ", "); return c ? c + 2 : kMissions[m].label; }
static int cur_mission() { It it[kMaxIt]; const int n = items(it); return s_sel >= 0 && s_sel < n && it[s_sel].t == T_CH ? it[s_sel].i : -1; }
static void vid_refresh() { const int m = cur_mission(); if (m != s_vm) { s_vm = m; s_vsel = -1; } s_vi = Vi(); if (m >= 0) { x_vid(m, s_vsel, &s_vi); s_vsel = s_vi.sel; } }
static void home() {   /* the house opened: a paused game = RESUME, else the chapter to play next */
    It it[kMaxIt]; const int n = items(it); s_mode = M_LIST; s_btn = 0; s_want = nullptr; s_sel = 0; s_pausedWas = resume_k();
    if (!s_pausedWas) { int last = -1; for (int k = 0; k < n; k++) if (it[k].t == T_CH && x_open(it[k].i)) { last = k; if (!x_done(it[k].i)) break; } if (last >= 0) s_sel = last; }
    s_vm = -2; vid_refresh(); s_selT = x_t(); s_dirty = true; }
/* the buttons of a chapter: 0 START, 1 the firefight, 2 REPLAY, 3 DELETE */
static int btns(int* b) { int n = 0; b[n++] = 0; if (s_vi.n >= 2) b[n++] = 1; if (s_vi.state == 2) { b[n++] = 2; b[n++] = 3; } return n; }
static int set_k(int r) { const int v = x_sval(r), n = x_sopts(r); if (x_sp() == 1 && (r == 1 || r == 2)) return 3; return v >= 0 && v < n ? v : 0; }   /* the two sliders: -10 / +10 */
static int set_target() { return s_mode != M_SETS ? -1 : s_sr < 0 ? 1000 + (x_sp() == 8 ? 2 : x_sp() > 6 ? 6 : x_sp()) : s_sr * 10 + s_sk; }
static void game_open(const char* key) { s_mode = M_GAME; s_want = key; s_wantT = s_enterT = x_t(); s_gsel = 0; s_pn = -1; s_dirty = true; }
/* returns 0 nothing, 1 moved, 2 done something, 3 refused */
static int key(int k) {
    It it[kMaxIt]; const int n = items(it); const double t = x_t(); s_dirty = true; if (s_sel < 0 || s_sel >= n) home();
    if (s_mode == M_LIST) {
        if (k == K_UP || k == K_DOWN) { const int d = k == K_UP ? -1 : 1; int q = s_sel + d; while (q >= 0 && q < n && it[q].t == T_HEAD) q += d; if (q < 0 || q >= n) return 0; s_sel = q; s_btn = 0; s_armB = -1; s_selT = t; vid_refresh(); return 1; }
        if (k != K_OK && !(k == K_RIGHT && it[s_sel].t == T_CH)) return 0;
        switch (it[s_sel].t) {
            case T_CH: if (!x_open(it[s_sel].i)) { msg("FINISH THE CHAPTER BEFORE IT FIRST"); return 3; } s_mode = M_DETAIL; s_btn = 0; s_armB = -1; vid_refresh(); return 2;
            case T_RESUME: x_resume(); if (x_next() >= 0) msg("STARTING..."); return 2; case T_LOAD: game_open("load"); return 2; case T_SAVE: game_open("save"); return 2;
            case T_KC: x_kcset(); msg(x_kc() ? "THE VIDEOS PLAY BY THEMSELVES" : "THE VIDEOS ARE OFF"); return 2;
            case T_SETS: s_mode = M_SETS; s_sr = -1; s_sk = 0; return 2; } return 0; }
    if (s_mode == M_DETAIL) { int b[4]; const int nb = btns(b), m = cur_mission(); if (s_btn >= nb) s_btn = nb - 1; if (m < 0) { s_mode = M_LIST; return 0; }
        if (k == K_BACK) { s_mode = M_LIST; s_armB = -1; return 2; }
        if (k == K_UP || k == K_DOWN) { const int q = s_btn + (k == K_UP ? -1 : 1); if (q < 0 || q >= nb) return 0; s_btn = q; s_armB = -1; return 1; }
        if (b[s_btn] == 1) { if (k == K_LEFT || k == K_RIGHT || k == K_OK) { s_vsel = (s_vi.sel + (k == K_LEFT ? s_vi.n - 1 : 1)) % s_vi.n; vid_refresh(); s_selT = t - 5.0; return 1; } return 0; }
        if (k == K_LEFT) { s_mode = M_LIST; s_armB = -1; return 2; } if (k != K_OK) return 0;
        const bool armed = s_armB == b[s_btn] && t - s_armT < 5.0;
        if (b[s_btn] == 0) { if (x_paused() && !armed) { s_armB = 0; s_armT = t; return 2; } s_armB = -1; if (!x_start(m)) { msg("THIS CHAPTER IS NOT AVAILABLE"); return 3; } msg("STARTING..."); return 2; }
        if (b[s_btn] == 2) { x_replay(); return 2; }
        if (!armed) { s_armB = 3; s_armT = t; return 2; } s_armB = -1; x_delete(); vid_refresh(); s_btn = 0; msg("VIDEO DELETED"); return 2; }
    if (s_mode == M_GAME) { const auto& p = x_page(); if (p.root || s_want) { if (k == K_BACK) { s_mode = M_LIST; s_want = nullptr; return 2; } return 0; }
        if (k == K_BACK) { x_req(0, cinemenu_bridge::Back); return 2; }
        if (k == K_UP || k == K_DOWN) { const int d = k == K_UP ? -1 : 1; int q = s_gsel + d; while (q >= 0 && q < p.count && !p.rows[q].enabled) q += d; if (q < 0 || q >= p.count) return 0; s_gsel = q; return 1; }
        if (s_gsel < 0 || s_gsel >= p.count) return 0; if (!p.rows[s_gsel].enabled) return 3; return x_req(s_gsel, k == K_LEFT ? cinemenu_bridge::Left : k == K_RIGHT ? cinemenu_bridge::Right : cinemenu_bridge::Select) ? 2 : 3; }
    const int rows = x_srows(); if (s_sr >= rows) s_sr = rows - 1;   /* M_SETS */
    if (k == K_BACK) { if (x_sp() > 6) { x_sact(x_sp() == 8 ? 1002 : 1006); s_sr = -1; return 2; } s_mode = M_LIST; return 2; }
    if (k == K_UP) { if (s_sr < 0) return 0; s_sr--; if (s_sr >= 0) s_sk = set_k(s_sr); return 1; }
    if (k == K_DOWN) { if (s_sr + 1 >= rows) return 0; s_sr++; s_sk = set_k(s_sr); return 1; }
    if (s_sr < 0) { if (k == K_OK) { s_sr = 0; s_sk = set_k(0); return 1; } const int p = (x_sp() == 8 ? 2 : x_sp() > 6 ? 6 : x_sp()) + (k == K_LEFT ? -1 : 1); if (p < 0 || p > 6) return 0; x_sact(1000 + p); return 1; }
    const bool sl = x_sp() == 1 && (s_sr == 1 || s_sr == 2);
    if (k == K_LEFT || k == K_RIGHT) { if (sl) { s_sk = k == K_LEFT ? 1 : 3; return 1; } const int q = s_sk + (k == K_LEFT ? -1 : 1); if (q < 0 || q >= x_sopts(s_sr)) return 0; s_sk = q; return 1; }
    { const int p0 = x_sp(); x_sact(s_sr * 10 + s_sk); if (x_sp() != p0) { s_sr = -1; s_sk = 0; } else if (x_sval(s_sr) >= 0 && !sl) s_sk = set_k(s_sr); } return 2; }
/* once a frame */
static void tick() {
    const double t = x_t(); const int pz = resume_k(); if (s_sel < 0 || pz != s_pausedWas) home();
    if (s_mode == M_GAME) { const auto& p = x_page();
        if (s_want && t - s_wantT > 0.45) { if (p.root) { const char* w = s_want; s_want = nullptr; s_enterT = t; if (!x_pick(w)) { s_mode = M_LIST; msg("NOT AVAILABLE NOW"); } } else { x_req(0, cinemenu_bridge::Back); } s_wantT = t; if (t - s_enterT > 6.0) { s_want = nullptr; s_mode = M_LIST; } }
        else if (!s_want && p.root && t - s_enterT > 1.2) { s_mode = M_LIST; s_dirty = true; }
        if (p.identity != s_pid || p.count != s_pn) { s_pid = p.identity; s_pn = p.count; s_gsel = 0; while (s_gsel < p.count - 1 && !p.rows[s_gsel].enabled) s_gsel++; s_dirty = true; } if (!p.root) s_enterT = t; }
    if (s_armB >= 0 && t - s_armT >= 5.0) { s_armB = -1; s_dirty = true; }
    if (s_msg[0] && t - s_msgT > 3.0) { s_msg[0] = 0; s_dirty = true; } }

static const float kVid[4] = {584.f, 146.f, 1000.f, 406.f}, kIdle1352[4] = {96.f, 20.f, 928.f, 540.f};
static void row_bg(float x0, float y, float x1, float h, bool sel, bool focus) { if (!sel) return; if (focus) { d_rect(x0, y, x1, y + h, 0.52f, 0.045f, 0.035f, 1.f); d_rect(x0, y, x0 + 5, y + h, 1.f, 0.72f, 0.35f, 1.f); } else d_rect(x0, y, x1, y + h, 0.20f, 0.06f, 0.055f, 1.f); }
static void render(int hand) {   /* hand: -1 nobody holds the remote, 0 left, 1 right */
    d_rect(0, 0, kW, kH, 0.030f, 0.032f, 0.042f, 1.f); d_rect(0, 0, kW, 56, 0.075f, 0.018f, 0.018f, 1.f); d_rect(0, 56, kW, 58, 0.50f, 0.05f, 0.04f, 1.f); d_rect(0, 560, kW, kH, 0.055f, 0.055f, 0.065f, 1.f);
    const char* ok = hand == 0 ? "X" : "A"; const char* bk = hand == 0 ? "Y" : "B"; char h[96];
    if (s_msg[0]) snprintf(h, sizeof h, "%s", s_msg); else if (hand < 0) snprintf(h, sizeof h, "TAKE THE REMOTE FROM YOUR BELT (THE MIDDLE HOLSTER)"); else if (s_mode == M_SETS) snprintf(h, sizeof h, "STICK: CHOOSE    %s: SET    %s: BACK", ok, bk); else snprintf(h, sizeof h, "STICK: MOVE    %s: OK    %s: BACK", ok, bk);
    d_text(h, 0, 566, 30, s_msg[0] || hand < 0, 0.95f, 1, kW);
    if (s_idle1352 && hand < 0) { d_rect(0, 0, kW, 560, 0.006f, 0.006f, 0.008f, 1.f); return; }
    if (s_mode == M_SETS) { d_text("SETTINGS", 24, 8, 42, true, 1.f, 0, 0); return; }
    if (s_mode == M_GAME) { const auto& p = x_page(); d_text(p.root || s_want ? "GAME MENU" : p.heading, 24, 8, 42, true, 1.f, 0, 0);
        if (p.root || s_want) { d_text("ONE MOMENT...", 0, 280, 40, false, 0.8f, 1, kW); return; }
        int f = s_gsel - kVis / 2; if (f > p.count - kVis) f = p.count - kVis; if (f < 0) f = 0;
        for (int i = f; i < p.count && i < f + kVis; i++) { const float y = kTop + (i - f) * (float)kRow; row_bg(24, y, 1000, kRow - 3, i == s_gsel, true); d_text(p.rows[i].label, 44, y + 3, 40, p.rows[i].enabled, p.rows[i].enabled ? 1.f : 0.4f, 0, 0); }
        if (p.count > kVis) { const float a = 490.f / p.count; d_rect(1008, kTop, 1014, kTop + 490, 0.13f, 0.13f, 0.15f, 1.f); d_rect(1008, kTop + a * f, 1014, kTop + a * (f + kVis), 0.6f, 0.2f, 0.15f, 1.f); } return; }
    d_text("MAX PAYNE", 24, 8, 42, true, 1.f, 0, 0); if (x_paused()) d_text("GAME PAUSED", 700, 14, 30, false, 0.9f, 2, 300);
    It it[kMaxIt]; const int n = items(it); int f = s_sel - kVis / 2 + 1; if (f > n - kVis) f = n - kVis; if (f < 0) f = 0;
    static const char* const pn[4] = {"", "PART I", "PART II", "PART III"}; const char* const nm[7] = {"", "", "RESUME GAME", "LOAD GAME", "SAVE GAME", "SETTINGS", x_kc() ? "KILLCAM VIDEO: ON" : "KILLCAM VIDEO: OFF"};
    for (int i = f; i < n && i < f + kVis; i++) { const float y = kTop + (i - f) * (float)kRow; const It& q = it[i];
        if (q.t == T_HEAD) { d_text(pn[q.i], 24, y + 5, 36, true, 0.95f, 0, 0); d_rect(24, y + kRow - 6, 552, y + kRow - 4, 0.50f, 0.10f, 0.07f, 1.f); continue; }
        row_bg(24, y, 552, kRow - 3, i == s_sel, s_mode == M_LIST); const bool op = q.t != T_CH || x_open(q.i);
        char rn[64]; if (q.t == T_RESUME && x_next() >= 0) snprintf(rn, sizeof rn, "RESUME: %s", ch_name(x_next())); else snprintf(rn, sizeof rn, "%s", nm[q.t]);
        d_text(q.t == T_CH ? ch_name(q.i) : rn, q.t == T_CH ? 60 : 40, y + 3, 40, op, op ? 1.f : 0.38f, 0, 0);
        if (q.t == T_CH && (x_done(q.i) || !op)) d_text(op ? "DONE" : "LOCKED", 400, y + 10, 26, false, op ? 0.85f : 0.45f, 2, 140); }
    { const float a = 490.f / n; d_rect(560, kTop, 566, kTop + 490, 0.13f, 0.13f, 0.15f, 1.f); d_rect(560, kTop + a * f, 566, kTop + a * (f + kVis), 0.6f, 0.2f, 0.15f, 1.f); }
    const int t = it[s_sel].t, m = t == T_CH ? it[s_sel].i : -1;
    if (m < 0) { const bool nx = x_next() >= 0; const char* const d1[7] = {"", "", nx ? "TAKE YOUR WEAPONS" : "BACK TO YOUR", "YOUR SAVED", "SAVE WHERE", "GRAPHICS, COMFORT,", "YOUR FIREFIGHTS PLAY"}; const char* const d2[7] = {"", "", nx ? "FIRST, THEN PRESS OK" : "PAUSED GAME", "GAMES", "YOU ARE NOW", "SOUND AND THE REST", "HERE.  OFF = FASTER"};
        d_text(nm[t], 584, 76, 44, true, 1.f, 0, 0); d_text(d1[t], 584, 150, 34, false, 0.85f, 0, 0); d_text(d2[t], 584, 192, 34, false, 0.85f, 0, 0); return; }
    const bool op = x_open(m); d_text(ch_name(m), 584, 64, 44, true, 1.f, 0, 0); { char b[64]; snprintf(b, sizeof b, "%s, %s", pn[kMissions[m].part], x_done(m) ? "COMPLETED" : op ? "AVAILABLE" : "LOCKED"); d_text(b, 584, 110, 30, op, 0.85f, 0, 0); }
    d_rect(kVid[0] - 2, kVid[1] - 2, kVid[2] + 2, kVid[3] + 2, 0.30f, 0.26f, 0.20f, 1.f); d_rect(kVid[0], kVid[1], kVid[2], kVid[3], 0.008f, 0.008f, 0.010f, 1.f);
    if (!op) { d_text("LOCKED", kVid[0], 236, 40, false, 0.6f, 1, 416); return; }
    d_text(s_vi.state == 2 ? "YOUR FIREFIGHT" : s_vi.state == 1 ? "FIREFIGHT NOT" : "NO FIREFIGHT", kVid[0], 226, 32, false, 0.6f, 1, 416); d_text(s_vi.state == 2 ? "" : s_vi.state == 1 ? "RECORDED YET" : "IN THIS CHAPTER", kVid[0], 262, 32, false, 0.6f, 1, 416);
    int b[4]; const int nb = btns(b);
    for (int i = 0; i < nb; i++) { const float y = 414 + i * 36.f; const bool foc = s_mode == M_DETAIL && i == s_btn; d_rect(584, y, 1000, y + 33, 0.10f, 0.09f, 0.09f, 1.f); row_bg(584, y, 1000, 33, foc, true); char l[64];
        if (b[i] == 0) snprintf(l, sizeof l, "%s", s_armB == 0 ? "LEAVE YOUR GAME? PRESS AGAIN" : x_paused() ? "START THIS CHAPTER" : "START"); else if (b[i] == 1) snprintf(l, sizeof l, "<  FIGHT %d OF %d  >", s_vi.sel + 1, s_vi.n); else snprintf(l, sizeof l, "%s", b[i] == 2 ? "REPLAY VIDEO" : s_armB == 3 ? "DELETE? PRESS AGAIN" : "DELETE VIDEO");
        d_text(l, 584, y + 2, 29, foc || b[i] == 0, foc ? 1.f : 0.8f, 1, 416); } }
}   // namespace tv1338
