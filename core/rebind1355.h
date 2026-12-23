/* MPVR_REBIND_1355 (the user: "the player can set the controls completely, so the players on the Steam Frame can rebind them"). One place for the whole game: the controller is read here (core/main.cpp
   sync_input), so the house, the menus and the game see the same buttons. 13 functions of the game, each with a set of real buttons (the defaults = exactly the old layout). A capture: the next button
   pressed becomes the function's; the function that loses its last button gets the old one (a swap), so nothing is ever left without a button. What is held when a capture begins stays held (the book, a
   weapon); a new press is hidden from the game until it is let go. Both sticks pressed in + both triggers for 3 s = the defaults (the real buttons, whatever the mapping). */
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
namespace rb1355 {
enum { F_A, F_B, F_X, F_Y, F_MENU, F_L3, F_R3, F_LG, F_RG, F_LT, F_RT, F_TL, F_TR, NF };
enum { P_A, P_B, P_X, P_Y, P_MENU, P_L3, P_R3, P_LG, P_RG, P_LT, P_RT, P_TL, P_TR, P_DU, P_DD, P_DL, P_DR, P_RX, P_RY, P_VIEW, P_RMENU, P_LB, P_RB, NP };
#define RB(x) (1u << rb1355::x)
static const uint32_t kDef[NF] = {RB(P_A) | RB(P_RX), RB(P_B) | RB(P_RY), RB(P_X) | RB(P_DD) | RB(P_DL), RB(P_Y) | RB(P_DU) | RB(P_DR), RB(P_MENU) | RB(P_VIEW) | RB(P_RMENU), RB(P_L3), RB(P_R3), RB(P_LG), RB(P_RG), RB(P_LT), RB(P_RT), RB(P_TL), RB(P_TR)};
static const uint32_t kTouch = (1u << 13) - 1u, kFrame = ((1u << NP) - 1u) & ~(RB(P_X) | RB(P_Y) | RB(P_MENU)), kRests = RB(P_TL) | RB(P_TR);
/* the labels: 0..NP-1 one button, then the default pairs of the Frame, then the states (make_board.py reads this list: keep the marks) */
/*LAB*/ static const char* const kLab[] = {"A", "B", "X", "Y", "MENU (LEFT)", "LEFT STICK CLICK", "RIGHT STICK CLICK", "LEFT GRIP", "RIGHT GRIP", "LEFT TRIGGER", "RIGHT TRIGGER", "LEFT THUMB TOUCH", "RIGHT THUMB TOUCH", "D-PAD UP", "D-PAD DOWN", "D-PAD LEFT", "D-PAD RIGHT", "X (RIGHT)", "Y (RIGHT)", "VIEW (LEFT)", "MENU (RIGHT)", "LEFT BUMPER", "RIGHT BUMPER", "A OR X", "B OR Y", "D-PAD DOWN, LEFT", "D-PAD UP, RIGHT", "VIEW OR MENU", "PRESS A BUTTON...", "NOT SET"}; /*LAB*/
enum { L_PAIR = NP, L_PRESS = NP + 5, L_NONE = NP + 6 };
/*FUN*/ static const char* const kFun[NF] = {"A: MAGAZINE, CONFIRM", "B: BULLET TIME, BACK", "X: MAGAZINE, USE", "Y: ACTION", "MENU: PAUSE, SAVE, LOAD", "L3: JUMP", "R3: CROUCH", "LEFT GRIP: TAKE, HOLD", "RIGHT GRIP: TAKE, HOLD", "LEFT TRIGGER: FIRE, USE", "RIGHT TRIGGER: FIRE, USE", "LEFT THUMB: SPIN, SWITCH", "RIGHT THUMB: SPIN, SWITCH"}; /*FUN*/
static uint32_t s_m2[2][NF], s_down, s_base, s_hide; static bool s_init, s_swap, s_frame;
#define s_map (s_m2[s_frame ? 1 : 0])   /* the Touch and the Steam Frame controllers have their own sets: a set made on one never leaves a function of the other without a button */
static int s_cap = -1, s_ver = 1, s_done; static double s_capT, s_resT = -1.0; static char s_path[640];
static uint32_t have() { return s_frame ? kFrame : kTouch; }
static void init() { if (!s_init) { s_init = true; memcpy(s_m2[0], kDef, sizeof kDef); memcpy(s_m2[1], kDef, sizeof kDef); } }
static void save() { if (!s_path[0]) return; FILE* f = fopen(s_path, "w"); if (!f) { LOG("MPVR_REBIND_1355: cannot write %s", s_path); return; } fprintf(f, "v1 %d", s_swap ? 1 : 0); for (int i = 0; i < 2 * NF; i++) fprintf(f, " %x", s_m2[i / NF][i % NF]); fputc('\n', f); fclose(f); }
static int label(int f) { init(); if (f < 0 || f >= NF) return L_NONE; if (s_cap == f) return L_PRESS; const uint32_t m = s_map[f] & have(); if (!m) return L_NONE;
    static const uint32_t pr[5] = {RB(P_A) | RB(P_RX), RB(P_B) | RB(P_RY), RB(P_DD) | RB(P_DL), RB(P_DU) | RB(P_DR), RB(P_VIEW) | RB(P_RMENU)}; for (int i = 0; i < 5; i++) if (m == pr[i]) return L_PAIR + i;
    for (int i = 0; i < NP; i++) if (m & (1u << i)) return i; return L_NONE; }
static void log_all(const char* why) { char b[900]; int n = 0; for (int i = 0; i < NF; i++) n += snprintf(b + n, sizeof b - (size_t)n, "%s[%s]=%s", i ? " " : "", kFun[i], kLab[label(i)]); LOG("MPVR_REBIND_1355: %s (%s controllers, sticks %s): %s", why, s_frame ? "Steam Frame" : "Touch", s_swap ? "swapped" : "normal", b); }
/* f takes the buttons `take`; a function left without one gets: its own default when free, else what f had, else any free button (never a thumb touch: it would fire by itself); when nothing is free, f gives the button back unless it has only that one */
static void give(int f, uint32_t take) { init(); const uint32_t old = s_map[f], hv = have(); s_map[f] = take;
    for (int g = 0; g < NF; g++) { if (g == f || !(s_map[g] & take)) continue; const uint32_t lost = s_map[g] & take & hv; s_map[g] &= ~take; if ((s_map[g] & hv) || !lost) continue;
        uint32_t used = 0; for (int k = 0; k < NF; k++) used |= s_map[k]; const uint32_t fr = hv & ~used & (g >= F_TL ? ~0u : ~kRests); uint32_t c = kDef[g] & fr; if (!c) c = old & fr; if (!c) c = fr & (0u - fr);
        if (!c && (s_map[f] & hv & ~lost)) { c = lost; s_map[f] &= ~lost; } s_map[g] |= c; }
    for (int g = 0; g < NF; g++) if (!(s_map[g] & hv)) { uint32_t used = 0; for (int k = 0; k < NF; k++) used |= s_map[k]; const uint32_t fr = hv & ~used & (g >= F_TL ? ~0u : ~kRests), c = kDef[g] & fr; s_map[g] |= c ? c : fr & (0u - fr); } }   /* one left empty before: a button is free again */
static void bind(int f, int p) { give(f, 1u << p); }
static void reset(int f) { init(); if (f < 0) { memcpy(s_map, kDef, sizeof kDef); s_swap = false; return; } give(f, kDef[f]); }
/* one frame: raw = the real buttons 0..1, out = the functions 0..1 */
static void step(const float* raw, bool frame, double t, float* out) {
    init(); if (frame != s_frame) { s_frame = frame; s_ver++; log_all("the controllers changed"); }
    uint32_t now = 0; for (int i = 0; i < NP; i++) { const bool was = (s_down >> i) & 1u; if (raw[i] > (was ? 0.25f : 0.6f)) now |= 1u << i; } now &= have(); s_down = now;
    for (int i = 0; i < NP; i++) if (((s_hide >> i) & 1u) && raw[i] < 0.1f) s_hide &= ~(1u << i);
    { const uint32_t c = RB(P_L3) | RB(P_R3) | RB(P_LT) | RB(P_RT); if ((now & c) != c || s_cap >= 0) s_resT = -1.0; else if (s_resT < 0.0) s_resT = t; else if (s_resT < 1e8 && t - s_resT > 3.0) { s_resT = 1e9; reset(-1); save(); s_ver++; s_done = 2; s_hide |= now; log_all("both sticks + both triggers held: THE DEFAULTS"); } }
    if (s_cap >= 0) { s_base &= now; const uint32_t nw = now & ~s_base & ~kRests & ~s_hide; if (s_capT < 0.0) s_capT = t;
        if (nw) { int p = 0; while (!((nw >> p) & 1u)) p++; const int f = s_cap; s_cap = -1; s_hide |= now & ~s_base; bind(f, p); save(); s_ver++; s_done = 1; char b[128]; snprintf(b, sizeof b, "%s is now %s", kFun[f], kLab[p]); log_all(b); }
        else if (t - s_capT > 8.0) { LOG("MPVR_REBIND_1355: no button in 8 s: %s stays", kFun[s_cap]); s_cap = -1; s_ver++; }
        for (int i = 0; i < NP; i++) if (!((s_base >> i) & 1u) && !((kRests >> i) & 1u) && raw[i] > 0.1f) s_hide |= s_cap >= 0 && !((now >> i) & 1u) ? 0u : 1u << i; }
    const uint32_t hv = have() & ~s_hide; const bool cap = s_cap >= 0;
    for (int f = 0; f < NF; f++) { float v = 0.f; const uint32_t m = s_map[f] & hv; for (int i = 0; i < NP; i++) if ((m >> i) & 1u) { if (cap && !((s_base >> i) & 1u)) continue; if (raw[i] > v) v = raw[i]; } out[f] = v; } }
}
void rebind_load1355(const char* path) { using namespace rb1355; init(); snprintf(s_path, sizeof s_path, "%s", path); FILE* f = fopen(path, "r"); int sw = 0; uint32_t m[2 * NF]; bool ok = false;
    if (f) { ok = fscanf(f, "v1 %d", &sw) == 1; for (int i = 0; ok && i < 2 * NF; i++) { ok = fscanf(f, "%x", &m[i]) == 1 && m[i] < (1u << NP); } fclose(f); if (ok) { memcpy(s_m2, m, sizeof s_m2); s_swap = sw != 0; } }
    s_ver++; log_all(ok ? "the player's controls loaded" : f ? "the file is damaged: the defaults" : "the defaults"); }
int rebind_ver1355() { return rb1355::s_ver; }
int rebind_cap1355() { return rb1355::s_cap; }
int rebind_lab1355(int f) { return rb1355::label(f); }
const char* rebind_name1355(int l) { return l >= 0 && l <= rb1355::L_NONE ? rb1355::kLab[l] : ""; }
const char* rebind_func1355(int f) { return f >= 0 && f < rb1355::NF ? rb1355::kFun[f] : ""; }
void rebind_start1355(int f) { using namespace rb1355; init(); if (f < 0 || f >= NF) return; s_cap = f; s_capT = -1.0; s_base = s_down; s_ver++; LOG("MPVR_REBIND_1355: %s: waiting for a button (held now %x)", kFun[f], s_base); }
void rebind_reset1355(int f) { using namespace rb1355; s_cap = -1; reset(f); save(); s_ver++; log_all(f < 0 ? "RESET ALL: the defaults" : "one function back to its default"); }
bool rebind_swap1355(int set) { using namespace rb1355; init(); if (set >= 0 && (set != 0) != s_swap) { s_swap = set != 0; save(); s_ver++; log_all("the sticks changed"); } return s_swap; }
