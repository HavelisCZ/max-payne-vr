// MPVR_CINEMENU_ENV_DEV52: where the user stands in a menu environment, and walking in it.
// Scene space: the spawn eye at the origin, the scene's "ahead" along -z. Tracking (host LOCAL) space: track = A + Ry(theta) * (scene - P).
// Left stick walks (head- or hand-relative, as the WALK RELATIVE TO setting of play), the right stick turns (the TURNING setting of play), both only
// in the menu and only in this rig: nothing of it reaches the game. Walking keeps the head on walkable cells of the environment's walk grid and the
// floor under it (stairs within a step). The menu panel is a fixed place in the scene (world space), put in front of the user when the menu opens,
// at recenter, or when the user walks more than 5 m away from it.
#pragma once
#include <cmath>
#include <cstring>

extern "C" { extern float g_maxSole1299; extern double g_maxSoleT1299; extern float g_floorT1316; }   /* MPVR_FEET_FLOOR_1299 (game.cpp) */
extern "C" { extern float g_floorY1299, g_eyeP1299; extern int g_floorOk1299, g_floorStill1299; }   /* MPVR_FLOOR_1299 (core/main.cpp) */
extern "C" { extern float g_ph1300, g_phAdj1301; extern int g_phCalReq1300; extern float g_stat1313, g_natEye1313, g_natGame1313; }   /* MPVR_STATURE_1313 */   /* MPVR_HEIGHT_1301 */   /* MPVR_HEIGHT_1300 (settings.cpp) */ void options_save_now();
extern float g_eyeTweak;   // game.cpp: HEIGHT OFFSET (m, + up)
extern "C" float g_hwDist1510;   /* MPVR_MAXWALK_DEV1510 */
namespace cinemenu_rig {
static float s_feet1299;   /* MPVR_FEET_FLOOR_1299: the floor moved onto Max's soles */
static float s_eyeBase;   // DEV548: the head's height at the start / the last recenter

struct Rig {
    float walkSpeed = 1.7f;   /* DEV1009 */
    bool placed = false, panelPlaced = false, panelDocked = false, panelHide = false;   /* DEV1008 */
    float panelCrop = 300.f;
    float theta = 0, A[3] = {0, 0, 0}, P[3] = {0, 0, 0};
    float crouchIn = 0, crouch = 0, hopY = 0, hopV = 0; bool hopReq = false;   /* MPVR_L3_JUMP_DEV1487: the house jump */   // DEV259: right stick down (0..1 wanted) and the smoothed crouch
    float floor0 = -1.6f;          // the floor under the spawn (scene y)
    float panel[3] = {0, 0, -1.4f}, panelYaw = 0;   // panel centre (scene) and its heading (its front faces +z rotated by panelYaw)
};
static Rig r;
static const float kPanelW = 1.0f, kPanelH = 1.0f * 815.f / 640.f;

static float panel_width(){return r.panelDocked?1.9f:kPanelW;}
static float panel_height(){return r.panelDocked?panel_width()*(815.f-r.panelCrop)/640.f:kPanelH;}
static float panel_image_y(float v){return r.panelDocked?r.panelCrop+v*(815.f-r.panelCrop):v*815.f;}
static void anchor_panel(){
    r.panel[0]=1.15f;r.panel[1]=-0.08f-panel_height()*0.5f;r.panel[2]=-7.88f;   // MPVR_MENU_VISUAL_09559: at the title's depth (-7.90)
    r.panelYaw=0.f;r.panelPlaced=true;
}
/* MPVR_STAND_HEIGHT_1199: the eye height was measured once (start, recenter, a mission's start). Measured with the head low (the headset just being put on, bent) the player stayed
   some cm above the floor for good. The player standing steadily higher than that for 1.5 s = the true height: the base goes up to it. It never goes down by a crouch; only a player
   who started far lower (sitting) and is back there for 20 s gets that height again. */
struct Stand1199 { float lp = 0.f, win = 0.f, to = 0.f, last = -1e9f, orig = 0.f; double tw = 0.0, ts = -1.0, t = 0.0; bool go = false; };
static void stand1199(Stand1199& q, float y, float* base, const char* where) {
    const double n = now_s(); const float dt = (float)fmin(0.1, n - q.t); const bool gap = n - q.t > 0.5; q.t = n; if (!std::isfinite(y)) return;
    if (::g_floorOk1299 && ::g_ph1300 > 50.f) return;   /* MPVR_CROUCH_NEVER_UP_1320: with a saved height the old slow "stands higher" rise never runs (it lifted a held crouch) */
    if (gap || fabsf(*base - q.last) > 1e-4f) { if (fabsf(*base - q.last) > 1e-4f) q.orig = *base; q.lp = q.win = y; q.tw = n; q.ts = -1.0; q.go = false; q.last = *base; return; }
    q.lp += (y - q.lp) * fminf(1.f, dt * 4.f); if (fabsf(q.lp - q.win) > 0.025f) { q.win = q.lp; q.tw = n; }
    const float up = q.lp - *base;
    if (!q.go && up > 0.025f && up < 1.3f && n - q.tw > 1.5) { q.go = true; q.to = q.lp; LOG("MPVR_STAND_HEIGHT_1199: %s: the player stands %.1f cm higher than measured at the start: the height corrected, the feet on the floor", where, up * 100.f); }
    if (!q.go && *base - q.orig > 0.20f && fabsf(q.lp - q.orig) < 0.05f) { if (q.ts < 0.0) q.ts = n; else if (n - q.ts > 20.0) { q.go = true; q.to = q.orig; q.ts = -1.0; LOG("MPVR_STAND_HEIGHT_1199: %s: sitting again as at the start: that height back", where); } } else q.ts = -1.0;
    if (q.go) { const float d = q.to - *base, st = fmaxf(0.06f, fabsf(d) * 1.5f) * dt; if (fabsf(d) <= st) { *base = q.to; q.go = false; } else *base += d > 0.f ? st : -st; } q.last = *base; }
/* MPVR_HEIGHT_1300: the base = the Quest floor + the player's height (one for the house and the game); more than 5 cm above it is not followed */
static bool height1300(float headY, const float* q, float* base, const char* where) {   /* MPVR_HEIGHT_1301 */
    if (!::g_floorOk1299) return false; const float above = headY - ::g_floorY1299; const double n = now_s();
    const float upY = 1.f - 2.f * (q[0] * q[0] + q[2] * q[2]), fwY = 2.f * (q[0] * q[3] - q[1] * q[2]), neck = above - (0.10f * upY + 0.09f * fwY) + 0.10f;   /* the neck pivot, as an eye height when upright */
    static double calT1313 = -10.0; static float calMx1313;   /* MPVR_HEIGHT_CAL_1313: STAND STRAIGHT = 3 s, the highest eyes, the cap off */
    if (::g_phCalReq1300) { ::g_phCalReq1300 = 0; calT1313 = n; calMx1313 = 0.f; LOG("MPVR_HEIGHT_CAL_1313: %s: measuring for 3 s, the rising cap off", where); }
    if (n - calT1313 < 3.0) { if (above > calMx1313) calMx1313 = above; *base = ::g_floorY1299 + (::g_eyeP1299 > 0.5f ? ::g_eyeP1299 : above); return true; }   /* the cap off: the camera follows the head */
    if (calT1313 > 0.0) { const float m = calMx1313; calT1313 = -10.0; if (m > 0.5f && m < 2.3f) { ::g_ph1300 = roundf(m * 100.f); ::options_save_now(); LOG("MPVR_HEIGHT_CAL_1313: %s: CALIBRATED: the highest eyes in 3 s %.0f cm = the player's height (saved, house and game)", where, ::g_ph1300); } else LOG("MPVR_HEIGHT_CAL_1313: %s: %.0f cm is no height: kept %.0f", where, m * 100.f, ::g_ph1300); }
    if (::g_phCalReq1300 || (::g_ph1300 < 50.f && ::g_floorStill1299 > 144)) { const bool cal = ::g_phCalReq1300 != 0; ::g_phCalReq1300 = 0;
        if (above > 0.5f && above < 2.3f) { ::g_ph1300 = roundf(above * 100.f); ::options_save_now(); LOG("MPVR_HEIGHT_1301: %s: %s: the eyes %.0f cm above the floor = the player's height (saved, house and game; shift %+.0f cm stays)", where, cal ? "CALIBRATED (stand straight)" : "first start: measured once", ::g_ph1300, ::g_phAdj1301); } }
    if (::g_ph1300 < 50.f) return false;
    {   /* MPVR_HEIGHT_CAP_1314: standing steadily 3..20 cm above the saved height for 3 s: that is the player's height (only up) */
        /* MPVR_HEIGHT_ONLY_CAL_1321: the saved height changes only by CALIBRATE (no raise by itself) */
        { static bool l1320; if (!l1320) { l1320 = true; LOG("MPVR_CROUCH_NEVER_UP_1320: %s: the saved height never goes down by itself (only CALIBRATE): a crouch never lifts the view", where); } } }
    const float real = ::g_ph1300 * 0.01f; ::g_eyeP1299 = real + ::g_phAdj1301 * 0.01f;
    {   /* MPVR_STATURE_1313: the chosen height: the eyes at height - 11 cm in this scene (its own eye height known), the shift ignored */
        const float nat = where[4] == 'h' ? ::g_natEye1313 : 1.73f /* MPVR_GAME_EYES_FIXED_1327: fixed, no drift */;   /* MPVR_GAME_EYES_1323: Max's standing eyes until measured */ { static bool l1323; if (!l1323 && where[4] != 'h' && ::g_natGame1313 < 0.8f) { l1323 = true; LOG("MPVR_GAME_EYES_1323: the game: its own eyes fixed 1.73 m (Max standing), no drift (MPVR_GAME_EYES_FIXED_1327)"); } } if (::g_stat1313 >= 150.f && nat > 0.8f && nat < 2.5f) ::g_eyeP1299 = real + nat - (::g_stat1313 * 0.01f - 0.11f);
        static double ts[2]; const int w = where[4] == 'h'; if (n - ts[w] > 5.0) { ts[w] = n; LOG("MPVR_STATURE_1313: %s: height %.0f cm (%s), the scene's own eyes %.2f m, your eyes %.0f cm: the base %.1f cm above the floor", where, ::g_stat1313, ::g_stat1313 >= 150.f ? "chosen" : "Max's own", nat, ::g_ph1300, ::g_eyeP1299 * 100.f); } }
    const float ex = fmaxf(0.f, neck - real - 0.20f);   /* MPVR_HEIGHT_CAP_1314: held only above +20 cm, down free */ *base = ::g_floorY1299 + ::g_eyeP1299 + ex;   /* only rising more than 10 cm above the real height is held */
    static double tl; static bool capped; if ((ex > 0.f) != capped || n - tl > 5.0) { tl = n; capped = ex > 0.f; LOG("MPVR_HEIGHT_1301: %s: eyes %.1f cm (neck as eyes %.1f) above the floor, height %.0f cm, shift %+.0f cm%s", where, above * 100.f, neck * 100.f, ::g_ph1300, ::g_phAdj1301, capped ? ": RISING MORE THAN 20 CM: held (MPVR_HEIGHT_CAP_1314)" : ""); }
    return true; }
static float head_yaw(const float* q) {   // heading of the head's levelled forward, as a rotation about +y of -z
    const float fx = -(2 * (q[0] * q[2] + q[1] * q[3])), fz = -(1 - 2 * (q[0] * q[0] + q[1] * q[1]));
    return atan2f(-fx, -fz);
}
static void head_pos(const HostStereoFrame& sf, float* h) { for (int k = 0; k < 3; k++) h[k] = (sf.eye[0].pos[k] + sf.eye[1].pos[k]) * 0.5f; }
static void rot_y(float a, const float* v, float* o) { const float c = cosf(a), s = sinf(a); const float x = c * v[0] + s * v[2], z = -s * v[0] + c * v[2]; o[0] = x; o[1] = v[1]; o[2] = z; }
// scene -> tracking matrix (column-major)
static void matrix(float* M) {
    const float c = cosf(r.theta), s = sinf(r.theta);
    const float t[3] = {r.A[0] - (c * r.P[0] + s * r.P[2]), r.A[1] - r.P[1], r.A[2] - (-s * r.P[0] + c * r.P[2])};
    const float m[16] = {c, 0, -s, 0,  0, 1, 0, 0,  s, 0, c, 0,  t[0], t[1], t[2], 1};
    memcpy(M, m, sizeof m);
}
static void to_scene(const float* t, float* o) { const float d[3] = {t[0] - r.A[0], t[1] - r.A[1], t[2] - r.A[2]}; rot_y(-r.theta, d, o); for (int k = 0; k < 3; k++) o[k] += r.P[k]; }
static void dir_to_scene(const float* v, float* o) { rot_y(-r.theta, v, o); }
static void head_scene(const HostStereoFrame& sf, float* h) { float t[3]; head_pos(sf, t); to_scene(t, h); }

static void place_panel(const HostStereoFrame& sf) {
    if(r.panelDocked){anchor_panel();return;}
    float h[3], q[4]; head_scene(sf, h); memcpy(q, sf.eye[0].quat, 16);
    const float yaw = head_yaw(q) - r.theta;   // the head's heading in the scene
    r.panelYaw = yaw;
    r.panel[0] = h[0] - sinf(yaw) * 1.4f; r.panel[1] = h[1] - 0.12f; r.panel[2] = h[2] - cosf(yaw) * 1.4f;
    r.panelPlaced = true;
}
static void set_panel_docked(bool dock,const HostStereoFrame& sf){
    const bool was=r.panelDocked;r.panelDocked=dock;
    if(dock)anchor_panel();else if(was)place_panel(sf);
}
// The spawn: the head is the spawn eye, the scene's ahead is straight ahead of the head.
static int s_placeGen;   // DEV385: counts the spawns
static void place(const HostStereoFrame& sf, float floor0) {
    s_placeGen++;
    head_pos(sf, r.A); s_eyeBase = r.A[1];   // DEV548
    if (::g_floorOk1299 && ::g_eyeP1299 > 0.8f) s_eyeBase = ::g_floorY1299 + ::g_eyeP1299;   /* MPVR_FLOOR_1299: the standing height, not the head now */
    r.theta = head_yaw(sf.eye[0].quat);
    r.P[0] = r.P[1] = r.P[2] = 0;
    LOG("MPVR_HOUSE_STANDS_1341: the house opens: standing, the feet on the floor (kept from before: stick crouch %.2f, jump %.2f m)", r.crouch, r.hopY);
    r.crouchIn = r.crouch = r.hopY = r.hopV = 0.f; r.hopReq = false;
    r.floor0 = floor0;
    r.placed = true;
    place_panel(sf);
}

// One frame of walking and turning. walk(x, z, &floorY) answers the environment's walk grid.
// lx, ly: walk stick (ly down positive), rx: turn stick. Returns true when a snap turn happened (for the blink).
static bool update(const HostStereoFrame& sf, float dt, float lx, float ly, float rx, bool headRelative, const HostHand& walkHand,
                   float snapDeg, float turnSpeed, bool (*walk)(float, float, float*)) {
    if (!r.placed) return false;
    r.A[1] = s_eyeBase - ::g_eyeTweak + s_feet1299;   // DEV548: HEIGHT OFFSET in the house (live)   /* MPVR_FEET_FLOOR_1299 */
    bool snapped = false;
    {   // MPVR_HOUSE_RECENTER_DEV385: a recenter / re-origin of the tracking keeps the user where they were in the house
        static float lastT[3], lastYaw; static bool have; static int seenGen = -1; if (seenGen != s_placeGen) { seenGen = s_placeGen; have = false; }   // a new spawn: no jump
        float ht[3]; head_pos(sf, ht); const float yaw = head_yaw(sf.eye[0].quat);
        if (have) {
            const float dx = ht[0] - lastT[0], dy = ht[1] - lastT[1], dz = ht[2] - lastT[2]; float dyaw = yaw - lastYaw; while (dyaw > 3.14159f) dyaw -= 6.28318f; while (dyaw < -3.14159f) dyaw += 6.28318f;
            if (dx * dx + dy * dy + dz * dz > 0.25f * 0.25f || fabsf(dyaw) > 0.35f) {
                float S[3]; to_scene(lastT, S); const float Y = lastYaw - r.theta;   // where the head was in the house, its heading there
                r.theta = yaw - Y; r.A[0] = ht[0]; r.A[2] = ht[2]; r.P[0] = S[0]; r.P[2] = S[2]; s_eyeBase = ::g_floorOk1299 && ::g_eyeP1299 > 0.8f ? ::g_floorY1299 + ::g_eyeP1299 : ht[1]; (void)dy;   /* MPVR_FLOOR_1299 */   /* DEV548: as at the start: the head is the eye height */
                LOG("MPVR_HOUSE_RECENTER_DEV385: the tracking jumped %.2f m / %.0f deg (a recenter): the house follows, the user stays at %.2f %.2f", sqrtf(dx * dx + dy * dy + dz * dz), dyaw * 57.3f, S[0], S[2]);
            }
        }
        memcpy(lastT, ht, 12); lastYaw = yaw; have = true; static Stand1199 sh; stand1199(sh, ht[1], &s_eyeBase, "the house"); height1300(ht[1], sf.eye[0].quat, &s_eyeBase, "the house");   /* MPVR_HEIGHT_1300 (was MPVR_FLOOR_1299: the base followed any steady rise) */ r.A[1] = s_eyeBase - ::g_eyeTweak + s_feet1299;
        {   /* MPVR_FEET_FLOOR_1299: standing upright with MAX BODY drawn: the house floor goes onto his sole */
            static double ft, fl; const double n = now_s(); const float dt = ft > 0.0 ? (float)fmin(0.1, n - ft) : 0.f; ft = n;
            float S[3]; to_scene(ht, S); static bool fyOk1317 = false; static float fyL1316 = -1.70f; float fy = fyL1316; if (walk) { float w = 0.f; if (walk(S[0], S[2], &w) && w > S[1] - 2.5f && w < S[1] - 0.3f) { fy = fyL1316 = w; fyOk1317 = true; } }   /* MPVR_FLOOR_KEEP_1316: crouched the floor is still found, else the last one */
            { if (r.floor0 < -0.8f && r.floor0 > -2.6f) ::g_natEye1313 = -r.floor0; fy = r.floor0 + r.P[1] + 0.6f * r.crouch - r.hopY;   /* MPVR_FLOOR_RIG_1319: the rig's own floor under the player (the walk, the stick crouch, the jump), no search */
              static double tf; const double nf = now_s(); if (nf - tf > 5.0) { tf = nf; LOG("MPVR_FLOOR_RIG_1319: house: the floor %.2f (rig floor0 %.2f, stick crouch %.2f, jump %.2f), the scene's own eyes %.2f m", fy, r.floor0, r.crouch, r.hopY, ::g_natEye1313); } }   /* MPVR_NAT_FLOOR_1317: the floor found under the head (kept while crouched), any posture */   /* MPVR_CROUCH_FREE_1316: measured only standing: a crouch never moves the base */   /* MPVR_STATURE_1313 */ const float floorT = fy - r.P[1] + r.A[1], gap = ::g_maxSole1299 - floorT; ::g_floorT1316 = floorT;   /* MPVR_LEG_IK_1316 */ const float* q1304 = sf.eye[0].quat; const float nk1304 = ht[1] - (0.10f * (1.f - 2.f * (q1304[0] * q1304[0] + q1304[2] * q1304[2])) + 0.09f * 2.f * (q1304[0] * q1304[3] - q1304[1] * q1304[2])) + 0.10f;   /* MPVR_MENU_NECK_1304 */
            const float rl1315 = ::g_floorOk1299 && ::g_ph1300 > 50.f ? ::g_floorY1299 + ::g_ph1300 * 0.01f : s_eyeBase;   /* MPVR_FEET_REAL_1315: the real standing height, not the shifted base */
            const bool up = nk1304 > rl1315 - 0.03f && nk1304 < rl1315 + 0.05f, fresh = n - ::g_maxSoleT1299 < 0.2;
            { static double lr; if (!up && n - lr > 5.0) { lr = n; LOG("MPVR_FEET_REAL_1315: house: crouched / jumping (neck %+.0f cm from your height): the floor stays, the view moves", (nk1304 - rl1315) * 100.f); } }
            static double walkT1312 = -10.0; if (fabsf(lx) + fabsf(ly) > 0.12f) walkT1312 = n; const bool still1312 = n - walkT1312 > 0.6;   /* MPVR_FEET_STEP_1312 */
            if (fresh && up && still1312 && fabsf(gap) < 0.9f) { s_feet1299 = fmaxf(-0.9f, fminf(0.9f, s_feet1299 + gap * fminf(1.f, dt * 2.f))); r.A[1] = s_eyeBase - ::g_eyeTweak + s_feet1299; }
            { static double lw; if (!still1312 && n - lw > 5.0) { lw = n; LOG("MPVR_FEET_STEP_1312: house: walking: the floor stays (%.1f cm onto his sole), his foot steps down on it", s_feet1299 * 100.f); } }
            if (n - fl > 5.0 && fresh) { fl = n; LOG("MPVR_FEET_FLOOR_1299: house: Max's sole %.1f cm above the floor (%s), the floor moved %.1f cm onto it", gap * 100.f, up ? "standing" : "crouched: not corrected", s_feet1299 * 100.f); } }   /* MPVR_STAND_HEIGHT_1199 */
    }
    // turning about the head
    static bool armed = true;
    float dTheta = 0;
    if (snapDeg <= 0.f) { if (fabsf(rx) > 0.2f) dTheta = (rx > 0 ? 1.f : -1.f) * (fabsf(rx) - 0.2f) / 0.8f * turnSpeed * 0.0174533f * dt; }
    else {
        if (armed && fabsf(rx) > 0.7f) { armed = false; dTheta = (rx > 0 ? 1.f : -1.f) * snapDeg * 0.0174533f; snapped = true; }
        if (fabsf(rx) < 0.3f) armed = true;
    }
    if (dTheta != 0.f) {
        float h[3]; head_scene(sf, h);
        float ht[3]; head_pos(sf, ht);
        r.theta += dTheta;
        const float d[3] = {ht[0] - r.A[0], 0, ht[2] - r.A[2]}; float o[3]; rot_y(-r.theta, d, o);
        r.P[0] = h[0] - o[0]; r.P[2] = h[2] - o[2];
    }
    // walking
    const float mag = sqrtf(lx * lx + ly * ly);
    float h[3]; head_scene(sf, h);
    r.crouch += fmaxf(-2.5f * dt, fminf(2.5f * dt, fminf(1.f, fmaxf(0.f, (r.crouchIn - 0.3f) / 0.7f)) - r.crouch));
    if (r.hopReq) { r.hopReq = false; if (r.hopY <= 0.f) { r.hopV = 2.6f; LOG("MPVR_L3_JUMP_DEV1487: the left stick click: JUMP (house)"); } }
    if (r.hopV != 0.f || r.hopY > 0.f) { r.hopY += r.hopV * dt; r.hopV -= 9.81f * dt; if (r.hopY <= 0.f) { r.hopY = 0.f; r.hopV = 0.f; } }
    const float crouchOff = 0.6f * r.crouch - r.hopY;
    float fCur = r.floor0 + r.P[1] + crouchOff; const bool onGrid = walk(h[0], h[2], &fCur);   // DEV245: the level the user is on goes in (upstairs)
    const float p0x1510 = r.P[0], p0z1510 = r.P[2];
    if (mag > 0.15f && dt > 0.f) {
        const float speed = r.walkSpeed * fminf(1.f, (mag - 0.15f) / 0.85f);
        const float yaw = (headRelative || !walkHand.valid ? head_yaw(sf.eye[0].quat) : head_yaw(walkHand.quat)) - r.theta;   // heading in the scene
        const float fx = -sinf(yaw), fz = -cosf(yaw), rx2 = cosf(yaw), rz2 = -sinf(yaw);
        const float sx = lx / mag, sy = -ly / mag;
        const float dx = (fx * sy + rx2 * sx) * speed * dt, dz = (fz * sy + rz2 * sx) * speed * dt;
        auto ok = [&](float x, float z) { float f = fCur; if (!walk(x, z, &f)) return false; return !onGrid || fabsf(f - fCur) <= 0.45f; };
        if (ok(h[0] + dx, h[2] + dz)) { r.P[0] += dx; r.P[2] += dz; }
        else if (ok(h[0] + dx, h[2])) r.P[0] += dx;
        else if (ok(h[0], h[2] + dz)) r.P[2] += dz;
        else { float f = fCur; if (walk(h[0] + dx, h[2] + dz, &f) && f < fCur + 0.45f && f > fCur - 1.3f) { r.P[0] += dx; r.P[2] += dz; static double lg; const double tn = now_s(); if (tn - lg > 2.0) { lg = tn; LOG("MPVR_HOUSE_UNSTUCK_1213: stuck (every way more than 45 cm away): stepping down %.2f m at %.2f %.2f", fCur - f, h[0], h[2]); } } }   /* MPVR_HOUSE_UNSTUCK_1213 */
    }
    g_hwDist1510 += sqrtf((r.P[0] - p0x1510) * (r.P[0] - p0x1510) + (r.P[2] - p0z1510) * (r.P[2] - p0z1510));   /* MPVR_MAXWALK_DEV1510 */
    // the floor under the head: the scene moves up / down so that it stays under the feet (stairs)
    float f = r.floor0 + r.P[1];
    head_scene(sf, h);
    if (walk(h[0], h[2], &f) && fabsf(f - (r.floor0 + r.P[1] + crouchOff)) <= 0.45f) {   /* MPVR_NO_LIFT_DEV1177: no jump to another storey */
        const float want = f - r.floor0 - crouchOff, step = (r.hopY > 0.f ? 8.f : 3.f) * dt;
        r.P[1] += fmaxf(-step, fminf(step, want - r.P[1]));
    }
    // the panel stays where it is; far away it comes back in front
    const float px = r.panel[0] - h[0], pz = r.panel[2] - h[2];
    if (!r.panelDocked && (!r.panelPlaced || px * px + pz * pz > 25.f)) place_panel(sf);
    return snapped;
}

// Pointer ray (tracking space) against the panel: true with u, v in 0..1 (v from the top).
static bool panel_hit(const HostHand& hand, float* u, float* v, float* hitTrack) {
    if (!hand.valid || !r.panelPlaced || r.panelHide) return false;
    const float* q = hand.quat;
    const float fwd[3] = {-(2 * (q[0] * q[2] + q[1] * q[3])), -(2 * (q[1] * q[2] - q[0] * q[3])), -(1 - 2 * (q[0] * q[0] + q[1] * q[1]))};
    float o[3], d[3]; to_scene(hand.pos, o); dir_to_scene(fwd, d);
    // into the panel's own frame (its normal +z)
    const float rel[3] = {o[0] - r.panel[0], o[1] - r.panel[1], o[2] - r.panel[2]};
    float lo[3], ld[3]; rot_y(-r.panelYaw, rel, lo); rot_y(-r.panelYaw, d, ld);
    if (ld[2] >= -1e-4f || lo[2] <= 0.f) return false;   // pointing away, or behind the panel
    const float t = -lo[2] / ld[2];
    const float hx = lo[0] + ld[0] * t, hy = lo[1] + ld[1] * t;
    *u = hx / panel_width() + 0.5f; *v = 0.5f - hy / panel_height();
    if (*u < 0.f || *u > 1.f || *v < 0.f || *v > 1.f) return false;
    for (int k = 0; k < 3; k++) hitTrack[k] = hand.pos[k] + fwd[k] * t;   // rotations keep lengths: t is the same in both spaces
    return true;
}

}  // namespace cinemenu_rig
