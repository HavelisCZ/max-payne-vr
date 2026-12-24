// The Quest controllers as the gamepad the game reads: the button and axis hooks (WarGamepad_*), the grip rule, the use / bullet-time / shoot-dodge
// mappings, the weapon flicks, and the synthetic pad of developer mode (`debug.mpvr.pad`). Moved out of game.cpp unchanged.

#include "controls.h"
bool gun_editor_active();   // DEV237 (gun.cpp)
#include "cutscene_camera.h"

#include <android/log.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/system_properties.h>

#include "host.h"
#include "internal.h"
#include "holsters.h"   // MPVR_HOLSTERS_0954
#include "hook.h"       // MPVR_CROUCH_0910
#include <dlfcn.h>
static bool g_crouchOn;   // MPVR_CROUCH_0910: R3 toggles Max's own crouch
float g_modCrouch = 1.f;   // MODS > REALISTIC > R3 CROUCH (MPVR_MOD_TOGGLES_0910)
static const void* g_crouchCtl;   // the game's crouch control (sm_control + 0x118)
static bool (*orig_ic_button)(const void*, int);
static float (*orig_ic_float)(const void*);
static bool crouch_held(const void* self) { return g_modCrouch > 0.5f && g_crouchOn && self == g_crouchCtl && g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu); }
static bool hk_ic_button(const void* self, int i) { return crouch_held(self) ? true : orig_ic_button(self, i); }
static float hk_ic_float(const void* self) { return crouch_held(self) ? 1.f : orig_ic_float(self); }
#include "gun.h"
extern bool g_cineMenuOn; // DEV49: only the custom panel owns game-menu input
extern bool g_storyCine;      // game.cpp: a story scene is on
extern float g_cutsceneMode;  // game.cpp: CUTSCENE MODE 0 IMMERSIVE VR, 1 CINEMA SCREEN        // MPVR_MIXED_DUAL_0955: second_weapon_on

extern uint32_t vr_scope_filter_buttons(uint32_t,bool);
float g_swapL3R3_1249 = 0.f;   /* MPVR_SWAP_L3R3_1249: 1 = R3 jumps, L3 crouches */
static bool jump_dodge_active();
float g_clPain1361 = 2.f;   /* MPVR_CLASSIC_PAIN_1361: CLASSIC: 0 off, 1 a click of the crouch stick (hold = crouch), 2 a hold (click = crouch) */
static double s_jumpUntil1487;   /* MPVR_L3_JUMP_DEV1487: the game's jump (its cross) pressed until then */
extern bool g_classic936; bool holster_weapon_l3(); bool holster_discman_l3();
static void jump_tick1487(const HostInput& in) {   /* a short left stick click (no right stick with it, not the Discman, not CLASSIC's left-hand loading click) = one jump */
    static bool down, r3Seen; static double t0; const double tn = now_s(); const bool sw1249 = g_swapL3R3_1249 > .5f; const bool l3 = sw1249 ? (in.buttons & 0x20u) != 0 : in.recenter;   /* MPVR_SWAP_L3R3_1249 */
    if (l3 && !down) { down = true; t0 = tn; r3Seen = false; }
    if (down && (sw1249 ? in.recenter : (in.buttons & 0x20u) != 0)) r3Seen = true;
    if (!l3 && down) { down = false; const bool ok = !r3Seen && tn - t0 < 0.35 && !holster_discman_l3() && !(g_classic936 && holster_weapon_l3()) && !(g_isInMenu && *g_isInMenu);
        if (ok) { s_jumpUntil1487 = tn + 0.15; LOG("MPVR_L3_JUMP_DEV1487 MPVR_SWAP_L3R3_1249: the %s stick click: JUMP (game)", sw1249 ? "right" : "left"); } }
}
static uint32_t bullet_time_mask();

static int hk_gamepad_type(int port) {
    // 8 = PS3-style pad, which gives the button layout documented in host.h
    HostInput in;
    host_get_input(&in);
    return (port == 0 && ((g_xr && in.connected) || g_inject.active)) ? 8 : -1;
}
uint8_t* g_isInMenu;
uint8_t* g_isInGame;
double g_menuPressT1293 = -99.0;   /* MPVR_MENU_TABLE_1293: the last menu button press in play */
namespace mission_dev { bool dev_state(bool load); }
int* g_MovieCount;
int* g_waitingForMovie;
int* g_nextPlayingMovie;

static bool menu_guard() {   // MPVR_MENU_GUARD_DEV389: just after a menu closed the game takes no button (a closing B was Bullet Time)
    static bool was; static double t = -10.0; static uint32_t held; HostInput in; host_get_input(&in);
    if (g_panelOpen || (g_cineMenuOn && g_isInMenu && *g_isInMenu)) { was = true; return true; }
    if (was) { was = false; t = now_s(); held = in.buttons & 0x3Fu; }
    held &= in.buttons; return now_s() - t < 0.35 || held != 0;
}
static int hk_gamepad_buttons(int port) {
    HostInput in;
    host_get_input(&in);
    if (port != 0) return 0;
    if (g_panelOpen) return g_startPressFrames > 0 ? 0x10 : 0;  // the options panel owns the controllers
    if (g_cineMenuOn && g_isInMenu && *g_isInMenu) return 0; // all native actions are queued by the custom menu
    if (menu_guard()) return 0;   // DEV389
    jump_tick1487(in);   /* MPVR_L3_JUMP_DEV1487 */
    uint32_t b = in.buttons | (g_inject.active ? g_inject.buttons : 0);
    { bool armory_calib_active(); if (armory_calib_active()) b &= ~(0x1u | 0x4u | 0x8u | 0x20u); }
    { bool am_grab_edit_active(); if (am_grab_edit_active()) b &= ~0x20u; }   // DEV512: R3 switches the radius' stick   // DEV396: + X / Y   // MPVR_WEAPON_CAL_DEV388: A and R3 belong to the calibration
    g_swallowButtons &= b;   // a button that closed the options panel stays hidden from the game until it is let go
    b &= ~g_swallowButtons;
    {   /* MPVR_QUICK_1293: the menu button in play: hold = save, twice = load, once = pause */
        timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); const double tn = ts.tv_sec + ts.tv_nsec * 1e-9; static bool was, used, tap; static double down, up, inj = -9.0;
        const bool play = g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu); const bool m = (in.buttons & 0x10u) != 0;
        { static double lastT1295 = -9.0; if (tn - lastT1295 > 0.15) { if (m) LOG("MPVR_QUICK_GAP_1295: back after %.1f s away (menu): the held menu button is used up", tn - lastT1295); was = m; used = m; tap = false; } lastT1295 = tn; }   /* MPVR_QUICK_GAP_1295: the controls were not read in the menu: a press from there is not a tap */
        if (!play) { was = m; used = m; tap = false; }   /* MPVR_QUICK_FIX_1294: a press that began in the menu is used up */
        else { if (m && !was) { if (tap && tn - up < 0.35) { tap = false; used = true; const bool ok = mission_dev::dev_state(true); host_haptic(80); LOG("MPVR_QUICK_1293: menu button twice: load the last save %s", ok ? "(loading)" : "(NO QUICK-SAVE SLOT)"); } else { down = tn; used = false; } }
            if (m && !used && tn - down > 0.8) { used = true; tap = false; const bool ok = mission_dev::dev_state(false); host_haptic(150); LOG("MPVR_QUICK_1293: menu button held: the game saved %s", ok ? "(quick slot)" : "(NO QUICK-SAVE SLOT)"); }
            if (!m && was && !used) { tap = true; up = tn; }
            if (tap && tn - up >= 0.35) { tap = false; inj = tn; g_menuPressT1293 = tn; LOG("MPVR_QUICK_1293: menu button once: the pause"); }
            if (g_beltPause1342) { g_beltPause1342 = false; if (tn - g_beltPauseT1342 < 1.0) { inj = tn; g_menuPressT1293 = -99.0; LOG("MPVR_BELT_1342: the pause from the middle holster (the house opens at the book and the television)"); } }
            was = m; b &= ~0x10u; if (tn - inj < 0.12) b |= 0x10u; } }
    { uint32_t sword1210_buttons(uint32_t); b &= ~sword1210_buttons(in.buttons); }   /* MPVR_SWORD_1210: B / Y shoot NIGHTWALKER's spikes */
    b &= ~holster_discman_buttons();   // MPVR_MUSIC_DEV19: X / Y belong to the Discman player while it is held
    { uint32_t magsys_saw_buttons(); b &= ~magsys_saw_buttons(); }   /* DEV1127: X opens the sawed-off */
    { uint32_t armory_case_buttons(); b &= ~armory_case_buttons(); }   /* DEV1292: A / X reload the El Mariachi case */
    if (g_stereoWorldPrev && g_stereoOn) {
        if (!(g_isInMenu && *g_isInMenu)) { b &= ~0x1u; if (now_s() < s_jumpUntil1487) b |= 0x1u; }   /* MPVR_L3_JUMP_DEV1487: A is the right hand's (double-barrel, magazine), the jump is the left stick */
        if (jump_dodge_active()) b &= ~0x1u;   // see jump_dodge_active
        uint32_t btMask = bullet_time_mask();
        // In the game only: B -> Bullet Time; Y -> B's old circle action.
        // Keep Quest Y/B unchanged in menus (including pause).
        if (!(g_isInMenu && *g_isInMenu)) {
            b &= ~btMask;  // Bullet Time is sent as the game's L2 axis.
            if (btMask == 0x2u && (b & 0x8u)) {
                b = (b & ~0x8u) | 0x2u;  // Physical Y -> former B/circle.
            }
        }
        g_modCrouch = 1.f; g_painkiller = 0.f;   /* MPVR_L3_JUMP_DEV1487: the right stick = only the crouch; the painkiller is taken by hand */
        if (g_modCrouch > 0.5f) {   // MPVR_CROUCH_0910: a short R3 press (not with the left stick click = recenter) switches crouching; R3 goes no further
            static bool down, leftSeen;
            static double t0;
            const bool sw1249 = g_swapL3R3_1249 > .5f; const bool rc = sw1249 ? in.recenter : (b & 0x20u) != 0;   /* MPVR_SWAP_L3R3_1249 */
            const double tn = now_s();
            const int pk1361 = g_classic936 ? (int)(g_clPain1361 + 0.5f) : 0; static bool pkUsed;   /* MPVR_CLASSIC_PAIN_1361 */
            auto pain1361 = [&](const char* how) { g_pkPressUntil = tn + 0.15; host_haptic(60); LOG("MPVR_CLASSIC_PAIN_1361: the stick %s: painkiller", how); };
            if (rc && !down) { down = true; t0 = tn; leftSeen = pkUsed = false; }
            if (down && (sw1249 ? (b & 0x20u) != 0 : in.recenter)) leftSeen = true;
            if (rc && down && pk1361 && !pkUsed && !leftSeen && tn - t0 >= 0.5 && !(g_isInMenu && *g_isInMenu)) { pkUsed = true; if (pk1361 == 2) pain1361("held"); else { g_crouchOn = !g_crouchOn; host_haptic(25); LOG("MPVR_CLASSIC_PAIN_1361: the stick held: crouch %s", g_crouchOn ? "ON" : "OFF"); } }
            if (!rc && down) {
                down = false;
                if (pkUsed) {} else if (pk1361 == 1 && !leftSeen && tn - t0 < 0.5 && !(g_isInMenu && *g_isInMenu)) pain1361("clicked");
                else if (!leftSeen && tn - t0 < 0.5 && !(g_isInMenu && *g_isInMenu)) { g_crouchOn = !g_crouchOn; host_haptic(25); LOG("MPVR_CROUCH_0910: crouch %s", g_crouchOn ? "ON" : "OFF"); }
            }
            b &= ~0x20u;
        }
        if (g_painkiller > 0.5f) {   // a short press of the right stick click is the painkiller (the game's triangle); holding it, or the left stick click too (recenter, the panel), is not
            static bool down, leftSeen;
            static double t0, until;
            bool rc = (b & 0x20u) != 0;
            double tn = now_s();
            if (rc && !down) { down = true; t0 = tn; leftSeen = false; }
            if (down && in.recenter) leftSeen = true;
            if (!rc && down) { down = false; bool ok = !leftSeen && tn - t0 < 0.35 && !(g_isInMenu && *g_isInMenu); if (ok) until = tn + 0.12; if (g_objLog) LOG("painkiller click released after %.2f s (left stick clicked %d): %s", tn - t0, (int)leftSeen, ok ? "painkiller" : "not a tap"); }
            if (tn < until) b |= 0x8u;
            b &= ~0x20u;
        }
        if (now_s() < g_pkPressUntil && !(g_isInMenu && *g_isInMenu)) b |= 0x8u;   // MPVR_PAINKILLER_0900: the bottle at the mouth: the game's painkiller button
        extern bool g_mpeHover; if (grip_rule() && !gun_editor_active() && !g_mpeHover) {   // the right trigger pulled without the grip is "use" (not in the level editor: DEV237) (the game's square), latched at the pull so that letting go of the grip while firing is not a use
            static bool trigDown, useLatch;
            const int ah = aim_hand();   // the gun hand's trigger: the right one (axis 5) or, with the weapon in the left hand, the left one (axis 4)
            float rt = trigger_value(ah ? 5 : 4);
            if (rt < 0.3f) { trigDown = false; useLatch = false; }
            else if (rt >= 0.5f && !trigDown) { trigDown = true; useLatch = !grip_held(ah); LOG("MPVR_USE_DIAG_0910: hand %d trigger pulled %s (crouch %s)", ah, useLatch ? "without the grip: USE" : "with the grip: shoot", g_crouchOn ? "ON" : "off"); }
            if (useLatch && grip_held(ah)) useLatch = false;   // the grip came up while the trigger was held: that is a shot now, not a use
            if (useLatch) b |= 0x4u;
            {   // MPVR_OFFHAND_USE_0910: with a weapon in one hand, the empty hand opens doors and cabinets with its own trigger
                static bool oDown, oLatch;
                const int oh = 1 - ah;
                const float ot = trigger_value(oh ? 5 : 4);
                if (ot < 0.3f) { oDown = false; oLatch = false; }
                else if (ot >= 0.5f && !oDown) { oDown = true; oLatch = !grip_held(oh) && holster_hand_free(oh); if (oLatch) LOG("MPVR_OFFHAND_USE_0910: hand %d (empty) trigger: USE", oh); }
                if (oLatch && grip_held(oh)) oLatch = false;
                if (oLatch) b |= 0x4u;
            }
        } else if (g_classic936 && g_aimActive && !grip_rule() && !gun_editor_active() && !g_mpeHover && !(g_isInMenu && *g_isInMenu)) {   /* MPVR_CLASSIC_USE_1361: AIM WITH = CONTROLLER: an empty hand's trigger is "use" */
            static bool uDown[2], uLatch[2]; for (int h = 0; h < 2; h++) { const float t = trigger_value(h ? 5 : 4); const bool fr = !grip_held(h) && (holster_hand_free(h) || (!holster_blocks_weapon_buttons() && h != aim_hand() && !dual_wield_now()));
                if (t < 0.3f) uDown[h] = uLatch[h] = false; else if (t >= 0.5f && !uDown[h]) { uDown[h] = true; uLatch[h] = fr; if (fr) LOG("MPVR_CLASSIC_USE_1361: hand %d (empty) trigger: USE", h); }
                if (!fr) uLatch[h] = false; if (uLatch[h]) b |= 0x4u; }
        }
        if (g_aimActive && holster_blocks_weapon_buttons()) {
            b &= ~0xC0u;   // MPVR_HOLSTER_MODES_0955: WEAPON SELECTION = HOLSTERS: weapons come from the holsters; the right stick does not switch them
        } else if (g_aimActive && !g_vrTwoHandAttached) {
            b &= ~0xC0u;   // the grips raise the guns; they must not also switch weapons (the right stick's flicks do that)
            // With controller aiming the right stick's up/down is free: a flick up is the next weapon (the game's R1), a flick down the previous one (L1, like the left grip).
            static bool armed = true;
            static double until;
            static uint32_t bit;
            extern bool g_ceStickBusy, g_lighterStickBusy; float rx = g_ceStickBusy || g_lighterStickBusy ? 0.f : in.axes[2], ry = g_lighterStickBusy ? 0.f : in.axes[3];   // DEV583
            { extern bool gun_item_edit_active(); bool armory_calib_active(); bool am_grab_edit_active(); if (gun_item_edit_active() || armory_calib_active() || am_grab_edit_active()) rx = ry = 0.f; }   /* DEV512 */   // DEV325 / DEV388
            if (g_inject.active) { if (fabsf(g_inject.axes[2]) > fabsf(rx)) rx = g_inject.axes[2]; if (fabsf(g_inject.axes[3]) > fabsf(ry)) ry = g_inject.axes[3]; }
            double t = now_s();
            if (armed && fabsf(rx) < 0.5f && fabsf(ry) > 0.7f) { armed = false; until = t + 0.12; bit = ry < 0.f ? 0x80u : 0x40u; if (g_objLog) LOG("right stick flick: %s weapon", ry < 0.f ? "next" : "previous"); }
            if (fabsf(ry) < 0.3f) armed = true;
            if (t < until) b |= bit;
        }
    } else if (g_stereoOn && g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu)) {
        // MPVR_GRIP_NO_QUICKSAVE_DEV29: a scene shown flat (cutscene, scripted camera) in play: the right grip is no game button there
        // (the game took it as its R1 and tried to quicksave, e.g. in the prologue). Menus and the VR play above are unchanged.
        b &= ~0x80u;
        static bool r3Down;   // MPVR_CUTSCENE_R3_DEV31: in a story scene R3 (right stick click) switches VR / CINEMA SCREEN, one switch per press;
        const bool r3 = (b & 0x20u) != 0;   // it is not passed to the game there. L3 (Discman) and R3 elsewhere are unchanged.
        if (g_storyCine) { if (r3 && !r3Down) g_cutsceneMode = cutscene_camera::next_mode(g_cutsceneMode); b &= ~0x20u; }
        r3Down = r3;
    }
    // The game's menus navigate with the D-pad; Quest controllers have none, so while a menu is open
    // the left thumbstick also produces D-pad presses.
    if (g_isInMenu && *g_isInMenu) {
        // Use whichever stick is pushed further, so a missing/idle left controller doesn't matter.
        bool useRight = fabsf(in.axes[2]) + fabsf(in.axes[3]) > fabsf(in.axes[0]) + fabsf(in.axes[1]);
        float x = in.axes[useRight ? 2 : 0], y = in.axes[useRight ? 3 : 1];
        if (y < -0.5f) b |= 0x100;
        if (y > 0.5f) b |= 0x200;
        if (x < -0.5f) b |= 0x400;
        if (x > 0.5f) b |= 0x800;
    }
    if(g_vrTwoHandAttached)b&=~0xC0u; // support grip must never become weapon-next/previous
    b=vr_scope_filter_buttons(b,g_stereoOn&&g_isInGame&&*g_isInGame&&!(g_isInMenu&&*g_isInMenu)&&!g_panelOpen);
    return (int)b;
}
float trigger_value(int axis) {   // the left (4) or right (5) trigger, 0..1
    HostInput in;
    host_get_input(&in);
    float v = in.axes[axis];
    if (g_inject.active && g_inject.axes[axis] > v) v = g_inject.axes[axis];
    return v;
}
// With AIM WITH = CONTROLLER (GRIP) the grip raises the gun: a gun fires only while its own grip is held (the right trigger for the right gun, the left trigger for the
// left Beretta), and the right trigger without the grip is "use" (the game's square button). With AIM WITH = CONTROLLER the gun is always up and the triggers always fire.
bool grip_rule() { return g_aimActive && g_aimMode > 1.5f && g_stereoWorldPrev && g_stereoOn; }
bool grip_held(int hand) {   // 0 left, 1 right
    HostInput in;
    host_get_input(&in);
    uint32_t m = hand ? 0x80u : 0x40u;
    return (in.buttons & m) || (g_inject.active && (g_inject.buttons & m));
}
bool gun_editor_active();   // DEV237 (gun.cpp)
float mixed_tap1604();   /* MPVR_MIXED_TAP_DEV1604 (gun.cpp) */
float fire_value(int axis) {   // the left (4) or right (5) trigger as a shot: 0 while its grip is required and not held
    { extern bool g_mpeHover; if (g_mpeHover) return 0.f; }   // MPVR_MPEWIN_DEV1043: the ray on the editor window
    if (gun_editor_active()) return 0.f;   // DEV237: in the level editor the triggers select / place, they never shoot
    if (holster_stowed() || !holster_fire_allowed(axis == 5 ? 1 : 0)) return 0.f; // MPVR_PHYSICAL_FIRE_DEV182
    if (holster_blocks_empty_fire(axis==5?1:0)) return 0.f; // MPVR_EMPTY_DRAW_0912: no native auto-switch to pipe
    float v = trigger_value(axis);
    return grip_rule() && !grip_held(axis == 5 ? 1 : 0) ? 0.f : v;
}
// JUMP + STICK = SHOOT-DODGE: A together with a pushed move stick, in play. The game's shoot-dodge is its dodge modifier (the L2 axis, which Y also drives) plus a direction;
// jump plus a direction is the plain roll, which cannot shoot. The jump bit is hidden meanwhile so the game sees one clear request.
static bool jump_dodge_active() {
    if (g_jumpDodge < 0.5f || !g_stereoWorldPrev || !g_stereoOn || g_panelOpen || (g_isInMenu && *g_isInMenu)) return false;
    HostInput in;
    host_get_input(&in);
    if (g_cineMenuOn && g_isInMenu && *g_isInMenu) return 0; // all native actions are queued by the custom menu
    uint32_t magsys_saw_buttons(); uint32_t b = (in.buttons & ~holster_discman_buttons() & ~magsys_saw_buttons()) | (g_inject.active ? g_inject.buttons : 0);   // DEV236   /* DEV1127 */
    (void)b; if (!(now_s() < s_jumpUntil1487)) return false;   /* MPVR_L3_JUMP_DEV1487 */
    float lx = in.axes[0], ly = in.axes[1];
    if (g_inject.active) { if (fabsf(g_inject.axes[0]) > fabsf(lx)) lx = g_inject.axes[0]; if (fabsf(g_inject.axes[1]) > fabsf(ly)) ly = g_inject.axes[1]; } { extern bool g_roscoeWalk; if (g_roscoeWalk) lx = ly = 0.f; }   /* DEV1024 */
    return lx * lx + ly * ly > 0.25f;
}
float g_weaponHand = 0.f;
int aim_hand() { int h = holster_gun_hand(); if (h >= 0) return h; return g_weaponHand > 0.5f ? 0 : 1; }   // MPVR_HOLSTERS_0954: the hand that drew the gun
float g_btButton = 0.f;
float g_painkiller = 1.f;
// The pad bit that is bullet time: B (the game's circle), or a grip. A grip is only taken while it has no other job: the left grip raises the left Beretta (two guns) and the
// right grip raises the gun with AIM WITH = CONTROLLER (GRIP); then Y stays bullet time.
static uint32_t bullet_time_mask() {
    int src = (int)(g_btButton + 0.5f);
    auto gripFree = [](int hand) { return !grip_rule() || (hand != aim_hand() && !dual_wield_now()); };   // under the grip rule the gun hand's grip raises the gun, and with two guns both do
    if (src == 1 && gripFree(0)) return 0x40u;
    if (src == 2 && gripFree(1)) return 0x80u;
    return 0x2u;
}
static bool bullet_time_pressed() {
    HostInput in;
    host_get_input(&in);
    if (menu_guard()) return false;   // DEV389
    uint32_t m = bullet_time_mask();
    uint32_t magsys_saw_buttons(); const uint32_t sw = holster_discman_buttons() | magsys_saw_buttons();   // DEV236   /* DEV1127 */
    return ((in.buttons & ~sw & ~g_swallowButtons) & m) || (g_inject.active && (g_inject.buttons & m));   // DEV306: B that closed the VR menu is no bullet time
}
static float hk_gamepad_axis(int port, int axis) {
    HostInput in;
    host_get_input(&in);
    static int trigSwallow;   // DEV306: a trigger held when the VR menu (options panel or pause menu) closed does not shoot until it is let go
    {
        static bool was;
        const bool menu = g_panelOpen || (g_cineMenuOn && g_isInMenu && *g_isInMenu);
        if (menu) was = true;
        else if (was) { was = false; trigSwallow = (in.axes[4] > 0.3f ? 1 : 0) | (in.axes[5] > 0.3f ? 2 : 0); if (trigSwallow) LOG("MPVR_MENU_EXIT_DEV306: trigger held as the menu closed: hidden from the game until let go"); }
        if ((trigSwallow & 1) && in.axes[4] < 0.2f) trigSwallow &= ~1;
        if ((trigSwallow & 2) && in.axes[5] < 0.2f) trigSwallow &= ~2;
    }
    if (port != 0 || axis < 0 || axis > 5 || g_panelOpen) return 0.f;
    if (axis == 5 && trigSwallow) return 0.f;
    { extern bool gun_item_edit_active(); if ((axis == 2 || axis == 3) && gun_item_edit_active()) return 0.f; }   // DEV325
    // MPVR_MENU_POINTER_09542: the VR menu (main menu and pause) is worked with the hand pointer only; the hidden native menu must not see the sticks
    // (it moved its own selection and played its selection sound). Its real actions still come through cinemenu_bridge.
    if (g_cineMenuOn && g_isInMenu && *g_isInMenu) return 0.f;
    float v = in.axes[axis];
    if (g_inject.active && fabsf(g_inject.axes[axis]) > fabsf(v)) v = g_inject.axes[axis];
    if (g_stereoWorldPrev && g_stereoOn) {
        // The left trigger is a gun, not bullet time: B is bullet time (the game's own bullet time input is its left trigger axis). With two guns either trigger
        // makes the game fire (it fires both weapon sets); the set whose trigger is not pulled drops the shot (hk_ws_shoot_msg).
        { bool finger_editor_active(); if ((axis == 4 || axis == 5) && finger_editor_active()) return 0.f; }   // DEV417: the trigger picks fingers in the finger editor
        if (axis == 4) { bool bt = bullet_time_pressed() || jump_dodge_active(); if (g_objLog && bt) { static unsigned n; if (n++ % 30 == 0) LOG("bullet time input held (L2 axis answered 1.0)"); } return bt ? 1.f : 0.f; }
        if (axis == 5 && beretta_semi_active()) { beretta_bt_axis(); v = beretta_fire_axis(); }   // MPVR_BERETTA_SEMI_DEV8: one shot per trigger pull
        else if (axis == 5) v = beretta_bt_axis() > 0.5f || ingram_tap_axis() > 0.5f || mixed_tap1604() > 0.5f ? 1.f : dual_wield_now() && !second_weapon_on() ? fmaxf(fire_value(4), fire_value(5)) : fire_value(aim_hand() ? 5 : 4);   // the shot: the gun hand's trigger (MPVR_MIXED_DUAL_0955: a different second weapon fires from its own trigger, not through the game)
    }
    { bool am_grab_edit_active(); if ((axis == 2 || axis == 3) && am_grab_edit_active()) return 0.f; }   // DEV512
    if (axis == 2 && g_snapDeg < -0.5f && !(g_isInMenu && *g_isInMenu)) { static bool lg; if (!lg) { lg = true; LOG("MPVR_TURN_OFF_1204: turning OFF: the right stick does not turn the player"); } return 0.f; }   /* MPVR_TURN_OFF_1204 */
    { int holster_dm_stick1267(bool*); bool yb; if (holster_dm_stick1267(&yb) == 0 && (axis == 0 || (axis == 1 && yb))) return 0.f; }   /* MPVR_DISCMAN_HAND_1267: the left stick is the Discman's volume */
    { extern float g_loco1120; if ((axis == 0 || axis == 1) && g_loco1120 < 0.5f && !(g_isInMenu && *g_isInMenu)) { static bool lg; if (!lg) { lg = true; LOG("MPVR_LOCO_OFF_1120: locomotion OFF: the left stick does not move the player"); } return 0.f; } }
    { bool armory_calib_active(); bool finger_editor_active(); if (armory_calib_active() && (axis == 0 || axis == 1 || ((axis == 2 || axis == 3) && (!(g_aimActive && g_stereoWorldPrev) || finger_editor_active())))) return 0.f; }   /* DEV414: the finger editor: no turning while aiming either */   // DEV388: the sticks calibrate
    if (g_aimActive && g_stereoWorldPrev) {
        if (axis == 2) return g_aimOutX;  // the game camera is steered onto the controller's aim
        if (axis == 3) return g_aimOutY;
        if ((axis == 0 || axis == 1) && g_moveHead > 0.5f) {
            // Walk relative to the head: the game moves relative to its camera yaw, so turn the stick by the difference.
            float lx = in.axes[0], ly = in.axes[1];
            if (g_inject.active) { if (fabsf(g_inject.axes[0]) > fabsf(lx)) lx = g_inject.axes[0]; if (fabsf(g_inject.axes[1]) > fabsf(ly)) ly = g_inject.axes[1]; } { extern bool g_roscoeWalk; if (g_roscoeWalk) lx = ly = 0.f; }   /* DEV1024 */
            { extern float g_wallMove[2]; if (fabsf(g_wallMove[0]) > fabsf(lx)) lx = g_wallMove[0]; if (fabsf(g_wallMove[1]) > fabsf(ly)) ly = g_wallMove[1]; }   // MPVR_WALL_MOVE_0910
            { extern float g_stickMagNow; extern double g_stickMagT; g_stickMagNow = fmaxf(fabsf(lx), fabsf(ly)); g_stickMagT = now_s(); }   // DEV220
            float r = lx, f = -ly;
            float yh = g_headYawWorld, yc = g_camYawNow;
            float wx = r * -cosf(yh) + f * -sinf(yh), wz = r * sinf(yh) + f * -cosf(yh);  // world direction (R(y) = (-cos y, sin y), F(y) = (-sin y, -cos y))
            float rp = wx * -cosf(yc) + wz * sinf(yc), fp = wx * -sinf(yc) + wz * -cosf(yc);
            { extern float g_wallWalk[2]; if (fabsf(g_wallWalk[0]) > fabsf(rp)) rp = g_wallWalk[0]; if (fabsf(g_wallWalk[1]) > fabsf(fp)) fp = g_wallWalk[1]; }
            { extern float g_bodyFollow[2]; if (fabsf(g_bodyFollow[0]) > fabsf(rp)) rp = g_bodyFollow[0]; if (fabsf(g_bodyFollow[1]) > fabsf(fp)) fp = g_bodyFollow[1]; }   // DEV220   // MPVR_WALL_LEAN_0910: walking after the lean (camera frame)
            extern float g_crouchSpeed; float out = (axis == 0 ? rp : -fp) * (g_crouchOn ? fmaxf(0.2f, g_crouchSpeed * 0.01f) : 1.f);   /* DEV496: crouched: slower */
            if (g_objLog && axis == 0 && (fabsf(lx) > 0.1f || fabsf(ly) > 0.1f)) { static unsigned n; if (n++ % 30 == 0) LOG("walk: stick (%.2f %.2f) head %.1f cam %.1f -> game stick (%.2f %.2f)", lx, ly, yh * 57.2958f, yc * 57.2958f, rp, -fp); }
            return fabsf(out) > 0.15f ? out : 0.f;
        }
    }
    if (axis == 2 && g_snapDeg > 0.f && g_stereoWorldPrev) return g_snapActive ? (float)g_snapDir : 0.f;  // snap turning
    if ((axis == 0 || axis == 1) && g_crouchOn && g_stereoWorldPrev) { extern float g_crouchSpeed; v *= fmaxf(0.2f, g_crouchSpeed * 0.01f); }   // DEV496
    return fabsf(v) > 0.15f ? v : 0.f;
}

void controls_install() {
    LOG("MPVR_CZ_V18_9_11_BULLET_TIME_B_20261018 - Bullet Time B, Y circle (gameplay only)");
    hook("_Z25WarGamepad_GetGamepadTypei", (void*)hk_gamepad_type);
    hook("_Z28WarGamepad_GetGamepadButtonsi", (void*)hk_gamepad_buttons);
    hook("_Z25WarGamepad_GetGamepadAxisii", (void*)hk_gamepad_axis);
    {   // MPVR_CROUCH_0910
        uint8_t* ctl = (uint8_t*)dlsym(g_lib, "_ZN24MaxPayne_ConfiguredInput10sm_controlE");
        const char* bn = "_ZNK21MaxPayne_InputControl9getButtonEi"; const char* fn = "_ZNK21MaxPayne_InputControl8getFloatEv";
        void* b1 = dlsym(g_lib, bn); void* f1 = dlsym(g_lib, fn);
        g_crouchCtl = ctl ? ctl + 0x118 : nullptr;
        const bool ok = g_crouchCtl && b1 && f1 && hook_symbol_size(g_libName, bn) >= 32 && hook_symbol_size(g_libName, fn) >= 32 &&
                        hook_trampoline(b1, (void*)hk_ic_button, (void**)&orig_ic_button) && hook_trampoline(f1, (void*)hk_ic_float, (void**)&orig_ic_float);
        if (!ok) g_crouchCtl = nullptr;
        LOG("MPVR_CROUCH_0910: R3 crouch %s", ok ? "ENABLED" : "off (symbols missing)");
    }
}

bool vr_crouch_on() { return g_crouchOn; }
float g_crouchSpeed = 45.f;   // DEV496: CROUCH WALK SPEED (%)   // MPVR_CAM_STILL_DIAG_0910
