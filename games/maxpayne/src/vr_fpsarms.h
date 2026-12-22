#include <string>
bool bundle_asset1227(const char* name, std::string* out); void sword1227_fist_restore(const char* t);   /* MPVR_FINGER_WINDOW_1227 (global) */
int tv_key1338(int h); void tv_nudge1338(int h, bool turn, float wx, float wy, float fx, float fy, float dt); void tv_save1338();   /* MPVR_TV_1338 */
bool log_hand_g1195(int h); void log_nudge1196(int h, bool turn, float wx, float wy, float fx, float fy, float dt); void log_save1196();   /* MPVR_LOG_GRIP_1196 (logs1195.h) */
bool sword1210_hand_frame(int s, const float* O, const float* X, const float* Y, const float* Z, float (*out)[3]); void sword1210_fist(int s, const float* D, const float (*ho)[3], const float* const* hc); int sword1210_key(int h); void sword1210_nudge(int h, bool turn, float wx, float wy, float fx, float fy, float dt); void sword1210_save(); void sword1210_nudge2(int h, bool turn, float wx, float wy, float fx, float fy, float dt); void sword1210_save2();   /* MPVR_SWORD_GRIP_1210 */
#define FP_KEYS 110 /* MPVR_TV_1338: + 109 TV REMOTE */ /* MPVR_SWORD_GRIP_1210: + 107 NIGHTWALKER, 108 NIGHTWALKER OTHER HAND */ /* MPVR_LOG_GRIP_1196: + 106 FIREWOOD LOG */ /* MPVR_WARDROBE_GRIP_DEV1596: + 105 WARDROBE HANDLE */   /* MPVR_MOSSBERG_DEV1472: + 104 MOSSBERG 590A1 */   /* MPVR_MAG_PALM_SLOT_DEV1407: + 102 MOSIN CHARGER, 103 AKM MAGAZINE */   /* MPVR_GAME_MAG_OWN_DEV1406: + 98 GAME DEAGLE MAG, 99 GAME INGRAM MAG, 100 GAME COLT MAG, 101 GAME SNIPER MAG */   /* MPVR_GAME_PUMP_DEV1374: + 93 GAME PUMP, 94 GAME SAWED-OFF, 95 GAME M79, 96 GAME JACKHAMMER, 97 its handle (the forend) */   /* MPVR_GAME_INGRAM_DEV1373: + 87 / 88 GAME INGRAM (+ knob), 89 / 90 GAME COLT (+ handle), 91 / 92 GAME SNIPER (+ bolt) */   /* MPVR_GAME_DEAGLE_DEV1372: + 85 GAME DEAGLE, 86 its SLIDE (its magazine: the Deagle magazine's 16) */   /* MPVR_GAME_BERETTA_DEV1371: + 82 GAME BERETTA, 83 its MAGAZINE, 84 its SLIDE */   /* MPVR_PU_DEV1347: + 81 PU SCOPE */   /* MPVR_MOSIN_DEV1346: + 79 MOSIN, 80 MOSIN BOLT */   /* MPVR_WILDEY_DEV1324: + 76 WILDEY, 77 WILDEY MAGAZINE, 78 WILDEY SLIDE */   /* MPVR_STRIKER_DEV1311: + 75 DRUM SHOTGUN */   /* MPVR_DBL_DEV1299: + 73 DOUBLE BARREL, 74 its shells */   /* DEV1276: + 72 MARIACHI LID */   /* DEV1267: + 71 MARIACHI CASE */   /* MPVR_FP_KEYS_DEV1248: THE size of every finger / hand / foregrip / bend table and every key bound: a new key = this one number */
float* armory_muz_of(int r, int h); bool armory_akm_hand(int h);   /* DEV1210 (armory.h) */
bool armory_akm_hand(int h); float* armory_akm_cal();   /* DEV1200 (armory.h) */
void panel_set_title(const char* title);   /* DEV1195 (core/panel.h) */
bool armory_dbl_hand(int h); float* armory_dbl_cal(); float* armory_dbl_spin();   /* MPVR_DBL_DEV1299 */ bool armory_stk_hand(int h); float* armory_stk_cal();   /* MPVR_STRIKER_DEV1311 */ bool armory_wd_hand(int h); float* armory_wd_cal(); float* armory_wd_spin();   /* MPVR_WILDEY_DEV1324 */ bool armory_gb_hand(int h); float* armory_gb_cal(); float* armory_gb_spin();   /* MPVR_GAME_BERETTA_DEV1371 */ bool armory_gd_hand(int h); float* armory_gd_cal(); float* armory_gd_spin();   /* MPVR_GAME_DEAGLE_DEV1372 */ bool armory_gj_hand(int h); float* armory_gj_cal(); float* armory_gj_spin(); bool armory_gy_hand(int h); float* armory_gy_cal(); float* armory_gy_spin(); bool armory_gz_hand(int h); float* armory_gz_cal(); float* armory_gz_spin(); bool armory_gq_hand(int h); float* armory_gq_cal(); float* armory_gq_spin(); bool armory_msb_hand(int h); float* armory_msb_cal(); float* armory_msb_spin(); bool armory_gs_hand(int h); float* armory_gs_cal(); float* armory_gs_spin(); bool armory_gc_hand(int h); float* armory_gc_cal(); float* armory_gc_spin(); bool armory_gi_hand(int h); float* armory_gi_cal(); float* armory_gi_spin(); bool armory_mn_hand(int h); float* armory_mn_cal(); float* armory_mn_spin();   /* MPVR_MOSIN_DEV1346 */ extern double g_stkSeatT1313;   /* MPVR_STRIKER_SEAT_DEV1313 */ bool armory_flint_hand(int h); float* armory_flint_cal(); bool armory_rev_hand(int h); float* armory_rev_cal(); float* armory_rev_spin();   /* DEV1246 */   /* DEV1185 (armory.h) */
bool armory_anton_held(int h); float* armory_anton_cal();   /* DEV1170 (armory.h) */
#pragma once
#include <map>
#include <string>
#include <vector>
int magsys_hand_key_mv(int h);   /* DEV1088 (mirova_magsys.h) */ void magsys_rack_nudge1526(int h, bool turn, float wx, float wy, float fx, float fy, float dt); int magsys_rack_pose1528(); void magsys_rack_set_pose1528(int q); void magsys_rack_end1528(bool save); void magsys_rack_front1531(int a); bool magsys_rack_front_ok1531(); void magsys_rack_save1532(); void magsys_rack_load1532(int w); void magsys_rack_delete1532(); int magsys_rack_state1532(); const char* magsys_rack_msg1532(); int armory_case_hand_key(int h);   /* DEV1267 (armory.h) */ int armory_case_lid_key(int h);   /* DEV1276 */ extern bool g_hndCap; bool magsys_pump_off(int s, float* off);
bool armory_slide_hold(int h);   // DEV865 (armory.h)
void arms_cal_follow(HostHand* hh);   /* DEV972 (below) */
bool armory_front_drawn(int h, float* m); int armory_front_key(int h); extern float g_fhCal;   /* DEV977 (armory.h) */
// MPVR_FPS_ARMS_DEV399: VR BODY > HANDS MODEL = FPS ARMS: the "FREE FPS Arms" model (<root>/ragnarock/fpsarms_<512..4096>.mpskin, tools_ragnarock/
// fpsarms_import.py) skinned on the GPU instead of the original hands. The wrist follows the hand's own frame (the same place the original hand and the
// weapons use, two-hand hold included); the shoulder is estimated from the head (width / drop / back settings); the elbow comes from a two-bone IK
// (pole down and out); the fingers bend palm-ward: grip closes them around the weapon, the trigger closes the index finger. The watch and everything
// else of the hands stay as they are. Calibration: VR BODY rows (wrist offset cm, pitch / yaw / roll, shoulders, finger curl), saved with the settings.
#include <GLES3/gl3.h>
const char* lamp_fs1193(const char* fs); GLuint lamp_reg1193(GLuint p);   /* MPVR_HOUSE_LAMP_1193 (lamp1193.h) */
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <functional>
#include <algorithm>
extern float g_mbHand1035[2][12]; extern double g_mbHandT1035[2];   /* DEV1035 */
extern float g_mbCal[5], g_mbShow; extern uint64_t g_frame;   /* MPVR_MAXMENU_DEV1360 */
bool maxmenu_floor1361(const float* t, float* fy);   /* MPVR_MAXBODY_FIT_DEV1361 (game.cpp) */
int armory_held_type(int); int gun_hand_key(int);   /* MPVR_HUD_PLACE_1167 */
extern float g_slv1165[2][2][10]; extern double g_slvT1165[2][2];   /* MPVR_HUD_PATCH_1165: [0 house, 1 game][hand]: elbow, cuff, bend normal, stretch of the drawn sleeve (tracking space) */
extern float g_mbCubes, g_mbLatch1041[2][12]; void maxbody_points1041(int s, const float* xr, float* b, float* c);   /* DEV1041 */
extern float g_outfit1594; extern float g_gloves1546;   /* MPVR_GLOVES_DEV1546 */
extern float g_handsModel, g_armCal[6], g_armShoulder[3], g_armCurl, g_armShow;   // g_armShow: 0 full arms, 1 forearms + hands, 2 hands only (DEV402)   // settings.cpp (VR BODY rows)
extern double g_wdHoldT1596[2]; extern float g_wdHand1596[2][6]; extern bool g_wdSet1596[2]; void wd_hand_save1596(); static bool wd_on1596(int h) { return h >= 0 && h < 2 && now_s() - g_wdHoldT1596[h] < 0.1; }   /* wardrobe1594.h */
extern int g_knobHold[2]; extern float g_knobHand[6];   // DEV807 (armory.h)
extern float g_hcWeapon, g_hcScope, g_hcEdit[6];   // DEV406: WEAPON CALIBRATION > HANDS rows
extern float g_fedOn, g_fedHand, g_fedGrip; extern int g_fedReq; extern double g_fedT; extern bool g_panelOpen;   // DEV411: the finger editor (settings.cpp rows)
extern float g_coatBody, g_coatBack, g_coatUp, g_coatShW;   /* DEV407: + COAT SHOULDERS WIDTH (%) */ //   // DEV407: COAT BODY BACK / UP (cm)   // DEV405: COAT BODY THICKNESS (%)
extern float g_foreThick, g_foreLen;   // DEV408: FOREARM THICKNESS / LENGTH (%)
extern float g_watchFps, g_watchOff[3];   // DEV433: WATCH (FPS ARMS) hidden / left / right, its place (cm)
extern float g_sleeveOff[2], g_sleeveOffW[2];   // DEV431: + with a weapon in that hand   // DEV430: SLEEVE X (+ out) / Y (+ up), cm
extern float g_coatTop;   // DEV454
extern float g_coatThick, g_fingThick, g_fingLen;   // DEV404: sleeve thickness, finger thickness / length (%)
extern float g_bodyCoat, g_fanimGrip, g_fanimFore, g_fcWeapon, g_fcEdit[10];   // DEV403: settings.cpp (VR BODY: coat, finger animation, finger calibration)
extern double g_arTwoT[2]; extern bool g_arTwoOn[2]; extern bool g_arSupOn1393[2]; extern double g_arSupT1393[2]; bool armory_spin_block1580(int h);   /* MPVR_SUPPORT_GRIP_DEV1393 */ const float* armory_hd_ctrl(int rp, int k);   // DEV475
extern int g_barrelHoldHand;   /* DEV658 */ bool armory_front(int h);   // DEV479
bool armory_one_hand_frame(int h, int rp, const HostHand* hands, float (*W)[3]);   // DEV728
namespace armory { int armory_front_rp(int h); }   // DEV480   // DEV467: armory.h
extern bool g_vrTwoHandAttached; extern int g_vrTwoHandSupport;   // gun.cpp (read only)
int armory_spin_ref1608(int h, float* own, double t, float* A, float* pv); void armory_spin_meas1608(int h, float* own, float y, float z); float armory_spin(int h);   // DEV447
extern float g_rhMove1590[3], g_rhWeap1590[3]; bool g_rhWon1590 = false;   /* MPVR_RIGHT_HAND_DEV1590 */ extern float g_fedAuto; const float* armory_hd_points(int rp, int* n, int h = -1); const float* armory_hd_matrix(int rp, int k, double* t); void armory_two_reseat1317(int h);   /* MPVR_FRONT_FREEZE_DEV1317 */   // DEV423: AUTOMATIC FINGER GRIP; armory.h: the HD model's triangles / its last in-hand matrices
extern float g_spinPiv[10][2];   // DEV481
bool holster_hand_free(int h);   // DEV484: holsters.cpp
int holster_pk_hand(HostHand* out);   /* DEV671 */ int holster_barrel_key();   /* DEV692 */ int holster_lt_hand();   /* DEV631 */ extern float g_painSpin; void options_save_now(); float armory_pain_thumb(int h);   /* DEV630 */ float armory_am_size(int t); void armory_am_scale(int t, float d); void armory_am_scale_save();   /* DEV628 */ int armory_held_type(int h); bool gun_item_in_hand(int h); int gun_item_type_in_hand(int h); extern float g_itemGrip[110][6]; void itemgrip_io(bool save);   // DEV504   // DEV499: armory.h / gun.cpp (global)
extern float g_repMuz[10][3]; int g_fedMuzH = -1;   // DEV442: armory.h muzzle flash place (cm: right, up, forward); the hand whose frozen flash the editor shows
extern float g_repCal[10][6]; bool armory_save_cal();   // DEV417: armory.h (the HD model's place in the hand, saved to mpvr_armory.txt)
extern int g_repHeld[2]; extern double g_repHeldT[2];   // armory.h (DEV413: the HD model each hand holds, the house too)
extern float g_remTexQ;   // armory.h: the global HD texture quality (weapons, arms)
int mpvr_discman_hand(); int mpvr_book_hand(int h); int mpvr_prop_hand(int h);   // DEV553: holsters.cpp / game.cpp
namespace fpsarms {
static GLuint prog, vao, vbo, ibo, tex; static int nIdx, loadedQ = -1; static bool bad; static float side6[2][6], bone6[40][6];
struct HgV1303 { float p[3]; float n[3]; uint8_t j[4]; float w[4]; }; static std::vector<HgV1303> s_hg1303;   /* MPVR_MAG_HANDGEO_1303: the hand mesh for contacts */
static float D[50][16];   /* DEV652: + 48, 49 the index finger's root */   /* DEV637: + 42 - 47 the roots of the middle, ring, little fingers per side */   /* DEV529: + 40 / 41 the palm's thumb side */   // per bone: bind space -> tracking space (column-major)
static GLint uVP, uB, uTex, uSel;
static void m_id(float* m) { memset(m, 0, 64); m[0] = m[5] = m[10] = m[15] = 1.f; }
static void m_mul(const float* a, const float* b, float* o) { float r[16]; for (int c = 0; c < 4; c++) for (int k = 0; k < 4; k++) { float s = 0; for (int j = 0; j < 4; j++) s += a[j * 4 + k] * b[c * 4 + j]; r[c * 4 + k] = s; } memcpy(o, r, 64); }
static void m_rigid(const float* R9, const float* from, const float* to, float* m) {   // x -> to + R (x - from); R9 columns
    m_id(m); for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) m[c * 4 + r] = R9[c * 3 + r];
    for (int r = 0; r < 3; r++) m[12 + r] = to[r] - (R9[r] * from[0] + R9[3 + r] * from[1] + R9[6 + r] * from[2]);
}
static void m_axis(const float* a, float t, const float* at, float* m) {   // rotation by t about axis a through point at
    const float c = cosf(t), s = sinf(t), C = 1 - c, x = a[0], y = a[1], z = a[2];
    const float R[9] = {c + x * x * C, y * x * C + z * s, z * x * C - y * s, x * y * C - z * s, c + y * y * C, z * y * C + x * s, x * z * C + y * s, y * z * C - x * s, c + z * z * C};
    m_rigid(R, at, at, m);
}
static void norm(float* v) { const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (l > 1e-9f) for (int k = 0; k < 3; k++) v[k] /= l; }
static void cross(const float* a, const float* b, float* o) { o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0]; }
static float dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void frame(const float* f, const float* n, float* F) {   // columns f, n, f x n (n made perpendicular)
    float a[3] = {f[0], f[1], f[2]}, b[3]; norm(a); const float d = dot(n, a); for (int k = 0; k < 3; k++) b[k] = n[k] - d * a[k]; norm(b); float c[3]; cross(a, b, c);
    memcpy(F, a, 12); memcpy(F + 3, b, 12); memcpy(F + 6, c, 12);
}
static void rot_between(const float* B, const float* F, float* R) { for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { float s = 0; for (int k = 0; k < 3; k++) s += F[k * 3 + i] * B[k * 3 + j]; R[j * 3 + i] = s; } }   // R = F B^T
static void bare1549(uint8_t* t, int W, int H) {   /* MPVR_BARE_CLEAN_DEV1549: NONE (BARE HANDS): every glove texel of the hand half (+ a soft rim) becomes clean skin made of the fingers' own skin:
       its colour = a finger patch's mean, its grain = that patch's fine detail laid in random cells blended into each other (no repeat, no glove pattern), very soft blotches */
    if (!t || W < 64 || H < 64) return; const int HW = W / 2; const size_t N = (size_t)HW * H;
    auto skin = [](const uint8_t* c) { return c[0] > 90 && c[0] - c[1] > 16 && c[1] + 4 >= c[2] && (float)(c[0] - c[2]) > 0.2f * c[0]; };
    auto box = [&](std::vector<float>& a, int r) { std::vector<float> b(N); std::vector<double> ps((size_t)std::max(HW, H) + 1);
        for (int y = 0; y < H; y++) { ps[0] = 0; for (int x = 0; x < HW; x++) ps[x + 1] = ps[x] + a[(size_t)y * HW + x]; for (int x = 0; x < HW; x++) { const int x0 = std::max(0, x - r), x1 = std::min(HW - 1, x + r); b[(size_t)y * HW + x] = (float)((ps[x1 + 1] - ps[x0]) / (x1 - x0 + 1)); } }
        for (int x = 0; x < HW; x++) { ps[0] = 0; for (int y = 0; y < H; y++) ps[y + 1] = ps[y] + b[(size_t)y * HW + x]; for (int y = 0; y < H; y++) { const int y0 = std::max(0, y - r), y1 = std::min(H - 1, y + r); a[(size_t)y * HW + x] = (float)((ps[y1 + 1] - ps[y0]) / (y1 - y0 + 1)); } } };
    std::vector<float> gl(N), w(N); int ng = 0; for (int y = 0; y < H; y++) for (int x = 0; x < HW; x++) { const bool g = !skin(t + ((size_t)y * W + x + HW) * 4); gl[(size_t)y * HW + x] = g ? 1.f : 0.f; ng += g; }
    w = gl; box(w, std::max(1, 6 * W / 2048)); for (float& v : w) v = v > 1e-4f ? 1.f : 0.f;   /* dilated */
    { const int rb = std::max(1, 2 * W / 2048); box(w, rb); box(w, rb); } for (size_t i = 0; i < N; i++) w[i] = std::max(w[i], gl[i]);
    const int n = std::max(8, (int)(0.047f * W)), px = std::min(W - n, (int)(0.715f * W)), py = std::min(H - n, (int)(0.098f * H)), rr = std::max(1, 4 * W / 2048), c = n / 2;
    std::vector<float> D((size_t)n * n * 3); float F[3] = {0, 0, 0};
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) for (int k = 0; k < 3; k++) F[k] += t[((size_t)(py + y) * W + px + x) * 4 + k];
    for (int k = 0; k < 3; k++) F[k] /= (float)(n * n);
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) for (int k = 0; k < 3; k++) { float s = 0.f; int m = 0; for (int v = std::max(0, y - rr); v <= std::min(n - 1, y + rr); v++) for (int u = std::max(0, x - rr); u <= std::min(n - 1, x + rr); u++) { s += t[((size_t)(py + v) * W + px + u) * 4 + k]; m++; }
        D[((size_t)y * n + x) * 3 + k] = t[((size_t)(py + y) * W + px + x) * 4 + k] - s / m; }
    auto hsh = [](int i, int j, int s) { return (uint32_t)((uint32_t)i * 73856093u ^ (uint32_t)j * 19349663u ^ (uint32_t)s * 83492791u); };
    auto pm = [](float a, float m) { float r = fmodf(a, m); return r < 0.f ? r + m : r; };
    const float G = std::max(8.f, 96.f * W / 2048.f); auto vn = [&](float x, float y) { const int i = (int)floorf(x / G), j = (int)floorf(y / G); float fx = x / G - i, fy = y / G - j; fx = fx * fx * (3.f - 2.f * fx); fy = fy * fy * (3.f - 2.f * fy);
        auto v = [&](int a, int b) { return (float)(hsh(a, b, 7) % 2001u) / 1000.f - 1.f; }; return (v(i, j) * (1 - fx) + v(i + 1, j) * fx) * (1 - fy) + (v(i, j + 1) * (1 - fx) + v(i + 1, j + 1) * fx) * fy; };
    int nc = 0;
    for (int y = 0; y < H; y++) for (int x = 0; x < HW; x++) { const float a = w[(size_t)y * HW + x]; if (a < 1e-3f) continue; uint8_t* o = t + ((size_t)y * W + x + HW) * 4;
        const float gx = (float)x / c, gy = (float)y / c; const int ix = (int)floorf(gx), iy = (int)floorf(gy); const float fx = gx - ix, fy = gy - iy; float acc[3] = {0, 0, 0}, ws = 0.f;
        for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) { const int cx = ix + dx, cy = iy + dy; const int ox = (int)(hsh(cx, cy, 1) % (uint32_t)(n - c)), oy = (int)(hsh(cx, cy, 2) % (uint32_t)(n - c));
            const int sx = (ox + (int)pm(x - (cx - 0.5f) * c, (float)c)) % n, sy = (oy + (int)pm(y - (cy - 0.5f) * c, (float)c)) % n; const float wx = 1.f - fabsf(fx - dx), wy = 1.f - fabsf(fy - dy), ww = (wx * wy) * (wx * wy);
            for (int k = 0; k < 3; k++) acc[k] += D[((size_t)sy * n + sx) * 3 + k] * ww; ws += ww; }
        const float bl = 1.f + 0.015f * vn((float)x, (float)y);
        for (int k = 0; k < 3; k++) { const float nv = std::max(0.f, std::min(255.f, F[k] * bl + acc[k] / std::max(1e-6f, ws))); o[k] = (uint8_t)std::max(0.f, std::min(255.f, o[k] * (1.f - a) + nv * a + 0.5f)); } nc++; }
    LOG("MPVR_BARE_CLEAN_DEV1549: bare hands: %d glove texels, %d texels made clean skin (the fingers' skin %.0f %.0f %.0f, patch %d px)", ng, nc, F[0], F[1], F[2], n); }
static void bare1550(uint8_t* t, int W, int H) {   /* MPVR_BARE_ONE_SKIN_DEV1550: NONE (BARE HANDS): the WHOLE texture (arm, hand, fingers) one skin: one colour (a finger patch's mean),
       one grain (that patch's fine detail in random blended cells) and, on the real skin texels only, their own fine detail (knuckle creases, nail outlines) on top: no glove, no tone step */
    if (!t || W < 64 || H < 64) return; const int HW = W / 2; const size_t N = (size_t)HW * H;
    auto skin = [](const uint8_t* c) { return c[0] > 90 && c[0] - c[1] > 16 && c[1] + 4 >= c[2] && (float)(c[0] - c[2]) > 0.2f * c[0]; };
    std::vector<double> ps((size_t)std::max(HW, H) + 1); std::vector<float> tmp(N);
    auto box = [&](std::vector<float>& a, int r) {
        for (int y = 0; y < H; y++) { ps[0] = 0; for (int x = 0; x < HW; x++) ps[x + 1] = ps[x] + a[(size_t)y * HW + x]; for (int x = 0; x < HW; x++) { const int x0 = std::max(0, x - r), x1 = std::min(HW - 1, x + r); tmp[(size_t)y * HW + x] = (float)((ps[x1 + 1] - ps[x0]) / (x1 - x0 + 1)); } }
        for (int x = 0; x < HW; x++) { ps[0] = 0; for (int y = 0; y < H; y++) ps[y + 1] = ps[y] + tmp[(size_t)y * HW + x]; for (int y = 0; y < H; y++) { const int y0 = std::max(0, y - r), y1 = std::min(H - 1, y + r); a[(size_t)y * HW + x] = (float)((ps[y1 + 1] - ps[y0]) / (y1 - y0 + 1)); } } };
    const int n = std::max(8, (int)(0.047f * W)), px = std::min(W - n, (int)(0.715f * W)), py = std::min(H - n, (int)(0.098f * H)), rr = std::max(1, 4 * W / 2048), c = n / 2;
    std::vector<float> D((size_t)n * n * 3); float F[3] = {0, 0, 0};
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) for (int k = 0; k < 3; k++) F[k] += t[((size_t)(py + y) * W + px + x) * 4 + k];
    for (int k = 0; k < 3; k++) F[k] /= (float)(n * n);
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) for (int k = 0; k < 3; k++) { float s = 0.f; int m = 0; for (int v = std::max(0, y - rr); v <= std::min(n - 1, y + rr); v++) for (int u = std::max(0, x - rr); u <= std::min(n - 1, x + rr); u++) { s += t[((size_t)(py + v) * W + px + u) * 4 + k]; m++; }
        D[((size_t)y * n + x) * 3 + k] = t[((size_t)(py + y) * W + px + x) * 4 + k] - s / m; }
    auto hsh = [](int i, int j, int s) { return (uint32_t)((uint32_t)i * 73856093u ^ (uint32_t)j * 19349663u ^ (uint32_t)s * 83492791u); };
    auto pm = [](float a, float m) { float r = fmodf(a, m); return r < 0.f ? r + m : r; };
    const float G = std::max(8.f, 128.f * W / 2048.f); auto vn = [&](float x, float y) { const int i = (int)floorf(x / G), j = (int)floorf(y / G); float fx = x / G - i, fy = y / G - j; fx = fx * fx * (3.f - 2.f * fx); fy = fy * fy * (3.f - 2.f * fy);
        auto v = [&](int a, int b) { return (float)(hsh(a, b, 7) % 2001u) / 1000.f - 1.f; }; return (v(i, j) * (1 - fx) + v(i + 1, j) * fx) * (1 - fy) + (v(i, j + 1) * (1 - fx) + v(i + 1, j + 1) * fx) * fy; };
    const int rh = std::max(2, 10 * W / 2048), rg = std::max(1, 6 * W / 2048); int nk = 0, nt = 0;
    std::vector<float> m(N), a(N);
    for (int half = 0; half < 2; half++) { const int xo = half * HW;
        for (int y = 0; y < H; y++) for (int x = 0; x < HW; x++) { const bool s = skin(t + ((size_t)y * W + x + xo) * 4); m[(size_t)y * HW + x] = s ? 0.f : 1.f; }
        box(m, rg); for (float& v : m) v = v > 1e-4f ? 0.f : 1.f;   /* m = 1: real skin, away from any glove texel */
        std::vector<float> mb = m; box(mb, rh); std::vector<float> hp((size_t)N * 3);
        for (int k = 0; k < 3; k++) { for (size_t i = 0; i < N; i++) { const int y = (int)(i / HW), x = (int)(i % HW); a[i] = m[i] * t[((size_t)y * W + x + xo) * 4 + k]; } box(a, rh);
            for (size_t i = 0; i < N; i++) { const int y = (int)(i / HW), x = (int)(i % HW); const float lp = mb[i] > 0.05f ? a[i] / mb[i] : F[k]; hp[i * 3 + k] = m[i] > 0.5f ? std::max(-18.f, std::min(18.f, t[((size_t)y * W + x + xo) * 4 + k] - lp)) : 0.f; } }
        std::vector<float> wk = m; { const int rb = std::max(1, 3 * W / 2048); box(wk, rb); box(wk, rb); }   /* the skin's own detail fades out softly towards the glove */
        for (int y = 0; y < H; y++) for (int x = 0; x < HW; x++) { const size_t i = (size_t)y * HW + x; uint8_t* o = t + ((size_t)y * W + x + xo) * 4; const int X = x + xo;
            const float gx = (float)X / c, gy = (float)y / c; const int ix = (int)floorf(gx), iy = (int)floorf(gy); const float fx = gx - ix, fy = gy - iy; float acc[3] = {0, 0, 0}, ws = 0.f;
            for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) { const int cx = ix + dx, cy = iy + dy; const int ox = (int)(hsh(cx, cy, 1) % (uint32_t)(n - c)), oy = (int)(hsh(cx, cy, 2) % (uint32_t)(n - c));
                const int sx = (ox + (int)pm(X - (cx - 0.5f) * c, (float)c)) % n, sy = (oy + (int)pm(y - (cy - 0.5f) * c, (float)c)) % n; const float wx = 1.f - fabsf(fx - dx), wy = 1.f - fabsf(fy - dy), ww = (wx * wy) * (wx * wy);
                for (int k = 0; k < 3; k++) acc[k] += D[((size_t)sy * n + sx) * 3 + k] * ww; ws += ww; }
            const float bl = 1.f + 0.012f * vn((float)X, (float)y), q = std::max(0.f, std::min(1.f, wk[i]));
            for (int k = 0; k < 3; k++) { const float g = acc[k] / std::max(1e-6f, ws), d = hp[i * 3 + k]; o[k] = (uint8_t)std::max(0.f, std::min(255.f, F[k] * bl + g * (1.f - 0.6f * q) + 0.7f * d * q + 0.5f)); }
            nt++; if (q > 0.5f) nk++; } }
    LOG("MPVR_BARE_ONE_SKIN_DEV1550: bare hands: the whole texture one skin %.0f %.0f %.0f (%d texels, %d keep their own creases / nail outlines), patch %d px", F[0], F[1], F[2], nt, nk, n); }
static void bare1551(uint8_t* vb, int nv, const uint32_t* ib, int ni, uint8_t* t, int W, int H) {   /* MPVR_BARE_HANDS_DEV1551: NONE (BARE HANDS) made from the model itself:
       the glove is its own shells (palm, strap, tabs) over the finger shells. 1) the glove's rim at each finger is pulled onto the finger's skin (no ring),
       2) every glove texel is painted from its 3D place on the hand: the fingers' skin tone and grain, dorsal veins, tendons, red knuckles with wrinkles,
       a pinker palm with creases. The fingers keep their own real skin texture. */
    if (!vb || !ib || !t || nv <= 0 || ni < 3 || W < 64 || H < 64) return; const int nt = ni / 3;
    auto P = [&](int v) { return (float*)(vb + (size_t)v * 40); }; auto Nn = [&](int v) { return (float*)(vb + (size_t)v * 40 + 12); }; auto UVp = [&](int v) { return (float*)(vb + (size_t)v * 40 + 24); };
    auto skin = [](const uint8_t* c) { return c[0] > 90 && c[0] - c[1] > 16 && c[1] + 4 >= c[2] && (float)(c[0] - c[2]) > 0.2f * c[0]; };
    std::vector<int> par(nv); for (int i = 0; i < nv; i++) par[i] = i; std::function<int(int)> fd = [&](int x) { while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; } return x; };
    for (int k = 0; k < nt; k++) for (int e = 0; e < 2; e++) { const int a = fd((int)ib[k * 3 + e]), b = fd((int)ib[k * 3 + e + 1]); if (a != b) par[a] = b; }
    std::vector<int> cn(nv, 0), cs(nv, 0); std::vector<int> root(nv);
    for (int v = 0; v < nv; v++) { root[v] = fd(v); cn[root[v]]++; const float* uv = UVp(v); const float uu = uv[0] - floorf(uv[0]), vv = uv[1] - floorf(uv[1]); const int x = std::min(W - 1, (int)(uu * W)), y = std::min(H - 1, (int)(vv * H)); cs[root[v]] += skin(t + ((size_t)y * W + x) * 4); }
    std::vector<char> gl(nv), fg(nv); int ngl = 0, nfg = 0;
    for (int v = 0; v < nv; v++) { const int r = root[v]; const float f = (float)cs[r] / cn[r]; gl[v] = f < 0.5f; fg[v] = !gl[v] && cn[r] < 400; ngl += gl[v]; nfg += fg[v]; }
    auto dot3 = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    /* the hand frame of the left hand (x < 0), shared UVs paint both hands */
    double O[3] = {0, 0, 0}, Fc[3] = {0, 0, 0}; int no = 0, nf = 0;
    for (int v = 0; v < nv; v++) { const float* p = P(v); if (p[0] >= 0) continue; if (gl[v]) { for (int k = 0; k < 3; k++) O[k] += p[k]; no++; } else if (fg[v]) { for (int k = 0; k < 3; k++) Fc[k] += p[k]; nf++; } }
    if (no < 10 || nf < 10) { LOG("MPVR_BARE_HANDS_DEV1551: no glove / finger shells (%d %d)", no, nf); return; }
    float o3[3], ax[3], bx[3]; const float y3[3] = {0, 1, 0}; for (int k = 0; k < 3; k++) { o3[k] = (float)(O[k] / no); ax[k] = (float)(Fc[k] / nf) - o3[k]; } ax[1] = 0; { const float l = sqrtf(dot3(ax, ax)); for (int k = 0; k < 3; k++) ax[k] /= l; }
    bx[0] = y3[1] * ax[2] - y3[2] * ax[1]; bx[1] = y3[2] * ax[0] - y3[0] * ax[2]; bx[2] = y3[0] * ax[1] - y3[1] * ax[0];
    /* knuckles: the base of each upper finger shell, the four farthest along the hand */
    struct Kn { float p[3], my, s, t; }; std::vector<Kn> kn;
    { std::vector<int> rs; for (int v = 0; v < nv; v++) if (fg[v] && P(v)[0] < 0 && root[v] == v) rs.push_back(v);
      for (int r : rs) { std::vector<std::pair<float, int>> sv; float my = 0; for (int v = 0; v < nv; v++) if (root[v] == r) { float d[3]; for (int k = 0; k < 3; k++) d[k] = P(v)[k] - o3[k]; sv.push_back({dot3(d, ax), v}); my += P(v)[1]; }
          std::sort(sv.begin(), sv.end()); const int m = std::max(1, (int)(sv.size() / 10)); Kn K = {{0, 0, 0}, my / sv.size(), 0, 0}; for (int i = 0; i < m; i++) for (int k = 0; k < 3; k++) K.p[k] += P(sv[i].second)[k] / m; kn.push_back(K); }
      std::vector<Kn> k2; for (size_t i = 0; i < kn.size(); i++) { bool top = true; for (size_t j = 0; j < kn.size(); j++) if (j != i) { float d[3]; for (int k = 0; k < 3; k++) d[k] = kn[j].p[k] - kn[i].p[k]; if (dot3(d, d) < 0.0004f && kn[j].my > kn[i].my) top = false; } if (top) k2.push_back(kn[i]); }
      for (auto& K : k2) { float d[3]; for (int k = 0; k < 3; k++) d[k] = K.p[k] - o3[k]; K.s = dot3(d, ax) * 1000.f; K.t = dot3(d, bx) * 1000.f; }
      std::sort(k2.begin(), k2.end(), [](const Kn& a, const Kn& b) { return a.s > b.s; }); if (k2.size() > 4) k2.resize(4); std::sort(k2.begin(), k2.end(), [](const Kn& a, const Kn& b) { return a.t < b.t; }); kn = k2; }
    if (kn.size() < 4) { LOG("MPVR_BARE_HANDS_DEV1551: only %d knuckles found", (int)kn.size()); return; }
    /* the fingers' skin: a finger patch's colour and grain */
    const int n = std::max(8, (int)(0.047f * W)), px = std::min(W - n, (int)(0.715f * W)), py = std::min(H - n, (int)(0.098f * H)), rr = std::max(1, 10 * W / 2048), c = n / 2;
    std::vector<float> D((size_t)n * n * 3); float F[3] = {0, 0, 0};
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) for (int k = 0; k < 3; k++) F[k] += t[((size_t)(py + y) * W + px + x) * 4 + k];
    for (int k = 0; k < 3; k++) F[k] = F[k] / (float)(n * n) * (k == 0 ? 1.05f : 1.04f);
    { std::vector<double> ps((size_t)(n + 1) * (n + 1) * 3, 0.0); auto at = [&](int y, int x, int k) -> double& { return ps[((size_t)y * (n + 1) + x) * 3 + k]; };
      for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) for (int k = 0; k < 3; k++) at(y + 1, x + 1, k) = t[((size_t)(py + y) * W + px + x) * 4 + k] + at(y, x + 1, k) + at(y + 1, x, k) - at(y, x, k);
      for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const int y0 = std::max(0, y - rr), y1 = std::min(n - 1, y + rr), x0 = std::max(0, x - rr), x1 = std::min(n - 1, x + rr); const double ar = (double)(y1 - y0 + 1) * (x1 - x0 + 1);
          for (int k = 0; k < 3; k++) { const double m = (at(y1 + 1, x1 + 1, k) - at(y0, x1 + 1, k) - at(y1 + 1, x0, k) + at(y0, x0, k)) / ar; D[((size_t)y * n + x) * 3 + k] = std::max(-22.f, std::min(22.f, (float)(t[((size_t)(py + y) * W + px + x) * 4 + k] - m))); } } }
    auto hsh = [](int i, int j, int s) { return (uint32_t)((uint32_t)i * 73856093u ^ (uint32_t)j * 19349663u ^ (uint32_t)s * 83492791u); };
    auto pm = [](float a, float m) { float r = fmodf(a, m); return r < 0.f ? r + m : r; };
    auto vn = [&](float x, float y, float g, int sd) { const float X = x / g, Y = y / g; const int i = (int)floorf(X), j = (int)floorf(Y); float fx = X - i, fy = Y - j; fx = fx * fx * (3.f - 2.f * fx); fy = fy * fy * (3.f - 2.f * fy);
        auto v = [&](int a, int b) { return (float)(hsh(a, b, sd) % 2001u) / 1000.f - 1.f; }; return (v(i, j) * (1 - fx) + v(i + 1, j) * fx) * (1 - fy) + (v(i, j + 1) * (1 - fx) + v(i + 1, j + 1) * fx) * fy; };
    /* the curves, in mm on the hand plane (s along the hand, t across) */
    struct Ln { std::vector<float> s, t; float w, a; int kind; }; std::vector<Ln> L; const float sw = -70.f; float kss = 0; for (auto& K : kn) kss += K.s / 4.f;
    const float gaps[4] = {(kn[0].t + kn[1].t) * 0.5f, (kn[1].t + kn[2].t) * 0.5f, (kn[2].t + kn[3].t) * 0.5f, kn[0].t - 6.f}; const float off[4] = {-6.f, 4.f, 10.f, -12.f};
    for (int gi = 0; gi < 4; gi++) { Ln l; l.w = 2.0f; l.a = 1.f; l.kind = 0; for (int q = 0; q < 14; q++) { const float u = q / 13.f, s = sw + (kss - 12.f - sw) * u; l.s.push_back(s); l.t.push_back(gaps[gi] * (0.45f + 0.55f * u) + off[gi] * (1.f - u) + 1.8f * sinf(s / 7.f + gi * 1.7f) + 1.0f * sinf(s / 3.1f + gi)); } L.push_back(l); }
    { Ln l; l.w = 1.7f; l.a = 0.7f; l.kind = 1; l.s = {sw + 28.f, sw + 36.f, sw + 30.f}; l.t = {gaps[0] * 0.6f, gaps[1] * 0.7f, gaps[2] * 0.75f}; L.push_back(l); }
    for (int i = 0; i < 4; i++) { Ln l; l.w = 2.2f; l.a = 1.f; l.kind = 2; l.s = {sw, kn[i].s - 4.f}; l.t = {kn[i].t * 0.35f, kn[i].t}; L.push_back(l); }
    /* the palm's lines (MPVR_BARE_PALM_DEV1551): u across from the thumb side, v from the wrist to the fingers, measured on the palm's vertices */
    float S0 = -80.f, S1 = 47.f, T0 = -57.f, T1 = 53.f;
    { std::vector<float> vs, vt; for (int v = 0; v < nv; v++) if (gl[v] && P(v)[0] < 0 && Nn(v)[1] < -0.4f) { float d[3]; for (int k = 0; k < 3; k++) d[k] = P(v)[k] - o3[k]; vs.push_back(dot3(d, ax) * 1000.f); vt.push_back(dot3(d, bx) * 1000.f); }
      if (vs.size() > 20) { std::sort(vs.begin(), vs.end()); std::sort(vt.begin(), vt.end()); const size_t a2 = vs.size() * 2 / 100, b2 = vs.size() * 98 / 100; S0 = vs[a2]; S1 = vs[b2]; T0 = vt[a2]; T1 = vt[b2]; }
      if (kn[0].t > 0.f) std::swap(T0, T1); }
    auto UVm = [&](float u, float v, float& so, float& to) { so = S0 + (S1 - S0) * v; to = T0 + (T1 - T0) * u; };
    auto crv = [&](std::initializer_list<float> pl, float w, float a) { std::vector<float> q(pl); const int np = (int)q.size() / 2; Ln l; l.w = w; l.a = a; l.kind = 3;
        for (int i = 0; i + 1 < np; i++) for (int j = 0; j < 16; j++) { const float f = j / 16.f; const int i0 = std::max(i - 1, 0), i3 = std::min(i + 2, np - 1); float r2[2];
            for (int k = 0; k < 2; k++) { const float p0 = q[i0 * 2 + k], p1 = q[i * 2 + k], p2 = q[(i + 1) * 2 + k], p3 = q[i3 * 2 + k]; r2[k] = 0.5f * (2 * p1 + (-p0 + p2) * f + (2 * p0 - 5 * p1 + 4 * p2 - p3) * f * f + (-p0 + 3 * p1 - 3 * p2 + p3) * f * f * f); }
            float so, to; UVm(r2[0], r2[1], so, to); l.s.push_back(so); l.t.push_back(to); }
        float so, to; UVm(q[(np - 1) * 2], q[(np - 1) * 2 + 1], so, to); l.s.push_back(so); l.t.push_back(to); L.push_back(l); };
    crv({1.02f, 0.80f, 0.75f, 0.82f, 0.50f, 0.86f, 0.30f, 0.93f}, 0.95f, 1.f);              /* heart line */
    crv({-0.02f, 0.73f, 0.25f, 0.66f, 0.55f, 0.60f, 0.85f, 0.52f}, 0.95f, 1.f);             /* head line */
    crv({0.0f, 0.74f, 0.20f, 0.62f, 0.30f, 0.42f, 0.32f, 0.22f, 0.29f, 0.04f}, 1.0f, 1.f);  /* life line */
    crv({0.55f, 0.05f, 0.53f, 0.35f, 0.50f, 0.72f}, 0.5f, 0.45f);                           /* fate line, faint */
    { uint32_t rs = 11u; auto rnd = [&]() { rs = rs * 1664525u + 1013904223u; return (float)(rs >> 8) / 16777216.f; };
      for (int i = 0; i < 170; i++) { const float u0 = 0.04f + 0.94f * rnd(), v0 = 0.05f + 0.85f * rnd(), ln = 2.f + 4.5f * rnd(); const float an = rnd() < 0.5f ? 3.14159f * rnd() : (rnd() < 0.5f ? 0.5f : 2.6f) - 0.4f + 0.8f * rnd();
          float so, to; UVm(u0, v0, so, to); Ln l; l.kind = 4; l.w = 0.32f; l.a = 0.10f + 0.18f * rnd(); const float e1 = -1.f + 2.f * rnd(), e2 = -1.f + 2.f * rnd();
          l.s = {so - cosf(an) * ln / 2, so + cosf(an) * ln / 2 + e1}; l.t = {to - sinf(an) * ln / 2, to + sinf(an) * ln / 2 + e2}; L.push_back(l); } }
    /* MPVR_BARE_JOINTS_DEV1552: each finger's joints from its bones: a natural crease on the palm side at the base, PIP (double) and DIP,
       soft wrinkles over PIP and DIP on the back; the thumb at its MCP and IP */
    struct Jt { float c[3], d[3]; float off[2]; int n; float w; bool back; }; std::vector<Jt> J; struct Sg { float a[3], b[3]; int f; }; std::vector<Sg> Sgs;
    auto mkJ = [&](const float* A, const float* Bn, float at, int nl, float w, bool back) { Jt j; float d[3]; for (int k = 0; k < 3; k++) d[k] = Bn[k] - A[k]; const float l = sqrtf(dot3(d, d)); if (l < 1e-5f) return; for (int k = 0; k < 3; k++) { j.d[k] = d[k] / l; j.c[k] = A[k] + d[k] * at; }
        j.n = nl; j.off[0] = nl == 2 ? -0.65f : 0.f; j.off[1] = 0.65f; j.w = w; j.back = back; J.push_back(j); };
    for (int f = 0; f < 5; f++) { const int b0 = f == 0 ? 5 : 8 + (f - 1) * 3; const float* M = bone6[b0]; const float* Pp = bone6[b0 + 1]; const float* Dd = bone6[b0 + 2];
        float tip[3]; for (int k = 0; k < 3; k++) tip[k] = Dd[k] + (Dd[k] - Pp[k]) * (f == 0 ? 0.2f : 1.1f);
        const float* pts[3] = {M, Pp, Dd}; for (int i = 0; i < 2; i++) { Sg g; memcpy(g.a, pts[i], 12); memcpy(g.b, pts[i + 1], 12); g.f = f; Sgs.push_back(g); } { Sg g; memcpy(g.a, Dd, 12); memcpy(g.b, tip, 12); g.f = f; Sgs.push_back(g); }
        if (f == 0) { mkJ(M, Pp, 0.f, 2, 0.45f, false); mkJ(Pp, Dd, 0.f, 1, 0.45f, false); mkJ(Pp, Dd, 0.f, 1, 0.3f, true); }
        else { mkJ(M, Pp, 0.42f, 1, 0.5f, false); mkJ(Pp, Dd, 0.f, 2, 0.4f, false); mkJ(Dd, tip, 0.f, 1, 0.4f, false); mkJ(Pp, Dd, 0.f, 1, 0.3f, true); mkJ(Dd, tip, 0.f, 1, 0.25f, true); }
        for (size_t q = J.size() - (f == 0 ? 3 : 5); q < J.size(); q++) J[q].n |= f << 4; }
    auto segd = [&](const float* p, const Sg& g) { float d[3], e[3]; for (int k = 0; k < 3; k++) { d[k] = g.b[k] - g.a[k]; e[k] = p[k] - g.a[k]; } const float dd = dot3(d, d); float u = dd > 1e-12f ? dot3(e, d) / dd : 0.f; u = std::max(0.f, std::min(1.f, u)); float q[3]; for (int k = 0; k < 3; k++) q[k] = e[k] - d[k] * u; return sqrtf(dot3(q, q)); };
    auto ldist = [](const Ln& l, float s, float tt) { float dm = 1e9f; for (size_t i = 0; i + 1 < l.s.size(); i++) { const float vx = l.s[i + 1] - l.s[i], vy = l.t[i + 1] - l.t[i], vv = vx * vx + vy * vy; float u = vv > 1e-9f ? ((s - l.s[i]) * vx + (tt - l.t[i]) * vy) / vv : 0.f; u = std::max(0.f, std::min(1.f, u)); const float dx = s - l.s[i] - u * vx, dy = tt - l.t[i] - u * vy; dm = std::min(dm, dx * dx + dy * dy); } return sqrtf(dm); };
    auto paint = [&](const float* p, const float* nr, int X, int Y, uint8_t* o) {
        float d[3]; for (int k = 0; k < 3; k++) d[k] = p[k] - o3[k]; const float ms = dot3(d, ax) * 1000.f, mt = dot3(d, bx) * 1000.f, ny = nr[1];
        const float dors = std::max(0.f, std::min(1.f, (ny - 0.1f) / 0.4f)), palm = std::max(0.f, std::min(1.f, (-ny - 0.1f) / 0.4f));
        const float gx = (float)X / c, gy = (float)Y / c; const int ix = (int)floorf(gx), iy = (int)floorf(gy); const float fx = gx - ix, fy = gy - iy; float det[3] = {0, 0, 0}, ws = 0.f;
        for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) { const int cx = ix + dx, cy = iy + dy; const int ox = (int)(hsh(cx, cy, 1) % (uint32_t)(n - c)), oy = (int)(hsh(cx, cy, 2) % (uint32_t)(n - c));
            const int sx = (ox + (int)pm(X - (cx - 0.5f) * c, (float)c)) % n, sy = (oy + (int)pm(Y - (cy - 0.5f) * c, (float)c)) % n; const float wx = 1.f - fabsf(fx - dx), wy = 1.f - fabsf(fy - dy), ww = (wx * wy) * (wx * wy);
            for (int k = 0; k < 3; k++) det[k] += D[((size_t)sy * n + sx) * 3 + k] * ww; ws += ww; }
        const float nz = 1.f + 0.03f * vn(ms, mt, 14.f, 3) + 0.015f * vn(ms, mt, 5.f, 4); float col[3]; for (int k = 0; k < 3; k++) col[k] = F[k] * nz + 0.8f * det[k] / std::max(1e-6f, ws);
        float vein = 0, ten = 0, cr = 0;
        if (dors > 0.f) for (auto& l : L) { if (l.kind > 2) continue; const float dd = ldist(l, ms, mt), e = l.a * expf(-(dd / l.w) * (dd / l.w));
            if (l.kind == 0) vein = std::max(vein, e * std::max(0.f, std::min(1.f, (l.s.back() + 6.f - ms) / 8.f))); else if (l.kind == 1) vein = std::max(vein, e); else ten = std::max(ten, e); }
        vein *= dors * (0.75f + 0.25f * vn(ms, mt, 6.f, 9)); ten *= dors * std::max(0.f, std::min(1.f, (ms - sw) / 20.f));
        if (palm > 0.f) for (auto& l : L) { if (l.kind == 3) { const float dd = ldist(l, ms, mt), wm = l.w * (0.8f + 0.4f * (0.5f + 0.5f * vn(ms, mt, 4.f, 17))); cr = std::max(cr, l.a * expf(-(dd / wm) * (dd / wm)) * (0.75f + 0.25f * vn(ms, mt, 3.f, 19))); }
            else if (l.kind == 4) { if (fabsf(ms - l.s[0]) > 12.f || fabsf(mt - l.t[0]) > 12.f) continue; const float dd = ldist(l, ms, mt); cr = std::max(cr, l.a * expf(-(dd / l.w) * (dd / l.w))); } }
        cr *= palm; const float uu = (mt - T0) / (T1 - T0), vv = (ms - S0) / (S1 - S0), fade = std::max(0.f, std::min(1.f, (0.97f - vv) / 0.15f));
        const float th1 = expf(-(((uu - 0.18f) / 0.16f) * ((uu - 0.18f) / 0.16f) + ((vv - 0.32f) / 0.25f) * ((vv - 0.32f) / 0.25f))), hy1 = expf(-(((uu - 0.88f) / 0.14f) * ((uu - 0.88f) / 0.14f) + ((vv - 0.35f) / 0.3f) * ((vv - 0.35f) / 0.3f)));
        const float red = (th1 + hy1) * (0.7f + 0.3f * vn(ms, mt, 8.f, 13)) * palm * fade; float knr = 0, wr = 0;
        if (dors > 0.f) for (int i = 0; i < 4; i++) { const float dd = hypotf(ms - kn[i].s, mt - kn[i].t); knr = std::max(knr, expf(-(dd / 7.5f) * (dd / 7.5f))); if (dd < 7.f) { const float ring = 0.5f + 0.5f * cosf(dd * 6.2831853f / 1.4f), r6 = ring * ring * ring * ring * ring * ring; if (vn(ms, mt, 2.f, i + 20) > -0.1f) wr = std::max(wr, r6 * std::min(1.f, (7.f - dd) / 3.f)); } }
        float jc = 0.f, jb = 0.f, thd = 1e9f; { int bf = -1; float bd = 1e9f; for (auto& g : Sgs) { const float dd = segd(p, g); if (g.f == 0) thd = std::min(thd, dd); if (dd < bd) { bd = dd; bf = g.f; } }
            if (bf >= 0 && bd < 0.013f) { const float pal = std::max(0.f, std::min(1.f, (-ny - 0.15f) / 0.35f)), bk = std::max(0.f, std::min(1.f, (ny - 0.15f) / 0.35f));
                for (auto& j : J) { if ((j.n >> 4) != bf) continue; float e[3]; for (int k = 0; k < 3; k++) e[k] = p[k] - j.c[k]; const float al = dot3(e, j.d) * 1000.f + 0.35f * vn(ms, mt, 1.5f, 31);
                    if (!j.back) { for (int q = 0; q < (j.n & 15); q++) { const float z = (al - j.off[q]) / j.w; jc = std::max(jc, pal * expf(-z * z)); } }
                    else for (int q = -2; q <= 2; q++) { const float z = (al - q * 0.9f) / j.w; if (vn(ms * 3.f, mt * 3.f, 4.f, 40 + q) > -0.2f) jb = std::max(jb, bk * (1.f - 0.18f * abs(q)) * 0.6f * expf(-z * z)); } } } }
        { const float nt = std::max(0.f, std::min(1.f, (thd * 1000.f - 9.f) / 6.f)); cr *= nt; }   /* no palm lines over the thumb */
        knr *= dors; wr *= dors; const float vk[3] = {0.075f, 0.06f, 0.02f}, kk[3] = {0.f, 0.f, 0.f}, wk[3] = {0.f, 0.f, 0.f}, pk[3] = {0.f, 0.f, 0.f}, rk[3] = {0.f, 0.f, 0.f}, ck[3] = {0.08f, 0.11f, 0.10f}, jk[3] = {0.10f, 0.14f, 0.13f}, bk2[3] = {0.07f, 0.08f, 0.07f};
        for (int k = 0; k < 3; k++) { float v = col[k] * (1.f - vein * vk[k]) * (1.f + 0.025f * ten) + knr * kk[k] - wr * wk[k] + palm * fade * pk[k] + red * rk[k]; v *= (1.f - cr * ck[k]) * (1.f - jc * jk[k]) * (1.f - jb * bk2[k]); o[k] = (uint8_t)std::max(0.f, std::min(255.f, v + 0.5f)); } };
    /* the fingers (every other skin texel of the hand half): the SAME tone as the painted hand, only their fine detail (pores, creases, nails) kept:
       a masked low-pass at 1/B resolution gives each texel's own tone, replaced by the hand's tone */
    std::vector<uint8_t> wasSkin((size_t)(W / 2) * H); for (int y = 0; y < H; y++) for (int x = 0; x < W / 2; x++) wasSkin[(size_t)y * (W / 2) + x] = skin(t + ((size_t)y * W + x + W / 2) * 4);
    int nfix = 0; { const int HW = W / 2, B = std::max(1, W / 512), lw = (HW + B - 1) / B, lh = (H + B - 1) / B, lr = std::max(1, (12 * W / 2048) / B);
      std::vector<float> m((size_t)lw * lh, 0.f), a3((size_t)lw * lh * 3, 0.f), tmp((size_t)lw * lh);
      for (int y = 0; y < H; y++) for (int x = 0; x < HW; x++) { const uint8_t* q = t + ((size_t)y * W + x + HW) * 4; if (!skin(q)) continue; const size_t i = (size_t)(y / B) * lw + x / B; m[i] += 1.f; for (int k = 0; k < 3; k++) a3[i * 3 + k] += q[k]; }
      auto blur = [&](std::vector<float>& f, int st, int ch) { for (int y = 0; y < lh; y++) for (int x = 0; x < lw; x++) { float s = 0; for (int u = std::max(0, x - lr); u <= std::min(lw - 1, x + lr); u++) s += f[((size_t)y * lw + u) * st + ch]; tmp[(size_t)y * lw + x] = s; }
          for (int y = 0; y < lh; y++) for (int x = 0; x < lw; x++) { float s = 0; for (int v = std::max(0, y - lr); v <= std::min(lh - 1, y + lr); v++) s += tmp[(size_t)v * lw + x]; f[((size_t)y * lw + x) * st + ch] = s; } };
      blur(m, 1, 0); for (int k = 0; k < 3; k++) blur(a3, 3, k);
      auto lp = [&](float fx, float fy, int k) { fx = std::max(0.f, std::min((float)lw - 1.001f, fx)); fy = std::max(0.f, std::min((float)lh - 1.001f, fy)); const int x0 = (int)fx, y0 = (int)fy; const float ux = fx - x0, uy = fy - y0; float s = 0, w = 0;
          for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) { const size_t i = (size_t)std::min(lh - 1, y0 + dy) * lw + std::min(lw - 1, x0 + dx); const float ww = (dx ? ux : 1 - ux) * (dy ? uy : 1 - uy); s += a3[i * 3 + k] * ww; w += m[i] * ww; } return w > 1e-3f ? s / w : -1.f; };
      for (int y = 0; y < H; y++) for (int x = 0; x < HW; x++) { uint8_t* q = t + ((size_t)y * W + x + HW) * 4; if (!skin(q)) continue; const float fx = (x + 0.5f) / B - 0.5f, fy = (y + 0.5f) / B - 0.5f; float l3[3]; bool ok = true; for (int k = 0; k < 3; k++) { l3[k] = lp(fx, fy, k); ok &= l3[k] >= 0.f; } if (!ok) continue;
          const float nz = 1.f + 0.02f * vn((float)x, (float)y, 40.f * W / 2048.f, 5); for (int k = 0; k < 3; k++) { const float hp = std::max(-25.f, std::min(25.f, q[k] - l3[k])); q[k] = (uint8_t)std::max(0.f, std::min(255.f, F[k] + 0.35f * hp + 0.5f)); } (void)nz; nfix++; } }
    /* paint: every left glove AND finger triangle rasterised in UV space: one skin for the whole hand, the fingers keep their fine detail on top */
    std::vector<uint8_t> done((size_t)W * H, 0); int painted = 0, bx0 = W, by0 = H, bx1 = 0, by1 = 0;
    for (int k = 0; k < nt; k++) { const int a = (int)ib[k * 3], b = (int)ib[k * 3 + 1], cc = (int)ib[k * 3 + 2]; if ((!gl[a] && !fg[a]) || P(a)[0] >= 0) continue; const bool isF = fg[a]; const int vv[3] = {a, b, cc}; float u[3], v[3];
        for (int i = 0; i < 3; i++) { u[i] = UVp(vv[i])[0] * W; v[i] = UVp(vv[i])[1] * H; } const float den = (v[1] - v[2]) * (u[0] - u[2]) + (u[2] - u[1]) * (v[0] - v[2]); if (fabsf(den) < 1e-9f) continue;
        const int xa = std::max(0, (int)std::min({u[0], u[1], u[2]}) - 1), xb = std::min(W - 1, (int)std::max({u[0], u[1], u[2]}) + 1), ya = std::max(0, (int)std::min({v[0], v[1], v[2]}) - 1), yb = std::min(H - 1, (int)std::max({v[0], v[1], v[2]}) + 1);
        for (int Y = ya; Y <= yb; Y++) for (int X = xa; X <= xb; X++) { const float gx = X + 0.5f, gy = Y + 0.5f; const float w0 = ((v[1] - v[2]) * (gx - u[2]) + (u[2] - u[1]) * (gy - v[2])) / den, w1 = ((v[2] - v[0]) * (gx - u[2]) + (u[0] - u[2]) * (gy - v[2])) / den, w2 = 1.f - w0 - w1;
            if (w0 < -0.02f || w1 < -0.02f || w2 < -0.02f || done[(size_t)Y * W + X]) continue; float p[3], nr[3]; for (int i = 0; i < 3; i++) { p[i] = w0 * P(a)[i] + w1 * P(b)[i] + w2 * P(cc)[i]; nr[i] = w0 * Nn(a)[i] + w1 * Nn(b)[i] + w2 * Nn(cc)[i]; } const float nl = sqrtf(dot3(nr, nr)); if (nl > 1e-6f) for (int i = 0; i < 3; i++) nr[i] /= nl;
            uint8_t* o = t + ((size_t)Y * W + X) * 4; float hd[3] = {0, 0, 0}; if (isF && X >= W / 2 && wasSkin[(size_t)Y * (W / 2) + X - W / 2]) for (int i = 0; i < 3; i++) hd[i] = std::max(-25.f, std::min(25.f, o[i] - F[i]));   /* MPVR_BARE_NO_DARK_DEV1554: only real skin gives its detail */
            paint(p, nr, X, Y, o); if (isF) for (int i = 0; i < 3; i++) o[i] = (uint8_t)std::max(0.f, std::min(255.f, o[i] + hd[i])); done[(size_t)Y * W + X] = 1; painted++; bx0 = std::min(bx0, X); bx1 = std::max(bx1, X); by0 = std::min(by0, Y); by1 = std::max(by1, Y); } }
    /* padding: 8 rings around the painted islands copy their nearest painted texel */
    const int pad = std::max(4, 16 * W / 2048); for (int it = 1; it <= pad; it++) for (int Y = std::max(0, by0 - pad); Y <= std::min(H - 1, by1 + pad); Y++) for (int X = std::max(0, bx0 - pad); X <= std::min(W - 1, bx1 + pad); X++) { if (done[(size_t)Y * W + X]) continue;
        static const int ox[4] = {1, -1, 0, 0}, oy[4] = {0, 0, 1, -1}; for (int q = 0; q < 4; q++) { const int x2 = X + ox[q], y2 = Y + oy[q]; if (x2 < 0 || y2 < 0 || x2 >= W || y2 >= H || !done[(size_t)y2 * W + x2] || done[(size_t)y2 * W + x2] > it) continue; memcpy(t + ((size_t)Y * W + X) * 4, t + ((size_t)y2 * W + x2) * 4, 3); done[(size_t)Y * W + X] = (uint8_t)(it + 1); break; } }
    /* MPVR_BARE_NO_DARK_DEV1554: every texel of the hand half still in the glove's colours (outside the painted islands and their padding) becomes skin too,
       or the mipmaps bleed the dark glove into the rim (a dark dotted line around the finger roots and the thumb) */
    int ndark = 0; for (int y = 0; y < H; y++) for (int x = W / 2; x < W; x++) { if (done[(size_t)y * W + x] || wasSkin[(size_t)y * (W / 2) + x - W / 2]) continue; uint8_t* o = t + ((size_t)y * W + x) * 4;
        const float g = (float)(hsh(x, y, 77) % 7u) - 3.f; for (int k = 0; k < 3; k++) o[k] = (uint8_t)std::max(0.f, std::min(255.f, F[k] + g + 0.5f)); ndark++; }
    /* the glove's rim at the fingers pulled onto the fingers' skin (per hand) */
    int moved = 0, nreW1556 = 0, nThumb1557 = 0, nSlW1564 = 0, nIdx1565 = 0, nPad1565 = 0; std::vector<char> isTh1565(nv, 0);   /* MPVR_BARE_INDEX_SMOOTH_DEV1565: a palm point nearer the thumb than the index finger (not the thumb's sleeve) is laid on the OTHER fingers like its neighbours, not skipped: no bump and dimple at the index finger's root */
    for (int v = 0; v < nv; v++) { if (!fg[v]) continue; const uint8_t* J = vb + (size_t)v * 40 + 32; int db = J[0], bw = J[4]; for (int k = 1; k < 4; k++) if (J[4 + k] > bw) { bw = J[4 + k]; db = J[k]; } isTh1565[v] = db < 40 && db % 20 >= 3 && db % 20 <= 7; } float mmax = 0;
    for (int sd = 0; sd < 2; sd++) { std::vector<int> G, Fv; for (int v = 0; v < nv; v++) { const bool l = P(v)[0] < 0; if (l != (sd == 0)) continue; if (gl[v]) G.push_back(v); else if (fg[v]) Fv.push_back(v); }
        float tmin1564 = 1e9f; { const int o2 = sd == 0 ? 0 : 20; const float* A = bone6[o2 + 5]; float ax[3]; for (int k = 0; k < 3; k++) ax[k] = bone6[o2 + 6][k] - A[k]; const float al = sqrtf(dot3(ax, ax));
            if (al > 1e-6f) for (int f : Fv) { const uint8_t* J = vb + (size_t)f * 40 + 32; int db = J[0], bw = J[4]; for (int k = 1; k < 4; k++) if (J[4 + k] > bw) { bw = J[4 + k]; db = J[k]; } if (db >= 40 || db % 20 < 3 || db % 20 > 7) continue;
                float e[3]; for (int k = 0; k < 3; k++) e[k] = P(f)[k] - A[k]; tmin1564 = std::min(tmin1564, dot3(e, ax) / al); } }   /* where the thumb's own skin begins along the thumb */
        float ftmin1565[4] = {1e9f, 1e9f, 1e9f, 1e9f}; { const int o2 = sd == 0 ? 0 : 20;   /* MPVR_BARE_FINGER_SLEEVE_DEV1565: where each finger's own skin begins along its first bone */
            for (int f : Fv) { const uint8_t* J = vb + (size_t)f * 40 + 32; int db = J[0], bw = J[4]; for (int k = 1; k < 4; k++) if (J[4 + k] > bw) { bw = J[4 + k]; db = J[k]; } if (db >= 40 || db % 20 < 8) continue; const int fi = (db % 20 - 8) / 3; if (fi > 3) continue;
                const float* A = bone6[o2 + 8 + 3 * fi]; float ax[3], e[3]; for (int k = 0; k < 3; k++) { ax[k] = bone6[o2 + 9 + 3 * fi][k] - A[k]; e[k] = P(f)[k] - A[k]; } const float al = sqrtf(dot3(ax, ax)); if (al < 1e-6f) continue; ftmin1565[fi] = std::min(ftmin1565[fi], dot3(e, ax) / al); } }
        std::vector<float> mv((size_t)G.size() * 3, 0.f); std::vector<uint8_t> nwb((size_t)G.size() * 8, 0); std::vector<char> nwOn(G.size(), 0);   /* MPVR_BARE_THUMB_SKIN_DEV1556 */
        for (size_t gi = 0; gi < G.size(); gi++) { const float* g = P(G[gi]); float bd[6]; int bi[6]; for (int q = 0; q < 6; q++) { bd[q] = 1e9f; bi[q] = -1; }
            auto knn1565 = [&](bool noThumb) { for (int q = 0; q < 6; q++) { bd[q] = 1e9f; bi[q] = -1; }
                for (int f : Fv) { if (noThumb && isTh1565[f]) continue; const float* fp = P(f); const float dx = g[0] - fp[0], dy = g[1] - fp[1], dz = g[2] - fp[2], dd = dx * dx + dy * dy + dz * dz; if (dd >= bd[5]) continue; int q = 5; while (q > 0 && bd[q - 1] > dd) { bd[q] = bd[q - 1]; bi[q] = bi[q - 1]; q--; } bd[q] = dd; bi[q] = f; } };
            knn1565(false);
            if (bi[0] < 0) continue; float d0 = sqrtf(bd[0]); if (d0 >= 0.024f) continue; bool thR1560 = false; float thW1564 = -1.f;
            { const uint8_t* nb = vb + (size_t)bi[0] * 40; int bb = nb[32], bw = nb[36]; for (int k = 1; k < 4; k++) if (nb[36 + k] > bw) { bw = nb[36 + k]; bb = nb[32 + k]; } if (bb < 40 && bb % 20 >= 3 && bb % 20 <= 7) { nThumb1557++; const int o2 = bb >= 20 ? 20 : 0; const float* A = bone6[o2 + 5]; float ax[3], e[3]; for (int k = 0; k < 3; k++) { ax[k] = bone6[o2 + 6][k] - A[k]; e[k] = g[k] - A[k]; } const float al = sqrtf(dot3(ax, ax)); if (al < 1e-6f) continue;
                const float tg = dot3(e, ax) / al; if (tg < tmin1564 - 0.006f || d0 >= 0.008f) { knn1565(true); nIdx1565++; if (bi[0] < 0) continue; d0 = sqrtf(bd[0]); if (d0 >= 0.024f) continue; } else thW1564 = std::max(0.f, std::min(1.f, (tg - (tmin1564 - 0.006f)) / 0.006f)) * std::max(0.f, std::min(1.f, (0.008f - d0) / 0.004f)); nSlW1564++; } }   /* MPVR_BARE_THUMB_FOLLOW_DEV1564: only the glove's sleeve over the thumb's root (from 6 mm before the thumb's skin begins, within 8 mm of it) lies on the thumb like at the fingers and bends exactly WITH the thumb (its bones): no offset, no ring; the palm is not touched */   /* MPVR_BARE_THUMB_OVER_DEV1563: the palm at the thumb stays exactly the model (shape and bones) */   /* MPVR_BARE_THUMB_EDGE_DEV1560: at the thumb only its very edge (6 mm), the palm is not pulled to the thumb */   /* MPVR_BARE_THUMB_FLUSH_DEV1559: the thumb's root flush like the fingers again (with the 10.558 bones it bends with the thumb) */   /* MPVR_BARE_THUMB_ORIG_DEV1557: the thumb's root stays exactly as the model has it (as before 10.551) */ float fp[3] = {0, 0, 0}, fn[3] = {0, 0, 0}, sw2 = 0;
            float afall1565 = 1.f; if (thW1564 < 0.f && !thR1560) { const uint8_t* J = vb + (size_t)bi[0] * 40 + 32; int db = J[0], bw = J[4]; for (int k = 1; k < 4; k++) if (J[4 + k] > bw) { bw = J[4 + k]; db = J[k]; }
                if (db < 40 && db % 20 >= 8) { const int fi = std::min(3, (db % 20 - 8) / 3), o2 = db >= 20 ? 20 : 0; const float* A = bone6[o2 + 8 + 3 * fi]; float ax[3], e[3]; for (int k = 0; k < 3; k++) { ax[k] = bone6[o2 + 9 + 3 * fi][k] - A[k]; e[k] = g[k] - A[k]; } const float al = sqrtf(dot3(ax, ax));
                    if (al > 1e-6f && ftmin1565[fi] < 1e8f) afall1565 = std::max(0.f, std::min(1.f, (dot3(e, ax) / al - (ftmin1565[fi] - 0.008f)) / 0.006f)); } }
            if (afall1565 <= 0.f) { nPad1565++; continue; }   /* MPVR_BARE_FINGER_SLEEVE_DEV1565: the palm's pad before a finger's skin begins stays the model (it was pressed down up to 4.5 mm: a dimple and a bump at the index finger) */
            for (int q = 0; q < 6; q++) { if (bi[q] < 0) break; const float w = 1.f / (sqrtf(bd[q]) + 1e-4f); for (int k = 0; k < 3; k++) { fp[k] += P(bi[q])[k] * w; fn[k] += Nn(bi[q])[k] * w; } sw2 += w; }
            for (int k = 0; k < 3; k++) fp[k] /= sw2; const float nl = sqrtf(dot3(fn, fn)); if (nl < 1e-6f) continue; for (int k = 0; k < 3; k++) fn[k] /= nl;
            float e[3]; for (int k = 0; k < 3; k++) e[k] = g[k] - fp[k]; const float sdist = dot3(e, fn), fall = thW1564 >= 0.f ? thW1564 : thR1560 ? std::max(0.f, std::min(1.f, (0.006f - d0) / 0.003f)) : std::max(0.f, std::min(1.f, (0.024f - d0) / 0.009f)) * afall1565, m = std::min(0.f, (d0 < 0.003f ? 0.00015f : 0.0003f) - sdist) * fall;   /* MPVR_BARE_NO_DARK_DEV1554: the very rim ON the finger: no slit to see through */   /* MPVR_BARE_FLUSH_DEV1553: flush with the finger, a wider band */
            if (m < -1e-4f) { for (int k = 0; k < 3; k++) mv[gi * 3 + k] = fn[k] * m; moved++; mmax = std::max(mmax, -m); }
            if (fall > 0.f) {   /* MPVR_BARE_THUMB_SKIN_DEV1556: the pulled rim also bends WITH the finger: its bone weights blend into the finger's (the thumb's root bulged when it bent) */
                float acc[50] = {0};   /* MPVR_BARE_BONES50_DEV1558: the game's own palm bones 40..49 kept as they are (% 40 sent the right hand's to the left hand) */ const uint8_t* gb = vb + (size_t)G[gi] * 40; for (int q = 0; q < 4; q++) acc[std::min<int>(gb[32 + q], 49)] += (1.f - fall) * gb[36 + q] / 255.f;
                float sw3 = 0.f; for (int q = 0; q < 6; q++) { if (bi[q] < 0) break; sw3 += 1.f / (sqrtf(bd[q]) + 1e-4f); }
                for (int q = 0; q < 6; q++) { if (bi[q] < 0) break; const float w = fall / (sqrtf(bd[q]) + 1e-4f) / sw3; const uint8_t* fb = vb + (size_t)bi[q] * 40; for (int k = 0; k < 4; k++) acc[std::min<int>(fb[32 + k], 49)] += w * fb[36 + k] / 255.f; }
                int tb[4] = {0, 0, 0, 0}; float tw[4] = {0, 0, 0, 0}; for (int b = 0; b < 50; b++) { if (acc[b] <= tw[3]) continue; int q = 3; while (q > 0 && tw[q - 1] < acc[b]) { tw[q] = tw[q - 1]; tb[q] = tb[q - 1]; q--; } tw[q] = acc[b]; tb[q] = b; }
                const float ts = tw[0] + tw[1] + tw[2] + tw[3]; if (ts > 1e-6f) { int sum = 0; for (int q = 0; q < 4; q++) { const int w8 = (int)(tw[q] / ts * 255.f + 0.5f); nwb[gi * 8 + q] = (uint8_t)tb[q]; nwb[gi * 8 + 4 + q] = (uint8_t)w8; sum += w8; } nwb[gi * 8 + 4] = (uint8_t)(nwb[gi * 8 + 4] + 255 - sum); nwOn[gi] = 1; } }
            float* gn = Nn(G[gi]); float nn2[3]; for (int k = 0; k < 3; k++) nn2[k] = gn[k] * (1.f - fall) + fn[k] * fall; const float l2 = sqrtf(dot3(nn2, nn2)); if (l2 > 1e-6f) for (int k = 0; k < 3; k++) gn[k] = nn2[k] / l2; }   /* the same shading as the finger */
        for (size_t gi = 0; gi < G.size(); gi++) for (int k = 0; k < 3; k++) P(G[gi])[k] += mv[gi * 3 + k];
        for (size_t gi = 0; gi < G.size(); gi++) if (nwOn[gi]) { memcpy(vb + (size_t)G[gi] * 40 + 32, &nwb[gi * 8], 8); nreW1556++; }
        }
    int nOv1563 = 0; for (int sd = 0; sd < 0; sd++) {   /* off since 10.564: the sleeve lies on the thumb like at the fingers */   /* MPVR_BARE_THUMB_OVER_DEV1563: the thumb's own skin grows radially over the glove's sleeve where both are
        (0.4 mm above it, fading out 8 mm past the sleeve's end): the sleeve's edge is under the thumb, no ring, and nothing of the palm moves */
        const int o2 = sd == 0 ? 0 : 20; const float* A = bone6[o2 + 5]; float ax[3]; for (int k = 0; k < 3; k++) ax[k] = bone6[o2 + 6][k] - A[k]; const float al = sqrtf(dot3(ax, ax)); if (al < 1e-6f) continue; for (int k = 0; k < 3; k++) ax[k] /= al;
        std::vector<int> T, Gs; for (int v = 0; v < nv; v++) { if ((P(v)[0] < 0) != (sd == 0)) continue; if (gl[v]) { Gs.push_back(v); continue; } if (!fg[v]) continue; const uint8_t* J = vb + (size_t)v * 40 + 32; int db = J[0], bw = J[4]; for (int k = 1; k < 4; k++) if (J[4 + k] > bw) { bw = J[4 + k]; db = J[k]; } if (db < 40 && db % 20 >= 3 && db % 20 <= 7) T.push_back(v); }
        auto cyl = [&](const float* p, float& t, float* d) { float e[3]; for (int k = 0; k < 3; k++) e[k] = p[k] - A[k]; t = dot3(e, ax); for (int k = 0; k < 3; k++) d[k] = e[k] - ax[k] * t; };
        std::vector<float> want(T.size(), 0.f), tv(T.size()); std::vector<char> has(T.size(), 0); float tEnd = -1e9f;
        for (size_t i = 0; i < T.size(); i++) { float t, d[3]; cyl(P(T[i]), t, d); tv[i] = t; const float r = sqrtf(dot3(d, d)); if (r < 1e-5f) continue; float best = -1.f;
            for (int g : Gs) { float tg, dg[3]; cyl(P(g), tg, dg); if (fabsf(tg - t) > 0.0025f) continue; const float rg = sqrtf(dot3(dg, dg)); if (rg < 1e-5f || rg > r + 0.004f) continue; if (dot3(d, dg) / (r * rg) < 0.94f) continue; best = std::max(best, rg); }
            if (best > 0.f && best + 0.0004f > r && best - r < 0.004f) { want[i] = best + 0.0004f - r; has[i] = 1; tEnd = std::max(tEnd, t); } }
        float tS = 1e9f; for (size_t i = 0; i < T.size(); i++) tS = std::min(tS, tv[i]);
        for (size_t i = 0; i < T.size(); i++) { float g = want[i]; if (!has[i]) { float bd = 1e9f; for (size_t j = 0; j < T.size(); j++) { if (!has[j]) continue; float dd = 0; for (int k = 0; k < 3; k++) { const float q = P(T[j])[k] - P(T[i])[k]; dd += q * q; } if (dd < bd) { bd = dd; g = want[j]; } }
                if (bd > 1e8f) g = 0.f; g *= std::max(0.f, 1.f - (tv[i] - tEnd) / 0.008f); if (tv[i] < tEnd) g = 0.f; }
            g -= 0.0012f * std::max(0.f, 1.f - (tv[i] - tS) / 0.004f);   /* the thumb's own open edge sinks under the sleeve: the surfaces cross, no lip */
            if (fabsf(g) < 1e-5f) continue; float t, d[3]; cyl(P(T[i]), t, d); const float r = sqrtf(dot3(d, d)); if (r < 1e-5f) continue; for (int k = 0; k < 3; k++) P(T[i])[k] += d[k] / r * g; nOv1563++; } }
    int nTuck1564 = 0; {   /* MPVR_BARE_THUMB_TUCK_DEV1564: the sleeve's own open edge, where it still stood above the thumb's skin (up to 0.57 mm: a notch / gap),
       is covered: the thumb's skin rises 0.3 mm over it (smooth 5 mm bump); the sleeve and the palm are not moved */
        std::vector<uint64_t> ed; ed.reserve((size_t)nt * 3);
        for (int k = 0; k < nt; k++) for (int e = 0; e < 3; e++) { uint32_t x = ib[k * 3 + e], y = ib[k * 3 + (e + 1) % 3]; if (x > y) std::swap(x, y); ed.push_back((uint64_t)x << 32 | y); }
        std::sort(ed.begin(), ed.end()); std::vector<char> bv(nv, 0);
        for (size_t i = 0; i < ed.size();) { size_t j = i; while (j < ed.size() && ed[j] == ed[i]) j++; if (j - i == 1) { bv[(size_t)(ed[i] >> 32)] = 1; bv[(size_t)(ed[i] & 0xffffffffu)] = 1; } i = j; }
        std::vector<int> T; for (int v = 0; v < nv; v++) { if (!fg[v]) continue; const uint8_t* J = vb + (size_t)v * 40 + 32; int db = J[0], bw = J[4]; for (int k = 1; k < 4; k++) if (J[4 + k] > bw) { bw = J[4 + k]; db = J[k]; } if (db < 40 && db % 20 >= 3 && db % 20 <= 7) T.push_back(v); }
        std::vector<float> EP;
        for (int g = 0; g < 0; g++) { if (!gl[g] || !bv[g]) continue; const float* p = P(g); float bd[6]; int bi[6]; for (int q = 0; q < 6; q++) { bd[q] = 1e9f; bi[q] = -1; }
            for (int f : T) { if ((P(f)[0] < 0) != (p[0] < 0)) continue; const float dx = p[0] - P(f)[0], dy = p[1] - P(f)[1], dz = p[2] - P(f)[2], dd = dx * dx + dy * dy + dz * dz; if (dd >= bd[5]) continue; int q = 5; while (q > 0 && bd[q - 1] > dd) { bd[q] = bd[q - 1]; bi[q] = bi[q - 1]; q--; } bd[q] = dd; bi[q] = f; }
            if (bi[0] < 0 || bd[0] > 0.006f * 0.006f) continue; float fp[3] = {0, 0, 0}, fn[3] = {0, 0, 0}, sw = 0.f;
            for (int q = 0; q < 6; q++) { if (bi[q] < 0) break; const float w = 1.f / (sqrtf(bd[q]) + 1e-4f); for (int k = 0; k < 3; k++) { fp[k] += P(bi[q])[k] * w; fn[k] += Nn(bi[q])[k] * w; } sw += w; }
            for (int k = 0; k < 3; k++) fp[k] /= sw; const float nl = sqrtf(dot3(fn, fn)); if (nl < 1e-6f) continue; for (int k = 0; k < 3; k++) fn[k] /= nl;
            float e[3]; for (int k = 0; k < 3; k++) e[k] = p[k] - fp[k]; const float h = dot3(e, fn); if (h <= -0.0003f) continue;
            EP.push_back(p[0]); EP.push_back(p[1]); EP.push_back(p[2]); EP.push_back(h + 0.0003f); nTuck1564++; }
        std::vector<float> up(T.size(), 0.f);   /* the thumb's skin rises over those edge points in a smooth bump (5 mm), the sleeve itself is not moved */
        for (size_t i = 0; i < T.size(); i++) for (size_t j = 0; j < EP.size(); j += 4) { if ((EP[j] < 0) != (P(T[i])[0] < 0)) continue; const float dx = P(T[i])[0] - EP[j], dy = P(T[i])[1] - EP[j + 1], dz = P(T[i])[2] - EP[j + 2], dd = sqrtf(dx * dx + dy * dy + dz * dz);
            if (dd >= 0.005f) continue; const float q = 1.f - dd / 0.005f; up[i] = std::max(up[i], EP[j + 3] * q * q * (3.f - 2.f * q)); }
        for (size_t i = 0; i < T.size(); i++) { if (up[i] < 1e-6f) continue; const float* n = Nn(T[i]); const float nl = sqrtf(dot3(n, n)); if (nl < 1e-6f) continue; float d[3] = {n[0] / nl * up[i], n[1] / nl * up[i], n[2] / nl * up[i]}; for (int k = 0; k < 3; k++) P(T[i])[k] += d[k]; } }
    int nOv1560 = 0; {   /* MPVR_BARE_OVERLAP_DEV1560: the palm's rim ended edge to edge on the fingers' open ends (thumb: 0.16 mm): when the thumb moved, a thin
       crack opened between them. The open end of every finger shell now reaches 3 mm under the rim (and 0.5 mm inward), so there is skin under it */
        std::vector<uint64_t> ed; ed.reserve((size_t)nt * 3);
        for (int k = 0; k < nt; k++) for (int e = 0; e < 3; e++) { uint32_t x = ib[k * 3 + e], y = ib[k * 3 + (e + 1) % 3]; if (x > y) std::swap(x, y); ed.push_back((uint64_t)x << 32 | y); }
        std::sort(ed.begin(), ed.end()); std::vector<char> bv(nv, 0);
        for (size_t i = 0; i < ed.size();) { size_t j = i; while (j < ed.size() && ed[j] == ed[i]) j++; if (j - i == 1) { bv[(size_t)(ed[i] >> 32)] = 1; bv[(size_t)(ed[i] & 0xffffffffu)] = 1; } i = j; }
        std::vector<float> mvF((size_t)nv * 3, 0.f);
        for (int v = 0; v < nv; v++) { if (!fg[v] || !bv[v]) continue; const float* p = P(v); float best = 1e9f;
            for (int g = 0; g < nv; g++) { if (!gl[g] || ((P(g)[0] < 0) != (p[0] < 0))) continue; const float dx = P(g)[0] - p[0], dy = P(g)[1] - p[1], dz = P(g)[2] - p[2], dd = dx * dx + dy * dy + dz * dz; if (dd < best) best = dd; }
            if (best > 0.006f * 0.006f) continue;
            const uint8_t* J = vb + (size_t)v * 40 + 32; const uint8_t* Wt = J + 4; int db = J[0], bw = Wt[0]; for (int k = 1; k < 4; k++) if (Wt[k] > bw) { bw = Wt[k]; db = J[k]; }
            if (db >= 40) continue; const int o2 = db >= 20 ? 20 : 0, lb = db % 20; int b0, b1; if (lb >= 3 && lb <= 7) continue; else if (lb >= 8 && lb <= 19) { b0 = o2 + 8 + 3 * ((lb - 8) / 3); b1 = b0 + 1; } else continue;
            float ax[3]; for (int k = 0; k < 3; k++) ax[k] = bone6[b1][k] - bone6[b0][k]; const float al = sqrtf(dot3(ax, ax)); if (al < 1e-6f) continue;
            const float* n = Nn(v); for (int k = 0; k < 3; k++) mvF[(size_t)v * 3 + k] = -ax[k] / al * 0.003f - n[k] * 0.0005f; nOv1560++; }
        for (int v = 0; v < nv; v++) for (int k = 0; k < 3; k++) P(v)[k] += mvF[(size_t)v * 3 + k]; }
    LOG("MPVR_BARE_FINGER_SLEEVE_DEV1565 (%d palm pad points kept) MPVR_BARE_INDEX_SMOOTH_DEV1565 (%d palm points laid on the other fingers) MPVR_BARE_THUMB_TUCK_DEV1564 (%d sleeve edge points covered by the thumb) MPVR_BARE_THUMB_FOLLOW_DEV1564 (%d sleeve vertices follow the thumb) MPVR_BARE_THUMB_OVER_DEV1563 (%d thumb vertices over the sleeve) MPVR_BARE_OVERLAP_DEV1560 (%d finger-end vertices under the rim) MPVR_BARE_THUMB_FLUSH_DEV1559 MPVR_BARE_BONES50_DEV1558 MPVR_BARE_THUMB_ORIG_DEV1557 (%d vertices at the thumb left as the model) MPVR_BARE_THUMB_SKIN_DEV1556 (%d rim vertices bend with the fingers) MPVR_BARE_NO_DARK_DEV1554 (%d leftover glove texels made skin) MPVR_BARE_HANDS_DEV1551 MPVR_BARE_JOINTS_DEV1552 MPVR_BARE_FLUSH_DEV1553: bare hands from the model (joint creases from the bones): %d glove / %d finger vertices, %d knuckles (s %.0f..%.0f mm), %d texels painted (veins, tendons, knuckles, palm creases), %d rim vertices pulled onto the fingers (max %.1f mm), %d finger texels to the same tone, skin %.0f %.0f %.0f",
        nPad1565, nIdx1565, nTuck1564, nSlW1564, nOv1563, nOv1560, nThumb1557, nreW1556, ndark, ngl, nfg, (int)kn.size(), kn[0].s, kn[3].s, painted, moved, mmax * 1000.f, nfix, F[0], F[1], F[2]); }
static void gloves1546(uint8_t* t, int W, int H) {   /* MPVR_GLOVES_DEV1546: the hand half of the texture recoloured by the chosen gloves */
    const int g = std::max(0, std::min(4, (int)(::g_gloves1546 + 0.5f))); if (g == 0 || !t || W < 8 || H < 8) { LOG("MPVR_GLOVES_DEV1546: gloves %d (the original texture)", g); return; }
    if (g == 1) return;   /* MPVR_BARE_HANDS_DEV1551: made with the mesh in ready() */   /* MPVR_BARE_ONE_SKIN_DEV1550 */   /* MPVR_BARE_CLEAN_DEV1549 */
    auto skin = [](const uint8_t* c) { return c[0] > 90 && c[0] - c[1] > 16 && c[1] + 4 >= c[2] && (float)(c[0] - c[2]) > 0.2f * c[0]; };
    double sr = 0, sg = 0, sb = 0, sl = 0; int ns = 0; for (int y = H / 8; y < H * 7 / 8; y += 4) for (int x = W / 16; x < W * 7 / 16; x += 4) { const uint8_t* c = t + ((size_t)y * W + x) * 4; if (!skin(c)) continue; sr += c[0]; sg += c[1]; sb += c[2]; sl += 0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2]; ns++; }
    if (ns < 16) { sr = 214 * 16.0; sg = 168 * 16.0; sb = 140 * 16.0; sl = 180 * 16.0; ns = 16; } const float SR = (float)(sr / ns), SG = (float)(sg / ns), SB = (float)(sb / ns), SL = (float)(sl / ns);
    const float L[3] = {g == 3 ? 86.f : 34.f, g == 3 ? 54.f : 31.f, g == 3 ? 34.f : 30.f}; int nG = 0, nS = 0;
    double fr = 0, fg = 0, fb = 0; int nf = 0; for (int y = 0; y < H; y += 2) for (int x = W / 2; x < W; x += 2) { const uint8_t* c = t + ((size_t)y * W + x) * 4; if (!skin(c)) continue; fr += c[0]; fg += c[1]; fb += c[2]; nf++; }   /* MPVR_BARE_SKIN_DEV1548: the fingers' skin */
    const float FS[3] = {nf > 64 ? (float)(fr / nf) : SR, nf > 64 ? (float)(fg / nf) : SG, nf > 64 ? (float)(fb / nf) : SB}, AS[3] = {std::max(1.f, SR), std::max(1.f, SG), std::max(1.f, SB)};
    LOG("MPVR_BARE_SKIN_DEV1548: the fingers' skin %.0f %.0f %.0f (%d texels), the arm's %.0f %.0f %.0f", FS[0], FS[1], FS[2], nf, SR, SG, SB);
    for (int y = 0; y < H; y++) for (int x = W / 2; x < W; x++) { uint8_t* c = t + ((size_t)y * W + x) * 4; const bool sk = skin(c); const float lum = 0.3f * c[0] + 0.59f * c[1] + 0.11f * c[2];
        if (g == 1 || (g == 4 && sk) ) { if (sk) { nS++; continue; } const float f = std::max(0.85f, std::min(1.1f, 1.f + 0.1f * (lum - 70.f) / 70.f)); const uint8_t* a = t + ((size_t)y * W + (x - W / 2)) * 4; const bool as = skin(a);   /* MPVR_BARE_SKIN_DEV1548 */
            const uint32_t hs = (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u; const float nz = (float)((hs >> 9) % 13u) - 6.f;
            for (int k = 0; k < 3; k++) { const float b = as ? a[k] * (FS[k] / AS[k]) : FS[k]; c[k] = (uint8_t)std::max(0.f, std::min(255.f, b * f + nz)); } nG++; continue; }
        if (g == 4 && sk) continue;
        const float f = std::max(0.45f, std::min(1.9f, 0.55f + 0.9f * lum / std::max(40.f, (sk ? SL : 70.f)))); c[0] = (uint8_t)std::min(255.f, L[0] * f); c[1] = (uint8_t)std::min(255.f, L[1] * f); c[2] = (uint8_t)std::min(255.f, L[2] * f); nG++; }
    LOG("MPVR_GLOVES_DEV1546: gloves %d: %d texels of the hand recoloured (%d skin kept), the arm's skin %.0f %.0f %.0f", g, nG, nS, SR, SG, SB); }
static int s_nails1569 = 0;   /* MPVR_NAILS_DEV1569: texels painted as nails (for the log) */
static void nails1569(const uint8_t* vb, int nv, const uint32_t* ib, int ni, uint8_t* t, int W, int H) {   /* MPVR_NAILS_DEV1569: realistic nails on the bare fingertips (every glove choice: the fingers are skin):
       on each finger's last bone, the side away from the pad: a pink nail bed, a pale lunula at the cuticle, the free edge ivory and a touch translucent,
       a thin darker cuticle and side folds, fine lengthwise ridges, a soft sheen along the middle. Shapes from the model's bones and its real fingertip. */
    s_nails1569 = 0; if (!vb || !ib || !t || nv <= 0 || ni < 3 || W < 64 || H < 64) return; const int nt = ni / 3;
    auto P = [&](int v) { return (const float*)(vb + (size_t)v * 40); }; auto UVp = [&](int v) { return (const float*)(vb + (size_t)v * 40 + 24); };
    auto d3 = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    auto nz3 = [&](float* a) { const float l = sqrtf(d3(a, a)); if (l > 1e-9f) for (int k = 0; k < 3; k++) a[k] /= l; return l; };
    auto dom = [&](int v) { const uint8_t* J = vb + (size_t)v * 40 + 32; int db = J[0], bw = J[4]; for (int k = 1; k < 4; k++) if (J[4 + k] > bw) { bw = J[4 + k]; db = J[k]; } return db; };
    auto fing = [&](int db) { if (db >= 20) return -1; if (db == 7 || db == 6) return 0; if (db >= 8 && db <= 19) return 1 + (db - 8) / 3; return -1; };   /* the left hand's bones: thumb 5 6 7, fingers 8.. in threes */
    struct Nl { float A[3], a[3], up[3], sd[3], L, r, wmax; bool ok; } N[5];
    const float yv[3] = {0.f, 1.f, 0.f};
    for (int f = 0; f < 5; f++) { Nl& n = N[f]; n.ok = false; const int bD = f == 0 ? 7 : 8 + 3 * (f - 1) + 2, bP = bD - 1; memcpy(n.A, bone6[bD], 12); for (int k = 0; k < 3; k++) n.a[k] = bone6[bD][k] - bone6[bP][k]; if (nz3(n.a) < 1e-5f) continue;
        float L = 0.f, rs = 0.f; int c = 0; for (int v = 0; v < nv; v++) { if (P(v)[0] >= 0.f) continue; const int db = dom(v); if (db != bD) continue; float e[3]; for (int k = 0; k < 3; k++) e[k] = P(v)[k] - n.A[k]; const float s = d3(e, n.a); L = std::max(L, s); float q[3]; for (int k = 0; k < 3; k++) q[k] = e[k] - n.a[k] * s; rs += sqrtf(d3(q, q)); c++; }
        if (c < 8 || L < 0.008f) continue; n.L = L; n.r = rs / c;
        float up[3]; if (f == 0) { const float* I = bone6[9]; float aw[3]; for (int k = 0; k < 3; k++) aw[k] = n.A[k] - I[k]; nz3(aw); for (int k = 0; k < 3; k++) up[k] = 0.55f * yv[k] + 0.85f * aw[k]; }   /* the thumb: its nail looks up and away from the index finger */
        else memcpy(up, yv, 12);
        if (f == 0) { const float* hg = bone6[bD] + 3; float uh[3] = {hg[1] * n.a[2] - hg[2] * n.a[1], hg[2] * n.a[0] - hg[0] * n.a[2], hg[0] * n.a[1] - hg[1] * n.a[0]};   /* MPVR_NAILS_THUMB_DEV1571: the thumb's nail faces away from where its last joint bends (its hinge from DEV403) */
            if (nz3(uh) > 1e-5f) { if (d3(uh, up) < 0.f) for (int k = 0; k < 3; k++) uh[k] = -uh[k]; LOG("MPVR_NAILS_THUMB_DEV1571: the thumb's nail: was %.3f %.3f %.3f, by its joint %.3f %.3f %.3f (axis %.3f %.3f %.3f, %.0f deg apart)", up[0], up[1], up[2], uh[0], uh[1], uh[2], n.a[0], n.a[1], n.a[2], acosf(std::max(-1.f, std::min(1.f, d3(uh, up) / sqrtf(d3(up, up))))) * 57.2958f); { const float cx[3] = {n.a[1] * uh[2] - n.a[2] * uh[1], n.a[2] * uh[0] - n.a[0] * uh[2], n.a[0] * uh[1] - n.a[1] * uh[0]}; for (int k = 0; k < 3; k++) up[k] = 0.70711f * uh[k] - 0.70711f * cx[k]; } } }   /* MPVR_NAILS_THUMB_DEV1572: turned 45 deg about the thumb (the user's drawing: the 315 deg view) */
        const float s = d3(up, n.a); for (int k = 0; k < 3; k++) n.up[k] = up[k] - n.a[k] * s; if (nz3(n.up) < 1e-5f) continue;
        n.sd[0] = n.a[1] * n.up[2] - n.a[2] * n.up[1]; n.sd[1] = n.a[2] * n.up[0] - n.a[0] * n.up[2]; n.sd[2] = n.a[0] * n.up[1] - n.a[1] * n.up[0]; n.wmax = f == 0 ? 0.76f : 0.60f; n.ok = true; }
    auto hsh = [](int i, int j, int s) { return (uint32_t)((uint32_t)i * 73856093u ^ (uint32_t)j * 19349663u ^ (uint32_t)s * 83492791u); };
    auto vn = [&](float x, float y, int sd) { const int i = (int)floorf(x), j = (int)floorf(y); float fx = x - i, fy = y - j; fx = fx * fx * (3.f - 2.f * fx); fy = fy * fy * (3.f - 2.f * fy);
        auto v = [&](int a, int b) { return (float)(hsh(a, b, sd) % 2001u) / 1000.f - 1.f; }; return (v(i, j) * (1 - fx) + v(i + 1, j) * fx) * (1 - fy) + (v(i, j + 1) * (1 - fx) + v(i + 1, j + 1) * fx) * fy; };
    auto sm = [](float e0, float e1, float x) { float u = (x - e0) / (e1 - e0); u = u < 0.f ? 0.f : u > 1.f ? 1.f : u; return u * u * (3.f - 2.f * u); };
    std::vector<uint8_t> done((size_t)W * H, 0);
    for (int k = 0; k < nt; k++) { const int vv[3] = {(int)ib[k * 3], (int)ib[k * 3 + 1], (int)ib[k * 3 + 2]}; if (P(vv[0])[0] >= 0.f) continue; int f = -1; for (int i = 0; i < 3; i++) { const int g = fing(dom(vv[i])); if (g >= 0) f = g; } if (f < 0 || !N[f].ok) continue;
        const Nl& n = N[f]; float u[3], v[3]; for (int i = 0; i < 3; i++) { u[i] = UVp(vv[i])[0] * W; v[i] = UVp(vv[i])[1] * H; } const float den = (v[1] - v[2]) * (u[0] - u[2]) + (u[2] - u[1]) * (v[0] - v[2]); if (fabsf(den) < 1e-9f) continue;
        const int xa = std::max(0, (int)std::min({u[0], u[1], u[2]}) - 1), xb = std::min(W - 1, (int)std::max({u[0], u[1], u[2]}) + 1), ya = std::max(0, (int)std::min({v[0], v[1], v[2]}) - 1), yb = std::min(H - 1, (int)std::max({v[0], v[1], v[2]}) + 1);
        for (int Y = ya; Y <= yb; Y++) for (int X = xa; X <= xb; X++) { const float gx = X + 0.5f, gy = Y + 0.5f; const float w0 = ((v[1] - v[2]) * (gx - u[2]) + (u[2] - u[1]) * (gy - v[2])) / den, w1 = ((v[2] - v[0]) * (gx - u[2]) + (u[0] - u[2]) * (gy - v[2])) / den, w2 = 1.f - w0 - w1;
            if (w0 < -0.02f || w1 < -0.02f || w2 < -0.02f || done[(size_t)Y * W + X]) continue; float p[3]; for (int i = 0; i < 3; i++) p[i] = w0 * P(vv[0])[i] + w1 * P(vv[1])[i] + w2 * P(vv[2])[i];
            float e[3]; for (int i = 0; i < 3; i++) e[i] = p[i] - n.A[i]; const float s = d3(e, n.a) / n.L; float q[3]; for (int i = 0; i < 3; i++) q[i] = e[i] - n.a[i] * d3(e, n.a);
            const float qu = d3(q, n.up), qs = d3(q, n.sd); if (qu <= 0.f) continue; const float th = atan2f(qs, qu) / 1.5708f;   /* -1 .. 1 across the back of the finger */
            const float wx = fabsf(th) / n.wmax; if (wx > 1.15f) continue; const float dm = (n.L - d3(e, n.a)) * 1000.f; if (dm < 0.f) continue;   /* MPVR_NAILS_REAL_DEV1570: mm back from the fingertip */
            static const float kLen[5] = {13.0f, 10.5f, 11.0f, 10.0f, 8.0f}; const float dE = 2.2f, dS = 2.2f + kLen[f], v = (dm - dE) / (dS - dE);   /* 0 the free edge .. 1 the cuticle */
            const float vv = fabsf(2.f * v - 1.f), ex = v > 0.5f ? 2.4f : 3.6f, r = powf(powf(std::min(wx, 2.f), ex) + powf(std::min(vv, 2.f), ex), 1.f / ex);   /* a rounded nail: rounder at the cuticle */
            const float in = 1.f - sm(0.93f, 1.01f, r);
            const float rim = expf(-((r - 1.06f) / 0.05f) * ((r - 1.06f) / 0.05f)) * sm(0.25f, 0.55f, v) * 0.7f;   /* the cuticle and side folds, soft */
            if (in <= 0.003f && rim <= 0.02f) continue; uint8_t* o = t + ((size_t)Y * W + X) * 4; float c0[3] = {(float)o[0], (float)o[1], (float)o[2]};
            const float lu = sm(0.80f + 0.12f * wx * wx, 0.88f + 0.12f * wx * wx, v) * (1.f - sm(0.45f, 0.75f, wx)) * (f == 0 ? 0.6f : f == 4 ? 0.f : 0.22f);   /* the lunula: a small crescent at the cuticle */
            const float fe = 1.f - sm(0.04f, 0.10f, v);   /* the free edge: 1 mm, whiter */
            const float rid = 0.012f * sinf(th * (f == 0 ? 40.f : 32.f) + 1.7f * vn(th * 9.f, dm * 0.3f, 61 + f)) + 0.010f * vn(th * 22.f, dm * 0.6f, 71 + f);   /* fine lengthwise ridges */
            const float sh = 0.12f * expf(-((th / n.wmax + 0.2f) / 0.35f) * ((th / n.wmax + 0.2f) / 0.35f)) * sm(0.1f, 0.3f, v) * (1.f - sm(0.75f, 0.95f, v));   /* the sheen along the middle */
            float bed[3] = {c0[0] * 1.0f + 16.f, c0[1] * 0.91f + 8.f, c0[2] * 0.91f + 12.f}; const float pk = 1.f;
            const float lun[3] = {226.f, 208.f, 198.f}, fr[3] = {232.f, 222.f, 204.f}; float col[3];
            for (int i = 0; i < 3; i++) { float x = bed[i] * (1.f - lu * 0.45f) + lun[i] * lu * 0.45f; x = x * (1.f - fe * 0.7f) + (fr[i] * 0.85f + c0[i] * 0.15f) * fe * 0.7f; x *= 1.f + rid; x += sh * (255.f - x); col[i] = x; }
            const float rimC[3] = {0.88f, 0.82f, 0.82f}; for (int i = 0; i < 3; i++) { float x = c0[i] * (1.f - in) + col[i] * in; x *= 1.f - (1.f - rimC[i]) * rim * (1.f - in * 0.6f); o[i] = (uint8_t)std::max(0.f, std::min(255.f, x + 0.5f)); }
            done[(size_t)Y * W + X] = 1; s_nails1569++; } }
    LOG("MPVR_NAILS_DEV1569: %d nail texels painted; fingertips (mm along the last bone): thumb %.0f, index %.0f, middle %.0f, ring %.0f, little %.0f", s_nails1569, N[0].ok ? N[0].L * 1000.f : -1.f, N[1].ok ? N[1].L * 1000.f : -1.f, N[2].ok ? N[2].L * 1000.f : -1.f, N[3].ok ? N[3].L * 1000.f : -1.f, N[4].ok ? N[4].L * 1000.f : -1.f); }
/* MPVR_FINGER_WELD_DEV1571: the user: the fingers do not meet the palm to the micrometre (little gaps at the joins, the gun in the hand). The model is
   closed (0 open edges), but the bare-hand pass moved copies of one point apart (16 at each finger's base, up to 3.15 mm) and gave them other bone
   weights, so the base of each finger cracked open and bent apart. Every group of vertices at one place in the model is put back at one place
   (their mean), with one normal and one skin (the group's weights summed, the 4 biggest, 255 in all); the UVs stay (the texture's seams). */
static int s_weld1571 = 0, s_weldMx1571 = 0;
static void weld1571(const uint8_t* vb0, uint8_t* vb, int nv) {
    std::vector<int> ix(nv); for (int i = 0; i < nv; i++) ix[i] = i;
    auto q = [&](int i, int k) { float f; memcpy(&f, vb0 + (size_t)i * 40 + 4 * k, 4); return (long long)llroundf(f * 1e5f); };
    std::sort(ix.begin(), ix.end(), [&](int a, int b) { for (int k = 0; k < 3; k++) { const long long x = q(a, k), y = q(b, k); if (x != y) return x < y; } return a < b; });
    int groups = 0; float mx = 0.f;
    for (int s = 0; s < nv;) { int e = s + 1; while (e < nv && q(ix[e], 0) == q(ix[s], 0) && q(ix[e], 1) == q(ix[s], 1) && q(ix[e], 2) == q(ix[s], 2)) e++;
        if (e - s > 1) { float p[3] = {0, 0, 0}, n[3] = {0, 0, 0}, w[256] = {0}; bool diff = false;
            for (int g = s; g < e; g++) { const uint8_t* v = vb + (size_t)ix[g] * 40; float f[6]; memcpy(f, v, 24); for (int k = 0; k < 3; k++) { p[k] += f[k]; n[k] += f[3 + k]; } for (int k = 0; k < 4; k++) w[v[32 + k]] += v[36 + k];
                if (g > s && (memcmp(v, vb + (size_t)ix[s] * 40, 24) || memcmp(v + 32, vb + (size_t)ix[s] * 40 + 32, 8))) diff = true; }
            if (diff) { const float c = 1.f / (e - s); for (int k = 0; k < 3; k++) p[k] *= c; const float nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) + 1e-9f; for (int k = 0; k < 3; k++) n[k] /= nl;
                int b4[4] = {0, 0, 0, 0}; float v4[4] = {0, 0, 0, 0}; for (int b = 0; b < 256; b++) if (w[b] > v4[3]) { int j = 3; while (j > 0 && w[b] > v4[j - 1]) { v4[j] = v4[j - 1]; b4[j] = b4[j - 1]; j--; } v4[j] = w[b]; b4[j] = b; }
                const float sw = v4[0] + v4[1] + v4[2] + v4[3] + 1e-9f; int u8[4], tot = 0; for (int k = 0; k < 4; k++) { u8[k] = (int)(v4[k] / sw * 255.f + 0.5f); tot += u8[k]; } u8[0] += 255 - tot;
                for (int g = s; g < e; g++) { uint8_t* v = vb + (size_t)ix[g] * 40; float f[3]; memcpy(f, v, 12); for (int k = 0; k < 3; k++) mx = std::max(mx, fabsf(f[k] - p[k])); memcpy(v, p, 12); memcpy(v + 12, n, 12); for (int k = 0; k < 4; k++) { v[32 + k] = (uint8_t)(v4[k] > 0.f ? b4[k] : b4[0]); v[36 + k] = (uint8_t)u8[k]; } }
                groups++; } }
        s = e; }
    s_weld1571 = groups; s_weldMx1571 = (int)(mx * 1e6f);
    LOG("MPVR_FINGER_WELD_DEV1571: %d places of the model welded again (their copies %.2f mm apart at most, one skin each): the fingers closed to the palm", groups, mx * 1000.f); }
static bool ready() {
    if (bad) return false; const int q = std::max(0, std::min(3, (int)(g_remTexQ + 0.5f)));
    const int key1546 = q + 4 * std::max(0, std::min(4, (int)(::g_gloves1546 + 0.5f)));   /* MPVR_GLOVES_DEV1546: a new choice loads it again */
    if (key1546 == loadedQ) return nIdx > 0;
    loadedQ = key1546; char p[600]; int sz = q == 0 ? 512 : q == 1 ? 1024 : q == 2 ? 2048 : 4096;
    snprintf(p, sizeof p, "%s/ragnarock/fpsarms_%d.mpskin", g_root, sz); FILE* f = fopen(p, "rb");
    if (!f && q == 3) { snprintf(p, sizeof p, "%s/ragnarock/fpsarms_2048.mpskin", g_root); f = fopen(p, "rb"); }
    char mg[8]; uint32_t h[5];
    if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPSKIN01", 8) || fread(h, 4, 5, f) != 5 || h[4] != 40 || !h[0] || h[0] > 100000 || h[2] > 4096) { if (f) fclose(f); bad = true; LOG("MPVR_FPS_ARMS_DEV399: %s missing or damaged", p); return false; }
    std::vector<uint8_t> vb((size_t)h[0] * 40); std::vector<uint32_t> ib(h[1]); std::vector<uint8_t> tx((size_t)h[2] * h[3] * 4);
    const bool ok = fread(side6, 4, 12, f) == 12 && fread(bone6, 4, 240, f) == 240 && fread(vb.data(), 1, vb.size(), f) == vb.size() && fread(ib.data(), 4, h[1], f) == h[1] && fread(tx.data(), 1, tx.size(), f) == tx.size();
    fclose(f); if (!ok) { bad = true; return false; }
    for (int s2 = 0; s2 < 2; s2++) {   // DEV403: the thumb bends towards the middle of the palm (palm-down like the fingers twisted it)
        const int o = s2 * 20; const float* n0 = side6[s2] + 3; float c[3]; for (int k = 0; k < 3; k++) c[k] = 0.5f * (bone6[o + 2][k] + bone6[o + 11][k]) + 0.03f * n0[k];
        for (int b = o + 4; b < o + 8; b++) {
            float d[3], v[3], a[3]; for (int k = 0; k < 3; k++) { d[k] = b < o + 7 ? bone6[b + 1][k] - bone6[b][k] : bone6[b][k] - bone6[b - 1][k]; v[k] = c[k] - bone6[b][k]; }
            cross(d, v, a); if (dot(a, a) > 1e-12f) { norm(a); memcpy(bone6[b] + 3, a, 12); }
        }
    }
    for (int s2 = 0; s2 < 2; s2++) { const int o = s2 * 20; const float* R0 = bone6[o + 4]; const float* Wr = bone6[o + 2];   // DEV529: the palm's thumb side gets its own bone (40 + side)
        for (size_t v = 0; v < h[0]; v++) { uint8_t* r = &vb[v * 40]; float P[3]; memcpy(P, r, 12); uint8_t* J = r + 32; uint8_t* Wt = r + 36;
            int hs = -1; for (int k = 0; k < 4; k++) if ((J[k] == o + 2 || J[k] == o + 3) && Wt[k] > 0 && (hs < 0 || Wt[k] > Wt[hs])) hs = k; if (hs < 0) continue;
            float d[3], e[3], q[3]; for (int k = 0; k < 3; k++) { d[k] = Wr[k] - R0[k]; e[k] = P[k] - R0[k]; } const float dl = dot(d, d), u = dl > 1e-9f ? fmaxf(0.f, fminf(1.f, dot(e, d) / dl)) : 0.f;
            for (int k = 0; k < 3; k++) q[k] = e[k] - d[k] * u; const float t = fmaxf(0.f, 1.f - sqrtf(dot(q, q)) / 0.035f) * (1.f - 0.6f * u); const int mv = (int)(Wt[hs] * t + 0.5f); if (t <= 0.02f || mv <= 0) continue;
            int fr = -1; for (int k = 0; k < 4; k++) if (Wt[k] == 0) { fr = k; break; }
            if (fr < 0) { int sm = -1; for (int k = 0; k < 4; k++) if (k != hs && (sm < 0 || Wt[k] < Wt[sm])) sm = k; Wt[hs] = (uint8_t)(Wt[hs] + Wt[sm]); Wt[sm] = 0; fr = sm; }
            const int m2 = std::min<int>(mv, Wt[hs]); Wt[hs] = (uint8_t)(Wt[hs] - m2); Wt[fr] = (uint8_t)m2; J[fr] = (uint8_t)(40 + s2); } }
    for (int s2 = 0; s2 < 2; s2++) { const int o = s2 * 20; const float* Wr = bone6[o + 2];   // DEV637: the palm's skin along each of the three fingers' roots: their own bones, more towards the knuckle
        for (size_t v = 0; v < h[0]; v++) { uint8_t* r = &vb[v * 40]; float P[3]; memcpy(P, r, 12); uint8_t* J = r + 32; uint8_t* Wt = r + 36;
            int hs = -1; for (int k = 0; k < 4; k++) if ((J[k] == o + 2 || J[k] == o + 3) && Wt[k] > 0 && (hs < 0 || Wt[k] > Wt[hs])) hs = k; if (hs < 0) continue;
            int bf = -1; float bd = 1e9f, bu = 0.f; for (int fi = 1; fi < 5; fi++) { const float* F = bone6[o + 8 + (fi - 1) * 3]; float d[3], e[3], q[3]; for (int k = 0; k < 3; k++) { d[k] = F[k] - Wr[k]; e[k] = P[k] - Wr[k]; } const float dl = dot(d, d), u = dl > 1e-9f ? fmaxf(0.f, fminf(1.f, dot(e, d) / dl)) : 0.f; for (int k = 0; k < 3; k++) q[k] = e[k] - d[k] * u; const float qd = sqrtf(dot(q, q)); if (qd < bd) { bd = qd; bf = fi; bu = u; } }
            const float ru = fmaxf(0.f, fminf(1.f, (bu - 0.2f) / 0.6f)), t = fmaxf(0.f, 1.f - bd / 0.02f) * ru * ru * (3.f - 2.f * ru); const int mv = (int)(Wt[hs] * t + 0.5f); if (bf < 0 || t <= 0.02f || mv <= 0) continue;
            int fr = -1; for (int k = 0; k < 4; k++) if (Wt[k] == 0) { fr = k; break; }
            if (fr < 0) { int sm = -1; for (int k = 0; k < 4; k++) if (k != hs && (sm < 0 || Wt[k] < Wt[sm])) sm = k; Wt[hs] = (uint8_t)(Wt[hs] + Wt[sm]); Wt[sm] = 0; fr = sm; }
            const int m2 = std::min<int>(mv, Wt[hs]); Wt[hs] = (uint8_t)(Wt[hs] - m2); Wt[fr] = (uint8_t)m2; J[fr] = (uint8_t)(bf == 1 ? 48 + s2 : 42 + s2 * 3 + bf - 2); } }
    if ((int)(::g_gloves1546 + 0.5f) == 1) { const std::vector<uint8_t> vb0_1571(vb.begin(), vb.end()); bare1551(vb.data(), (int)h[0], ib.data(), (int)h[1], tx.data(), (int)h[2], (int)h[3]); weld1571(vb0_1571.data(), vb.data(), (int)h[0]); }   /* MPVR_BARE_HANDS_DEV1551 + MPVR_FINGER_WELD_DEV1571 */
    {   /* MPVR_KNUCKLE_1222: sharp knuckles: every finger / thumb vertex's weights to the power 2.6 (the blend over a few mm, not the whole bone) */
        int nS = 0; for (size_t v = 0; v < h[0]; v++) { uint8_t* J = &vb[v * 40 + 32]; uint8_t* Wt = &vb[v * 40 + 36]; bool fg = false; for (int k = 0; k < 4; k++) { const int b = J[k] % 20; if (Wt[k] && J[k] < 40 && b >= 4) fg = true; if (Wt[k] && J[k] >= 40) fg = true; } if (!fg) continue;
            float w[4], t = 0; for (int k = 0; k < 4; k++) { w[k] = powf(Wt[k] / 255.f, 2.6f); t += w[k]; } if (t <= 0) continue; int sum = 0, big = 0; for (int k = 0; k < 4; k++) { Wt[k] = (uint8_t)lrintf(w[k] / t * 255.f); sum += Wt[k]; if (Wt[k] > Wt[big]) big = k; } Wt[big] = (uint8_t)(Wt[big] + 255 - sum); nS++; }
        LOG("MPVR_KNUCKLE_1222: %d finger places sharpened at the knuckles", nS); }
    for (int b = 40; b < 50; b++) m_id(D[b]);
    if (!prog) {
        const char* vs = "#version 300 es\nlayout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec2 aT; layout(location=3) in vec4 aJ; layout(location=4) in vec4 aW;\n"
                         "uniform mat4 uVP; uniform mat4 uB[50]; uniform vec2 uSel; out vec2 vT; out vec3 vN; out float vH;\n"
                         "void main(){ vH = (aJ.x>=uSel.x&&aJ.x<=uSel.y?aW.x:0.0)+(aJ.y>=uSel.x&&aJ.y<=uSel.y?aW.y:0.0)+(aJ.z>=uSel.x&&aJ.z<=uSel.y?aW.z:0.0)+(aJ.w>=uSel.x&&aJ.w<=uSel.y?aW.w:0.0);\n"
                         " mat4 S = uB[int(aJ.x)]*aW.x + uB[int(aJ.y)]*aW.y + uB[int(aJ.z)]*aW.z + uB[int(aJ.w)]*aW.w; vT=aT; vN=normalize(mat3(S)*aN); gl_Position=uVP*(S*vec4(aP,1.0)); }";
        const char* fs = "#version 300 es\nprecision mediump float; in vec2 vT; in vec3 vN; in float vH; uniform sampler2D uTex; out vec4 o;\n"
                         "void main(){ vec3 c=mix(texture(uTex,vT).rgb,vec3(1.0,0.78,0.15),0.55*vH); float l=0.45+0.55*max(dot(normalize(vN),normalize(vec3(-0.3,0.8,0.4))),0.0); o=vec4(c*l,1.0); }";
        fs = ::lamp_fs1193(fs);   /* MPVR_HOUSE_LAMP_1193 */
        auto sh = [](GLenum t, const char* s) { GLuint x = glCreateShader(t); glShaderSource(x, 1, &s, nullptr); glCompileShader(x); return x; };
        GLuint a = sh(GL_VERTEX_SHADER, vs), b = sh(GL_FRAGMENT_SHADER, fs); prog = glCreateProgram(); glAttachShader(prog, a); glAttachShader(prog, b); glLinkProgram(prog); glDeleteShader(a); glDeleteShader(b);
        GLint lk = 0; glGetProgramiv(prog, GL_LINK_STATUS, &lk); if (!lk) { LOG("MPVR_FPS_ARMS_DEV399: shader failed"); glDeleteProgram(prog); prog = 0; bad = true; return false; }
        ::lamp_reg1193(prog);
        uVP = glGetUniformLocation(prog, "uVP"); uB = glGetUniformLocation(prog, "uB"); uTex = glGetUniformLocation(prog, "uTex"); uSel = glGetUniformLocation(prog, "uSel");
    }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    if (!vao) { glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo); glGenBuffers(1, &ibo); glGenTextures(1, &tex); }
    { s_hg1303.clear(); for (size_t v = 0; v + 1 < (size_t)h[0]; v += 2) { const uint8_t* r = &vb[v * 40]; HgV1303 q; memcpy(q.p, r, 12); memcpy(q.n, r + 12, 12); for (int k = 0; k < 4; k++) { q.j[k] = r[32 + k] < 50 ? r[32 + k] : 0; q.w[k] = r[36 + k] / 255.f; } s_hg1303.push_back(q); } LOG("MPVR_MAG_HANDGEO_1303: %zu hand vertices kept for contacts", s_hg1303.size()); }   /* MPVR_MAG_HANDGEO_1303 */
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)vb.size(), vb.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 40, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 40, (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 40, (void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, GL_FALSE, 40, (void*)32);
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_TRUE, 40, (void*)36);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)ib.size() * 4, ib.data(), GL_STATIC_DRAW);
    gloves1546(tx.data(), (int)h[2], (int)h[3]); nails1569(vb.data(), (int)h[0], ib.data(), (int)h[1], tx.data(), (int)h[2], (int)h[3]);   /* MPVR_NAILS_DEV1569 */ glBindTexture(GL_TEXTURE_2D, tex); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tx.data()); glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); glBindTexture(GL_TEXTURE_2D, pTex);
    nIdx = (int)h[1]; LOG("MPVR_FPS_ARMS_DEV399: %s loaded, %u triangles", p, h[1] / 3); return true;
}
static bool active() { return g_handsModel > 0.5f && ready(); }
static bool visible[2];
// DEV403: the weapon a hand holds (holster key 1..13, 0 = another one, -1 = none) and the per weapon finger table (grip 5, foregrip 5, %),
// <root>/mpvr_fingers.txt, written a little after a change; the VR BODY rows edit the weapon chosen there (it follows the weapon taken in hand)
static bool fMenu;   // DEV487: vr_hands.h: the menu (house) is drawn: the play guns are not the hands'
static void set_menu(bool m) { fMenu = m; }
static bool fp_key_set1145(int w);   /* DEV1145 */
static bool slide_key1527(int k) { return (k >= 35 && k <= 39) || k == 41 || k == 78 || k == 84 || k == 86 || k == 88 || k == 92; }   /* a slide / charging handle (house and game models) */
static float s_rawO1530[2][3], s_rawZ1530[2][3]; static double s_rawAT1530[2] = {-10.0, -10.0};
void raw_aim1530(int s, const float* O, const float* Z) { if (s < 0 || s > 1) return; memcpy(s_rawO1530[s], O, 12); memcpy(s_rawZ1530[s], Z, 12); s_rawAT1530[s] = now_s(); }   /* MPVR_SLIDE_RACK_AIM_DEV1530: the real controller */
static float s_cx1529 = -1.f, s_cy1529 = -1.f;   /* MPVR_SLIDE_RACK_WINDOW2_DEV1529: where the slide hand aims on the panel (px) */
static void rk_rect1529(int b, int& x0, int& y0, int& x1, int& y1) { const int c = b & 1, r = b >> 1; x0 = c ? 164 : 8; x1 = c ? 312 : 156; y0 = 26 + r * 36; y1 = y0 + 32; }
static int rk_btn1529(float px, float py) { for (int b = 0; b < 10; b++) { int x0, y0, x1, y1; rk_rect1529(b, x0, y0, x1, y1); if (px >= x0 && px < x1 && py >= y0 && py < y1) return b; } return -1; }
static int rk_hand1525() { if (g_fedGrip < 2.5f) return -1; for (int h = 0; h < 2; h++) { const int k = ::magsys_hand_key_mv(h); if (slide_key1527(k)) return h; } return -1; }   /* MPVR_SLIDE_RACK_FINGERS_DEV1525: the hand on a slide in the SLIDE RACK tab */
static bool s_wdDirty1596;
static int held_key(int h) {
    { const int lk = ::armory_case_lid_key(h); if (lk >= 0) return lk; }   /* MPVR_CASE_LID_DEV1276: the hand on the case lid */
    { const int sk = ::sword1210_key(h); if (sk >= 0) return sk; }   /* MPVR_SWORD_GRIP_1210 */
    if (::tv_key1338(h) >= 0) return 109;   /* MPVR_REMOTE_1338 */
    if (::log_hand_g1195(h)) return 106;   /* MPVR_LOG_GRIP_1196 */
    if (::wd_on1596(h)) return 105;   /* MPVR_WARDROBE_GRIP_DEV1596 */
    if (h >= 0 && h < 2 && ::g_knobHold[h]) return 33;   // DEV807: the hand on the cabinet knob
    if (!fMenu && h >= 0 && ::holster_lt_hand() == h) return 14 + 29 - 20;   // DEV631: the lighter in the game
    { HostHand ph; if (!fMenu && h >= 0 && ::holster_pk_hand(&ph) == h) return 14 + 30 - 20; }   // DEV671: the bottle from the belt
    { const int dh = ::mpvr_discman_hand(); if (dh == h) return 27; if (::mpvr_book_hand(h) >= 0) return 28; const int pp = ::mpvr_prop_hand(h); if (pp >= 0 && pp < 4) return 29 + pp; }   // DEV553
    { const int ck = ::armory_case_hand_key(h); if (ck >= 0) return ck; }   /* MPVR_CASE_HOLD_DEV1267: the case in this hand */
    { const int mk = ::magsys_hand_key_mv(h); if (mk >= 0 && !(((mk >= 35 && mk <= 39) || mk == 41) && ::g_fedOn < 0.5f && !fp_key_set1145(mk))) return mk; }   /* DEV1145: a charging part's key only once calibrated */   /* DEV1088: the magazine in the hand / the palm pushing it home */
    { const bool play = !fMenu && (g_gun[0].valid || g_gun[1].valid); const int t = play ? -1 : armory_held_type(h);   // DEV499: ammo / items in the hand: key 0
        if (t >= 20 && t <= 32) return 14 + t - 20; if (!fMenu && gun_item_in_hand(h)) { const int gt = gun_item_type_in_hand(h); return gt >= 20 && gt <= 32 ? 14 + gt - 20 : 0; } }   /* DEV501: each item type its own key */
    if (!fMenu && (g_gun[0].valid || g_gun[1].valid) && holster_hand_free(h)) return -1;   // DEV484: play: nothing in this hand (the game's weapon is in a holster)
    for (int i = 0; i < 2; i++) if (!fMenu && g_gun[i].valid && g_gun[i].ws && g_gun[i].left == (h == 0)) { const int k = holster_ground_key(*(const int*)((const uint8_t*)g_gun[i].ws + 0x2d0)); const int kk = k >= 1 && k <= 13 ? k : 0; return kk; }   /* DEV1181: Anton = the pump's key 5 */   /* DEV1170: Anton's own finger key */
    {   // DEV413: the house / main menu: the HD model the hand holds there (armory)
        const int r = g_repHeld[h];
        if (h >= 0 && h < 2 && r >= 0 && r <= 9 && now_s() - g_repHeldT[h] < 0.3) return r == 9 ? 5 : r == 0 ? 5 : r == 1 ? 3 : r == 3 ? 4 : r == 4 ? 6 : r == 5 ? 7 : r == 6 ? 11 : r == 7 ? 9 : r == 8 ? 10 : 1;   /* DEV449: + the Uzi (Ingram) */
    }
    return -1;
}
static int s_khint1590 = -1;   /* MPVR_OWN_KEY_HAND_DEV1590 */ static int vkey1590(int w, int h) {   /* an added weapon's own key: the weapon IN HAND h only */
    if (w == 5 && ::armory_anton_held(h)) return 42; if (w == 6 && ::armory_stk_hand(h)) return 75;   /* MPVR_STRIKER_DEV1311 */ if (w == 4 && ::armory_dbl_hand(h)) return 73;   /* MPVR_DBL_DEV1299 */ if (w == 3 && ::armory_rev_hand(h)) return 68; if (w == 3 && ::armory_flint_hand(h)) return 43; if (w == 3 && ::armory_wd_hand(h)) return 76; if ((w == 1 || w == 2) && ::armory_gb_hand(h)) return 82; if (w == 3 && ::armory_gd_hand(h)) return 85; if (w == 6 && ::armory_gj_hand(h)) return 96; if (w == 11 && ::armory_gy_hand(h)) return 95; if (w == 4 && ::armory_gz_hand(h)) return 94; if (w == 5 && ::armory_msb_hand(h)) return 104; if (w == 5 && ::armory_gq_hand(h)) return 93; if ((w == 10) && ::armory_gs_hand(h)) return 91; if ((w == 9) && ::armory_gc_hand(h)) return 89; if ((w == 7 || w == 8) && ::armory_gi_hand(h)) return 87;   /* MPVR_GAME_DEAGLE_DEV1372 */   /* MPVR_GAME_BERETTA_DEV1371 */   /* MPVR_WILDEY_DEV1324 */ if (w == 10 && ::armory_mn_hand(h)) return 79;   /* MPVR_MOSIN_DEV1346 */ if (w == 9 && ::armory_akm_hand(h)) return 44; return w; }
static int vkeyh1590(int w, int h) { if (w < 1 || w > 13) return w;
    if (h == 0 || h == 1) { const int r = vkey1590(w, h); if (r != w || held_key(h) == w || held_key(1 - h) == w) return r; }   /* this hand's weapon; the other one only when neither hand is known to hold this type (just let go) */
    else { const bool a = held_key(0) == w, b = held_key(1) == w; if (a || b) return vkey1590(w, a && b ? (s_khint1590 >= 0 ? s_khint1590 : 1) : a ? 0 : 1); }
    for (int o = 0; o < 2; o++) { const int r = vkey1590(w, o); if (r != w) return r; } return w; }
static int own1210(int w, int h = -1) { return vkeyh1590(w == 42 ? 5 : w, h); }   /* MPVR_OWN_CAL_DEV1210 */
static float fcTab[FP_KEYS][10]; static bool fcHas1210[FP_KEYS]; static int fcW = -1, fcSave, fcHeld = -2; static bool fcLoaded;
static void fc_sync() {
    char p[600]; snprintf(p, sizeof p, "%s/mpvr_fingers.txt", g_root);
    if (!fcLoaded) { fcLoaded = true; for (auto& r : fcTab) for (float& v : r) v = 100.f; FILE* f = fopen(p, "r"); int w; float v[10];
        if (f) { while (fscanf(f, "%d %f %f %f %f %f %f %f %f %f %f", &w, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, v + 9) == 11) if (w >= 0 && w < FP_KEYS) { memcpy(fcTab[w], v, 40); fcHas1210[w] = true; } fclose(f); }
        for (int q = 0; q < 3; q++) { const int o = 42 + q, b = q == 0 ? 5 : q == 1 ? 3 : 9; if (!fcHas1210[o]) memcpy(fcTab[o], fcTab[b], 40); } if (!fcHas1210[68]) memcpy(fcTab[68], fcTab[3], 40); if (!fcHas1210[73]) memcpy(fcTab[73], fcTab[4], 40);   /* MPVR_DBL_DEV1299 */ if (!fcHas1210[75]) memcpy(fcTab[75], fcTab[6], 40);   /* MPVR_STRIKER_DEV1311 */ if (!fcHas1210[76]) memcpy(fcTab[76], fcTab[3], 40); if (!fcHas1210[77]) memcpy(fcTab[77], fcTab[16], 40); if (!fcHas1210[78]) memcpy(fcTab[78], fcTab[36], 40); if (!fcHas1210[82]) memcpy(fcTab[82], fcTab[1], 40); if (!fcHas1210[83]) memcpy(fcTab[83], fcTab[14], 40); if (!fcHas1210[84]) memcpy(fcTab[84], fcTab[35], 40); if (!fcHas1210[85]) memcpy(fcTab[85], fcTab[3], 40); if (!fcHas1210[86]) memcpy(fcTab[86], fcTab[36], 40); if (!fcHas1210[97]) memcpy(fcTab[97], fcTab[37], 40); if (!fcHas1210[96]) memcpy(fcTab[96], fcTab[6], 40); if (!fcHas1210[95]) memcpy(fcTab[95], fcTab[11], 40); if (!fcHas1210[94]) memcpy(fcTab[94], fcTab[4], 40); if (!fcHas1210[93]) memcpy(fcTab[93], fcTab[5], 40); if (!fcHas1210[104]) memcpy(fcTab[104], fcTab[5], 40);   /* MPVR_MOSSBERG_GRIP_DEV1473 */ if (!fcHas1210[91]) memcpy(fcTab[91], fcTab[10], 40); if (!fcHas1210[92]) memcpy(fcTab[92], fcTab[39], 40); if (!fcHas1210[89]) memcpy(fcTab[89], fcTab[9], 40); if (!fcHas1210[90]) memcpy(fcTab[90], fcTab[41], 40); if (!fcHas1210[87]) memcpy(fcTab[87], fcTab[7], 40); if (!fcHas1210[88]) memcpy(fcTab[88], fcTab[38], 40);   /* MPVR_GAME_DEAGLE_DEV1372 */   /* MPVR_GAME_BERETTA_DEV1371 */   /* MPVR_WILDEY_DEV1324 */ if (!fcHas1210[79]) memcpy(fcTab[79], fcTab[10], 40); if (!fcHas1210[80]) memcpy(fcTab[80], fcTab[39], 40);   /* MPVR_MOSIN_DEV1346 */ if (!fcHas1210[81]) memcpy(fcTab[81], fcTab[58], 40);   /* MPVR_PU_DEV1347 */   /* DEV1246: the revolver from the Deagle */ }   /* DEV1210: own, from the base */
    const int h = held_key(1) >= 0 ? held_key(1) : held_key(0); if (h != fcHeld) { fcHeld = h; const int h5 = h == 42 ? 5 : h; if (h5 >= 0 && h5 < 14) g_fcWeapon = (float)h5; }   /* MPVR_ANTON_ALL_DEV1174: Anton = the pump */   // the weapon taken in hand
    const int w = std::max(0, std::min(13, (int)(g_fcWeapon + 0.5f)));
    const int wo1210 = own1210(w, held_key(1) >= 0 ? 1 : 0); if (wo1210 != fcW) { fcW = wo1210; memcpy(g_fcEdit, fcTab[wo1210], 40); }
    else if (memcmp(g_fcEdit, fcTab[wo1210], 40)) { memcpy(fcTab[wo1210], g_fcEdit, 40); fcSave = 90; }
    if (fcSave > 0 && --fcSave == 0) { FILE* f = fopen(p, "w"); if (f) { for (int i = 0; i < FP_KEYS; i++) { fprintf(f, "%d", i); for (float v : fcTab[i]) fprintf(f, " %g", v); fprintf(f, "\n"); } fclose(f); LOG("MPVR_FINGERS_DEV403: %s saved", p); } }
}
// the grab: each finger follows the grip on its own spring (index first, the pinky and the thumb a little later, a slight squeeze past the hold)
static float spC[2][5], spV[2][5]; static double spT[2];
static void spring(int s, float g, bool on, float* out) {
    const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    const float dt = spT[s] > 0 ? fminf(0.05f, (float)(now - spT[s])) : 0.f; spT[s] = now; static const float w[5] = {11.f, 22.f, 18.f, 15.f, 13.f};
    for (int i = 0; i < 5; i++) {
        if (!on) { spC[s][i] = g; spV[s][i] = 0.f; }
        else if (dt > 0) { spV[s][i] += (w[i] * w[i] * (g - spC[s][i]) - 2.f * 0.62f * w[i] * spV[s][i]) * dt; spC[s][i] += spV[s][i] * dt; }
        out[i] = fminf(1.15f, fmaxf(-0.1f, spC[s][i]));
    }
}
// DEV406 MPVR_HAND_WEAPON_CAL_DEV406: the hand on each weapon, per hands model (ORIGINAL / FPS ARMS): BOTH HANDS + that hand's own (cm, deg), added to
// the hand's place while it holds that weapon (the foregrip hand: the other hand's weapon); <root>/mpvr_handcal.txt, saved a little after a change
static float hcTab[3][FP_KEYS][3][6], hcCur[2][6]; static int hcm1034() { return g_handsModel > 1.5f ? 2 : g_handsModel > 0.5f ? 1 : 0; }   /* DEV1034: MAX BODY has its own table */ static int hcKey = -1, hcSave, hcHeld = -2; static bool hcLoaded;
static void hc_update(int s) {
    char p[600]; snprintf(p, sizeof p, "%s/mpvr_handcal.txt", g_root);
    if (!hcLoaded) { hcLoaded = true; FILE* f = fopen(p, "r"); int m, w, c; float v[6]; bool own1034 = false;
        if (f) { while (fscanf(f, "%d %d %d %f %f %f %f %f %f", &m, &w, &c, v, v + 1, v + 2, v + 3, v + 4, v + 5) == 9) { if (m == 2) own1034 = true; if (m >= 0 && m < 3 && w >= 0 && w < FP_KEYS && c >= 0 && c < 3) memcpy(hcTab[m][w][c], v, 24); } fclose(f); } if (!own1034) memcpy(hcTab[2], hcTab[1], sizeof hcTab[1]);
        for (int q = 0; q < 3; q++) { const int o = 42 + q, b = q == 0 ? 5 : q == 1 ? 3 : 9; bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][o][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][o], hcTab[a][b], sizeof hcTab[a][b]); } { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][68][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][68], hcTab[a][3], sizeof hcTab[a][3]); } { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][73][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][73], hcTab[a][4], sizeof hcTab[a][4]); }   /* MPVR_DBL_DEV1299 */ { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][75][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][75], hcTab[a][6], sizeof hcTab[a][6]); }   /* MPVR_STRIKER_DEV1311 */ { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][76][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][76], hcTab[a][3], sizeof hcTab[a][3]); }   /* MPVR_WILDEY_DEV1324 */ { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][82][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][82], hcTab[a][1], sizeof hcTab[a][1]); }   /* MPVR_GAME_BERETTA_DEV1371 */ { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][85][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][85], hcTab[a][3], sizeof hcTab[a][3]); }   /* MPVR_GAME_DEAGLE_DEV1372 */ { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][96][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][96], hcTab[a][6], sizeof hcTab[a][6]); } { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][95][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][95], hcTab[a][11], sizeof hcTab[a][11]); } { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][94][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][94], hcTab[a][4], sizeof hcTab[a][4]); } { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][93][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][93], hcTab[a][5], sizeof hcTab[a][5]); } { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][104][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][104], hcTab[a][5], sizeof hcTab[a][5]); }   /* MPVR_MOSSBERG_GRIP_DEV1473 */ { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][91][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][91], hcTab[a][10], sizeof hcTab[a][10]); } { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][89][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][89], hcTab[a][9], sizeof hcTab[a][9]); } { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][87][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][87], hcTab[a][7], sizeof hcTab[a][7]); } { bool any = false; for (int a = 0; a < 3; a++) for (int c2 = 0; c2 < 3; c2++) for (int k = 0; k < 6; k++) any |= hcTab[a][79][c2][k] != 0.f; if (!any) for (int a = 0; a < 3; a++) memcpy(hcTab[a][79], hcTab[a][10], sizeof hcTab[a][10]); }   /* MPVR_MOSIN_DEV1346 */   /* DEV1246 */   /* DEV1210: own, from the base */
        { static const float bad[6] = {0.0427118f, 0.133709f, 0.0783783f, -0.811055f, 0.270576f, 0.f}; bool same = true; for (int k = 0; k < 6; k++) same &= fabsf(hcTab[1][3][0][k] - bad[k]) < 1e-3f; if (same) { memset(hcTab[1][3][0], 0, 24); hcSave = 10; LOG("MPVR_OWN_CAL_DEV1210: the Deagle's hand calibration back (the flintlock keeps its own)"); } } }
    const int m = hcm1034();
    if (s == 0) {
        const int h = held_key(1) >= 0 ? held_key(1) : held_key(0); if (h != hcHeld) { hcHeld = h; const int h5 = h == 42 ? 5 : h; if (h5 >= 0 && h5 < 14) g_hcWeapon = (float)h5; }
        const int w = std::max(0, std::min(13, (int)(g_hcWeapon + 0.5f))), c = std::max(0, std::min(2, (int)(g_hcScope + 0.5f))), wq1210 = own1210(w, held_key(1) >= 0 ? 1 : 0), key = (m * 200 + wq1210) * 3 + c;
        if (key != hcKey) { hcKey = key; memcpy(g_hcEdit, hcTab[m][wq1210][c], 24); }
        else if (memcmp(g_hcEdit, hcTab[m][wq1210][c], 24)) { memcpy(hcTab[m][wq1210][c], g_hcEdit, 24); hcSave = 10; }   /* DEV465: saved at once */
        if (hcSave > 0 && --hcSave == 0) { FILE* f = fopen(p, "w"); if (f) { for (int a = 0; a < 3; a++) for (int b = 0; b < FP_KEYS; b++) for (int k = 0; k < 3; k++) { fprintf(f, "%d %d %d", a, b, k); for (float v : hcTab[a][b][k]) fprintf(f, " %g", v); fprintf(f, "\n"); } fclose(f); LOG("MPVR_HAND_WEAPON_CAL_DEV406: %s saved", p); } }
    }
    const bool sup = !fMenu && g_vrTwoHandAttached && g_vrTwoHandSupport == s; const int w = sup ? held_key(1 - s) : held_key(s);
    const int w5 = own1210(w, sup ? 1 - s : s); for (int k = 0; k < 6; k++) hcCur[s][k] = w5 >= 0 && (w5 < 14 || w5 >= 42) ?   /* DEV553: + the Discman / books / props */   /* DEV504: items: the hand stays (the item moves) */ hcTab[m][w5][0][k] + hcTab[m][w5][1 + s][k] : 0.f;
}
static void hc_apply(int s, float* q, bool dir) {   // the ORIGINAL hand (vr_hands eye_transform, its mesh space: +Z forward)
    const float* c = hcCur[s]; if (!c[0] && !c[1] && !c[2] && !c[3] && !c[4] && !c[5]) return; const float sg = s == 0 ? -1.f : 1.f, r = 0.0174533f;
    auto rot = [](float* v, int a, int b, float t) { const float cs = cosf(t), sn = sinf(t), x = v[a], y = v[b]; v[a] = x * cs - y * sn; v[b] = x * sn + y * cs; };
    rot(q, 2, 0, c[4] * r * -sg); rot(q, 1, 2, c[3] * r); rot(q, 0, 1, c[5] * r * -sg);   // roll, pitch, yaw
    if (!dir) { q[0] += sg * c[0] * 0.01f; q[1] += c[1] * 0.01f; q[2] += c[2] * 0.01f; }
}
// DEV411 MPVR_FINGER_EDITOR_DEV411: VR BODY > FINGER EDITOR ON, the menu closed, a weapon in hand: the free controller's stick edits the fingers of the hand
// on the weapon live (left / right: the finger, up: straighter, down: more bent; X / A of that controller: CURL / SPREAD / THUMB (up / down opposition,
// left / right twist)); the chosen finger glows; a small panel low left shows it all. FOREGRIP: the support hand's place on the weapon is locked when the
// editor starts with the weapon held in both hands, so that controller is free to edit it. A pose per weapon x hand x grip (<root>/mpvr_fingerpose.txt,
// written .tmp + rename a second after a change); without one the hand closes as before. While editing, armory_calib_active() keeps the sticks, A, X,
// Y and R3 from the game (as WEAPON CALIBRATION does); it lapses 0.25 s after the editor stops (menu open, editor off, no weapon).
float g_thumbNoBase = 1.f;   // DEV526: VR BODY > THUMB TURNS WITHOUT ITS BASE
struct FPose { float set, curl[5], spread[5], opp, rot, cup, swing, jc[5][4], tb[3], pc, tt, tt2, tt3, thr[4], fr[5][3], mc[5][3], mf[5], jf[5][4]; };   /* DEV637: mc: the root in the palm of the last three fingers */   /* DEV538: fr: the fingers' joints turned about themselves */   /* DEV535: thr: each thumb joint's own turn */   /* DEV531: + the thumb turned about the palm's normal / the hand's forward */   /* DEV530: tt: the thumb turned about itself */   /* DEV529: pc: the palm's thumb side rolled in */   /* DEV525: tb: the thumb's base (3 axes) */   // DEV414 cup, DEV419 swing, DEV422 jc: each joint's own bend on top of the finger's
static bool s_apNoMove1193;   /* DEV1193 */
static FPose fpTab[FP_KEYS][2][3]; static int fp_key1192(int wk, int h = -1) { return vkeyh1590(wk, h); }   /* MPVR_FP_OWN_DEV1192: an added weapon's own finger poses */ static bool fp_key_set1145(int w) { if (w < 0 || w >= FP_KEYS) return false; for (int h = 0; h < 2; h++) for (int g = 0; g < 3; g++) if (fpTab[w][h][g].set > 0.5f) return true; return false; }   /* DEV481: + grip 2 = SPIN */ static bool fpLoaded; static int fpSave, feWSave, fszSave;
static float fsz[2][5] = {{100, 100, 100, 100, 100}, {100, 100, 100, 100, 100}}, wsz[FP_KEYS][2][5], wszS[FP_KEYS][2][5];   /* DEV531: + the SPIN grip's */   // DEV426: wsz: each finger's size per weapon x hand (x1)   // DEV422: each finger's size per hand (%), <root>/mpvr_fingersize.txt
static FPose apP[2]; static int apRp[2] = {-1, -1}; static bool apOk[2]; static float apOff[2][3], apApp[2][3], apLen[2][5] = {{1, 1, 1, 1, 1}, {1, 1, 1, 1, 1}};   // DEV424: the hand moved onto the grip (bind space), as applied (tracking)   // DEV423: the fitted grip per hand
static double fnow() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static const char* s_fpFile1288 = "mpvr_fingerpose.txt";
static void fp_io(bool save) {   // DEV422: lines "weapon hand grip  set curl5 spread5 opp rot [cup swing [jc 20]]" (the older shorter lines still read)
    char p[600], t[610], z[600]; snprintf(p, sizeof p, "%s/%s", g_root, save ? "mpvr_fingerpose.txt" : s_fpFile1288); snprintf(z, sizeof z, "%s/mpvr_fingersize.txt", g_root);
    if (!save) {
        FILE* f = fopen(p, "r"); char ln[2048];
        if (f) { while (fgets(ln, sizeof ln, f)) { char* q = ln; const long w = strtol(q, &q, 10), h = strtol(q, &q, 10), g = strtol(q, &q, 10); float a[100]; int n = 0;
                while (n < 100) { char* e; const float v = strtof(q, &e); if (e == q) break; a[n++] = v; q = e; }
                if (w >= FP_KEYS) LOG("MPVR_FP_KEYS_DEV1248: a finger pose of key %ld NOT loaded (the tables have %d keys)", w, FP_KEYS);
                if (n < 13 || w < 0 || w >= FP_KEYS || h < 0 || h >= 2 || g < 0 || g >= 3) continue;
                FPose v{}; v.set = a[0]; for (int i = 0; i < 5; i++) { v.curl[i] = a[1 + i]; v.spread[i] = a[6 + i]; } v.opp = a[11]; v.rot = a[12]; v.cup = n > 13 ? a[13] : 0.6f; v.swing = n > 14 ? a[14] : 0.f;
                if (n >= 35) for (int i = 0; i < 20; i++) v.jc[i / 4][i % 4] = a[15 + i];
                if (n >= 38) for (int i = 0; i < 3; i++) v.tb[i] = a[35 + i];   // DEV525
                if (n >= 39) v.pc = a[38];   // DEV529
                if (n >= 40) v.tt = a[39];   // DEV530
                if (n >= 42) { v.tt2 = a[40]; v.tt3 = a[41]; }   // DEV531
                if (n >= 46) for (int i = 0; i < 4; i++) v.thr[i] = a[42 + i];   // DEV535
                if (n >= 58) for (int i = 0; i < 12; i++) v.fr[1 + i / 3][i % 3] = a[46 + i];   // DEV538
                if (n >= 67) for (int i = 0; i < 9; i++) v.mc[2 + i / 3][i % 3] = a[58 + i];   // DEV637
                if (n >= 70) for (int i = 0; i < 3; i++) v.mc[1][i] = a[67 + i];   /* DEV1256: a field count (1248 replaced it by FP_KEYS) */   // DEV652
                if (n >= 75) for (int i = 0; i < 5; i++) v.mf[i] = a[70 + i];   // DEV800
                if (n >= 95) for (int i = 0; i < 20; i++) v.jf[i / 4][i % 4] = a[75 + i];   // DEV804
                fpTab[w][h][g] = v; } fclose(f); }
        for (auto& a : wsz) for (auto& b : a) for (float& c : b) c = 1.f; for (auto& a : wszS) for (auto& b : a) for (float& c : b) c = 1.f;
        if ((f = fopen(z, "r"))) { char l2[256]; while (fgets(l2, sizeof l2, f)) { int h, w; float v[5];   // "h s5" (the hand) or "W w h s5" (DEV426: a weapon)
                if (l2[0] == 'S') { if (sscanf(l2 + 1, "%d %d %f %f %f %f %f", &w, &h, v, v + 1, v + 2, v + 3, v + 4) == 7 && w >= 0 && w < FP_KEYS && h >= 0 && h < 2) memcpy(wszS[w][h], v, 20); }   // DEV531
                else if (l2[0] == 'W') { if (sscanf(l2 + 1, "%d %d %f %f %f %f %f", &w, &h, v, v + 1, v + 2, v + 3, v + 4) == 7 && w >= 0 && w < FP_KEYS && h >= 0 && h < 2) memcpy(wsz[w][h], v, 20); }
                else if (sscanf(l2, "%d %f %f %f %f %f", &h, v, v + 1, v + 2, v + 3, v + 4) == 6 && h >= 0 && h < 2) memcpy(fsz[h], v, 20); } fclose(f); }
        { bool any = false; for (int h = 0; h < 2; h++) for (int g = 0; g < 3; g++) if (fpTab[34][h][g].set > 0.5f) any = true; if (!any) { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[34][h][g] = fpTab[17][h][g]; memcpy(wsz[34][h], wsz[17][h], sizeof wsz[34][h]); } LOG("MPVR_SHELL_GRIP_DEV1138: the shell's finger pose = the one set on key 17"); } }   /* DEV1138 */ { bool any = false; for (int h = 0; h < 2; h++) for (int g = 0; g < 3; g++) if (fpTab[42][h][g].set > 0.5f) any = true; if (!any) { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[42][h][g] = fpTab[5][h][g]; memcpy(wsz[42][h], wsz[5][h], sizeof wsz[42][h]); memcpy(wszS[42][h], wszS[5][h], sizeof wszS[42][h]); } LOG("MPVR_ANTON_CAL_DEV1170: Anton's finger pose = the pump's (key 5)"); } } { bool any = false; for (int h = 0; h < 2; h++) for (int g = 0; g < 3; g++) if (fpTab[40][h][g].set > 0.5f) any = true; if (!any) { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[40][h][g] = fpTab[34][h][g]; memcpy(wsz[40][h], wsz[34][h], sizeof wsz[40][h]); } LOG("MPVR_M79_DEV1155: the grenade's finger pose = the shell's (key 34) until calibrated"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1192.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) { fpTab[42][h][g] = fpTab[5][h][g]; fpTab[43][h][g] = fpTab[3][h][g]; }   /* MPVR_FP_OWN_DEV1192 */
            memcpy(wsz[42][h], wsz[5][h], sizeof wsz[42][h]); memcpy(wszS[42][h], wszS[5][h], sizeof wszS[42][h]); memcpy(wsz[43][h], wsz[3][h], sizeof wsz[43][h]); memcpy(wszS[43][h], wszS[3][h], sizeof wszS[43][h]); }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_FP_OWN_DEV1192: own finger poses: Anton = the pump's, the flintlock = the Deagle's (from now on separate)"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_gb_fingers1287.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[82][h][g] = fpTab[1][h][g];
            memcpy(wsz[82][h], wsz[1][h], sizeof wsz[82][h]); memcpy(wszS[82][h], wszS[1][h], sizeof wszS[82][h]); } fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_GB_FINGERS_1287: the game Beretta (key 82) got the HD Beretta's (key 1) fingers and finger sizes, both hands"); } }
        { char mk[640], rf[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_restore1288.done", g_root); snprintf(rf, sizeof rf, "%s/mpvr_fp_restore1288.txt", g_root); FILE* d1288 = fopen(mk, "r"); if (d1288) fclose(d1288);
            else if (FILE* r1288 = fopen(rf, "r")) { fclose(r1288); if (FILE* m = fopen(mk, "w")) { fputs("done\n", m); fclose(m); } s_fpFile1288 = "mpvr_fp_restore1288.txt"; fp_io(false); s_fpFile1288 = "mpvr_fingerpose.txt"; fpSave = 10; LOG("MPVR_FP_RESTORE_1288: the Deagle's fingers (key 3, both hands) back to the delivered v1.3.9 ones"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1248.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kOwn[][2] = {{68, 3}, {69, 34}}; int nfix = 0;   /* MPVR_FP_KEYS_DEV1248: own poses lost by the old bound: once from their base */
            for (const auto& ob : kOwn) { const int o = ob[0], b = ob[1]; if (o >= FP_KEYS || b >= FP_KEYS) continue; bool any = false; for (int h = 0; h < 2; h++) for (int g = 0; g < 3; g++) any |= fpTab[o][h][g].set > 0.5f; if (any) continue; for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[o][h][g] = fpTab[b][h][g]; memcpy(wsz[o][h], wsz[b][h], sizeof wsz[o][h]); memcpy(wszS[o][h], wszS[b][h], sizeof wszS[o][h]); } nfix++; LOG("MPVR_FP_KEYS_DEV1248: own key %d had no pose (dropped by the old bound): from key %d once", o, b); }
            if (nfix) fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1256.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[70][h][g] = fpTab[34][h][g]; memcpy(wsz[70][h], wsz[34][h], sizeof wsz[0][0]); memcpy(wszS[70][h], wszS[34][h], sizeof wszS[0][0]); }   /* MPVR_BALL_OWN_DEV1256 */
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_BALL_OWN_DEV1256: the flintlock ball's own finger pose = the shell's (from now on separate, key %d)", 70); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1247.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[69][h][g] = fpTab[34][h][g]; memcpy(wsz[69][h], wsz[34][h], sizeof wsz[69][h]); memcpy(wszS[69][h], wszS[34][h], sizeof wszS[69][h]); }   /* MPVR_REVOLVER_DEV1247 */
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_REVOLVER_DEV1247: the .357 round's own finger pose = the shell's (from now on separate, key %d)", 69); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1246.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[68][h][g] = fpTab[3][h][g]; memcpy(wsz[68][h], wsz[3][h], sizeof wsz[68][h]); memcpy(wszS[68][h], wszS[3][h], sizeof wszS[68][h]); }   /* MPVR_REVOLVER_DEV1246 */
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_REVOLVER_DEV1246: the revolver's own finger pose = the Deagle's (from now on separate, key %d)", 68); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1299.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) { fpTab[73][h][g] = fpTab[4][h][g]; fpTab[74][h][g] = fpTab[34][h][g]; } memcpy(wsz[73][h], wsz[4][h], sizeof wsz[73][h]); memcpy(wszS[73][h], wszS[4][h], sizeof wszS[73][h]); memcpy(wsz[74][h], wsz[34][h], sizeof wsz[74][h]); memcpy(wszS[74][h], wszS[34][h], sizeof wszS[74][h]); }   /* MPVR_DBL_DEV1299 */
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_DBL_DEV1299: the double-barrel's own finger pose = the sawed-off's (key %d), its shells' = the shell's (key %d), from now on separate", 73, 74); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1311.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[75][h][g] = fpTab[6][h][g]; memcpy(wsz[75][h], wsz[6][h], sizeof wsz[75][h]); memcpy(wszS[75][h], wszS[6][h], sizeof wszS[75][h]); }   /* MPVR_STRIKER_DEV1311 */
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_STRIKER_DEV1311: the drum shotgun's own finger pose = the Jackhammer's (key %d), from now on separate", 75); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1324.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[3] = {76, 77, 78}, kFrom[3] = {3, 16, 36};   /* MPVR_WILDEY_DEV1324: the weapon, its magazine, its slide = the Deagle's, once */
            for (int q = 0; q < 3; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            { ::itemgrip_io(false); float* d = g_itemGrip[83]; if (!(d[0] || d[1] || d[2] || d[3] || d[4] || d[5])) { memcpy(d, g_itemGrip[22], 24); ::itemgrip_io(true); } }   /* its magazine's ITEM GRIP = the Deagle magazine's */
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_WILDEY_DEV1324: the Wildey's own finger poses = the Deagle's (keys 76 weapon, 77 magazine, 78 slide; ITEM GRIP 83), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1371.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[3] = {82, 83, 84}, kFrom[3] = {1, 14, 35};   /* MPVR_GAME_BERETTA_DEV1371: the weapon, its magazine, its slide = the Beretta's, once */
            for (int q = 0; q < 3; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            { ::itemgrip_io(false); float* d = g_itemGrip[89]; if (!(d[0] || d[1] || d[2] || d[3] || d[4] || d[5])) { memcpy(d, g_itemGrip[20], 24); ::itemgrip_io(true); } }   /* its magazine's ITEM GRIP = the Beretta magazine's */
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_GAME_BERETTA_DEV1371: the game Beretta's own finger poses = the Beretta's (keys 82 weapon, 83 magazine, 84 slide; ITEM GRIP 89), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1372.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[2] = {85, 86}, kFrom[2] = {3, 36};   /* MPVR_GAME_DEAGLE_DEV1372: the weapon, its slide = the Deagle's, once */
            for (int q = 0; q < 2; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_GAME_DEAGLE_DEV1372: the game Deagle's own finger poses = the Deagle's (keys 85 weapon, 86 slide; its magazine the Deagle magazine's 16), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1373.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[6] = {87, 88, 89, 90, 91, 92}, kFrom[6] = {7, 38, 9, 41, 10, 39};   /* MPVR_GAME_INGRAM_DEV1373: Ingram, Colt, sniper (+ their handles) = the base weapons', once */
            for (int q = 0; q < 6; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_GAME_INGRAM_DEV1373: the game Ingram / Colt / sniper own finger poses = the base weapons' (keys 87-92), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1406.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[5] = {83, 98, 99, 100, 101}, kFrom[5] = {14, 16, 15, 19, 21};   /* MPVR_GAME_MAG_OWN_DEV1406: the game magazines = the shared keys as they are now, once */
            for (int q = 0; q < 5; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            { ::itemgrip_io(false); static const int iTo[5] = {89, 104, 105, 106, 107}, iFrom[5] = {20, 22, 21, 25, 27}; for (int q = 0; q < 5; q++) memcpy(g_itemGrip[iTo[q]], g_itemGrip[iFrom[q]], 24); ::itemgrip_io(true); }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_GAME_MAG_OWN_DEV1406: the game magazines' own finger keys 83 / 98 / 99 / 100 / 101 and ITEM GRIP 89 / 104-107 = the shared ones (today's calibration), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1407.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[2] = {102, 103}, kFrom[2] = {21, 19};   /* MPVR_MAG_PALM_SLOT_DEV1407: the Mosin charger, the AKM magazine = the shared keys, once */
            for (int q = 0; q < 2; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            { ::itemgrip_io(false); memcpy(g_itemGrip[108], g_itemGrip[27], 24); memcpy(g_itemGrip[109], g_itemGrip[25], 24); ::itemgrip_io(true); }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_MAG_PALM_SLOT_DEV1407: the Mosin charger (102 / ITEM GRIP 108) and the AKM magazine (103 / 109) = the shared keys, from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1374.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[5] = {93, 94, 95, 96, 97}, kFrom[5] = {5, 4, 11, 6, 37};   /* MPVR_GAME_PUMP_DEV1374: pump, sawed-off, M79, Jackhammer (+ its handle) = the base weapons', once */
            for (int q = 0; q < 5; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_GAME_PUMP_DEV1374: the game pump / sawed-off / M79 / Jackhammer own finger poses = the base weapons' (keys 93-97), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1472.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[1] = {104}, kFrom[1] = {5};   /* MPVR_MOSSBERG_DEV1472: the Mossberg = the manual pump's, once */
            for (int q = 0; q < 1; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_MOSSBERG_DEV1472: the Mossberg's own finger pose = the manual pump's (key 104 from 5), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1473.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[1] = {104}, kFrom[1] = {5};   /* MPVR_MOSSBERG_GRIP_DEV1473: the Mossberg = the manual pump's, once */
            for (int q = 0; q < 1; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_MOSSBERG_GRIP_DEV1473: the Mossberg's own finger pose = the manual pump's AGAIN (key 104 from 5), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1533.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { bool src = false; for (int h = 0; h < 2; h++) for (int g = 0; g < 3; g++) if (fpTab[84][h][g].set > 0.5f) src = true;   /* MPVR_SLIDE_COPY_DEV1533 */
            if (src) { static const int kTo[4] = {35, 36, 78, 86}; for (int i = 0; i < 4; i++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[i]][h][g] = fpTab[84][h][g]; memcpy(wsz[kTo[i]][h], wsz[84][h], sizeof wsz[0][0]); memcpy(wszS[kTo[i]][h], wszS[84][h], sizeof wszS[0][0]); }
                fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_SLIDE_COPY_DEV1533: the Beretta (2nd model) slide fingers (key 84) copied once to the Beretta 35, Deagle 36, Wildey 78, Deagle (2nd model) 86 (from now on separate)"); } } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1347.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else {   /* MPVR_PU_DEV1347: the PU's own finger pose = SCOPE RIFLE's (58), once */
            for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[81][h][g] = fpTab[58][h][g]; memcpy(wsz[81][h], wsz[58][h], sizeof wsz[81][h]); memcpy(wszS[81][h], wszS[58][h], sizeof wszS[81][h]); }
            { float* d = g_itemGrip[87]; if (!(d[0] || d[1] || d[2] || d[3] || d[4] || d[5])) { ::itemgrip_io(false); if (!(d[0] || d[1] || d[2] || d[3] || d[4] || d[5])) { memcpy(d, g_itemGrip[64], 24); ::itemgrip_io(true); } } }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_PU_DEV1347: the PU's own finger poses (key 81) and ITEM GRIP (87) = SCOPE RIFLE's (58 / 64), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1346.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { static const int kTo[2] = {79, 80}, kFrom[2] = {10, 39};   /* MPVR_MOSIN_DEV1346: the rifle, its bolt = the sniper's, once */
            for (int q = 0; q < 2; q++) for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[kTo[q]][h][g] = fpTab[kFrom[q]][h][g]; memcpy(wsz[kTo[q]][h], wsz[kFrom[q]][h], sizeof wsz[kTo[q]][h]); memcpy(wszS[kTo[q]][h], wszS[kFrom[q]][h], sizeof wszS[kTo[q]][h]); }
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_MOSIN_DEV1346: the Mosin's own finger poses = the sniper's (keys 79 rifle, 80 bolt), from now on separate"); } }
        { char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_fp_own1200.done", g_root); if (FILE* t = fopen(mk, "r")) fclose(t); else { for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) fpTab[44][h][g] = fpTab[9][h][g]; memcpy(wsz[44][h], wsz[9][h], sizeof wsz[44][h]); memcpy(wszS[44][h], wszS[9][h], sizeof wszS[44][h]); }   /* DEV1200 */
            fpSave = 10; if (FILE* t = fopen(mk, "w")) { fputs("done\n", t); fclose(t); } LOG("MPVR_AKM_DEV1200: the AKM's own finger poses = the Commando's (from now on separate)"); } }
        return;
    }
    snprintf(t, sizeof t, "%s.tmp", p); FILE* f = fopen(t, "w"); if (!f) return;
    for (int w = 0; w < FP_KEYS; w++) for (int h = 0; h < 2; h++) for (int g = 0; g < 3; g++) { const FPose& v = fpTab[w][h][g]; if (v.set < 0.5f) continue;
        fprintf(f, "%d %d %d 1", w, h, g); for (int i = 0; i < 5; i++) fprintf(f, " %g", v.curl[i]); for (int i = 0; i < 5; i++) fprintf(f, " %g", v.spread[i]);
        fprintf(f, " %g %g %g %g", v.opp, v.rot, v.cup, v.swing); for (int i = 0; i < 20; i++) fprintf(f, " %g", v.jc[i / 4][i % 4]); fprintf(f, " %g %g %g %g %g %g %g %g %g %g %g", v.tb[0], v.tb[1], v.tb[2], v.pc, v.tt, v.tt2, v.tt3, v.thr[0], v.thr[1], v.thr[2], v.thr[3]); for (int i = 0; i < 12; i++) fprintf(f, " %g", v.fr[1 + i / 3][i % 3]); for (int i = 0; i < 9; i++) fprintf(f, " %g", v.mc[2 + i / 3][i % 3]); for (int i = 0; i < 3; i++) fprintf(f, " %g", v.mc[1][i]); for (int i = 0; i < 5; i++) fprintf(f, " %g", v.mf[i]); for (int i = 0; i < 20; i++) fprintf(f, " %g", v.jf[i / 4][i % 4]); fprintf(f, "\n"); }
    fclose(f); rename(t, p);
    char zt[620]; snprintf(zt, sizeof zt, "%s.tmp", z);   // DEV437: .tmp + rename (an old file the game cannot write is replaced)
    if ((f = fopen(zt, "w"))) { for (int h = 0; h < 2; h++) fprintf(f, "%d %g %g %g %g %g\n", h, fsz[0][0], fsz[0][1], fsz[0][2], fsz[0][3], fsz[0][4]);
        for (int w = 0; w < FP_KEYS; w++) for (int h = 0; h < 2; h++) { const float* v = wsz[w][h]; if (v[0] != 1.f || v[1] != 1.f || v[2] != 1.f || v[3] != 1.f || v[4] != 1.f) fprintf(f, "W %d %d %g %g %g %g %g\n", w, h, v[0], v[1], v[2], v[3], v[4]); } for (int w = 0; w < FP_KEYS; w++) for (int h = 0; h < 2; h++) { const float* v = wszS[w][h];   /* DEV1249: every key (was < 43) */ if (v[0] != 1.f || v[1] != 1.f || v[2] != 1.f || v[3] != 1.f || v[4] != 1.f) fprintf(f, "S %d %d %g %g %g %g %g\n", w, h, v[0], v[1], v[2], v[3], v[4]); }   /* DEV531 */ fclose(f); rename(zt, z); } else LOG("MPVR_FINGER_EDITOR_DEV437: cannot write %s", zt);
    LOG("MPVR_FINGER_EDITOR_DEV422: %s saved", p);
}
void fp_preset_save(FILE* f, int wk) {   // DEV644: one item's fingers, for MOLOTOV V1
    if (!fpLoaded) { fpLoaded = true; fp_io(false); } const int n = (int)(sizeof(FPose) / sizeof(float));
    for (int h = 0; h < 2; h++) { for (int g = 0; g < 3; g++) { const float* a = &fpTab[wk][h][g].set; fprintf(f, "F %d %d %d", h, g, n); for (int i = 0; i < n; i++) fprintf(f, " %g", a[i]); fprintf(f, "\n"); } const float* z = wsz[wk][h]; fprintf(f, "Z %d %g %g %g %g %g\n", h, z[0], z[1], z[2], z[3], z[4]); }
}
void fp_preset_line(const char* l, int wk) {
    if (!fpLoaded) { fpLoaded = true; fp_io(false); }
    if (l[0] == 'Z') { int h; float z[5]; if (sscanf(l + 1, "%d %f %f %f %f %f", &h, z, z + 1, z + 2, z + 3, z + 4) == 6 && h >= 0 && h < 2) memcpy(wsz[wk][h], z, 20); return; }
    char* q = const_cast<char*>(l + 1); const long h = strtol(q, &q, 10), g = strtol(q, &q, 10), n = strtol(q, &q, 10); if (h < 0 || h > 1 || g < 0 || g > 2 || n != (long)(sizeof(FPose) / sizeof(float))) return; float* a = &fpTab[wk][h][g].set; for (long i = 0; i < n; i++) a[i] = strtof(q, &q);
}
void fp_preset_commit() { fp_io(true); }
struct ThMode1282 { const char* a; const char* b; int ia, ib; float ra, rb, lo[2], hi[2]; };   /* MPVR_FINGER_TRACE_DEV1282: the thumb's 11 modes */
static float* th_val1282(FPose& P, int i) { switch (i) { case 0: return &P.jc[0][0]; case 1: return &P.opp; case 2: return &P.rot; case 3: return &P.swing; case 4: return &P.jc[0][1]; case 5: return &P.thr[1]; case 6: return &P.jc[0][2]; case 7: return &P.thr[2];
    case 8: return &P.jc[0][3]; case 9: return &P.thr[3]; case 10: return &P.tb[0]; case 11: return &P.tb[1]; case 12: return &P.tb[2]; case 13: return &P.pc; case 14: return &P.tt; case 15: return &P.tt2; case 16: return &P.tt3; case 17: return &P.jf[0][0];
    case 18: return &P.jf[0][1]; case 19: return &P.jf[0][2]; case 20: return &P.jf[0][3]; default: return nullptr; } }
static const ThMode1282 kTh1282[11] = {
    {"ROOT BEND", "ACROSS PALM", 0, 1, 0.8f, 0.7f, {-3.f, -4.5f}, {4.f, 6.f}}, {"ROOT TWIST", "ROOT TILT", 2, 3, 0.7f, 0.7f, {-3.f, -4.5f}, {3.f, 4.5f}},
    {"JOINT 2 BEND", "JOINT 2 TWIST", 4, 5, 0.8f, 0.8f, {-3.f, -3.f}, {4.f, 3.f}}, {"JOINT 3 BEND", "JOINT 3 TWIST", 6, 7, 0.8f, 0.8f, {-3.f, -3.f}, {4.f, 3.f}}, {"TIP BEND", "TIP TWIST", 8, 9, 0.8f, 0.8f, {-3.f, -3.f}, {4.f, 3.f}},
    {"ROOT AXIS 1", "ROOT AXIS 2", 10, 11, 0.6f, 0.6f, {-1.5f, -1.5f}, {1.5f, 1.5f}}, {"ROOT AXIS 3", "PALM AT THUMB", 12, 13, 0.6f, 0.6f, {-1.5f, -1.2f}, {1.5f, 1.2f}},
    {"WHOLE THUMB 1", "WHOLE THUMB 2", 14, 15, 0.8f, 0.6f, {-3.f, -1.5f}, {3.f, 1.5f}}, {"WHOLE THUMB 3", "ROOT LENGTH", 16, 17, 0.6f, 2.f, {-1.5f, -4.f}, {1.5f, 4.f}},
    {"JOINT 2 LENGTH", "JOINT 3 LENGTH", 18, 19, 2.f, 2.f, {-4.f, -4.f}, {4.f, 4.f}}, {"TIP LENGTH", "", 20, -1, 2.f, 0.f, {-4.f, 0.f}, {4.f, 0.f}}};
static void thumb_edit1282(FPose& P, int seg, float wx, float wy, float dt) { const ThMode1282& m = kTh1282[seg < 0 ? 0 : seg > 10 ? 10 : seg]; bool ch = false;
    if (wy != 0.f) { float* v = th_val1282(P, m.ia); if (v) { *v = fmaxf(m.lo[0], fminf(m.hi[0], *v - wy * m.ra * dt)); ch = true; } }   /* stick up = more */
    if (wx != 0.f && m.ib >= 0) { float* v = th_val1282(P, m.ib); if (v) { *v = fmaxf(m.lo[1], fminf(m.hi[1], *v + wx * m.rb * dt)); ch = true; } }
    static double lg; if (ch && now_s() - lg > 0.4) { lg = now_s(); const float* a = th_val1282(P, m.ia); const float* b = m.ib >= 0 ? th_val1282(P, m.ib) : nullptr; LOG("MPVR_FINGER_TRACE_DEV1282: thumb mode %d: %s %.2f  %s %.2f", seg + 1, m.a, a ? *a : 0.f, m.b, b ? *b : 0.f); } }
static void thumb_hud1282(FPose& P, int seg, char (*l)[64]) { const ThMode1282& m = kTh1282[seg < 0 ? 0 : seg > 10 ? 10 : seg]; const float* a = th_val1282(P, m.ia); const float* b = m.ib >= 0 ? th_val1282(P, m.ib) : nullptr;
    snprintf(l[2], 64, "THUMB  MODE %d / 11", seg + 1); snprintf(l[3], 64, "^v %s  %d", m.a, a ? (int)lroundf(*a * 100.f) : 0); if (b) snprintf(l[4], 64, "<> %s  %d", m.b, (int)lroundf(*b * 100.f)); else snprintf(l[4], 64, " ");
    snprintf(l[5], 64, "OTHER STICK ONLY (WEAPON HAND: NOTHING)"); }
static FPose fp_default(int wk, int grip) {   // what the hand shows today at a full grip (the per weapon % and FINGER CURL in it)
    if (wk == 60) { FPose k{}; k.set = 1.f; k.opp = 0.05f; k.cup = 0.f; for (int fi = 0; fi < 5; fi++) k.curl[fi] = 0.03f; return k; }   /* DEV1088: the open palm pushing the magazine home */
    if (wk == 107 || wk == 108) { FPose k{}; k.set = 1.f; k.opp = 0.85f; k.cup = 0.75f; k.curl[0] = 0.62f; for (int fi = 1; fi < 5; fi++) k.curl[fi] = 0.86f + 0.03f * fi; return k; }   /* MPVR_SWORD_GRIP_1210: a fist round the grip */
    if (wk == 109) { FPose k{}; k.set = 1.f; k.opp = 0.45f; k.cup = 0.55f; k.curl[0] = 0.18f; for (int fi = 1; fi < 5; fi++) k.curl[fi] = 0.60f + 0.02f * fi; return k; }   /* MPVR_REMOTE_1338: the thumb over the buttons */
    if (wk == 33 || wk == 105 || wk == 106) { FPose k{}; k.set = 1.f; k.opp = 0.7f; k.cup = 0.6f; k.curl[0] = 0.5f; for (int fi = 1; fi < 5; fi++) k.curl[fi] = 0.75f; return k; }   // DEV808: round the knob
    FPose v{}; v.set = 0.25f; v.opp = 0.35f; v.cup = 0.6f;   /* DEV414: the thumb round the grip, the palm rounded */ const float cs = g_armCurl * 0.01f;
    for (int fi = 0; fi < 5; fi++) { const float k = wk >= 0 ? fcTab[own1210(wk)][(grip == 1 ? 1 : 0) * 5 + fi] * 0.01f : 1.f;
        v.curl[fi] = fminf(1.f, fi == 0 ? (0.08f + 0.35f * k) * cs / 1.1f : fi == 1 ? (0.12f + 0.55f * k) * cs / 1.5f : (0.12f + 1.05f * k) * cs / 1.5f); }
    return v;
}
static struct { bool act, lock, arm = true, bp, stroke, hmode, wmode, smode, mmode; int seg, hov = -1; int eh = -1, gun = -1, wk = -1, grip, fin = 1, mode; float L[4][3], anc[3], ax[3][3]; double t; } fe;
static float lastF[2][4][3]; static bool lastOk[2]; static float feHead[3], feQ[4];
static FPose undoP[32]; static int undoK[32][3], undoN;
static void fp_push() { const int i = undoN % 32; undoP[i] = fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][fe.eh][fe.grip]; undoK[i][0] = fe.wk; undoK[i][1] = fe.eh; undoK[i][2] = fe.grip; undoN++; }
static volatile bool s_xaSave1588 = false;   /* MPVR_FG_XA_SIZE_DEV1588: the locked X / A front save is off */
static float fgL[FP_KEYS][4][3]; static bool fgSet[FP_KEYS], fgLoaded; static int fgSave; static bool s_fgEd1587;   /* MPVR_FG_AUTOSAVE_DEV1587 */ static float fgR1583[FP_KEYS][4][3]; static bool fgRSet1583[FP_KEYS], fgLSelf1583[FP_KEYS];   /* MPVR_FG_PER_SIDE_DEV1583: fgL = the mirrored slot (read mirrored for the gun in the right hand, raw for the left), fgR = the gun in the left hand saved on its own */
static float fgF1534[FP_KEYS][3]; static bool fgFSet1534[FP_KEYS], fgFLd1534; static float s_fgT1534[2];   /* MPVR_FOREGRIP_ALONG_DEV1534: the FRONT END (origin, gun hand left), where on the strip each gun hand's front hand holds */
static void fgf_io1534(bool save) { char p[600]; snprintf(p, sizeof p, "%s/mpvr_foregrip_front1534.txt", g_root);
    if (!save) { fgFLd1534 = true; if (FILE* f = fopen(p, "r")) { int w; float v[3]; while (fscanf(f, "%d %f %f %f", &w, v, v + 1, v + 2) == 4) if (w >= 0 && w < FP_KEYS) { memcpy(fgF1534[w], v, 12); fgFSet1534[w] = true; } fclose(f); } return; }
    if (FILE* f = fopen(p, "w")) { for (int w = 0; w < FP_KEYS; w++) if (fgFSet1534[w]) fprintf(f, "%d %.5f %.5f %.5f\n", w, fgF1534[w][0], fgF1534[w][1], fgF1534[w][2]); fclose(f); } }   // DEV461: the foregrip hand's place per weapon (gun hand = left)
static void fg_io(bool save) {
    char p[600]; snprintf(p, sizeof p, "%s/mpvr_foregrip2.txt", g_root);
    if (!save) { FILE* f = fopen(p, "r"); if (!f) return; int w; float v[12];
        while (fscanf(f, "%d %f %f %f %f %f %f %f %f %f %f %f %f", &w, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, v + 9, v + 10, v + 11) == 13) { if (w >= 0 && w < FP_KEYS) { memcpy(fgL[w], v, 48); fgSet[w] = true; } else if (w >= 1000 && w < 1000 + FP_KEYS) { memcpy(fgR1583[w - 1000], v, 48); fgRSet1583[w - 1000] = true; } }
        fclose(f); { char m1422[620]; snprintf(m1422, sizeof m1422, "%s/mpvr_fg_pistols1422.done", g_root); FILE* mf = fopen(m1422, "r");   /* MPVR_FG_PISTOLS_DEV1422 */
          if (mf) fclose(mf); else { static const int kB[5] = {1, 2, 7, 8, 87}, kD[4] = {3, 43, 68, 76}; int n = 0;
            if (fgSet[82]) for (int w : kB) { memcpy(fgL[w], fgL[82], 48); fgSet[w] = true; n++; } if (fgSet[85]) for (int w : kD) { memcpy(fgL[w], fgL[85], 48); fgSet[w] = true; n++; }
            if (n) { fgSave = 10; if (FILE* g = fopen(m1422, "w")) { fputs("1\n", g); fclose(g); } }
            LOG("MPVR_FG_PISTOLS_DEV1422: the front grasp of the game Beretta (%s) -> Beretta, Beretta 2nd, Ingrams; of the game Deagle (%s) -> Deagle, flintlock, revolver, Wildey: %d keys", fgSet[82] ? "set" : "NOT SET", fgSet[85] ? "set" : "NOT SET", n); } }
        if (!fgSet[42] && fgSet[5]) { memcpy(fgL[42], fgL[5], 48); fgSet[42] = true; } if (!fgSet[43] && fgSet[3]) { memcpy(fgL[43], fgL[3], 48); fgSet[43] = true; } if (!fgSet[44] && fgSet[9]) { memcpy(fgL[44], fgL[9], 48); fgSet[44] = true; } if (!fgSet[73] && fgSet[4]) { memcpy(fgL[73], fgL[4], 48); fgSet[73] = true; }   /* MPVR_DBL_DEV1299 */ if (!fgSet[75] && fgSet[6]) { memcpy(fgL[75], fgL[6], 48); fgSet[75] = true; }   /* MPVR_STRIKER_DEV1311 */ if (!fgSet[76] && fgSet[3]) { memcpy(fgL[76], fgL[3], 48); fgSet[76] = true; } if (!fgSet[82] && fgSet[1]) { memcpy(fgL[82], fgL[1], 48); fgSet[82] = true; } if (!fgSet[85] && fgSet[3]) { memcpy(fgL[85], fgL[3], 48); fgSet[85] = true; } if (!fgSet[96] && fgSet[6]) { memcpy(fgL[96], fgL[6], 48); fgSet[96] = true; } if (!fgSet[95] && fgSet[11]) { memcpy(fgL[95], fgL[11], 48); fgSet[95] = true; } if (!fgSet[94] && fgSet[4]) { memcpy(fgL[94], fgL[4], 48); fgSet[94] = true; } if (!fgSet[93] && fgSet[5]) { memcpy(fgL[93], fgL[5], 48); fgSet[93] = true; } if (!fgSet[104] && fgSet[5]) { memcpy(fgL[104], fgL[5], 48); fgSet[104] = true; }   /* MPVR_MOSSBERG_GRIP_DEV1473 */ if (!fgSet[91] && fgSet[10]) { memcpy(fgL[91], fgL[10], 48); fgSet[91] = true; } if (!fgSet[89] && fgSet[9]) { memcpy(fgL[89], fgL[9], 48); fgSet[89] = true; } if (!fgSet[87] && fgSet[7]) { memcpy(fgL[87], fgL[7], 48); fgSet[87] = true; }   /* MPVR_GAME_DEAGLE_DEV1372 */   /* MPVR_GAME_BERETTA_DEV1371 */   /* MPVR_WILDEY_DEV1324 */ if (!fgSet[79] && fgSet[10]) { memcpy(fgL[79], fgL[10], 48); fgSet[79] = true; }   /* MPVR_MOSIN_DEV1346 */
        { static const float bad[12] = {0.06002f, 0.00011f, -0.52793f, -0.80647f, -0.53345f, 0.25503f, 0.42258f, -0.82169f, -0.38243f, 0.41356f, -0.20064f, 0.88809f}, good[12] = {0.05933f, 0.01011f, -0.56739f, -0.81079f, -0.53345f, 0.24094f, 0.42918f, -0.82169f, -0.37501f, 0.39803f, -0.20065f, 0.89516f};   /* MPVR_OWN_CAL_DEV1210: the pump's foregrip back */
          bool same = fgSet[5]; for (int k = 0; k < 12 && same; k++) same = fabsf((&fgL[5][0][0])[k] - good[k]) < 2e-4f; if (same) { memcpy(&fgL[5][0][0], bad, 48); fgSave = 10; LOG("MPVR_PUMP_FG_DEV1211: the pump's own foregrip place back (the user's, 10.210 had put the default in)"); } } return; }   /* DEV1170 */
    char t[620]; snprintf(t, sizeof t, "%s.tmp", p); FILE* f = fopen(t, "w"); if (!f) return;
    for (int w = 0; w < FP_KEYS; w++) if (fgSet[w]) { fprintf(f, "%d", w); for (int a = 0; a < 4; a++) for (int i = 0; i < 3; i++) fprintf(f, " %.5f", fgL[w][a][i]); fprintf(f, "\n"); }
    for (int w = 0; w < FP_KEYS; w++) if (fgRSet1583[w]) { fprintf(f, "%d", 1000 + w); for (int a = 0; a < 4; a++) for (int i = 0; i < 3; i++) fprintf(f, " %.5f", fgR1583[w][a][i]); fprintf(f, "\n"); }   /* MPVR_FG_PER_SIDE_DEV1583 */
    fclose(f); rename(t, p); LOG("MPVR_FOREGRIP_DEV461: saved");
}
static void fg_mirror(const float (*A)[3], float (*B)[3]) {   // the reflection x -> -x in the gun frame (the hand's own X turned too)
    B[0][0] = -A[0][0]; B[0][1] = A[0][1]; B[0][2] = A[0][2]; B[1][0] = A[1][0]; B[1][1] = -A[1][1]; B[1][2] = -A[1][2];
    for (int a = 2; a < 4; a++) { B[a][0] = -A[a][0]; B[a][1] = A[a][1]; B[a][2] = A[a][2]; }
}
static bool fg_get(int w, int gunHand, float (*L)[3]) { if (!fgLoaded) { fgLoaded = true; fg_io(false); } w = own1210(w, gunHand); if (w < 0 || w >= FP_KEYS || !fgSet[w]) return false;   /* MPVR_SUPPORT_GRIP_DEV1393 */   /* MPVR_ANTON_FG_DEV1173: + Anton's key */ { if (!fgFLd1534) fgf_io1534(false); float T[4][3]; memcpy(T, fgL[w], 48); const float t = (fe.act && fe.grip == 1) || gunHand < 0 || gunHand > 1 ? 0.f : s_fgT1534[gunHand];   /* MPVR_FOREGRIP_ALONG_DEV1534 */
        if (fgFSet1534[w] && t > 0.f) for (int k = 0; k < 3; k++) T[0][k] += t * (fgF1534[w][k] - fgL[w][0][k]); if (gunHand == 0) { if (fgRSet1583[w]) { memcpy(T, fgR1583[w], 48); if (fgFSet1534[w] && t > 0.f) for (int k = 0; k < 3; k++) T[0][k] += t * (fgF1534[w][k] - fgR1583[w][0][k]); } memcpy(L, T, 48); } else fg_mirror(T, L); } return true; }   /* MPVR_FG_PER_SIDE_DEV1583 */
static bool fg_saved1395(int w, int h = -1) { w = own1210(w, h); return w >= 0 && w < FP_KEYS && fgSet[w]; }   /* MPVR_SUPPORT_CAL_DEV1395 */
static float s_raw1313[2][4][3]; static double s_rawT1313[2] = {-10.0, -10.0};   /* MPVR_STRIKER_FRONT_DEV1313: where the hand really is (before it is put on the weapon), in the weapon-place space */
static void fg_put(int w, int gunHand, const float (*L)[3]) { if (!fgLoaded) { fgLoaded = true; fg_io(false); } w = own1210(w, gunHand); if (w < 0 || w >= FP_KEYS) return;   /* MPVR_SUPPORT_GRIP_DEV1393: every weapon key (the pistols, the added weapons' own) */ if (gunHand == 0) { if (fgSet[w]) { memcpy(fgR1583[w], L, 48); fgRSet1583[w] = true; LOG("MPVR_FG_PER_SIDE_DEV1583: weapon key %d: the place with the gun in the LEFT hand saved on its own (the right-hand side unchanged)", w); } else { memcpy(fgL[w], L, 48); fgSet[w] = true; memcpy(fgR1583[w], L, 48); fgRSet1583[w] = true; } }   /* MPVR_STRIKER_FRONT_DEV1313: + 73 and 75 (fg_get reads them) */ else { fg_mirror(L, fgL[w]); LOG("MPVR_FG_PER_SIDE_DEV1583: weapon key %d: the place with the gun in the RIGHT hand saved (the left-hand side %s)", w, fgRSet1583[w] ? "keeps its own" : "mirrors it"); } fgSet[w] = true; fgSave = 10; }
static bool s_fgTurn1534; static double s_fgMsgT1534 = -10.0, s_fgDel1534 = -10.0; static char s_fgMsg1534[48];   /* MPVR_FOREGRIP_ALONG_DEV1534: the FOREGRIP window */
static int fgw1534() { return fe.act && fe.grip == 1 && fe.lock && fe.eh >= 0 && fe.eh < 2 && fe.wk >= 0 ? fe.eh : -1; }
static void fg_msg1534(const char* m) { snprintf(s_fgMsg1534, sizeof s_fgMsg1534, "%s", m); s_fgMsgT1534 = now_s(); }
static const char* fg_msgs1534() { return now_s() - s_fgMsgT1534 < 4.0 ? s_fgMsg1534 : ""; }
static int fg_state1534() { if (!fgLoaded) { fgLoaded = true; fg_io(false); } if (!fgFLd1534) fgf_io1534(false); const int w = own1210(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)); if (w < 0 || w >= FP_KEYS) return 0; return (fgSet[w] ? 1 : 0) | (fgFSet1534[w] ? 2 : 0) | (now_s() - s_fgDel1534 < 3.0 ? 4 : 0); }
static int fg_btn1534(float px, float py) { for (int b = 0; b < 10; b++) { if (b == 8) continue; const int c = b & 1, r = b >> 1, x0 = c ? 164 : 8, x1 = c ? 312 : 156, y0 = 26 + r * 36, y1 = y0 + 32; if (px >= x0 && px < x1 && py >= y0 && py < y1) return b; } return -1; }
static void fg_press1534(int b) { const int w = own1210(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)); if (w < 0 || w >= FP_KEYS) return; if (!fgFLd1534) fgf_io1534(false); float sv[4][3];
    if (b == 0 || b == 1) { fe.wmode = true; fe.mmode = false; fe.smode = false; s_fgTurn1534 = b == 1; fg_msg1534(b ? "TURN: THE STICKS TURN THE HAND" : "MOVE: THE STICKS MOVE THE HAND"); }
    else if (b == 2) { fe.wmode = false; fe.mmode = false; fe.smode = false; fg_msg1534("FINGERS"); } else if (b == 3) { fe.hmode = !fe.hmode; fg_msg1534(fe.hmode ? "PALM ON" : "PALM OFF"); }
    else if (b == 4) { fg_put(fe.wk, fe.gun, fe.L); fgSave = 0; fg_io(true); ::armory_two_reseat1317(fe.gun); fg_msg1534("SAVED: BACK END"); }
    else if (b == 5) { if (!fgSet[w]) { fg_msg1534("SAVE THE BACK END FIRST"); host_haptic(80); return; } float o[3] = {fe.L[0][0], fe.L[0][1], fe.L[0][2]}; if (fe.gun == 1) o[0] = -o[0]; memcpy(fgF1534[w], o, 12); fgFSet1534[w] = true; fgf_io1534(true); fg_msg1534("SAVED: FRONT END"); }
    else if (b == 6) { if (!fg_get(fe.wk, fe.gun, sv)) { fg_msg1534("NO BACK END SAVED YET"); host_haptic(80); return; } memcpy(fe.L, sv, 48); fg_msg1534("LOADED: BACK END, TUNE IT"); }
    else if (b == 7) { if (!fgFSet1534[w] || !fg_get(fe.wk, fe.gun, sv)) { fg_msg1534("NO FRONT END SAVED YET"); host_haptic(80); return; } memcpy(fe.L, sv, 48); fe.L[0][0] = fe.gun == 1 ? -fgF1534[w][0] : fgF1534[w][0]; fe.L[0][1] = fgF1534[w][1]; fe.L[0][2] = fgF1534[w][2]; fg_msg1534("LOADED: FRONT END, TUNE IT"); }
    else if (b == 9) { if (now_s() - s_fgDel1534 > 3.0) { s_fgDel1534 = now_s(); fg_msg1534("PRESS DELETE AGAIN TO CONFIRM"); return; } s_fgDel1534 = -10.0; fgFSet1534[w] = false; fgf_io1534(true); fg_msg1534("FRONT END DELETED"); }
    else return; host_haptic(30); LOG("MPVR_FOREGRIP_ALONG_DEV1534: window button %d on weapon %d (own key %d): %s (back %d, front %d)", b, fe.wk, w, s_fgMsg1534, (int)fgSet[w], (int)fgFSet1534[w]); }
static void fg_turn(float (*L)[3], int ax, float t) {   // the hand's axes turned about the gun's axis ax
    const int i = (ax + 1) % 3, j = (ax + 2) % 3; const float c = cosf(t), sn = sinf(t);
    float c0[3]; cross(L[1], L[2], c0); const bool mir1586 = dot(c0, L[3]) < 0.f;   /* MPVR_FG_TURN_HAND_DEV1586: a mirrored hand basis keeps its mirror */
    for (int a = 1; a < 4; a++) { const float u = L[a][i], v = L[a][j]; L[a][i] = u * c - v * sn; L[a][j] = u * sn + v * c; }
    for (int pass = 0; pass < 2; pass++) { norm(L[1]); float d = dot(L[1], L[2]); for (int k = 0; k < 3; k++) L[2][k] -= d * L[1][k]; norm(L[2]); cross(L[1], L[2], L[3]); }
    if (mir1586) { for (int k = 0; k < 3; k++) L[3][k] = -L[3][k]; static double lt; if (now_s() - lt > 2.0) { lt = now_s(); LOG("MPVR_FG_TURN_HAND_DEV1586: a mirrored support hand basis turned, its mirror kept (not twisted)"); } }
}
static bool sup_house(int s) {   // DEV467: the house: the weapon in the other hand is aimed with both hands right now
    static bool on[2]; if (s < 0 || s > 1) return false;
    const bool ok = ((fMenu || (!g_gun[0].valid && !g_gun[1].valid)) && held_key(s) < 0 && held_key(1 - s) >= 0 && (::g_arTwoOn[1 - s] && now_s() - ::g_arTwoT[1 - s] < 0.1)) || (held_key(s) < 0 && held_key(1 - s) >= 0 && ::g_arSupOn1393[1 - s] && now_s() - ::g_arSupT1393[1 - s] < 0.1);   /* MPVR_SUPPORT_GRIP_DEV1393: + a one-handed weapon held by both hands (house and game) */
    if (ok != on[s]) { on[s] = ok; LOG("MPVR_FOREGRIP_DEV467: hand %d %s the weapon", s, ok ? "holds" : "lets go of"); } return ok;
}
static bool sup_near(int s) {   // DEV462: the support hand near a weapon in the house (the finger editor's lock)
    static bool on[2]; if (s < 0 || s > 1) return false;   // DEV465: kept while held (hysteresis), the fore-end of a long weapon is far
    bool ok = (fMenu || (!g_gun[0].valid && !g_gun[1].valid)) && lastOk[0] && lastOk[1] && held_key(s) < 0 && held_key(1 - s) >= 0 && host_grip_value(s) > (on[s] ? 0.25f : 0.5f);
    if (ok) { float d[3]; for (int k = 0; k < 3; k++) d[k] = lastF[0][0][k] - lastF[1][0][k]; const float r = on[s] ? 1.1f : 0.8f; ok = dot(d, d) < r * r; }
    on[s] = ok; return ok;
}
static float fhF[2][4][4][3]; static double fhT[2][4]; static int fhI[2];   // DEV466: each hand's frame, its last four, with their times
static const HostHand* rawH;   // DEV475: vr_hands.h: this frame's controllers
static void set_raw(const HostHand* h) { static HostHand c973[2]; if (h) { c973[0] = h[0]; c973[1] = h[1]; rawH = c973; } else rawH = nullptr; }   /* DEV973: a copy: the caller's array is gone after the call */
static const HostHand* adj_hands() { static HostHand a[2]; a[0] = rawH[0]; a[1] = rawH[1]; ::arms_cal_follow(a); return a; }   /* DEV972: the controllers as what the hands hold is drawn from them (DEV844) */
static void ctrl_frame(const float* gp, const float* gq, const float* sp, bool two, float (*B)[3]) {   // DEV475: the weapon's controller frame (armory two_hand)
    const Quat q = {gq[0], gq[1], gq[2], gq[3]}; const float ex[3] = {1, 0, 0}, ey[3] = {0, 1, 0}, ez[3] = {0, 0, 1}; qrot(q, ex, B[1]); qrot(q, ey, B[2]); qrot(q, ez, B[3]); memcpy(B[0], gp, 12);
    if (two && sp) { float d[3]; for (int k = 0; k < 3; k++) d[k] = sp[k] - gp[k]; const float l = sqrtf(dot(d, d)); if (l > 0.03f) { for (int k = 0; k < 3; k++) B[3][k] = -d[k] / l;
        const float t = dot(B[2], B[3]); for (int k = 0; k < 3; k++) B[2][k] -= t * B[3][k]; norm(B[2]); cross(B[2], B[3], B[1]); } }
}
static float pinF[2][4][3], pinC[2][7]; static double pinT[2]; static bool pinOk[2];   // DEV479: the fore hand's last held frame, its controller then
static int first_hand() { return held_key(1) >= 0 && held_key(0) < 0 ? 1 : 0; }   // DEV466: vr_hands.h: the gun hand posed first
static int gfHi = -2; static double gfAge;   // DEV471: the last gun_frame: the history entry carried by (-1 none), the matrix' age
static const float (*gun_frame(int gh))[3] {   // DEV464: the weapon in hand gh as drawn (tracking space), or the hand itself
    static float F[2][4][3]; if (gh < 0 || gh > 1) return lastF[0];
    const int rp = g_repHeld[gh] >= 0 && g_repHeld[gh] < 10 && now_s() - g_repHeldT[gh] < 0.3 ? g_repHeld[gh] : -1; if (rp < 0) return lastF[gh];
    const float* best = nullptr; float bd = 0.36f;   /* DEV979: 60 cm */
    for (int k = 0; k < 2; k++) { double t; const float* m = armory_hd_matrix(rp, k, &t); if (now_s() - t > 0.3) continue; float d = 0.f; for (int i = 0; i < 3; i++) d += (m[12 + i] - lastF[gh][0][i]) * (m[12 + i] - lastF[gh][0][i]); if (d < bd) { bd = d; best = m; } }
    static double okT979[2]; if (!best) { static double lg979; if (now_s() - lg979 > 1.0) { lg979 = now_s(); LOG("MPVR_GUNFRAME_DEV979: hand %d: the drawn weapon not found near the hand", gh); } return now_s() - okT979[gh] < 0.3 ? F[gh] : lastF[gh]; } okT979[gh] = now_s();   /* DEV979: the last found, not the hand itself */
    float W[4][3]; for (int i = 0; i < 3; i++) { W[0][i] = best[12 + i]; W[1][i] = best[i]; W[2][i] = best[4 + i]; W[3][i] = best[8 + i]; }
    norm(W[1]); norm(W[2]); norm(W[3]);
    {   // DEV466: carried by the gun hand's move since the weapon was drawn
        int bk = -1; double bt = 0.0; for (int k = 0; k < 2; k++) { double t; const float* m = armory_hd_matrix(rp, k, &t); if (m == best) { bt = t; bk = k; } }
        const float* xc = bk >= 0 ? armory_hd_ctrl(rp, bk) : nullptr;
        if (xc && rawH && rawH[gh].valid && rawH[1 - gh].valid) {   // DEV475: from the controllers it was drawn from to the ones of now
            float Br[4][3], Bn[4][3], pl[3], al[3][3]; ctrl_frame(xc, xc + 3, xc + 7, xc[10] > 0.5f, Br); { const HostHand* aH = adj_hands(); ctrl_frame(aH[gh].pos, aH[gh].quat, aH[1 - gh].pos, ::g_arTwoOn[gh], Bn); }   /* DEV972 */
            for (int i = 0; i < 3; i++) { float d[3]; for (int k = 0; k < 3; k++) d[k] = W[0][k] - Br[0][k]; pl[i] = dot(d, Br[1 + i]); for (int a = 0; a < 3; a++) al[a][i] = dot(W[1 + a], Br[1 + i]); }
            for (int k = 0; k < 3; k++) { W[0][k] = Bn[0][k]; for (int a = 0; a < 3; a++) W[1 + a][k] = 0.f; }
            for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { W[0][k] += pl[i] * Bn[1 + i][k]; for (int a = 0; a < 3; a++) W[1 + a][k] += al[a][i] * Bn[1 + i][k]; }
            gfHi = 9; gfAge = now_s() - bt; memcpy(F[gh], W, 48); return F[gh]; }
        int hi = -1; double hd = 0.05; for (int k = 0; k < 4; k++) if (fabs(fhT[gh][k] - bt) < hd) { hd = fabs(fhT[gh][k] - bt); hi = k; }
        gfHi = hi; gfAge = now_s() - bt;   // DEV471
        if (hi >= 0) { const float (*H)[3] = fhF[gh][hi]; const float (*C)[3] = lastF[gh]; float pl[3], al[3][3];
            for (int i = 0; i < 3; i++) { float d[3]; for (int k = 0; k < 3; k++) d[k] = W[0][k] - H[0][k]; pl[i] = dot(d, H[1 + i]); for (int a = 0; a < 3; a++) al[a][i] = dot(W[1 + a], H[1 + i]); }
            for (int k = 0; k < 3; k++) { W[0][k] = C[0][k]; for (int a = 0; a < 3; a++) W[1 + a][k] = 0.f; }
            for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { W[0][k] += pl[i] * C[1 + i][k]; for (int a = 0; a < 3; a++) W[1 + a][k] += al[a][i] * C[1 + i][k]; } }
    }
    memcpy(F[gh], W, 48); return F[gh];
}
static bool fgHk[2]; static float fgHL[2][4][3];   // DEV463: the support hand's place taken at the grab (no saved place)
static bool fg_hold(int s, const float* O, const float* X, const float* Y, const float* Z, float (*L)[3]) {
    if (!fgHk[s]) { const float (*G)[3] = gun_frame(1 - s); const float* S[4] = {O, X, Y, Z};
        for (int i = 0; i < 3; i++) { fgHL[s][0][i] = (O[0] - G[0][0]) * G[1 + i][0] + (O[1] - G[0][1]) * G[1 + i][1] + (O[2] - G[0][2]) * G[1 + i][2]; for (int a = 1; a < 4; a++) fgHL[s][a][i] = dot(S[a], G[1 + i]); }
        fgHk[s] = true; }
    memcpy(L, fgHL[s], 48); return true;
}
static const FPose* auto_pose(int s, bool force = false);   // DEV532 (below)
static char s_fedMsg1195[96];   /* MPVR_FINGER_MENU_DEV1195: the menu heading after a finger row */
static void fed_say1195(const char* m) { snprintf(s_fedMsg1195, sizeof s_fedMsg1195, "%s", m); ::panel_set_title(s_fedMsg1195); LOG("MPVR_FINGER_MENU_DEV1195: %s", m); }
static void fp_reset_finger1195(FPose& P, const FPose& d, int fi) { if (fi < 0 || fi > 4) return;   /* the whole finger: every joint, twist, root */
    P.curl[fi] = d.curl[fi]; P.spread[fi] = d.spread[fi]; for (int j = 0; j < 4; j++) { P.jc[fi][j] = d.jc[fi][j]; P.jf[fi][j] = d.jf[fi][j]; } for (int j = 0; j < 3; j++) { P.fr[fi][j] = d.fr[fi][j]; P.mc[fi][j] = d.mc[fi][j]; } P.mf[fi] = d.mf[fi];
    if (fi == 0) { P.opp = d.opp; P.rot = d.rot; P.cup = d.cup; P.swing = d.swing; for (int j = 0; j < 3; j++) P.tb[j] = d.tb[j]; P.pc = d.pc; P.tt = d.tt; P.tt2 = d.tt2; P.tt3 = d.tt3; for (int j = 0; j < 4; j++) P.thr[j] = d.thr[j]; } }
/* ---- MPVR_FINGER_WINDOW_1227: the FINGER CALIBRATION window ---- */
static char s_cwMsg1227[64], s_cwWhy1227[64]; static double s_cwMsgT1227 = -10, s_cwDefT1227 = -10, s_cwRstT1227 = -10, s_cwWhyT1227 = -10;
static void cw_msg1227(const char* m) { snprintf(s_cwMsg1227, 64, "%s", m); s_cwMsgT1227 = now_s(); }
static bool cw_on1227() { return fe.act && fe.wk >= 0 && rk_hand1525() < 0 && fgw1534() < 0; }   /* MPVR_FINGER_WINDOW_1228: every grip */
static bool s_cwPin1228;   /* MPVR_FINGER_WINDOW_1228: PIN: the window stays still in the air */
static void cw_anchor1227() { if (s_cwPin1228) return; const Quat q = {feQ[0], feQ[1], feQ[2], feQ[3]}; const float ex[3] = {1, 0, 0}, ey[3] = {0, 1, 0}, ez[3] = {0, 0, -1}; float r[3], u[3], f[3]; qrot(q, ex, r); qrot(q, ey, u); qrot(q, ez, f);
    for (int k = 0; k < 3; k++) { const float tg = feHead[k] + f[k] * 0.55f - r[k] * 0.16f - u[k] * 0.10f; fe.anc[k] += (tg - fe.anc[k]) * 0.2f; fe.ax[0][k] = r[k]; fe.ax[1][k] = u[k]; } }
static bool cw_rect1227(int b, int& x0, int& y0, int& x1, int& y1) {   /* MPVR_FINGER_WINDOW_1228: + grip / hand row, PIN */
    if (b == 18) { x0 = 258; x1 = 316; y0 = 2; y1 = 18; return true; } if (b == 19) { x0 = 186; x1 = 254; y0 = 2; y1 = 18; return true; }   /* MPVR_FINGER_OFF_1343 */
    if (b >= 21 && b < 26) { x0 = 6 + (b - 21) * 62; x1 = x0 + 58; y0 = 21; y1 = 39; return true; }
    if (b >= 0 && b < 4) { x0 = 6 + b * 78; x1 = x0 + 74; y0 = 42; y1 = 60; return true; } if (b >= 4 && b < 9) { x0 = 6 + (b - 4) * 62; x1 = x0 + 58; y0 = 63; y1 = 81; return true; }
    if (b == 9) { x0 = 6; x1 = 46; y0 = 84; y1 = 102; return true; } if (b == 11) { x0 = 274; x1 = 314; y0 = 84; y1 = 102; return true; }
    if (b >= 12 && b < 16) { x0 = 6 + (b - 12) * 78; x1 = x0 + 74; y0 = 206; y1 = 226; return true; } if (b == 16 || b == 17) { x0 = b == 16 ? 6 : 162; x1 = x0 + 152; y0 = 229; y1 = 249; return true; }
    if (b >= 30 && b < 40) { const int r = (b - 30) / 2; x0 = (b & 1) ? 262 : 150; x1 = x0 + 40; y0 = 106 + r * 19; y1 = y0 + 17; return true; } return false; }
static int cw_btn1227(float px, float py) { for (int b = 0; b < 40; b++) { if (b == 10 || b == 20 || (b >= 26 && b < 30)) continue; if (b >= 30 && !fe.smode) break; int x0, y0, x1, y1; if (cw_rect1227(b, x0, y0, x1, y1) && px >= x0 && px < x1 && py >= y0 && py < y1) return b; } return 20; }
static void cw_parse1227(const char* c, FPose& fp) { float a[120] = {}; int n = 0, k; float v; while (n < 120 && sscanf(c, "%f%n", &v, &k) == 1) { a[n++] = v; c += k; }
    fp = FPose{}; fp.set = a[0]; for (int i = 0; i < 5; i++) { fp.curl[i] = a[1 + i]; fp.spread[i] = a[6 + i]; } fp.opp = a[11]; fp.rot = a[12]; fp.cup = n > 13 ? a[13] : .6f; fp.swing = n > 14 ? a[14] : 0;
    if (n >= 35) for (int i = 0; i < 20; i++) fp.jc[i / 4][i % 4] = a[15 + i]; if (n >= 38) for (int i = 0; i < 3; i++) fp.tb[i] = a[35 + i]; if (n >= 39) fp.pc = a[38]; if (n >= 40) fp.tt = a[39]; if (n >= 42) { fp.tt2 = a[40]; fp.tt3 = a[41]; }
    if (n >= 46) for (int i = 0; i < 4; i++) fp.thr[i] = a[42 + i]; if (n >= 58) for (int i = 0; i < 12; i++) fp.fr[1 + i / 3][i % 3] = a[46 + i]; if (n >= 67) for (int i = 0; i < 9; i++) fp.mc[2 + i / 3][i % 3] = a[58 + i]; if (n >= 70) for (int i = 0; i < 3; i++) fp.mc[1][i] = a[67 + i];
    if (n >= 75) for (int i = 0; i < 5; i++) fp.mf[i] = a[70 + i]; if (n >= 95) for (int i = 0; i < 20; i++) fp.jf[i / 4][i % 4] = a[75 + i]; }
static void cw_restore1227() {   /* MPVR_FINGER_WINDOW_1227: the held item as delivered: both hands' fingers of this grip, the finger sizes, the sword's place in the fist */
    const int key = fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)); if (key < 0 || key >= FP_KEYS) return; fp_push(); std::string t; int got = 0, gz = 0;
    if (::bundle_asset1227("mpvr_fingerpose.txt", &t)) { size_t q = 0; while (q < t.size()) { size_t e = t.find('\n', q); if (e == std::string::npos) e = t.size(); const std::string ln = t.substr(q, e - q); q = e + 1; int k, h, g, n;
            if (sscanf(ln.c_str(), "%d %d %d%n", &k, &h, &g, &n) == 3 && k == key && g == fe.grip && (h == 0 || h == 1)) { cw_parse1227(ln.c_str() + n, fpTab[key][h][g]); got++; } } }
    if (!got) { FPose d = fp_default(fe.wk, fe.grip); fpTab[key][0][fe.grip] = fpTab[key][1][fe.grip] = d; }
    auto& WZ = fe.grip == 2 ? wszS : wsz; for (int h = 0; h < 2; h++) for (int i = 0; i < 5; i++) WZ[key][h][i] = 1.f;
    if (::bundle_asset1227("mpvr_fingersize.txt", &t)) { size_t q = 0; const char tag = fe.grip == 2 ? 'S' : 'W'; while (q < t.size()) { size_t e = t.find('\n', q); if (e == std::string::npos) e = t.size(); const std::string ln = t.substr(q, e - q); q = e + 1; char c; int k, h; float v[5];
            if (sscanf(ln.c_str(), " %c %d %d %f %f %f %f %f", &c, &k, &h, v, v + 1, v + 2, v + 3, v + 4) == 8 && c == tag && k == key && (h == 0 || h == 1)) { for (int i = 0; i < 5; i++) WZ[key][h][i] = v[i]; gz++; } } }
    if ((fe.wk == 107 || fe.wk == 108) && ::bundle_asset1227("mpvr_sword_fist1225.txt", &t)) ::sword1227_fist_restore(t.c_str());
    fpSave = fszSave = 0; fp_io(true); host_haptic(90); cw_msg1227(got ? "RESTORED AS DELIVERED" : "RESTORED (BASIC POSE)");
    LOG("MPVR_FINGER_WINDOW_1227: RESTORE DEFAULT: item %d (key %d) grip %d: %d pose lines, %d size lines from the APK%s", fe.wk, key, fe.grip, got, gz, fe.wk == 107 || fe.wk == 108 ? ", the sword's place in the fist too" : ""); }
static void cw_press1227(int b) { const int key = fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)); if (key < 0 || key >= FP_KEYS) return;   /* MPVR_FINGER_WINDOW_1228 */ FPose& P = fpTab[key][fe.eh][fe.grip]; const double t = now_s();
    if (b == 19) { fpSave = fszSave = 0; fp_io(true); if (fe.wk == 109) ::tv_save1338(); g_fedOn = 0.f; host_haptic(80); LOG("MPVR_FINGER_OFF_1343: TURN OFF in the window: item %d saved, the calibration is off", fe.wk); return; }   /* MPVR_FINGER_OFF_1343 */
    if (b == 0) { fe.wmode = fe.hmode = fe.smode = fe.mmode = false; cw_msg1227("FINGERS: BEND THE JOINTS"); }
    else if (b == 1) { fe.hmode = !fe.hmode; fe.wmode = fe.smode = fe.mmode = false; cw_msg1227(fe.hmode ? "PALM MODE ON" : "PALM MODE OFF"); }
    else if (b == 2) { fe.wmode = true; fe.hmode = fe.smode = fe.mmode = false; cw_msg1227(fe.grip == 2 ? "SPIN PIVOT: WHERE IT TURNS ON THE FINGER" : fe.grip == 1 ? "HAND PLACE ON THE FOREGRIP" : "ITEM PLACE: MOVE / TURN IT IN THE HAND"); }
    else if (b == 18) { s_cwPin1228 = !s_cwPin1228; cw_msg1227(s_cwPin1228 ? "PINNED: THE WINDOW STAYS HERE" : "UNPINNED: IT FOLLOWS THE HEAD"); }
    else if (b >= 21 && b <= 23) { g_fedGrip = (float)(b - 21); fe.lock = false; fe.wmode = fe.hmode = fe.smode = fe.mmode = false; fe.seg = 0; cw_msg1227(b == 21 ? "MAIN GRIP" : b == 22 ? "FOREGRIP: HOLD IT WITH BOTH HANDS" : "SPIN: THE GRIP FOR SPINNING"); }
    else if (b == 24 || b == 25) { g_fedHand = b == 24 ? 1.f : 2.f; fe.lock = false; cw_msg1227(b == 24 ? "LEFT HAND" : "RIGHT HAND"); }
    else if (b == 3) { fe.smode = !fe.smode; fe.wmode = fe.hmode = fe.mmode = false; cw_msg1227(fe.smode ? "FINGER SIZE" : "FINGERS"); }
    else if (b >= 4 && b < 9) { fe.fin = b - 4; fe.seg = 0; fe.wmode = fe.hmode = fe.smode = fe.mmode = false; }
    else if (b == 9 || b == 11) { const int n = fe.fin == 0 ? 11 : 7; fe.seg = (fe.seg + (b == 11 ? 1 : n - 1)) % n; fe.wmode = fe.hmode = fe.smode = fe.mmode = false; }
    else if (b == 12) { if (undoN > 0) { const int i = --undoN % 32; const int k = fp_key1192(undoK[i][0], undoK[i][1]); fpTab[k][0][undoK[i][2]] = fpTab[k][1][undoK[i][2]] = undoP[i]; fpSave = 10; cw_msg1227("UNDONE"); } else cw_msg1227("NOTHING TO UNDO"); }
    else if (b == 13) { fpTab[key][1 - fe.eh][fe.grip] = P; for (int i = 0; i < 5; i++) (fe.grip == 2 ? wszS : wsz)[key][1 - fe.eh][i] = (fe.grip == 2 ? wszS : wsz)[key][fe.eh][i]; fpSave = fszSave = 10; cw_msg1227("THE OTHER HAND IS THE SAME NOW"); }
    else if (b == 14) { fp_push(); const FPose d0 = fp_default(fe.wk, fe.grip); P.opp = d0.opp; P.rot = d0.rot; P.swing = d0.swing; for (int j = 0; j < 4; j++) P.jc[0][j] = d0.jc[0][j]; for (float& v : P.tb) v = 0.f; P.pc = P.tt = P.tt2 = P.tt3 = 0.f; P.set = 1.f; fpTab[key][1 - fe.eh][fe.grip] = P; fpSave = 10; cw_msg1227("THE THUMB IS BASIC AGAIN"); }
    else if (b == 15) { if (t - s_cwDefT1227 > 3.0) { s_cwDefT1227 = t; cw_msg1227("PRESS BASIC POSE AGAIN"); return; } s_cwDefT1227 = -10; fp_push(); P = fp_default(fe.wk, fe.grip); P.set = 1.f; fpTab[key][1 - fe.eh][fe.grip] = P; fpSave = 10; cw_msg1227("BASIC POSE (UNDO GOES BACK)"); }
    else if (b == 16) { fpSave = fszSave = 0; fp_io(true); cw_msg1227("SAVED"); }
    else if (b == 17) { if (t - s_cwRstT1227 > 3.0) { s_cwRstT1227 = t; cw_msg1227("PRESS RESTORE DEFAULT AGAIN"); host_haptic(60); return; } s_cwRstT1227 = -10; cw_restore1227(); return; }
    else if (b >= 30 && b < 40) { float& zz = fsz[0][(b - 30) / 2]; zz = fmaxf(50.f, fminf(160.f, zz + ((b & 1) ? 5.f : -5.f))); fszSave = 10; }
    else return; host_haptic(30); LOG("MPVR_FINGER_WINDOW_1227: button %d: item %d (key %d) hand %d: finger %d joint %d, mode %s: %s", b, fe.wk, key, fe.eh, fe.fin, fe.seg, fe.wmode ? "ITEM" : fe.hmode ? "PALM" : fe.smode ? "SIZE" : "FINGERS", now_s() - s_cwMsgT1227 < .1 ? s_cwMsg1227 : ""); }
static void fe_tick() {
    if (!fpLoaded) { fpLoaded = true; fp_io(false); }
    if (fpSave > 0 && --fpSave == 0) fp_io(true);
    if (fszSave > 0 && --fszSave == 0) fp_io(true);   // DEV422
    if (fgSave > 0 && --fgSave == 0) fg_io(true);   // DEV461
    if (feWSave > 0 && --feWSave == 0) { const bool ok = armory_save_cal(); LOG("MPVR_FINGER_EDITOR_DEV417: weapon place saved %d", (int)ok); }
    if (g_fedReq == 5 && !(fe.act && fe.wk >= 0 && fe.eh >= 0)) {   // DEV533: the wrap without the editor: the weapon in the hand
        const int h = held_key(1) >= 0 ? 1 : held_key(0) >= 0 ? 0 : -1; const FPose* A = h >= 0 ? auto_pose(h, true) : nullptr;
        if (h >= 0 && A) { const int wk = fp_key1192(held_key(h), h); FPose& P = fpTab[wk][h][0]; if (P.set < 0.1f) P = fp_default(wk, 0); P.opp = A->opp; P.rot = A->rot; P.swing = A->swing; for (int j = 0; j < 4; j++) P.jc[0][j] = A->jc[0][j]; P.pc = A->pc;
            for (float& v : P.tb) v = 0.f; P.tt = P.tt2 = P.tt3 = 0.f; P.set = 1.f; fpTab[wk][1 - h][0] = P; fpSave = 10; host_haptic(60); LOG("MPVR_THUMB_WRAP_DEV533: weapon %d hand %d: palm %.2f, opp %.2f", wk, h, A->pc, A->opp); }
        else LOG("MPVR_THUMB_WRAP_DEV533: no HD weapon fitted in a hand (held %d %d)", held_key(0), held_key(1));
        g_fedReq = 0; }
    if (g_fedReq && g_fedReq != 5) { const int gun = held_key(1) >= 0 ? 1 : held_key(0) >= 0 ? 0 : -1;   /* MPVR_FINGER_MENU_DEV1194: the weapon in the hand now */
        if (gun >= 0) { const int grip = g_fedGrip > 2.5f ? 0 : g_fedGrip > 1.5f ? 2 : g_fedGrip > 0.5f ? 1 : 0; int eh = rk_hand1525() >= 0 ? rk_hand1525() : grip == 1 ? 1 - gun : g_fedHand < 0.5f ? gun : g_fedHand < 1.5f ? 0 : 1; if (grip != 1 && held_key(eh) < 0) eh = gun;
            if (!fe.act) { fe.gun = gun; fe.grip = grip; fe.eh = eh; } const int wk = held_key(grip == 1 ? fe.gun : fe.eh); if (wk >= 0) fe.wk = wk;
            static const char* const fn1194[5] = {"THUMB", "INDEX", "MIDDLE", "RING", "PINKY"}; LOG("MPVR_FINGER_MENU_DEV1194: row %d on weapon %d (own pose key %d), hand %d, grip %d, finger %s, editor %s", g_fedReq, fe.wk, fe.wk >= 0 ? fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)) : -1, fe.eh, fe.grip, fn1194[fe.fin >= 0 && fe.fin < 5 ? fe.fin : 0], fe.act ? "on" : "off"); }
        else { LOG("MPVR_FINGER_MENU_DEV1194: row %d: no weapon in a hand", g_fedReq); fe.wk = -1; fed_say1195("NO WEAPON IN A HAND: TAKE THE WEAPON FIRST"); } }
    if (g_fedReq && fe.wk >= 0 && fe.eh >= 0) {   // the menu rows: 1 undo, 2 reset finger, 3 reset weapon (this hand / grip), 4 copy to the other hand
        FPose& P = fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][fe.eh][fe.grip]; const FPose d = fp_default(fe.wk, fe.grip);
        if (g_fedReq == 1) { if (undoN > 0) { const int i = --undoN % 32; fpTab[undoK[i][0]][undoK[i][1]][undoK[i][2]] = undoP[i]; } }
        else if (g_fedReq == 2) { if (P.set > 0.1f) { fp_push(); const int fi = fe.mode == 2 ? 0 : fe.fin;   /* MPVR_FINGER_RESET_DEV1193: the whole finger */
            if (fi >= 0 && fi < 5) { P.curl[fi] = d.curl[fi]; P.spread[fi] = d.spread[fi]; for (int j = 0; j < 4; j++) { P.jc[fi][j] = d.jc[fi][j]; P.jf[fi][j] = d.jf[fi][j]; } for (int j = 0; j < 3; j++) { P.fr[fi][j] = d.fr[fi][j]; P.mc[fi][j] = d.mc[fi][j]; } P.mf[fi] = d.mf[fi];
              if (fi == 0) { P.opp = d.opp; P.rot = d.rot; P.cup = d.cup; P.swing = d.swing; for (int j = 0; j < 3; j++) P.tb[j] = d.tb[j]; P.pc = d.pc; P.tt = d.tt; P.tt2 = d.tt2; P.tt3 = d.tt3; for (int j = 0; j < 4; j++) P.thr[j] = d.thr[j]; }
              fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][1 - fe.eh][fe.grip] = P; fpSave = 10; LOG("MPVR_FINGER_RESET_DEV1193: weapon %d hand %d grip %d: finger %d fully reset (all joints, twist)", fe.wk, fe.eh, fe.grip, fi); host_haptic(60); } } }
        else if (g_fedReq == 7 || g_fedReq == 8) { fp_push(); if (P.set < 0.1f) P = d; const bool all = g_fedReq == 8; for (int fi = 0; fi < 5; fi++) if (all || fi == 0) fp_reset_finger1195(P, d, fi);   /* DEV1195 */
            P.set = 1.f; fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][1 - fe.eh][fe.grip] = P; if (fe.grip == 0) for (int hh = 0; hh < 2; hh++) { FPose& Q = fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][hh][2]; if (Q.set > 0.1f) for (int fi = 0; fi < 5; fi++) if (all || fi == 0) fp_reset_finger1195(Q, fp_default(fe.wk, 2), fi); }   /* the SPIN pose (thumb on the rest) too */ fpSave = 10; host_haptic(80); char m[96]; snprintf(m, sizeof m, "%s RESET ON THE WEAPON IN THE %s HAND", all ? "ALL FINGERS" : "THUMB", fe.eh == 0 ? "LEFT" : "RIGHT"); fed_say1195(m); }
        else if (g_fedReq == 6) { s_apNoMove1193 = true; apOk[fe.eh] = false; const FPose* A = auto_pose(fe.eh, true); s_apNoMove1193 = false;   /* MPVR_FINGER_WRAP_DEV1193: all fingers onto the weapon */
            if (A) { host_haptic(80); fed_say1195("ALL FINGERS WRAPPED ON THE WEAPON"); fp_push(); P = *A; P.set = 1.f; fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][1 - fe.eh][fe.grip] = P; fpSave = 10; LOG("MPVR_FINGER_WRAP_DEV1193: weapon %d (pose key %d) hand %d grip %d: all fingers wrapped on the weapon (thumb in %.2f, index %.2f %.2f %.2f)", fe.wk, fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)), fe.eh, fe.grip, A->opp, A->jc[1][0], A->jc[1][1], A->jc[1][2]); }
            else fed_say1195("NO HD WEAPON IN THAT HAND TO WRAP ON"); apOk[fe.eh] = false; }
        else if (g_fedReq == 3) { fp_push(); P = d; P.set = 0.f; fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][1 - fe.eh][fe.grip] = P; host_haptic(60); LOG("MPVR_FINGER_MENU_DEV1194: weapon %d hand %d grip %d: all fingers back to the default", fe.wk, fe.eh, fe.grip); }
        else if (g_fedReq == 4) { FPose c = P; c.set = 1.f; fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][1 - fe.eh][fe.grip] = c; }
        else if (g_fedReq == 5) { const FPose* A = auto_pose(fe.eh, true);   // DEV532: THUMB AUTO WRAP (EXPERIMENTAL)
            if (A) { fp_push(); if (P.set < 0.1f) P = d; P.opp = A->opp; P.rot = A->rot; P.swing = A->swing; for (int j = 0; j < 4; j++) P.jc[0][j] = A->jc[0][j]; P.pc = A->pc; for (float& v : P.tb) v = 0.f; P.tt = P.tt2 = P.tt3 = 0.f; P.set = 1.f;
                fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][1 - fe.eh][fe.grip] = P; LOG("MPVR_THUMB_WRAP_DEV532: weapon %d grip %d: palm %.2f, opp %.2f, joints %.2f %.2f %.2f %.2f", fe.wk, fe.grip, A->pc, A->opp, A->jc[0][0], A->jc[0][1], A->jc[0][2], A->jc[0][3]); }
            else LOG("MPVR_THUMB_WRAP_DEV532: no HD weapon fitted in that hand"); }
        fpSave = 30; LOG("MPVR_FINGER_EDITOR_DEV411: action %d (weapon %d hand %d grip %d)", g_fedReq, fe.wk, fe.eh, fe.grip);
    }
    g_fedReq = 0;
    const int rk1525 = rk_hand1525(); const int gun = rk1525 >= 0 ? 1 - rk1525 : held_key(1) >= 0 ? 1 : held_key(0) >= 0 ? 0 : -1;
    { static int lr = -2; if (g_fedOn > 0.5f && g_fedGrip > 2.5f && rk1525 != lr) { lr = rk1525; LOG("MPVR_SLIDE_RACK_FINGERS_DEV1525: SLIDE RACK: %s", rk1525 >= 0 ? "a hand on the slide: the finger editor edits it (fingers, Y = palm)" : "no hand on the slide: the finger editor waits, Y = GRASP 1 / 2"); } }
    if (g_fedOn < 0.5f || (g_fedGrip > 2.5f && rk1525 < 0) || ::g_hndCap || g_panelOpen || !active() || (gun < 0 && !fe.lock)) {   /* MPVR_SLIDE_RACK_TAB_DEV1524: no finger editing in SLIDE RACK */
        if (fe.act) { LOG("MPVR_FINGER_EDITOR_DEV411: off"); if (fpSave > 0 || fszSave > 0) { fp_io(true); fpSave = fszSave = 0; } }   /* DEV435: saved at once when the editor stops */
        if (fpSave > 0 || fszSave > 0) { fpSave = fszSave = 0; fp_io(true); } if (fgSave > 0) { fgSave = 0; fg_io(true); } if (feWSave > 0) { feWSave = 0; armory_save_cal(); }   // DEV463: written at once when the editor turns off
        if (g_fedOn > 0.5f) { const char* why = (g_fedGrip > 2.5f && rk1525 < 0) ? "SLIDE RACK: A HAND ON THE SLIDE" : ::g_hndCap ? "HAND CAPTURE IS ON" : g_panelOpen ? "CLOSE THE MENU (B)" : !active() ? "FPS ARMS ON (VR BODY)" : "A WEAPON / ITEM IN A HAND";   /* MPVR_FINGER_WINDOW_1227 */
            snprintf(s_cwWhy1227, 64, "%s", why); s_cwWhyT1227 = now_s(); cw_anchor1227(); static double lw; if (now_s() - lw > 5.0) { lw = now_s(); LOG("MPVR_FINGER_WINDOW_1227: waiting: %s", why); } }
        fe.act = fe.lock = false; g_fedMuzH = -1;
        static double tw; if (g_fedOn > 0.5f && now_s() - tw > 3.0) { tw = now_s(); LOG("MPVR_FINGER_EDITOR_DEV413: waiting (menu %d, fps arms %d, weapon L %d R %d)", (int)g_panelOpen, (int)active(), held_key(0), held_key(1)); }
        return; }
    const double now = fnow(); const float dt = fe.act ? fminf(0.05f, (float)(now - fe.t)) : 0.f; if (fe.act && now - fe.t < 0.004) return;   // once a frame
    if (!fe.act) { fe.act = true; fe.lock = false; fe.mode = 0; fe.arm = true; LOG("MPVR_FINGER_EDITOR_DEV411: on"); }
    fe.t = now; g_fedT = now; if (gun >= 0) fe.gun = gun;
    const int grip = g_fedGrip > 2.5f ? 0 : g_fedGrip > 1.5f ? 2 : g_fedGrip > 0.5f ? 1 : 0; int eh = rk_hand1525() >= 0 ? rk_hand1525() : grip == 1 ? 1 - fe.gun : g_fedHand < 0.5f ? fe.gun : g_fedHand < 1.5f ? 0 : 1;
    if (grip != 1 && held_key(eh) < 0) eh = fe.gun;
    if (grip != fe.grip || eh != fe.eh) fe.lock = false;
    fe.grip = grip; fe.eh = eh; const int wk = held_key(grip == 1 ? fe.gun : eh); if (wk >= 0) fe.wk = wk; if (fe.wk < 0) { snprintf(s_cwWhy1227, 64, "A WEAPON / ITEM IN A HAND"); s_cwWhyT1227 = now_s(); cw_anchor1227(); return; }   /* MPVR_FINGER_WINDOW_1227 */
    { static int itemK = -1; if (fe.wk != itemK) { itemK = fe.wk; if (itemK >= 14 && grip == 0) { fe.wmode = true; fe.mmode = false; fe.smode = false; LOG("MPVR_FINGER_EDITOR_DEV629: item %d: its place and size first", itemK); } } }   // DEV629
    if (grip == 1 && !fe.lock && ((!fMenu && g_vrTwoHandAttached && g_vrTwoHandSupport == eh) || sup_house(eh) || sup_near(eh)) && lastOk[0] && lastOk[1]) {   /* DEV462: + the house */   // lock the support hand on the weapon (in the gun hand's frame)
        const float (*G)[3] = gun_frame(fe.gun); const float (*S)[3] = lastF[eh]; bool raw1585 = false; { const int ow = own1210(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)); if (fe.gun == 0 && ow >= 42 && ow < FP_KEYS && !fgRSet1583[ow] && now_s() - s_rawT1313[eh] < 0.3) { S = s_raw1313[eh]; raw1585 = true; LOG("MPVR_FG_LOCK_RAW_DEV1584: weapon %d (own key %d) in the left hand: the support hand locks where the controller really is (no own left-side place yet)", fe.wk, ow); } }
        for (int i = 0; i < 3; i++) { fe.L[0][i] = (S[0][0] - G[0][0]) * G[1 + i][0] + (S[0][1] - G[0][1]) * G[1 + i][1] + (S[0][2] - G[0][2]) * G[1 + i][2];
            for (int a = 1; a < 4; a++) fe.L[a][i] = dot(S[a], G[1 + i]); }
        fe.lock = true; s_fgEd1587 = false; host_haptic(30); LOG("MPVR_FINGER_EDITOR_DEV411: support hand locked");
        { float sv[4][3]; if (raw1585) LOG("MPVR_FG_LOCK_KEEP_DEV1585: weapon %d: the old mirrored place NOT loaded, the hand stays where it is", fe.wk); else if (fg_get(fe.wk, fe.gun, sv)) memcpy(fe.L, sv, 48); }   // DEV461: from the saved foregrip place
    }
    FPose& P = fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][eh][grip]; if (P.set < 0.1f) { P = fp_default(fe.wk, grip); if (!grip && g_fedAuto > 0.5f && apOk[eh]) { P = apP[eh]; P.set = 0.25f; }
        if (grip == 2) { if (fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][eh][0].set > 0.5f) P = fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][eh][0]; for (int i = 2; i < 5; i++) { P.curl[i] = 0.05f; for (int j = 0; j < 3; j++) P.jc[i][j] = 0.f; } P.set = 0.25f; } }   // DEV481: SPIN starts from the grip, three fingers straight   // DEV423: editing starts from the fitted grip
    if (grip == 1) {   /* MPVR_SUPPORT_CAL_DEV1395: held only while the grip is held; the free hand saves its place by X / A */
        static double rel1395 = -1.0; static bool xp1395; const float gv = host_grip_value(eh);
        if (fe.lock && gv < 0.25f) { if (rel1395 < 0.0) rel1395 = now_s(); else if (now_s() - rel1395 > 0.12) { rel1395 = -1.0; { const int ow = own1210(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)); if (s_fgEd1587 && fe.gun == 0 && ow >= 42 && ow < FP_KEYS) { fg_put(fe.wk, fe.gun, fe.L); fgSave = 0; fg_io(true); ::armory_two_reseat1317(fe.gun); host_haptic(90); LOG("MPVR_FG_AUTOSAVE_DEV1587: weapon %d (own key %d) in the left hand: the moved support place SAVED on letting go (%.1f %.1f %.1f cm)", fe.wk, ow, fe.L[0][0] * 100.f, fe.L[0][1] * 100.f, fe.L[0][2] * 100.f); } } s_fgEd1587 = false; fe.lock = false; if (fgSave > 0) { fgSave = 0; fg_io(true); } host_haptic(15); LOG("MPVR_SUPPORT_CAL_DEV1395: hand %d let go of weapon %d: the hand is free (its place %s)", eh, fe.wk, fg_saved1395(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)) ? "saved" : "not saved"); } } else rel1395 = -1.0;
        HostInput in0; host_get_input(&in0); const bool xb = (in0.buttons & 0x5u) != 0;
        if (xb && !xp1395 && !fe.lock && lastOk[0] && lastOk[1]) { const float (*G)[3] = gun_frame(fe.gun); const float (*S)[3] = lastF[eh]; LOG("MPVR_FG_SAVE_SEEN_DEV1589: X / A: the free hand saved where it is DRAWN (not the raw controller)"); float d = 0.f; for (int k = 0; k < 3; k++) d += (S[0][k] - G[0][k]) * (S[0][k] - G[0][k]); d = sqrtf(d);
            if (now_s() - s_rawT1313[eh] > 0.3) LOG("MPVR_SUPPORT_CAL_DEV1395: X / A: the hand's place is %.2f s old: nothing saved", now_s() - s_rawT1313[eh]);
            else if (d > 0.35f) { host_haptic(10); LOG("MPVR_SUPPORT_CAL_DEV1395: X / A: hand %d is %.0f cm from weapon %d: too far (35 cm), nothing saved", eh, d * 100.f, fe.wk); }
            else { float L[4][3]; for (int i = 0; i < 3; i++) { L[0][i] = (S[0][0] - G[0][0]) * G[1 + i][0] + (S[0][1] - G[0][1]) * G[1 + i][1] + (S[0][2] - G[0][2]) * G[1 + i][2]; for (int a = 1; a < 4; a++) L[a][i] = dot(S[a], G[1 + i]); }
                memcpy(fe.L, L, 48); fg_put(fe.wk, fe.gun, L); fgSave = 0; fg_io(true); ::armory_two_reseat1317(fe.gun); host_haptic(90);
                LOG("MPVR_SUPPORT_CAL_DEV1395: hand %d: the grip on weapon %d (own key %d) SAVED where the free hand is put (%.1f %.1f %.1f cm, %.0f cm from the grip)", eh, fe.wk, own1210(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)), L[0][0] * 100.f, L[0][1] * 100.f, L[0][2] * 100.f, d * 100.f); } }
        xp1395 = xb; }
    if (grip == 1 && !fe.lock) {   /* MPVR_FINGER_WINDOW_1228: the window works before the foregrip is locked */
        cw_anchor1227(); HostInput in0; host_get_input(&in0); const int ws0 = 1 - eh; static bool a0 = true; fe.hov = -1; s_cx1529 = -1.f;
        if (lastOk[ws0]) { const float* O2 = lastF[ws0][0]; const float* Z2 = lastF[ws0][3]; const float d2[3] = {-Z2[0], -Z2[1], -Z2[2]}; float n[3]; cross(fe.ax[0], fe.ax[1], n); const float dn = dot(d2, n);
            if (fabsf(dn) > 1e-4f) { float q[3]; for (int k = 0; k < 3; k++) q[k] = fe.anc[k] - O2[k]; const float t = dot(q, n) / dn; if (t > 0.f && t < 3.f) { float h[3]; for (int k = 0; k < 3; k++) h[k] = O2[k] + d2[k] * t - fe.anc[k];
                const float px = (dot(h, fe.ax[0]) / 0.336f + 0.5f) * 320.f, py = (0.5f - dot(h, fe.ax[1]) / 0.3024f) * 288.f; if (px >= 0.f && px < 320.f && py >= 0.f && py < 288.f) { s_cx1529 = px; s_cy1529 = py; fe.hov = cw_btn1227(px, py); } } } }
        const float t0 = in0.axes[4 + ws0]; if (a0 && t0 > 0.6f) { a0 = false; if (fe.hov >= 0 && fe.hov < 40 && fe.hov != 20 && fe.hov != 10) cw_press1227(fe.hov); } if (t0 < 0.3f) a0 = true; return; }
    // DEV422: the edited hand's stick click: FINGERS / WEAPON. FINGERS: either trigger takes the next joint (base, middle, tip; the thumb 4) and then the
    // next finger; the other stick up / down: the finger's direction (the thumb: up / down), left / right: that joint to / from the grip; the edited
    // hand's stick: the thumb round the grip (up / down) and its twist, a finger: left / right the whole finger, up / down the palm's cup. WEAPON: the
    // other stick up / down / left / right, the edited hand's stick forward / back and turn, the other stick's click: straight. X / A: HAND MODE. The
    // size window under the panel: the other controller points at - / +, its trigger presses.
    HostInput in; host_get_input(&in); const int fs = eh, ws = 1 - eh, gs = grip == 1 ? 1 - eh : eh;
    auto dz = [](float a) { return fabsf(a) < 0.15f ? 0.f : (a - (a > 0 ? 0.15f : -0.15f)) / 0.85f; };
    auto cl = [](float v, float a, float b) { return fmaxf(a, fminf(b, v)); };
    const float fx = dz(in.axes[fs * 2]), fy = dz(in.axes[fs * 2 + 1]), wx = dz(in.axes[ws * 2]), wy = dz(in.axes[ws * 2 + 1]);
    fe.hov = -1; s_cx1529 = -1.f;
    const int pw1528 = (rk_hand1525() >= 0 || fgw1534() >= 0) ? eh : ws;   /* MPVR_SLIDE_RACK_WINDOW_DEV1528: the slide hand points at its window */
    if (lastOk[pw1528]) {   // the other controller's ray (-Z) on the panel
        const bool raw1530 = (rk_hand1525() >= 0 || fgw1534() >= 0) && now_s() - s_rawAT1530[pw1528] < 0.3; const float* O2 = raw1530 ? s_rawO1530[pw1528] : lastF[pw1528][0]; const float* Z2 = raw1530 ? s_rawZ1530[pw1528] : lastF[pw1528][3]; const float d2[3] = {-Z2[0], -Z2[1], -Z2[2]}; float n[3]; cross(fe.ax[0], fe.ax[1], n); const float dn = dot(d2, n);
        if (fabsf(dn) > 1e-4f) { float q[3]; for (int k = 0; k < 3; k++) q[k] = fe.anc[k] - O2[k]; const float t = dot(q, n) / dn;
            if (t > 0.f && t < 3.f) { float h[3]; for (int k = 0; k < 3; k++) h[k] = O2[k] + d2[k] * t - fe.anc[k];
                const float px = (dot(h, fe.ax[0]) / 0.336f + 0.5f) * 320.f, py = (0.5f - dot(h, fe.ax[1]) / 0.3024f) * 288.f;   /* MPVR_FINGER_WINDOW_1227: bigger */
                if (px >= 0.f && px < 320.f && py >= 0.f && py < 288.f) { s_cx1529 = px; s_cy1529 = py; fe.hov = 20; const int row = (int)((py - 162.f) / 24.f); if (rk_hand1525() >= 0) fe.hov = rk_btn1529(px, py); else if (fgw1534() >= 0) fe.hov = fg_btn1534(px, py); else if (cw_on1227()) fe.hov = cw_btn1227(px, py); else
                    if (py >= 162.f && row < 5) { if (px >= 140.f && px < 190.f) fe.hov = row * 2; else if (px >= 260.f && px < 310.f) fe.hov = row * 2 + 1; } } } } }
    static bool a1 = true, a2 = true, fcp, cp, bp;
    auto next = [&]() { if (++fe.seg > (fe.fin == 0 ? 10 : 6)) { fe.seg = 0; fe.fin = (fe.fin + 1) % 5; } host_haptic(15); };
    auto prev = [&]() { if (--fe.seg < 0) { fe.fin = (fe.fin + 4) % 5; fe.seg = fe.fin == 0 ? 10 : 6; } host_haptic(15); };
    auto step = [&](int ax) { if (ax == 5) next(); else prev(); static double lg; if (now_s() - lg > 1.0) { lg = now_s(); LOG("MPVR_FE_STEP_1287: %s trigger: finger %d joint %d", ax == 5 ? "right (next)" : "left (back)", fe.fin, fe.seg); } };
    const float t1 = in.axes[4 + fs], t2 = in.axes[4 + ws];
    if (rk_hand1525() >= 0) { static double lt; if (now_s() - lt > 1.0) { lt = now_s(); LOG("MPVR_SLIDE_RACK_AIM_DEV1530: hand %d aims at the window: %s, px %.0f py %.0f, button %d, trigger %.2f, real controller %s", eh, s_cx1529 >= 0.f ? "ON IT" : "off it", s_cx1529, s_cy1529, fe.hov, t1, now_s() - s_rawAT1530[eh] < 0.3 ? "yes" : "NO (the locked hand)"); } }
    if (a1 && t1 > 0.6f && fgw1534() >= 0) { a1 = false; if (fe.hov >= 0 && fe.hov < 10 && fe.hov != 8) fg_press1534(fe.hov); else if (!fe.wmode) step(4 + fs); }   /* MPVR_FOREGRIP_ALONG_DEV1534 */
    else if (a1 && t1 > 0.6f) { a1 = false; if (rk_hand1525() >= 0) { const int b = fe.hov;   /* MPVR_SLIDE_RACK_WINDOW_DEV1528: the trigger only presses the window */
            if (b == 0 || b == 1) { fe.wmode = b == 0; fe.mmode = false; fe.smode = false; fe.hmode = false; } else if (b == 2 || b == 3) ::magsys_rack_set_pose1528(b - 2);
            else if (b == 4 || b == 5 || b == 8) { if (fpSave > 0 || fszSave > 0) { fpSave = fszSave = 0; fp_io(true); } if (b == 4) ::magsys_rack_save1532(); else if (b == 5) ::magsys_rack_front1531(1); else ::magsys_rack_end1528(false); } else if (b == 6 || b == 7) ::magsys_rack_load1532(b - 6); else if (b == 9) ::magsys_rack_delete1532(); else if (!fe.wmode) next();   /* MPVR_SLIDE_RACK_FLOW_DEV1532 */   /* MPVR_SLIDE_RACK_WINDOW2_DEV1529 */
            if (b >= 0 && b < 10) { host_haptic(30); LOG("MPVR_SLIDE_RACK_WINDOW2_DEV1529: button %d (mode %s, grasp %d, palm %d)", b, fe.wmode ? "HAND" : "FINGERS", ::magsys_rack_pose1528() + 1, (int)fe.hmode); } }
        else if (!fe.wmode && !fe.mmode) step(4 + fs); } if (t1 < 0.3f) a1 = true;
    if (a2 && t2 > 0.6f && (rk_hand1525() >= 0 || fgw1534() >= 0)) a2 = false; else if (a2 && t2 > 0.6f && cw_on1227()) { a2 = false; if (fe.hov >= 0 && fe.hov < 40 && fe.hov != 20 && fe.hov != 10) cw_press1227(fe.hov); else if (fe.hov < 0 && !fe.wmode && !fe.hmode && !fe.mmode) step(4 + ws); }   /* MPVR_FINGER_WINDOW_1227 */
    else if (a2 && t2 > 0.6f) { a2 = false; if (fe.hov >= 0 && fe.hov < 10) { float& zz = fsz[0][fe.hov / 2]; zz = cl(zz + ((fe.hov & 1) ? 5.f : -5.f), 50.f, 160.f); fszSave = 10; host_haptic(25); }
        else if (fe.hov < 0 && !fe.wmode && !fe.hmode && !fe.mmode) step(4 + ws); } if (t2 < 0.3f) a2 = true;
    { static double r3T = -1.0; static bool r3Done, wm0, mm0; const bool r3 = (in.buttons & 0x20u) != 0;   // DEV532: the right stick held 1 s: the thumb and its base straight
      if (r3 && r3T < 0.0) { r3T = now_s(); r3Done = false; wm0 = fe.wmode; mm0 = fe.mmode; } else if (!r3) r3T = -1.0;
      if (r3 && in.recenter) r3Done = true;   // DEV828: both sticks (the panel): no straightening
      if (r3 && !r3Done && r3T > 0.0 && now_s() - r3T > 1.0) { r3Done = true; fp_push(); const FPose d0 = fp_default(fe.wk, grip); P.opp = d0.opp; P.rot = d0.rot; P.swing = d0.swing; for (int j = 0; j < 4; j++) P.jc[0][j] = d0.jc[0][j];
          for (float& v : P.tb) v = 0.f; P.pc = P.tt = P.tt2 = P.tt3 = 0.f; P.set = 1.f; fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][1 - eh][grip] = P; fpSave = 10; if (fs == 1) { fe.wmode = wm0; fe.mmode = mm0; } host_haptic(80); LOG("MPVR_FINGER_EDITOR_DEV532: the thumb straightened (weapon %d grip %d)", fe.wk, grip); } }
    static double both828; if (in.recenter && (in.buttons & 0x20u)) both828 = now_s(); const bool alone828 = now_s() - both828 > 0.5;   // DEV828: both sticks together: no mode switch
    const bool fclk = (fs == 0 ? in.recenter : (in.buttons & 0x20u) != 0) && alone828; if (fclk && !fcp && fe.wk >= 14 && grip == 0) { fe.wmode = !fe.wmode; fe.mmode = false; host_haptic(40); LOG("MPVR_FINGER_EDITOR_DEV629: %s", fe.wmode ? "the item" : "the fingers"); } else if (fclk && !fcp) { if (fe.mmode) fe.mmode = fe.wmode = false; else if (fe.wmode) { fe.wmode = false; fe.mmode = true; } else fe.wmode = true; host_haptic(40); } fcp = fclk;   // DEV442: FINGERS > WEAPON > MUZZLE FLASH
    const bool clk = (ws == 0 ? in.recenter : (in.buttons & 0x20u) != 0) && alone828;
    const bool b = (in.buttons & (ws == 0 ? 0x4u : 0x1u)) != 0; if (b && !bp && (grip != 1 || fe.lock) && now_s() - ::g_stkSeatT1313 > 0.4) { fe.smode = !fe.smode; LOG("MPVR_FG_XA_SIZE_DEV1588: X / A: finger SIZE %s (grip %d, locked %d)", fe.smode ? "on" : "off", grip, (int)fe.lock);   /* DEV1316: not in the front-hand mode (X / A saves the grasp there) */ host_haptic(40); } bp = b;   // DEV426: X / A: SIZE   /* DEV1313: not the seat's X / A */
    { static bool xp; const bool xb = grip == 1 && (in.buttons & 0x5u) != 0;   /* MPVR_FRONT_SAVE_DEV1316: X or A, either hand, every weapon */
      if (xb && !xp) LOG("MPVR_FRONT_SAVE_TRACE_DEV1316: X / A in the front-hand mode: buttons %x, front hand %d, locked %d, weapon key %d (own %d), the hand's place %.2f s old", in.buttons, eh, (int)fe.lock, fe.wk, own1210(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)), now_s() - s_rawT1313[eh]);   /* MPVR_STRIKER_FRONT_DEV1313: the front hand's X / A: its grasp where it really holds the weapon */
      if (xb && !xp && fe.lock && now_s() - s_rawT1313[eh] < 0.3 && s_xaSave1588) {   /* MPVR_FG_XA_SIZE_DEV1588: X / A = SIZE while the hand holds */ const float (*G)[3] = gun_frame(fe.gun); const float (*S)[3] = s_raw1313[eh];
          for (int i = 0; i < 3; i++) { fe.L[0][i] = (S[0][0] - G[0][0]) * G[1 + i][0] + (S[0][1] - G[0][1]) * G[1 + i][1] + (S[0][2] - G[0][2]) * G[1 + i][2]; for (int a = 1; a < 4; a++) fe.L[a][i] = dot(S[a], G[1 + i]); }
          fg_put(fe.wk, fe.gun, fe.L); fgSave = 0; fg_io(true); ::armory_two_reseat1317(fe.gun); host_haptic(90); LOG("MPVR_STRIKER_FRONT_DEV1313 / MPVR_FRONT_SAVE_DEV1316: hand %d: the front grasp on weapon %d saved where the hand holds it (%.1f %.1f %.1f cm)", eh, fe.wk, fe.L[0][0] * 100.f, fe.L[0][1] * 100.f, fe.L[0][2] * 100.f); }
      xp = xb; }
    { static bool yp; const bool yb = ws == 0 && (in.buttons & 0x8u) != 0; if (yb && !yp) { fe.hmode = !fe.hmode; host_haptic(40); } yp = yb; }   // DEV426: Y: HAND MODE
    float ch = 0.f;
    g_fedMuzH = fe.mmode ? gs : -1;
    if (fe.mmode) {   // DEV442 MUZZLE FLASH: the frozen flash shown; the other stick: sideways / up, the edited hand's stick up / down: along the barrel, the other stick's click: back to the muzzle
        const int r = g_repHeld[gs] >= 0 && g_repHeld[gs] < 10 && now_s() - g_repHeldT[gs] < 0.3 ? g_repHeld[gs] : -1;
        if (r >= 0) { float* mo = ::armory_muz_of(r, gs);
            if (wx != 0.f || wy != 0.f || fy != 0.f) { mo[0] += wx * 4.f * dt; mo[1] -= wy * 4.f * dt; mo[2] -= fy * 4.f * dt; feWSave = 10; }
            if (clk && !cp) { mo[0] = mo[1] = mo[2] = 0.f; feWSave = 30; host_haptic(40); } }
    } else
    if (fe.smode && !fe.wmode) { if (wx != 0.f) { auto& WZ = fe.grip == 2 ? wszS : wsz; float& z = WZ[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][eh][fe.fin];   /* DEV1249: the added weapon its own sizes (not the base weapon's) */ z = cl(z + wx * 0.25f * dt, 0.5f, 1.6f); WZ[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][1 - eh][fe.fin] = z;   /* DEV531: SPIN its own */ fszSave = 10;   /* DEV428: both hands */ } }   // DEV426: SIZE: the other stick left / right
    else if (fe.wmode && grip == 2) {   // DEV481 SPIN PIVOT: where the weapon turns on the finger
        const int r = g_repHeld[gs] >= 0 && g_repHeld[gs] < 10 && now_s() - g_repHeldT[gs] < 0.3 ? g_repHeld[gs] : -1;
        if (r >= 0 && (wy != 0.f || fy != 0.f)) { float* pv = r == 3 && ::armory_dbl_hand(gs) ? ::armory_dbl_spin() : r == 8 && ::armory_mn_hand(gs) ? ::armory_mn_spin() : r == 2 && ::armory_gb_hand(gs) ? ::armory_gb_spin() : r == 1 && ::armory_gd_hand(gs) ? ::armory_gd_spin() : r == 4 && ::armory_gj_hand(gs) ? ::armory_gj_spin() : r == 6 && ::armory_gy_hand(gs) ? ::armory_gy_spin() : r == 3 && ::armory_gz_hand(gs) ? ::armory_gz_spin() : r == 9 && ::armory_msb_hand(gs) ? ::armory_msb_spin() : r == 9 && ::armory_gq_hand(gs) ? ::armory_gq_spin() : r == 8 && ::armory_gs_hand(gs) ? ::armory_gs_spin() : r == 7 && ::armory_gc_hand(gs) ? ::armory_gc_spin() : r == 5 && ::armory_gi_hand(gs) ? ::armory_gi_spin() : r == 1 && ::armory_wd_hand(gs) ? ::armory_wd_spin() : r == 1 && ::armory_rev_hand(gs) ? ::armory_rev_spin() : g_spinPiv[r];   /* DEV1249: the revolver its own */ pv[0] = fmaxf(-0.2f, fminf(0.1f, pv[0] - wy * 0.03f * dt)); pv[1] = fmaxf(-0.2f, fminf(0.1f, pv[1] + fy * 0.03f * dt)); feWSave = 10; }
        if (r >= 0 && clk && !cp) { { float* pq = r == 3 && ::armory_dbl_hand(gs) ? ::armory_dbl_spin() : r == 8 && ::armory_mn_hand(gs) ? ::armory_mn_spin() : r == 2 && ::armory_gb_hand(gs) ? ::armory_gb_spin() : r == 1 && ::armory_gd_hand(gs) ? ::armory_gd_spin() : r == 4 && ::armory_gj_hand(gs) ? ::armory_gj_spin() : r == 6 && ::armory_gy_hand(gs) ? ::armory_gy_spin() : r == 3 && ::armory_gz_hand(gs) ? ::armory_gz_spin() : r == 9 && ::armory_msb_hand(gs) ? ::armory_msb_spin() : r == 9 && ::armory_gq_hand(gs) ? ::armory_gq_spin() : r == 8 && ::armory_gs_hand(gs) ? ::armory_gs_spin() : r == 7 && ::armory_gc_hand(gs) ? ::armory_gc_spin() : r == 5 && ::armory_gi_hand(gs) ? ::armory_gi_spin() : r == 1 && ::armory_wd_hand(gs) ? ::armory_wd_spin() : r == 1 && ::armory_rev_hand(gs) ? ::armory_rev_spin() : g_spinPiv[r]; pq[0] = -0.045f; pq[1] = -0.055f; } feWSave = 10; host_haptic(40); }
    } else if (fe.wmode && grip == 1) {   // DEV461 FOREGRIP HAND: the support hand's place on the weapon
        if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) {
            if (fgw1534() >= 0 ? s_fgTurn1534 : t1 > 0.6f) { fg_turn(fe.L, 0, -wy * 0.8f * dt); fg_turn(fe.L, 2, -wx * 0.8f * dt); }   /* MPVR_FOREGRIP_ALONG_DEV1534: TURN HAND in the window */
            else { fe.L[0][0] += wx * 0.04f * dt; fe.L[0][1] -= wy * 0.04f * dt; fe.L[0][2] += fy * 0.04f * dt; fg_turn(fe.L, 1, -fx * 0.8f * dt); }
            if (fgw1534() < 0) fg_put(fe.wk, fe.gun, fe.L); s_fgEd1587 = true; }   /* MPVR_FOREGRIP_ALONG_DEV1534: in the window only SAVE saves */
        { static double fgHold; if (!clk) fgHold = 0.0; else if (fgHold == 0.0) fgHold = now_s(); else if (fgHold > 0.0 && now_s() - fgHold > 2.0 && fe.wk >= 0 && fe.wk < 43) { fgHold = -1.0;   // DEV463: held 2 s, not one click
            fgSet[own1210(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))] = false; fg_io(true); fe.lock = false; host_haptic(80); LOG("MPVR_FOREGRIP_DEV461: weapon %d forgotten (held 2 s)", fe.wk); } }
    } else if (false) {   /* DEV554: the objects move instead (below) */   // DEV553: the Discman / a book / a prop: the hand's place on it (cm / deg, both hands mirrored, saved by itself)
        const int m = hcm1034(); float* c = hcTab[m][fe.wk][1 + eh];
        if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) { if (t1 > 0.6f) { c[3] -= wy * 30.f * dt; c[5] -= wx * 30.f * dt; } else { c[0] += wx * 4.f * dt; c[1] -= wy * 4.f * dt; c[2] += fy * 4.f * dt; c[4] -= fx * 30.f * dt; }
            memcpy(hcTab[m][fe.wk][2 - eh], c, 24); hcSave = 10; }
    } else if (fe.wmode && rk_hand1525() >= 0) {   /* MPVR_SLIDE_RACK_MOVE_DEV1526: the hand's place on the slide, like the FOREGRIP hand */
        if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) ::magsys_rack_nudge1526(eh, host_grip_value(eh) > 0.6f, wx, wy, fx, fy, dt);
    } else if (fe.wmode && grip == 0 && fe.wk == 107) {   /* MPVR_SWORD_GRIP_1210: NIGHTWALKER in the hand, each hand its own */
        static bool dirty; if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) { ::sword1210_nudge(eh, t1 > 0.6f, wx, wy, fx, fy, dt); dirty = true; } else if (dirty) { dirty = false; ::sword1210_save(); host_haptic(20); }
    } else if (fe.wmode && grip == 0 && fe.wk == 108) {   /* MPVR_SWORD_TWO_FIX_1214: the second hand on the grip, each hand its own */
        static bool dirty2; if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) { ::sword1210_nudge2(eh, t1 > 0.6f, wx, wy, fx, fy, dt); dirty2 = true; } else if (dirty2) { dirty2 = false; ::sword1210_save2(); host_haptic(20); }
    } else if (fe.wmode && grip == 0 && fe.wk == 109) {   /* MPVR_REMOTE_1338 */
        static bool dirty9; if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) { ::tv_nudge1338(eh, t1 > 0.6f, wx, wy, fx, fy, dt); dirty9 = true; } else if (dirty9) { dirty9 = false; ::tv_save1338(); host_haptic(20); }
    } else if (fe.wmode && grip == 0 && fe.wk == 106) {   /* MPVR_LOG_GRIP_1196: the log in the hand, each hand its own */
        static bool dirty; if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) { ::log_nudge1196(eh, t1 > 0.6f, wx, wy, fx, fy, dt); dirty = true; } else if (dirty) { dirty = false; ::log_save1196(); host_haptic(20); }
    } else if (fe.wmode && grip == 0 && fe.wk == 105) {   /* MPVR_WARDROBE_GRIP_DEV1596: the hand's place on the wardrobe's handle, each hand its own (the other mirrored until it has one) */
        if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) { if (!::g_wdSet1596[eh]) { if (::g_wdSet1596[1 - eh]) memcpy(::g_wdHand1596[eh], ::g_wdHand1596[1 - eh], 24); ::g_wdSet1596[eh] = true; } float* c = ::g_wdHand1596[eh]; const float sg = eh == 1 ? -1.f : 1.f; s_wdDirty1596 = true;
            if (t1 > 0.6f) { c[3] -= wy * 30.f * dt; c[5] -= sg * wx * 30.f * dt; } else { c[0] += sg * wx * 4.f * dt; c[1] -= wy * 4.f * dt; c[2] += fy * 4.f * dt; c[4] -= sg * fx * 30.f * dt; } }
        else if (s_wdDirty1596) { s_wdDirty1596 = false; ::wd_hand_save1596(); host_haptic(20); }
    } else if (fe.wmode && grip == 0 && fe.wk == 33) {   // DEV807: the hand's place on the cabinet knob
        float* c = ::g_knobHand; const float sg = eh == 1 ? -1.f : 1.f; static bool kbDirty;
        if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) { if (t1 > 0.6f) { c[3] -= wy * 30.f * dt; c[5] -= sg * wx * 30.f * dt; } else { c[0] += sg * wx * 4.f * dt; c[1] -= wy * 4.f * dt; c[2] += fy * 4.f * dt; c[4] -= sg * fx * 30.f * dt; } kbDirty = true; }
        else if (kbDirty) { kbDirty = false; ::options_save_now(); host_haptic(20); }
    } else if (fe.wmode && grip == 0 && fe.wk >= 14 && fe.wk - 14 + 20 < 110) {   /* MPVR_ITEMGRIP_GUARD_DEV1278: only rows that exist (keys 71+ wrote past g_itemGrip[77]) */   // DEV501 ITEM GRIP: the hand's place on the held item (this item type, both hands mirrored)
        float* c = g_itemGrip[fe.wk - 14 + 20]; const bool sh1135 = fe.wk - 14 + 20 == 40 || fe.wk == 70 || fe.wk == 74;   /* MPVR_DBL_DEV1299: its shells as the shell (own grip 80) */   /* DEV1256: the ball as the shell (its own grip 76) */ const float t2i = sh1135 ? 0.f : t2, t1i = sh1135 ? t2 : t1;   /* DEV1135: the shell is held by ITS trigger (t1): the other trigger turns, its stick moves */ const float sg = eh == 1 ? -1.f : 1.f; static bool igDirty; static bool igScale; static bool igAxis;   // DEV628   // DEV504: the ITEM moves in the palm (the left hand's numbers; the right mirrored)
        if (t2i > 0.6f && fe.wk != 14) { const int st = fe.wk - 14 + 20 == 35 ? 30 : fe.wk - 14 + 20; if (wy != 0.f) { ::armory_am_scale(st, -wy * 40.f * dt); igScale = true; } }   /* DEV628: this hand's trigger + its stick: the item's size */
        else if (igScale) { igScale = false; ::armory_am_scale_save(); host_haptic(20); LOG("MPVR_FINGER_EDITOR_DEV629: size %.0f saved", ::armory_am_size(fe.wk - 14 + 20 == 35 ? 30 : fe.wk - 14 + 20)); }
        if (t1 > 0.6f && fx != 0.f && (fe.wk == 24 || fe.wk == 29)) { g_painSpin += fx * 90.f * dt; if (g_painSpin > 180.f) g_painSpin -= 360.f; if (g_painSpin < -180.f) g_painSpin += 360.f; igAxis = true; }   /* DEV630: this trigger + this stick: the bottle about its own axis */
        else if (igAxis) { igAxis = false; ::options_save_now(); host_haptic(20); LOG("MPVR_FINGER_EDITOR_DEV630: axis %.0f saved", g_painSpin); }
        if (t2i > 0.6f) {} else if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) { if (t1i > 0.6f) { c[3] -= wy * 30.f * dt; c[5] -= sg * wx * 30.f * dt; } else { c[0] += sg * wx * 4.f * dt; c[1] -= wy * 4.f * dt; c[2] += fy * 4.f * dt; c[4] -= sg * fx * 30.f * dt; } igDirty = true; }
        else if (igDirty) { igDirty = false; itemgrip_io(true); }
        { static double igHold; if (!clk) igHold = 0.0; else if (igHold == 0.0) igHold = now_s(); else if (igHold > 0.0 && now_s() - igHold > 2.0) { igHold = -1.0; for (int k = 0; k < 6; k++) c[k] = 0.f; itemgrip_io(true); host_haptic(80); LOG("MPVR_FINGER_EDITOR_DEV638: item %d place reset (held 2 s)", fe.wk); } }   /* DEV638: held, not one click */   // the other stick's click: back to none
    } else if (fe.wmode) {
        const int r = g_repHeld[gs] >= 0 && g_repHeld[gs] < 10 && now_s() - g_repHeldT[gs] < 0.3 ? g_repHeld[gs] : -1;
        if (r >= 0) { float* c = r == 9 && ::armory_anton_held(gs) ? ::armory_anton_cal() : r == 4 && ::armory_stk_hand(gs) ? ::armory_stk_cal() : r == 3 && ::armory_dbl_hand(gs) ? ::armory_dbl_cal() : r == 8 && ::armory_mn_hand(gs) ? ::armory_mn_cal() : r == 2 && ::armory_gb_hand(gs) ? ::armory_gb_cal() : r == 1 && ::armory_gd_hand(gs) ? ::armory_gd_cal() : r == 4 && ::armory_gj_hand(gs) ? ::armory_gj_cal() : r == 6 && ::armory_gy_hand(gs) ? ::armory_gy_cal() : r == 3 && ::armory_gz_hand(gs) ? ::armory_gz_cal() : r == 9 && ::armory_msb_hand(gs) ? ::armory_msb_cal() : r == 9 && ::armory_gq_hand(gs) ? ::armory_gq_cal() : r == 8 && ::armory_gs_hand(gs) ? ::armory_gs_cal() : r == 7 && ::armory_gc_hand(gs) ? ::armory_gc_cal() : r == 5 && ::armory_gi_hand(gs) ? ::armory_gi_cal() : r == 1 && ::armory_wd_hand(gs) ? ::armory_wd_cal() : r == 1 && ::armory_rev_hand(gs) ? ::armory_rev_cal() : r == 1 && ::armory_flint_hand(gs) ? ::armory_flint_cal() : r == 7 && ::armory_akm_hand(gs) ? ::armory_akm_cal() : g_repCal[r];   /* DEV1170: Anton's own */
            if (wx != 0.f || wy != 0.f || fx != 0.f || fy != 0.f) { c[0] += wx * 4.f * dt; c[1] -= wy * 4.f * dt; c[2] += fy * 4.f * dt; c[4] -= fx * 30.f * dt; feWSave = 10; }
            if (clk && !cp) { c[3] = c[4] = c[5] = 0.f; feWSave = 30; host_haptic(40); } }
    } else if (!fe.hmode) {
        ch = fabsf(fx) + fabsf(fy) + fabsf(wx) + fabsf(wy); if (ch > 0 && !fe.stroke) fp_push(); const int f = fe.fin;
        if (f == 0) thumb_edit1282(P, fe.seg, wx, wy, dt);   /* MPVR_FINGER_TRACE_DEV1282: the thumb: the other stick, two named values */
        else if (f >= 1 && fe.seg == 6) { P.mc[f][0] = cl(P.mc[f][0] - wy * 0.6f * dt, -1.5f, 1.5f); P.mc[f][1] = cl(P.mc[f][1] + wx * 0.6f * dt, -1.5f, 1.5f); P.mc[f][2] = cl(P.mc[f][2] + fx * 0.6f * dt, -1.5f, 1.5f); P.mf[f] = cl(P.mf[f] + fy * 2.f * dt, -4.f, 4.f); }   /* DEV800: straight along the palm (cm) */   // DEV637: this finger's root in the palm
        else if (f == 0 && fe.seg == 4) { P.tb[0] = cl(P.tb[0] - wy * 0.6f * dt, -1.5f, 1.5f); P.tb[1] = cl(P.tb[1] + wx * 0.6f * dt, -1.5f, 1.5f); P.tb[2] = cl(P.tb[2] + fx * 0.6f * dt, -1.5f, 1.5f); P.jf[0][0] = cl(P.jf[0][0] + fy * 2.f * dt, -4.f, 4.f); }   // DEV525: the thumb's base
        else if (f == 0 && fe.seg >= 7) P.jf[0][fe.seg - 6] = cl(P.jf[0][fe.seg - 6] + fy * 2.f * dt, -4.f, 4.f);   // DEV804
        else if (f == 0 && fe.seg == 5) P.pc = cl(P.pc - wy * 0.6f * dt, -1.2f, 1.2f);   // DEV529: the palm's thumb side
        else if (f > 0 && fe.seg >= 3) { P.fr[f][fe.seg - 3] = cl(P.fr[f][fe.seg - 3] - wy * 0.8f * dt, -3.f, 3.f); P.jf[f][fe.seg - 3] = cl(P.jf[f][fe.seg - 3] + fy * 2.f * dt, -4.f, 4.f); }   /* DEV804 */   // DEV538: this finger joint's own turn
        else if (f == 0 && fe.seg == 6) { P.tt = cl(P.tt - wy * 0.8f * dt, -3.f, 3.f); P.tt2 = cl(P.tt2 + wx * 0.6f * dt, -1.5f, 1.5f); P.tt3 = cl(P.tt3 + fx * 0.6f * dt, -1.5f, 1.5f); }   // DEV530 / DEV531: the thumb itself, 3 axes
        else {
        if (f == 0) P.opp = cl(P.opp - wy * 0.7f * dt, -4.5f, 6.f); else P.spread[f] = cl(P.spread[f] - wy * 0.8f * dt, -3.f, 3.f);   /* DEV435: 3x wider */
        P.jc[f][fe.seg] = cl(P.jc[f][fe.seg] + wx * 0.8f * dt, -3.f, 4.f);
        if (f == 0) { P.swing = cl(P.swing - fy * 0.7f * dt, -4.5f, 4.5f); if (fe.seg >= 1 && fe.seg <= 3) P.thr[fe.seg] = cl(P.thr[fe.seg] + fx * 0.8f * dt, -3.f, 3.f); else P.rot = cl(P.rot + fx * 0.7f * dt, -3.f, 3.f); }   /* DEV535 */
        else { P.curl[f] = cl(P.curl[f] + fx * 0.6f * dt, -1.f, 2.f); P.jc[f][3] = cl(P.jc[f][3] - fy * 0.6f * dt, -3.f, 3.f); }   /* DEV427: this finger's own roll in (the palm cup per finger; not the others) */
        }
    }
    cp = clk;
    if (fe.hmode && grip == 0 && lastOk[0] && lastOk[1]) {   // DEV418 HAND MODE: the other grip takes the weapon (move / turn), its trigger + moving bends / moves the chosen joint
        static bool have; static float pp[3], pm[3][3];
        const float (*G)[3] = lastF[gs]; const float (*F)[3] = lastF[ws]; float pl[3], ml[3][3];
        for (int i = 0; i < 3; i++) { pl[i] = (F[0][0] - G[0][0]) * G[1 + i][0] + (F[0][1] - G[0][1]) * G[1 + i][1] + (F[0][2] - G[0][2]) * G[1 + i][2]; for (int k = 0; k < 3; k++) ml[i][k] = dot(F[1 + k], G[1 + i]); }
        const bool gr = host_grip_value(ws) > 0.6f, tg = t2 > 0.6f;
        if ((gr || tg) && have) {
            float dp[3]; for (int i = 0; i < 3; i++) dp[i] = pl[i] - pp[i];
            if (gr) { const int r = g_repHeld[gs] >= 0 && g_repHeld[gs] < 10 && now_s() - g_repHeldT[gs] < 0.3 ? g_repHeld[gs] : -1;
                if (r >= 0) { float Rd[3][3]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { Rd[i][j] = 0; for (int k = 0; k < 3; k++) Rd[i][j] += ml[i][k] * pm[j][k]; }
                    float* c = r == 9 && ::armory_anton_held(gs) ? ::armory_anton_cal() : r == 4 && ::armory_stk_hand(gs) ? ::armory_stk_cal() : r == 3 && ::armory_dbl_hand(gs) ? ::armory_dbl_cal() : r == 8 && ::armory_mn_hand(gs) ? ::armory_mn_cal() : r == 2 && ::armory_gb_hand(gs) ? ::armory_gb_cal() : r == 1 && ::armory_gd_hand(gs) ? ::armory_gd_cal() : r == 4 && ::armory_gj_hand(gs) ? ::armory_gj_cal() : r == 6 && ::armory_gy_hand(gs) ? ::armory_gy_cal() : r == 3 && ::armory_gz_hand(gs) ? ::armory_gz_cal() : r == 9 && ::armory_msb_hand(gs) ? ::armory_msb_cal() : r == 9 && ::armory_gq_hand(gs) ? ::armory_gq_cal() : r == 8 && ::armory_gs_hand(gs) ? ::armory_gs_cal() : r == 7 && ::armory_gc_hand(gs) ? ::armory_gc_cal() : r == 5 && ::armory_gi_hand(gs) ? ::armory_gi_cal() : r == 1 && ::armory_wd_hand(gs) ? ::armory_wd_cal() : r == 1 && ::armory_rev_hand(gs) ? ::armory_rev_cal() : r == 1 && ::armory_flint_hand(gs) ? ::armory_flint_cal() : r == 7 && ::armory_akm_hand(gs) ? ::armory_akm_cal() : g_repCal[r];   /* DEV1170: Anton's own */ c[0] += dp[0] * 100.f; c[1] += dp[1] * 100.f; c[2] += dp[2] * 100.f;
                    c[3] += 28.6479f * (Rd[2][1] - Rd[1][2]); c[4] += 28.6479f * (Rd[0][2] - Rd[2][0]); c[5] += 28.6479f * (Rd[1][0] - Rd[0][1]); feWSave = 10; } }
            else { if (!fe.stroke) fp_push(); if (fe.seg < (fe.fin == 0 ? 4 : 3)) P.jc[fe.fin][fe.seg] = cl(P.jc[fe.fin][fe.seg] - dp[1] * 8.f, -3.f, 4.f);
                if (fe.fin > 0) P.spread[fe.fin] = cl(P.spread[fe.fin] + dp[0] * 8.f, -3.f, 3.f); else { P.opp = cl(P.opp + dp[0] * 8.f, -4.5f, 6.f); P.swing = cl(P.swing - dp[2] * 8.f, -4.5f, 4.5f); } ch += 1.f; }
        }
        memcpy(pp, pl, 12); memcpy(pm, ml, 36); have = gr || tg;
    }
    fe.stroke = ch > 0; if (ch > 0) { P.set = 1.f; fpSave = 10; fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][1 - eh][grip] = P; }   // DEV428: the other hand gets it too (one setting for both)
    {   // the panel's place: low left in front of the head, followed gently
        const Quat q = {feQ[0], feQ[1], feQ[2], feQ[3]}; const float ex[3] = {1, 0, 0}, ey[3] = {0, 1, 0}, ez[3] = {0, 0, -1}; float r[3], u[3], f[3]; qrot(q, ex, r); qrot(q, ey, u); qrot(q, ez, f);
        for (int k = 0; k < 3; k++) { const float tg = feHead[k] + f[k] * 0.55f - r[k] * 0.16f - u[k] * 0.10f;   /* MPVR_FINGER_WINDOW_1227: nearer the middle */ if (s_cwPin1228 && dt > 0) continue;   /* MPVR_FINGER_WINDOW_1228: PIN */ if (dt > 0 && (rk_hand1525() >= 0 || fgw1534() >= 0)) continue;   /* MPVR_SLIDE_RACK_AIM_DEV1530: the SLIDE RACK window stays where it opened */ fe.anc[k] += (tg - fe.anc[k]) * (dt > 0 ? 0.2f : 1.f); fe.ax[0][k] = r[k]; fe.ax[1][k] = u[k]; }
    }
}
static const char* const kFeW[43] = {"OTHER / AMMO", "BERETTA", "BERETTA (2ND)", "DESERT EAGLE", "SAWED-OFF", "PUMP SHOTGUN", "JACKHAMMER / M1014", "INGRAM", "INGRAM (2ND)", "COLT COMMANDO", "SNIPER RIFLE", "M79", "BASEBALL BAT", "LEAD PIPE", "AMMO BERETTA", "AMMO INGRAM", "AMMO DESERT EAGLE", "AMMO PUMP SHOTGUN", "AMMO SAWED-OFF", "AMMO COLT", "AMMO JACKHAMMER", "AMMO SNIPER", "AMMO M79", "ITEM", "PAINKILLERS", "GRENADE", "MOLOTOV", "DISCMAN", "BOOK", "PAINKILLERS", "WHISKEY", "GLASS", "PHOTO", "CABINET KNOB", "SHELL (12 GAUGE)", "BERETTA SLIDE", "DEAGLE SLIDE", "JACKHAMMER HANDLE", "UZI HANDLE", "SNIPER BOLT", "M79 GRENADE", "COLT HANDLE", "ANTON SHOTGUN"};   /* DEV553 */
static const char* fe_name1218(int w) { static const char* const kA[23] = {"COMP AK-74", "COMP RACE", "BRAKE 3", "BRAKE 4", "FLASH HIDER", "FLASH HIDER A2", "SILENCER 1", "SILENCER 2", "SILENCER 3", "SILENCER 4", "SILENCER MINI", "SILENCER SHOTGUN", "SCOPE RED DOT", "SCOPE RIFLE", "SIGHT RMR", "SIGHT REFLEX", "SIGHT HOLO", "RAIL", "M4 FLASH HIDER", "AKM MUZZLE NUT", "LASER", "FLASHLIGHT", "RED DOT (REVOLVER)"}; if (w >= 45 && w < 68) return kA[w - 45]; if (w == 68) return "REVOLVER .357"; if (w == 69) return ".357 ROUND"; if (w == 70) return "FLINTLOCK BALL"; if (w == 71) return "MARIACHI CASE"; if (w == 72) return "MARIACHI LID"; if (w == 73) return "DOUBLE BARREL"; if (w == 74) return "DOUBLE BARREL SHELL"; if (w == 75) return "DRUM SHOTGUN";   /* MPVR_STRIKER_DEV1311 */ if (w == 76) return "WILDEY"; if (w == 77) return "WILDEY MAGAZINE"; if (w == 78) return "WILDEY SLIDE"; if (w == 82) return "GAME BERETTA"; if (w == 83) return "GAME BERETTA MAGAZINE"; if (w == 84) return "GAME BERETTA SLIDE"; if (w == 85) return "GAME DEAGLE"; if (w == 86) return "GAME DEAGLE SLIDE"; if (w == 97) return "GAME JACKHAMMER FOREND"; if (w == 96) return "GAME JACKHAMMER"; if (w == 95) return "GAME M79"; if (w == 94) return "GAME SAWED-OFF"; if (w == 107) return "NIGHTWALKER"; if (w == 108) return "NIGHTWALKER 2ND HAND"; if (w == 109) return "TV REMOTE"; if (w == 106) return "FIREWOOD LOG"; if (w == 105) return "WARDROBE HANDLE"; if (w == 104) return "MOSSBERG 590A1"; if (w == 93) return "GAME PUMP SHOTGUN"; if (w == 91) return "GAME SNIPER"; if (w == 92) return "GAME SNIPER BOLT"; if (w == 89) return "GAME COLT"; if (w == 90) return "GAME COLT HANDLE"; if (w == 87) return "GAME INGRAM"; if (w == 88) return "GAME INGRAM KNOB";   /* MPVR_GAME_DEAGLE_DEV1372 */   /* MPVR_GAME_BERETTA_DEV1371 */   /* MPVR_WILDEY_DEV1324 */ if (w == 102) return "MOSIN CHARGER"; if (w == 103) return "AKM MAGAZINE"; if (w == 98) return "GAME DEAGLE MAGAZINE"; if (w == 99) return "GAME INGRAM MAGAZINE"; if (w == 100) return "GAME COLT MAGAZINE"; if (w == 101) return "GAME SNIPER MAGAZINE";   /* MPVR_GAME_MAG_OWN_DEV1406 */ if (w == 79) return "MOSIN NAGANT"; if (w == 80) return "MOSIN BOLT"; if (w == 81) return "PU SCOPE";   /* MPVR_MOSIN_DEV1346 */   /* MPVR_DBL_DEV1299 */   /* DEV1276 */   /* DEV1267 */   /* DEV1256 */   /* DEV1247 */   /* DEV1246 */   /* DEV1244: + the laser */ if (w == 43) return "FLINTLOCK PISTOL"; if (w == 44) return "AKM"; return w >= 0 && w < 43 ? kFeW[w] : "?"; }   /* DEV1218: the attachments' keys 45..64 */
static GLuint hProg, hVao, hVbo, hTex; static GLint hVP, hT; static uint32_t hPx[320 * 288]; static char hLast[600];
static void h_text(float x, int y, float sc, int r, int g, int b, const char* str) {
    const auto& at = menu_font::atlas();
    for (const char* q = str; *q;) {
        const int gl = menu_font::glyph(menu_font::next(q)), gx = (gl % 16) * 32, gy = (gl / 16) * 36, w = int(ceilf(32 * sc)), h = int(ceilf(36 * sc));
        for (int dy = 0; dy < h; dy++) for (int dx = 0; dx < w; dx++) {
            float sum = 0.f; int cnt = 0;
            for (int sy = int(dy / sc); sy < int(ceilf((dy + 1) / sc)) && sy < 36; sy++) for (int sx = int(dx / sc); sx < int(ceilf((dx + 1) / sc)) && sx < 32; sx++) { sum += at[(gy + sy) * kMenuAtlasW + gx + sx]; cnt++; }
            const int X = int(x) + dx, Y = y + dy; if (!cnt || X < 0 || Y < 0 || X >= 320 || Y >= 288) continue; const float a = sum / cnt / 255.f; uint32_t& d = hPx[Y * 320 + X];
            const int R0 = d & 255, G0 = (d >> 8) & 255, B0 = (d >> 16) & 255; d = uint32_t(R0 + (r - R0) * a) | uint32_t(G0 + (g - G0) * a) << 8 | uint32_t(B0 + (b - B0) * a) << 16 | 0xff000000u;
        }
        x += kMenuAdvances[gl] * sc;
    }
}
static bool s_dmEye0;
// DEV649: the Discman's retro display: one box, one draw call, its picture redrawn only when what it shows changes. Above the Discman in the hand, facing the head.
static GLuint dProg, dVao, dVbo, dTex; static GLint dVP, dmTexU; static uint32_t dPx[320 * 200]; static char dLast[300]; static float dOpen; static double dLastT;
static void d_rect(int x, int y, int w, int h, uint32_t c) { for (int Y = y; Y < y + h; Y++) if (Y >= 0 && Y < 200) for (int X = x; X < x + w; X++) if (X >= 0 && X < 320) dPx[Y * 320 + X] = c; }
static void d_text(float x, int y, float sc, int r, int g, int b, const char* str) {
    const auto& at = menu_font::atlas();
    for (const char* q = str; *q;) {
        const int gl = menu_font::glyph(menu_font::next(q)), gx = (gl % 16) * 32, gy = (gl / 16) * 36, w = int(ceilf(32 * sc)), h = int(ceilf(36 * sc));
        for (int dy = 0; dy < h; dy++) for (int dx = 0; dx < w; dx++) { float sum = 0.f; int cnt = 0;
            for (int sy = int(dy / sc); sy < int(ceilf((dy + 1) / sc)) && sy < 36; sy++) for (int sx = int(dx / sc); sx < int(ceilf((dx + 1) / sc)) && sx < 32; sx++) { sum += at[(gy + sy) * kMenuAtlasW + gx + sx]; cnt++; }
            const int X = int(x) + dx, Y = y + dy; if (!cnt || X < 0 || Y < 0 || X >= 320 || Y >= 200) continue; const float a = sum / cnt / 255.f; uint32_t& d = dPx[Y * 320 + X]; const int R0 = d & 255, G0 = (d >> 8) & 255, B0 = (d >> 16) & 255; d = uint32_t(R0 + (r - R0) * a) | uint32_t(G0 + (g - G0) * a) << 8 | uint32_t(B0 + (b - B0) * a) << 16 | 0xff000000u; }
        x += kMenuAdvances[gl] * sc; if (x > 306.f) break;
    }
}
static void d_digit(int x, int y, int v, uint32_t on, uint32_t off) {   // seven segments, 13 x 22
    static const uint8_t kS[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F}; const uint8_t s = kS[v % 10]; const int w = 13, h = 22, t = 3; auto seg = [&](int bit, int X, int Y, int W, int H) { d_rect(X, Y, W, H, (s >> bit) & 1 ? on : off); };
    seg(0, x + t, y, w - 2 * t, t); seg(1, x + w - t, y + t, t, h / 2 - t); seg(2, x + w - t, y + h / 2 + 1, t, h / 2 - t - 1); seg(3, x + t, y + h - t, w - 2 * t, t); seg(4, x, y + h / 2 + 1, t, h / 2 - t - 1); seg(5, x, y + t, t, h / 2 - t); seg(6, x + t, y + h / 2 - 1, w - 2 * t, t);
}
static void dm_disp_draw(const float* vp) {
    DmDisp di; const bool have = ::holster_dm_display(&di); const double now = fnow(); const float dt = dLastT > 0.0 ? fminf(0.1f, (float)(now - dLastT)) : 0.f; if (s_dmEye0) { dLastT = now; dOpen = fmaxf(0.f, fminf(1.f, dOpen + (have && di.on ? dt : -dt) / 0.16f)); } if (dOpen <= 0.f || !have) return;
    const uint32_t BG = 0xff3a1208u, FR = 0xff6e3c28u, LCD = 0xffffc078u, BAR = 0xffffaa5au, DIM = 0xff4a2410u; const int mm = (int)(di.secs / 60.f) % 100, ss = (int)di.secs % 60, first = std::max(0, std::min(di.sel - 2, std::max(0, di.count - 5)));
    char key[300]; int kn = snprintf(key, sizeof key, "%d|%d|%d|%d|%d|%d|%d", di.sel, di.cur, di.count, di.play ? 1 : 0, mm, ss, first); for (int i = first; i < first + 5 && i < di.count && kn < 280; i++) kn += snprintf(key + kn, sizeof key - kn, "|%.12s", ::g_musicChoiceNames[i] ? ::g_musicChoiceNames[i] : "");
    if (!dProg) { const char* vs = "#version 300 es\nlayout(location=0) in vec3 aP; layout(location=1) in vec2 aU; uniform mat4 uVP; out vec2 vU; void main(){ vU=aU; gl_Position=uVP*vec4(aP,1.0); }"; const char* fs = "#version 300 es\nprecision mediump float; in vec2 vU; uniform sampler2D uT; out vec4 o; void main(){ o=vec4(texture(uT,vU).rgb,1.0); }";
        auto sh = [](GLenum t, const char* x) { GLuint h = glCreateShader(t); glShaderSource(h, 1, &x, nullptr); glCompileShader(h); return h; }; GLuint a = sh(GL_VERTEX_SHADER, vs), b = sh(GL_FRAGMENT_SHADER, fs); dProg = glCreateProgram(); glAttachShader(dProg, a); glAttachShader(dProg, b); glLinkProgram(dProg); glDeleteShader(a); glDeleteShader(b); dVP = glGetUniformLocation(dProg, "uVP"); dmTexU = glGetUniformLocation(dProg, "uT");
        GLint pVao, pArr, pTx; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTx); glGenVertexArrays(1, &dVao); glGenBuffers(1, &dVbo); glGenTextures(1, &dTex); glBindVertexArray(dVao); glBindBuffer(GL_ARRAY_BUFFER, dVbo); glBufferData(GL_ARRAY_BUFFER, 30 * 20, nullptr, GL_DYNAMIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void*)12);
        glBindTexture(GL_TEXTURE_2D, dTex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 320, 200, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); glBindTexture(GL_TEXTURE_2D, pTx); dLast[0] = 1; }
    GLint pProg, pVao, pArr, pTx, pAct; glGetIntegerv(GL_CURRENT_PROGRAM, &pProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_ACTIVE_TEXTURE, &pAct); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTx); glBindTexture(GL_TEXTURE_2D, dTex);
    if (strcmp(key, dLast)) { snprintf(dLast, sizeof dLast, "%s", key); for (uint32_t& p : dPx) p = BG; d_rect(0, 0, 320, 5, FR); d_rect(0, 195, 320, 5, FR); d_rect(0, 0, 5, 200, FR); d_rect(315, 0, 5, 200, FR);
        d_text(12, 8, 0.5f, 0x78, 0xc0, 0xff, "DISCMAN");
        if (di.count <= 0) d_text(12, 60, 0.5f, 0x78, 0xc0, 0xff, "NO TRACKS"); else for (int i = first; i < first + 5 && i < di.count; i++) { const int y = 32 + (i - first) * 25; if (i == di.sel) d_rect(9, y - 1, 302, 24, BAR); char ln[48]; snprintf(ln, sizeof ln, "%c%02d %s", i == di.cur ? '>' : ' ', i + 1, ::g_musicChoiceNames[i] ? ::g_musicChoiceNames[i] : ""); for (char* c = ln; *c; c++) if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 32); if (i == di.sel) d_text(12, y, 0.5f, 0x08, 0x12, 0x3a, ln); else d_text(12, y, 0.5f, 0x78, 0xc0, 0xff, ln); }
        d_rect(9, 160, 302, 2, FR); d_text(12, 166, 0.5f, 0x78, 0xc0, 0xff, di.play ? "PLAY" : "PAUSE"); const int tx = 228; d_digit(tx, 167, mm / 10, LCD, DIM); d_digit(tx + 17, 167, mm, LCD, DIM); d_rect(tx + 33, 172, 3, 3, LCD); d_rect(tx + 33, 182, 3, 3, LCD); d_digit(tx + 40, 167, ss / 10, LCD, DIM); d_digit(tx + 57, 167, ss, LCD, DIM);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 200, GL_RGBA, GL_UNSIGNED_BYTE, dPx); }
    const float tl = ::g_dmDispTilt * 0.0174533f, ct = cosf(tl), st = sinf(tl); float R[3], U[3], V[3]; for (int k = 0; k < 3; k++) { R[k] = di.ax[k]; U[k] = di.az[k] * ct + di.ay[k] * st; V[k] = -di.ay[k] * ct + di.az[k] * st; }   // DEV650: fixed on it, on its back edge, opened as a lid towards the display edge's side
    const float e = dOpen * dOpen * (3.f - 2.f * dOpen), sz = fmaxf(0.1f, ::g_dmDispSize * 0.01f), hw = 0.075f * sz, hh = 0.047f * sz * e, dp = 0.003f;
    float C[3]; for (int k = 0; k < 3; k++) C[k] = di.c[k] + di.ay[k] * di.yEdge + di.az[k] * di.zTop * 0.4f + R[k] * ::g_dmDispOff[0] * 0.01f + U[k] * (::g_dmDispOff[1] * 0.01f + hh) + V[k] * ::g_dmDispOff[2] * 0.01f;
    float vb[30][5]; int n = 0; const float fr = 2.f / 320.f; auto put = [&](float x, float y, float z, float u, float v) { for (int k = 0; k < 3; k++) vb[n][k] = C[k] + R[k] * x + U[k] * y + V[k] * z; vb[n][3] = u; vb[n][4] = v; n++; }; auto quad = [&](const float* a, const float* b, const float* c, const float* d, bool front) { const float u0 = front ? 0.f : fr, u1 = front ? 1.f : fr, v0 = front ? 0.f : fr, v1 = front ? 1.f : fr; put(a[0], a[1], a[2], u0, v1); put(b[0], b[1], b[2], u1, v1); put(c[0], c[1], c[2], u1, v0); put(a[0], a[1], a[2], u0, v1); put(c[0], c[1], c[2], u1, v0); put(d[0], d[1], d[2], u0, v0); };
    const float P[8][3] = {{-hw, -hh, dp}, {hw, -hh, dp}, {hw, hh, dp}, {-hw, hh, dp}, {-hw, -hh, -dp}, {hw, -hh, -dp}, {hw, hh, -dp}, {-hw, hh, -dp}}; quad(P[0], P[1], P[2], P[3], true); quad(P[3], P[2], P[6], P[7], false); quad(P[4], P[5], P[1], P[0], false); quad(P[1], P[5], P[6], P[2], false); quad(P[4], P[0], P[3], P[7], false);
    glBindVertexArray(dVao); glBindBuffer(GL_ARRAY_BUFFER, dVbo); glBufferSubData(GL_ARRAY_BUFFER, 0, n * 20, vb); const GLboolean cull = glIsEnabled(GL_CULL_FACE), blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST); GLboolean dm; glGetBooleanv(GL_DEPTH_WRITEMASK, &dm); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE);
    glUseProgram(dProg); glUniformMatrix4fv(dVP, 1, GL_FALSE, vp); glUniform1i(dmTexU, 0); glDrawArrays(GL_TRIANGLES, 0, n);
    glDepthMask(dm); (cull ? glEnable : glDisable)(GL_CULL_FACE); (blend ? glEnable : glDisable)(GL_BLEND); (depth ? glEnable : glDisable)(GL_DEPTH_TEST); glUseProgram(pProg); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); glBindTexture(GL_TEXTURE_2D, pTx); glActiveTexture(pAct);
}
static void hud_draw(const float* vp) {
    static FPose s_cwDummy1227; const bool wait1227 = !fe.act || fe.wk < 0; if (wait1227 && !(g_fedOn > 0.5f && now_s() - s_cwWhyT1227 < 0.5)) return;   /* MPVR_FINGER_WINDOW_1227 */
    static const char* const fn[5] = {"THUMB", "INDEX", "MIDDLE", "RING", "PINKY"}; static const char* const mn[4] = {"CURL", "SPREAD", "THUMB", "PALM"};
    const FPose& P = wait1227 ? s_cwDummy1227 : fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][fe.eh][fe.grip]; char l[7][64]; for (auto& x : l) x[0] = 0; (void)mn;   // DEV422
    const int pc = [](float v) { return (int)lroundf(v * 100.f); }(0.f); (void)pc; auto P1 = [](float v) { return (int)lroundf(v * 100.f); };
    if (wait1227) { snprintf(l[0], 64, "FINGER CALIBRATION"); snprintf(l[1], 64, "%.40s", s_cwWhy1227); } else {   /* MPVR_FINGER_WINDOW_1227 */
    snprintf(l[0], 64, "FINGER CALIBRATION"); snprintf(l[1], 64, "%s  %s  %s", fe_name1218(fe.wk), fe.eh ? "RIGHT" : "LEFT", fe.grip == 2 ? "SPIN" : fe.grip ? "FOREGRIP" : "PRIMARY");
    if (fe.grip == 1 && !fe.lock) { snprintf(l[2], 64, "HOLD THE FOREGRIP"); snprintf(l[3], 64, "WITH BOTH HANDS TO LOCK"); }
    else if (fe.wmode) { snprintf(l[2], 64, "WEAPON: OTHER STICK MOVES IT"); snprintf(l[3], 64, "STICK ^v FORWARD/BACK  <> TURN"); }
    else if (fe.hmode) { snprintf(l[2], 64, "HAND MODE: OTHER GRIP = WEAPON"); snprintf(l[3], 64, "OTHER TRIGGER + MOVE: %s J%d", fn[fe.fin], fe.seg + 1); }
    else { snprintf(l[2], 64, "%s  JOINT %d / %d", fn[fe.fin], fe.seg + 1, fe.fin == 0 ? 10 : 3);
        if (fe.fin == 0 && fe.seg >= 7) snprintf(l[3], 64, "J%d  FWD %d", fe.seg - 5, P1(P.jf[0][fe.seg - 6] * 0.1f));   // DEV804
        else if (fe.fin == 0 && fe.seg == 6) snprintf(l[3], 64, "TWIST  A %d  B %d  C %d", P1(P.tt), P1(P.tt2), P1(P.tt3));   // DEV530 / DEV531
        else if (fe.fin == 0 && fe.seg == 5) snprintf(l[3], 64, "PALM  %d", P1(P.pc));   // DEV529
        else if (fe.fin == 0 && fe.seg == 4) snprintf(l[3], 64, "BASE  A %d  B %d  C %d  FWD %d", P1(P.tb[0]), P1(P.tb[1]), P1(P.tb[2]), P1(P.jf[0][0] * 0.1f));   // DEV525
        else if (fe.fin == 0) snprintf(l[3], 64, "J%d %d  UP %d  ROUND %d  TW %d", fe.seg + 1, P1(P.jc[0][fe.seg]), P1(P.opp), P1(P.swing), P1(fe.seg >= 1 && fe.seg <= 3 ? P.thr[fe.seg] : P.rot));
        else if (fe.fin >= 1 && fe.seg == 6) { snprintf(l[2], 64, "%s  ROOT IN THE PALM", fn[fe.fin]); snprintf(l[3], 64, "BEND %d  SIDE %d  ROLL %d  FWD %d", P1(P.mc[fe.fin][0]), P1(P.mc[fe.fin][1]), P1(P.mc[fe.fin][2]), P1(P.mf[fe.fin] * 0.1f)); }   // DEV637
        else if (fe.seg >= 3) snprintf(l[3], 64, "TW J%d  %d  FWD %d", fe.seg - 2, P1(P.fr[fe.fin][fe.seg - 3]), P1(P.jf[fe.fin][fe.seg - 3] * 0.1f));   // DEV538
        else snprintf(l[3], 64, "J%d %d  CURL %d  DIR %d  ROLL %d", fe.seg + 1, P1(P.jc[fe.fin][fe.seg]), P1(P.curl[fe.fin]), P1(P.spread[fe.fin]), P1(P.jc[fe.fin][3])); }
    snprintf(l[4], 64, "OTHER STICK ^v DIRECTION  <> JOINT"); snprintf(l[5], 64, fe.fin == 0 ? "STICK ^v ROUND  <> TWIST" : "STICK <> FINGER  ^v ROLL"); if (fe.seg >= 3 && (fe.fin > 0 || fe.seg == 4 || fe.seg >= 7)) snprintf(l[5], 64, "STICK ^v: JOINT FORWARD / BACK");   // DEV804
    snprintf(l[6], 64, "TRIGGER: NEXT  CLICK: %s  %s: SIZE", fe.wmode ? "MUZZLE" : "WEAPON", fe.eh == 1 ? "X" : "A");
    if (fe.grip == 1 && !fe.lock) { snprintf(l[2], 64, "PUT THE HAND ON THE WEAPON"); snprintf(l[3], 64, "X / A: SAVE THIS GRIP  %s", fg_saved1395(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)) ? "(SAVED)" : "(NOT SAVED)"); snprintf(l[4], 64, "HOLD GRIP: HOLD IT, EDIT FINGERS"); snprintf(l[5], 64, "LET GO OF GRIP: HAND FREE"); snprintf(l[6], 64, " "); }   /* MPVR_SUPPORT_CAL_DEV1395 */
    if (!fe.wmode && !fe.hmode && !fe.mmode && fe.fin == 0 && !(fe.grip == 1 && !fe.lock)) thumb_hud1282(fpTab[fp_key1192(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh))][fe.eh][fe.grip], fe.seg, l);   /* DEV1282 */
    if (fe.grip == 2 && fe.wmode) { snprintf(l[2], 64, "SPIN PIVOT ON THE FINGER"); snprintf(l[3], 64, "OTHER STICK ^v: UP / DOWN"); snprintf(l[4], 64, "STICK ^v: FORWARD / BACK"); snprintf(l[5], 64, "OTHER STICK CLICK: DEFAULT"); snprintf(l[6], 64, "STICK CLICK: MUZZLE FLASH"); }   /* DEV481 */
    if (fe.grip == 1 && fe.lock && fe.wmode) { snprintf(l[2], 64, "FOREGRIP HAND PLACE %s", fg_saved1395(fe.wk, (fe.grip == 1 ? fe.gun : fe.eh)) ? "(SAVED)" : "");   /* MPVR_SUPPORT_CAL_DEV1395: the own key */ snprintf(l[3], 64, "OTHER STICK: MOVE  STICK: FWD/BACK, TURN");   /* DEV461 */
        snprintf(l[4], 64, "HOLD TRIGGER: OTHER STICK TILT / ROLL"); snprintf(l[5], 64, "HOLD OTHER STICK CLICK 2 S: FORGET"); snprintf(l[6], 64, "STICK CLICK: MUZZLE FLASH"); }
    if (fe.grip == 0 && fe.wmode && rk_hand1525() >= 0) { snprintf(l[2], 64, "SLIDE RACK: HAND PLACE (CLICK: FINGERS)"); snprintf(l[3], 64, "OTHER STICK: MOVE  STICK ^v: FWD/BACK"); snprintf(l[4], 64, "STICK <>: TURN  TRIGGER+OTHER: TILT"); snprintf(l[5], 64, "LET GO, THEN GRIP AGAIN = SAVED"); }   /* MPVR_SLIDE_RACK_LOCK_DEV1527 */
    else if (fe.grip == 0 && fe.wmode && fe.wk == 107) { snprintf(l[2], 64, "NIGHTWALKER IN THE HAND"); snprintf(l[3], 64, "OTHER STICK: MOVE IT"); snprintf(l[4], 64, "OTHER TRIGGER + OTHER STICK: TURN"); }   /* MPVR_SWORD_GRIP_1210 */
    else if (fe.grip == 0 && fe.wmode && fe.wk == 109) { snprintf(l[2], 64, "TV REMOTE: OTHER GRIP TURNS IT"); snprintf(l[3], 64, "OTHER STICK: MOVE IT"); snprintf(l[4], 64, "OTHER TRIGGER + OTHER STICK: TURN"); }
    else if (fe.grip == 0 && fe.wmode && fe.wk == 106) { snprintf(l[2], 64, "THE LOG IN THE HAND"); snprintf(l[3], 64, "OTHER STICK: MOVE IT"); snprintf(l[4], 64, "OTHER TRIGGER + OTHER STICK: TURN"); }   /* MPVR_LOG_GRIP_1196 */
    else if (fe.grip == 0 && fe.wmode && (fe.wk == 33 || fe.wk == 105)) { snprintf(l[2], 64, fe.wk == 105 ? "HAND ON THE WARDROBE HANDLE" : "HAND ON THE KNOB"); snprintf(l[3], 64, "OTHER STICK: MOVE IT"); snprintf(l[4], 64, "OTHER TRIGGER + OTHER STICK: TURN"); }   // DEV807
    else if (fe.grip == 0 && fe.wmode && fe.wk >= 14) { snprintf(l[2], 64, "ITEM  SIZE %d %%", (int)lroundf(::armory_am_size(fe.wk - 14 + 20 == 35 ? 30 : fe.wk - 14 + 20))); snprintf(l[3], 64, "OTHER STICK: MOVE IT"); snprintf(l[4], 64, "OTHER TRIGGER + OTHER STICK ^v: SIZE"); snprintf(l[5], 64, fe.wk == 24 || fe.wk == 29 ? "THIS TRIGGER + OTHER STICK: TILT, + THIS STICK <>: AXIS" : "THIS TRIGGER + OTHER STICK: TILT"); snprintf(l[6], 64, "THIS STICK: FWD/BACK, TURN  CLICK: FINGERS"); }   // DEV629
    if (fe.mmode) { const int gs2 = fe.grip == 1 ? 1 - fe.eh : fe.eh, r = g_repHeld[gs2] >= 0 && g_repHeld[gs2] < 10 ? g_repHeld[gs2] : -1; const float* mo = r >= 0 ? ::armory_muz_of(r, gs2) : nullptr;   // DEV442
        snprintf(l[2], 64, "MUZZLE FLASH: OTHER STICK SIDE / UP"); snprintf(l[3], 64, "STICK ^ v ALONG THE BARREL");
        if (mo) snprintf(l[4], 64, "X %.1f  Y %.1f  Z %.1f CM", mo[0], mo[1], mo[2]); else snprintf(l[4], 64, "HD WEAPONS ONLY");
        snprintf(l[5], 64, "OTHER STICK CLICK: BACK TO THE MUZZLE"); snprintf(l[6], 64, "STICK CLICK: FINGERS  (SAVED BY ITSELF)"); }
    if (fe.smode && !fe.wmode) { snprintf(l[2], 64, "SIZE: %s  %d%%", fn[fe.fin], (int)lroundf((fe.grip == 2 ? wszS : wsz)[fe.wk][fe.eh][fe.fin] * 100)); snprintf(l[3], 64, "OTHER STICK < > SMALLER / BIGGER"); }   // DEV426
    if (rk_hand1525() >= 0) { static const char* const fn1528[5] = {"THUMB", "INDEX", "MIDDLE", "RING", "PINKY"};   /* MPVR_SLIDE_RACK_WINDOW_DEV1528 */
        snprintf(l[1], 64, "SLIDE RACK  GRASP %d  %s%s", ::magsys_rack_pose1528() + 1, fe.wmode ? "HAND PLACE" : "FINGERS", fe.hmode ? "  PALM" : "");
        if (fe.wmode) { snprintf(l[2], 64, "OTHER STICK: MOVE THE HAND"); snprintf(l[3], 64, "STICK ^v FWD/BACK  <> TURN"); snprintf(l[4], 64, "GRIP + OTHER STICK: TILT"); snprintf(l[5], 64, "FINGER: %s", fn1528[fe.fin]); }
        snprintf(l[6], 64, "rk %d %d %d %.40s", (int)(s_cx1529 / 4.f), (int)(s_cy1529 / 4.f), ::magsys_rack_state1532(), ::magsys_rack_msg1532()); }   /* the window repaints when the dot moves */
    if (fgw1534() >= 0) snprintf(l[6], 64, "fg %d %d %d %d %d %.30s", (int)(s_cx1529 / 4.f), (int)(s_cy1529 / 4.f), fg_state1534(), (int)s_fgTurn1534, (int)fe.hmode, fg_msgs1534());   /* MPVR_FOREGRIP_ALONG_DEV1534: repaint */
    }   /* MPVR_FINGER_WINDOW_1227 */
    if (cw_on1227()) snprintf(l[6], 64, "cw %d %d %d%d%d%d %d %d %d %d %.20s", (int)(s_cx1529 / 4.f), (int)(s_cy1529 / 4.f), (int)s_cwPin1228 * 2 + (int)fe.lock, (int)fe.wmode, (int)fe.hmode, (int)fe.smode, fe.fin, fe.seg, (int)(now_s() - s_cwRstT1227 < 3.0), (int)(now_s() - s_cwDefT1227 < 3.0), now_s() - s_cwMsgT1227 < 4.0 ? s_cwMsg1227 : "");
    char all[600]; snprintf(all, sizeof all, "%s|%s|%s|%s|%s|%s|%s|%d|%g %g %g %g %g", l[0], l[1], l[2], l[3], l[4], l[5], l[6], fe.hov, fsz[0][0], fsz[0][1], fsz[0][2], fsz[0][3], fsz[0][4]);
    if (!hProg) {
        const char* vs = "#version 300 es\nlayout(location=0) in vec3 aP; layout(location=1) in vec2 aU; uniform mat4 uVP; out vec2 vU; void main(){ vU=aU; gl_Position=uVP*vec4(aP,1.0); }";
        const char* fs = "#version 300 es\nprecision mediump float; in vec2 vU; uniform sampler2D uT; out vec4 o; void main(){ o=vec4(texture(uT,vU).rgb,1.0); }";
        auto sh = [](GLenum t, const char* x) { GLuint h = glCreateShader(t); glShaderSource(h, 1, &x, nullptr); glCompileShader(h); return h; };
        GLuint a = sh(GL_VERTEX_SHADER, vs), b = sh(GL_FRAGMENT_SHADER, fs); hProg = glCreateProgram(); glAttachShader(hProg, a); glAttachShader(hProg, b); glLinkProgram(hProg); glDeleteShader(a); glDeleteShader(b);
        hVP = glGetUniformLocation(hProg, "uVP"); hT = glGetUniformLocation(hProg, "uT");
        GLint pVao, pArr; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr);
        glGenVertexArrays(1, &hVao); glGenBuffers(1, &hVbo); glGenTextures(1, &hTex); glBindVertexArray(hVao); glBindBuffer(GL_ARRAY_BUFFER, hVbo); glBufferData(GL_ARRAY_BUFFER, 80, nullptr, GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void*)12);
        glBindTexture(GL_TEXTURE_2D, hTex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 320, 288, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); hLast[0] = 1;
    }
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, hTex);
    if (strcmp(all, hLast)) {   // DEV422: + the size window (5 rows: - value +), the button the other controller points at lit
        snprintf(hLast, sizeof hLast, "%s", all); for (uint32_t& d : hPx) d = 0xff1a1412u;
        auto box = [](int x0, int y0, int x1, int y1, uint32_t c) { for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) hPx[y * 320 + x] = c; };
        box(0, 0, 320, 1, 0xff2fb4e6u); box(0, 287, 320, 288, 0xff2fb4e6u); box(0, 0, 1, 288, 0xff2fb4e6u); box(319, 0, 320, 288, 0xff2fb4e6u); box(0, 156, 320, 157, 0xff2fb4e6u);
        if (wait1227) {   /* MPVR_FINGER_WINDOW_1227: not running yet: say why */
            h_text(10.f, 12.f, 0.7f, 255, 200, 60, "FINGER CALIBRATION"); h_text(10.f, 70.f, 0.6f, 255, 140, 140, "WAITING FOR:"); h_text(10.f, 104.f, 0.6f, 255, 255, 255, l[1]);
            h_text(10.f, 170.f, 0.5f, 230, 230, 230, "IT STARTS BY ITSELF WHEN THIS IS DONE"); h_text(10.f, 190.f, 0.5f, 230, 230, 230, "(SETTINGS: FINGER CALIBRATION OFF TO HIDE)");
        } else if (cw_on1227()) {   /* MPVR_FINGER_WINDOW_1227: the FINGER CALIBRATION window */
            static const char* const lb[26] = {"FINGERS", "PALM", "ITEM PLACE", "FINGER SIZE", "THUMB", "INDEX", "MIDDLE", "RING", "PINKY", "<", "", ">", "UNDO", "MIRROR L/R", "RESET THUMB", "BASIC POSE", "SAVE NOW", "RESTORE DEFAULT", "PIN", "TURN OFF", "", "MAIN GRIP", "FOREGRIP", "SPIN", "LEFT HAND", "RIGHT HAND"};
            static const char* const jn[7] = {"BASE JOINT", "MIDDLE JOINT", "TIP JOINT", "BASE: TWIST", "MIDDLE: TWIST", "TIP: TWIST", "ROOT IN THE PALM"};
            { char hd[64]; snprintf(hd, sizeof hd, "%.26s", fe_name1218(fe.wk)); h_text(8.f, 5.f, 0.5f, 255, 200, 60, hd); }
            const bool fm = !fe.wmode && !fe.hmode && !fe.smode;
            for (int b = 0; b < 26; b++) { if (b == 10 || b == 20) continue; int x0, y0, x1, y1; cw_rect1227(b, x0, y0, x1, y1);
                const bool act = (b == 18 && s_cwPin1228) || (b >= 21 && b <= 23 && fe.grip == b - 21) || (b == 24 && fe.eh == 0) || (b == 25 && fe.eh == 1) || (b == 0 && fm) || (b == 1 && fe.hmode) || (b == 2 && fe.wmode) || (b == 3 && fe.smode) || (b >= 4 && b < 9 && fe.fin == b - 4 && fm);
                const uint32_t c2 = fe.hov == b ? 0xff30a0e0u : act ? 0xff3c9a3cu : b == 16 ? 0xff2d5a2du : b == 17 ? 0xff20208au : b == 19 ? 0xff2828b4u : 0xff3a3030u; box(x0, y0, x1, y1, c2);
                const char* s = b == 17 && now_s() - s_cwRstT1227 < 3.0 ? "PRESS AGAIN" : b == 15 && now_s() - s_cwDefT1227 < 3.0 ? "AGAIN" : b == 18 && s_cwPin1228 ? "PINNED" : b == 2 && fe.grip == 2 ? "SPIN PIVOT" : b == 2 && fe.grip == 1 ? "HAND PLACE" : lb[b]; h_text((float)(x0 + (x1 - x0) / 2 - (int)strlen(s) * 3), (float)(y0 + (y1 - y0) / 2 - 5), 0.5f, 255, 255, 255, s); }
            { char jl[64]; if (fe.fin == 0) snprintf(jl, sizeof jl, "THUMB %d/11: %s", fe.seg + 1, kTh1282[fe.seg < 0 ? 0 : fe.seg > 10 ? 10 : fe.seg].a); else snprintf(jl, sizeof jl, "%s %d/7: %s", fe.fin == 1 ? "INDEX" : fe.fin == 2 ? "MIDDLE" : fe.fin == 3 ? "RING" : "PINKY", fe.seg + 1, jn[fe.seg < 0 ? 0 : fe.seg > 6 ? 6 : fe.seg]);
              h_text((float)(160 - (int)strlen(jl) * 3), 88.f, 0.5f, fm ? 255 : 150, fm ? 255 : 150, fm ? 120 : 150, jl); }
            box(4, 103, 316, 104, 0xff2fb4e6u); box(4, 202, 316, 203, 0xff2fb4e6u);
            if (fe.smode) { static const char* const sn[5] = {"THUMB", "INDEX", "MIDDLE", "RING", "PINKY"}; for (int r = 0; r < 5; r++) { const int y = 106 + r * 19; char vs[16]; snprintf(vs, sizeof vs, "%d%%", (int)lroundf(fsz[0][r]));
                    h_text(10.f, y + 2, 0.5f, 230, 230, 230, sn[r]); int x0, y0, x1, y1; cw_rect1227(30 + r * 2, x0, y0, x1, y1); box(x0, y0, x1, y1, fe.hov == 30 + r * 2 ? 0xff30a0e0u : 0xff3a3030u); h_text(x0 + 17.f, y + 2, 0.5f, 255, 255, 255, "-");
                    cw_rect1227(31 + r * 2, x0, y0, x1, y1); box(x0, y0, x1, y1, fe.hov == 31 + r * 2 ? 0xff30a0e0u : 0xff3a3030u); h_text(x0 + 17.f, y + 2, 0.5f, 255, 255, 255, "+"); h_text(206.f, y + 2, 0.5f, 255, 220, 120, vs); }
                h_text(10.f, 190.f, 0.5f, 200, 200, 200, "- / +: ALL ITEMS   OTHER STICK <>: THIS ITEM"); }
            else { for (int i = 2; i < 6; i++) h_text(10.f, 107.f + (i - 2) * 19.f, 0.5f, 230, 230, 230, l[i]);
                h_text(10.f, 186.f, 0.5f, 255, 220, 120, fe.grip == 1 && !fe.lock ? "HOLD THE WEAPON WITH BOTH HANDS TO START" : fe.wmode && fe.grip == 2 ? "SPIN: WHERE IT TURNS. SAVED BY ITSELF" : fe.wmode ? "ITEM: MOVE / TURN IT. SAVED BY ITSELF" : fe.hmode ? "OTHER GRIP: HOLD IT. OTHER TRIGGER+MOVE: BEND" : fe.fin == 0 ? "THUMB: ONLY THE OTHER STICK MOVES IT" : "STICKS BEND THE CHOSEN JOINT (SEE ABOVE)"); }
            { const char* mg = now_s() - s_cwMsgT1227 < 4.0 ? s_cwMsg1227 : ""; if (mg[0]) h_text(10.f, 254.f, 0.5f, 120, 255, 120, mg); else h_text(10.f, 254.f, 0.5f, 255, 220, 120, "POINT WITH THE OTHER HAND, TRIGGER = PRESS"); }
            h_text(10.f, 271.f, 0.5f, 170, 170, 170, "THIS HAND'S TRIGGER: NEXT JOINT  Y: PALM");
            if (s_cx1529 >= 0.f) { const int cx = (int)s_cx1529, cy = (int)s_cy1529; box(std::max(0, cx - 3), std::max(0, cy - 3), std::min(320, cx + 3), std::min(288, cy + 3), 0xffffffffu); }
        } else
        if (fgw1534() >= 0) {   /* MPVR_FOREGRIP_ALONG_DEV1534: the FOREGRIP window */
            static const char* const lab[10] = {"MOVE HAND", "TURN HAND", "FINGERS", "PALM", "SAVE BACK END", "SAVE FRONT END", "LOAD BACK END", "LOAD FRONT END", "", "DELETE FRONT END"}; const int st = fg_state1534();
            { char hd[64]; snprintf(hd, sizeof hd, "FOREGRIP  BACK END: %s  FRONT END: %s", st & 1 ? "SAVED" : "NONE", st & 2 ? "SAVED" : "NONE"); h_text(10.f, 6.f, 0.5f, 255, 200, 60, hd); }
            for (int b = 0; b < 10; b++) { if (b == 8) continue; const int c = b & 1, r = b >> 1, x0 = c ? 164 : 8, x1 = c ? 312 : 156, y0 = 26 + r * 36, y1 = y0 + 32;
                const bool act = (b == 0 && fe.wmode && !s_fgTurn1534) || (b == 1 && fe.wmode && s_fgTurn1534) || (b == 2 && !fe.wmode) || (b == 3 && fe.hmode);
                const uint32_t c2 = fe.hov == b ? 0xff30a0e0u : act ? 0xff3c9a3cu : (b == 4 || b == 5) ? 0xff2d5a2du : b == 9 ? 0xff20208au : 0xff3a3030u; box(x0, y0, x1, y1, c2);
                h_text((float)(x0 + (x1 - x0) / 2 - (int)strlen(lab[b]) * 3), (float)(y0 + 8), 0.5f, 255, 255, 255, lab[b]); }
            if (fe.wmode && !s_fgTurn1534) { h_text(10.f, 214.f, 0.5f, 230, 230, 230, "OTHER STICK: SIDEWAYS, UP / DOWN"); h_text(10.f, 232.f, 0.5f, 230, 230, 230, "THIS HAND'S STICK: FORWARD / BACK, TURN"); h_text(10.f, 250.f, 0.5f, 230, 230, 230, "KEEP THE GRIP HELD"); }
            else if (fe.wmode) { h_text(10.f, 214.f, 0.5f, 230, 230, 230, "OTHER STICK: TILT THE HAND"); h_text(10.f, 250.f, 0.5f, 230, 230, 230, "KEEP THE GRIP HELD"); }
            else { h_text(10.f, 214.f, 0.5f, 230, 230, 230, l[2]); h_text(10.f, 232.f, 0.5f, 230, 230, 230, l[3]); h_text(10.f, 250.f, 0.5f, 230, 230, 230, "TRIGGER OFF THE BUTTONS: NEXT JOINT"); }
            { const char* mg = fg_msgs1534(); if (mg[0]) h_text(10.f, 268.f, 0.5f, 120, 255, 120, mg); else h_text(10.f, 268.f, 0.5f, 255, 220, 120, "AIM WITH THE FOREGRIP HAND, TRIGGER = PRESS"); }
            if (s_cx1529 >= 0.f) { const int cx = (int)s_cx1529, cy = (int)s_cy1529; box(std::max(0, cx - 3), std::max(0, cy - 3), std::min(320, cx + 3), std::min(288, cy + 3), 0xffffffffu); }
        } else
        if (rk_hand1525() >= 0) {   /* MPVR_SLIDE_RACK_WINDOW2_DEV1529: the SLIDE RACK window */
            const int q = ::magsys_rack_pose1528(); static const char* const lab[10] = {"MOVE HAND", "FINGERS", "GRASP 1: BEHIND", "GRASP 2: SIDE", "SAVE BACK END", "SAVE MUZZLE END", "LOAD BACK END", "LOAD MUZZLE END", "LET GO", "DELETE GRASP"};   /* MPVR_SLIDE_RACK_FLOW_DEV1532 */   /* MPVR_SLIDE_ALONG_DEV1531 */
            { char hd[64]; const int st = ::magsys_rack_state1532(); snprintf(hd, sizeof hd, "GRASP %d  BACK END: %s  MUZZLE END: %s", q + 1, st & 1 ? "SAVED" : "NONE", st & 2 ? "SAVED" : "NONE"); h_text(10.f, 6.f, 0.5f, 255, 200, 60, hd); }
            for (int b = 0; b < 10; b++) { int x0, y0, x1, y1; rk_rect1529(b, x0, y0, x1, y1); const bool act = (b == 0 && fe.wmode) || (b == 1 && !fe.wmode) || (b == 2 && q == 0) || (b == 3 && q == 1);
                const uint32_t c = fe.hov == b ? 0xff30a0e0u : act ? 0xff3c9a3cu : (b == 4 || b == 5) ? 0xff2d5a2du : b == 8 ? 0xff5a4a2du : b == 9 ? 0xff20208au : 0xff3a3030u; box(x0, y0, x1, y1, c);
                h_text((float)(x0 + (x1 - x0) / 2 - (int)strlen(lab[b]) * 3), (float)(y0 + 8), 0.5f, 255, 255, 255, lab[b]); }
            if (fe.wmode) { h_text(10.f, 214.f, 0.5f, 230, 230, 230, "OTHER STICK: MOVE THE HAND"); h_text(10.f, 232.f, 0.5f, 230, 230, 230, "SLIDE HAND STICK: FORWARD/BACK, TURN"); h_text(10.f, 250.f, 0.5f, 230, 230, 230, "GRIP + OTHER STICK: TILT"); }
            else { h_text(10.f, 214.f, 0.5f, 230, 230, 230, l[2]); h_text(10.f, 232.f, 0.5f, 230, 230, 230, l[3]); h_text(10.f, 250.f, 0.5f, 230, 230, 230, "TRIGGER OFF THE BUTTONS: NEXT JOINT  Y: PALM"); }
            { const char* mg = ::magsys_rack_msg1532(); if (mg[0]) h_text(10.f, 268.f, 0.5f, 120, 255, 120, mg); else h_text(10.f, 268.f, 0.5f, 255, 220, 120, "AIM WITH THE SLIDE HAND, TRIGGER = PRESS"); }
            if (s_cx1529 >= 0.f) { const int cx = (int)s_cx1529, cy = (int)s_cy1529; box(std::max(0, cx - 3), std::max(0, cy - 3), std::min(320, cx + 3), std::min(288, cy + 3), 0xffffffffu); }
        } else {
        for (int i = 0; i < 7; i++) h_text(10.f, 6 + i * 21, 0.5f, i == 0 ? 255 : 230, i == 0 ? 200 : 230, i == 0 ? 60 : 230, l[i]);
        static const char* const sn[5] = {"THUMB", "INDEX", "MIDDLE", "RING", "PINKY"};
        if (rk_hand1525() >= 0) { static const char* const rn[5] = {"MODE", "GRASP", "PALM", "GRASP", "FINGER"}, * const lb[5][2] = {{"HAND", "FING"}, {"1", "2"}, {"OFF", "ON"}, {"SAVE", "QUIT"}, {"JOINT", "NEXT"}};   /* MPVR_SLIDE_RACK_WINDOW_DEV1528 */
            static const char* const fn5[5] = {"THUMB", "INDEX", "MIDDLE", "RING", "PINKY"};
            for (int r = 0; r < 5; r++) { const int y = 162 + r * 24; char vs[16]; if (r == 0) snprintf(vs, sizeof vs, "%s", fe.wmode ? "HAND" : "FINGER"); else if (r == 1) snprintf(vs, sizeof vs, "%d", ::magsys_rack_pose1528() + 1); else if (r == 2) snprintf(vs, sizeof vs, "%s", fe.hmode ? "ON" : "OFF"); else if (r == 3) snprintf(vs, sizeof vs, "LOCKED"); else snprintf(vs, sizeof vs, "%s", fn5[fe.fin]);
                box(140, y + 2, 190, y + 22, fe.hov == r * 2 ? 0xff30a0e0u : 0xff3a3030u); box(260, y + 2, 310, y + 22, fe.hov == r * 2 + 1 ? 0xff30a0e0u : 0xff3a3030u);
                h_text(10.f, y + 3, 0.5f, 230, 230, 230, rn[r]); h_text(145.f, y + 3, 0.5f, 255, 255, 255, lb[r][0]); h_text(196.f, y + 3, 0.5f, 255, 220, 120, vs); h_text(265.f, y + 3, 0.5f, 255, 255, 255, lb[r][1]); } }
        else for (int r = 0; r < 5; r++) { const int y = 162 + r * 24; char vs[16]; snprintf(vs, sizeof vs, "%d%%", (int)lroundf(fsz[0][r]));
            box(140, y + 2, 190, y + 22, fe.hov == r * 2 ? 0xff30a0e0u : 0xff3a3030u); box(260, y + 2, 310, y + 22, fe.hov == r * 2 + 1 ? 0xff30a0e0u : 0xff3a3030u);
            h_text(10.f, y + 3, 0.5f, 230, 230, 230, sn[r]); h_text(160.f, y + 3, 0.5f, 255, 255, 255, "-"); h_text(205.f, y + 3, 0.5f, 255, 220, 120, vs); h_text(278.f, y + 3, 0.5f, 255, 255, 255, "+"); }
        if (fe.hov == 20) box(0, 284, 320, 287, 0xff30a0e0u);
        }   /* MPVR_SLIDE_RACK_WINDOW2_DEV1529 */
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 288, GL_RGBA, GL_UNSIGNED_BYTE, hPx);
    }
    float v[20]; const float* r = fe.ax[0]; const float* u = fe.ax[1];
    for (int i = 0; i < 4; i++) { const float sx = (i & 1) ? 0.168f : -0.168f, sy = (i & 2) ? -0.1512f : 0.1512f;   /* MPVR_FINGER_WINDOW_1227 */ for (int k = 0; k < 3; k++) v[i * 5 + k] = fe.anc[k] + r[k] * sx + u[k] * sy; v[i * 5 + 3] = (i & 1) ? 1.f : 0.f; v[i * 5 + 4] = (i & 2) ? 1.f : 0.f; }
    GLint pA; glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pA);
    glUseProgram(hProg); glUniformMatrix4fv(hVP, 1, GL_FALSE, vp); glUniform1i(hT, 0); glBindVertexArray(hVao); glBindBuffer(GL_ARRAY_BUFFER, hVbo); glBufferSubData(GL_ARRAY_BUFFER, 0, 80, v); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); glBindBuffer(GL_ARRAY_BUFFER, (GLuint)pA);
}
// DEV423 MPVR_AUTO_GRIP_DEV423: VR BODY > AUTOMATIC FINGER GRIP (ON): an HD weapon in the primary grip: its triangles (sampled every 4 mm) taken into the
// hand's bind space near the palm, and each finger laid on them joint by joint (base, middle, tip: each turned until an 8 mm finger would touch the
// weapon); the thumb first turned in (opposition) until it touches, then its joints. Fitted again half a second after the weapon's place in the hand
// changed (WEAPON CALIBRATION, scale, finger sizes); OFF: the hand's own poses (the finger editor). Editing starts from the fitted pose.
static float apKey[2][19]; static double apChg[2];
static float dHist[2][4][16]; static double dT[2][4]; static int dI[2];
static std::vector<float> apPts; static std::vector<int> apCell, apIdx;
static void rot_v(float* v, const float* a, float t) { const float c = cosf(t), sn = sinf(t), d = dot(a, v); float x[3]; cross(a, v, x); for (int k = 0; k < 3; k++) v[k] = v[k] * c + x[k] * sn + a[k] * d * (1.f - c); }
static bool ap_fit(int s, int rp, const float* Mw, const float* Dh) {
    const double apT0 = now_s();   // DEV460
    int n = 0; const float* pts = armory_hd_points(rp, &n, s); if (!pts || n < 3) return false;
    const int o = s * 20; const float* f0 = side6[s]; const float* n0 = side6[s] + 3; float pc[3], g0[3];
    for (int k = 0; k < 3; k++) { pc[k] = 0.5f * (bone6[o + 2][k] + bone6[o + 11][k]) + 0.02f * n0[k]; g0[k] = pc[k] - 0.16f; }
    auto bind = [&](const float* v, float* b) { float t[3]; for (int k = 0; k < 3; k++) t[k] = Mw[k] * v[0] + Mw[4 + k] * v[1] + Mw[8 + k] * v[2] + Mw[12 + k] - Dh[12 + k]; for (int i = 0; i < 3; i++) b[i] = Dh[i * 4] * t[0] + Dh[i * 4 + 1] * t[1] + Dh[i * 4 + 2] * t[2]; };
    auto inbox = [&](const float* q) { return fabsf(q[0] - pc[0]) < 0.16f && fabsf(q[1] - pc[1]) < 0.16f && fabsf(q[2] - pc[2]) < 0.16f; };
    float dOff[3] = {0, 0, 0};
    if (s_apNoMove1193) { } else {   // DEV1193: the wrap keeps the hand where it is   // DEV424: the grip's middle (the model below / behind its origin: z -7..12 cm, y below -1 cm) put 2.2 cm in front of the palm; the hand goes there
        double cm[3] = {0, 0, 0}; int cn = 0; for (int i = 0; i < n; i++) { const float* q = pts + i * 3; if (q[2] > -0.07f && q[2] < 0.12f && q[1] < -0.01f) { for (int k = 0; k < 3; k++) cm[k] += q[k]; cn++; } }
        if (cn > 30) { const float cmf[3] = {(float)(cm[0] / cn), (float)(cm[1] / cn), (float)(cm[2] / cn)}; float cb[3]; bind(cmf, cb);
            for (int k = 0; k < 3; k++) dOff[k] = cb[k] - (0.5f * (bone6[o + 2][k] + bone6[o + 11][k]) + 0.022f * n0[k]);
            const float dl = sqrtf(dot(dOff, dOff)); if (dl > 0.12f) for (float& v : dOff) v *= 0.12f / dl; }   // at most 12 cm
    }
    apPts.clear();
    for (int t = 0; t + 2 < n; t += 3) {
        float a[3], b[3], c[3]; bind(pts + t * 3, a); bind(pts + t * 3 + 3, b); bind(pts + t * 3 + 6, c); for (int k = 0; k < 3; k++) { a[k] -= dOff[k]; b[k] -= dOff[k]; c[k] -= dOff[k]; }
        if (!inbox(a) && !inbox(b) && !inbox(c)) continue;
        float e = 0.f; for (int k = 0; k < 3; k++) { e = fmaxf(e, fabsf(b[k] - a[k])); e = fmaxf(e, fabsf(c[k] - a[k])); e = fmaxf(e, fabsf(c[k] - b[k])); }
        const int K = std::max(1, std::min(16, (int)ceilf(e / 0.005f)));   /* DEV460: 5 mm */
        for (int i = 0; i <= K; i++) for (int j = 0; i + j <= K; j++) { float q[3]; for (int k = 0; k < 3; k++) q[k] = a[k] + (b[k] - a[k]) * i / K + (c[k] - a[k]) * j / K; if (inbox(q)) apPts.insert(apPts.end(), q, q + 3); }
    }
    const int np = (int)(apPts.size() / 3); if (np < 3) return false;
    const int NC = 32; auto cid = [&](const float* q) { int i[3]; for (int k = 0; k < 3; k++) i[k] = std::max(0, std::min(NC - 1, (int)((q[k] - g0[k]) * 100.f))); return (i[0] * NC + i[1]) * NC + i[2]; };
    apCell.assign(NC * NC * NC + 1, 0); for (int i = 0; i < np; i++) apCell[cid(&apPts[i * 3]) + 1]++; for (int i = 0; i < NC * NC * NC; i++) apCell[i + 1] += apCell[i];
    apIdx.resize(np); { std::vector<int> fill(apCell.begin(), apCell.end() - 1); for (int i = 0; i < np; i++) apIdx[fill[cid(&apPts[i * 3])]++] = i; }
    const float r = 0.0065f, r2 = r * r;   // DEV425: tighter (6.5 mm)
    auto hit = [&](const float* q) {
        int c0[3]; for (int k = 0; k < 3; k++) { c0[k] = (int)floorf((q[k] - g0[k]) * 100.f); if (c0[k] < -1 || c0[k] > NC) return false; }
        for (int x = c0[0] - 1; x <= c0[0] + 1; x++) for (int y = c0[1] - 1; y <= c0[1] + 1; y++) for (int z = c0[2] - 1; z <= c0[2] + 1; z++) {
            if (x < 0 || y < 0 || z < 0 || x >= NC || y >= NC || z >= NC) continue; const int c = (x * NC + y) * NC + z;
            for (int m = apCell[c]; m < apCell[c + 1]; m++) { const float* w = &apPts[apIdx[m] * 3]; const float dx = w[0] - q[0], dy = w[1] - q[1], dz = w[2] - q[2]; if (dx * dx + dy * dy + dz * dz < r2) return true; } }
        return false; };
    FPose P{}; P.set = 1.f; float apLenT[5] = {1, 1, 1, 1, 1}; P.spread[1] = -0.25f; P.spread[3] = -0.2f; P.spread[4] = -0.35f;   // DEV425: the fingers together
    for (int fi = 0; fi < 5; fi++) {
        const int first = o + (fi == 0 ? 4 : 8 + (fi - 1) * 3), cnt = fi == 0 ? 4 : 3; float lmUsed = 1.f;
        for (float lm : {1.f, 0.93f, 0.86f, 0.8f}) { lmUsed = lm; float lastTh = 0.f; const float L = g_fingLen * 0.01f * fsz[0][fi] * 0.01f * lm * (held_key(s) >= 0 ? wsz[fp_key1192(held_key(s), s)][s][fi] : 1.f);   // DEV424: shorter until the tip lies on the weapon
        float H[5][3], A[4][3];
        for (int k = 0; k < 3; k++) { H[0][k] = bone6[first][k]; for (int j = 1; j < cnt; j++) H[j][k] = H[j - 1][k] + (bone6[first + j][k] - bone6[first + j - 1][k]) * L;
            H[cnt][k] = H[cnt - 1][k] + (bone6[first + cnt - 1][k] - bone6[first + cnt - 2][k]) * 0.8f * L; }
        for (int j = 0; j < cnt; j++) memcpy(A[j], bone6[first + j] + 3, 12);
        if (fi > 0 && P.spread[fi] != 0.f) {   // DEV425: the spread first (as drawn: about the palm normal at the knuckle)
            float dd[3], c2[3], lat[3]; for (int i = 0; i < 3; i++) { dd[i] = H[1][i] - H[0][i]; lat[i] = H[0][i] - bone6[o + (fi == 2 ? 8 : 11)][i]; } norm(dd); cross(n0, dd, c2);
            const float a = P.spread[fi] * 0.44f * (dot(c2, lat) > 0 ? 1.f : -1.f);
            for (int k = 1; k <= cnt; k++) { float v[3]; for (int i = 0; i < 3; i++) v[i] = H[k][i] - H[0][i]; rot_v(v, n0, a); for (int i = 0; i < 3; i++) H[k][i] = H[0][i] + v[i]; }
            for (int k = 0; k < cnt; k++) rot_v(A[k], n0, a);
        }
        auto seg_hit = [&](float (*h)[3], int from) { for (int k = from; k < cnt; k++) for (int u = 1; u <= 4; u++) { float q[3]; for (int i = 0; i < 3; i++) q[i] = h[k][i] + (h[k + 1][i] - h[k][i]) * 0.25f * u; if (hit(q)) return true; } return false; };
        auto turn = [&](float (*h)[3], float (*ax)[3], int j, const float* axis, const float* at, float t) {   // the joints after j (and the axes from j + 1) about axis through at
            for (int k = j + 1; k <= cnt; k++) { float v[3]; for (int i = 0; i < 3; i++) v[i] = h[k][i] - at[i]; rot_v(v, axis, t); for (int i = 0; i < 3; i++) h[k][i] = at[i] + v[i]; }
            for (int k = j + 1; k < cnt; k++) rot_v(ax[k], axis, t); };
        if (fi == 0) {   // the thumb turned in about the hand's forward until it touches
            { const float* Wr = bone6[o + 2]; const float* Ix = bone6[o + 8]; float pax[3], pv[3], pm[3]; for (int i = 0; i < 3; i++) { pax[i] = Ix[i] - Wr[i]; pv[i] = H[0][i] - Wr[i]; } norm(pax); cross(pax, pv, pm); if (dot(pm, n0) < 0.f) for (float& x : pax) x = -x;   // DEV532: the palm's thumb side rolled in until it touches
              float tq[2][3]; for (int i = 0; i < 3; i++) { tq[0][i] = H[0][i]; tq[1][i] = 0.5f * (H[0][i] + Wr[i]); } float pr = 0.f;
              while (pr < 0.8f) { float h2[5][3], a2[4][3], q2[2][3]; memcpy(h2, H, sizeof H); memcpy(a2, A, sizeof A); memcpy(q2, tq, sizeof tq); turn(h2, a2, -1, pax, Wr, 0.04f);
                  for (auto& q : q2) { float w3[3]; for (int i = 0; i < 3; i++) w3[i] = q[i] - Wr[i]; rot_v(w3, pax, 0.04f); for (int i = 0; i < 3; i++) q[i] = Wr[i] + w3[i]; }
                  if (seg_hit(h2, 0) || hit(q2[0]) || hit(q2[1])) break; memcpy(H, h2, sizeof H); memcpy(A, a2, sizeof A); memcpy(tq, q2, sizeof tq); pr += 0.04f; }
              P.pc = pr; }
            float dd[3], c2[3]; for (int i = 0; i < 3; i++) dd[i] = H[1][i] - H[0][i]; norm(dd); cross(f0, dd, c2); const float so = dot(c2, n0) > 0 ? 1.f : -1.f; float v = 0.f, at[3]; memcpy(at, H[0], 12);
            while (v < 3.f) { float h2[5][3], a2[4][3]; memcpy(h2, H, sizeof H); memcpy(a2, A, sizeof A); turn(h2, a2, -1 + 1, f0, at, 0.05f * 0.9f * so);
                for (int i = 0; i < 3; i++) { float t2[3] = {a2[0][0], a2[0][1], a2[0][2]}; (void)t2; } rot_v(a2[0], f0, 0.05f * 0.9f * so);
                if (seg_hit(h2, 0)) break; memcpy(H, h2, sizeof H); memcpy(A, a2, sizeof A); v += 0.05f; }
            P.opp = v * so * so;
        }
        for (int j = fi == 0 ? 1 : 0; j < cnt; j++) {
            float th = 0.f, at[3], ax[3]; memcpy(at, H[j], 12);
            while (th < 1.7f) { float h2[5][3], a2[4][3]; memcpy(h2, H, sizeof H); memcpy(a2, A, sizeof A); memcpy(ax, A[j], 12); turn(h2, a2, j, ax, at, 0.02f); if (seg_hit(h2, j)) break; memcpy(H, h2, sizeof H); memcpy(A, a2, sizeof A); th += 0.02f; }   /* DEV425: finer */
            P.jc[fi][j] = th / (fi == 0 ? 1.1f : 1.5f); lastTh = th;
        }
        if (lastTh < 1.69f) break; }
        apLenT[fi] = lmUsed;
    }
    memcpy(apLen[s], apLenT, 20); apP[s] = P; apRp[s] = rp; apOk[s] = true; memcpy(apOff[s], dOff, 12); LOG("MPVR_AUTO_GRIP_DEV424: hand %d model %d fitted on %d points, hand moved %.1f %.1f %.1f cm, %.1f ms", s, rp, np, dOff[0] * 100, dOff[1] * 100, dOff[2] * 100, (now_s() - apT0) * 1000.0); return true;
}
static const FPose* auto_pose(int s, bool force) {
    if (g_fedAuto < 0.5f && !force) return nullptr;   /* DEV534: the wrap fits anyway */   // DEV483: off = no fit at all
    const int o = s * 20; memcpy(dHist[s][dI[s]], D[o + 2], 64); for (int k = 0; k < 3; k++) dHist[s][dI[s]][12 + k] -= apApp[s][k]; dT[s][dI[s]] = now_s(); dI[s] = (dI[s] + 1) & 3;   // DEV424: without the hand's move   // this hand's matrix, kept with its time
    const int rp = g_repHeld[s] >= 0 && g_repHeld[s] < 10 && now_s() - g_repHeldT[s] < 0.3 ? g_repHeld[s] : -1; if (rp < 0) return nullptr;
    const float* best = nullptr; double bt = 0.0; float bd = 1e9f;
    for (int k = 0; k < 2; k++) { double t; const float* m = armory_hd_matrix(rp, k, &t); if (now_s() - t > 0.3) continue; float d = 0.f; for (int i = 0; i < 3; i++) d += (m[12 + i] - lastF[s][0][i]) * (m[12 + i] - lastF[s][0][i]); if (d < bd) { bd = d; best = m; bt = t; } }
    if (best && bd < 0.09f) {
        int hi = 0; double hd = 1e9; for (int k = 0; k < 4; k++) if (fabs(dT[s][k] - bt) < hd) { hd = fabs(dT[s][k] - bt); hi = k; } const float* Dh = dHist[s][hi];   // the hand as it was when the weapon was drawn
        float key[19]; for (int c = 0; c < 4; c++) for (int i = 0; i < 3; i++) { const float v[3] = {best[c * 4] - (c == 3 ? Dh[12] : 0.f), best[c * 4 + 1] - (c == 3 ? Dh[13] : 0.f), best[c * 4 + 2] - (c == 3 ? Dh[14] : 0.f)}; key[c * 3 + i] = Dh[i * 4] * v[0] + Dh[i * 4 + 1] * v[1] + Dh[i * 4 + 2] * v[2]; }
        for (int i = 0; i < 5; i++) key[12 + i] = fsz[0][i] * 0.001f; key[17] = g_fingLen * 0.001f; key[18] = (float)rp; if (held_key(s) >= 0) for (int i = 0; i < 5; i++) key[18] += 0.05f * (i + 1) * wsz[fp_key1192(held_key(s), s)][s][i];   /* DEV426 */
        bool same = apOk[s] && apRp[s] == rp; for (int i = 0; i < 19 && same; i++) if (fabsf(key[i] - apKey[s][i]) > (i < 12 ? 0.006f : 0.002f)) same = false;   /* DEV460: no refit for a 2 mm tremble */
        if (same || (apOk[s] && apRp[s] == rp && (armory_spin(s) != 0.f || (!fMenu && g_vrTwoHandAttached && g_vrTwoHandSupport == 1 - s) || (::g_arTwoOn[s] && now_s() - ::g_arTwoT[s] < 0.3)))) apChg[s] = 0.0; else {   /* DEV468: nor while aimed with both hands */   /* DEV447: no refit while the gun spins */ if (apChg[s] == 0.0) apChg[s] = now_s(); if (!apOk[s] || apRp[s] != rp || now_s() - apChg[s] > 0.5) { if (ap_fit(s, rp, best, Dh)) memcpy(apKey[s], key, sizeof key); apChg[s] = 0.0; } }
    }
    return apOk[s] && apRp[s] == rp ? &apP[s] : nullptr;
}
static float cS[2][3], cE[2][3], cW[2][3], cN[2][3], cHead[3], cHf[3]; static bool cOk[2]; static float cL1161[2][2]; static float cNc[2][3];   // DEV403: for the coat (DEV405: + the bend plane)
static double s_frontEndT[2] = {-1e9, -1e9}; static float s_fPin[2][4][3]; static bool s_fPinOk[2]; static float s_fFull[2][4][3]; static double s_fFullT[2] = {-1e9, -1e9};   /* DEV847 */   // DEV511: the front hold's last place, when it ended
// one side, once a frame: the hand's frame (origin + axes, tracking space), the head, grip / trigger
static bool s_grReset988[2]; static float s_armRef[6]; static bool s_armRefOk;   /* DEV971: the calibration the weapons and the saved places were made at (mpvr_armcalref.txt) */
static void cal_map(int s, float (*F)[3], const float* cFrom, const float* cTo) {   /* DEV971: a frame placed relative to a weapon that already followed the calibration: drawn with the present calibration it must land where the reference one would */
    if (!s_armRefOk) return; const float sg = s == 0 ? 1.f : -1.f, pi180 = 0.0174533f; static const float kZ988[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f}; const float* X = F[1]; const float* Y = F[2]; const float* Z = F[3];
    auto hand = [&](const float* c, float* Fr, float* W) { const float* hc = c == g_armCal ? hcCur[s] : kZ988; const float pt = (-30.f + c[3] + hc[3]) * pi180, yw = (c[4] + hc[4]) * pi180 * sg, rl = (c[5] + hc[5]) * pi180 * sg;
        const float fl[3] = {-sinf(yw) * cosf(pt), sinf(pt), -cosf(yw) * cosf(pt)}, nl[3] = {sg * cosf(rl), sinf(rl) * sg, 0.f}; float f[3], n[3];
        for (int k = 0; k < 3; k++) { f[k] = X[k] * fl[0] + Y[k] * fl[1] + Z[k] * fl[2]; n[k] = X[k] * nl[0] + Y[k] * nl[1] + Z[k] * nl[2]; } frame(f, n, Fr);
        for (int k = 0; k < 3; k++) W[k] = F[0][k] + 0.01f * (sg * (c[0] + hc[0]) * X[k] + (c[1] + hc[1]) * Y[k] - (c[2] + hc[2]) * Z[k]); };
    float F0[9], F1[9], W0[3], W1[3], R[9]; hand(cFrom, F0, W0); hand(cTo, F1, W1); rot_between(F0, F1, R);
    auto ap = [&](const float* v, float* o) { for (int i = 0; i < 3; i++) o[i] = R[i] * v[0] + R[3 + i] * v[1] + R[6 + i] * v[2]; };
    float d[3] = {F[0][0] - W0[0], F[0][1] - W0[1], F[0][2] - W0[2]}, dr[3], A[3], B[3], C[3]; ap(d, dr); ap(F[1], A); ap(F[2], B); ap(F[3], C);
    for (int k = 0; k < 3; k++) { F[0][k] = W1[k] + dr[k]; F[1][k] = A[k]; F[2][k] = B[k]; F[3][k] = C[k]; }
}
static void cal_back(int s, float (*F)[3]) { cal_map(s, F, g_armCal, s_armRef); }
static void cal_fwd(int s, float (*F)[3]) { cal_map(s, F, s_armRef, g_armCal); }
static void hold_edit977(int s, float (*K)[3], const float (*C)[3]) {   /* DEV977: the sticks move the hand on the frozen weapon; K: the hand in the controller's frame */
    static double tp[2]; static bool dirty[2]; const double tn = now_s(); const float dt = tp[s] > 0.0 ? fminf(0.05f, (float)(tn - tp[s])) : 0.f; tp[s] = tn;
    if (::g_fhCal <= 0.5f || g_panelOpen || !armory_front(s)) { dirty[s] = false; return; }
    HostInput in; host_get_input(&in); auto dz = [](float v) { return fabsf(v) < 0.2f ? 0.f : (v - (v > 0.f ? 0.2f : -0.2f)) / 0.8f; }; const int own = s ? 2 : 0, oth = s ? 0 : 2; const float a = dz(in.axes[own]), b = dz(in.axes[own + 1]), c = dz(in.axes[oth]), d = dz(in.axes[oth + 1]); const bool shift = in.axes[s ? 4 : 5] > 0.6f;
    const float sg = s == 0 ? 1.f : -1.f; const float* hc = hcCur[s]; const float o0 = 0.01f * sg * (g_armCal[0] + hc[0]), o1 = 0.01f * (g_armCal[1] + hc[1]), o2 = -0.01f * (g_armCal[2] + hc[2]);
    float before[3]; for (int k = 0; k < 3; k++) before[k] = o0 * K[1][k] + o1 * K[2][k] + o2 * K[3][k];
    auto turn = [&](const float* axis, float ang) { const float n[3] = {axis[0], axis[1], axis[2]}; const float co = cosf(ang), si = sinf(ang); for (int i = 1; i < 4; i++) { float* v = K[i]; const float dt2 = n[0] * v[0] + n[1] * v[1] + n[2] * v[2], x[3] = {n[1] * v[2] - n[2] * v[1], n[2] * v[0] - n[0] * v[2], n[0] * v[1] - n[1] * v[0]}; for (int k = 0; k < 3; k++) v[k] = v[k] * co + x[k] * si + n[k] * dt2 * (1.f - co); } };
    const float kA = 0.7f * dt, kM = 0.08f * dt; if (a != 0.f) turn(K[2], -a * kA); if (b != 0.f) turn(K[1], b * kA); if (!shift && c != 0.f) turn(K[3], -c * kA);
    float after[3]; for (int k = 0; k < 3; k++) { after[k] = o0 * K[1][k] + o1 * K[2][k] + o2 * K[3][k]; K[0][k] += before[k] - after[k]; }   /* the wrist stays */
    if (!shift) { for (int k = 0; k < 3; k++) K[0][k] -= K[3][k] * d * kM; } else { for (int k = 0; k < 3; k++) K[0][k] += K[1][k] * c * kM + K[2][k] * d * kM; }
    if (a != 0.f || b != 0.f || c != 0.f || d != 0.f) { dirty[s] = true; return; }
    if (!dirty[s]) return; dirty[s] = false; float m[16]; const int key = armory_front_key(s); if (key < 0 || !armory_front_drawn(s, m)) return;
    float F[4][3]; for (int k = 0; k < 3; k++) { F[0][k] = C[0][k]; for (int i = 1; i < 4; i++) F[i][k] = 0.f; } for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { F[0][k] += K[0][i] * C[1 + i][k]; for (int j = 1; j < 4; j++) F[j][k] += K[j][i] * C[1 + i][k]; }
    cal_fwd(s, F); float G[4][3]; for (int i = 0; i < 3; i++) { G[0][i] = m[12 + i]; G[1][i] = m[i]; G[2][i] = m[4 + i]; G[3][i] = m[8 + i]; } norm(G[1]); norm(G[2]); norm(G[3]);
    float L[4][3]; for (int i = 0; i < 3; i++) { float e[3]; for (int k = 0; k < 3; k++) e[k] = F[0][k] - G[0][k]; L[0][i] = dot(e, G[1 + i]); for (int j = 1; j < 4; j++) L[j][i] = dot(F[j], G[1 + i]); }
    fg_put(key, 1 - s, L); host_haptic(30); LOG("MPVR_HAND_ON_WEAPON_DEV977: hand %d: the place on weapon %d saved", s, key);
}

static double s_alone1232[2] = {-1e9, -1e9}; static float s_u1232[2];   /* DEV1232 */
static void ftrace1232(int s, const char* ph, double t0, float u, const float* O, const float* X, const float* Y, const float* Z, const float (*Pn)[3], const float (*Ct)[3]) {   /* MPVR_FRONT_TRACE_DEV1232 */
    const int key = held_key(s) >= 0 ? held_key(s) : held_key(1 - s); const int gh = held_key(s) >= 0 ? s : 1 - s; const float (*G)[3] = gun_frame(gh); float L[4][3]; char e1[96] = "no foregrip place";
    static float G0[2][3]; if (t0 >= 0.0 && now_s() - t0 < 0.06) memcpy(G0[s], G[0], 12);
    auto ang = [](const float* a1, const float* a2, const float* a3, const float* b1, const float* b2, const float* b3) { float tr = dot(a1, b1) + dot(a2, b2) + dot(a3, b3); tr = fminf(3.f, fmaxf(-1.f, tr)); return acosf((tr - 1.f) * 0.5f) * 57.2958f; };
    auto dst = [](const float* a, const float* b) { float d = 0.f; for (int k = 0; k < 3; k++) d += (a[k] - b[k]) * (a[k] - b[k]); return sqrtf(d) * 100.f; };
    if (key >= 0 && fg_get(key, 1 - s, L)) { float E[4][3]; for (int k = 0; k < 3; k++) { E[0][k] = G[0][k]; for (int a = 1; a < 4; a++) E[a][k] = 0.f; } for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { E[0][k] += L[0][i] * G[1 + i][k]; for (int a = 1; a < 4; a++) E[a][k] += L[a][i] * G[1 + i][k]; } cal_back(s, E);
        snprintf(e1, sizeof e1, "vs its foregrip place %.1f cm %.1f deg", dst(O, E[0]), ang(X, Y, Z, E[1], E[2], E[3])); }
    char e2[64] = ""; if (Pn) snprintf(e2, sizeof e2, ", vs pinned %.1f cm %.1f deg", dst(O, Pn[0]), ang(X, Y, Z, Pn[1], Pn[2], Pn[3]));
    char e3[64] = ""; if (Ct) snprintf(e3, sizeof e3, ", vs controller %.1f cm %.1f deg", dst(O, Ct[0]), ang(X, Y, Z, Ct[1], Ct[2], Ct[3]));
    char e4[160] = ""; { float m[16]; if (armory_front_drawn(s, m)) {   /* DEV1233: the weapon as really drawn (house): its place in the drawn hand's frame, against the release; the foregrip place on it */
            float Wl[4][3]; const float Gd[4][3] = {{m[12], m[13], m[14]}, {m[0], m[1], m[2]}, {m[4], m[5], m[6]}, {m[8], m[9], m[10]}}; float Gn[4][3]; memcpy(Gn, Gd, 48); norm(Gn[1]); norm(Gn[2]); norm(Gn[3]);
            const float* H[4] = {O, X, Y, Z}; for (int i = 0; i < 3; i++) { float d[3]; for (int k = 0; k < 3; k++) d[k] = Gn[0][k] - O[k]; Wl[0][i] = dot(d, H[1 + i]); for (int a = 1; a < 4; a++) Wl[a][i] = dot(Gn[a], H[1 + i]); }
            static float W0[2][4][3]; if (t0 >= 0.0 && now_s() - t0 < 0.06) memcpy(W0[s], Wl, 48);
            char e5[64] = "no place"; float L2[4][3]; const int fk = armory_front_key(s); if (fk >= 0 && fg_get(fk, 1 - s, L2)) { float E[4][3]; for (int k = 0; k < 3; k++) { E[0][k] = Gn[0][k]; for (int a = 1; a < 4; a++) E[a][k] = 0.f; } for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { E[0][k] += L2[0][i] * Gn[1 + i][k]; for (int a = 1; a < 4; a++) E[a][k] += L2[a][i] * Gn[1 + i][k]; } cal_back(s, E); snprintf(e5, sizeof e5, "%.1f cm %.1f deg", dst(O, E[0]), ang(X, Y, Z, E[1], E[2], E[3])); }
            snprintf(e4, sizeof e4, " | DRAWN weapon (key %d): in the hand moved %.1f cm %.1f deg since the release, hand vs foregrip place on it %s", fk, t0 >= 0.0 ? dst(Wl[0], W0[s][0]) : 0.f, t0 >= 0.0 ? ang(Wl[1], Wl[2], Wl[3], W0[s][1], W0[s][2], W0[s][3]) : 0.f, e5); } }
    LOG("MPVR_FRONT_TRACE_DEV1232: %s hand %d t %.2f s u %.2f key %d (weapon in hand %d, rp %d): %s%s%s, weapon moved %.1f cm since the release, front_rp %d, barrelHold %d, sup %d%s", ph, s, t0 >= 0.0 ? now_s() - t0 : -1.0, u, key, gh, g_repHeld[gh], e1, e2, e3, t0 >= 0.0 ? dst(G[0], G0[s]) : 0.f, armory::armory_front_rp(s), ::g_barrelHoldHand, (int)sup_house(s), e4); }
static double s_sfLog1339[2];
static float s_sfO1608[2][3], s_sfMv1608[2]; static uint64_t s_sfF1608[2];   /* MPVR_SPIN_PIVOT_HAND_DEV1608 */
static void spin_finger1339(int s) {   /* MPVR_SPIN_FINGER_DEV1339: the spin's pivot = the index finger */
    if (armory_spin(s) == 0.f || !visible[s]) return; float A = 0.f;
    const int r = g_repHeld[s] >= 0 && g_repHeld[s] < 10 && now_s() - g_repHeldT[s] < 0.3 ? g_repHeld[s] : -1; if (r != 1 && r != 2 && !(r == 3 && ::armory_dbl_hand(s))) return;
    float* pv = r == 3 ? ::armory_dbl_spin() : r == 2 && ::armory_gb_hand(s) ? ::armory_gb_spin() : r == 1 && ::armory_gd_hand(s) ? ::armory_gd_spin() : r == 4 && ::armory_gj_hand(s) ? ::armory_gj_spin() : r == 6 && ::armory_gy_hand(s) ? ::armory_gy_spin() : r == 3 && ::armory_gz_hand(s) ? ::armory_gz_spin() : r == 9 && ::armory_msb_hand(s) ? ::armory_msb_spin() : r == 9 && ::armory_gq_hand(s) ? ::armory_gq_spin() : r == 8 && ::armory_gs_hand(s) ? ::armory_gs_spin() : r == 7 && ::armory_gc_hand(s) ? ::armory_gc_spin() : r == 5 && ::armory_gi_hand(s) ? ::armory_gi_spin() : r == 1 && ::armory_wd_hand(s) ? ::armory_wd_spin() : r == 1 && ::armory_rev_hand(s) ? ::armory_rev_spin() : g_spinPiv[r]; float* const own = pv; float used[2];   /* MPVR_SPIN_PIVOT_HAND_DEV1608 */
    const int b = s * 20 + 9; float p[3]; for (int i = 0; i < 3; i++) p[i] = D[b][i] * bone6[b][0] + D[b][4 + i] * bone6[b][1] + D[b][8 + i] * bone6[b][2] + D[b][12 + i];
    const float* m = nullptr; double mt = -1e9; float bd = 0.36f; for (int k = 0; k < 2; k++) { double t; const float* q = armory_hd_matrix(r, k, &t); if (now_s() - t > 0.3) continue; float d = 0.f; for (int i = 0; i < 3; i++) d += (q[12 + i] - lastF[s][0][i]) * (q[12 + i] - lastF[s][0][i]); if (d < bd) { bd = d; m = q; mt = t; } }
    if (!m) return;
    { float& mv = s_sfMv1608[s]; if (s_sfF1608[s] != ::g_frame) { s_sfF1608[s] = ::g_frame; mv = fabsf(lastF[s][0][0] - s_sfO1608[s][0]) + fabsf(lastF[s][0][1] - s_sfO1608[s][1]) + fabsf(lastF[s][0][2] - s_sfO1608[s][2]); memcpy(s_sfO1608[s], lastF[s][0], 12); }   /* the hand's way since the last frame */
      const int ref = armory_spin_ref1608(s, own, mt, &A, used); if (!ref || (ref == 1 && mv > 0.002f)) return; pv = used; }   /* only a matrix whose angle and pivot are known, and of this hand place */
    const float a00 = m[0], a10 = m[1], a20 = m[2], a01 = m[4], a11 = m[5], a21 = m[6], a02 = m[8], a12 = m[9], a22 = m[10];
    const float det = a00 * (a11 * a22 - a12 * a21) - a01 * (a10 * a22 - a12 * a20) + a02 * (a10 * a21 - a11 * a20); if (fabsf(det) < 1e-12f) return;
    const float d0 = p[0] - m[12], d1 = p[1] - m[13], d2 = p[2] - m[14];
    const float qx = ((a11 * a22 - a12 * a21) * d0 + (a02 * a21 - a01 * a22) * d1 + (a01 * a12 - a02 * a11) * d2) / det;
    const float qy = ((a12 * a20 - a10 * a22) * d0 + (a00 * a22 - a02 * a20) * d1 + (a02 * a10 - a00 * a12) * d2) / det;
    const float qz = ((a10 * a21 - a11 * a20) * d0 + (a01 * a20 - a00 * a21) * d1 + (a00 * a11 - a01 * a10) * d2) / det;
    const float c = cosf(A), sn = sinf(A), vy = c * (qy - pv[0]) - sn * (qz - pv[1]) + pv[0], vz = sn * (qy - pv[0]) + c * (qz - pv[1]) + pv[1];   /* the spin in the drawn matrix undone */
    const float jump = sqrtf((vy - pv[0]) * (vy - pv[0]) + (vz - pv[1]) * (vz - pv[1])); const bool ok = jump < 0.15f && vy > -0.12f && vy < 0.015f && vz > -0.12f && vz < 0.045f;   /* MPVR_SPIN_SANE_DEV1611 */
    if (now_s() - s_sfLog1339[s] > 1.0) { s_sfLog1339[s] = now_s(); LOG("MPVR_SPIN_FINGER_DEV1339: hand %d weapon %d: the pivot %.4f %.4f -> the index finger %.4f %.4f (%.1f cm, along the weapon %.3f) %s", s, r, pv[0], pv[1], vy, vz, jump * 100.f, qx, ok ? "used" : "IGNORED (too far: the drawn matrix not this weapon?)"); }
    if (ok) armory_spin_meas1608(s, own, vy, vz); }   /* never while the eyes are drawn */
static float g_mbHeadQ1537[4] = {0.f, 0.f, 0.f, 1.f};   /* MPVR_HEAD_PIVOT_DEV1537 */
#include "mp_maxmenu1360.h"   /* MPVR_MAXMENU_DEV1360 */
extern "C" const float* mbarm_get1279(int side);   /* MPVR_PALM_1280 */
static void pose(int s, const float* O, const float* X, const float* Y, const float* Z, const float* head, const float* headQ, bool grip, float trigger) {
    if (s == 0) { memcpy(feHead, head, 12); memcpy(feQ, headQ, 16); fc_sync(); fe_tick(); }   // DEV411
    memcpy(lastF[s][0], O, 12); memcpy(lastF[s][1], X, 12); memcpy(lastF[s][2], Y, 12); memcpy(lastF[s][3], Z, 12); lastOk[s] = true;
    memcpy(fhF[s][fhI[s]], lastF[s], 48); fhT[s][fhI[s]] = now_s(); fhI[s] = (fhI[s] + 1) & 3;   // DEV466
    static float grC[2][4][3]; static bool grOk[2]; float gk[4][3]; if (s_grReset988[s]) { s_grReset988[s] = false; grOk[s] = false; }   /* DEV988 */   // DEV470: the gun hand's place on the weapon (one-hand hold)
    if (held_key(s) >= 0 && g_repHeld[s] >= 0 && now_s() - g_repHeldT[s] < 0.3) {
        const bool two = (!fMenu && g_vrTwoHandAttached && g_vrTwoHandSupport == 1 - s) || (::g_arTwoOn[s] && now_s() - ::g_arTwoT[s] < 0.1); gfHi = -2; const float (*G)[3] = gun_frame(s); const float* S[4] = {O, X, Y, Z};
        { float W728[4][3]; if (two && !grOk[s] && rawH && ::armory_one_hand_frame(s, g_repHeld[s], adj_hands(), W728)) { for (int i = 0; i < 3; i++) { grC[s][0][i] = (O[0] - W728[0][0]) * W728[1 + i][0] + (O[1] - W728[0][1]) * W728[1 + i][1] + (O[2] - W728[0][2]) * W728[1 + i][2]; for (int a = 1; a < 4; a++) grC[s][a][i] = dot(S[a], W728[1 + i]); } grOk[s] = true; LOG("MPVR_REAR_PALM_DEV728: hand %d: the palm is on the grip as in a one-hand hold", s); } }
        if (!two && !::armory_slide_hold(s)) { for (int i = 0; i < 3; i++) { grC[s][0][i] = (O[0] - G[0][0]) * G[1 + i][0] + (O[1] - G[0][1]) * G[1 + i][1] + (O[2] - G[0][2]) * G[1 + i][2]; for (int a = 1; a < 4; a++) grC[s][a][i] = dot(S[a], G[1 + i]); } grOk[s] = true; }
        else if (grOk[s]) { for (int k = 0; k < 3; k++) { gk[0][k] = G[0][k]; for (int a = 1; a < 4; a++) gk[a][k] = 0.f; }
            for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { gk[0][k] += grC[s][0][i] * G[1 + i][k]; for (int a = 1; a < 4; a++) gk[a][k] += grC[s][a][i] * G[1 + i][k]; }
            O = gk[0]; X = gk[1]; Y = gk[2]; Z = gk[3]; }
    } else grOk[s] = false;
    {   // DEV479: carrying the weapon by its front after a two-hand hold: the hand stays where it held the weapon (on its controller)
        static bool fk[2]; static float fK[2][4][3]; static double fkT[2];   // DEV846: since when the front hand alone holds it
        if ((armory_front(s) || (!fMenu && ::g_barrelHoldHand == s)) && rawH && rawH[s].valid && pinOk[s] && now_s() - pinT[s] < 0.3) {   /* DEV710: the game too */ float C[4][3]; ctrl_frame(rawH[s].pos, rawH[s].quat, nullptr, false, C);
            if (!fk[s]) { float P[4][3]; ctrl_frame(pinC[s], pinC[s] + 3, nullptr, false, P);   // the pinned hand in the controller's frame of then
                for (int i = 0; i < 3; i++) { float d[3]; for (int k = 0; k < 3; k++) d[k] = pinF[s][0][k] - P[0][k]; fK[s][0][i] = dot(d, P[1 + i]); for (int a = 1; a < 4; a++) fK[s][a][i] = dot(pinF[s][a], P[1 + i]); }
                fk[s] = true; fkT[s] = now_s(); LOG("MPVR_FRONT_HOLD_DEV479: hand %d keeps its place on the weapon (game %d) MPVR_PIN_DEV710; MPVR_FRONT_FREEZE_DEV1234: the hand stays frozen in its grasp with the weapon (no return)", s, (int)!armory_front(s)); }
            if (fk[s]) { hold_edit977(s, fK[s], C); static float fo[2][4][3]; for (int k = 0; k < 3; k++) { fo[s][0][k] = C[0][k]; for (int a = 1; a < 4; a++) fo[s][a][k] = 0.f; }
                const float u846 = true ? 0.f : fminf(1.f, (float)((now_s() - fkT[s]) / 0.12)),   /* DEV1234: no return: the hand stays frozen in its grasp with the weapon */   /* DEV985: at once back on the controller (with the row HAND ON THE WEAPON on: frozen, DEV977) */   /* DEV964: the house: the hand stays pinned, frozen in the grip */ e846 = u846 * u846 * (3.f - 2.f * u846); float K[4][3];   // DEV846: the offset fades to none: back on the controller
                for (int i = 0; i < 3; i++) { K[0][i] = fK[s][0][i]; for (int a = 1; a < 4; a++) K[a][i] = fK[s][a][i]; }   // DEV848: the full pin first, then towards the hand's own frame
                for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { fo[s][0][k] += K[0][i] * C[1 + i][k]; for (int a = 1; a < 4; a++) fo[s][a][k] += K[a][i] * C[1 + i][k]; }
                { const float* T[4] = {O, X, Y, Z}; for (int a = 0; a < 4; a++) for (int k = 0; k < 3; k++) fo[s][a][k] = fo[s][a][k] * (1.f - e846) + T[a][k] * e846; }
                if (false) { const float u968 = fminf(1.f, (float)((now_s() - fkT[s]) / 0.25)), e968 = u968 * u968 * (3.f - 2.f * u968); float cl969[3], tg969[3]; { const float sg9 = s == 0 ? 1.f : -1.f, pi9 = 0.0174533f; const float* hc9 = hcCur[s];   /* DEV973: the point of the drawn hand at the controller */
                        auto fr9 = [&](const float* Xa, const float* Ya, const float* Za, float* Fr) { const float pt = (-30.f + g_armCal[3] + hc9[3]) * pi9, yw = (g_armCal[4] + hc9[4]) * pi9 * sg9, rl = (g_armCal[5] + hc9[5]) * pi9 * sg9; const float fl[3] = {-sinf(yw) * cosf(pt), sinf(pt), -cosf(yw) * cosf(pt)}, nl[3] = {sg9 * cosf(rl), sinf(rl) * sg9, 0.f}; float f[3], n[3]; for (int k = 0; k < 3; k++) { f[k] = Xa[k] * fl[0] + Ya[k] * fl[1] + Za[k] * fl[2]; n[k] = Xa[k] * nl[0] + Ya[k] * nl[1] + Za[k] * nl[2]; } frame(f, n, Fr); };
                        auto off9 = [&](const float* Xa, const float* Ya, const float* Za, int k) { return 0.01f * (sg9 * (g_armCal[0] + hc9[0]) * Xa[k] + (g_armCal[1] + hc9[1]) * Ya[k] - (g_armCal[2] + hc9[2]) * Za[k]); };
                        float Ff9[9], Fp9[9]; fr9(X, Y, Z, Ff9); fr9(fo[s][1], fo[s][2], fo[s][3], Fp9);
                        for (int j = 0; j < 3; j++) { cl969[j] = 0.f; for (int k = 0; k < 3; k++) cl969[j] += Ff9[j * 3 + k] * (rawH[s].pos[k] - O[k] - off9(X, Y, Z, k)); }
                        for (int k = 0; k < 3; k++) { tg969[k] = rawH[s].pos[k] - off9(fo[s][1], fo[s][2], fo[s][3], k); for (int j = 0; j < 3; j++) tg969[k] -= Fp9[j * 3 + k] * cl969[j]; } }
                    { static double lg969[2]; if (u968 >= 1.f && lg969[s] != fkT[s]) { lg969[s] = fkT[s]; float a = 0.f, b = 0.f; for (int k = 0; k < 3; k++) { a += (tg969[k] - fo[s][0][k]) * (tg969[k] - fo[s][0][k]); b += (O[k] - fo[s][0][k]) * (O[k] - fo[s][0][k]); } LOG("MPVR_RETURN_DEV969: hand %d: the unit went back %.1f cm (frame origins %.1f cm apart), the controller %.1f cm from the frame origin", s, sqrtf(a) * 100.f, sqrtf(b) * 100.f, sqrtf(cl969[0] * cl969[0] + cl969[1] * cl969[1] + cl969[2] * cl969[2]) * 100.f); } }
                    for (int k = 0; k < 3; k++) fo[s][0][k] = fo[s][0][k] * (1.f - e968) + tg969[k] * e968; }   /* DEV968: the house: only the place goes back to the real hand, nothing turns */   // DEV848: back to the frame the hand is drawn from without the weapon
                for (int a = 1; a < 4; a++) { float l = 0.f; for (int k = 0; k < 3; k++) l += fo[s][a][k] * fo[s][a][k]; l = sqrtf(l); if (l > 1e-6f) for (int k = 0; k < 3; k++) fo[s][a][k] /= l; }
                { for (int k = 0; k < 3; k++) { s_fFull[s][0][k] = C[0][k]; for (int a = 1; a < 4; a++) s_fFull[s][a][k] = 0.f; } for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { s_fFull[s][0][k] += fK[s][0][i] * C[1 + i][k]; for (int a = 1; a < 4; a++) s_fFull[s][a][k] += fK[s][a][i] * C[1 + i][k]; } s_fFullT[s] = now_s(); }   // DEV847: the pinned frame (the full offset), for the weapon
                O = fo[s][0]; X = fo[s][1]; Y = fo[s][2]; Z = fo[s][3]; pinT[s] = now_s(); memcpy(s_fPin[s], fo[s], 48); s_fPinOk[s] = true; s_alone1232[s] = fkT[s]; s_u1232[s] = u846; } }   /* DEV1232 */
        else { if (fk[s]) s_frontEndT[s] = now_s(); fk[s] = false;   // DEV511: the rear hand took it: stay on the weapon until the support hold starts
            if (s_fPinOk[s] && now_s() - s_frontEndT[s] < 0.3 && held_key(1 - s) >= 0 && held_key(s) < 0 && host_grip_value(s) > 0.5f && !sup_house(s)) { O = s_fPin[s][0]; X = s_fPin[s][1]; Y = s_fPin[s][2]; Z = s_fPin[s][3]; } }
    }
    if (!((!fMenu && g_vrTwoHandAttached && g_vrTwoHandSupport == s) || sup_house(s))) fgHk[s] = false;   // DEV463: let go: the next grab takes its place again
    { float F[4][3]; memcpy(F[0], O, 12); memcpy(F[1], X, 12); memcpy(F[2], Y, 12); memcpy(F[3], Z, 12); cal_fwd(s, F); memcpy(s_raw1313[s], F, 48); s_rawT1313[s] = now_s(); }   /* MPVR_STRIKER_FRONT_DEV1313 */
    const bool locked = fe.act && fe.lock && s == fe.eh && lastOk[1 - s]; float lk[4][3];
    if (locked) { const float (*G)[3] = gun_frame(1 - s); for (int k = 0; k < 3; k++) { lk[0][k] = G[0][k]; for (int a = 1; a < 4; a++) lk[a][k] = 0.f; }
        for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { lk[0][k] += fe.L[0][i] * G[1 + i][k]; for (int a = 1; a < 4; a++) lk[a][k] += fe.L[a][i] * G[1 + i][k]; }
        cal_back(s, lk);   /* DEV971 */ O = lk[0]; X = lk[1]; Y = lk[2]; Z = lk[3]; }   /* DEV411: the support hand stays on the weapon while its controller edits */
    else if (lastOk[1 - s]) {   // DEV472: the support hand on the weapon (saved place / taken at the grab), eased in and out over 0.15 s
        static float lsv[2][4][3], bl[2]; static bool lsS971[2]; static double blT[2]; const double tn = now_s(); const float dtb = blT[s] > 0.0 ? fminf(0.1f, (float)(tn - blT[s])) : 0.f; blT[s] = tn;
        float pOff[3] = {0.f, 0.f, 0.f}; const bool pumpH = ::magsys_pump_off(s, pOff);   /* DEV1088 (Mirova nova810): the hand on the pump's forend: its calibrated grip, slid along the barrel */
        const bool cond = (!fMenu && g_vrTwoHandAttached && g_vrTwoHandSupport == s) || sup_house(s) || pumpH; float sv[4][3]; bool have = false, sv1 = false; gfHi = -2;
        if (cond) { sv1 = fg_get(held_key(1 - s), 1 - s, sv); have = sv1 || fg_hold(s, O, X, Y, Z, sv); if (have) { memcpy(lsv[s], sv, 48); lsS971[s] = sv1; } }
        bl[s] = have ? (now_s() - s_frontEndT[s] < 0.3 ? 1.f : fminf(1.f, bl[s] + dtb / 0.15f)) : fmaxf(0.f, bl[s] - dtb / 0.15f);   /* DEV511: from the front hold: there at once */
        if (!have && bl[s] > 0.f && held_key(1 - s) >= 0) { memcpy(sv, lsv[s], 48); have = true; } else if (!have) bl[s] = 0.f;
        static float pO[2][3], pG[2][3]; static bool pOk[2];
        if (have && bl[s] > 0.f) { const float (*G)[3] = gun_frame(1 - s); const float* S0[4] = {O, X, Y, Z};
            for (int k = 0; k < 3; k++) { lk[0][k] = G[0][k]; for (int a = 1; a < 4; a++) lk[a][k] = 0.f; }
            for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { lk[0][k] += sv[0][i] * G[1 + i][k]; for (int a = 1; a < 4; a++) lk[a][k] += sv[a][i] * G[1 + i][k]; }
            if (lsS971[s]) cal_back(s, lk);   /* DEV971 */
            if (pumpH) for (int k = 0; k < 3; k++) lk[0][k] += pOff[k];
            const float w = bl[s] * bl[s] * (3.f - 2.f * bl[s]);
            if (w < 1.f) { for (int a = 0; a < 4; a++) for (int k = 0; k < 3; k++) lk[a][k] = S0[a][k] + (lk[a][k] - S0[a][k]) * w;
                norm(lk[1]); const float d = dot(lk[1], lk[2]); for (int k = 0; k < 3; k++) lk[2][k] -= d * lk[1][k]; norm(lk[2]); cross(lk[1], lk[2], lk[3]); }
            O = lk[0]; X = lk[1]; Y = lk[2]; Z = lk[3];
            if (w >= 1.f && rawH && rawH[s].valid) { memcpy(pinF[s], lk, 48); memcpy(pinC[s], rawH[s].pos, 12); memcpy(pinC[s] + 3, rawH[s].quat, 16); pinT[s] = now_s(); pinOk[s] = true; }   // DEV479
            float dO = 0.f, dG = 0.f; for (int k = 0; k < 3; k++) { dO += (O[k] - pO[s][k]) * (O[k] - pO[s][k]); dG += (lastF[1 - s][0][k] - pG[s][k]) * (lastF[1 - s][0][k] - pG[s][k]); }   // DEV471
            if (pOk[s] && w >= 1.f && dO > 0.025f * 0.025f) LOG("MPVR_FOREGRIP_JUMP_DEV471: hand %d jumped %.1f cm (gun hand moved %.1f cm), place %s, weapon matrix %.0f ms old, carried %d", s, sqrtf(dO) * 100.f, sqrtf(dG) * 100.f, sv1 ? "saved" : "grab", gfAge * 1000.0, gfHi);
            memcpy(pO[s], O, 12); memcpy(pG[s], lastF[1 - s][0], 12); pOk[s] = true; }
        else pOk[s] = false;
    }
    { const double tn = now_s(); static double tl[2], tb[2]; const bool al = tn - s_alone1232[s] < 2.0 && tn - pinT[s] < 0.1, two = sup_house(s) || (!fMenu && g_vrTwoHandAttached && g_vrTwoHandSupport == s);   /* MPVR_FRONT_TRACE_DEV1232 */
        if ((al && tn - tl[s] > 0.05) || (two && !al && tn - tb[s] > 1.0)) { if (al) tl[s] = tn; else tb[s] = tn; float Ct[4][3]; const bool cv = rawH && rawH[s].valid; if (cv) ctrl_frame(rawH[s].pos, rawH[s].quat, nullptr, false, Ct);
            ftrace1232(s, al ? "FRONT ALONE" : "BOTH HANDS", al ? s_alone1232[s] : -1.0, al ? s_u1232[s] : 0.f, O, X, Y, Z, al ? (const float (*)[3])s_fFull[s] : nullptr, cv ? (const float (*)[3])Ct : nullptr); } }
    float swO1222[4][3]; memcpy(swO1222[0], O, 12); memcpy(swO1222[1], X, 12); memcpy(swO1222[2], Y, 12); memcpy(swO1222[3], Z, 12);   /* MPVR_SWORD_FIST_1222 */
    { static float swF[2][4][3]; if (::sword1210_hand_frame(s, O, X, Y, Z, swF[s])) { O = swF[s][0]; X = swF[s][1]; Y = swF[s][2]; Z = swF[s][3]; } }   /* MPVR_SWORD_TWO_FIX_1213: both hands fixed on the sword */
    visible[s] = true; const int o = s * 20; const float* f0 = side6[s]; const float* n0 = side6[s] + 3;
    // the hand: forward a little down along the controller's -Z, the palm inward; calibration pitch / yaw / roll and cm on top
    const float sg = s == 0 ? 1.f : -1.f; const float pi180 = 0.0174533f;
    const float* hc = hcCur[s]; const float pt = (-30.f + g_armCal[3] + hc[3]) * pi180, yw = (g_armCal[4] + hc[4]) * pi180 * sg, rl = (g_armCal[5] + hc[5]) * pi180 * sg;   // DEV406: + the hand on this weapon
    float fl[3] = {-sinf(yw) * cosf(pt), sinf(pt), -cosf(yw) * cosf(pt)}, nl[3] = {sg * cosf(rl), sinf(rl) * sg, 0.f};   // controller-local
    float f[3], n[3]; for (int k = 0; k < 3; k++) { f[k] = X[k] * fl[0] + Y[k] * fl[1] + Z[k] * fl[2]; n[k] = X[k] * nl[0] + Y[k] * nl[1] + Z[k] * nl[2]; }
    float B[9], F[9], Rh[9]; frame(f0, n0, B); frame(f, n, F); rot_between(B, F, Rh);
    float W[3]; for (int k = 0; k < 3; k++) W[k] = O[k] + 0.01f * (sg * (g_armCal[0] + hc[0]) * X[k] + (g_armCal[1] + hc[1]) * Y[k] - (g_armCal[2] + hc[2]) * Z[k]);
    if (s == 1 && ::g_rhWon1590) for (int k = 0; k < 3; k++) W[k] -= 0.01f * (::g_rhWeap1590[0] * Y[k] - ::g_rhWeap1590[1] * X[k] - ::g_rhWeap1590[2] * Z[k]);   /* MPVR_RIGHT_HAND_DEV1590: only the weapon moves, the hand stays (here the right hand's Y = the controller's x, X = its -y) */
    {   // DEV424: AUTOMATIC FINGER GRIP: the hand onto the HD weapon's grip (the weapon and the aim stay)
        const int rh = g_repHeld[s] >= 0 && g_repHeld[s] < 10 && now_s() - g_repHeldT[s] < 0.3 ? g_repHeld[s] : -1; const bool on = g_fedAuto > 0.5f && rh >= 0 && apOk[s] && apRp[s] == rh && !(!fMenu && g_vrTwoHandAttached && g_vrTwoHandSupport == s);
        for (int k = 0; k < 3; k++) { apApp[s][k] = on ? Rh[k] * apOff[s][0] + Rh[3 + k] * apOff[s][1] + Rh[6 + k] * apOff[s][2] : 0.f; W[k] += apApp[s][k]; }
    }
    { const int rh = g_repHeld[s]; double tm = -1e9; const float* M = rh >= 0 && rh < 10 ? armory_hd_matrix(rh, s, &tm) : nullptr; static double lg[2]; const double tn = now_s(); static float pW[2][3]; const float mv = fabsf(W[0] - pW[s][0]) + fabsf(W[1] - pW[s][1]) + fabsf(W[2] - pW[s][2]); memcpy(pW[s], W, 12);   /* MPVR_LR_MIRROR_DEV1591: the hand in the weapon's frame, the right one mirrored: the same numbers = the same grip */
        if (M && tn - tm < 0.1 && mv < 0.002f && tn - lg[s] > 4.0) { lg[s] = tn; float a[3][3], v[3], p[3], q[3], w2[3]; for (int i = 0; i < 3; i++) { memcpy(a[i], M + i * 4, 12); norm(a[i]); } for (int k = 0; k < 3; k++) v[k] = W[k] - M[12 + k]; for (int i = 0; i < 3; i++) { p[i] = dot(v, a[i]); q[i] = dot(f, a[i]); w2[i] = dot(n, a[i]); }
            const float m1 = s == 1 ? -1.f : 1.f; const int kk = held_key(s); LOG("MPVR_LR_MIRROR_DEV1591: %s hand %d rep %d key %d: wrist %.1f %.1f %.1f mm, fingers %.3f %.3f %.3f, palm %.3f %.3f %.3f (right mirrored)", fMenu ? "HOUSE" : "PLAY", s, rh, kk >= 0 ? fp_key1192(kk, s) : -1, m1 * p[0] * 1000.f, p[1] * 1000.f, p[2] * 1000.f, m1 * q[0], q[1], q[2], m1 * w2[0], w2[1], w2[2]); } }
    { static float pw1280[2]; static double pt1280[2]; static int pe1280[2] = {-1, -1}; const double tn = now_s(); const bool empty = g_handsModel > 1.5f && held_key(s) < 0 && !(g_repHeld[s] >= 0 && tn - g_repHeldT[s] < 0.3);   /* MPVR_PALM_1280 */
        const float dt = pt1280[s] > 0.0 ? (float)fmin(0.1, tn - pt1280[s]) : 0.f; pt1280[s] = tn; pw1280[s] = empty ? fminf(1.f, pw1280[s] + dt / 0.15f) : fmaxf(0.f, pw1280[s] - dt / 0.15f); const float* A = mbarm_get1279(s); const float w = pw1280[s];
        if (w > 0.f && (A[10] != 0.f || A[11] != 0.f || A[12] != 0.f)) { float hz[3]; { const float x = headQ[0], y = headQ[1], z = headQ[2], q = headQ[3]; hz[0] = -2 * (x * z + q * y); hz[1] = 0.f; hz[2] = -(1 - 2 * (x * x + y * y)); norm(hz); } const float hrt[3] = {-hz[2], 0.f, hz[0]};
            for (int k = 0; k < 3; k++) W[k] += 0.01f * w * (A[11] * hrt[k] + (k == 1 ? A[10] : 0.f));
            if (A[12] != 0.f) { const float an = A[12] * w * 0.0174533f * (s ? -1.f : 1.f), ca = cosf(an), sa = sinf(an); float c3[3] = {f[1] * n[2] - f[2] * n[1], f[2] * n[0] - f[0] * n[2], f[0] * n[1] - f[1] * n[0]}; for (int k = 0; k < 3; k++) n[k] = n[k] * ca + c3[k] * sa; frame(f, n, F); rot_between(B, F, Rh); } }
        if ((int)empty != pe1280[s]) { pe1280[s] = (int)empty; LOG("MPVR_PALM_1280: hand %d %s: the empty-palm calibration %s (up %.0f right %.0f turn %.0f), 0.15 s blend", s, empty ? "empty" : "holds", empty ? "on" : "off (the palm on the grip)", A[10], A[11], A[12]); } }
    if (!fMenu) { memcpy(::g_mbHand1035[s], W, 12); memcpy(::g_mbHand1035[s] + 3, f, 12); memcpy(::g_mbHand1035[s] + 6, n, 12); ::g_mbHandT1035[s] = now_s(); }   /* DEV1035: for MAX BODY */
    else maxmenu1360::hand(s, W, f, n);   /* MPVR_MAXMENU_DEV1360: Max in the menu reaches this wrist */
    const float* W0 = bone6[o + 2]; const float* E0 = bone6[o + 1]; const float* S0 = bone6[o + 0];
    // the shoulder from the head: its heading only (a level body)
    float hf[3]; { const float v[3] = {0, 0, -1}; float x = headQ[0], y = headQ[1], z = headQ[2], w = headQ[3];
        hf[0] = 2 * (x * z + w * y) * v[2]; hf[1] = 0; hf[2] = (1 - 2 * (x * x + y * y)) * v[2]; norm(hf); }
    memcpy(cHead, head, 12); memcpy(cHf, hf, 12); memcpy(g_mbHeadQ1537, headQ, 16);   /* DEV403 */
    const float hr[3] = {-hf[2], 0.f, hf[0]};   // right of the heading
    float S[3]; for (int k = 0; k < 3; k++) S[k] = head[k] + hr[k] * (s == 0 ? -1.f : 1.f) * 0.005f * g_armShoulder[0] - (k == 1 ? 0.01f * g_armShoulder[1] : 0.f) - hf[k] * 0.01f * g_armShoulder[2];
    if (s == 1) for (int k = 0; k < 3; k++) S[k] += 0.01f * (::g_rhMove1590[0] * hr[k] + (k == 1 ? ::g_rhMove1590[1] : 0.f) + ::g_rhMove1590[2] * hf[k]);   /* MPVR_RIGHT_SHOULDER_DEV1591 */
    // two-bone IK
    float L1 = 0, L2 = 0; for (int k = 0; k < 3; k++) { L1 += (E0[k] - S0[k]) * (E0[k] - S0[k]); L2 += (W0[k] - E0[k]) * (W0[k] - E0[k]); } L1 = sqrtf(L1); L2 = sqrtf(L2);
    float d[3]; for (int k = 0; k < 3; k++) d[k] = W[k] - S[k]; float dl = sqrtf(dot(d, d)); if (dl < 1e-4f) return;
    {   /* MPVR_ARM_REACH_DEV1283: the player's longest reach straightens the arm */
        static float dmx[2] = {-1.f, -1.f}; static bool ld; static double svT, lgT[2]; static bool dirty; const float full = (L1 + L2) * 0.999f;
        if (!ld) { ld = true; char p[640]; snprintf(p, sizeof p, "%s/mpvr_armreach.txt", g_root); static float shS[3] = {-999.f, -999.f, -999.f}; if (FILE* fr = fopen(p, "r")) { float a0, a1, b0 = -999.f, b1 = -999.f, b2 = -999.f; if (fscanf(fr, "%f %f %f %f %f", &a0, &a1, &b0, &b1, &b2) >= 2 && b0 == g_armShoulder[0] && b1 == g_armShoulder[1] && b2 == g_armShoulder[2]) { dmx[0] = a0; dmx[1] = a1; } fclose(fr); } shS[0] = g_armShoulder[0]; shS[1] = g_armShoulder[1]; shS[2] = g_armShoulder[2];   /* DEV1284: only with the same shoulders */ LOG("MPVR_ARM_REACH_DEV1283: longest reach loaded L %.3f R %.3f m", dmx[0], dmx[1]); }
        { static float shN[3] = {-999.f, -999.f, -999.f}; if (shN[0] == -999.f) { shN[0] = g_armShoulder[0]; shN[1] = g_armShoulder[1]; shN[2] = g_armShoulder[2]; } if (shN[0] != g_armShoulder[0] || shN[1] != g_armShoulder[1] || shN[2] != g_armShoulder[2]) { shN[0] = g_armShoulder[0]; shN[1] = g_armShoulder[1]; shN[2] = g_armShoulder[2]; dmx[0] = dmx[1] = -1.f; dirty = true; LOG("MPVR_ARM_REACH_DEV1283: the shoulder settings changed (%.0f / %.0f / %.0f cm): the longest reach measured again", g_armShoulder[0], g_armShoulder[1], g_armShoulder[2]); } }   /* DEV1284 */
        if (dmx[s] <= 0.f) dmx[s] = full * 0.92f; if (dl > dmx[s] && dl < full * 1.3f) { if (dl - dmx[s] > 0.005f) dirty = true; dmx[s] = dl; }
        const float ex = fminf(0.12f, fmaxf(0.f, full - dmx[s])); if (ex > 0.f) { for (int k = 0; k < 3; k++) { S[k] -= d[k] / dl * ex; d[k] = W[k] - S[k]; } dl = sqrtf(dot(d, d)); }
        const double tn = now_s(); if (dirty && tn - svT > 5.0) { svT = tn; dirty = false; char p[640]; snprintf(p, sizeof p, "%s/mpvr_armreach.txt", g_root); if (FILE* fw = fopen(p, "w")) { fprintf(fw, "%.4f %.4f %.1f %.1f %.1f\n", dmx[0], dmx[1], g_armShoulder[0], g_armShoulder[1], g_armShoulder[2]); fclose(fw); } }
        if (tn - lgT[s] > 3.0) { lgT[s] = tn; LOG("MPVR_ARM_REACH_DEV1283: hand %d: reach %.3f m, longest %.3f, the model's arm %.3f (upper %.3f fore %.3f), shoulder moved back %.1f cm, %s", s, dl - ex, dmx[s], full, L1, L2, ex * 100.f, dl >= full ? "STRAIGHT" : "bent"); } }
    if (dl > (L1 + L2) * 0.999f) { const float sh = dl - (L1 + L2) * 0.999f; for (int k = 0; k < 3; k++) { S[k] += d[k] / dl * sh; d[k] = W[k] - S[k]; } dl = sqrtf(dot(d, d)); }   // out of reach: the shoulder comes along
    const float reach = fminf(dl, (L1 + L2) * 0.999f), a = fminf(1.f, fmaxf(-1.f, (L1 * L1 + reach * reach - L2 * L2) / (2 * L1 * reach)));
    float dn[3] = {d[0] / dl, d[1] / dl, d[2] / dl}; const float so = s == 0 ? -0.7f : 0.7f; float pole[3] = {hr[0] * so - hf[0] * 0.3f, -1.f, hr[2] * so - hf[2] * 0.3f};   // DEV405: the elbow down, out and a little back
    { static float pSm[2][3]; static bool pHave[2]; float pd = dot(pole, dn); for (int k = 0; k < 3; k++) pole[k] -= pd * dn[k];
      if (dot(pole, pole) < 0.04f) for (int k = 0; k < 3; k++) pole[k] = hr[k] * so - hf[k] * 0.5f - dot(dn, hr) * so * dn[k];   // the arm along the pole: out and back
      norm(pole); if (pHave[s]) { for (int k = 0; k < 3; k++) pole[k] = pSm[s][k] * 0.6f + pole[k] * 0.4f; pd = dot(pole, dn); for (int k = 0; k < 3; k++) pole[k] -= pd * dn[k]; norm(pole); }
      memcpy(pSm[s], pole, 12); pHave[s] = true; }   /* DEV405: smoothed, the elbow never flips round */
    float E[3]; for (int k = 0; k < 3; k++) E[k] = S[k] + dn[k] * L1 * a + pole[k] * L1 * sqrtf(fmaxf(0.f, 1 - a * a));
    float Wr[3]; for (int k = 0; k < 3; k++) Wr[k] = S[k] + dn[k] * reach;   // (the wrist used, within reach)
    if (dl > reach) for (int k = 0; k < 3; k++) { /* out of reach: the arm points at the hand, the hand stays on the controller */ }
    // upper arm / forearm frames: the bone direction and the bend-plane normal
    float u0[3], v0[3], nb[3]; for (int k = 0; k < 3; k++) { u0[k] = E0[k] - S0[k]; v0[k] = W0[k] - E0[k]; } cross(u0, v0, nb); if (dot(nb, nb) < 1e-8f) { nb[0] = 0; nb[1] = 1; nb[2] = 0; }
    float u1[3], v1[3], nc[3]; for (int k = 0; k < 3; k++) { u1[k] = E[k] - S[k]; v1[k] = Wr[k] - E[k]; } cross(pole, dn, nc);   /* DEV405: the bend plane from the pole: no roll of the upper arm when the arm is straight */
    float Bu[9], Fu[9], Ru[9], Bf[9], Ff[9], Rf[9];
    frame(u0, nb, Bu); frame(u1, nc, Fu); rot_between(Bu, Fu, Ru);
    // the forearm twists with the hand: its normal follows the palm
    float pn[3] = {Rh[0] * n0[0] + Rh[3] * n0[1] + Rh[6] * n0[2], Rh[1] * n0[0] + Rh[4] * n0[1] + Rh[7] * n0[2], Rh[2] * n0[0] + Rh[5] * n0[1] + Rh[8] * n0[2]};
    {   // DEV445: the forearm takes half the hand's twist (as a real forearm: no thin "candy wrapper" when the hand turns), the hand the whole of it
        float Bn[9], Fn[9], Rn[9]; frame(v0, nb, Bn); frame(v1, nc, Fn); rot_between(Bn, Fn, Rn);   // the forearm turned with the elbow only
        float nr[3]; for (int k = 0; k < 3; k++) nr[k] = Rn[k] * n0[0] + Rn[3 + k] * n0[1] + Rn[6 + k] * n0[2];
        float ph[3]; for (int k = 0; k < 3; k++) ph[k] = nr[k] + pn[k]; if (dot(ph, ph) > 1e-4f) { norm(ph); memcpy(pn, ph, 12); }
    }
    frame(v0, n0, Bf); frame(v1, pn, Ff); rot_between(Bf, Ff, Rf);
    m_rigid(Ru, S0, S, D[o + 0]); m_rigid(Rf, E0, E, D[o + 1]);
    m_rigid(Rh, W0, W, D[o + 2]); memcpy(D[o + 3], D[o + 2], 64);
    const bool mbH1359 = g_handsModel > 1.5f && (!fMenu || maxmenu1360::ready());   /* MPVR_MAXMENU_DEV1360: + the menu */   /* MPVR_MAXBODY_FPSHANDS_DEV1359: MAX BODY in the game: our hands only, on his wrist */
    const bool coatOn = g_bodyCoat > 0.5f && !mbH1359;   // DEV431: in the coat the forearm stays inside its sleeve (thinner), the upper arm is not drawn
    if (g_foreThick != 100.f || g_foreLen != 100.f || coatOn) {   // DEV408: the forearm thinner / shorter, about the wrist (the hand stays on it)
        float d[3] = {W0[0] - E0[0], W0[1] - E0[1], W0[2] - E0[2]}; norm(d); const float T = g_foreThick * 0.01f * (coatOn ? 0.78f : 1.f), L = g_foreLen * 0.01f; float S3[9], Sc[16];
        for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) S3[c * 3 + r] = (c == r ? T : 0.f) + (L - T) * d[r] * d[c];
        m_rigid(S3, W0, W0, Sc); m_mul(D[o + 1], Sc, D[o + 1]);
    }
    cL1161[s][0] = L1; cL1161[s][1] = L2;   /* MPVR_HUD_NO_WRIST_1161 */
    memcpy(cS[s], S, 12); memcpy(cE[s], E, 12); memcpy(cW[s], Wr, 12); memcpy(cN[s], pn, 12); memcpy(cNc[s], nc, 12); cOk[s] = true;   /* DEV403: the coat sleeve */
    if (g_armShow > 0.5f || mbH1359) { memset(D[o + 0], 0, 64); D[o + 0][12] = E[0]; D[o + 0][13] = E[1]; D[o + 0][14] = E[2]; D[o + 0][15] = 1.f; }   /* DEV402: 1 forearms + hands: the upper arm folds into the elbow */
    else if (coatOn) { memset(D[o + 0], 0, 64); D[o + 0][12] = E[0]; D[o + 0][13] = E[1]; D[o + 0][14] = E[2]; D[o + 0][15] = 1.f; }   /* DEV431: in the coat too */
    if (g_armShow > 1.5f || mbH1359) { for (int b = 0; b < 2; b++) { memset(D[o + b], 0, 64); D[o + b][12] = W[0]; D[o + b][13] = W[1]; D[o + b][14] = W[2]; D[o + b][15] = 1.f; } }   /* DEV402: 2 hands only: both arm bones fold into the wrist */
    // the fingers: thumb (4 joints) and four fingers (3), each joint bends about its palm-ward axis
    const bool lid1277 = ::armory_case_lid_key(s) >= 0 || slide_key1527(::magsys_hand_key_mv(s));   /* MPVR_SLIDE_NO_CURL_DEV1527: on a slide too: the calibrated fingers, no trigger curl */   /* MPVR_CASE_LIDCAL_DEV1277: the hand on the case lid: its calibrated fingers, the trigger curls nothing */
    const float g = lid1277 ? 1.f : fminf(1.f, fmaxf(0.f, host_grip_value(s))), t = lid1277 ? 0.f : fminf(1.f, fmaxf(0.f, trigger)), cs = g_armCurl * 0.01f; (void)grip;   // DEV400: analogue grip
    bool sup = (!fMenu && g_vrTwoHandAttached && g_vrTwoHandSupport == s) || locked || sup_house(s) || [&]() { float t3[3]; return ::magsys_pump_off(s, t3); }(); int wk = locked ? fe.wk : sup ? held_key(1 - s) : held_key(s); if (::g_knobHold[s]) { wk = 33; sup = false; if (fpTab[33][s][0].set < 0.1f) fpTab[33][s][0] = fp_default(33, 0); } if (::wd_on1596(s)) { wk = 105; sup = false; if (fpTab[105][s][0].set < 0.1f) fpTab[105][s][0] = fpTab[33][s][0].set > 0.1f ? fpTab[33][s][0] : fp_default(105, 0); }   /* DEV808 */ int pk1192 = wk >= 0 ? fp_key1192(wk) : wk;   /* DEV1235: set again below from the final key */
    { const int fr = armory::armory_front_rp(s); if (fr >= 0) { sup = true; wk = fr == 9 || fr == 0 ? 5 :   /* DEV1235: + the manual pump (as held_key) */ fr == 1 ? 3 : fr == 3 ? 4 : fr == 4 ? 6 : fr == 5 ? 7 : fr == 6 ? 11 : fr == 7 ? 9 : fr == 8 ? 10 : 1; } }   // DEV480: carried by the front: its FOREGRIP fingers
    if (!fMenu && ::g_barrelHoldHand == s && held_key(s) >= 0) sup = true;   // DEV658: the game too   /* DEV465: + the house */   // DEV403: the foregrip / grip of that weapon
    { static double supT[2]; const double nw = now_s(); if (sup) supT[s] = nw; else if (!fMenu && nw - supT[s] < 0.6 && held_key(1 - s) >= 0 && held_key(s) < 0 && g >= 0.5f) { sup = true; wk = held_key(1 - s); } }   // DEV732: no gap in the front hand pose while the rear hand takes the grip
    if (sup && !locked && ::magsys_hand_key_mv(s) >= 0) { sup = false; wk = held_key(s); { static double lg; if (now_s() - lg > 1.0) { lg = now_s(); LOG("MPVR_MAG_SAME_DEV1213: hand %d holds a magazine / shell / charging part: its own fingers (key %d), not the front hand", s, wk); } } }   /* DEV1213: as the house (sup_house) */
    int kh1590 = sup ? (locked ? (fe.grip == 1 ? fe.gun : fe.eh) : 1 - s) : s; if (sup && !locked && (armory::armory_front_rp(s) >= 0 || (!fMenu && ::g_barrelHoldHand == s && held_key(s) >= 0))) kh1590 = s; s_khint1590 = kh1590;   /* MPVR_OWN_KEY_HAND_DEV1590: the hand whose weapon this is */
    { static int pk[2][3] = {{-9, 0, 0}, {-9, 0, 0}}; const int nk = wk >= 0 ? fp_key1192(wk, kh1590) : wk; if (pk[s][0] != wk || pk[s][1] != kh1590 || pk[s][2] != nk) { pk[s][0] = wk; pk[s][1] = kh1590; pk[s][2] = nk; LOG("MPVR_OWN_KEY_HAND_DEV1590: hand %d: weapon type %d of hand %d: own key %d%s", s, wk, kh1590, nk, sup ? " (front hand)" : ""); } }
    { const int pk0 = pk1192; pk1192 = wk >= 0 ? fp_key1192(wk, kh1590) : wk; if (pk0 != pk1192) { static double lg[2]; if (now_s() - lg[s] > 1.0) { lg[s] = now_s(); LOG("MPVR_FRONT_FINGERS_DEV1235: hand %d: the fingers of key %d (was %d before the front carry key), grip %d", s, pk1192, pk0, (int)sup); } } }   /* DEV1235: the finger table from the final key */
    const float* kc = wk >= 0 ? fcTab[own1210(wk, kh1590)] + (sup ? 5 : 0) : nullptr; float gf[5]; spring(s, g, sup ? g_fanimFore > 0.5f : g_fanimGrip > 0.5f, gf);
    int gi = sup ? 1 : 0; if (!sup && wk >= 0 && ((fe.act && fe.grip == 2 && s == fe.eh) || ((g_repHeld[s] == 1 || g_repHeld[s] == 2 || (g_repHeld[s] == 3 && ::armory_dbl_hand(s))) && now_s() - g_repHeldT[s] < 0.3 && host_thumbrest(s) && !::armory_spin_block1580(s)))) gi = 2;   /* MPVR_SPIN_TWO_HAND_OFF_DEV1580 */
    if (gi == 2 && !(fe.act && fe.grip == 2 && s == fe.eh) && fpTab[pk1192][s][2].set < 0.5f) gi = 0;   // DEV483: no SPIN pose: the grip one   // DEV481: SPIN while the thumb is on the touch rest
    const bool ed = fe.act && s == fe.eh && wk >= 0 && wk == fe.wk && gi == fe.grip && (fe.grip != 1 || fe.lock); if (ed || (wk >= 0 && fpTab[pk1192][s][gi].set > 0.5f)) for (float& v : gf) v = 1.f;   // DEV411: editing: the full grip pose   /* DEV465: a calibrated hold too */
    const FPose* fp = wk >= 0 && (fpTab[pk1192][s][gi].set > 0.5f || (ed && fpTab[pk1192][s][gi].set > 0.1f)) ? &fpTab[pk1192][s][gi] : nullptr;
    { const float pt = (wk == 24 || wk == 29) && fp ? armory_pain_thumb(s) : 0.f; static FPose pf[2]; if (pt != 0.f) { pf[s] = *fp; for (int j = 1; j < 4; j++) pf[s].jc[0][j] -= pt * 0.7f; pf[s].opp += pt * 0.4f; fp = &pf[s]; } }   // DEV630: the thumb flicks the cap, from where it is calibrated
    { static double dl[2]; if (wk >= 0 && now_s() - dl[s] > 1.0) { dl[s] = now_s(); const bool cal = wk >= 0 && fpTab[pk1192][s][gi].set > 0.5f;   // DEV482
        LOG("MPVR_FINGERS_SRC_DEV482: hand %d %s weapon key %d grip %d: %s, auto %d (fit %d rp %d), rep %d, gf %.2f", s, (g_gun[0].valid || g_gun[1].valid) ? "PLAY" : "HOUSE", wk, gi, cal ? "CALIBRATED" : "not calibrated", (int)(g_fedAuto > 0.5f), (int)apOk[s], apRp[s], g_repHeld[s], gf[1]); } }
    { const FPose* ap = gi == 0 ? auto_pose(s) : nullptr; if (ap && g_fedAuto > 0.5f && !ed && !(fp && fp->set > 0.5f)) fp = ap; }   /* DEV465: a calibrated pose wins over the fitted one in play too */   // DEV423: the fitted grip (the editor shows the hand's own pose)
    {   // DEV529: grip <-> SPIN (the thumbrest touch) eased in 0.25 s
        static float sw[2]; static double st[2]; static FPose bl[2]; const double tn = now_s(); const float dtt = st[s] > 0.0 ? fminf(0.1f, (float)(tn - st[s])) : 0.f; st[s] = tn;
        sw[s] = gi == 2 ? fminf(1.f, sw[s] + dtt / 0.25f) : fmaxf(0.f, sw[s] - dtt / 0.25f);
        if (wk >= 0 && sw[s] > 0.f && sw[s] < 1.f && !ed) { const FPose* A = fpTab[pk1192][s][0].set > 0.5f ? &fpTab[pk1192][s][0] : g_fedAuto > 0.5f ? auto_pose(s) : nullptr; const FPose* B = fpTab[pk1192][s][2].set > 0.5f ? &fpTab[pk1192][s][2] : nullptr;
            if (A && B) { const float w = sw[s] * sw[s] * (3.f - 2.f * sw[s]); const float* pa = &A->set; const float* pb = &B->set; float* po = &bl[s].set; for (size_t k = 0; k < sizeof(FPose) / sizeof(float); k++) po[k] = pa[k] + (pb[k] - pa[k]) * w; bl[s].set = 1.f; fp = &bl[s]; } }
    }
    { const float* hc1222[4] = {O, X, Y, Z}; ::sword1210_fist(s, D[o + 3], swO1222, hc1222); }   /* MPVR_SWORD_FIST_1222 */
    memcpy(D[40 + s], D[o + 3], 64);   // DEV529: the palm's thumb side rolled in about the line wrist -> index finger's base
    if (fp && fp->pc != 0.f) { const float* Wr = bone6[o + 2]; const float* Ix = bone6[o + 8]; float ax[3], v[3], m[3]; for (int k = 0; k < 3; k++) { ax[k] = Ix[k] - Wr[k]; v[k] = bone6[o + 4][k] - Wr[k]; } norm(ax); cross(ax, v, m);
        if (dot(m, n0) < 0.f) for (float& x : ax) x = -x; float Rp[16]; m_axis(ax, fp->pc * gf[0], Wr, Rp); m_mul(D[o + 3], Rp, D[40 + s]); }
    for (int fi = 1; fi < 5; fi++) { const int mb = fi == 1 ? 48 + s : 42 + s * 3 + fi - 2; memcpy(D[mb], D[o + 3], 64);   // DEV637: the root: about the point a fifth of the way from the wrist to the knuckle: bent as the finger bends, sideways, rolled
        if (fp && (fp->mc[fi][0] != 0.f || fp->mc[fi][1] != 0.f || fp->mc[fi][2] != 0.f || fp->mf[fi] != 0.f)) { const float* Wr = bone6[o + 2]; const float* F = bone6[o + 8 + (fi - 1) * 3]; float along[3], piv[3]; for (int k = 0; k < 3; k++) { along[k] = F[k] - Wr[k]; piv[k] = Wr[k] + along[k] * 0.2f; } norm(along); const float sg = s == 0 ? 1.f : -1.f; float Rm[16], Rq[16]; m_axis(F + 3, fp->mc[fi][0] * gf[fi], piv, Rm); m_axis(n0, fp->mc[fi][1] * gf[fi] * sg, piv, Rq); m_mul(Rm, Rq, Rm); m_axis(along, fp->mc[fi][2] * gf[fi] * sg, piv, Rq); m_mul(Rm, Rq, Rm); { float Tm[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; for (int k = 0; k < 3; k++) Tm[12 + k] = along[k] * fp->mf[fi] * 0.01f * gf[fi]; m_mul(Rm, Tm, Rm); } m_mul(D[o + 3], Rm, D[mb]); } }   // DEV800
    for (int fi = 0; fi < 5; fi++) {
        const int first = fi == 0 ? 4 : 8 + (fi - 1) * 3, cnt = fi == 0 ? 4 : 3;
        const int tf = 1;   /* DEV825: the index finger on the sawed-off too */ const float k = kc ? kc[fi] * 0.01f : 1.f, ang = (fi == 0 ? (0.08f + 0.35f * gf[0] * k) : fi == 1 ? (0.12f + 0.55f * gf[1] * k) : (0.12f + 1.05f * gf[fi] * k)) + (fi == tf ? 0.55f * t : 0.f);   // DEV434: the sawed-off: the middle finger pulls the trigger (the index lies along the barrels)
        float Pc[16]; memcpy(Pc, D[fi == 0 ? 40 + s : fi == 1 ? 48 + s : 42 + s * 3 + fi - 2], 64);   /* DEV529: the thumb on the palm's thumb side */ const float L = g_fingLen * 0.01f * fsz[0][fi] * 0.01f * (fp == &apP[s] ? apLen[s][fi] : 1.f) * (wk >= 0 ? (gi == 2 ? wszS : wsz)[wk][s][fi] : 1.f), Th = g_fingThick * 0.01f * (0.5f + 0.005f * fsz[0][fi]);   // DEV422: + each finger's size
        bool tbOn = false; float tbAx[3][3], tbAn[3]; int thN = 0; float thX[3][3], thA[3];   // DEV525 / DEV526
        for (int j = 0; j < cnt; j++) {
            const int b = o + first + j; float R[16];
            const float a2 = fp ? (fi == 0 ? 0.08f + gf[0] * ((fp->curl[0] + fp->jc[0][j]) * 1.1f - 0.08f) : 0.12f + gf[fi] * ((fp->curl[fi] + fp->jc[fi][j]) * 1.5f - 0.12f) + (fi == tf ? 0.55f * t : 0.f)) : ang * cs;   // DEV411: the pose of this weapon
            m_axis(bone6[b] + 3, a2 * (fi == 0 && j == 0 ? 0.3f : 1.f), bone6[b], R);
            if (j == 0) {   /* DEV414: also without a pose: the palm rounded, the thumb round the grip */   // DEV411: spread about the palm normal; the thumb: opposition about the hand's forward, twist about itself
                const float* hb = bone6[b]; float dd[3], c2[3], Rx[16]; for (int k = 0; k < 3; k++) dd[k] = bone6[b + 1][k] - hb[k]; norm(dd);
                if (fi == 0) { cross(f0, dd, c2); const float so = dot(c2, n0) > 0 ? 1.f : -1.f; const bool nb = g_thumbNoBase > 0.5f && gi == 2;   /* DEV527: SPIN only */   // DEV526: without the base: these turns at the 2nd joint
                       auto th = [&](const float* ax, float an) { if (nb) { memcpy(thX[thN], ax, 12); thA[thN++] = an; } else { m_axis(ax, an, hb, Rx); m_mul(Rx, R, R); } };
                       th(dd, (fp ? fp->rot : 0.f) * 0.8f * gf[0] * (s == 0 ? 1.f : -1.f));   /* DEV429: the twist mirrored on the right hand (the same pose as the left) */ th(f0, (fp ? fp->opp : 0.35f) * 0.9f * gf[0] * so);
                       if (fp && fp->swing != 0.f) { float lx[3], c4[3]; for (int k = 0; k < 3; k++) lx[k] = bone6[o + 8][k] - hb[k]; cross(n0, dd, c4); th(n0, fp->swing * 0.8f * gf[0] * (dot(c4, lx) > 0 ? 1.f : -1.f)); }
                       if (fp && (fp->tb[0] != 0.f || fp->tb[1] != 0.f || fp->tb[2] != 0.f)) { float lx[3], c4[3]; for (int k = 0; k < 3; k++) lx[k] = bone6[o + 8][k] - hb[k]; cross(n0, dd, c4);   // DEV525: the base, 3 axes
                           tbAn[0] = fp->tb[0] * gf[0] * (dot(c4, lx) > 0 ? 1.f : -1.f); tbAn[1] = fp->tb[1] * gf[0] * so; tbAn[2] = fp->tb[2] * gf[0] * (s == 0 ? 1.f : -1.f); memcpy(tbAx[0], n0, 12); memcpy(tbAx[1], f0, 12); memcpy(tbAx[2], dd, 12);
                           for (int q = 0; q < 3; q++) { float Rb[16]; m_axis(tbAx[q], tbAn[q], hb, Rb); m_mul(Rb, R, R); } tbOn = true; } }   // DEV419: the thumb's base swings across the palm round the grip
                else { const float* mk = bone6[o + (fi == 2 ? 8 : 11)]; float lat[3]; for (int k = 0; k < 3; k++) lat[k] = hb[k] - mk[k]; cross(n0, dd, c2); const float sp = dot(c2, lat) > 0 ? 1.f : -1.f; m_axis(n0, (fp ? fp->spread[fi] : 0.f) * 0.44f * gf[fi] * sp, hb, Rx); m_mul(Rx, R, R);
                       float lc[3], c3[3]; for (int k = 0; k < 3; k++) lc[k] = hb[k] - bone6[o + 11][k]; cross(f0, n0, c3); const float sc = dot(c3, lc) > 0 ? -1.f : 1.f;   // DEV414: the cup: the outer fingers roll in towards the palm's middle
                       m_axis(f0, (fp ? fp->cup + fp->jc[fi][3] : 0.6f) * fminf(0.6f, 0.25f * sqrtf(dot(lc, lc)) / 0.02f) * gf[fi] * sc, hb, Rx); m_mul(Rx, R, R); }
            }
            if (fi == 0 && j == 1 && tbOn) for (int q = 2; q >= 0; q--) { float Rb[16]; m_axis(tbAx[q], -tbAn[q], bone6[b], Rb); m_mul(Rb, R, R); }
            if (fi == 0 && j == 1 && fp && (fp->tt != 0.f || fp->tt2 != 0.f || fp->tt3 != 0.f)) { float ta[3], c2[3], c4[3], lx[3]; for (int k = 0; k < 3; k++) { ta[k] = bone6[b + 1][k] - bone6[b][k]; lx[k] = bone6[o + 8][k] - bone6[b][k]; } norm(ta);   // DEV530 / DEV531: the thumb itself, 3 axes (the base stays)
                cross(f0, ta, c2); cross(n0, ta, c4); float Rb[16];
                m_axis(ta, fp->tt * gf[0] * (s == 0 ? 1.f : -1.f), bone6[b], Rb); m_mul(Rb, R, R);
                m_axis(n0, fp->tt2 * gf[0] * (dot(c4, lx) > 0 ? 1.f : -1.f), bone6[b], Rb); m_mul(Rb, R, R);
                m_axis(f0, fp->tt3 * gf[0] * (dot(c2, n0) > 0 ? 1.f : -1.f), bone6[b], Rb); m_mul(Rb, R, R); }
            if (fi == 0 && j == 1) for (int q = 0; q < thN; q++) { float Rb[16]; m_axis(thX[q], thA[q], bone6[b], Rb); m_mul(Rb, R, R); }   // DEV526: the thumb turns about its 2nd joint   // DEV525: the rest of the thumb turned back (only the base moves)
            if (fi > 0 && fp && fp->fr[fi][j] != 0.f) { float ta[3]; for (int k = 0; k < 3; k++) ta[k] = j < cnt - 1 ? bone6[b + 1][k] - bone6[b][k] : bone6[b][k] - bone6[b - 1][k]; norm(ta); float Rb[16]; m_axis(ta, fp->fr[fi][j] * gf[fi] * (s == 0 ? 1.f : -1.f), bone6[b], Rb); m_mul(Rb, R, R); }   // DEV538
            if (fi == 0 && j >= 1 && fp && fp->thr[j] != 0.f) { float ta[3]; for (int k = 0; k < 3; k++) ta[k] = j < cnt - 1 ? bone6[b + 1][k] - bone6[b][k] : bone6[b][k] - bone6[b - 1][k]; norm(ta); float Rb[16]; m_axis(ta, fp->thr[j] * gf[0] * (s == 0 ? 1.f : -1.f), bone6[b], Rb); m_mul(Rb, R, R); }   // DEV535: this joint's own turn
            if (j > 0) { float Tt[16]; m_id(Tt); for (int k = 0; k < 3; k++) Tt[12 + k] = (L - 1.f) * (bone6[b][k] - bone6[b - 1][k]); m_mul(Pc, Tt, Pc); }   // DEV404: the joint moves with the shorter / longer bone before it
            if (fp && fp->jf[fi][j] != 0.f) { float Tt[16], ta[3]; m_id(Tt); for (int k = 0; k < 3; k++) ta[k] = j < cnt - 1 ? bone6[b + 1][k] - bone6[b][k] : bone6[b][k] - bone6[b - 1][k]; norm(ta); for (int k = 0; k < 3; k++) Tt[12 + k] = ta[k] * fp->jf[fi][j] * 0.01f * gf[fi]; m_mul(Pc, Tt, Pc); }   // DEV804: this joint and the rest of the finger, straight along its bone
            m_mul(Pc, R, Pc);
            float d[3]; for (int k = 0; k < 3; k++) d[k] = j < cnt - 1 ? bone6[b + 1][k] - bone6[b][k] : bone6[b][k] - bone6[b - 1][k]; norm(d);
            float S3[9]; for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) S3[c * 3 + r] = (c == r ? Th : 0.f) + (L - Th) * d[r] * d[c];   // DEV404: length along the bone, thickness across
            float Sc[16]; m_rigid(S3, bone6[b], bone6[b], Sc); m_mul(Pc, Sc, D[b]);
        }
    }
    spin_finger1339(s);   /* MPVR_SPIN_FINGER_DEV1339 */
}
static void hide(int s) { hc_update(s); visible[s] = false; cOk[s] = false; for (int b = s * 20; b < s * 20 + 20; b++) { memset(D[b], 0, 64); D[b][15] = 1.f; } }   // all of that arm collapses to a point (not drawn)
// DEV403 MPVR_COAT_DEV403: VR BODY > COAT: the leather trench coat (<root>/ragnarock/coat_<512|1024|2048>.mpcoat, tools_ragnarock/coat_import.py): the torso
// hangs from the shoulders (the head's heading), each sleeve follows that arm's upper arm / forearm down to the wrist (stretched along the bone
// to the arm's length); normal map + roughness: diffuse, a leather highlight and a rim; nothing within 13 cm of the eye is drawn (the collar)
static GLuint kProg, kVao, kVbo, kIbo, kTex[2]; static int kIdx, kQ = -1; static bool kBad; static float kSk[18]; static GLint kVP, kC, kCol, kNrm, kEye;
static bool coat_ready() {
    if (kBad) return false; const int q = std::max(0, std::min(3, (int)(g_remTexQ + 0.5f))), sz = q == 0 ? 512 : q == 1 ? 1024 : 2048;
    if (sz == kQ) return kIdx > 0;
    kQ = sz; char p[600]; snprintf(p, sizeof p, "%s/ragnarock/coat_%d.mpcoat", g_root, sz); FILE* f = fopen(p, "rb"); char mg[8]; uint32_t h[4];
    if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPCOAT02", 8) || fread(h, 4, 4, f) != 4 || !h[0] || h[0] > 100000 || h[2] > 4096) { if (f) fclose(f); kBad = true; LOG("MPVR_COAT_DEV403: %s missing or damaged", p); return false; }
    std::vector<uint8_t> vb((size_t)h[0] * 56); std::vector<uint32_t> ib(h[1]); std::vector<uint8_t> tc((size_t)h[2] * h[3] * 4), tn(tc.size());
    const bool ok = fread(kSk, 4, 18, f) == 18 && fread(vb.data(), 1, vb.size(), f) == vb.size() && fread(ib.data(), 4, h[1], f) == h[1] && fread(tc.data(), 1, tc.size(), f) == tc.size() && fread(tn.data(), 1, tn.size(), f) == tn.size();
    fclose(f); if (!ok) { kBad = true; return false; }
    if (!kProg) {
        const char* vs = "#version 300 es\nlayout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aT; layout(location=3) in vec2 aU; layout(location=4) in vec4 aJ; layout(location=5) in vec4 aW;\n"
                         "uniform mat4 uVP; uniform mat4 uC[7]; out vec2 vU; out vec3 vN; out vec4 vT; out vec3 vP;\n"
                         "void main(){ mat4 S = uC[int(aJ.x)]*aW.x + uC[int(aJ.y)]*aW.y + uC[int(aJ.z)]*aW.z + uC[int(aJ.w)]*aW.w; vec4 p = S*vec4(aP,1.0); vP=p.xyz; vU=aU;\n"
                         " vN=mat3(S)*aN; vT=vec4(mat3(S)*aT.xyz,aT.w); gl_Position=uVP*p; }";
        const char* fs = "#version 300 es\nprecision mediump float; in vec2 vU; in vec3 vN; in vec4 vT; in vec3 vP; uniform sampler2D uCol; uniform sampler2D uNrm; uniform vec3 uEye; out vec4 o;\n"
                         "void main(){ if(distance(vP,uEye)<0.13) discard; vec3 n=normalize(vN); vec3 t=normalize(vT.xyz-n*dot(n,vT.xyz)); vec3 b=cross(n,t)*vT.w; vec4 m=texture(uNrm,vU);\n"
                         " vec3 N=normalize(mat3(t,b,n)*(m.xyz*2.0-1.0)); vec3 V=normalize(uEye-vP); vec3 L=normalize(vec3(-0.3,0.8,0.4));\n"
                         " if(!gl_FrontFacing){ o=vec4(vec3(0.035,0.032,0.03)*(0.6+0.4*max(dot(-n,L),0.0)),1.0); return; }\n"   /* DEV405: the inside filled: a dark shirt, not a hollow shell */
                         " if(dot(N,V)<0.0) N=-N; vec3 H=normalize(L+V);\n"
                         " float r=m.a; float sp=pow(max(dot(N,H),0.0),mix(90.0,10.0,r))*(1.0-r)*0.55; float rim=pow(1.0-max(dot(N,V),0.0),4.0)*0.12;\n"
                         " vec3 c=texture(uCol,vU).rgb; o=vec4(c*(0.35+0.65*max(dot(N,L),0.0))+vec3(sp+rim),1.0); }";
        auto sh = [](GLenum t, const char* s) { GLuint x = glCreateShader(t); glShaderSource(x, 1, &s, nullptr); glCompileShader(x); return x; };
        GLuint a = sh(GL_VERTEX_SHADER, vs), b = sh(GL_FRAGMENT_SHADER, fs); kProg = glCreateProgram(); glAttachShader(kProg, a); glAttachShader(kProg, b); glLinkProgram(kProg); glDeleteShader(a); glDeleteShader(b);
        GLint lk = 0; glGetProgramiv(kProg, GL_LINK_STATUS, &lk); if (!lk) { LOG("MPVR_COAT_DEV403: shader failed"); glDeleteProgram(kProg); kProg = 0; kBad = true; return false; }
        kVP = glGetUniformLocation(kProg, "uVP"); kC = glGetUniformLocation(kProg, "uC"); kCol = glGetUniformLocation(kProg, "uCol"); kNrm = glGetUniformLocation(kProg, "uNrm"); kEye = glGetUniformLocation(kProg, "uEye");
    }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    if (!kVao) { glGenVertexArrays(1, &kVao); glGenBuffers(1, &kVbo); glGenBuffers(1, &kIbo); glGenTextures(2, kTex); }
    glBindVertexArray(kVao); glBindBuffer(GL_ARRAY_BUFFER, kVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)vb.size(), vb.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 56, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 56, (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 56, (void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 56, (void*)40);
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_FALSE, 56, (void*)48); glEnableVertexAttribArray(5); glVertexAttribPointer(5, 4, GL_UNSIGNED_BYTE, GL_TRUE, 56, (void*)52);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, kIbo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)ib.size() * 4, ib.data(), GL_STATIC_DRAW);
    for (int i = 0; i < 2; i++) {
        glBindTexture(GL_TEXTURE_2D, kTex[i]); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, i ? tn.data() : tc.data()); glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); glBindTexture(GL_TEXTURE_2D, pTex);
    kIdx = (int)h[1]; LOG("MPVR_COAT_DEV403: %s loaded, %u triangles", p, h[1] / 3); return true;
}
static void coat_seg(const float* a0, const float* b0, const float* n0, const float* a1, const float* b1, const float* n1, float k, float* m, bool stretch = false) {   // DEV409: rigid along the bone (a sleeve keeps its length)   // bind bone a0..b0 -> a1..b1, scaled along it, k across
    float u0[3], u1[3]; for (int i = 0; i < 3; i++) { u0[i] = b0[i] - a0[i]; u1[i] = b1[i] - a1[i]; }
    const float l0 = sqrtf(dot(u0, u0)), l1 = sqrtf(dot(u1, u1)); float B[9], F[9], Rr[9]; frame(u0, n0, B); frame(u1, n1, F);
    const float th = k * g_coatThick * 0.01f; for (int i = 0; i < 3; i++) { F[i] *= stretch && l0 > 1e-4f ? l1 / l0 : 1.f; F[3 + i] *= th; F[6 + i] *= th; }   // DEV404: SLEEVE THICKNESS
    rot_between(B, F, Rr); m_rigid(Rr, a0, a1, m);
}
static void coat_draw(const float* vp, const float* eye) {
    if (g_bodyCoat < 0.5f || !coat_ready() || (g_handsModel > 1.5f && (!fMenu || maxmenu1360::ready()))) return;   /* MPVR_MAXBODY_FPSHANDS_DEV1359: no sleeve on his hands */
    float C[7][16]; const float* hf = cHf; const float hr[3] = {-hf[2], 0.f, hf[0]};
    float Sn[2][3]; for (int s = 0; s < 2; s++) for (int k = 0; k < 3; k++) Sn[s][k] = cHead[k] + hr[k] * (s == 0 ? -1.f : 1.f) * 0.005f * g_armShoulder[0] - (k == 1 ? 0.01f * g_armShoulder[1] : 0.f) - hf[k] * 0.01f * g_armShoulder[2];
    for (int k = 0; k < 3; k++) Sn[1][k] += 0.01f * (::g_rhMove1590[0] * hr[k] + (k == 1 ? ::g_rhMove1590[1] : 0.f) + ::g_rhMove1590[2] * hf[k]);   /* MPVR_RIGHT_SHOULDER_DEV1591 */
    const float* bS[2] = {kSk, kSk + 9}; float bm[3], mid[3]; for (int k = 0; k < 3; k++) { bm[k] = 0.5f * (bS[0][k] + bS[1][k]); mid[k] = 0.5f * (Sn[0][k] + Sn[1][k]); }
    float bw = 0, rw = 0; for (int k = 0; k < 3; k++) { bw += (bS[1][k] - bS[0][k]) * (bS[1][k] - bS[0][k]); rw += (Sn[1][k] - Sn[0][k]) * (Sn[1][k] - Sn[0][k]); }
    const float k = bw > 1e-6f ? sqrtf(rw / bw) : 1.f; const float kb = k * g_coatBody * 0.01f, Rt[9] = {hr[0] * kb * g_coatShW * 0.01f, 0, hr[2] * kb * g_coatShW * 0.01f, 0, k, 0, -hf[0] * kb, 0, -hf[2] * kb};   // DEV405: the body thinner / thicker (width and depth)
    for (int i = 0; i < 3; i++) mid[i] += -hf[i] * 0.01f * g_coatBack + (i == 1 ? 0.01f * g_coatUp : 0.f);   // DEV407: the body moved back / up
    m_rigid(Rt, bm, mid, C[0]);
    static float sBlend[2]; static double sbT; { const double n = fnow(); const float dt = sbT > 0 ? fminf(0.1f, (float)(n - sbT)) : 0.f; sbT = n; for (int i = 0; i < 2; i++) sBlend[i] += ((held_key(i) >= 0 ? 1.f : 0.f) - sBlend[i]) * fminf(1.f, dt * 8.f); }   // DEV443: the sleeve WITH WEAPON place eased in / out
    for (int s = 0; s < 2; s++) {
        float* Mu = C[1 + 2 * s]; float* Mf = C[2 + 2 * s];
        if (!cOk[s]) { memcpy(Mu, C[0], 64); memcpy(Mf, C[0], 64); memcpy(C[5 + s], C[0], 64); continue; }
        const float* S0 = kSk + 9 * s; const float* E0 = S0 + 3; const float* W0 = S0 + 6; const float fw[3] = {0, 0, -1}, in[3] = {s == 0 ? 1.f : -1.f, 0, 0};
        float u0[3], v0[3], nb[3], u1[3], v1[3], nc[3]; for (int i = 0; i < 3; i++) { u0[i] = E0[i] - S0[i]; u1[i] = cE[s][i] - cS[s][i]; v1[i] = cW[s][i] - cE[s][i]; }
        cross(u0, fw, nb); memcpy(nc, cNc[s], 12); (void)v0;
        coat_seg(S0, E0, nb, cS[s], cE[s], nc, k, Mu); coat_seg(W0, E0, in, cW[s], cE[s], cN[s], k, Mf);   // DEV409: the forearm sleeve hangs from the wrist (the cuff stays on it)
        {   // DEV409: the shoulder half way between the torso and the upper arm (direction and bend plane)
            float t[3], tn[3], h[3], hn[3], b1[3], un[3] = {u1[0], u1[1], u1[2]}; norm(un);
            for (int i = 0; i < 3; i++) { t[i] = Rt[i] * u0[0] + Rt[3 + i] * u0[1] + Rt[6 + i] * u0[2]; tn[i] = Rt[i] * nb[0] + Rt[3 + i] * nb[1] + Rt[6 + i] * nb[2]; }
            norm(t); norm(tn); float ncn[3] = {nc[0], nc[1], nc[2]}; norm(ncn); for (int i = 0; i < 3; i++) { h[i] = t[i] + un[i]; hn[i] = tn[i] + ncn[i]; }
            if (dot(h, h) < 1e-6f) memcpy(h, un, 12); norm(h); if (dot(hn, hn) < 1e-6f) memcpy(hn, ncn, 12);
            for (int i = 0; i < 3; i++) b1[i] = cS[s][i] + h[i]; coat_seg(S0, E0, nb, cS[s], b1, hn, k * g_coatTop * 0.01f, C[5 + s]);   /* DEV454: SLEEVE TOP WIDTH */
        }
        for (int i = 0; i < 3; i++) { const float bw = sBlend[s], so[2] = {g_sleeveOff[0] + (g_sleeveOffW[0] - g_sleeveOff[0]) * bw, g_sleeveOff[1] + (g_sleeveOffW[1] - g_sleeveOff[1]) * bw}; const float d = 0.01f * (so[0] * hr[i] * (s == 0 ? -1.f : 1.f) + (i == 1 ? so[1] : 0.f));   /* DEV443: eased over a quarter second */   /* DEV431: its own place with a weapon */ Mu[12 + i] += d; Mf[12 + i] += d; C[5 + s][12 + i] += d; }   // DEV430: the sleeve moved out / up
    }
    GLint p1; glActiveTexture(GL_TEXTURE1); glGetIntegerv(GL_TEXTURE_BINDING_2D, &p1); glBindTexture(GL_TEXTURE_2D, kTex[1]); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, kTex[0]);
    glUseProgram(kProg); glUniformMatrix4fv(kVP, 1, GL_FALSE, vp); glUniformMatrix4fv(kC, 7, GL_FALSE, &C[0][0]); glUniform1i(kCol, 0); glUniform1i(kNrm, 1); glUniform3f(kEye, eye[0], eye[1], eye[2]);
    glBindVertexArray(kVao); glDrawElements(GL_TRIANGLES, kIdx, GL_UNSIGNED_INT, nullptr);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, (GLuint)p1); glActiveTexture(GL_TEXTURE0);
}
// DEV433 MPVR_FPS_WATCH_DEV433: the watch (built for the original left hand, in its controller frame) carried by the FPS hand: its place relative to
// the FPS left hand as it would sit uncalibrated with its wrist on the original hand's wrist (6.7 cm behind the hand's origin), then the FPS hand's
// real matrix (calibration, the grip move); the right hand mirrors it; WATCH X / Y / Z move it in the hand's own frame.
static bool watch_place(const float* X, const float* Y, const float* Z, const float* O, float* m9, float* t3) {
    const int side = g_watchFps < 0.5f ? -1 : g_watchFps < 1.5f ? 0 : 1; if (side < 0 || !visible[side]) return false;
    const float pt = -30.f * 0.0174533f, fl[3] = {0.f, sinf(pt), -cosf(pt)}, nl[3] = {1.f, 0.f, 0.f}; float f[3], n[3], W[3];
    for (int k = 0; k < 3; k++) { f[k] = X[k] * fl[0] + Y[k] * fl[1] + Z[k] * fl[2]; n[k] = X[k] * nl[0] + Y[k] * nl[1] + Z[k] * nl[2]; W[k] = O[k] + 0.0669f * Z[k]; }
    float B[9], F[9], R0[9]; frame(side6[0], side6[0] + 3, B); frame(f, n, F); rot_between(B, F, R0);
    const float* src[3] = {X, Y, Z}; float ax[3][3], org[3];
    for (int r = 0; r < 3; r++) { for (int i = 0; i < 3; i++) ax[i][r] = R0[r * 3] * src[i][0] + R0[r * 3 + 1] * src[i][1] + R0[r * 3 + 2] * src[i][2];
        org[r] = R0[r * 3] * (O[0] - W[0]) + R0[r * 3 + 1] * (O[1] - W[1]) + R0[r * 3 + 2] * (O[2] - W[2]) + bone6[2][r] + 0.01f * g_watchOff[r]; }
    if (side == 1) { for (int i = 0; i < 3; i++) ax[i][0] = -ax[i][0]; org[0] = -org[0]; }   // the right hand: mirrored
    const float* Dh = D[side * 20 + 2];
    for (int r = 0; r < 3; r++) { for (int i = 0; i < 3; i++) m9[i * 3 + r] = Dh[r] * ax[i][0] + Dh[4 + r] * ax[i][1] + Dh[8 + r] * ax[i][2];
        t3[r] = Dh[r] * org[0] + Dh[4 + r] * org[1] + Dh[8 + r] * org[2] + Dh[12 + r]; }
    return true;
}
/* DEV1041: STEREO TEST CUBES */
static void cubes1041(const HostStereoEye& e, const HostHand* hands, float depthA, float depthB) {
    if (::g_mbCubes < 0.5f) return; static GLuint pr, va, vb; static GLint uV, uC;
    if (!pr) { static const char* vs = "#version 300 es\nlayout(location=0) in vec3 aP; uniform mat4 uV; void main(){ gl_Position = uV * vec4(aP, 1.0); }"; static const char* fs = "#version 300 es\nprecision mediump float; uniform vec4 uC; out vec4 o; void main(){ o = uC; }"; GLuint a = glCreateShader(GL_VERTEX_SHADER), b = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(a, 1, &vs, nullptr); glCompileShader(a); glShaderSource(b, 1, &fs, nullptr); glCompileShader(b); pr = glCreateProgram(); glAttachShader(pr, a); glAttachShader(pr, b); glLinkProgram(pr); GLint ok = 0; glGetProgramiv(pr, GL_LINK_STATUS, &ok); LOG("MPVR_STEREO_DEV1041: cube shader %d", ok); uV = glGetUniformLocation(pr, "uV"); uC = glGetUniformLocation(pr, "uC"); glGenVertexArrays(1, &va); glGenBuffers(1, &vb); }
    const Quat q = {e.quat[0], e.quat[1], e.quat[2], e.quat[3]}; float rr[3][3]; for (int a = 0; a < 3; a++) { const float ax[3] = {a == 0 ? 1.f : 0.f, a == 1 ? 1.f : 0.f, a == 2 ? 1.f : 0.f}; qrot(q, ax, rr[a]); }
    float view[16] = {0}; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) view[j * 4 + i] = rr[i][j]; for (int i = 0; i < 3; i++) view[12 + i] = -(rr[i][0] * e.pos[0] + rr[i][1] * e.pos[1] + rr[i][2] * e.pos[2]); view[15] = 1.f;
    float proj[16] = {0}; proj[0] = 1.f / e.tanX; proj[5] = 1.f / e.tanY; proj[10] = -depthA; proj[11] = -1.f; proj[14] = depthB; float vp[16]; m_mul(proj, view, vp);
    GLint pProg, pVao, pBuf; glGetIntegerv(GL_CURRENT_PROGRAM, &pProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pBuf); const GLboolean dep = glIsEnabled(GL_DEPTH_TEST), cul = glIsEnabled(GL_CULL_FACE), ble = glIsEnabled(GL_BLEND); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glUseProgram(pr); glBindVertexArray(va); glBindBuffer(GL_ARRAY_BUFFER, vb); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, nullptr);
    auto solid = [&](const float* p, float h, float r, float g, float b, const float* m) { static const signed char T[36] = {0,1,3,0,3,2, 4,6,7,4,7,5, 0,4,5,0,5,1, 2,3,7,2,7,6, 0,2,6,0,6,4, 1,5,7,1,7,3}; float v[108]; for (int i = 0; i < 36; i++) { const int c = T[i]; v[i * 3] = p[0] + ((c & 4) ? h : -h); v[i * 3 + 1] = p[1] + ((c & 2) ? h : -h); v[i * 3 + 2] = p[2] + ((c & 1) ? h : -h); } glBufferData(GL_ARRAY_BUFFER, sizeof v, v, GL_DYNAMIC_DRAW); glUniformMatrix4fv(uV, 1, GL_FALSE, m); glUniform4f(uC, r, g, b, 1.f); glDrawArrays(GL_TRIANGLES, 0, 36); };
    auto wire = [&](const float* p, float h, float r, float g, float b, const float* m) { static const signed char E[24] = {0,1, 1,3, 3,2, 2,0, 4,5, 5,7, 7,6, 6,4, 0,4, 1,5, 2,6, 3,7}; float v[72]; for (int i = 0; i < 24; i++) { const int c = E[i]; v[i * 3] = p[0] + ((c & 4) ? h : -h); v[i * 3 + 1] = p[1] + ((c & 2) ? h : -h); v[i * 3 + 2] = p[2] + ((c & 1) ? h : -h); } glBufferData(GL_ARRAY_BUFFER, sizeof v, v, GL_DYNAMIC_DRAW); glUniformMatrix4fv(uV, 1, GL_FALSE, m); glUniform4f(uC, r, g, b, 1.f); glDrawArrays(GL_LINES, 0, 24); };
    static double tl; const double tn = now_s(); static int logEyes; if (tn - tl > 3.0) { tl = tn; logEyes = 4; }
    for (int s = 0; s < 2; s++) { if (!hands[s].valid) continue; solid(hands[s].pos, 0.02f, 0.1f, 1.f, 0.1f, vp); const float* W = ::g_mbLatch1041[s]; solid(W, 0.012f, 1.f, 1.f, 0.1f, vp); float b[3], c[3]; ::maxbody_points1041(s, W, b, c); wire(b, 0.03f, 0.2f, 0.4f, 1.f, proj); wire(c, 0.04f, 1.f, 0.15f, 0.1f, proj);
        if (logEyes > 0) { logEyes--; float a[3]; for (int i = 0; i < 3; i++) a[i] = view[i] * W[0] + view[4 + i] * W[1] + view[8 + i] * W[2] + view[12 + i]; LOG("MPVR_STEREO_DEV1041: eye at %.3f %.3f %.3f tan %.3f %.3f hand %d wrist in eye %.3f %.3f %.3f, camera path off by %.1f %.1f %.1f cm, Max's hand off by %.1f %.1f %.1f cm", e.pos[0], e.pos[1], e.pos[2], e.tanX, e.tanY, s, a[0], a[1], a[2], (b[0] - a[0]) * 100.f, (b[1] - a[1]) * 100.f, (b[2] - a[2]) * 100.f, (c[0] - a[0]) * 100.f, (c[1] - a[1]) * 100.f, (c[2] - a[2]) * 100.f); } }
    glBindBuffer(GL_ARRAY_BUFFER, pBuf); glBindVertexArray(pVao); glUseProgram(pProg); (dep ? glEnable : glDisable)(GL_DEPTH_TEST); (cul ? glEnable : glDisable)(GL_CULL_FACE); (ble ? glEnable : glDisable)(GL_BLEND);
}
static void draw(const HostStereoEye& e, float depthA, float depthB) {
    if (!active() || (!visible[0] && !visible[1])) return;
    if (g_handsModel > 1.5f && !fMenu) { static double tl; if (now_s() - tl > 10.0) { tl = now_s(); LOG("MPVR_MAXBODY_FPSHANDS_DEV1359: MAX BODY: our hands (fingers, finger calibration) drawn on Max's wrists, his own hands folded"); } }   /* DEV1035 -> DEV1359: Max's own arms, our hands */
    const Quat q = {e.quat[0], e.quat[1], e.quat[2], e.quat[3]}; float rr[3][3];
    for (int a = 0; a < 3; a++) { const float ax[3] = {a == 0 ? 1.f : 0.f, a == 1 ? 1.f : 0.f, a == 2 ? 1.f : 0.f}; qrot(q, ax, rr[a]); }
    float view[16] = {0}; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) view[j * 4 + i] = rr[i][j];
    for (int i = 0; i < 3; i++) view[12 + i] = -(rr[i][0] * e.pos[0] + rr[i][1] * e.pos[1] + rr[i][2] * e.pos[2]); view[15] = 1.f;
    float proj[16] = {0}; proj[0] = 1.f / e.tanX; proj[5] = 1.f / e.tanY; proj[10] = -depthA; proj[11] = -1.f; proj[14] = depthB;
    float vp[16]; m_mul(proj, view, vp);
    GLint pProg, pVao, pTex; glGetIntegerv(GL_CURRENT_PROGRAM, &pProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    const GLboolean cull = glIsEnabled(GL_CULL_FACE); glDisable(GL_CULL_FACE);
    if (fMenu && maxmenu1360::ready()) maxmenu1360::draw(vp, cHead, cHf);   /* MPVR_MAXMENU_DEV1360: Max's body under our hands */
    glUseProgram(prog); glUniformMatrix4fv(uVP, 1, GL_FALSE, vp); glUniformMatrix4fv(uB, 50, GL_FALSE, &D[0][0]); glUniform1i(uTex, 0); { const int a0 = fe.act ? fe.eh * 20 + (fe.fin == 0 || fe.mode == 2 ? 4 : 8 + (fe.fin - 1) * 3) : -10; const bool one = fe.act && fe.mode != 2 && !fe.wmode && !fe.hmode, bs = one && fe.fin == 0 && fe.seg == 4;   // DEV528: the joint edited
        const int a = one ? a0 + (bs ? 0 : fe.fin > 0 && fe.seg >= 3 ? fe.seg - 3 : fe.seg >= 7 ? fe.seg - 6 : fe.seg) : a0;   /* DEV538 */ glUniform2f(uSel, (float)(bs ? a - 1 : a), fe.act ? (float)(one ? a : a0 + (fe.fin == 0 || fe.mode == 2 ? 3 : 2)) : -20.f); if (one && fe.fin == 0 && fe.seg == 5) glUniform2f(uSel, (float)(40 + fe.eh), (float)(40 + fe.eh)); if (one && fe.fin == 0 && fe.seg == 6) glUniform2f(uSel, (float)(a0 + 1), (float)(a0 + 3)); if (one && fe.fin > 0 && fe.seg == 6) { const float mbs = (float)(fe.fin == 1 ? 48 + fe.eh : 42 + fe.eh * 3 + fe.fin - 2); glUniform2f(uSel, mbs, mbs); } }   /* DEV529 */   // DEV411: the finger edited glows
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex); glBindVertexArray(vao); glDrawElements(GL_TRIANGLES, nIdx, GL_UNSIGNED_INT, nullptr);
    coat_draw(vp, e.pos);   // DEV403
    { static const float* lastVp; static float lastV0; s_dmEye0 = lastVp != vp || lastV0 != vp[12]; if (s_dmEye0) { lastVp = vp; lastV0 = vp[12]; } dm_disp_draw(vp); }   // DEV649
    hud_draw(vp);   // DEV411
    glBindVertexArray(pVao); glBindTexture(GL_TEXTURE_2D, pTex); glUseProgram(pProg); if (cull) glEnable(GL_CULL_FACE);
}
static bool last_frame(int h, float (*F)[3]) { if (h < 0 || h > 1 || !lastOk[h]) return false; memcpy(F, lastF[h], 48); return true; }   // DEV658
bool armbase1161(int s, float* S, float* hf, float* L) { if (s < 0 || s > 1 || !cOk[s] || cL1161[s][0] < 0.05f || cL1161[s][1] < 0.05f) return false; memcpy(S, cS[s], 12); memcpy(hf, cHf, 12); L[0] = cL1161[s][0]; L[1] = cL1161[s][1]; return true; }   /* MPVR_HUD_NO_WRIST_1161 */
bool sleeve1165(int s, float* E, float* W, float* N, float* kk, int* kind) {   /* MPVR_HUD_PATCH_1165: the sleeve that is drawn: 1 Max's own, 0 the FPS one */
    *kk = 1.f; *kind = 0; if (s < 0 || s > 1) return false;
    if (g_handsModel > 1.5f && ::g_mbShow < 2.5f) { bool ok = false; const int g = fMenu ? 0 : 1; if (fMenu && cOk[s]) ok = maxmenu1360::prepose1165(cHead, cHf); else if (!fMenu) ok = true;
        if (ok && now_s() - ::g_slvT1165[g][s] < 0.3) { const float* o = ::g_slv1165[g][s]; memcpy(E, o, 12); memcpy(W, o + 3, 12); memcpy(N, o + 6, 12); *kk = o[9]; *kind = 1; return true; } }
    if (g_handsModel > 1.5f && ::g_mbShow < 2.5f && (!fMenu || maxmenu1360::ready())) {   /* MPVR_HUD_PLACE_1167: Max's sleeve is expected but not posed (a load, a scene): hidden, never elsewhere; 2 s without it = the FPS sleeve */
        const double tn = now_s(); static double t0[2], last[2]; if (tn - last[s] > 0.5) t0[s] = tn; last[s] = tn; if (tn - t0[s] < 2.0) { *kind = -1; return false; } }
    if (!cOk[s]) return false; memcpy(E, cE[s], 12); memcpy(W, cW[s], 12); memcpy(N, cN[s], 12); return true; }
bool forearm1140(int s, float* E, float* W, float* N) { if (s < 0 || s > 1 || !cOk[s]) return false; memcpy(E, cE[s], 12); memcpy(W, cW[s], 12); memcpy(N, cN[s], 12); return true; }   /* MPVR_WRIST_ANCHOR_1140 */
}   // namespace fpsarms
#include "hand_colliders1306.h"   /* MPVR_JOLT_1306: the same code as the PC PHYSICS LAB */
static float s_bc1306[40][7]; static bool s_bcOk1306;
static_assert(sizeof(hc1306::V) == sizeof(fpsarms::HgV1303), "the hand vertex layout");
extern "C" int fpsarms_palm_bind1306(int s, float* out, int maxN) {   /* MPVR_JOLT_1306: the palm's vertices (bind space = the palm body's own frame) */
    using namespace fpsarms; if (s_hg1303.empty()) return 0; return hc1306::palm_spheres(reinterpret_cast<const hc1306::V*>(s_hg1303.data()), s_hg1303.size(), s, out, maxN); }   /* n x 4: spheres on the palm */
extern "C" int fpsarms_colliders1306(int s, float* caps, float* palmM) {   /* MPVR_JOLT_1306: 16 finger capsules (p0, p1, r) in tracking space + the palm frame; -1 = not drawn */
    using namespace fpsarms; if (s < 0 || s > 1 || !visible[s] || s_hg1303.empty()) return -1; if (!s_bcOk1306) { hc1306::capsules(reinterpret_cast<const hc1306::V*>(s_hg1303.data()), s_hg1303.size(), s_bc1306); s_bcOk1306 = true; }
    memcpy(palmM, D[s * 20 + 2], 64); if (fabsf(palmM[0]) + fabsf(palmM[1]) + fabsf(palmM[2]) < 0.5f) return -1; return hc1306::pose_caps(s, D, s_bc1306, caps); }
static hc1306::Sph s_sph1308[2][2048]; static int s_nsph1308[2] = {-1, -1};
extern "C" int fpsarms_hand1308(int s, float* F, float* local, float* world, int maxN) {   /* MPVR_JOLT_1308: the whole hand: spheres under the drawn skin, skinned as the GPU skins it */
    using namespace fpsarms; if (s < 0 || s > 1 || s_hg1303.empty()) return -1; if (s_nsph1308[s] < 0) s_nsph1308[s] = hc1306::hand_sph(reinterpret_cast<const hc1306::V*>(s_hg1303.data()), s_hg1303.size(), s, s_sph1308[s], 2048);
    const int n = s_nsph1308[s] < maxN ? s_nsph1308[s] : maxN; if (!visible[s] || n <= 0) return -1; const float* H = D[s * 20 + 2]; if (fabsf(H[0]) + fabsf(H[1]) + fabsf(H[2]) < 0.5f) return -1;
    float Fi[16]; hc1306::body_frame(H, F, Fi); hc1306::skin_sph(s_sph1308[s], n, D, Fi, 0.004f, local, world); return n; }
int fpsarms_hand_pts1303(int s, float* out, int maxN) {   /* MPVR_MAG_HANDGEO_1303: the drawn hand's points (tracking space) within 16 cm of its hand bone */
    using namespace fpsarms; if (s < 0 || s > 1 || !visible[s] || s_hg1303.empty()) return 0; const int b = s * 20 + 9; float c[3]; for (int i = 0; i < 3; i++) c[i] = D[b][i] * bone6[b][0] + D[b][4 + i] * bone6[b][1] + D[b][8 + i] * bone6[b][2] + D[b][12 + i];
    int n = 0; for (const HgV1303& v : s_hg1303) { float q[3] = {0.f, 0.f, 0.f}; for (int k = 0; k < 4; k++) { const float w = v.w[k]; if (w <= 0.f) continue; const float* M = D[v.j[k]]; for (int i = 0; i < 3; i++) q[i] += w * (M[i] * v.p[0] + M[4 + i] * v.p[1] + M[8 + i] * v.p[2] + M[12 + i]); }
        const float dx = q[0] - c[0], dy = q[1] - c[1], dz = q[2] - c[2]; if (dx * dx + dy * dy + dz * dz > 0.16f * 0.16f) continue; if (n >= maxN) break; memcpy(out + n * 3, q, 12); n++; }
    return n; }
bool fpsarms_hand_mid1353(int s, float* out) {   /* MPVR_SKIN_GRAB_1353: the middle of the drawn palm (tracking space) */
    using namespace fpsarms; if (s < 0 || s > 1 || !visible[s] || nIdx <= 0) return false; const int o = s * 20; const float* M = D[o + 3]; if (fabsf(M[0]) + fabsf(M[1]) + fabsf(M[2]) < .5f) return false; float p[3]; for (int k = 0; k < 3; k++) p[k] = .4f * bone6[o + 2][k] + .6f * bone6[o + 11][k] + .015f * side6[s][3 + k];
    for (int i = 0; i < 3; i++) out[i] = M[i] * p[0] + M[4 + i] * p[1] + M[8 + i] * p[2] + M[12 + i]; return std::isfinite(out[0] + out[1] + out[2]); }
bool g_holdOwn985 = false;   /* DEV985 */
void fpsarms_unpin(int h) { if (h >= 0 && h < 2) { fpsarms::pinOk[h] = false; fpsarms::s_fPinOk[h] = false; } }   /* DEV995: a new take: the last hold's place is gone */
bool fpsarms_hold_frame(int h, float (*F)[3]) {   // DEV729: the frame the hand is drawn at while it holds: pinned on the weapon, moved with its controller since then
    using namespace fpsarms; if (g_holdOwn985 || h < 0 || h > 1 || !pinOk[h] || now_s() - pinT[h] >= 0.3 || !rawH || !rawH[h].valid) return last_frame(h, F); float P[4][3], C[4][3], K[4][3]; ctrl_frame(pinC[h], pinC[h] + 3, nullptr, false, P); ctrl_frame(rawH[h].pos, rawH[h].quat, nullptr, false, C);
    for (int i = 0; i < 3; i++) { float d[3]; for (int k = 0; k < 3; k++) d[k] = pinF[h][0][k] - P[0][k]; K[0][i] = dot(d, P[1 + i]); for (int a = 1; a < 4; a++) K[a][i] = dot(pinF[h][a], P[1 + i]); }
    for (int k = 0; k < 3; k++) { F[0][k] = C[0][k]; for (int a = 1; a < 4; a++) F[a][k] = 0.f; } for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { F[0][k] += K[0][i] * C[1 + i][k]; for (int a = 1; a < 4; a++) F[a][k] += K[a][i] * C[1 + i][k]; }
    float e = 0.f; for (int k = 0; k < 3; k++) e += (F[0][k] - lastF[h][0][k]) * (F[0][k] - lastF[h][0][k]); LOG("MPVR_HOLD_FRAME_DEV729: hand %d: seated on the drawn hand, %.1f cm from the raw hand", h, sqrtf(e) * 100.f); return true;
}
bool fpsarms_last_frame(int h, float (*F)[3]) { return fpsarms::last_frame(h, F); }
void fpsarms_cal_fwd(int h, float (*F)[3]) { fpsarms::cal_fwd(h, F); }   /* DEV977 */
void fpsarms_foregrip_put(int key, int gunHand, const float (*L)[3]) { fpsarms::fg_put(key, gunHand, L); }   /* DEV984 */
static float* hc_cell988(int key) { using namespace fpsarms; if (key == 42) key = 5; return key >= 0 && key < 14 ? hcTab[hcm1034()][key][0] : nullptr; }
static void hc_sync988(int key) { using namespace fpsarms; const int m = hcm1034(); if (hcKey == (m * 45 + key) * 3) memcpy(g_hcEdit, hcTab[m][key][0], 24); hcSave = 10; }
void fpsarms_hc_add(int key, const float* d) { float* c = hc_cell988(key); if (!c) return; for (int k = 0; k < 6; k++) c[k] += d[k]; hc_sync988(key); }   /* DEV988 */
void fpsarms_hc_get(int key, float* d) { const float* c = hc_cell988(key); if (c) memcpy(d, c, 24); else memset(d, 0, 24); }
void fpsarms_hc_set(int key, const float* d) { float* c = hc_cell988(key); if (!c) return; memcpy(c, d, 24); hc_sync988(key); }
void fpsarms_rear_reseat(int h) { if (h >= 0 && h < 2) fpsarms::s_grReset988[h] = true; }
bool fpsarms_foregrip(int key, int gunHand, float (*L)[3]) { return fpsarms::fg_get(key, gunHand, L); }
bool fpsarms_fg_has_front1534(int key) { using namespace fpsarms; if (!fgFLd1534) fgf_io1534(false); const int w = own1210(key); return w >= 0 && w < FP_KEYS && fgFSet1534[w] && !(fe.act && fe.grip == 1); }   /* MPVR_FOREGRIP_ALONG_DEV1534 */
void fpsarms_fg_t1534(int gunHand, float t) { if (gunHand >= 0 && gunHand < 2) fpsarms::s_fgT1534[gunHand] = t < 0.f ? 0.f : t > 1.f ? 1.f : t; }
bool fpsarms_front_locked1317(int s) { using namespace fpsarms; return fe.act && fe.lock && fe.grip == 1 && fe.eh == s && s >= 0; }   /* MPVR_FRONT_FREEZE_DEV1317 */
void fpsarms_save_all() { using namespace fpsarms; if (!fpLoaded) { fpLoaded = true; fp_io(false); } fp_io(true); if (!fgLoaded) { fgLoaded = true; fg_io(false); } fg_io(true); }   // DEV699

void game_hand_adjust1590(HostHand* hh) {   /* MPVR_RIGHT_HAND_DEV1590: once a frame, right after the controllers are read: the hand, what it holds, its shots, holsters all from the same place */
    g_rhWon1590 = false; HostHand& h = hh[1]; if (!h.valid) return; const float* a = g_rhMove1590; const float* b = g_rhWeap1590;
    if (b[0] != 0.f || b[1] != 0.f || b[2] != 0.f) { const int k = fpsarms::held_key(1); g_rhWon1590 = k >= 1 && k <= 13 && armory::armory_front_rp(1) < 0; }
    float o[3]; for (int k = 0; k < 3; k++) o[k] = 0.01f * (g_rhWon1590 ? b[k] : 0.f);   /* MPVR_RIGHT_SHOULDER_DEV1591: the hand itself never moves */ if (o[0] == 0.f && o[1] == 0.f && o[2] == 0.f) return;
    const Quat q = {h.quat[0], h.quat[1], h.quat[2], h.quat[3]}; const float v[3] = {o[0], o[1], -o[2]}; float w[3]; qrot(q, v, w); for (int k = 0; k < 3; k++) h.pos[k] += w[k];
    static double lg; if (now_s() - lg > 5.0) { lg = now_s(); LOG("MPVR_RIGHT_HAND_DEV1590: the right shoulder moved %.2f %.2f %.2f cm, the right weapon %.2f %.2f %.2f cm (%s)", a[0], a[1], a[2], b[0], b[1], b[2], g_rhWon1590 ? "held" : "no weapon"); }
}
// DEV844: what a hand holds follows the hand calibration (g_armCal) changed since its reference (mpvr_armcalref.txt)
void arms_cal_follow(HostHand* hh) {
    using namespace fpsarms; static float ref[6]; static int st;   // 0 not yet, 1 ready
    static double t0; const double tn = now_s(); if (t0 == 0.0) t0 = tn; if (!g_root[0]) return;
    if (st == 0) { if (tn - t0 < 5.0) return; char p[600]; snprintf(p, sizeof p, "%s/mpvr_armcalref.txt", g_root);
        FILE* f = fopen(p, "r"); bool ok = f && fscanf(f, "%f %f %f %f %f %f", ref, ref + 1, ref + 2, ref + 3, ref + 4, ref + 5) == 6; if (f) fclose(f);
        if (!ok) { memcpy(ref, g_armCal, 24); if (FILE* o = fopen(p, "w")) { fprintf(o, "%g %g %g %g %g %g\n", ref[0], ref[1], ref[2], ref[3], ref[4], ref[5]); fclose(o); } }
        st = 1; LOG("MPVR_ARMCAL_FOLLOW_DEV844: reference %.1f %.1f %.1f / %.0f %.0f %.0f (%s)", ref[0], ref[1], ref[2], ref[3], ref[4], ref[5], ok ? "file" : "set now"); }
    memcpy(s_armRef, ref, 24); s_armRefOk = true; if (!memcmp(ref, g_armCal, 24)) return;
    const float pi180 = 0.0174533f;
    for (int s = 0; s < 2; s++) { HostHand& h = hh[s]; if (!h.valid) continue; const float sg = s == 0 ? 1.f : -1.f;
        const Quat q = {h.quat[0], h.quat[1], h.quat[2], h.quat[3]}; const float ex[3] = {1, 0, 0}, ey[3] = {0, 1, 0}, ez[3] = {0, 0, 1}; float X[3], Y[3], Z[3]; qrot(q, ex, X); qrot(q, ey, Y); qrot(q, ez, Z);
        const float* hc971 = hcCur[s]; auto hand = [&](const float* c, float* F, float* W) { const float pt = (-30.f + c[3] + hc971[3]) * pi180, yw = (c[4] + hc971[4]) * pi180 * sg, rl = (c[5] + hc971[5]) * pi180 * sg;
            const float fl[3] = {-sinf(yw) * cosf(pt), sinf(pt), -cosf(yw) * cosf(pt)}, nl[3] = {sg * cosf(rl), sinf(rl) * sg, 0.f}; float f[3], n[3];
            for (int k = 0; k < 3; k++) { f[k] = X[k] * fl[0] + Y[k] * fl[1] + Z[k] * fl[2]; n[k] = X[k] * nl[0] + Y[k] * nl[1] + Z[k] * nl[2]; } frame(f, n, F);
            for (int k = 0; k < 3; k++) W[k] = h.pos[k] + 0.01f * (sg * (c[0] + hc971[0]) * X[k] + (c[1] + hc971[1]) * Y[k] - (c[2] + hc971[2]) * Z[k]); };
        float F0[9], F1[9], W0[3], W1[3], R[9]; hand(ref, F0, W0); hand(g_armCal, F1, W1); rot_between(F0, F1, R);   // R = F1 F0^T (column-major)
        auto ap = [&](const float* v, float* o) { for (int i = 0; i < 3; i++) o[i] = R[i] * v[0] + R[3 + i] * v[1] + R[6 + i] * v[2]; };
        float d[3] = {h.pos[0] - W0[0], h.pos[1] - W0[1], h.pos[2] - W0[2]}, dr[3]; ap(d, dr); for (int k = 0; k < 3; k++) h.pos[k] = W1[k] + dr[k];
        float A[3], B[3], C[3]; ap(X, A); ap(Y, B); ap(Z, C);   // the new axes: a quaternion from them (columns A, B, C)
        const float m00 = A[0], m11 = B[1], m22 = C[2], tr = m00 + m11 + m22; float x, y, z, w;
        if (tr > 0.f) { const float S = sqrtf(tr + 1.f) * 2.f; w = 0.25f * S; x = (B[2] - C[1]) / S; y = (C[0] - A[2]) / S; z = (A[1] - B[0]) / S; }
        else if (m00 > m11 && m00 > m22) { const float S = sqrtf(1.f + m00 - m11 - m22) * 2.f; w = (B[2] - C[1]) / S; x = 0.25f * S; y = (B[0] + A[1]) / S; z = (C[0] + A[2]) / S; }
        else if (m11 > m22) { const float S = sqrtf(1.f + m11 - m00 - m22) * 2.f; w = (C[0] - A[2]) / S; x = (B[0] + A[1]) / S; y = 0.25f * S; z = (C[1] + B[2]) / S; }
        else { const float S = sqrtf(1.f + m22 - m00 - m11) * 2.f; w = (A[1] - B[0]) / S; x = (C[0] + A[2]) / S; y = (C[1] + B[2]) / S; z = 0.25f * S; }
        h.quat[0] = x; h.quat[1] = y; h.quat[2] = z; h.quat[3] = w; }
}
bool fpsarms_front_carry(int h, float (*Fp)[3], float (*Fb)[3]) {   // DEV847: the front hand alone: its pinned frame and the frame it is drawn at now
    using namespace fpsarms; if (h < 0 || h > 1 || now_s() - s_fFullT[h] > 0.1 || !s_fPinOk[h]) return false; memcpy(Fp, s_fFull[h], 48); memcpy(Fb, s_fPin[h], 48); return true; }
bool mirova_fp_capture(int eh, int key) {   /* 10. 11. 2026: the fingers of the live hand (the trigger, the grip, the thumb as they are) become the grasp of that kind of handle, for both hands */
    using namespace fpsarms; if (eh < 0 || eh > 1 || key < 35 || key >= 128 || !apOk[eh]) return false; FPose P = apP[eh]; P.set = 1.f; fpTab[key][eh][0] = P; fpTab[key][1 - eh][0] = P; fpSave = 10; return true; }
bool fpsarms_pump_place(int s, float* place, float* drawn) {   /* nova810: the support hand's calibrated grip (finger calibration, the same as the editor shows) and where that hand is drawn now; tracking space */
    using namespace fpsarms; if (s < 0 || s > 1 || !lastOk[0] || !lastOk[1]) return false; float sv[4][3]; if (!fg_get(held_key(1 - s), 1 - s, sv)) return false; const float (*G)[3] = gun_frame(1 - s); float lk[4][3];
    for (int k = 0; k < 3; k++) { lk[0][k] = G[0][k]; for (int a = 1; a < 4; a++) lk[a][k] = 0.f; } for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { lk[0][k] += sv[0][i] * G[1 + i][k]; for (int a = 1; a < 4; a++) lk[a][k] += sv[a][i] * G[1 + i][k]; }
    cal_back(s, lk); memcpy(place, lk[0], 12); memcpy(drawn, lastF[s][0], 12); return true; }
