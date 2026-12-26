const char* mpvr_mode_sfx943();   /* DEV943: "_classic" in CLASSIC */
// The gun: carrying each weapon in Max's hands to the controller for the eye renders, and the hooks that make its effects, bullets and (with two guns)
// muzzle flashes and sounds follow it. Moved out of game.cpp unchanged.

#include "gun.h"
#include "world_grab_policy.h"
#include "pickup_surface.h"

#include "pickup_bounds_abi.h"
#include "bounds_dispatch.h"
#include "ammo_mesh_bounds.h"
#include "hold_reanchor.h"

#include <dlfcn.h>
#include <math.h>
#include <cmath>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <strings.h>   // strcasecmp (MPVR_BERETTA_FX_DEV9)

#include "controls.h"
#include "holsters.h"   // MPVR_HOLSTERS_0954
#include "hook.h"
#include "host.h"
#include "internal.h"
#include "quat.h"
#define MPVR_SHOT_CAL_IMPLEMENTATION
#include "shot_calibration.h"
#undef MPVR_SHOT_CAL_IMPLEMENTATION

static uintptr_t (*orig_ws_loc)(void*, void**, float*);
void* g_playerWs[16];        // every weapon set the game updates with the player as owner (it keeps one per weapon slot)
int g_nPlayerWs;
static bool is_player_ws(const void* s) { for (int i = 0; i < g_nPlayerWs; i++) if (g_playerWs[i] == s) return true; return false; }
void* g_wsPart[16];          // for each of those sets: the main drawn part of its weapon object, as the scene last asked for it
const void* g_wsPartRoot[16];
int g_wsPartDepth[16];
bool g_dualLeft;             // two guns (Dual Berettas): the left one is in the left controller, which gets an aim line too

// ---- the weapon follows the right controller ---------------------------------------------------------------------------------
// Max's body is not drawn in first person; the weapon is its own scene object (the game's X_WeaponSet::getObjectToRender), so carrying it to the controller
// is a rigid move of that object's matrix (and of its effects and bullets) for the eye renders; see GunT below.
float g_gunAtHand = 1.f;            // 1 = the gun is drawn in the controller's hand
float g_gunOff[3] = {-0.010f, -0.020f, -0.030f};   // from the controller to the gun's grip, controller-local right/up/forward (m)
// One rigid move per gun in the player's hands (two for the Dual Berettas): p' = (p - from) * dr + to carries the game's weapon object, its effects and its bullets
// to the controller; eye is where a bullet's collision check starts (about the shoulder), ctrl the controller's frame (right, up, forward rows).
GunT g_gun[2];
// MPVR_CZ_V18_9_13_REAL_TWO_HAND_AIM_20261019
// Shared tracked-hand state: owned by the native gun renderer.
extern float g_twoGrabR;   // DEV641 (settings.cpp)
bool g_vrTwoHandAttached=false;
int g_vrTwoHandSupport=-1;
double g_twoHandLastT; int g_twoHandLastSupport = -1;   // MPVR_BARREL_HOLD_0910: the last two-hand hold (holsters.cpp hand-over)
static struct ContinuedFore{int hand=-1,weapon=-1;}g_continuedFore;
static bool g_twoHandBroken;   // MPVR_TWOHAND_LATCH_0910 (vr_twohand_pose)
static struct { int hand = -1, key = 0; double t = 0.0; } g_frontPick;   /* DEV658 */ static int g_bhWeaponId = -1; // captured transform belongs to this weapon, not merely its hand/set
static float g_bhRot[9], g_bhPos[3]; static int g_bhSupport = -1;   // the gun in the support hand's frame (world rows), while both hands hold it
static struct ForeholdTransfer{int from=-1,to=-1,weapon=-1;}g_foreholdTransfer;
int g_frontSeatHand = -1;   // DEV725
static void mc_to_bh(const float* Mc) {   // DEV755: the controller's axes (Z back) to the engine's hand frame (hand_world: Z forward), the model's Z (back) to the engine's forward
    for (int a = 0; a < 3; a++) { const float sg = a == 2 ? -1.f : 1.f; g_bhRot[a * 3] = sg * Mc[a * 4]; g_bhRot[a * 3 + 1] = sg * Mc[a * 4 + 1]; g_bhRot[a * 3 + 2] = -sg * Mc[a * 4 + 2]; }
    g_bhPos[0] = Mc[12] * g_worldScale; g_bhPos[1] = Mc[13] * g_worldScale; g_bhPos[2] = -Mc[14] * g_worldScale;
}
void gun_front_pick_set(int h, int key) { g_frontPick.hand = h; g_frontPick.key = key; g_frontPick.t = now_s(); LOG("MPVR_FRONT_PICK_DEV691: hand %d keeps key %d by its front: the calibrated place", h, key); }
bool gun_rear_near(int from, int to);   // DEV700 (below)
bool gun_transfer_forehold(int from,int to,int weapon){
    if(from<0||from>1||to<0||to>1||from==to||g_bhSupport!=from||g_bhWeaponId!=weapon)return false;
    g_foreholdTransfer={from,to,weapon};return true;
}
int g_vrTwoHandMain=-1;
float g_vrTwoHandTargetPos[3]={0.f,0.f,0.f};
static struct { uint8_t* obj; float rot[9], pos[3]; bool saved; } g_wpnSaved[2];   // each weapon object's local matrix as the game set it this frame
static GunT* gun_for(const void* ws) { for (int i = 0; i < 2; i++) if (g_gun[i].valid && g_gun[i].ws == ws) return &g_gun[i]; return nullptr; }
bool dual_wield_now() { return g_gun[0].valid && g_gun[1].valid && g_gun[0].ws != g_gun[1].ws; }


// The right controller in the game world (Max's room), carried like the eyes: its right/up/forward axes and its position.
void hand_world(const HostHand& hand, const CamSave& base, float cax[3][3], float Pc[3]) {
    const float* R0 = &base.rot[0];
    const float* R1 = &base.rot[3];
    const float* R2 = &base.rot[6];
    float c = cosf(-g_refYaw), sn = sinf(-g_refYaw);
    float d[3] = {hand.pos[0] - g_refPos[0], hand.pos[1] - g_refPos[1], hand.pos[2] - g_refPos[2]};
    float rel[3] = {d[0] * c + d[2] * sn, d[1], -d[0] * sn + d[2] * c};
    Quat qy = {0, sinf(-g_refYaw * 0.5f), 0, cosf(-g_refYaw * 0.5f)};
    Quat qr = qmul(qy, Quat{hand.quat[0], hand.quat[1], hand.quat[2], hand.quat[3]});
    const float ax[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, -1}};
    for (int i = 0; i < 3; i++) {
        float v[3];
        qrot(qr, ax[i], v);
        v[2] = -v[2];
        for (int k = 0; k < 3; k++) cax[i][k] = v[0] * R0[k] + v[1] * R1[k] + v[2] * R2[k];
    }
    float rig[3] = {(rel[0] + g_leanCorr[0]) * g_worldScale, (rel[1] + g_leanCorr[1]) * g_worldScale, (-rel[2] + g_leanCorr[2]) * g_worldScale};
    for (int k = 0; k < 3; k++) Pc[k] = base.pos[k] + rig[0] * R0[k] + rig[1] * R1[k] + rig[2] * R2[k];
}
// The game's own frame of the gun in Max's room: X_WeaponSet::getObjectToRender puts the weapon object at (the bone offset the character stored in the
// set at +0x2e0) x (the set's own transform, the owner's position and rotation). Rows are the rotation, translation last (row vectors).
static bool weapon_frame(void* ws, float Grot[9], float Gpos[3]) {
    typedef const float* (*GetTFn)(const void*);
    static auto getT = (GetTFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase12getTransformEv");
    if (!ws || !getT) return false;
    const float* B = (const float*)((const uint8_t*)ws + 0x2e0);
    const float* T = getT(ws);
    if (!T) return false;
    for (int i = 0; i < 12; i++) if (!isfinite(B[i]) || !isfinite(T[i])) return false;
    for (int i = 0; i < 3; i++)
        for (int k = 0; k < 3; k++) Grot[i * 3 + k] = B[i * 3] * T[k] + B[i * 3 + 1] * T[3 + k] + B[i * 3 + 2] * T[6 + k];
    for (int k = 0; k < 3; k++) Gpos[k] = B[9] * T[k] + B[10] * T[3 + k] + B[11] * T[6 + k] + T[9 + k];
    return true;
}
// A part of a weapon object (whatever the scene draws under the root): its rotation relative to the root, the local rows of the part and of its parents
// up to, but not including, the root (row vectors: world = part * parent * ... * root).
static bool part_rel(const void* part, const void* root, float rel[9]) {
    float r[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    const void* a = part;
    for (int n = 0; a && a != root && n < 12; n++) {
        const float* L = (const float*)((const uint8_t*)a + 0x58);
        float t[9];
        for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) t[i * 3 + k] = r[i * 3] * L[k] + r[i * 3 + 1] * L[3 + k] + r[i * 3 + 2] * L[6 + k];
        memcpy(r, t, 36);
        a = *(void* const*)((const uint8_t*)a + 0x130);
    }
    if (a != root) return false;
    memcpy(rel, r, 36);
    return true;
}
// The nearest signed axis permutation: each row becomes the axis it points along most. False when two rows pick the same axis.
static bool snap_axes(const float in[9], float out[9]) {
    int used = 0;
    for (int i = 0; i < 3; i++) {
        int best = 0;
        for (int k = 1; k < 3; k++) if (fabsf(in[i * 3 + k]) > fabsf(in[i * 3 + best])) best = k;
        if (used & (1 << best)) return false;
        used |= 1 << best;
        for (int k = 0; k < 3; k++) out[i * 3 + k] = 0.f;
        out[i * 3 + best] = in[i * 3 + best] >= 0.f ? 1.f : -1.f;
    }
    return true;
}
// Carries each gun in Max's hands to a controller. The weapon's animation tilts the barrel against the weapon object's root (the shotgun's idle pose pitches it
// about 10 degrees, its firing pose does not), so it is the barrel part that is aligned: its rotation relative to the root, snapped to its clean axis form (the pose it
// has when it fires), must end up as the same thing relative to the controller's frame. One gun goes to the right controller; with two (Dual Berettas) the one on
// Max's right does, the other goes to the left controller.
// Real two-hand pump/rifle aiming. Keep the original one-hand placement
// unchanged when the supporting grip is released or a dual/pistol is held.
// MPVR_JACKHAMMER_09560: the Jackhammer's engine weapon id, looked up by its inventory name like the sniper scope does
// (the long-gun list below holds fixed ids only). The other ids are logged once for reference.
static int vr_jackhammer_id() {
    static auto getPlayer=(const void*(*)())dlsym(g_lib,"_Z25Helper_GetPlayerCharacterv");
    static auto arsenal=(const void*(*)(const void*))dlsym(g_lib,"_ZNK11X_Character16getWeaponArsenalEv");
    static auto byName=(int(*)(const void*,const char*))dlsym(g_lib,"_ZNK15X_WeaponArsenal17getWeaponIDByNameEPKc");
    static const void* lastArsenal;
    static int id=-1;
    const void* pl=getPlayer?getPlayer():nullptr;
    const void* ar=pl&&arsenal?arsenal(pl):nullptr;
    if(ar&&byName&&ar!=lastArsenal){
        lastArsenal=ar;id=byName(ar,"jackhammer");
        LOG("MPVR_JACKHAMMER_09560: weapon ids jackhammer=%d pumpshotgun=%d sawedshotgun=%d mp5=%d sniper=%d m79=%d",
            id,byName(ar,"pumpshotgun"),byName(ar,"sawedshotgun"),byName(ar,"mp5"),byName(ar,"sniper"),byName(ar,"m79"));
    }
    return id;
}
bool magsys_saw_open1468(int h);   /* MPVR_SAWED_TWO_HAND_DEV1468 */
static bool vr_twohand_long_gun(const int weaponId) {
    return weaponId==7 || weaponId==10 || (weaponId==6 && !magsys_saw_open1468(0) && !magsys_saw_open1468(1)) ||   // MPVR_SAWED_TWO_HAND_DEV1468: the sawed-off (6) too, closed
           weaponId==13 || weaponId==14 || weaponId==15 ||
           (weaponId>=0 && weaponId==vr_jackhammer_id());
}
static void vr_twohand_release() {
    g_continuedFore={};
    g_vrTwoHandAttached=false;
    g_vrTwoHandSupport=-1;
    g_vrTwoHandMain=-1;
}
extern float g_pumpD[2];   /* MPVR_PUMP_HAND_DEV1064 */
static void vr_twohand_pose(const HostHand hands[2], const CamSave& base,
                            int main, void* weaponSet,
                            float cax[3][3], const float Pc[3]) {
    static void* previousSet=nullptr;
    static int previousWeaponId=-1;
    const int support=1-main;
    // MPVR_FRONT_GRIP_DEV187: a hand already holding another weapon/prop cannot
    // automatically become this weapon's supporting hand during native set changes.
    { int magsys_hand_key_mv(int); if(magsys_hand_key_mv(support)>=0){ if(g_vrTwoHandAttached) LOG("MPVR_MAG_SAME_DEV1213: hand %d holds a magazine / shell / charging part: no two-hand hold (as the house)", support); vr_twohand_release(); return; } }   /* DEV1213 */
    if(holster_blocks_weapon_buttons() && !holster_hand_free(support)){
        vr_twohand_release();return;
    }
    const int weaponId=*(const int*)((const uint8_t*)weaponSet+0x2d0);
    const bool continued=g_continuedFore.hand==support&&g_continuedFore.weapon==weaponId;
    if(weaponSet!=previousSet || weaponId!=previousWeaponId ||
       (g_vrTwoHandAttached && g_vrTwoHandMain!=main)) {
        vr_twohand_release();
        previousSet=weaponSet;
        previousWeaponId=weaponId;
    }
    if(!vr_twohand_long_gun(weaponId) || !hands[main].valid ||
       !hands[support].valid || !grip_held(support)) {
        vr_twohand_release();
        if(!hands[support].valid || !grip_held(support)) g_twoHandBroken=false;   // MPVR_TWOHAND_LATCH_0910: the support grip is up: a new hold may attach
        return;
    }
    // Fore-end is further up the barrel than the v18.9.12 visual latch.
    // Coordinates here are OpenXR LOCAL metres, same as HostHand.pos.
    // Shotgun brown sliding wooden pump: ~32 cm in front of the main grip.
    // Other long guns keep the support closer to their actual foregrip.
    const bool jackhammer = weaponId>=0 && weaponId==vr_jackhammer_id();   // MPVR_JACKHAMMER_09560
    float pumpDistance = jackhammer ? .250f :
                               (weaponId==6) ? .320f :
                               (weaponId==10) ? .280f : .340f;
    const float foreLocal[3]={-.015f,-.015f,-pumpDistance};
    const Quat mq={hands[main].quat[0],hands[main].quat[1],
                   hands[main].quat[2],hands[main].quat[3]};
    float foreDelta[3];qrot(mq,foreLocal,foreDelta);
    float handDelta[3], handDistance2=0.f, error2=0.f;
    for(int j=0;j<3;++j){
        const float expected=hands[main].pos[j]+foreDelta[j];
        const float difference=hands[support].pos[j]-expected;
        error2+=difference*difference;
        handDelta[j]=hands[support].pos[j]-hands[main].pos[j];
        handDistance2+=handDelta[j]*handDelta[j];
    }
    if(continued)pumpDistance=sqrtf(handDistance2); // retain the already-held physical front contact
    // Entry requires touch near pump; once grabbed, allow movement and aiming.
    if(jackhammer && !g_vrTwoHandAttached){   // MPVR_JACKHAMMER_09560: why the grip does or does not attach, at most once a second
        static double t;const double now=now_s();
        if(now-t>1.0){t=now;LOG("MPVR_JACKHAMMER_09560: support grip held, %.0f cm from the fore-grip point (attach within 24), hands %.0f cm apart",sqrtf(error2)*100.f,sqrtf(handDistance2)*100.f);}
    }
    if(g_twoHandBroken)return;   // MPVR_TWOHAND_LATCH_0910: it broke while this support grip was held: not again until the grip is pressed anew
    if(!continued && !g_vrTwoHandAttached){
        float a[3][3],p[3],local[3];hand_world(hands[support],base,a,p);
        for(int j=0;j<3;j++)p[j]-=g_worldScale*(.015f*a[1][j]+.06f*a[2][j]);
        for(int j=0;j<3;j++){local[j]=0;for(int k=0;k<3;k++)local[j]+=(p[k]-Pc[k])*cax[j][k]/g_worldScale;}local[2]=-local[2];
        { const float ez[3]={0.f,0.f,1.f}; float mz[3]; qrot(mq,ez,mz); const float l=sqrtf(handDistance2), along=-(handDelta[0]*mz[0]+handDelta[1]*mz[1]+handDelta[2]*mz[2]); int armory_front_zone_raw(const HostHand*,int,int); extern int g_repHeld[2]; const int z981=armory_front_zone_raw(hands,main,g_repHeld[main]); if(z981==0)return; if(z981<0&&(l<.12f||l>.8f||along<.6f*l||l*l-along*along>g_twoGrabR*g_twoGrabR*1e-4f||l*l-.84f*along+.1764f>.01f))return; }   /* DEV724: only at the front */   // DEV584: as the menu (armory.h supports): in front of the main hand, along the barrel, 12 - 80 cm
    }
    auto breakHold=[&](const char* why){ if(g_vrTwoHandAttached){ LOG("MPVR_TWOHAND_LATCH_0910 MPVR_TWOHAND_FREE_1252: two-hand hold ends (%s): the front hand catches it again by itself", why); } vr_twohand_release(); };
    { const float lo1251=g_vrTwoHandAttached?.05f:.12f, hi1251=g_vrTwoHandAttached?1.0f:.85f;   /* MPVR_TWOHAND_KEEP_1251 */
      if(handDistance2<lo1251*lo1251 || handDistance2>hi1251*hi1251){breakHold("hands too close / far");return;} }
    float supportAxes[3][3], supportWorld[3];
    hand_world(hands[support],base,supportAxes,supportWorld);
    float targetForward[3], len2=0.f;
    for(int j=0;j<3;++j){targetForward[j]=supportWorld[j]-Pc[j];len2+=targetForward[j]*targetForward[j];}
    if(len2<1.e-8f){vr_twohand_release();return;}
    const float inv=1.f/sqrtf(len2);
    float facing=0.f;
    for(int j=0;j<3;++j){targetForward[j]*=inv;facing+=targetForward[j]*cax[2][j];}
    if(!continued && facing<(g_vrTwoHandAttached?-.3f:.15f)){breakHold("the gun turned away from the front hand");return;}   /* MPVR_TWOHAND_KEEP_1251: held = only when reversed */ // avoid reversing the gun
    // Two physical attachment points: the BACK/grip follows the primary
    // hand exactly; the FRONT/pump follows the supporting hand and steers
    // pitch and yaw. The weapon is rigid (the rear half does not bend).
    // Preserve the primary controller's roll. Works left- or right-handed.
    float fw[3],right[3],up[3];
    // DEV642: the moment it is taken nothing moves: the support hand's place in the gun's own axes is kept, the gun turns only as the hand moves from there
    static float u0[3]={0.f,0.f,1.f}; float A1[3], A2[3], gunT[3]={0.f,0.f,0.f};
    if(!g_vrTwoHandAttached){ if(continued){u0[0]=0.f;u0[1]=0.f;u0[2]=1.f;{ void armory_two_force(int, int); int holster_ground_key(int); armory_two_force(main, holster_ground_key(weaponId)); LOG("MPVR_TWO_FORCE_DEV722: hand %d took it back: the front hand steers it at once", main); }} else { for(int a0=0;a0<3;a0++){u0[a0]=0.f;for(int j=0;j<3;++j)u0[a0]+=targetForward[j]*cax[a0][j];} LOG("MPVR_TWOHAND_DEV642: taken %.1f deg off the barrel, %.0f cm from the main hand: nothing moves",acosf(fmaxf(-1.f,fminf(1.f,u0[2])))*57.2958f,sqrtf(handDistance2)*100.f); } }
    { A1[0]=u0[2]; A1[1]=0.f; A1[2]=-u0[0]; const float a1=sqrtf(A1[0]*A1[0]+A1[2]*A1[2]); float E1[3]={cax[1][1]*targetForward[2]-cax[1][2]*targetForward[1],cax[1][2]*targetForward[0]-cax[1][0]*targetForward[2],cax[1][0]*targetForward[1]-cax[1][1]*targetForward[0]}; float e1=sqrtf(E1[0]*E1[0]+E1[1]*E1[1]+E1[2]*E1[2]);
      if(e1<1.e-4f){ /* MPVR_TWOHAND_FREE_1252: the main hand twisted, its up along the gun: use its right axis */
        E1[0]=cax[0][1]*targetForward[2]-cax[0][2]*targetForward[1];E1[1]=cax[0][2]*targetForward[0]-cax[0][0]*targetForward[2];E1[2]=cax[0][0]*targetForward[1]-cax[0][1]*targetForward[0];
        e1=sqrtf(E1[0]*E1[0]+E1[1]*E1[1]+E1[2]*E1[2]); }
      if(a1<1.e-4f||e1<1.e-4f){vr_twohand_release();return;}
      for(int j=0;j<3;++j){A1[j]/=a1;E1[j]/=e1;}
      const float E2[3]={targetForward[1]*E1[2]-targetForward[2]*E1[1],targetForward[2]*E1[0]-targetForward[0]*E1[2],targetForward[0]*E1[1]-targetForward[1]*E1[0]};
      A2[0]=u0[1]*A1[2]-u0[2]*A1[1];A2[1]=u0[2]*A1[0]-u0[0]*A1[2];A2[2]=u0[0]*A1[1]-u0[1]*A1[0];
      for(int j=0;j<3;++j){right[j]=A1[0]*E1[j]+A2[0]*E2[j]+u0[0]*targetForward[j];up[j]=A1[1]*E1[j]+A2[1]*E2[j]+u0[1]*targetForward[j];fw[j]=A1[2]*E1[j]+A2[2]*E2[j]+u0[2]*targetForward[j];} }
    { static float q0M[4], q0S[4];   /* MPVR_GAME_ROLL_1247: the front hand rolls the weapon too, as in the house */
      auto tw = [&](const float* q, const float* c0) { const float cx = -c0[0], cy = -c0[1], cz = -c0[2], cw = c0[3]; const float x = q[3] * cx + q[0] * cw + q[1] * cz - q[2] * cy, y = q[3] * cy - q[0] * cz + q[1] * cw + q[2] * cx, z = q[3] * cz + q[0] * cy - q[1] * cx + q[2] * cw; float w = q[3] * cw - q[0] * cx - q[1] * cy - q[2] * cz; float sv = x * fw[0] + y * fw[1] + z * fw[2]; if (w < 0.f) { w = -w; sv = -sv; } return 2.f * atan2f(sv, w); };
      const float* qM = hands[main].quat; const float* qS = hands[support].quat;
      if (!g_vrTwoHandAttached) { memcpy(q0M, qM, 16); memcpy(q0S, qS, 16); }
      const float Tr = tw(qM, q0M), Tf0 = tw(qS, q0S), Tf = fabsf(Tf0) <= .2094f ? 0.f : Tf0 - (Tf0 > 0.f ? .2094f : -.2094f);   /* MPVR_GAME_ROLL_1248: 12 deg */ const float t = Tr * Tf > 0.f ? (fabsf(Tr) > fabsf(Tf) ? Tr : Tf) : Tr + Tf; const float ar = fmaxf(-1.2f, fminf(1.2f, t - Tr));
      if (ar != 0.f) { const float co = cosf(ar), si = sinf(ar); float r2[3], u2[3]; for (int j = 0; j < 3; j++) { r2[j] = right[j] * co + up[j] * si; u2[j] = up[j] * co - right[j] * si; } memcpy(right, r2, 12); memcpy(up, u2, 12);
        static double lg; if (now_s() - lg > 1.0) { lg = now_s(); LOG("MPVR_GAME_ROLL_1247: the front hand rolls the weapon %.0f deg (front hand turned %.0f, main %.0f)", ar * 57.3f, Tf0 * 57.3f, Tr * 57.3f); } } }

    { const float tl=sqrtf(handDistance2); const float ey[3]={0.f,1.f,0.f}; float upT[3]; qrot(mq,ey,upT); const float E3[3]={handDelta[0]/tl,handDelta[1]/tl,handDelta[2]/tl}; float E1[3]={E3[1]*upT[2]-E3[2]*upT[1],E3[2]*upT[0]-E3[0]*upT[2],E3[0]*upT[1]-E3[1]*upT[0]}; const float e1=sqrtf(E1[0]*E1[0]+E1[1]*E1[1]+E1[2]*E1[2])+1.e-6f; for(int j=0;j<3;++j)E1[j]/=e1; const float E2[3]={E1[1]*E3[2]-E1[2]*E3[1],E1[2]*E3[0]-E1[0]*E3[2],E1[0]*E3[1]-E1[1]*E3[0]}; for(int j=0;j<3;++j)gunT[j]=A1[2]*E1[j]+A2[2]*E2[j]+u0[2]*E3[j]; }   // the barrel in tracking space, for the virtual hand
    { static bool on1254, rec1254; static float aF[3], aU[3], hF[3], hU[3], oF[3], oU[3]; static double tl1254;   /* MPVR_SNIPER_STEADY_1254 */
      int armory_rep_of(int); int holster_ground_key(int); const bool sn = armory_rep_of(holster_ground_key(weaponId)) == 8, tr = sn && trigger_value(support ? 5 : 4) > .5f;
      auto nrm = [](float* v) { const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (l > 1e-6f) for (int j = 0; j < 3; j++) v[j] /= l; };
      auto crs = [](const float* a, const float* b, float* o) { o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0]; };
      if (tr && !on1254) { on1254 = true; memcpy(hF, fw, 12); memcpy(hU, up, 12); if (!rec1254) { memcpy(oF, fw, 12); memcpy(oU, up, 12); } rec1254 = false; memcpy(aF, oF, 12); memcpy(aU, oU, 12); LOG("MPVR_SNIPER_STEADY_1254 MPVR_SNIPER_STEADY_1256: hand %d trigger: steady aim ON (35 %% turn, smoothed)", support); }
      if (!tr && on1254) { on1254 = false; rec1254 = true; LOG("MPVR_SNIPER_STEADY_1254: steady aim off: easing back into the hands"); }
      float tF[3], tU[3]; memcpy(tF, fw, 12); memcpy(tU, up, 12); float al = 1.f;
      if (on1254) {   /* the turn from (hF,hU) to (fw,up), halved, put on the anchor */
        float r0[3], r1[3]; crs(hU, hF, r0); crs(up, fw, r1); const float B0[3][3] = {{r0[0], r0[1], r0[2]}, {hU[0], hU[1], hU[2]}, {hF[0], hF[1], hF[2]}}, B1[3][3] = {{r1[0], r1[1], r1[2]}, {up[0], up[1], up[2]}, {fw[0], fw[1], fw[2]}};
        float R[3][3]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { R[i][j] = 0.f; for (int k = 0; k < 3; k++) R[i][j] += B1[k][i] * B0[k][j]; }
        float qw = sqrtf(fmaxf(0.f, 1.f + R[0][0] + R[1][1] + R[2][2])) * .5f, qx = copysignf(sqrtf(fmaxf(0.f, 1.f + R[0][0] - R[1][1] - R[2][2])) * .5f, R[2][1] - R[1][2]), qy = copysignf(sqrtf(fmaxf(0.f, 1.f - R[0][0] + R[1][1] - R[2][2])) * .5f, R[0][2] - R[2][0]), qz = copysignf(sqrtf(fmaxf(0.f, 1.f - R[0][0] - R[1][1] + R[2][2])) * .5f, R[1][0] - R[0][1]);
        { const float n0 = sqrtf(qw * qw + qx * qx + qy * qy + qz * qz); qw /= n0; qx /= n0; qy /= n0; qz /= n0; if (qw < 0.f) { qw = -qw; qx = -qx; qy = -qy; qz = -qz; }   /* MPVR_SNIPER_STEADY_1256: 35 % of the turn */
          const float ha = acosf(fminf(1.f, qw)), sa = sinf(ha); const float hb = ha * .35f; const float k = sa > 1e-6f ? sinf(hb) / sa : .35f; qx *= k; qy *= k; qz *= k; qw = cosf(hb); }
        auto rot = [&](const float* v, float* o) { const float tx = 2.f * (qy * v[2] - qz * v[1]), ty = 2.f * (qz * v[0] - qx * v[2]), tz = 2.f * (qx * v[1] - qy * v[0]); o[0] = v[0] + qw * tx + (qy * tz - qz * ty); o[1] = v[1] + qw * ty + (qz * tx - qx * tz); o[2] = v[2] + qw * tz + (qx * ty - qy * tx); };
        rot(aF, tF); rot(aU, tU); al = .14f; }
      else if (rec1254) { al = .25f; float d = 0.f; for (int j = 0; j < 3; j++) d += oF[j] * fw[j]; if (d > .99996f) rec1254 = false; }
      if (on1254 || rec1254) { for (int j = 0; j < 3; j++) { oF[j] += (tF[j] - oF[j]) * al; oU[j] += (tU[j] - oU[j]) * al; } nrm(oF); float t3[3]; crs(oF, oU, t3); crs(t3, oF, oU); nrm(oU);
        float c0[3]; crs(up, fw, c0); const float sg = c0[0] * right[0] + c0[1] * right[1] + c0[2] * right[2] < 0.f ? -1.f : 1.f; memcpy(fw, oF, 12); memcpy(up, oU, 12); crs(up, fw, right); nrm(right); for (int j = 0; j < 3; j++) right[j] *= sg;
        if (now_s() - tl1254 > 2.0) { tl1254 = now_s(); float d = 0.f; for (int j = 0; j < 3; j++) d += oF[j] * tF[j]; LOG("MPVR_SNIPER_STEADY_1254: %s, the rifle %.1f deg from its steady aim", on1254 ? "steady" : "easing back", acosf(fminf(1.f, d)) * 57.3f); } }
      else { memcpy(oF, fw, 12); memcpy(oU, up, 12); } }
    for(int j=0;j<3;++j){cax[0][j]=right[j];cax[1][j]=up[j];cax[2][j]=fw[j];}
    // Virtual offhand follows the REAL gun at the brown pump wood. Its mesh,
    // sleeve and watch translate together, without modifying wrist rotation.
    (void)0;   // DEV642
    for(int j=0;j<3;++j)
        g_vrTwoHandTargetPos[j]=hands[main].pos[j]+gunT[j]*(pumpDistance-(!continued&&weaponId==7&&main>=0&&main<2?g_pumpD[main]:0.f));   // DEV642: on the barrel; DEV1064: back with the forend
    // Tiny upward offset is relative to main controller for pump contact.
    const float palmLiftLocal[3]={0.f,.027f,0.f};
    float palmLift[3];qrot(mq,palmLiftLocal,palmLift);
    for(int j=0;j<3;++j)g_vrTwoHandTargetPos[j]+=palmLift[j];
    if(!g_vrTwoHandAttached)
        LOG("MPVR_CZ_V18_9_13_REAL_TWO_HAND_AIM_20261019: offhand pump grip active");
    g_vrTwoHandAttached=true;
    g_vrTwoHandSupport=support;
    g_vrTwoHandMain=main;
    if(continued)g_continuedFore={support,weaponId};
}

static void melee_swing(GunT& g, int hand, const HostHand& hh, const CamSave& base, const float Pc[3], bool bare=false);   // MPVR_MELEE_SWING_0900 (below)
static CamSave g_bIn1204; static bool g_bInOk1204; static double g_bInT1204;
bool place_gun(const HostHand hands[2], const CamSave& base) { { const double t = now_s(); if (t - g_bInT1204 > 0.004) { g_bInT1204 = t; g_bIn1204 = base; g_bInOk1204 = true; void gun_base_push1204(const CamSave&); gun_base_push1204(base); } }   /* DEV1204 */
    if(g_foreholdTransfer.to>=0){
        const auto request=g_foreholdTransfer;g_foreholdTransfer={};
        extern int g_barrelHoldHand;
        if(g_bhSupport==request.from&&g_bhWeaponId==request.weapon&&g_barrelHoldHand==request.to&&
           hands[request.from].valid&&hands[request.to].valid&&holster_native_held(request.weapon,request.to)){
            float from[3][3],fromPos[3],to[3][3],toPos[3];
            hand_world(hands[request.from],base,from,fromPos);hand_world(hands[request.to],base,to,toPos);
            float d720; bool armory_front_grip(int, int, float*); if(armory_front_grip(request.from,request.to,&d720)||gun_rear_near(request.from,request.to)||hold_reanchor::at_handle(g_bhPos,from,fromPos,to,toPos,g_gunOff,.18f*g_worldScale)){   /* DEV700 / DEV720: asked at the seen grip */
                g_barrelHoldHand=-1;g_bhSupport=-1;g_bhWeaponId=-1;vr_twohand_release();
                g_continuedFore={request.from,request.weapon};g_twoHandBroken=false; // explicit handle takeover keeps the front grip held
                LOG("MPVR_HANDLE_DEV197: weapon %d hand %d reached handle; normal firing grip",request.weapon,request.to);
            }else{
                hold_reanchor::transfer(g_bhRot,g_bhPos,from,fromPos,to,toPos);
                g_bhSupport=request.to;vr_twohand_release();
                LOG("MPVR_FOREHOLD_DEV196: weapon %d transfer %d -> %d; world pose preserved",request.weapon,request.from,request.to);
            }
        }
    }
    g_gun[0].valid = g_gun[1].valid = false;
    g_dualLeft = false;
    int act[2], na = 0;
    float Gr[2][9], Gp[2][3];
    for (int k = 0; k < g_nPlayerWs && na < 2; k++) {
        const uint8_t* ws = (const uint8_t*)g_playerWs[k];
        if (!*(void* const*)(ws + 0x2c8) || !ws[0x314]) continue;
        if (!weapon_frame(g_playerWs[k], Gr[na], Gp[na])) continue;
        act[na++] = k;
    }
    if (!na) { vr_twohand_release(); return false; }
    if (na != 1) vr_twohand_release();
    int right = 0;
    if (na == 2) {   // the bone offset's x is the side the hand is on in the character's frame
        float x0 = *(const float*)((const uint8_t*)g_playerWs[act[0]] + 0x304), x1 = *(const float*)((const uint8_t*)g_playerWs[act[1]] + 0x304);
        right = x1 > x0 ? 1 : 0;
        if (g_objLog) { static int n; if (n++ % 120 == 0) LOG("two guns: set %d bone x %.3f, set %d bone x %.3f -> right gun is set %d", act[0], x0, act[1], x1, act[right]); }
    }
    const float* R0 = &base.rot[0];
    const float* R1 = &base.rot[3];
    bool placed = false, leftOwn = false;
    int order[2] = {right, 1 - right};
    for (int oi = 0; oi < na; oi++) {
        int i = order[oi];
        bool isRight = na == 2 ? i == right : aim_hand() == 1;   // with two guns the character's right one is in the right hand; one gun goes to the weapon hand (WEAPON HAND)
        if (na == 2 && second_weapon_on()) isRight = second_weapon_is_set(g_playerWs[act[i]]) ? aim_hand() != 1 : aim_hand() == 1;   // MPVR_MIXED_DUAL_0955: each weapon in the hand that drew it
        GunT& g = g_gun[i];
        const HostHand* h = &hands[1];
        if (!isRight && hands[0].valid) h = &hands[0];
        if (!h->valid) continue;
        if (!isRight && h == &hands[1]) {   // no left controller: the second gun keeps its place relative to the first, carried by the same move
            GunT& rg = g_gun[right];
            if (!rg.valid) continue;
            g = rg;
            g.ws = g_playerWs[act[i]];
            g.valid = true;
            g.left = true;
            continue;
        }
        if (!isRight) leftOwn = true;
        // With AIM WITH = CONTROLLER (GRIP) a gun is carried by its controller only while its grip is held. Otherwise it hangs in a fixed pose at that hip (pointing down,
        // a little forward): the game's own pose would rise and fall with Max's firing animation (he raises both guns whenever he fires), which looked like the idle gun
        // flying up whenever the other one shot. It is still tracked, so the Dual Berettas' one-gun-per-grip rules keep working.
        float cax[3][3], Pc[3];
        HostHand stowPose;
        if (na == 1 && holster_stowed_pose(&stowPose)) {   // MPVR_HOLSTERS_0954: the weapon was put back: the game's own model sits in its holster
            vr_twohand_release();
            hand_world(stowPose, base, cax, Pc);
        } else if (int bs = -1; na == 1 && g_bhSupport >= 0 && g_bhWeaponId == *(const int*)((const uint8_t*)g_playerWs[act[i]]+0x2d0) && hands[g_bhSupport].valid && grip_held(g_bhSupport) && !grip_held(1 - g_bhSupport) &&
                   now_s() - g_twoHandLastT < 0.3 && (bs = g_bhSupport) >= 0) {   // MPVR_BARREL_HOLD_0910: the rear hand just let go (its let-go waits 0.1 s): the front hand carries it already, no flash at the hip
            vr_twohand_release();
            float hc[3][3], hp[3]; hand_world(hands[bs], base, hc, hp);
            for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) cax[a][k] = g_bhRot[a * 3] * hc[0][k] + g_bhRot[a * 3 + 1] * hc[1][k] + g_bhRot[a * 3 + 2] * hc[2][k];
            for (int k = 0; k < 3; k++) Pc[k] = hp[k] + g_bhPos[0] * hc[0][k] + g_bhPos[1] * hc[1][k] + g_bhPos[2] * hc[2][k];
        } else if (g_aimMode < 1.5f || grip_held(isRight ? 1 : 0) ||
                   (holster_blocks_weapon_buttons() && holster_native_held(*(const int*)((const uint8_t*)g_playerWs[act[i]]+0x2d0),isRight?1:0))) { // DEV189: keep the held model visible throughout release debounce
            extern int g_barrelHoldHand;
            const int me = isRight ? 1 : 0;
            if (g_frontPick.hand == me) {   // DEV658: just taken from the ground by its front: on the calibrated place
                const int wid = *(const int*)((const uint8_t*)g_playerWs[act[i]]+0x2d0); int holster_ground_key(int); void holster_barrel_hold(int, int); bool armory_front_rel(int, int, int, const HostHand*, float, float*); float Mc[16];
                if (now_s() - g_frontPick.t > 1.0) g_frontPick.hand = -1;
                else if (na == 1 && holster_ground_key(wid) == g_frontPick.key) { g_frontPick.hand = -1; void fpsarms_unpin(int); extern bool g_holdOwn985; fpsarms_unpin(me); g_holdOwn985 = true; const bool ok995 = armory_front_rel(me, g_frontPick.key, 1 - me, &hands[me], 1.f, Mc); g_holdOwn985 = false; if (ok995) { mc_to_bh(Mc); g_bhSupport = me; g_bhWeaponId = wid; g_frontSeatHand = me; holster_barrel_hold(me, g_frontPick.key); vr_twohand_release(); } }
            }
            const bool barrelHeld = g_barrelHoldHand == me && g_bhSupport == me &&
                                    g_bhWeaponId == *(const int*)((const uint8_t*)g_playerWs[act[i]]+0x2d0);
            hand_world(*h, base, cax, Pc);
            // Keep the captured fore-end transform, including the one-set transition frame.
            if (na == 1 && !barrelHeld) vr_twohand_pose(hands,base,me,g_playerWs[act[i]],cax,Pc);
            for (int k = 0; k < 3; k++) Pc[k] += (isRight ? -1.f : 1.f) * g_gunOff[0] * cax[0][k] + g_gunOff[1] * cax[1][k] + g_gunOff[2] * cax[2][k];   /* DEV485: the right hand mirrors the left (as the house) */
            {   // MPVR_BARREL_HOLD_0910
                if (barrelHeld) {   // held by the barrel: the gun stays as this hand held it with the other one
                    vr_twohand_release();
                    float hc[3][3], hp[3]; hand_world(*h, base, hc, hp);
                    for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) cax[a][k] = g_bhRot[a * 3] * hc[0][k] + g_bhRot[a * 3 + 1] * hc[1][k] + g_bhRot[a * 3 + 2] * hc[2][k];
                    for (int k = 0; k < 3; k++) Pc[k] = hp[k] + g_bhPos[0] * hc[0][k] + g_bhPos[1] * hc[1][k] + g_bhPos[2] * hc[2][k];
                } else if (g_vrTwoHandAttached && g_vrTwoHandSupport >= 0 && hands[g_vrTwoHandSupport].valid) {   // both hands: the gun in the support hand's frame
                    float sc[3][3], sp[3]; hand_world(hands[g_vrTwoHandSupport], base, sc, sp);
                    for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) g_bhRot[a * 3 + b] = cax[a][0] * sc[b][0] + cax[a][1] * sc[b][1] + cax[a][2] * sc[b][2];
                    for (int b = 0; b < 3; b++) g_bhPos[b] = (Pc[0] - sp[0]) * sc[b][0] + (Pc[1] - sp[1]) * sc[b][1] + (Pc[2] - sp[2]) * sc[b][2];
                    g_bhWeaponId = *(const int*)((const uint8_t*)g_playerWs[act[i]]+0x2d0);
                    g_bhSupport = g_vrTwoHandSupport; g_twoHandLastT = now_s(); g_twoHandLastSupport = g_vrTwoHandSupport;
                }
            }
        } else {
            vr_twohand_release();
            const float* R2 = &base.rot[6];
            float side = isRight ? 0.22f : -0.22f;
            float fw[3];
            for (int k = 0; k < 3; k++) fw[k] = 0.35f * R2[k] - 0.94f * R1[k];
            for (int k = 0; k < 3; k++) { cax[0][k] = R0[k]; cax[2][k] = fw[k]; Pc[k] = base.pos[k] + side * R0[k] - 0.65f * R1[k] + 0.10f * R2[k]; }
            cax[1][0] = fw[1] * R0[2] - fw[2] * R0[1];   // up = forward x right
            cax[1][1] = fw[2] * R0[0] - fw[0] * R0[2];
            cax[1][2] = fw[0] * R0[1] - fw[1] * R0[0];
        }
        int pi = act[i];
        const void* root = *(void* const*)((const uint8_t*)g_playerWs[pi] + 0x2c8);
        float rel[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, ref[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        if (g_wsPart[pi] && g_wsPartRoot[pi] == root && part_rel(g_wsPart[pi], root, rel)) {
            if (!snap_axes(rel, ref)) { for (int k = 0; k < 9; k++) rel[k] = ref[k] = (k % 4 == 0) ? 1.f : 0.f; }
        }
        float Rn[9], Rt[9];   // the barrel part's rotation now, and where it has to be
        for (int a = 0; a < 3; a++)
            for (int k = 0; k < 3; k++) {
                Rn[a * 3 + k] = rel[a * 3] * Gr[i][k] + rel[a * 3 + 1] * Gr[i][3 + k] + rel[a * 3 + 2] * Gr[i][6 + k];
                Rt[a * 3 + k] = ref[a * 3] * cax[0][k] + ref[a * 3 + 1] * cax[1][k] + ref[a * 3 + 2] * cax[2][k];
            }
        for (int a = 0; a < 3; a++)
            for (int k = 0; k < 3; k++) g.dr[a * 3 + k] = Rn[a] * Rt[k] + Rn[3 + a] * Rt[3 + k] + Rn[6 + a] * Rt[6 + k];   // Rn^T * Rt
        memcpy(g.from, Gp[i], 12);
        memcpy(g.to, Pc, 12);
        float side = isRight ? 0.17f : -0.17f;
        for (int k = 0; k < 3; k++) g.eye[k] = base.pos[k] + side * R0[k] - 0.20f * R1[k];   // about where that shoulder is: the bullet's collision check runs from there to the muzzle, along the arm
        for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) g.ctrl[a * 3 + k] = cax[a][k];
        g.ws = g_playerWs[pi];
        g.valid = true;
        g.left = !isRight;
        placed = true;
        melee_swing(g, h == &hands[0] ? 0 : 1, *h, base, Pc);   // MPVR_MELEE_SWING_0900
        if (g_objLog) {
            static int n;
            if (n++ % 60 == 0) {
                float tr = rel[0] * ref[0] + rel[1] * ref[1] + rel[2] * ref[2] + rel[3] * ref[3] + rel[4] * ref[4] + rel[5] * ref[5] + rel[6] * ref[6] + rel[7] * ref[7] + rel[8] * ref[8];
                LOG("gun %d (%s, weapon index %d): game frame at %.3f %.3f %.3f -> controller %.3f %.3f %.3f; barrel part %s, animation tilt %.1f degrees", i, isRight ? "right" : "left", *(const int*)((const uint8_t*)g_playerWs[pi] + 0x2d0),
                    Gp[i][0], Gp[i][1], Gp[i][2], Pc[0], Pc[1], Pc[2], g_wsPart[pi] && g_wsPartRoot[pi] == root ? "found" : "not seen yet", acosf(fmaxf(-1.f, fminf(1.f, (tr - 1.f) * 0.5f))) * 57.2958f);
            }
        }
    }
    g_dualLeft = leftOwn && na == 2;   // two guns, each in its own controller (a single gun in the left hand is not a second gun)
    return placed || g_gun[0].valid || g_gun[1].valid;
}
void restore_gun() {
    for (int s = 0; s < 2; s++) {
        if (!g_wpnSaved[s].saved) continue;
        uint8_t* o = g_wpnSaved[s].obj;
        memcpy(o + 0x58, g_wpnSaved[s].rot, 36);
        memcpy(o + 0x7c, g_wpnSaved[s].pos, 12);
        if (fn_invalidate) fn_invalidate(o);
        g_wpnSaved[s].saved = false;
    }
}




static void ingram_sound_frame(void* set);
static void ingram_sound_reset(); // MPVR_UZI_AUDIO_DEV12
static uintptr_t (*orig_ws_update)(void*, const void*, void*, const float*, const float*);
static void ingram_single_reload(const void* self);
static uintptr_t hk_ws_update(void* self, const void* tu, void* owner, const float* pos, const float* rot) {
    const uint8_t* p = player_now();
    static const uint8_t* lastPlayer;
    if (p != lastPlayer) { lastPlayer = p; g_nPlayerWs = 0; for (int k = 0; k < 16; k++) g_wsPart[k] = nullptr; }   // a new level or checkpoint: the old sets are gone
    if (p && (owner == (void*)(p + 0x34) || owner == (void*)p)) {
        if (!is_player_ws(self) && g_nPlayerWs < 16) g_playerWs[g_nPlayerWs++] = self;
        if (g_objLog) {
            const uint8_t* ws = (const uint8_t*)self;
            static void* lastObj[16];
            static uint8_t lastFlag[16];
            static int lastIdxW[16];
            int idx = -1;
            for (int k = 0; k < g_nPlayerWs; k++) if (g_playerWs[k] == self) idx = k;
            static int lastAmmo[16];
            if (idx >= 0 && lastAmmo[idx] != *(const int*)(ws + 0x2dc)) { lastAmmo[idx] = *(const int*)(ws + 0x2dc); LOG("weapon set %d: clip ammo now %d", idx, lastAmmo[idx]); }
            if (idx >= 0 && (lastObj[idx] != *(void* const*)(ws + 0x2c8) || lastFlag[idx] != ws[0x314] || lastIdxW[idx] != *(const int*)(ws + 0x2d0))) {
                lastObj[idx] = *(void* const*)(ws + 0x2c8);
                lastFlag[idx] = ws[0x314];
                lastIdxW[idx] = *(const int*)(ws + 0x2d0);
                LOG("weapon set %d (%p) changed: weapon index %d, weapon object %p, visible flag %d, clip ammo %d", idx, self, lastIdxW[idx], lastObj[idx], lastFlag[idx], *(const int*)(ws + 0x2dc));
            }
        }
    }
    ingram_sound_frame(self);
    const uintptr_t r = orig_ws_update(self, tu, owner, pos, rot);
    ingram_single_reload(self);
    return r;
}
// X_WeaponSet::getObjectToRender puts the weapon object at (bone offset the character stored) x (the set's transform), i.e. in the hand the animation
// gives Max. While the gun is carried to the controller the object goes there too, by the same rigid move as the effects and the bullets.
static bool melee_drawn(const GunT* g);   // MPVR_MELEE_HOLD_0900 (below)
static void melee_tilt(const GunT* g, float rot[9], float pos[3]);
static void* (*orig_ws_render)(void*, bool);
static bool drop_hides_set(const void* ws);   // MPVR_ENEMY_DROP_0910 (below)
// DEV583: enemies' weapons: the HD model at the place of the game's object
bool classic_orig1348();   /* MPVR_CLASSIC_EXP_1348 */
static struct { const void* set; const void* owner; int key; double t; } g_npcHd[24];
static bool ground_room_matrix(const void* item, float M[12], bool* same);
static void ground_transform(const float in[12], const float M[12], float out[12]);
const void* gun_ce_char_of_set(const void* set);
bool gun_ce_weapon_hidden(const void* ch);
bool rag1616_gun(const void* ch, const void* set, float* R, float* P);   /* MPVR_GUN_IN_HAND_DEV1616 */
static void* hk_ws_render(void* self, bool b) {
    void* r = orig_ws_render(self, b);
    if (r && !is_player_ws(self) && !*(void* const*)((const uint8_t*)r + 0x130)) if (const void* who = gun_ce_char_of_set(self)) if (rag1616_gun(who, self, (float*)((uint8_t*)r + 0x58), (float*)((uint8_t*)r + 0x7c)) && fn_invalidate) fn_invalidate(r);

    if (r && !is_player_ws(self)) { static const void* seen[64]; static int ns; bool k = false; for (int i = 0; i < ns; i++) k |= seen[i] == self;   // MPVR_NPC_WEAPON_DEV588
        if (!k && ns < 64) { seen[ns++] = self; extern int gun_ce_id_of(const void*); const void* who = gun_ce_char_of_set(self); const float* o = (const float*)((const uint8_t*)r + 0x58); const float* a = (const float*)((const uint8_t*)self + 0x370); const float* st = (const float*)((const uint8_t*)self + 0x364);
            LOG("MPVR_NPC_WEAPON_DEV588: set %p weapon id %d enemy id %d (added > 0, original -1) parent %p | object X %.3f %.3f %.3f Y %.3f %.3f %.3f Z %.3f %.3f %.3f at %.2f %.2f %.2f", self, *(const int*)((const uint8_t*)self + 0x2d0), who ? gun_ce_id_of(who) : -9, *(void* const*)((const uint8_t*)r + 0x130), o[0], o[1], o[2], o[3], o[4], o[5], o[6], o[7], o[8], o[9], o[10], o[11]);
            LOG("MPVR_NPC_WEAPON_DEV588: set %p aim rows %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f start %.2f %.2f %.2f", self, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], st[0], st[1], st[2]); } }
    const bool hideDeadWeapon=drop_hides_set(self); // refresh live set identity even if the native return is null
    if(hideDeadWeapon){
        void* root=*(void**)((uint8_t*)self+0x2c8);
        game_hide_native_weapon(root);if(r&&r!=root)game_hide_native_weapon(r);
        static const void* reported[256];static int count;bool seen=false;for(int i=0;i<count;i++)if(reported[i]==self)seen=true;
        if(!seen&&count<256){reported[count++]=self;LOG("MPVR_OBJECT_DEV206: native dead weapon root suppressed ws=%p root=%p",self,root);}
        if(r)return nullptr;
    }   // MPVR_ENEMY_DROP_0910: a dead enemy's weapon has fallen from his hand
    if (r && !is_player_ws(self)) if (const void* holder = gun_ce_char_of_set(self)) if (gun_ce_weapon_hidden(holder)) return nullptr;   // DEV584
    GunT* g = r ? gun_for(self) : nullptr;
    if (r && is_player_ws(self) && holster_blocks_weapon_buttons() &&
        (!g || !holster_native_held(*(const int*)((const uint8_t*)self + 0x2d0), g->left ? 0 : 1))) {
        // MPVR_NATIVE_HOLSTER_DEV179: no untracked native duplicate at Max's old hip.
        static double tl;
        if (now_s() - tl > 2.0) { tl = now_s(); LOG("MPVR_NATIVE_HOLSTER_DEV179: native set %p hidden; tracked=%d stowed=%d", self, g != nullptr, holster_stowed()); }
        return nullptr;
    }
    if (g && holster_stowed() && g_holsterVisible < 0.5f) return nullptr;   // MPVR_HOLSTER_VIS_0957: WEAPON VISIBILITY OFF hides the weapon in its holster
    if (g && holster_draws_stowed()) return nullptr;   // MPVR_HOLSTER_MODELS_DEV11: its model is drawn in its holster (no second copy)
    extern bool g_storyCine;   /* DEV685 */ if (r && !g_storyCine && !is_player_ws(self) && *(const int*)((const uint8_t*)self + 0x2d0) == 13) { extern float g_molotovHd; int am_model_of(int); if (g_molotovHd > 0.5f && am_model_of(32) > 0) if (const void* owner = gun_ce_char_of_set(self)) {   // DEV647: an enemy's Molotov: HD (key -32: armory.h's frames)
            int slot = -1; for (int i = 0; i < 24; i++) if (g_npcHd[i].set == self) { slot = i; break; } if (slot < 0) { const double now = now_s(); for (int i = 0; i < 24; i++) if (now - g_npcHd[i].t > 0.5) { slot = i; break; } }
            if (slot >= 0) { if (g_npcHd[slot].set != self) LOG("MPVR_ENEMY_MOLOTOV_DEV647: set %p holds one", self); g_npcHd[slot].set = self; g_npcHd[slot].owner = owner; g_npcHd[slot].key = -32; g_npcHd[slot].t = now_s(); return nullptr; } } }
    if (r && !classic_orig1348() && !g_storyCine && !is_player_ws(self) && !*(void* const*)((const uint8_t*)r + 0x130)) {   // MPVR_ENEMY_HD_DEV583   /* MPVR_CLASSIC_EXP_1348: the enemies with the game's own guns */
        extern float g_repOn[10]; extern bool g_repReady[10];
        const int wid = *(const int*)((const uint8_t*)self + 0x2d0), rp = wid == 7 ? 0 : wid == 5 ? 1 : wid == 3 || wid == 4 ? 2 : wid == 6 ? 3 : wid == 11 ? 4 : wid == 8 || wid == 9 ? 5 : wid == 14 ? 6 : wid == 10 ? 7 : wid == 15 ? 8 : -1;
        if (rp >= 0 && g_repOn[rp] > 0.5f && g_repReady[rp]) if (const void* owner = gun_ce_char_of_set(self)) {
            float M[12];
            if (ground_room_matrix((const uint8_t*)owner + 0x34, M, nullptr)) {
                static const int kKey[7] = {5, 3, 1, 4, 6, 7, 11}; int slot = -1;
                for (int i = 0; i < 24; i++) if (g_npcHd[i].set == self) { slot = i; break; }
                if (slot < 0) { const double now = now_s(); for (int i = 0; i < 24; i++) if (now - g_npcHd[i].t > 0.5) { slot = i; break; } }
                if (slot >= 0) { g_npcHd[slot].set = self; g_npcHd[slot].owner = owner; g_npcHd[slot].key = kKey[rp]; g_npcHd[slot].t = now_s(); return nullptr; }
            }
        }
    }
    {   // DEV366: the Remington 870 is drawn instead of the game's pump shotgun
        extern float g_repOn[10]; extern bool g_repReady[10]; extern int g_repHeld[2]; extern double g_repHeldT[2];   // DEV368: pump 7, Deagle 5, Beretta 3 / 4
        bool armory_pump_on(); const int wid = r && is_player_ws(self) ? *(const int*)((const uint8_t*)self + 0x2d0) : -1, rp = wid == 7 ? (armory_pump_on() ? 9 : 0) : wid == 5 ? 1 : wid == 3 || wid == 4 ? 2 : wid == 6 ? 3 : wid == 11 ? 4 : wid == 8 || wid == 9 ? 5 : wid == 14 ? 6 : wid == 10 ? 7 : wid == 15 ? 8 : -1;   /* DEV449: + the Ingram (Micro Uzi) */   // DEV396: + sawed-off, Jackhammer (M1014)
        { extern double g_thrownHandT[2]; const int th = g ? (g->left ? 0 : 1) : 1; if (now_s() - g_thrownHandT[th] < 0.4) return nullptr; }   // DEV491: just thrown from this hand: not drawn in it
        { static int lastRp = -9; if (wid == 7 && rp != lastRp) { lastRp = rp; LOG("MPVR_GAME_REP_TRACE_DEV1102: the game's pump shotgun held: model %d (9 = the menu's manual pump, 0 = the old one), on %d, ready %d", rp, (int)(rp >= 0 && g_repOn[rp] > 0.5f), (int)(rp >= 0 && g_repReady[rp])); } }   /* DEV1102 */ if (rp >= 0 && g_repOn[rp] > 0.5f && g_repReady[rp]) { int hh = g ? (g->left ? 0 : 1) : 1; if (!g) { const bool h0 = holster_native_held(wid, 0), h1 = holster_native_held(wid, 1); static double l730; if (now_s() - l730 > 0.5) { l730 = now_s(); LOG("MPVR_HD_NO_HAND_DEV730: weapon %d has no tracked hand, held by hand 0: %d, hand 1: %d", wid, (int)h0, (int)h1); } if (!h0 && !h1) return nullptr; hh = h1 ? 1 : 0; } g_repHeld[hh] = rp; g_repHeldT[hh] = now_s(); return nullptr; }
        if (wid >= 0 && (!holster_hand_free(0) || !holster_hand_free(1))) { static double n730; if (now_s() - n730 > 0.5) { n730 = now_s(); LOG("MPVR_NATIVE_DRAW_DEV730: the game's own model of weapon %d is drawn, HD %d, tracked hand %d", wid, rp, g ? (g->left ? 0 : 1) : -1); } }
    }
    if (g && g_hideBody > 0.5f && g_firstPerson > 0.5f && !*(void* const*)((const uint8_t*)r + 0x130)) {
        uint8_t* o = (uint8_t*)r;
        const float* D = g->dr;
        float rot0[9], pos0[3];
        memcpy(rot0, o + 0x58, 36);
        memcpy(pos0, o + 0x7c, 12);
        int slot = (int)(g - g_gun);
        if (!g_wpnSaved[slot].saved) { g_wpnSaved[slot].obj = o; memcpy(g_wpnSaved[slot].rot, rot0, 36); memcpy(g_wpnSaved[slot].pos, pos0, 12); g_wpnSaved[slot].saved = true; }
        float rot[9], pos[3];
        for (int i = 0; i < 3; i++)
            for (int k = 0; k < 3; k++) rot[i * 3 + k] = rot0[i * 3] * D[k] + rot0[i * 3 + 1] * D[3 + k] + rot0[i * 3 + 2] * D[6 + k];
        float q[3] = {pos0[0] - g->from[0], pos0[1] - g->from[1], pos0[2] - g->from[2]};
        for (int k = 0; k < 3; k++) pos[k] = q[0] * D[k] + q[1] * D[3 + k] + q[2] * D[6 + k] + g->to[k];
        if (melee_drawn(g)) melee_tilt(g, rot, pos);   // MPVR_MELEE_HOLD_0900: drawn object only
        memcpy(o + 0x58, rot, 36);
        memcpy(o + 0x7c, pos, 12);
        if (fn_invalidate) fn_invalidate(o);
    }
    return r;
}

static void* s_muzSet1497; static int s_muzHand1497 = -1, s_muzUsed1497;   /* MPVR_MUZ_FIX_DEV1497 */
static void* s_muzLateSet1543[2]; static double s_muzLateT1543[2] = {-10.0, -10.0}; static int s_muzLateN1543[2];   /* MPVR_MUZ_LATE_DEV1543 */
static double muz_life1621() { static auto bt = g_lib ? (bool (*)())dlsym(g_lib, "_Z12IsBulletTimev") : nullptr; extern float g_vrTimeMul; return (bt && bt()) || g_vrTimeMul < 0.9f ? 1.5 : 0.3; }   /* MPVR_MUZ_ROOM_DEV1621: in bullet time the flash lives longer */
static int muz_late1543(void* self) { if (self && self == s_muzSet1497) return s_muzHand1497; for (int h = 0; h < 2; h++) if (self && self == s_muzLateSet1543[h] && now_s() - s_muzLateT1543[h] < muz_life1621()) { s_muzLateN1543[h]++;
    static double l; if (now_s() - l > 2.0) { l = now_s(); LOG("MPVR_MUZ_LATE_DEV1543: hand %d: the flash asked its place %d time(s) after it was played: put on the calibrated muzzle too", h, s_muzLateN1543[h]); } return h; } return -1; } bool armory_muz_fix1497(int hand, const float* nat, float* d); bool armory_gmuz_shift1571(int hand, const float* nat, float* d);
static char s_muzBone1590[2][40];   /* MPVR_MUZ_BONE_DEV1590: the bone the flash hangs on */
static bool muz_point1590(void* self, int h, const float* m, float* p) {   /* where the flash really is: the bone's offset in the set's place (the game: X_ParticleSystem::setLocation(room, place, bone)) */
    typedef void (*Fn)(void*, const char*, float*); static Fn fn; static bool tried; if (!tried) { tried = true; fn = g_lib ? (Fn)dlsym(g_lib, "_ZN11X_WeaponSet27getParticleSystemBoneOffsetEPKcR19M_Matrix4x3TemplateIfE") : nullptr; LOG("MPVR_MUZ_BONE_DEV1590: the bone offset of the flash %s", fn ? "found in the game" : "NOT found"); }
    if (!fn || h < 0 || h > 1) return false; float B[16] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}; fn(self, s_muzBone1590[h], B); for (int k = 0; k < 12; k++) if (!std::isfinite(B[k])) return false;
    for (int k = 0; k < 3; k++) p[k] = B[9] * m[k] + B[10] * m[3 + k] + B[11] * m[6 + k] + m[9 + k];
    static double lg[2]; if (now_s() - lg[h] > 1.0) { lg[h] = now_s(); LOG("MPVR_MUZ_BONE_DEV1590: hand %d: bone '%s' %.2f %.2f %.2f in the weapon; the set at %.2f %.2f %.2f, the flash at %.2f %.2f %.2f", h, s_muzBone1590[h], B[9], B[10], B[11], m[9], m[10], m[11], p[0], p[1], p[2]); } return true; }
static float s_muzO1591[2][3]; static char s_muzN1591[2][40]; bool armory_muz_frame1591(int hand, float* F, float* P);
static void muz_emit1591(const char* pn, float* o) {   /* where the flash sprite is born in the particle's own frame (m): x_data.ras database/particles/weapons */
    static const struct { const char* n; float y, z; } t[] = {{"desert", 0.085f, 0.35f}, {"deagle", 0.085f, 0.35f}, {"beretta", 0.08f, 0.25f}, {"ingram", 0.08f, 0.2f}, {"colt", 0.11f, 0.55f}, {"mp5", 0.09f, 0.55f}, {"jack", 0.1f, 0.53f}, {"pump", 0.065f, 0.73f}, {"saw", 0.04f, 0.47f}, {"m79", 0.02f, 0.5f}, {"snip", 0.075f, 0.77f}};
    o[0] = 0.f; o[1] = 0.08f; o[2] = 0.25f; for (const auto& e : t) if (pn && strcasestr(pn, e.n)) { o[1] = e.y; o[2] = e.z; return; } }
static bool muz_place1591(void* self, int h, float* m) {   /* MPVR_GAME_FLASH_AT_DEV1591: set place = bone^-1 * (the barrel's frame, its flash sprite on the calibrated point) */
    typedef void (*Fn)(void*, const char*, float*); static Fn fn; static bool tried; if (!tried) { tried = true; fn = g_lib ? (Fn)dlsym(g_lib, "_ZN11X_WeaponSet27getParticleSystemBoneOffsetEPKcR19M_Matrix4x3TemplateIfE") : nullptr; }
    float F[9], P[3]; if (!fn || h < 0 || h > 1 || !armory_muz_frame1591(h, F, P)) return false;
    float B[16] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}; fn(self, s_muzBone1590[h], B); for (int k = 0; k < 12; k++) if (!std::isfinite(B[k])) return false;
    for (int i = 0; i < 3; i++) { const float l = B[i * 3] * B[i * 3] + B[i * 3 + 1] * B[i * 3 + 1] + B[i * 3 + 2] * B[i * 3 + 2]; if (l < 0.9f || l > 1.1f) return false; }
    const float* o = s_muzO1591[h]; float n[12]; const float oldF[3] = {B[6] * m[0] + B[7] * m[3] + B[8] * m[6], B[6] * m[1] + B[7] * m[4] + B[8] * m[7], B[6] * m[2] + B[7] * m[5] + B[8] * m[8]};
    for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) n[j * 3 + k] = B[j] * F[k] + B[3 + j] * F[3 + k] + B[6 + j] * F[6 + k];
    for (int k = 0; k < 3; k++) n[9 + k] = P[k] - g_worldScale * (o[0] * F[k] + o[1] * F[3 + k] + o[2] * F[6 + k]) - (B[9] * n[k] + B[10] * n[3 + k] + B[11] * n[6 + k]);
    float ds = 0.f; for (int k = 0; k < 3; k++) ds += (n[9 + k] - m[9 + k]) * (n[9 + k] - m[9 + k]); if (!(ds < 1e6f)) return false;   /* MPVR_MUZ_ROOM_DEV1621: the place is the hand's own, however far the game had it */
    static double lg[2]; if (now_s() - lg[h] > 1.0) { lg[h] = now_s(); LOG("MPVR_GAME_FLASH_AT_DEV1591: hand %d %s: the sprite (%.2f up, %.2f ahead) put at %.2f %.2f %.2f, the particle turned along the barrel (it was %.0f deg off)", h, s_muzN1591[h], o[1], o[2], P[0], P[1], P[2], 57.3f * acosf(fmaxf(-1.f, fminf(1.f, oldF[0] * F[6] + oldF[1] * F[7] + oldF[2] * F[8])))); }
    memcpy(m, n, 48); return true; }
struct FlashRide1358 { uint8_t* sys; int hand; float F[9], P[3]; double t; };   /* MPVR_FLASH_RIDE_1358 */
static FlashRide1358 s_ride1358[16]; static int s_rideN1358; static float s_rideM1358[12], s_rideF1358[9], s_rideP1358[3]; static int s_rideH1358 = -1;
static uintptr_t (*orig_ps_loc1358)(void*, void*, const float*, const float*);
static uintptr_t hk_ps_loc1358(void* self, void* room, const float* m, const float* bone) {   /* X_ParticleSystem::setLocation: a flash hung on the player's barrel */
    if (s_rideH1358 >= 0 && m && self && !memcmp(m, s_rideM1358, 48)) {
        int i = 0; while (i < s_rideN1358 && s_ride1358[i].sys != (uint8_t*)self) i++;
        if (i < 16) { FlashRide1358& r = s_ride1358[i]; r.sys = (uint8_t*)self; r.hand = s_rideH1358; r.t = now_s(); memcpy(r.F, s_rideF1358, 36); memcpy(r.P, s_rideP1358, 12); if (i == s_rideN1358) s_rideN1358++; }
    }
    return orig_ps_loc1358(self, room, m, bone);
}
void gun_flash_ride1358() {   /* once a frame, before the world is drawn: the hands and Max are where they are drawn now */
    const int n = s_rideN1358; s_rideN1358 = 0; s_rideH1358 = -1; static double lg; static float mx; static unsigned cnt;
    for (int i = 0; i < n; i++) { FlashRide1358& r = s_ride1358[i]; float F[9], P[3]; if (now_s() - r.t > 0.1) continue;   /* a level load in between: the effect may be gone */ if (!armory_muz_frame1591(r.hand, F, P)) continue;
        float R[9], ds = 0.f; for (int k = 0; k < 3; k++) { ds += (P[k] - r.P[k]) * (P[k] - r.P[k]); for (int j = 0; j < 3; j++) R[k * 3 + j] = r.F[k] * F[j] + r.F[3 + k] * F[3 + j] + r.F[6 + k] * F[6 + j]; }
        if (!(ds < g_worldScale * g_worldScale)) continue;   /* over 1 m in a frame: another room / a teleport */
        auto ride = [&](float* m) { float o[12]; const float q[3] = {m[9] - r.P[0], m[10] - r.P[1], m[11] - r.P[2]};
            for (int k = 0; k < 3; k++) { for (int j = 0; j < 3; j++) o[j * 3 + k] = m[j * 3] * R[k] + m[j * 3 + 1] * R[3 + k] + m[j * 3 + 2] * R[6 + k]; o[9 + k] = q[0] * R[k] + q[1] * R[3 + k] + q[2] * R[6 + k] + P[k]; }
            memcpy(m, o, 48); };
        ride((float*)(r.sys + 0x1ac)); uint8_t** b = *(uint8_t***)(r.sys + 0x1f8); uint8_t** e = *(uint8_t***)(r.sys + 0x200);
        if (b && e > b && e - b < 64) for (; b < e; b++) if (*b) ride((float*)(*b + 0x1c));
        cnt++; mx = fmaxf(mx, sqrtf(ds) / g_worldScale * 100.f);
    }
    if (cnt && now_s() - lg > 1.0) { lg = now_s(); LOG("MPVR_FLASH_RIDE_1358: the muzzle flash carried with the barrel right before drawing: %u times, up to %.1f cm a frame (it trailed by that)", cnt, mx); cnt = 0; mx = 0.f; }
}
static uintptr_t hk_ws_loc(void* self, void** room, float* m) {
    uintptr_t r = orig_ws_loc(self, room, m);
    GunT* g = m ? gun_for(self) : nullptr;
    if (g && g_hideBody > 0.5f && g_firstPerson > 0.5f) {  // muzzle flash etc. follow the gun to the controller
        float rot[9], pos[3];
        for (int i = 0; i < 3; i++)
            for (int k = 0; k < 3; k++) rot[i * 3 + k] = m[i * 3] * g->dr[k] + m[i * 3 + 1] * g->dr[3 + k] + m[i * 3 + 2] * g->dr[6 + k];
        float q[3] = {m[9] - g->from[0], m[10] - g->from[1], m[11] - g->from[2]};
        for (int k = 0; k < 3; k++) pos[k] = q[0] * g->dr[k] + q[1] * g->dr[3 + k] + q[2] * g->dr[6 + k] + g->to[k];
        memcpy(m, rot, 36);
        memcpy(m + 9, pos, 12);
        if (const int mh1543 = muz_late1543(self); mh1543 >= 0) { float d1571[3];   /* MPVR_GAME_MUZ_OWN_DEV1571: the game's own place + the game calibration only (setting it ON the muzzle put the flash ~0.9 m past it) */
            float p1590[3]; const float was1621[3] = {m[9], m[10], m[11]}; const void* vr_max_room(); const void* mr1621 = vr_max_room();
            if (muz_place1591(self, mh1543, m)) { s_muzUsed1497++; if (armory_muz_frame1591(mh1543, s_rideF1358, s_rideP1358)) { memcpy(s_rideM1358, m, 48); s_rideH1358 = mh1543; }   /* MPVR_FLASH_RIDE_1358 */ float d2 = 0.f; for (int k = 0; k < 3; k++) d2 += (m[9 + k] - was1621[k]) * (m[9 + k] - was1621[k]); const bool other = room && mr1621 && *room != mr1621; if (d2 > 4.f * g_worldScale * g_worldScale || other) { static double tl; if (now_s() - tl > 0.5) { tl = now_s(); LOG("MPVR_MUZ_ROOM_DEV1621: hand %d: the flash was %.2f m away%s: put on the barrel in Max's room", mh1543, sqrtf(d2) / g_worldScale, other ? ", in another room" : ""); } } if (other) *room = (void*)mr1621; }
            else if (muz_point1590(self, mh1543, m, p1590) && armory_muz_fix1497(mh1543, p1590, d1571)) { for (int k = 0; k < 3; k++) m[9 + k] += d1571[k]; s_muzUsed1497++; }   /* MPVR_MUZ_BONE_DEV1590: the real point onto the calibrated muzzle + the game calibration */
            else if (armory_gmuz_shift1571(mh1543, m + 9, d1571)) { for (int k = 0; k < 3; k++) m[9 + k] += d1571[k]; s_muzUsed1497++; } }
    }
    return r;
}
// A bullet is made at a "valid" position (the set's +0x358, Max's own position) and moved from there to its start position (+0x364, the muzzle the game
// worked out from his animated arm), colliding on the way: a start on the far side of a doorframe stops the bullet at the frame. The start is carried to
// the gun in the controller's hand (the same rigid move as the gun), and the move begins at his shoulder: the line from there to the muzzle is his arm, which is
// clear whenever the arm really is through a doorway (from his eye it would clip the corner when he only pokes the arm round it). The bullet's direction is the
// game's aim frame, which follows the character's aiming a little late; it becomes the controller's frame, so a shot goes exactly along the aim line.
static uintptr_t (*orig_ws_create)(void*, const void*);
static void player_bullet_created(void*);
static bool g_playerBullet;   // MPVR_SHOOT_THROWABLE_0900 (below)
static bool g_throwMol;   /* DEV647 */ static void* g_throwSet;   // an enemy weapon set is creating a grenade / Molotov right now
static void* g_enemySet;   // MPVR_VR_COVER_0900: an enemy weapon set is creating a projectile right now
static void shot_ev1619(const void* ws);
static uintptr_t hk_ws_create(void* self, const void* msg) {
    GunT* g = gun_for(self); if (is_player_ws(self)) shot_ev1619(self);   /* MPVR_ROUND_GUARD_DEV1619 */
    if (g && g_hideBody > 0.5f && g_firstPerson > 0.5f) {
        float* valid = (float*)((uint8_t*)self + 0x358);
        float* start = (float*)((uint8_t*)self + 0x364);
        float* rot = (float*)((uint8_t*)self + 0x370);
        float saveV[3] = {valid[0], valid[1], valid[2]}, saveS[3] = {start[0], start[1], start[2]}, saveR[9];
        memcpy(saveR, rot, 36);
        const float* D = g->dr;
        float q[3] = {start[0] - g->from[0], start[1] - g->from[1], start[2] - g->from[2]};
        float ns[3];
        for (int k = 0; k < 3; k++) ns[k] = q[0] * D[k] + q[1] * D[3 + k] + q[2] * D[6 + k] + g->to[k];
        if (g_objLog)
            LOG("projectile from set %p (gun %d): start %.3f %.3f %.3f -> %.3f %.3f %.3f (controller %.3f %.3f %.3f), valid position -> shoulder %.3f %.3f %.3f, ammo %d",
                self, (int)(g - g_gun), start[0], start[1], start[2], ns[0], ns[1], ns[2], g->to[0], g->to[1], g->to[2], g->eye[0], g->eye[1], g->eye[2], *(const int*)((uint8_t*)self + 0x2dc));
        memcpy(start, ns, 12);
        memcpy(valid, g->eye, 12);
        memcpy(rot, g->ctrl, 36);
        const char* pname = (const char*)msg + 0x46;
        LOG("MPVR_SHOT_DEV797: %s, set %d, start %.2f %.2f %.2f", pname, *(const int*)((const uint8_t*)self + 0x2d0), start[0], start[1], start[2]);
        if (!strncasecmp(pname,"bullet_",7) && strcasecmp(pname,"bullet_leadpipe") && strcasecmp(pname,"bullet_baseballbat")) {   // MPVR_SHOT_DEV572
            extern void armory_shot_align(int, int, float*, float*, const float*);
            armory_shot_align(*(const int*)((const uint8_t*)self + 0x2d0), g->left ? 0 : 1, rot, start, g->to);
            shot_calibration_apply(*(const int*)((const uint8_t*)self + 0x2d0), g->left ? 0 : 1, rot);
            // The bullet appeared at the valid position (the shoulder, by the eyes). It stays there only when a wall is between the shoulder and the
            // muzzle (so the barrel cannot shoot through a wall); else it starts just inside the muzzle.
            extern bool vr_level_blocked(const void*, const float*, const float*);
            extern const void* vr_max_room();
            const void* shotRoom = vr_max_room();
            float shotMuzzle[3]; memcpy(shotMuzzle, start, 12);
            for (int k = 0; k < 3; k++) start[k] += rot[6 + k] * 0.01f * g_shotLineStart * g_worldScale;   // MPVR_SHOT_LINE_DEV573
            if (shotRoom && !vr_level_blocked(shotRoom, g->eye, start)) { for (int k = 0; k < 3; k++) valid[k] = shotMuzzle[k] - rot[6 + k] * 0.05f * g_worldScale;
                float rag1621_near(const void*, const float*); const float nd = rag1621_near(shotRoom, g->to);   /* MPVR_POINT_BLANK_DEV1621: the barrel may be in him or past him: the way begins at the hand */
                if (nd < 2.5f) { float L = 0.f; for (int k = 0; k < 3; k++) L += (shotMuzzle[k] - g->to[k]) * rot[6 + k]; L = fminf(1.3f * g_worldScale, L + 0.15f * g_worldScale);
                    bool put = false; for (int n = 0; n < 2 && !put && L > 0.06f * g_worldScale; n++, L -= 0.15f * g_worldScale) { float b[3]; for (int k = 0; k < 3; k++) b[k] = shotMuzzle[k] - rot[6 + k] * L; if (vr_level_blocked(shotRoom, g->eye, b) || vr_level_blocked(shotRoom, b, shotMuzzle)) continue; memcpy(valid, b, 12); put = true; break; }
                    static double tl; if (now_s() - tl > 0.2) { tl = now_s(); LOG("MPVR_POINT_BLANK_DEV1621: a man %.2f m from the hand: the shot's way begins %.2f m behind the muzzle%s", nd, put ? L / g_worldScale : 0.05f, put ? "" : " (a wall: as before)"); } } }
        }
        const bool oldBullet = g_playerBullet;
        g_playerBullet = !strncasecmp(pname,"bullet_",7) &&
                        strcasecmp(pname,"bullet_leadpipe") && strcasecmp(pname,"bullet_baseballbat") &&
                        strcasecmp(pname,"bullet_m79") && !strstr(pname,"_group");
        uintptr_t r = orig_ws_create(self, msg);
        g_playerBullet = oldBullet;
        memcpy(rot, saveR, 36);
        memcpy(valid, saveV, 12);
        memcpy(start, saveS, 12);
        return r;
    }
    if (is_player_ws(self)) return orig_ws_create(self, msg);
    const char* pname = (const char*)msg + 0x46;   // the projectile name (X_ProjectileMessage_CreateProjectile, 27 chars)
    if (!strcasecmp(pname, "grenade") || !strcasecmp(pname, "molotov")) {   // MPVR_SHOOT_THROWABLE_0900: an enemy throws
        g_throwMol = !strcasecmp(pname, "molotov"); g_throwSet = self; const uintptr_t r = orig_ws_create(self, msg); g_throwSet = nullptr; return r;
    }
    g_enemySet = self; const uintptr_t r = orig_ws_create(self, msg); g_enemySet = nullptr;   // MPVR_VR_COVER_0900: note where its bullets start
    return r;
}
// Debug: what a projectile is really set up with (position it is first put at, and the start position it is then moved to).
static uintptr_t (*orig_setup_flying)(void*, int, const float*, void*, const float*, const float*, const float*);
static void throwable_created(void* p, const float* a, const float* b);   // MPVR_SHOOT_THROWABLE_0900 (below)
static void enemy_shot_created(void* p, const float* start);   // MPVR_VR_COVER_0900 (below)
const void* vr_room_of_point1358(const void* room, const float p[3]); bool vr_room_map1358(const void* a, const void* b, float M[12]); const void* vr_room_step1358(const void* R, const float a[3], const float b[3]);   /* MPVR_MOL_ROOM_1358: game.cpp */
static void map1358(const float* M, const float* v, float* o) { const float t[3] = {v[0], v[1], v[2]}; for (int k = 0; k < 3; k++) o[k] = t[0] * M[k] + t[1] * M[3 + k] + t[2] * M[6 + k] + M[9 + k]; }
static const void* g_nadeOwn1358;   /* the room the thing burst in (null: found from Max) */
static bool g_nadeSpawn; static void* g_nadeMade;   // DEV660: a grenade made here
/* DEV1016: where the player's bullets go */
const void* vr_max_room();
static const char* bullet_room_name(const void* room) { static auto getName = (const void* (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom7getNameEv"); const void* nm = room && getName ? getName(room) : nullptr; return nm ? *(const char* const*)((const uint8_t*)nm + 8) : "?"; }
static bool bullet_log_ok() { static double t; static int n; const double tn = now_s(); if (tn - t > 1.0) { t = tn; n = 0; } return n++ < 40; }
/* DEV1018: the muzzle past a door: the bullet starts on its line back at Max */
static bool bullet_past_exit(const void* room, const float* b) { static auto exitCount = (int (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom12getExitCountEv"); static auto getExit = (const void* (*)(const void*, int))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom7getExitEi"); static auto lineInExit = (bool (*)(const float*, const float*, const void*))dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase12isLineInExitERK17M_Vector3TemplateIfES3_PK19X_LevelDBImportExit"); const uint8_t* pl = player_now(); if (!room || !exitCount || !getExit || !lineInExit || !pl) return false; const float* pp = (const float*)(pl + 0x34 + 0x7c); const float from[3] = {pp[0], b[1], pp[2]}; const int ne = exitCount(room); if (ne <= 0 || ne >= 256) return false; for (int i = 0; i < ne; i++) { const void* ex = getExit(room, i); if (ex && lineInExit(from, b, ex)) return true; } return false; }
static uintptr_t hk_setup_flying(void* self, int sender, const float* a, void* room, const float* b, const float* c, const float* rot) {
    if (!g_enemySet && !g_throwSet && b && c && rot) { static double t797; static int n797; const double tn = now_s(); if (tn - t797 > 1.0) { t797 = tn; n797 = 0; } if (n797++ < 12) LOG("MPVR_FLY_DEV797: at %.2f %.2f %.2f, vec5 %.2f %.2f %.2f, dir %.2f %.2f %.2f, room %p", b[0], b[1], b[2], c[0], c[1], c[2], rot[6], rot[7], rot[8], room); }
    if (g_nadeSpawn) g_nadeMade = self;
    float b1358[3], c1358[3];
    if (g_nadeSpawn && b && c && room) { const void* own = g_nadeOwn1358 ? g_nadeOwn1358 : vr_room_of_point1358(room, c); float M[12];
        if (own && own != room && vr_room_map1358(room, own, M)) { map1358(M, b, b1358); map1358(M, c, c1358); b = b1358; c = c1358; LOG("MPVR_MOL_ROOM_1358: it burst past a door: made in ITS room %p (Max's %p) at %.2f %.2f %.2f", own, room, c[0], c[1], c[2]); room = (void*)own; }
        else LOG("MPVR_MOL_ROOM_1358: it burst in Max's room %p (its own %p) at %.2f %.2f %.2f", room, own, c[0], c[1], c[2]); }
    if (g_throwSet) { const uintptr_t r = orig_setup_flying(self, sender, a, room, b, c, rot); throwable_created(self, a, b); return r; }
    if (g_enemySet) { const uintptr_t r = orig_setup_flying(self, sender, a, room, b, c, rot); enemy_shot_created(self, b ? b : a); return r; }   // MPVR_VR_COVER_0900
    if (g_objLog && (g_gun[0].valid || g_gun[1].valid))
        LOG("setupForFlying: sender %d room %p | vec2 %.3f %.3f %.3f | vec4 %.3f %.3f %.3f | vec5 %.3f %.3f %.3f | rot row2 %.3f %.3f %.3f", sender, room, a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2], rot[6], rot[7], rot[8]);
    float a1018[3], b1018[3], c1018[3];
    if (g_playerBullet && a && b && c && rot && room == vr_max_room() && bullet_past_exit(room, b)) { const float* pp = (const float*)((const uint8_t*)player_now() + 0x34 + 0x7c); const float t = (pp[0] - b[0]) * rot[6] + (pp[1] - b[1]) * rot[7] + (pp[2] - b[2]) * rot[8]; const float dh = (pp[0] - b[0]) * (pp[0] - b[0]) + (pp[2] - b[2]) * (pp[2] - b[2]); if (t < 0.f || dh > 0.f) { const float back = t < 0.f ? t - 0.05f : -sqrtf(dh); for (int k = 0; k < 3; k++) { const float d = back * rot[6 + k]; a1018[k] = a[k] + d; b1018[k] = b[k] + d; c1018[k] = c[k] + d; } a = a1018; b = b1018; c = c1018; static double tl; if (now_s() - tl > 0.5) { tl = now_s(); LOG("MPVR_BULLET_EXIT_DEV1018: the muzzle is past a door: the bullet starts %.2f m back on its line", -back); } } }
    const uintptr_t r = orig_setup_flying(self, sender, a, room, b, c, rot);
    if (g_playerBullet) { player_bullet_created(self); static auto inside = (bool (*)(const void*, const float*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom19isInsideBoundingBoxERK17M_Vector3TemplateIfE"); if (bullet_log_ok() && b && rot) LOG("MPVR_BULLET_DEV1016: %p start room %s (Max in %s), inside its box %d, at %.2f %.2f %.2f dir %.2f %.2f %.2f", self, bullet_room_name(room), bullet_room_name(vr_max_room()), inside && room ? (int)inside(room, b) : -1, b[0], b[1], b[2], rot[6], rot[7], rot[8]); }
    return r;
}
// The character sends X_WeaponSetMessage_AnimateShooting to the weapon sets when it fires: each plays its shooting animation, takes a round and (a little later)
// makes the bullet. With two guns the one whose trigger is not pulled ignores the message, so the triggers fire the guns one by one.
static double g_gunQuietUntil[2];   // until when a gun whose shot message was dropped also drops the muzzle flash and sound messages that belong to a shot
static double g_gunShotAt[2];   // when each gun last really fired (AnimateShooting passed on with rounds in its clip)
static bool gun_quiet(void* self) {
    GunT* g = gun_for(self);
    if (!g || !g_stereoWorldPrev || !g_stereoOn || g_hideBody < 0.5f || g_firstPerson < 0.5f || !dual_wield_now() || g_gun[0].left == g_gun[1].left) return false;
    // MPVR_BERETTA_SEMI_DEV8: a gun whose own shot was accepted in the last 0.4 s keeps its flash and sound even when a short tap
    // already let go of its trigger (the shot's effect messages arrive a few frames after the press).
    bool mine = fire_value(g->left ? 4 : 5) >= 0.2f || now_s() - g_gunShotAt[(int)(g - g_gun)] < 0.4,
         other = fire_value(g->left ? 5 : 4) >= 0.2f;
    return (!mine && other) || g_gunQuietUntil[(int)(g - g_gun)] > now_s();
}
// The muzzle flash and the shot sound come to a weapon set from the shooting animation as separate messages. A gun that does not fire stays quiet. (The set's own
// handlers for the sound messages are 8-byte thunks into X_Receiver3DSound, which sits 0x1ec bytes into the set; they cannot be patched, their targets can.)
static uintptr_t (*orig_ws_particle_play)(void*, const void*);
static int beretta_fx_flash(const void* set, const void* msg);   // MPVR_BERETTA_FX_DEV9 (below)
static bool ingram_dual_flash(void* self, const void* msg);      // MPVR_UZI_FLASH_DEV9 (below)
static void* beretta_fx_redirect(const void* set, bool flash);   /* MPVR_DUAL_FX_DEV1054 (below) */ static void* beretta_fx_also1541(const void* set, bool flash);   /* MPVR_DUAL_FX_BOTH_DEV1541 (below) */
static const char* particle_name1256(const void* msg);   /* DEV1256 (below) */
static void native_flash_log1461(int wid, const void* msg, int hand) { static double t; if (now_s() - t < 1.0) return; t = now_s(); const char* pn = particle_name1256(msg);
    LOG("MPVR_NATIVE_FLASH_DEV1461: weapon %d hand %d: the game's own 3D flash %s at its muzzle (no flat flash over it)", wid, hand, pn ? pn : "?"); }
double g_muzT1268 = -10.0;   /* MPVR_FLASH_NODEPTH_1268: when the player's muzzle flash was played (game.cpp) */
static uintptr_t muz_play1497(void* self, const void* msg) {   /* MPVR_MUZ_FIX_DEV1497: a muzzle particle played with the set moved to the calibrated muzzle */
    const char* pn = particle_name1256(msg); GunT* g = gun_for(self); if (!g || !pn || strncasecmp(pn, "muzzle", 6)) return orig_ws_particle_play(self, msg); g_muzT1268 = now_s();   /* MPVR_FLASH_NODEPTH_1268 */
    { typedef const char* (*Bn)(const void*); static Bn bn; static bool tried; if (!tried) { tried = true; bn = g_lib ? (Bn)dlsym(g_lib, "_ZNK37X_ParticleSystemMessage_PlayAnimation11getBoneNameEv") : nullptr; } const char* b = bn ? bn(msg) : nullptr; snprintf(s_muzBone1590[g->left ? 0 : 1], sizeof s_muzBone1590[0], "%s", b ? b : ""); }   /* MPVR_MUZ_BONE_DEV1590 */
    { const int h1591 = g->left ? 0 : 1; muz_emit1591(pn, s_muzO1591[h1591]); snprintf(s_muzN1591[h1591], sizeof s_muzN1591[0], "%s", pn); }   /* MPVR_GAME_FLASH_AT_DEV1591 */
    s_muzSet1497 = self; s_muzHand1497 = g->left ? 0 : 1; s_muzUsed1497 = 0; const uintptr_t r = orig_ws_particle_play(self, msg); const int used = s_muzUsed1497; { const int h1543 = s_muzHand1497; if (h1543 >= 0 && h1543 < 2) { s_muzLateSet1543[h1543] = self; s_muzLateT1543[h1543] = now_s(); s_muzLateN1543[h1543] = 0; } }   /* MPVR_MUZ_LATE_DEV1543 */ s_muzSet1497 = nullptr; s_muzHand1497 = -1;
    static double lg; if (now_s() - lg > 2.0) { lg = now_s(); LOG("MPVR_MUZ_FIX_DEV1497: %s hand %d: the location asked %d time(s) during the flash (moved)", pn, g->left ? 0 : 1, used); } return r; }
static uintptr_t hk_ws_particle_play(void* self, const void* msg) {
    { bool wacc_silenced(int); GunT* g0 = gun_for(self); const char* pn = particle_name1256(msg); if (g0 && pn && !strncasecmp(pn, "muzzle", 6) && wacc_silenced(g0->left ? 0 : 1)) { static double l1256; if (now_s() - l1256 > 1.0) { l1256 = now_s(); LOG("MPVR_SIL_FLASH_DEV1256: hand %d: a suppressor: the game's %s dropped", g0->left ? 0 : 1, pn); } return 0; } }   /* DEV1256 */
    if (void* to = beretta_fx_redirect(self, true)) self = to;   /* MPVR_DUAL_FX_DEV1054: the flash of a handed-over shot at the pressed gun */
    if (const int r = beretta_fx_flash(self, msg); r >= 0) { if (r) return 0; bool armory_hd_flash(int weaponId, int hand); GunT* g = gun_for(self); const int wid = *(const int*)((const uint8_t*)self + 0x2d0);   // DEV822: the HD flash first (the menu's choice)
        const bool hd = false; (void)armory_hd_flash;   /* MPVR_NATIVE_MUZ_AT_DEV1500: the game's own particle, on the calibrated muzzle */ native_flash_log1461(wid, msg, g ? (g->left ? 0 : 1) : -1);   /* MPVR_NATIVE_FLASH_DEV1461 */ { static double tl; if (now_s() - tl > 2.0) { tl = now_s(); LOG("MPVR_HD_FLASH_DEV822: Beretta id %d hand %d: %s", wid, g ? (g->left ? 0 : 1) : -1, hd ? "the HD flash at the calibrated muzzle" : "the game's own (no HD flash for it)"); } }
        if (hd) return 0; const uintptr_t r1541 = muz_play1497(self, msg); if (void* al = beretta_fx_also1541(self, true)) muz_play1497(al, msg); return r1541; }   /* MPVR_DUAL_FX_BOTH_DEV1541 */
    if (ingram_dual_flash(self, msg)) return 0;
    if (gun_quiet(self)) { if (g_objLog) LOG("quiet gun %p: dropped muzzle flash message", self); return 0; }
    { GunT* g = gun_for(self); if (g) native_flash_log1461(*(const int*)((const uint8_t*)self + 0x2d0), msg, g->left ? 0 : 1); }   /* MPVR_NATIVE_FLASH_DEV1461: the game's own 3D flash (was: the flat HD flash, DEV388) */
    return muz_play1497(self, msg);
}
static void* ingram_shot_sound_target(void* quietSet);
static bool ingram_sound_cycle(void* set, const void* msg);
static bool shot_ear(const void* set, const void* msg);   /* DEV655 (below) */ static int beretta_fx_sound(const void* set, const void* msg);   // MPVR_BERETTA_FX_DEV9 (below)
static bool uzi_reload_enhanced(const void* set, const void* msg);   // MPVR_HANDLING_SOUND_0900 (below)
static bool ragna_r3d(void* self, const void* msg, int kind);   // DEV310 (ragna_dancer.h): the club music, held back while the techno plays
static bool ingram_tap_sound(void* set, const void* msg);   // DEV837 (below)
#define QUIET_SOUND_HOOK(NAME, REDIRECT, SHOTRULE) \
    static uintptr_t (*orig_##NAME)(void*, const void*); \
    static uintptr_t hk_##NAME(void* self, const void* msg) { \
        if (ragna_r3d(self, msg, (REDIRECT ? 2 : 0) + (SHOTRULE ? 1 : 0))) return 0; \
        if (SHOTRULE) if (void* to = beretta_fx_redirect((uint8_t*)self - 0x1ec, false)) self = (uint8_t*)to + 0x1ec;   /* MPVR_DUAL_FX_DEV1054 */ \
        if (SHOTRULE) { const int r = beretta_fx_sound((uint8_t*)self - 0x1ec, msg); if (r > 0) return 0; if (r == 0) { void* al = beretta_fx_also1541((uint8_t*)self - 0x1ec, false); const uintptr_t rr = shot_ear((uint8_t*)self - 0x1ec, msg) ? 0 : orig_##NAME(self, msg); if (al && !shot_ear(al, msg)) orig_##NAME((uint8_t*)al + 0x1ec, msg); return rr; } } /* MPVR_DUAL_FX_BOTH_DEV1541 */ \
        if (SHOTRULE && uzi_reload_enhanced((uint8_t*)self - 0x1ec, msg)) return 0; \
        if (SHOTRULE && ingram_tap_sound((uint8_t*)self - 0x1ec, msg)) return 0; \
        if (SHOTRULE && ingram_sound_cycle((uint8_t*)self - 0x1ec, msg)) return 0; \
        if (gun_quiet((uint8_t*)self - 0x1ec)) { \
            if (REDIRECT) { if (void* to = ingram_shot_sound_target((uint8_t*)self - 0x1ec)) return SHOTRULE && shot_ear(to, msg) ? 0 : orig_##NAME((uint8_t*)to + 0x1ec, msg); } \
            if (g_objLog) LOG("quiet gun %p: dropped " #NAME, (uint8_t*)self - 0x1ec); return 0; } \
        if (SHOTRULE && shot_ear((uint8_t*)self - 0x1ec, msg)) return 0; return orig_##NAME(self, msg); \
    }
QUIET_SOUND_HOOK(r3d_play, true, true)
QUIET_SOUND_HOOK(r3d_floating, true, false)
QUIET_SOUND_HOOK(r3d_stopall, false, false)
static void ingram_sound_shot(void* set, const void* msg);
static void ingram_flash_shot(void* set);
static bool ingram_needs_effects(void* self, const void* msg);
static bool sw_mine(const void* arsenal);          // MPVR_MIXED_DUAL_0955 (below)
static bool beretta_message_gate(bool left, bool* drop);   // MPVR_BERETTA_SEMI_DEV8 (below)
static void beretta_fx_note(const void* set, bool shot);     // MPVR_BERETTA_FX_DEV9 (below)
static void beretta_fx_decided(int hand);                    // MPVR_BERETTA_FX_DEV10 (below)
static void sw_note_message(const void* msg);
static uintptr_t (*orig_ws_shoot_msg)(void*, const void*);
static void prop_shot(const float P[3], const float d[3]);   // DEV238 (level_editor.h)
static void nade_segment(const float A[3], const float B[3]);   /* DEV688 */ static void prop_segment(const float A[3], const float B[3]);   // DEV244 (level_editor.h)
static void thrown_shot_hit(const float P[3], const float d[3], float maxAlong = 40.f, float impulse = 7.f);   // MPVR_SHOT_HITS_THROWN_0910 (below)
float armory_front_dist(int key);   // DEV801
static void thrown_axis_diag(const float R[9], const float P[3]);
double g_ingTapSndT[2] = {-10.0, -10.0};   /* DEV837 */ double g_ingDownT[2] = {-1.0, -1.0}; int g_ingShots[2]; double g_ingLatchT[2] = {-1.0, -1.0};   /* DEV835: a press waiting for its first shot */   // DEV834: each side's trigger press, rounds fired in it
static inline void our_w1458(const void* ws);   /* below */
static struct { const void* ws; double t; } s_ev1619[8]; static int s_evN1619;   /* MPVR_ROUND_GUARD_DEV1619: the real shots of Max's sets */
static void shot_ev1619(const void* ws) { for (auto& e : s_ev1619) if (e.ws == ws) { e.t = now_s(); return; } s_ev1619[s_evN1619++ & 7] = {ws, now_s()}; }
double gun_shot_age1619(const void* ws) { for (auto& e : s_ev1619) if (e.ws == ws) return now_s() - e.t; return 1e6; }
static bool g_noAuto923[256];   /* DEV923: per weapon id */ extern bool g_classic936;   /* DEV936 */
extern float g_modManualReload; static inline bool noauto923(int id) { if (g_classic936 || g_modManualReload < 0.5f) return false;   /* MPVR_REALISM_BOARD_DEV1555: MANUAL RELOAD off = the game reloads by itself */ if (id >= 3 && id <= 15 && id != 12 && id != 13) return true;   /* MPVR_MANUAL_ONLY_DEV1164: no firearm reloads by itself */ return id >= 0 && id < 256 && g_noAuto923[id]; }   /* DEV922: the weapon id whose rounds were taken out: no reload by itself */
static GunT* dual_bt_retarget(GunT* g);   // MPVR_DUAL_BT_DEV1052 (after beretta_message_gate)
static void bs_use1542(int h);   /* MPVR_DUAL_ONE_SHOT_DEV1542 (after g_bs) */
static void pump_rate_apply();   /* DEV1109 (below) */ static bool npc_rate1115(void* self);   /* MPVR_NPC_RATE_1115 */ static void colt_rate_apply1259();   /* DEV1259 (below) */ static void colt0_note1263(void*, int, const void*);   /* DEV1263 (below) */
static double s_prT1501[2] = {-10.0, -10.0}; static bool s_prOpen1501[2]; static int s_prN1501[4];   /* MPVR_SHOT_LEDGER_DEV1501: the open press of each hand; presses, shots, rescues, lost */
static double pr_win1501() { extern float g_vrTimeMul; const double m = g_vrTimeMul < 0.2f ? 0.2 : (double)g_vrTimeMul; const double w = 0.6 / m; return w > 3.0 ? 3.0 : w; }
static bool pr_open1501(int h) { return h >= 0 && h < 2 && s_prOpen1501[h] && now_s() - s_prT1501[h] < pr_win1501(); }
bool rag1611_noshoot(const void* ws);   /* MPVR_HURT_DEV1611 */
static uintptr_t hk_ws_shoot_msg(void* self, const void* msg) {
    if (!is_player_ws(self) && rag1611_noshoot(self)) return 0;   /* MPVR_HURT_DEV1611 */
    pump_rate_apply();   /* DEV1263: colt_rate_apply1259 off (the game's own trigger ignores it): colt0_frame1263 */
    if (npc_rate1115(self)) return 0;   /* MPVR_NPC_RATE_1115 */
    sw_note_message(msg);
    if (noauto923(*(const int*)((const uint8_t*)self + 0x2d0)) && *(const int*)((const uint8_t*)self + 0x2dc) <= 0) return 0;   /* DEV923 */   /* DEV922: emptied by hand: no shot */
    if (second_weapon_is_set(self)) {   // MPVR_MIXED_DUAL_0955: the second weapon fires only from its own trigger (second_weapon_frame)
        if (g_objLog) LOG("MPVR_MIXED_DUAL_0955: native AnimateShooting for the second weapon's set dropped");
        return 0;
    }
    GunT* g = gun_for(self);
    bool drop = false;
    if (g && g_stereoWorldPrev && g_stereoOn && g_hideBody > 0.5f && g_firstPerson > 0.5f && dual_wield_now()) {
        bool bothSides = g_gun[0].left != g_gun[1].left;   // one gun on each side (otherwise the second gun just follows the first)
        // MPVR_BERETTA_SEMI_DEV8: Dual Berettas are semi-automatic: a set fires only for a press the game accepted for its hand
        // (the authorization stays until this message comes, however late); other dual weapons keep the held-trigger rule.
        if (bothSides && !beretta_message_gate(g->left, &drop) && fire_value(g->left ? 4 : 5) < 0.2f) drop = true;
        if (bothSides && drop) if (GunT* go = dual_bt_retarget(g)) { self = go->ws; g = go; drop = false; }
        if (bothSides && drop && *(const int*)((const uint8_t*)self + 0x2d0) == 4) {   /* MPVR_SHOT_LEDGER_DEV1501: an open press of a hand is never lost */
            const int h = g->left ? 0 : 1; const int oi = 1 - (int)(g - g_gun); GunT* go = oi >= 0 && oi < 2 ? &g_gun[oi] : nullptr; extern float g_vrTimeMul;
            if (pr_open1501(h) && *(const int*)((const uint8_t*)self + 0x2dc) > 0) { drop = false; s_prN1501[2]++; bs_use1542(h);   /* MPVR_DUAL_ONE_SHOT_DEV1542 */ LOG("MPVR_SHOT_LEDGER_DEV1501: hand %d: its open press (%.0f ms) would have been dropped: it fires (time x%.2f)", h, (now_s() - s_prT1501[h]) * 1000.0, g_vrTimeMul); }
            else if (go && go->valid && go->ws && go->ws != g->ws && go->left != g->left && pr_open1501(go->left ? 0 : 1) && *(const int*)((const uint8_t*)go->ws + 0x2dc) > 0) { self = go->ws; g = go; drop = false; s_prN1501[2]++; { const int h1542 = go->left ? 0 : 1; bs_use1542(h1542); LOG("MPVR_DUAL_ONE_SHOT_DEV1542: hand %d: its press used by the rescued shot (its own message will not fire again)", h1542); } LOG("MPVR_SHOT_LEDGER_DEV1501: the other set's message fires the pressed %s gun (time x%.2f)", go->left ? "left" : "right", g_vrTimeMul); } }   // MPVR_DUAL_BT_DEV1052: the pressed hand fires now
        if (bothSides && drop && second_weapon_on()) { const int h = g->left ? 0 : 1; bool tap_id1604x(int); if (tap_id1604x(*(const int*)((const uint8_t*)self + 0x2d0)) && pr_open1501(h) && *(const int*)((const uint8_t*)self + 0x2dc) > 0) { drop = false; s_prN1501[2]++; extern float g_vrTimeMul; LOG("MPVR_MIXED_TAP_DEV1604: hand %d: its press (%.0f ms ago, already let go) fires (time x%.2f)", h, (now_s() - s_prT1501[h]) * 1000.0, g_vrTimeMul); } }
        // v0.9.2.9: a pulled trigger on a gun whose own clip is 0 is not a shot. This state only exists when the
        // other gun still has rounds and the pockets are empty (with spare ammo the reload below starts first and the
        // game sends no AnimateShooting at all). The set would make no bullet anyway; dropping the message also keeps
        // its flash and sound quiet, so an empty gun never looks like it fired.
        if (bothSides && !drop && *(const int*)((const uint8_t*)self + 0x2dc) <= 0) {
            drop = true;
            LOG("MPVR_RELOAD_0929: %s gun empty, no spare ammo: shot dropped", g->left ? "left" : "right");
        }
    }
    if (g && drop) { const int wid = *(const int*)((const uint8_t*)self + 0x2d0); const int h = g->left ? 0 : 1; if ((wid == 8 || wid == 9) && g_ingShots[h] == 0 && g_ingLatchT[h] > 0.0 && *(const int*)((const uint8_t*)self + 0x2dc) > 0) { drop = false; LOG("MPVR_INGRAM_TAP_DEV835: hand %d: the press's first shot passes (trigger %.2f)", h, fire_value(g->left ? 4 : 5)); } }
    if (g && !drop) { const int wid = *(const int*)((const uint8_t*)self + 0x2d0); if (wid == 8 || wid == 9) { const int h = g->left ? 0 : 1; const double held = g_ingDownT[h] < 0.0 ? 0.0 : now_s() - g_ingDownT[h];   // DEV834: one round a press, a burst only when held
        if (g_ingShots[h] == 0 && g_ingLatchT[h] > 0.0) { g_ingLatchT[h] = -1.0; g_ingShots[h] = 1; }   // DEV835: the press's first shot
        else if (g_ingShots[h] >= 1 && held < 0.3) { drop = true; static double tl; if (now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_INGRAM_TAP_DEV834: hand %d: one round for this press (held %.0f ms)", h, held * 1000.0); } } else g_ingShots[h]++; } }
    { bool magsys_game_blocked_mv(int); int holster_ground_key(int); const int wid2 = *(const int*)((const uint8_t*)self + 0x2d0); if (g && !drop && (wid2 == 3 || wid2 == 4 || wid2 == 5 || wid2 == 8 || wid2 == 9 || wid2 == 15 || holster_ground_key(wid2) == 9) && magsys_game_blocked_mv(g->left ? 0 : 1)) { drop = true; static double tb; if (now_s() - tb > 1.0) { tb = now_s(); LOG("MPVR_SLIDE_TRACE_DEV1107: hand %d: the slide is back / no round in the chamber: no shot", g->left ? 0 : 1); } } }   /* DEV1107 */
    if (g && *(const int*)((const uint8_t*)self + 0x2d0) == 7) { extern bool g_pumpNeed[2]; double magsys_pump_rack_t(int); static double lastShot[2]; const int hh8 = g->left ? 0 : 1; const double tn8 = now_s(); LOG("MPVR_PUMP_RATE_TRACE_DEV1108: hand %d: the game asks for a shot %.0f ms after the last one, %.0f ms after the rack, needs a rack %d, dropped before %d", hh8, (tn8 - lastShot[hh8]) * 1000.0, (tn8 - magsys_pump_rack_t(hh8)) * 1000.0, (int)g_pumpNeed[hh8], (int)drop); if (!drop && !g_pumpNeed[hh8]) lastShot[hh8] = tn8; }   /* DEV1108 */
    if (g && !drop && *(const int*)((const uint8_t*)self + 0x2d0) == 5) { bool armory_flint_game_hand(int); bool armory_flint_try_fire(int); const int fh = g->left ? 0 : 1; if (armory_flint_game_hand(fh) && !armory_flint_try_fire(fh)) drop = true; { bool armory_rev_game_hand(int); bool armory_rev_try_fire(int); if (armory_rev_game_hand(fh) && !armory_rev_try_fire(fh)) drop = true; } }   /* MPVR_REVOLVER_DEV1246 */   /* MPVR_FLINT_DEV1185 */
    if (g && !drop && *(const int*)((const uint8_t*)self + 0x2d0) == 7) { extern bool g_pumpNeed[2]; bool armory_pump_on(); if (g_pumpNeed[g->left ? 0 : 1] && !g_classic936 && armory_pump_on()) { drop = true; static double tl; if (now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_PUMP_DEV1058: hand %d: not racked: no shot", g->left ? 0 : 1); } } }   /* DEV1058 */
    if (g && !drop) { const int wid1386 = *(const int*)((const uint8_t*)self + 0x2d0); if (wid1386 == 8 || wid1386 == 9) { float armory_uzi_gap1386(); static double last1386[2] = {-10.0, -10.0}; static int nDrop1386; const int h1386 = g->left ? 0 : 1; const double tn = now_s(); const double gap = armory_uzi_gap1386() * 0.95;   /* MPVR_INGRAM_RATE_DEV1386 */
        if (tn - last1386[h1386] < gap) { drop = true; nDrop1386++; } else { if (tn - last1386[h1386] < 1.0) { static double tl; if (tn - tl > 2.0) { tl = tn; LOG("MPVR_INGRAM_RATE_DEV1386: hand %d: a round %.0f ms after the last (the house Uzi %.0f ms), %d too early dropped so far", h1386, (tn - last1386[h1386]) * 1000.0, armory_uzi_gap1386() * 1000.0, nDrop1386); } } last1386[h1386] = tn; } } }
    if (g_objLog) LOG("AnimateShooting for set %p (%s): %s, anim index +0x2d4 %d, ammo %d", self, g ? (g->left ? "left gun" : "right gun") : "not a tracked gun", drop ? "DROPPED" : "passed on", *(const int*)((uint8_t*)self + 0x2d4), *(const int*)((uint8_t*)self + 0x2dc));
    beretta_fx_note(self, !drop && *(const int*)((const uint8_t*)self + 0x2dc) > 0);   // MPVR_BERETTA_FX_DEV9: before the set takes its round
    if (g) { extern float g_vrTimeMul; LOG("MPVR_TRIG_DIAG_DEV774: %s set message %s, its trigger %.2f, clip %d, time x%.2f", g->left ? "left" : "right", drop ? "DROPPED" : "passed", fire_value(g->left ? 4 : 5), *(const int*)((const uint8_t*)self + 0x2dc), g_vrTimeMul); }
    if (g) g_gunQuietUntil[(int)(g - g_gun)] = drop ? now_s() + 0.35 : 0.0;
    if (g && !drop && *(const int*)((const uint8_t*)self + 0x2dc) > 0) { const int h1501 = g->left ? 0 : 1; if (s_prOpen1501[h1501]) { s_prOpen1501[h1501] = false; s_prN1501[1]++; } }   /* MPVR_SHOT_LEDGER_DEV1501: the shot closes its press */
    if (g && !drop && *(const int*)((const uint8_t*)self + 0x2dc) > 0) g_gunShotAt[(int)(g - g_gun)] = now_s();
    if (g && !drop && *(const int*)((const uint8_t*)self + 0x2dc) > 0 && *(const int*)((const uint8_t*)self + 0x2d0) == 7) { extern bool g_pumpNeed[2]; bool armory_pump_on(); if (!g_classic936 && armory_pump_on()) g_pumpNeed[g->left ? 0 : 1] = true; }   /* DEV1058: the next shot waits for the pump */
    if (drop) return 0;
    const int clipBefore = *(const int*)((const uint8_t*)self + 0x2dc); if (clipBefore > 0) shot_ev1619(self);   /* MPVR_ROUND_GUARD_DEV1619 */
    uintptr_t result;
    if (ingram_needs_effects(self, msg)) {   // MPVR_UZI_SOUND_0957: every accepted Dual Ingram shot, on either set
        // Mobile 1.7: AnimateShooting is 0x58 bytes; bullets-left animation at +0x48.
        // The user's weaponanimid.h defines SHOOT=1 and SHOOT_NOEFFECTS=3.
        // Ingram's NOEFFECTS still creates a real bullet and consumes ammo, but its
        // bullet_ingram_noeffects intentionally omits sound/flash. Independent VR
        // triggers need each accepted Ingram shot to use its regular native effects.
        // Keep lag, empty-clip animation and the original shared message unchanged.
        alignas(8) uint8_t local[0x58];
        memcpy(local, msg, sizeof local);
        const int shoot = 1; memcpy(local + 0x48, &shoot, sizeof shoot);
        result = orig_ws_shoot_msg(self, local);
    } else result = orig_ws_shoot_msg(self, msg);
    if (*(const int*)((const uint8_t*)self + 0x2dc) < clipBefore) { const int wid839 = *(const int*)((const uint8_t*)self + 0x2d0);   // DEV839: an Ingram round: its own sound, one or two guns
        if (wid839 == 8 || wid839 == 9) { void armory_uzi_shot_snd(int); int aim_hand(); const int hh = g ? (g->left ? 0 : 1) : aim_hand(); armory_uzi_shot_snd(hh); static double tl; if (now_s() - tl > 2.0) { tl = now_s(); LOG("MPVR_UZI_SHOT_SND_DEV839: weapon %d round, hand %d", wid839, hh); } }
        else ingram_sound_shot(self, msg); }
    if (*(const int*)((const uint8_t*)self + 0x2dc) < clipBefore) ingram_flash_shot(self);
    if (g && clipBefore > 0) colt0_note1263(self, (int)(g - g_gun), msg);   /* DEV1264: passed on with rounds (the set takes its round later); DEV1263 */
    if (g && *(const int*)((const uint8_t*)self + 0x2dc) < clipBefore) { thrown_axis_diag(g->ctrl, g->to); thrown_shot_hit(g->to, g->ctrl + 6); prop_shot(g->to, g->ctrl + 6); }   // MPVR_SHOT_HITS_THROWN_0910: from the controller's gun (not the game's own weapon), along its forward axis
    return result;
}

// MPVR CZ v0.9.2.9: Dual Berettas automatic reload through the game's OWN reload path.
// Verified against libMaxPayne.so (Mobile 1.7, sha256 ae348a1c...d9):
//  - X_PlayerInputEvaluator::State_ShootingBase::evaluateShooting starts the native reload state (SharedData::setReloading)
//    only when X_WeaponArsenal::isClipEmpty() is true; State_WeaponSpecific::evaluate then plays the reload animation
//    (getFirstWeaponReloadIndex) when !isClipFull() and !arePocketsEmpty(), and the animation's X_CharacterMessage_Reload
//    runs X_WeaponArsenal::reload() = emptyGunsIntoPockets() + fillGuns(), which refills BOTH guns from the pockets.
//  - isClipEmpty() is "clip(set0) == 0 && clip(set1) == 0". The original game fires both Berettas together, so they empty
//    together; in VR each trigger fires its own gun, one side reaches 0 first and the AND never becomes true: no reload.
//  - Weapon switching works because X_WeaponArsenal::setActiveWeapon() calls emptyGunsIntoPockets() and
//    reloadAsMuchAsPossible() directly, without asking isClipEmpty().
// v0.9.2.8 hooked the right function but read the clips at arsenal+0x14 as if the weapon sets were inline. They are not:
// arsenal+0x14 holds a POINTER to the two X_WeaponSet objects (stride 0x394); every native user does
// "ldur x0, [arsenal, #0x14]" first. v0.9.2.8 therefore read unrelated memory and never reported an empty side.
// This hook reports "empty" for the player's Dual Berettas when exactly one side is at 0 and the pockets have spare ammo.
// Nothing else changes: the game itself starts the reload, plays its animation, moves and counts the ammo.
static bool (*orig_arsenal_clip_empty)(const void*);
static void* (*arsenal_for_character)(const void*);
static int (*arsenal_active_id)(const void*);
static int (*arsenal_weapon_id_by_name)(const void*, const char*);
static bool (*arsenal_pockets_empty)(const void*);
static int (*weapon_clip_ammo)(const void*);
static int g_dualBerettaID = -1;

// X_WeaponArsenal (packed): +0x14 = X_WeaponSet* to the arsenal's two weapon sets (second one at +0x394).
static const uint8_t* arsenal_weapon_sets(const void* arsenal) {
    const uint8_t* sets = nullptr;
    memcpy(&sets, (const uint8_t*)arsenal + 0x14, sizeof sets);
    return sets;
}

static int ammo_pocket(void* inv); static void ammo_set_pocket(void* inv, int n);   /* DEV924 (below) */
void gun_auto_ok923(int id) { if (id >= 0 && id < 256 && g_noAuto923[id]) { g_noAuto923[id] = false; LOG("MPVR_WEAPON_ROUNDS_DEV923: weapon %d loaded: the game's own reload rule again", id); } }
void gun_no_auto922(int id) { if (id >= 0 && id < 256) g_noAuto923[id] = true; LOG("MPVR_WEAPON_ROUNDS_DEV923: weapon %d emptied by hand: no reload by itself until the stick click", id); }
static bool g_magOwn1111[256];   /* DEV1111: the clip was set by a magazine: DEV924 leaves it */
void gun_mag_own1296(int id) { if (id >= 0 && id < 256 && !g_magOwn1111[id]) { g_magOwn1111[id] = true; LOG("MPVR_CASE_TRIGGER_DEV1296: weapon %d loaded by the case: DEV924 leaves its clip", id); } }   /* MPVR_CASE_TRIGGER_DEV1296 */
static bool hk_arsenal_clip_empty(const void* arsenal) {
    if (arsenal && player_now() && arsenal_for_character(player_now()) == arsenal && noauto923(arsenal_active_id(arsenal))) { const int id923 = arsenal_active_id(arsenal);   /* DEV923 */   /* DEV922 */
        const uint8_t* s922 = arsenal_weapon_sets(arsenal);
        { const int c923 = s922 ? weapon_clip_ammo(s922) : -1;   /* DEV924: the game filled the emptied weapon's clip (equip): back into the pocket */
          static auto accessInv924 = (void* (*)(void*, int))dlsym(g_lib, "_ZN15X_WeaponArsenal21accessWeaponInventoryEi");
          void* inv924 = c923 > 0 && accessInv924 ? accessInv924((void*)arsenal, id923) : nullptr; const int p924 = ammo_pocket(inv924);
          if (c923 > 0 && p924 >= 0 && id923 >= 0 && id923 < 256 && g_magOwn1111[id923]) { static double tl1111; if (now_s() - tl1111 > 1.0) { tl1111 = now_s(); LOG("MPVR_MAG_CLIP_TRACE_DEV1111: weapon %d: clip %d kept (it came from a magazine)", id923, c923); } }
          else if (c923 > 0 && p924 >= 0) { *(int*)(s922 + 0x2dc) = 0; our_w1458(s922); ammo_set_pocket(inv924, p924 + c923); LOG("MPVR_WEAPON_ROUNDS_DEV924: weapon %d emptied by hand: the game put %d into its clip: back into the pocket (%d -> %d), clip 0", id923, c923, p924, p924 + c923); } }
        return false;
    }
    const bool native_empty = orig_arsenal_clip_empty(arsenal);
    // MPVR_MIXED_DUAL_0955: with a different second weapon in set 1 the active weapon is empty when ITS clip (set 0) is
    // (natively "empty" needs both sets at 0, and set 1 now belongs to the other weapon).
    if (!native_empty && sw_mine(arsenal) && player_now() && arsenal_for_character(player_now()) == arsenal) {
        const uint8_t* s = arsenal_weapon_sets(arsenal);
        return s && weapon_clip_ammo(s) == 0;
    }
    if (native_empty || !arsenal || !g_stereoOn || !g_stereoWorldPrev ||
        !g_isInGame || !*g_isInGame) return native_empty;

    const void* player = player_now();
    if (!player || arsenal_for_character(player) != arsenal) return native_empty;
    // Resolve the game-defined ID only once; never assume a hard-coded slot.
    if (g_dualBerettaID < 0) {
        const int id = arsenal_weapon_id_by_name(arsenal, "berettadual");
        if (id < 0 || id > 128) return native_empty;
        g_dualBerettaID = id;
        LOG("MPVR_RELOAD_0929: berettadual weapon ID %d", id);
    }
    if (arsenal_active_id(arsenal) != g_dualBerettaID) return native_empty;

    const uint8_t* sets = arsenal_weapon_sets(arsenal);
    // Both must be weapon sets the game updates with the player as owner, or this is not what we think it is.
    if (!sets || !is_player_ws(sets) || !is_player_ws(sets + 0x394)) {
        static const void* warned;
        if (warned != sets) { warned = sets; LOG("MPVR_RELOAD_0929: arsenal %p sets %p not the player's weapon sets; native rule kept", arsenal, sets); }
        return native_empty;
    }
    const int a = weapon_clip_ammo(sets);
    const int b = weapon_clip_ammo(sets + 0x394);
    const bool pocketsEmpty = arsenal_pockets_empty(arsenal);
    const bool oneSideEmpty = (a == 0 && b > 0) || (b == 0 && a > 0);
    const bool report = oneSideEmpty && !pocketsEmpty;
    static int lastA = -1000, lastB = -1000;
    static bool lastReport;
    if (oneSideEmpty && (a != lastA || b != lastB || report != lastReport))
        LOG("MPVR_RELOAD_0929: dual clips %d/%d, pockets %s -> %s", a, b, pocketsEmpty ? "EMPTY" : "have ammo",
            report ? "EMPTY reported: native reload" : "native rule kept");
    lastA = a; lastB = b; lastReport = report;
    return report;
}

// MPVR_DUAL_INGRAM_EFFECTS_095. Narrowly scoped; Beretta reload code below is unchanged.
static bool ingram_needs_effects(void* self, const void* msg) {
    // MPVR_UZI_SOUND_0957: no longer tied to the gun tracking of this frame (g_gun / dual_wield_now): when one set was not
    // tracked at the moment its shot message arrived, its NOEFFECTS shot stayed silent (bullet and ammo, no shot sound or flash).
    if (!self || !msg || !g_stereoOn || !g_stereoWorldPrev || g_firstPerson < .5f ||
        g_hideBody < .5f ||
        !g_isInGame || !*g_isInGame || !arsenal_for_character || !arsenal_active_id ||
        !arsenal_weapon_id_by_name) return false;
    static int abi = -1;
    if (abi < 0) {
        const void* getter = dlsym(g_lib, "_ZNK34X_WeaponSetMessage_AnimateShooting28getAnimationIndexBulletsLeftEv");
        const uint32_t code[] = {0xb9404800, 0xd65f03c0}; // ldr w0,[x0,#0x48]; ret
        abi = getter && !memcmp(getter, code, sizeof code);
        LOG("MPVR_DUAL_INGRAM_EFFECTS_095: animation ABI %s", abi ? "verified" : "mismatch / unchanged");
    }
    if (!abi) return false;
    int animation; memcpy(&animation, (const uint8_t*)msg + 0x48, sizeof animation);
    if (animation != 3) return false;
    const void* player = player_now();
    const void* arsenal = player ? arsenal_for_character(player) : nullptr;
    if (!arsenal) return false;
    static int id = -1;
    if (id < 0) id = arsenal_weapon_id_by_name(arsenal, "ingramdual");
    if (id < 0 || arsenal_active_id(arsenal) != id) return false;
    const uint8_t* sets = arsenal_weapon_sets(arsenal);
    const bool ok = sets && is_player_ws(sets) && is_player_ws(sets + 0x394) && (self == sets || self == sets + 0x394);
    if (ok) { static unsigned n; if (n++ % 40 == 0) LOG("MPVR_UZI_SOUND_0957: Ingram set %d shot NOEFFECTS -> SHOOT (sound + flash)", self == sets ? 0 : 1); }
    return ok;
}

// MPVR_DUAL_INGRAM_0951: left-Uzi shot sound + single-Uzi reload. Dual Ingrams only; Berettas and other weapons unchanged.
static int (*inv_pocket_ammo)(const void*);
static void (*inv_remove_pocket)(void*, int);
static void* (*arsenal_access_inventory)(void*);
static const void* (*arsenal_shared_db)(const void*);
static int (*db_clip_size)(const void*);
static void (*ws_set_clip)(void*, int);
static bool g_ingram0951;   // all of the above verified against the supported library
static int g_ingramDualID = -1;
static const double kUziReloadSeconds = 1.6;

// The player's two Dual Ingram sets, or null.
static uint8_t* ingram_sets(void** arsenalOut) {
    if (!g_ingram0951 || !g_stereoOn || !g_stereoWorldPrev || g_firstPerson < .5f || g_hideBody < .5f ||
        !dual_wield_now() || g_gun[0].left == g_gun[1].left || !g_isInGame || !*g_isInGame) return nullptr;
    const void* player = player_now();
    void* arsenal = player ? arsenal_for_character(player) : nullptr;
    if (!arsenal) return nullptr;
    if (g_ingramDualID < 0) {
        const int id = arsenal_weapon_id_by_name(arsenal, "ingramdual");
        if (id < 0 || id > 128) return nullptr;
        g_ingramDualID = id;
    }
    if (arsenal_active_id(arsenal) != g_ingramDualID) return nullptr;
    uint8_t* sets = (uint8_t*)arsenal_weapon_sets(arsenal);
    if (!sets || !is_player_ws(sets) || !is_player_ws(sets + 0x394)) return nullptr;
    if (arsenalOut) *arsenalOut = arsenal;
    return sets;
}

// A shot sound reached a quiet Dual Ingram set: if the other Ingram is the one that really fired, it plays there.
static void* ingram_shot_sound_target(void* quietSet) {
    uint8_t* sets = ingram_sets(nullptr);
    if (!sets || (quietSet != sets && quietSet != sets + 0x394)) return nullptr;
    uint8_t* other = quietSet == sets ? sets + 0x394 : sets;
    GunT* og = gun_for(other);
    if (!og || gun_quiet(other)) return nullptr;
    // Its trigger is held and it has rounds (the shot is being made now), or it just made its last one.
    if (fire_value(og->left ? 4 : 5) < 0.2f) return nullptr;
    if (*(const int*)(other + 0x2dc) <= 0 && now_s() - g_gunShotAt[(int)(og - g_gun)] >= 0.3) return nullptr;
    if (g_objLog) LOG("MPVR_DUAL_INGRAM_0951: shot sound from quiet set %p played at the %s Ingram", quietSet, og->left ? "left" : "right");
    return other;
}

// One Ingram empty, the other not, spare rounds: after kUziReloadSeconds that Ingram's clip is refilled from the shared pocket
// (removePocketAmmo + setCurrentClipAmmo, at most one clip). The other Ingram keeps firing meanwhile. Both empty: the game's own
// reload (isClipEmpty is true natively) does it, unchanged. No pocket ammo: nothing happens.
static void ingram_single_reload(const void* self) {
    static double until[2];
    static bool waiting[2];
    if (!g_ingram0951 || !is_player_ws(self)) return;   // every weapon set in the level updates; only the player's matter
    void* arsenal = nullptr;
    uint8_t* sets = ingram_sets(&arsenal);
    if (!sets) { waiting[0] = waiting[1] = false; return; }   // not Dual Ingrams in VR (switch, menu, level): nothing pending
    if (self != sets) return;   // once per frame, from the first set's update
    const int clip[2] = {*(const int*)(sets + 0x2dc), *(const int*)(sets + 0x394 + 0x2dc)};
    if (clip[0] <= 0 && clip[1] <= 0) { waiting[0] = waiting[1] = false; return; }   // native reload of both
    void* inv = arsenal_access_inventory(arsenal);
    if (!inv) return;
    const double now = now_s();
    for (int k = 0; k < 2; k++) {
        if (clip[k] > 0) { waiting[k] = false; continue; }
        int pocket = inv_pocket_ammo(inv);
        if (pocket <= 0) { if (waiting[k]) LOG("MPVR_DUAL_INGRAM_0951: no spare ammo, %s set stays empty", k ? "second" : "first"); waiting[k] = false; continue; }
        if (!waiting[k]) { waiting[k] = true; until[k] = now + kUziReloadSeconds; LOG("MPVR_DUAL_INGRAM_0951: Ingram set %d empty, reloading (pocket %d)", k, pocket); continue; }
        if (now < until[k]) continue;
        const void* db = arsenal_shared_db(arsenal);
        const int size = db ? db_clip_size(db) : 0;
        if (size <= 0 || size > 1000) { waiting[k] = false; continue; }
        const int n = pocket < size ? pocket : size;
        inv_remove_pocket(inv, n);            // n <= pocket; an infinite-ammo inventory keeps its pocket, as in the game's own fillGuns
        const int left = inv_pocket_ammo(inv);
        ws_set_clip(sets + k * 0x394, n); our_w1458(sets + k * 0x394);
        waiting[k] = false;
        LOG("MPVR_DUAL_INGRAM_0951: Ingram set %d reloaded %d rounds, pocket %d -> %d", k, *(const int*)(sets + k * 0x394 + 0x2dc), pocket, left);
    }
}

static void install_dual_ingram_0951() {
    struct { const char* sym; void** fn; uint32_t code[2]; } f[] = {
        {"_ZNK17X_WeaponInventory13getPocketAmmoEv", (void**)&inv_pocket_ammo, {0x39403001, 0x35000061}},
        {"_ZN17X_WeaponInventory16removePocketAmmoEi", (void**)&inv_remove_pocket, {0x39403002, 0x35000122}},
        {"_ZN15X_WeaponArsenal27accessActiveWeaponInventoryEv", (void**)&arsenal_access_inventory, {0xd10083ff, 0xf9000bfe}},
        {"_ZNK15X_WeaponArsenal23getActiveWeaponSharedDBEv", (void**)&arsenal_shared_db, {0xd10043ff, 0xa9007bf3}},
        {"_ZNK16X_SharedDBWeapon11getClipSizeEv", (void**)&db_clip_size, {0xb9408000, 0xd65f03c0}},
        {"_ZN11X_WeaponSet18setCurrentClipAmmoEi", (void**)&ws_set_clip, {0xb902dc01, 0xd65f03c0}},
    };
    bool ok = arsenal_for_character && arsenal_active_id && arsenal_weapon_id_by_name;
    for (auto& e : f) {
        void* p = dlsym(g_lib, e.sym);
        if (!p || memcmp(p, e.code, sizeof e.code)) { LOG("MPVR_DUAL_INGRAM_0951: %s mismatch", e.sym); ok = false; continue; }
        *e.fn = p;
    }
    g_ingram0951 = ok;
    LOG("MPVR_DUAL_INGRAM_0951: left shot sound + single Ingram reload %s", ok ? "ENABLED" : "DISABLED (native behaviour)");
}


// DEV927: a weapon emptied by hand is not reloaded by the game (no endless reload sound)
static bool (*orig_clip_full927)(const void*);
static void (*orig_reload927)(void*);
static void (*orig_reload_max927)(void*);
static bool marked927(const void* arsenal) { return arsenal && player_now() && arsenal_for_character && arsenal_for_character(player_now()) == arsenal && arsenal_active_id && noauto923(arsenal_active_id(arsenal)); }
static void note927(const char* what, const void* arsenal) { static double tl; if (now_s() - tl > 2.0) { tl = now_s(); LOG("MPVR_NO_RELOAD_DEV927: weapon %d emptied by hand: %s (only the stick click loads it)", arsenal_active_id((void*)arsenal), what); } }
static bool hk_clip_full927(const void* a) { if (marked927(a)) { note927("no reload started", a); return true; } return orig_clip_full927(a); }
static void hk_reload927(void* a) { if (marked927(a)) { note927("reload refused", a); return; } orig_reload927(a); }
static void hk_reload_max927(void* a) { if (marked927(a)) { note927("reload refused", a); return; } orig_reload_max927(a); }
static void install_no_reload927() {
    void* f = dlsym(g_lib, "_ZNK15X_WeaponArsenal10isClipFullEv"); void* r = dlsym(g_lib, "_ZN15X_WeaponArsenal6reloadEv"); void* m = dlsym(g_lib, "_ZN15X_WeaponArsenal22reloadAsMuchAsPossibleEv");
    const bool a = f && hook_trampoline(f, (void*)hk_clip_full927, (void**)&orig_clip_full927);
    const bool b = r && hook_trampoline(r, (void*)hk_reload927, (void**)&orig_reload927);
    const bool c = false; (void)m; (void)hk_reload_max927;   /* DEV930: its loop branches back into its first 16 bytes (0x8d9c44 -> 0x8d9c10): never hooked */
    LOG("MPVR_NO_RELOAD_DEV927: isClipFull %d reload %d reloadAsMuchAsPossible %d", (int)a, (int)b, (int)c);
}
static void install_dual_beretta_reload_fix() {
    void* target = dlsym(g_lib, "_ZNK15X_WeaponArsenal11isClipEmptyEv");
    arsenal_for_character = (void*(*)(const void*))dlsym(g_lib, "_ZNK11X_Character16getWeaponArsenalEv");
    arsenal_active_id = (int(*)(const void*))dlsym(g_lib, "_ZNK15X_WeaponArsenal17getActiveWeaponIDEv");
    arsenal_weapon_id_by_name = (int(*)(const void*,const char*))dlsym(g_lib, "_ZNK15X_WeaponArsenal17getWeaponIDByNameEPKc");
    arsenal_pockets_empty = (bool(*)(const void*))dlsym(g_lib, "_ZNK15X_WeaponArsenal15arePocketsEmptyEv");
    weapon_clip_ammo = (int(*)(const void*))dlsym(g_lib, "_ZNK11X_WeaponSet18getCurrentClipAmmoEv");
    // ARM64 instruction words of this EXACT method in Max Payne Android 1.7:
    // sub sp,sp,#0x10 / stp x19,x30,[sp] / mov x19,x0 / ldur x0,[x0,#0x14]  (the last one is the weapon-set pointer load).
    // Fail closed on a different lib/ABI, or if another hook replaced it.
    static const uint32_t original_prologue[] = {
        0xd10043ff, 0xa9007bf3, 0xaa0003f3, 0xf8414000
    };
    if (!target || !arsenal_for_character || !arsenal_active_id ||
        !arsenal_weapon_id_by_name || !arsenal_pockets_empty ||
        !weapon_clip_ammo ||
        hook_symbol_size(g_libName, "_ZNK15X_WeaponArsenal11isClipEmptyEv") < 32 ||
        memcmp(target, original_prologue, sizeof original_prologue)) {
        LOG("MPVR_RELOAD_0929: native function mismatch; fix DISABLED");
        return;
    }
    const bool ok = hook_trampoline(target, (void*)hk_arsenal_clip_empty,
                                    (void**)&orig_arsenal_clip_empty);
    LOG("MPVR_RELOAD_0929: dual reload hook (isClipEmpty, weapon sets via pointer) %s",
        ok ? "INSTALLED" : "FAILED");
    install_no_reload927();   /* DEV927 */
}

// ==== MPVR_MIXED_DUAL_0955: a second, different weapon in the other hand (gun.cpp) =========================================
// Max Payne's X_WeaponArsenal owns two X_WeaponSet objects (arsenal+0x14 -> sets, stride 0x394). Each set has its OWN weapon index
// (+0x2d0), mesh (+0x2c8), clip (+0x2dc) and shooting animation; the animation's messages create that weapon's projectile, case,
// flash and sound (weapon .txt: WEAPONANIM_SHOOT -> P_CreateProjectile(bullet_<weapon>)). The game only fills the second set for a
// UseMultipleGunBones weapon (Dual Berettas / Ingrams). For a mixed pair the active weapon stays in set 0 (the game's own input,
// cadence, reload) and set 1 gets the second weapon with X_WeaponSet::setWeaponIndex (the game's call). Set 1 fires only from its
// own trigger: X_WeaponSetMessage_AnimateShooting(SHOOT=1, ...) built with the game's constructor and passed to the set's own
// receive(), at the weapon's own MaximumShootingFrequency x the character's shooting-frequency multiplier (bullet time).
// Ammo: set 1's clip is filled from and returned to the second weapon's OWN inventory pocket. The arsenal's emptyGunsIntoPockets /
// fillGuns (reload, weapon switch) would pour set 1 into the active weapon's pocket and zero it: while mixed they leave set 1 alone;
// setActiveWeapon (any switch, also by the game) first gives set 1's rounds back to its own pocket and ends the mixed pair; a save
// stores them in the pocket too. Every function is checked against the supported library (instruction words); a mismatch keeps
// the feature off (draws then swap weapons as in 0.9.5.4).
struct SecondWeapon {
    bool ok, on;
    int id, index, gunEmptyAnim;
    void* arsenal;
    uint8_t* set1;
    double nextShot, reloadAt;
    bool prevTrig;
};
static SecondWeapon g_sec;
static bool sw_pipe(const void* arsenal,int id) {
    return arsenal && arsenal_weapon_id_by_name && id>=0 && id==arsenal_weapon_id_by_name(arsenal,"leadpipe");
}

static void* (*sw_access_inventory)(void*, int);              // X_WeaponArsenal::accessWeaponInventory(id)
static const void* (*sw_weapon_db)(const void*, int);         // X_WeaponArsenal::getWeaponSharedDB(id)
static const void* (*sw_active_db)(const void*);              // X_WeaponArsenal::getActiveWeaponSharedDB()
static bool (*sw_container_index)(const void*, int*, int);    // X_SharedDBWeaponContainer::getWeaponIndex(int&, int)
static void (*sw_set_weapon_index)(void*, int);              // X_WeaponSet::setWeaponIndex
static void (*sw_release_object)(void*);                      // X_WeaponSet::releaseWeaponObject
static int (*sw_pocket)(const void*);                         // X_WeaponInventory::getPocketAmmo
static void (*sw_set_pocket)(void*, int);                     // X_WeaponInventory::setPocketAmmo
static void (*sw_remove_pocket)(void*, int);                  // X_WeaponInventory::removePocketAmmo
static int (*sw_clip_size)(const void*);                      // X_SharedDBWeapon::getClipSize
static float (*sw_max_freq)(const void*);                     // X_SharedDBWeapon::getMaximumShootingFrequency
static float (*sw_default_freq)(const void*);                 // X_SharedDBWeapon::getDefaultShootingFrequency
static bool (*sw_multi_bones)(const void*);                   // X_SharedDBWeapon::usesMultipleGunBones
static void (*sw_msg_ctor)(void*, int, int);                  // X_WeaponSetMessage_AnimateShooting(int, int)
static void (*sw_msg_dtor)(void*);                            // ~X_WeaponSetMessage_AnimateShooting()
static void (*sw_time_construct)(void*);                      // X_TimeUpdate::construct()
static void* (*sw_char_props)(void*);                         // X_Character::accessCharacterProperties
static float (*sw_props_freq_mul)(const void*);               // X_CharacterProperties::getShootingFrequencyMultiplier
static uintptr_t (*orig_arsenal_empty_guns)(void*);
static uintptr_t (*orig_arsenal_fill_guns)(void*);
static uintptr_t (*orig_arsenal_set_active)(void*, int);
static uintptr_t (*orig_arsenal_save)(void*, void*);

static int sw_clip(const uint8_t* set) { int v; memcpy(&v, set + 0x2dc, 4); return v; }
int g_secNew1609 = 0; const void* g_secNewWs1609 = nullptr;   /* MPVR_SCENE_ROUNDS_DEV1609: the second set was put in anew */ int g_ourClipW1458 = 0;   /* MPVR_GUN_ROUNDS_DEV1458: our own clip writes */ static const void* g_ourWs1458[32];
static inline void our_w1458(const void* ws) { g_ourWs1458[g_ourClipW1458 & 31] = ws; g_ourClipW1458++; }
bool gun_our_w1458(const void* ws, int from) { for (int j = from > g_ourClipW1458 - 32 ? from : g_ourClipW1458 - 32; j < g_ourClipW1458; j++) if (g_ourWs1458[j & 31] == ws) return true; return false; }
static void sw_set_clip(uint8_t* set, int v) { memcpy(set + 0x2dc, &v, 4); our_w1458(set); }
static bool sw_mine(const void* arsenal) { return g_sec.on && arsenal && arsenal == g_sec.arsenal; }
static void sw_note_message(const void* msg) {   // the game's own "gun empty" animation index, learned from its real shot messages
    int v; memcpy(&v, (const uint8_t*)msg + 0x4c, 4);
    if (v >= 0 && v < 64) g_sec.gunEmptyAnim = v;
}
// Set 1's rounds go back to the second weapon's own pocket.
static void sw_refund() {
    if (!g_sec.on || !g_sec.set1) return;
    const int n = sw_clip(g_sec.set1);
    void* inv = sw_access_inventory(g_sec.arsenal, g_sec.id);
    if (n > 0 && inv) { const int p = sw_pocket(inv); sw_set_pocket(inv, p + n); LOG("MPVR_MIXED_DUAL_0955: %d rounds back to weapon %d pocket (%d -> %d)", n, g_sec.id, p, sw_pocket(inv)); }
    sw_set_clip(g_sec.set1, 0);
}
void second_weapon_stop(const char* why) {
    if (!g_sec.on) return;
    sw_refund();
    if (g_sec.set1 && *(const int*)(g_sec.set1 + 0x2d0) == g_sec.index) sw_release_object(g_sec.set1);   // hide it again (what the game does for a one-gun weapon)
    LOG("MPVR_MIXED_DUAL_0955: second weapon %d off (%s)", g_sec.id, why);
    g_sec.on = false;
    g_sec.set1 = nullptr;
    ingram_sound_reset();
}
bool second_weapon_on() { return g_sec.on; }
bool second_weapon_available() { return g_sec.ok; }
bool second_weapon_is_set(const void* ws) { return g_sec.on && ws == g_sec.set1; }
// Weapon `id` into set 1 of the player's arsenal, next to the active weapon in set 0. False (nothing changed) when it cannot be.
bool second_weapon_start(const void* player, int id) {
    if (!g_sec.ok || !player || id < 0) return false;
    void* arsenal = arsenal_for_character(player);
    if (!arsenal) return false;
    if (g_sec.on) second_weapon_stop("replaced");
    const void* adb = sw_active_db(arsenal);
    extern float g_modGroundGun;   // MPVR_GROUND_GUN_0910: a second weapon of the same kind from the ground (two Desert Eagles)
    if (!adb || sw_multi_bones(adb) || (arsenal_active_id(arsenal) == id && g_modGroundGun < 0.5f)) return false;   // a dual weapon already uses set 1
    uint8_t* sets = (uint8_t*)arsenal_weapon_sets(arsenal);
    if (!sets || !is_player_ws(sets) || !is_player_ws(sets + 0x394)) { LOG("MPVR_MIXED_DUAL_0955: the arsenal's sets are not the player's tracked sets"); return false; }
    void* factory; memcpy(&factory, (const uint8_t*)arsenal + 0x8, sizeof factory);
    const void* container = factory ? *(void* const*)factory : nullptr;
    int index = -1;
    if (!container || !sw_container_index(container, &index, id) || index < 0 || index > 128) { LOG("MPVR_MIXED_DUAL_0955: no weapon index for id %d", id); return false; }
    const void* db = sw_weapon_db(arsenal, id);
    void* inv = sw_access_inventory(arsenal, id);
    if (!db || !inv || sw_multi_bones(db)) return false;
    uint8_t* set1 = sets + 0x394;
    sw_set_weapon_index(set1, index);
    if (!*(void* const*)(set1 + 0x2c8)) { LOG("MPVR_MIXED_DUAL_0955: weapon %d has no mesh for set 1", id); sw_release_object(set1); return false; }
    sw_set_clip(set1, 0);
    const int size = sw_clip_size(db), pocket = sw_pocket(inv);
    const int n = !sw_pipe(arsenal,id) && size > 0 && size < 1000 ? (pocket < size ? pocket : size) : 0;
    if (n > 0) { sw_remove_pocket(inv, n); sw_set_clip(set1, n); }
    g_sec.on = true; g_sec.id = id; g_sec.index = index; g_sec.arsenal = arsenal; g_sec.set1 = set1;
    g_secNew1609++; g_secNewWs1609 = set1;   /* MPVR_SCENE_ROUNDS_DEV1609 */
    ingram_sound_reset(); // new secondary weapon must start its own audio phase
    g_sec.nextShot = 0; g_sec.reloadAt = 0; g_sec.prevTrig = true;   // a trigger already held does not fire at once
    LOG("MPVR_MIXED_DUAL_0955: second weapon id %d (index %d) in set 1, clip %d, pocket %d -> %d", id, index, sw_clip(set1), pocket, sw_pocket(inv));
    return true;
}
// Once per frame (holsters.cpp): the second weapon's own trigger, cadence and reload.

[[maybe_unused]] static void colt_rate_apply1259() {   /* DEV1259: the game's Colt fires as the house's Commando / AKM (fire::kGap[6] = 0.09 s a shot) */
    if (g_classic936) return; int holster_key_gid1259(int); const int id = holster_key_gid1259(9); if (id < 0) return; const void* pl = player_now(); void* ars = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; if (!ars || !sw_weapon_db) return;
    uint8_t* db = (uint8_t*)sw_weapon_db(ars, id); if (!db) return; float* fmax = (float*)(db + 0x98); float* fdef = (float*)(db + 0x9c); const float want = 1.f / 0.09f;
    if (fabsf(*fmax - want) > 0.01f) { LOG("MPVR_COLT_RATE_DEV1262: the game's Colt (id %d) maximum cadence %.2f -> %.2f shots/s, the default %.2f kept (the house: 0.09 s a shot)", id, *fmax, want, *fdef); *fmax = want; } }
static int g_npcIn1115; static float g_pumpOrig1115[2] = {-1.f, -1.f};   /* MPVR_NPC_RATE_1115: > 0: an enemy is being updated: the record stays the game's own */
static void pump_rate_apply() {   /* DEV1109: the manual pump: the game's own cadence of the pump shotgun out of the way (the rack decides), put back when it is off */
    bool armory_pump_on(); if (g_npcIn1115 > 0) return; static float orig = -1.f, origD = -1.f; const void* pl = player_now(); void* ars = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; if (!ars || !sw_weapon_db) return;
    uint8_t* db = (uint8_t*)sw_weapon_db(ars, 7); if (!db) return; float* fmax = (float*)(db + 0x98); float* fdef = (float*)(db + 0x9c);
    if (!g_classic936 && armory_pump_on()) { if (orig < 0.f) { orig = *fmax; origD = *fdef; } g_pumpOrig1115[0] = orig; g_pumpOrig1115[1] = origD; if (*fmax < 14.f) { *fmax = 15.f; *fdef = 15.f; LOG("MPVR_PUMP_RATE_DEV1109: the pump shotgun's own cadence %.2f / %.2f shots/s -> 15: the rack decides", orig, origD); } }
    else if (orig > 0.f) { *fmax = orig; *fdef = origD; LOG("MPVR_PUMP_RATE_DEV1109: the pump shotgun's own cadence back to %.2f", orig); orig = -1.f; } }
/* MPVR_NPC_RATE_1115: while one of these lives the pump shotgun's record holds the game's own cadence (the enemies share it with the player) */
struct NpcRate1115 { float* f = nullptr; float m = 0.f, d = 0.f;
    NpcRate1115() { if (g_npcIn1115++ > 0 || g_pumpOrig1115[0] <= 0.f) return; const void* pl = player_now(); void* ars = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; uint8_t* db = ars && sw_weapon_db ? (uint8_t*)sw_weapon_db(ars, 7) : nullptr; if (!db) return;
        float* q = (float*)(db + 0x98); if (q[0] < 14.f) return; f = q; m = q[0]; d = q[1]; q[0] = g_pumpOrig1115[0]; q[1] = g_pumpOrig1115[1];
        static bool said; if (!said) { said = true; LOG("MPVR_NPC_RATE_1115: the enemies' pump shotgun: %.2f / %.2f shots/s (the player's record %.0f)", q[0], q[1], m); } }
    ~NpcRate1115() { g_npcIn1115--; if (f) { f[0] = m; f[1] = d; } }
    NpcRate1115(const NpcRate1115&) = delete; NpcRate1115& operator=(const NpcRate1115&) = delete; };
static void (*orig_ai_input1115)(void*, const void*);
static void hk_ai_input1115(void* self, const void* tm) { NpcRate1115 own; orig_ai_input1115(self, tm); }
static bool npc_rate1115(void* self) {   /* a shot message of a set that is not the player's: its gaps; the Ingram never above the game's own 8 shots/s */
    const void* pl = player_now(); const uint8_t* ars = pl && arsenal_for_character ? (const uint8_t*)arsenal_for_character(pl) : nullptr; const uint8_t* ps = ars ? (const uint8_t*)arsenal_weapon_sets(ars) : nullptr;
    if (!ps || self == ps || self == ps + 0x394) return false;
    const int id = *(const int*)((const uint8_t*)self + 0x2d0); if (id < 0 || id > 31) return false;
    static struct { void* s; double t; } last[24]; static int at; static struct { int n, drop; float mn, sum; } st[32]; static double tl; extern float g_vrTimeMul; const double now = now_s();
    int k = -1; for (int i = 0; i < 24; i++) if (last[i].s == self) { k = i; break; }
    if (k < 0) { k = at++ % 24; last[k].s = self; last[k].t = -100.0; }
    const double gap = now - last[k].t; const bool drop = (id == 8 || id == 9) && gap < 0.11;
    if (drop) st[id].drop++; else { last[k].t = now; if (gap < 4.0) { auto& q = st[id]; if (!q.n || gap < q.mn) q.mn = (float)gap; q.n++; q.sum += (float)gap; } }
    if (now - tl > 5.0) { tl = now; for (int i = 0; i < 32; i++) if (st[i].n || st[i].drop) { LOG("MPVR_NPC_RATE_1115: enemies' weapon %d: %d gaps, shortest %.0f ms, mean %.0f ms, %d too early dropped, time x%.2f", i, st[i].n, st[i].mn * 1000.f, st[i].n ? st[i].sum / st[i].n * 1000.f : 0.f, st[i].drop, g_vrTimeMul); st[i] = {}; } }
    return drop; }
struct Colt0Fast1263 { void* set = nullptr; int gi = -1; double at = 0.0; bool due = false; alignas(8) uint8_t msg[0x58]; };   /* MPVR_COLT_FAST_DEV1263 */
static Colt0Fast1263 g_c0f;
static void colt0_note1263(void* self, int gi, const void* msg) {   /* a Colt round the game passed on (its rules kept): one more of ours half way while the trigger is held */
    if (g_classic936 || gi < 0 || gi > 1) return; int holster_ground_key(int); if (holster_ground_key(*(const int*)((const uint8_t*)self + 0x2d0)) != 9 || second_weapon_is_set(self)) return;
    g_c0f.set = self; g_c0f.gi = gi; g_c0f.at = now_s(); g_c0f.due = true; memcpy(g_c0f.msg, msg, sizeof g_c0f.msg); { static double tl; static int n; n++; if (now_s() - tl > 2.0) { tl = now_s(); LOG("MPVR_COLT_FAST_DEV1264: the game's Colt round noted (%d in 2 s), gun %d", n, gi); n = 0; } } }
static void colt0_why1264(const char* w) { static double tl; if (now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_COLT_FAST_DEV1264: no half-way round: %s", w); } }
void colt0_frame1263() {   /* once a frame (holsters.cpp) */
    if (!g_c0f.due || !g_c0f.set) return; const double now = now_s(); extern float g_vrTimeMul; const float tmul = g_vrTimeMul < 1.f ? (g_vrTimeMul > 0.05f ? g_vrTimeMul : 0.05f) : 1.f;
    const double half = (1.0 / 12.0) / tmul; if (now < g_c0f.at + half) return; g_c0f.due = false;
    const int gi = g_c0f.gi; if (!g_gun[gi].valid || g_gun[gi].ws != g_c0f.set || now - g_c0f.at > half + 0.06) { colt0_why1264("the gun changed or late"); return; }   /* the gun changed or a stall: no late round */
    const int hh = g_gun[gi].left ? 0 : 1; bool magsys_game_blocked_mv(int); if (fire_value(g_gun[gi].left ? 4 : 5) < 0.2f) { colt0_why1264("trigger let go"); return; } if (magsys_game_blocked_mv(hh)) { colt0_why1264("the magazine blocks"); return; }
    uint8_t* set = (uint8_t*)g_c0f.set; const int clip = sw_clip(set); if (clip <= 0) { colt0_why1264("empty"); return; }
    alignas(8) uint8_t local[0x58]; memcpy(local, g_c0f.msg, sizeof local); if (sw_time_construct) sw_time_construct(local + 0x20);   /* no message lag */
    g_gunQuietUntil[gi] = 0.0; shot_ev1619(set); orig_ws_shoot_msg(set, local);
    { g_gunShotAt[gi] = now; ingram_flash_shot(set);   /* DEV1264: the set may take its round later */ thrown_shot_hit(g_gun[gi].to, g_gun[gi].ctrl + 6); prop_shot(g_gun[gi].to, g_gun[gi].ctrl + 6); }
    { static double tl; static int n; n++; if (now - tl > 2.0) { tl = now; LOG("MPVR_COLT_FAST_DEV1263: hand %d: our round half way after the game's (%d in 2 s), clip %d -> %d", hh, n, clip, sw_clip(set)); n = 0; } } }
void second_weapon_frame(const void* player, bool trigger, bool automatic) {
    if (!g_sec.on) return;
    void* arsenal = player ? arsenal_for_character(player) : nullptr;
    if (arsenal != g_sec.arsenal || arsenal_weapon_sets(arsenal) + 0x394 != g_sec.set1 ||
        *(const int*)(g_sec.set1 + 0x2d0) != g_sec.index || !*(void* const*)(g_sec.set1 + 0x2c8)) {
        LOG("MPVR_MIXED_DUAL_0955: set 1 was changed by the game; second weapon dropped");
        g_sec.on = false; g_sec.set1 = nullptr;
        return;
    }
    if (sw_pipe(arsenal,g_sec.id)) {g_sec.prevTrig=trigger;return;} // physical melee only, no ammo/reload/trigger shooting
    const double now = now_s();
    const void* db = sw_weapon_db(arsenal, g_sec.id);
    if (!db) return;
    int clip = sw_clip(g_sec.set1);
    if (clip <= 0 && noauto923(g_sec.id)) { g_sec.reloadAt = 0; }   /* DEV932: emptied by hand: only the stick click loads it */
    else if (clip <= 0) {   // own reload from its own pocket (no reload animation on the off-hand weapon)
        void* inv = sw_access_inventory(arsenal, g_sec.id);
        const int pocket = inv ? sw_pocket(inv) : 0;
        if (pocket <= 0) { g_sec.reloadAt = 0; }
        else if (g_sec.reloadAt == 0) { g_sec.reloadAt = now + 1.5; LOG("MPVR_MIXED_DUAL_0955: second weapon empty, reloading (pocket %d)", pocket); }
        else if (now >= g_sec.reloadAt) {
            const int size = sw_clip_size(db);
            const int n = size > 0 && size < 1000 ? (pocket < size ? pocket : size) : 0;
            if (n > 0) { sw_remove_pocket(inv, n); sw_set_clip(g_sec.set1, n); LOG("MPVR_MIXED_DUAL_0955: second weapon reloaded %d", n); }
            g_sec.reloadAt = 0;
        }
    }
    clip = sw_clip(g_sec.set1);
    const bool fresh = trigger && !g_sec.prevTrig;
    g_sec.prevTrig = trigger;
    extern float g_vrTimeMul; const float tmul = g_vrTimeMul < 1.f ? (g_vrTimeMul > 0.05f ? g_vrTimeMul : 0.05f) : 1.f; const bool slow = tmul < 0.95f;   // DEV273
    if (!trigger || clip <= 0 || now < g_sec.nextShot || (!fresh && !automatic && !slow)) return;
    float mul = 1.f;
    if (sw_char_props && sw_props_freq_mul) if (void* props = sw_char_props((void*)player)) mul = sw_props_freq_mul(props);
    if (!(mul > 0.05f) || !(mul < 20.f)) mul = 1.f;
    float f = sw_max_freq(db);   // the game's own player cadence: X_PlayerInputEvaluator::State_ShootingBase uses 1 / (MaximumShootingFrequency x multiplier)
    if (!(f > 0.1f) || !(f < 60.f)) f = sw_default_freq(db);
    if (!(f > 0.1f) || !(f < 60.f)) f = 4.f;
    const double base = (g_sec.nextShot > 0 && now - g_sec.nextShot < 0.1) ? g_sec.nextShot : now;   // held: steady cadence, not rounded up to frames
    g_sec.nextShot = base + 1.0 / (f * mul) / tmul;   // DEV273: the game's time (bullet time) stretches the interval like the first weapon's
    alignas(16) uint8_t msg[0x100];
    memset(msg, 0, sizeof msg);
    sw_msg_ctor(msg, 1 /* WEAPONANIM_SHOOT */, g_sec.gunEmptyAnim);
    sw_time_construct(msg + 0x20);   // no message lag
    g_gunQuietUntil[0] = g_gunQuietUntil[1] = 0.0;
    shot_ev1619(g_sec.set1); orig_ws_shoot_msg(g_sec.set1, msg);
    // This route bypasses hk_ws_shoot_msg; only a confirmed secondary-Uzi round
    // should produce its audio. Cadence, ammo and the native call are unchanged.
    if(sw_clip(g_sec.set1)<clip)ingram_sound_shot(g_sec.set1,msg);
    if(sw_clip(g_sec.set1)<clip)ingram_flash_shot(g_sec.set1);   // MPVR_UZI_FLASH_0900: this route bypasses hk_ws_shoot_msg
    if(sw_clip(g_sec.set1)<clip){for(int i=0;i<2;i++)if(g_gun[i].valid&&g_gun[i].ws==g_sec.set1){thrown_shot_hit(g_gun[i].to,g_gun[i].ctrl+6);prop_shot(g_gun[i].to,g_gun[i].ctrl+6);}}   // MPVR_SHOT_HITS_THROWN_0910
    sw_msg_dtor(msg);
    for (int i = 0; i < 2; i++) if (g_gun[i].valid && g_gun[i].ws == g_sec.set1) g_gunShotAt[i] = now;
    if (g_objLog) LOG("MPVR_MIXED_DUAL_0955: second weapon shot, clip %d -> %d", clip, sw_clip(g_sec.set1));
}
// While a mixed pair is on, the arsenal's own ammo moves never touch set 1.
static uintptr_t hk_arsenal_empty_guns(void* arsenal) {
    if (!sw_mine(arsenal)) return orig_arsenal_empty_guns(arsenal);
    const int n = sw_clip(g_sec.set1); sw_set_clip(g_sec.set1, 0);
    uintptr_t r = orig_arsenal_empty_guns(arsenal);
    sw_set_clip(g_sec.set1, n);
    return r;
}
static uintptr_t hk_arsenal_fill_guns(void* arsenal) {
    if (!sw_mine(arsenal)) return orig_arsenal_fill_guns(arsenal);
    const int n = sw_clip(g_sec.set1);
    uintptr_t r = orig_arsenal_fill_guns(arsenal);
    sw_set_clip(g_sec.set1, n);
    return r;
}
static uintptr_t hk_arsenal_set_active(void* arsenal, int id) {
    const void* player=player_now();
    const int held=holster_held_empty_id();
    if (held>=0 && held!=id && player && arsenal_for_character && arsenal_for_character(player)==arsenal) {
        holster_cancel_auto_change(held);
        LOG("MPVR_EMPTY_KEEP_0915: native arsenal switch %d -> %d cancelled; hand keeps weapon",held,id);
        return 0;
    }

    if (sw_mine(arsenal)) second_weapon_stop("weapon switch");
    return orig_arsenal_set_active(arsenal, id);
}
static uintptr_t hk_arsenal_save(void* arsenal, void* file) {
    if (!sw_mine(arsenal)) return orig_arsenal_save(arsenal, file);
    void* inv = sw_access_inventory(arsenal, g_sec.id);
    const int n = sw_clip(g_sec.set1), p = inv ? sw_pocket(inv) : 0;
    if (inv && n > 0) { sw_set_pocket(inv, p + n); sw_set_clip(g_sec.set1, 0); }   // the save keeps the rounds in their own pocket
    uintptr_t r = orig_arsenal_save(arsenal, file);
    if (inv && n > 0) { sw_set_pocket(inv, p); sw_set_clip(g_sec.set1, n); }
    return r;
}
static void install_second_weapon_0955() {
    struct { const char* sym; void** fn; uint32_t code[2]; } f[] = {
        {"_ZN15X_WeaponArsenal21accessWeaponInventoryEi", (void**)&sw_access_inventory, {0xd100c3ff, 0x2a0103e2}},
        {"_ZNK15X_WeaponArsenal17getWeaponSharedDBEi", (void**)&sw_weapon_db, {0xd100c3ff, 0x2a0103e2}},
        {"_ZNK15X_WeaponArsenal23getActiveWeaponSharedDBEv", (void**)&sw_active_db, {0xd10043ff, 0xa9007bf3}},
        {"_ZNK25X_SharedDBWeaponContainer14getWeaponIndexERii", (void**)&sw_container_index, {0xf00016c3, 0xf8474006}},
        {"_ZN11X_WeaponSet14setWeaponIndexEi", (void**)&sw_set_weapon_index, {0xd10083ff, 0xa90053f3}},
        {"_ZN11X_WeaponSet19releaseWeaponObjectEv", (void**)&sw_release_object, {0xd10083ff, 0xa90053f3}},
        {"_ZNK17X_WeaponInventory13getPocketAmmoEv", (void**)&sw_pocket, {0x39403001, 0x35000061}},
        {"_ZN17X_WeaponInventory13setPocketAmmoEi", (void**)&sw_set_pocket, {0x37f800e1, 0xb9000001}},
        {"_ZN17X_WeaponInventory16removePocketAmmoEi", (void**)&sw_remove_pocket, {0x39403002, 0x35000122}},
        {"_ZNK16X_SharedDBWeapon11getClipSizeEv", (void**)&sw_clip_size, {0xb9408000, 0xd65f03c0}},
        {"_ZNK16X_SharedDBWeapon27getMaximumShootingFrequencyEv", (void**)&sw_max_freq, {0xbd409800, 0xd65f03c0}},
        {"_ZNK16X_SharedDBWeapon27getDefaultShootingFrequencyEv", (void**)&sw_default_freq, {0xbd409c00, 0xd65f03c0}},
        {"_ZNK16X_SharedDBWeapon20usesMultipleGunBonesEv", (void**)&sw_multi_bones, {0x3941a800, 0xd65f03c0}},
        {"_ZN34X_WeaponSetMessage_AnimateShootingC1Eii", (void**)&sw_msg_ctor, {0xd10083ff, 0xa90053f3}},
        {"_ZN34X_WeaponSetMessage_AnimateShootingD1Ev", (void**)&sw_msg_dtor, {0x900025c1, 0xd10043ff}},
        {"_ZN12X_TimeUpdate9constructEv", (void**)&sw_time_construct, {0xd10043ff, 0xa9007bf3}},
        {"_ZNK21X_CharacterProperties30getShootingFrequencyMultiplierEv", (void**)&sw_props_freq_mul, {0xbd409400, 0xd65f03c0}},
    };
    bool ok = arsenal_for_character && arsenal_active_id && orig_ws_shoot_msg;
    for (auto& e : f) {
        void* p = dlsym(g_lib, e.sym);
        if (!p || memcmp(p, e.code, sizeof e.code)) { LOG("MPVR_MIXED_DUAL_0955: %s mismatch", e.sym); ok = false; continue; }
        *e.fn = p;
    }
    sw_char_props = (void* (*)(void*))dlsym(g_lib, "_ZN11X_Character25accessCharacterPropertiesEv");
    // The arsenal functions whose ammo moves must leave set 1 alone (whole functions, prologues checked).
    struct { const char* sym; void* hk; void** orig; uint32_t code[4]; } h[] = {
        {"_ZN15X_WeaponArsenal20emptyGunsIntoPocketsEv", (void*)hk_arsenal_empty_guns, (void**)&orig_arsenal_empty_guns, {0xd100c3ff, 0xa90053f3, 0xaa0003f4, 0xd2800013}},
        {"_ZN15X_WeaponArsenal8fillGunsEv", (void*)hk_arsenal_fill_guns, (void**)&orig_arsenal_fill_guns, {0xd10083ff, 0xa9017bf5, 0xa90053f3, 0xaa0003f5}},
        {"_ZN15X_WeaponArsenal15setActiveWeaponEi", (void*)hk_arsenal_set_active, (void**)&orig_arsenal_set_active, {0xd100c3ff, 0xa90053f3, 0xf9000bfe, 0x2a0103f4}},
        {"_ZN15X_WeaponArsenal4saveER12R_MemoryFile", (void*)hk_arsenal_save, (void**)&orig_arsenal_save, {0xd10103ff, 0xa9027bf7, 0xa90053f3, 0xa9015bf5}},
    };
    for (auto& e : h) {
        void* p = dlsym(g_lib, e.sym);
        if (!p || memcmp(p, e.code, sizeof e.code) || hook_symbol_size(g_libName, e.sym) < 32) { LOG("MPVR_MIXED_DUAL_0955: %s mismatch", e.sym); ok = false; }
    }
    if (ok) {   // all or nothing: a partly hooked arsenal could lose rounds
        for (auto& e : h) if (!hook_trampoline(dlsym(g_lib, e.sym), e.hk, e.orig)) { LOG("MPVR_MIXED_DUAL_0955: hook %s FAILED", e.sym); ok = false; }
    }
    g_sec.ok = ok && orig_arsenal_empty_guns && orig_arsenal_fill_guns && orig_arsenal_set_active && orig_arsenal_save;
    g_sec.gunEmptyAnim = 4;
    LOG("MPVR_MIXED_DUAL_0955: two different weapons %s", g_sec.ok ? "ENABLED" : "DISABLED (a draw swaps weapons)");
}

// ==== MPVR_BERETTA_SEMI_DEV8: Berettas fire once per pull of the trigger =========================================================
// Cause: the game's own shooting rule (X_PlayerInputEvaluator::State_ShootingBase::evaluateShooting, verified in Mobile 1.7) fires
// again while the fire input stays down as soon as its "second time segment" ends - for every weapon. A VR trigger held down is
// therefore an automatic Beretta. Fix (Berettas only): a physical press of a trigger (hysteresis 0.55 down / 0.30 up) arms that hand;
// the game sees fire down while a hand is armed. When the game's own evaluateShooting decides on a shot (its cooldown, reload and
// Bullet Time timing unchanged), the armed hands become authorized and are disarmed, so the fire input goes up again: holding gives
// at most one shot. A press the game turns into a reload is dropped. With Dual Berettas the shot message of each set passes only
// for an authorized hand, however many frames later it arrives. No cadence timer of our own; Uzi and all other weapons unchanged.
static bool (*orig_eval_shooting)(void*, bool*, unsigned*, bool);
static struct { bool ok, down[2], armed[2], auth[2]; double armedAt[2], authAt[2]; int single = -1, dual = -1, deagle = -1; const void* arsenal; } g_bs;   // deagle: MPVR_DEAGLE_SEMI_0900
static void bs_use1542(int h) { if (h >= 0 && h < 2) { g_bs.auth[h] = false; g_bs.armed[h] = false; } }   /* MPVR_DUAL_ONE_SHOT_DEV1542 */
static bool g_evalHooked0914;   // DEV270: evaluateShooting is hooked by the empty-keep guard, which carries the semi-automatic rule
static const double kBerettaArmSeconds = 3.0;   // a press the game never took (real time; long enough for Bullet Time)
extern float g_vrTimeMul;   // the game's time multiplier (bullet time < 1), defined below
static double g_lastShotT; static float g_berGameMin = 0.25f;   // DEV269: time of the last accepted single-gun shot; the Beretta's shortest shot-to-shot time in game seconds
static int beretta_raw_kind() {   // 0 none, 1 Beretta, 2 Dual Berettas (DEV775: also in bullet time)
    // DEV272: see beretta_active_kind
    if (!g_bs.ok || !g_stereoOn || !g_stereoWorldPrev || !g_isInGame || !*g_isInGame) return 0;
    const void* player = player_now();
    const void* arsenal = player ? arsenal_for_character(player) : nullptr;
    if (!arsenal) return 0;
    if (arsenal != g_bs.arsenal) { g_bs.arsenal = arsenal; g_bs.single = arsenal_weapon_id_by_name(arsenal, "beretta"); g_bs.dual = arsenal_weapon_id_by_name(arsenal, "berettadual"); g_bs.deagle = arsenal_weapon_id_by_name(arsenal, "deserteagle"); }
    const int id = arsenal_active_id(arsenal);
    return id >= 0 && id == g_bs.dual ? 2 : id >= 0 && (id == g_bs.single || id == g_bs.deagle) ? 1 : 0;   // MPVR_DEAGLE_SEMI_0900: the Desert Eagle as a single gun
}
static int beretta_active_kind() { return g_vrTimeMul < 0.95f ? 0 : beretta_raw_kind(); }   // DEV272: bullet time: native, time-based fire for both hands
static int beretta_bt_kind() { return g_vrTimeMul < 0.95f ? beretta_raw_kind() : 0; }   // DEV775
static struct { bool down[2], latch[2], was; double at[2]; } g_btTap;   // DEV775: bullet time: a press waits for the game to take its shot
float beretta_bt_axis() {
    const int kind = beretta_bt_kind(); const double now = now_s();
    if (!kind) { if (g_btTap.was) { g_btTap.was = false; for (int h = 0; h < 2; h++) { g_bs.down[h] = fire_value(h ? 5 : 4) >= 0.55f; if (g_btTap.latch[h]) { g_btTap.latch[h] = false; g_bs.armed[h] = true; g_bs.armedAt[h] = now; } } } return 0.f; }   // bullet time ended: the press waits on outside it
    if (!g_btTap.was) { g_btTap.was = true; for (int h = 0; h < 2; h++) { g_btTap.down[h] = fire_value(h ? 5 : 4) >= 0.55f; g_btTap.latch[h] = g_bs.armed[h]; g_btTap.at[h] = now; g_bs.armed[h] = false; } }
    for (int h = 0; h < 2; h++) {
        const float v = (kind == 2 || h == aim_hand()) ? fire_value(h ? 5 : 4) : 0.f;
        if (!g_btTap.down[h] && v >= 0.55f) { g_btTap.down[h] = true; g_btTap.latch[h] = true; g_btTap.at[h] = now; }
        else if (g_btTap.down[h] && v <= 0.30f) g_btTap.down[h] = false;
        if (g_btTap.latch[h] && now - g_btTap.at[h] > kBerettaArmSeconds) { g_btTap.latch[h] = false; LOG("MPVR_BT_TAP_DEV775: hand %d: the game did not take the press", h); }
    }
    return g_btTap.latch[0] || g_btTap.latch[1] ? 1.f : 0.f;
}
bool beretta_semi_active() { return beretta_active_kind() != 0; }
static bool deagle_active() { const void* p = player_now(); const void* a = p ? arsenal_for_character(p) : nullptr; return a && g_bs.deagle >= 0 && arsenal_active_id(a) == g_bs.deagle; }   // DEV269
float beretta_fire_axis() {
    const int kind = beretta_active_kind();
    const double now = now_s();
    static int lastKind;
    if (kind != lastKind) {   // a Beretta just became active: a trigger already held is not a new press; nothing old carries over
        lastKind = kind;
        for (int h = 0; h < 2; h++) { g_bs.down[h] = fire_value(h ? 5 : 4) >= 0.55f; g_bs.armed[h] = g_bs.auth[h] = false; }
    }
    for (int h = 0; h < 2; h++) {
        const float v = (kind == 2 || h == aim_hand()) ? fire_value(h ? 5 : 4) : 0.f;
        if (!g_bs.down[h] && v >= 0.55f) { g_bs.down[h] = true; g_bs.armed[h] = true; g_bs.armedAt[h] = now; }
        else if (g_bs.down[h] && v <= 0.30f) g_bs.down[h] = false;
        if (g_bs.armed[h] && now - g_bs.armedAt[h] > kBerettaArmSeconds) g_bs.armed[h] = false;
    }
    if (kind == 1 && g_vrTimeMul < 0.95f && g_lastShotT > 0.0 && (now - g_lastShotT) * g_vrTimeMul < g_berGameMin && deagle_active()) return 0.f;   // DEV269: the Deagle waits like the Beretta in bullet time (the press stays armed)
    return kind && (g_bs.armed[0] || g_bs.armed[1] || pr_open1501(0) || pr_open1501(1)) ? 1.f : 0.f;   /* MPVR_SHOT_LEDGER_DEV1501: asked while a press is open */
}
static bool hk_eval_shooting(void* self, bool* reloading, unsigned* anim, bool flag) {
    const bool shoot = orig_eval_shooting(self, reloading, anim, flag);
    { bool armory_stk_game_hand(int h); static bool shot[2]; for (int h = 0; h < 2; h++) { if (!armory_stk_game_hand(h)) { shot[h] = false; continue; } if (fire_value(h ? 5 : 4) < 0.30f) shot[h] = false; }   /* MPVR_STRIKER_DEV1311: semi-automatic: one shot a press */
      if (shoot) for (int h = 0; h < 2; h++) if (armory_stk_game_hand(h) && fire_value(h ? 5 : 4) >= 0.30f) { if (shot[h]) return false; shot[h] = true; static double lt; if (now_s() - lt > 1.0) { lt = now_s(); LOG("MPVR_STRIKER_DEV1311: hand %d: a shot (semi-automatic: the next one after the trigger is let go)", h); } } }
    if (const int bk = beretta_bt_kind()) {   // DEV775
        const double now = now_s();
        if (shoot) for (int h = 0; h < 2; h++) { const bool tap = g_btTap.latch[h], held = (bk == 2 || h == aim_hand()) && fire_value(h ? 5 : 4) >= 0.2f; if (tap) { g_btTap.latch[h] = false; g_bs.auth[h] = true; g_bs.authAt[h] = now; LOG("MPVR_BT_TAP_DEV775: hand %d: the press taken after %.0f ms, time x%.2f", h, (now - g_btTap.at[h]) * 1000.0, g_vrTimeMul); } static double lastFx[2]; if ((tap || held) && now - lastFx[h] > 0.1) { lastFx[h] = now; beretta_fx_decided(h); } }
        else if (reloading && *reloading) g_btTap.latch[0] = g_btTap.latch[1] = false;
    }
    if (shoot && beretta_raw_kind() == 2) for (int h = 0; h < 2; h++) if (pr_open1501(h)) beretta_fx_decided(h);   /* MPVR_DUAL_SND_NOW_DEV1502: the pressed hand owes its sound / flash (also in bullet time) */
    if (beretta_active_kind()) {
        const double now = now_s();
        if (shoot && beretta_active_kind() == 1 && g_lastShotT > 0.0 && now - g_lastShotT < 0.03) return false;   // DEV271: one shot per press: the same game step asking again is not a new shot
        if (shoot) {
            for (int h = 0; h < 2; h++) if (g_bs.armed[h]) { g_bs.armed[h] = false; g_bs.auth[h] = true; g_bs.authAt[h] = now; beretta_fx_decided(h); }
            if (beretta_active_kind() == 1) {   // DEV269
                const double dr = now - g_lastShotT; const float mul = g_vrTimeMul;
                if (g_lastShotT > 0.0 && mul < 0.95f && dr < 3.0) {
                    const bool de = deagle_active(); const float norm = (float)dr * mul;
                    if (!de && norm >= 0.15f && norm < g_berGameMin) g_berGameMin = norm;   // the Beretta's own shortest time (game seconds)
                    LOG("MPVR_SLOWMO_DEV269: %s shot, %.3f s real = %.3f s game time (x%.2f); Beretta shortest %.3f s", de ? "Deagle" : "Beretta", dr, norm, mul, g_berGameMin);
                }
                g_lastShotT = now;
            }
            if (g_objLog) LOG("MPVR_BERETTA_SEMI_DEV8: shot accepted (auth L%d R%d)", (int)g_bs.auth[0], (int)g_bs.auth[1]);
        } else if (reloading && *reloading && (g_bs.armed[0] || g_bs.armed[1])) {
            g_bs.armed[0] = g_bs.armed[1] = false;   // the press became a reload, not a shot; a held trigger does not fire after it
            if (g_objLog) LOG("MPVR_BERETTA_SEMI_DEV8: press used for a reload");
        }
    }
    return shoot;
}
// MPVR_DUAL_BT_DEV1052: Dual Berettas in bullet time: the other gun when it has a taken press and rounds (its press is used up here), else nullptr
static GunT* dual_bt_retarget(GunT* g) {
    if (beretta_active_kind() != 2 || !g) return nullptr; const int oi = 1 - (int)(g - g_gun);   /* DEV1053: in normal time too */ if (oi < 0 || oi > 1) return nullptr; GunT* go = &g_gun[oi];
    if (!go->valid || !go->ws || go->ws == g->ws || go->left == g->left) return nullptr; const int oh = go->left ? 0 : 1;
    if (!g_bs.auth[oh] || now_s() - g_bs.authAt[oh] >= kBerettaArmSeconds || *(const int*)((const uint8_t*)go->ws + 0x2dc) <= 0) return nullptr;
    g_bs.auth[oh] = false; LOG("MPVR_DUAL_BT_DEV1052: %s set message given to the pressed %s gun (time x%.2f)", g->left ? "left" : "right", go->left ? "left" : "right", g_vrTimeMul); return go;
}
// Dual Berettas: true when it decided (drop set), false when another rule applies.
static bool beretta_message_gate(bool left, bool* drop) {
    if (const int bk886 = beretta_bt_kind()) { const int bh = left ? 0 : 1; if (g_bs.auth[bh] && now_s() - g_bs.authAt[bh] < kBerettaArmSeconds) { g_bs.auth[bh] = false; *drop = false; if (bk886 == 1) { static double t886; if (now_s() - t886 > 1.0) { t886 = now_s(); LOG("MPVR_BT_TAP_DEV886: hand %d: its taken press fires (single gun / mixed pair)", bh); } } return true; } return false; }   /* DEV886: kind 1 too */   // DEV775: its press was taken; otherwise the held-trigger rule
    if (beretta_active_kind() != 2) return false;
    const int h = left ? 0 : 1;
    bool ok = g_bs.auth[h] && now_s() - g_bs.authAt[h] < kBerettaArmSeconds;
    if (!ok && g_bs.armed[h] && now_s() - g_bs.armedAt[h] < 0.5) { ok = true; g_bs.armed[h] = false; LOG("MPVR_BERETTA_GATE_DEV1500: hand %d: the shot taken in the same step as its press: passes with that press", h); }   /* MPVR_BERETTA_GATE_DEV1500 */
    else if (!ok && fire_value(h ? 5 : 4) >= 0.55f) { static double l1500; if (now_s() - l1500 > 0.5) { l1500 = now_s(); LOG("MPVR_BERETTA_GATE_DEV1500: hand %d DROPPED with the trigger held: auth %d (%.2f s ago) armed %d (%.2f s ago) down %d, other hand auth %d armed %d", h, (int)g_bs.auth[h], now_s() - g_bs.authAt[h], (int)g_bs.armed[h], now_s() - g_bs.armedAt[h], (int)g_bs.down[h], (int)g_bs.auth[1 - h], (int)g_bs.armed[1 - h]); } }
    g_bs.auth[h] = false;   // one accepted press, one shot message
    *drop = !ok;
    return true;
}
static void install_beretta_semi_dev8() {
    const char* sym = "_ZN22X_PlayerInputEvaluator18State_ShootingBase16evaluateShootingERbRjb";
    if (g_evalHooked0914) {   // DEV270: the one hook is already there (hk_evaluate_shooting calls hk_eval_shooting)
        g_bs.ok = arsenal_for_character && arsenal_active_id && arsenal_weapon_id_by_name;
        LOG("MPVR_BERETTA_SEMI_DEV8: semi-automatic Berettas %s (through the empty-keep hook of evaluateShooting)", g_bs.ok ? "ENABLED" : "DISABLED (no arsenal accessors)");
        return;
    }
    void* target = dlsym(g_lib, sym);
    static const uint32_t prologue[] = {0xd100c3ff, 0xa90053f3, 0xa9015bf5, 0xf90013fe};
    if (!target || !arsenal_for_character || !arsenal_active_id || !arsenal_weapon_id_by_name ||
        memcmp(target, prologue, sizeof prologue) || hook_symbol_size(g_libName, sym) < 64) {
        LOG("MPVR_BERETTA_SEMI_DEV8: evaluateShooting mismatch; Berettas keep the native held-trigger rule");
        return;
    }
    g_bs.ok = hook_trampoline(target, (void*)hk_eval_shooting, (void**)&orig_eval_shooting);
    LOG("MPVR_BERETTA_SEMI_DEV8: semi-automatic Berettas %s", g_bs.ok ? "ENABLED" : "hook FAILED (native rule)");
}


// ==== MPVR_BERETTA_FX_DEV9: one Dual Beretta shot = one shot sound and one muzzle flash ===========================================
// Cause (default_skeleton.txt, CHARANIM_SHOOTBERETTADUAL, verified in the game's x_data.ras): ONE native Dual Beretta shot sends
// RightHandWeapon AnimateShooting (frame 0) and LeftHandWeapon AnimateShooting (frame 3), and SEPARATELY the shot sounds and flashes:
// RightHandWeapon->A_Play3DSound(weapons, shoot_beretta) + PS_StartEffect(Muzzle_Beretta) at frame 0, the same for LeftHandWeapon at
// frame 8. In VR one trigger fires one gun (the other set's AnimateShooting is dropped), but the other gun's frame-8 sound was only
// silenced by the 0.35 s quiet timer or while the firing trigger was still held. Since DEV 0.8 a semi-automatic tap releases the
// trigger at once, so the other gun's shot sound (and flash) came about a quarter second later: two shots heard for one bullet
// (always in Bullet Time, where frame 8 comes later still). Fix: for Dual Berettas, a set's shoot_beretta sound and Muzzle_Beretta
// flash follow the decision on that set's own latest AnimateShooting: passed with a round = played, dropped or empty = silent.
// Reload and every other sound/effect, every other weapon, ORIGINAL/NEW and the Bullet Time pitch are untouched.
// MPVR_BERETTA_FX_DEV10: DEV 0.9 decided by the record of the set's LAST AnimateShooting. The right gun's shot sound is sent in the
// same animation frame (0) as its AnimateShooting and reaches the set before it, so after a LEFT shot (right set's message dropped:
// record "quiet") a following RIGHT shot's sound was judged by that old record and dropped: left -> right gave a silent right gun.
// Now each hand keeps its own shot: when the game's evaluateShooting accepts a shot for a hand (hk_eval_shooting, the DEV 0.8
// authorization), that hand owes exactly one shoot_beretta sound and one Muzzle_Beretta flash, whichever comes first, message order
// and the other hand's shots do not matter. A hand with no accepted shot gets none (the native second sound of a one-gun shot stays
// silent), an empty clip gets none. Both triggers in one shot = both hands owe theirs.
static struct { double at; bool sound, flash, fired; } g_bfx[2];   // per hand (0 left, 1 right): last accepted shot, effects still owed, its round taken
static const double kBerettaFxSeconds = 2.0;   // frame 8 at the slowest Bullet Time comes well within this (real time)
static const char* (*msg_sound_name)(const void*);      // X_AudioMessage_PlaySound::getEffectName
static const char* (*msg_particle_name)(const void*);   // X_ParticleSystemMessage_PlayAnimation::getParticleSystemName
static void beretta_fx_decided(int hand) {
    if (hand < 0 || hand > 1 || beretta_raw_kind() != 2) return;   // DEV775: raw: also in bullet time
    g_bfx[hand] = {now_s(), true, true, false};
    if (g_objLog) LOG("MPVR_BERETTA_FX_DEV10: %s Beretta shot accepted: owes sound + flash", hand ? "right" : "left");
}
// The hand of one of the player's two Dual Beretta sets, or -1.
static int beretta_fx_hand(const void* set) {
    if (!set || !msg_sound_name || !msg_particle_name || beretta_raw_kind() != 2) return -1;   // DEV775: raw: also in bullet time
    const void* player = player_now();
    const uint8_t* sets = player ? arsenal_weapon_sets(arsenal_for_character(player)) : nullptr;
    if (!sets || (set != sets && set != sets + 0x394)) return -1;
    const GunT* g = gun_for(set);
    return g ? (g->left ? 0 : 1) : -1;
}
// MPVR_DUAL_FX_DEV1054: the other Dual Beretta set when this one owes no effect and the other fired its round and still owes it (a handed-over shot)
static void* beretta_fx_redirect(const void* set, bool flash) {
    const int h = beretta_fx_hand(set); if (h < 0) return nullptr; const int o = 1 - h;
    const bool mine = flash ? g_bfx[h].flash : g_bfx[h].sound, other = flash ? g_bfx[o].flash : g_bfx[o].sound;
    if (mine || !other || now_s() - g_bfx[o].at >= kBerettaFxSeconds) return nullptr;   /* MPVR_DUAL_SND_NOW_DEV1502: also before the other set fired (its sound now, not 3 frames late) */
    for (int i = 0; i < 2; i++) if (g_gun[i].valid && g_gun[i].ws && g_gun[i].ws != set && beretta_fx_hand(g_gun[i].ws) == o && (g_bfx[o].fired || *(const int*)((const uint8_t*)g_gun[i].ws + 0x2dc) > 0)) {
        static double tl; if (now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_DUAL_FX_DEV1054: %s of the %s set given to the %s gun that fired", flash ? "flash" : "sound", h ? "right" : "left", o ? "right" : "left"); }
        return g_gun[i].ws; }
    return nullptr;
}
static void* beretta_fx_also1541(const void* set, bool flash) {   /* MPVR_DUAL_FX_BOTH_DEV1541: the other gun fired and still owes this effect */
    const int h = beretta_fx_hand(set); if (h < 0) return nullptr; const int o = 1 - h; bool& ow = flash ? g_bfx[o].flash : g_bfx[o].sound;
    if (!ow || !g_bfx[o].fired || now_s() - g_bfx[o].at >= kBerettaFxSeconds) return nullptr;
    for (int i = 0; i < 2; i++) if (g_gun[i].valid && g_gun[i].ws && g_gun[i].ws != set && beretta_fx_hand(g_gun[i].ws) == o) { ow = false;
        static double tl; if (now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_DUAL_FX_BOTH_DEV1541: the %s set played its %s and the %s gun's owed one too", h ? "right" : "left", flash ? "flash" : "sound", o ? "right" : "left"); }
        return g_gun[i].ws; }
    return nullptr; }
static void beretta_fx_note(const void* set, bool shot) {   // AnimateShooting: an empty set owes nothing for its current shot
    const int h = beretta_fx_hand(set);
    if (h < 0) return;
    if (shot) g_bfx[h].fired = true;
    else if (*(const int*)((const uint8_t*)set + 0x2dc) <= 0) g_bfx[h].sound = g_bfx[h].flash = false;
    if (g_objLog) LOG("MPVR_BERETTA_FX_DEV10: %s set shot message %s", h ? "right" : "left", shot ? "passed" : "dropped");
}
static int beretta_fx_rule(const void* set, const char* name, const char* shotName, bool flash) {   // -1 not this rule, 0 play, 1 drop
    if (!name || strcasecmp(name, shotName)) return -1;
    const int h = beretta_fx_hand(set);
    if (h < 0) return -1;
    bool& owed = flash ? g_bfx[h].flash : g_bfx[h].sound;
    // Before its AnimateShooting the set still holds the round it will fire; an empty clip there is no shot.
    const bool play = owed && now_s() - g_bfx[h].at < kBerettaFxSeconds && (g_bfx[h].fired || *(const int*)((const uint8_t*)set + 0x2dc) > 0);
    if (play) owed = false;
    if (g_objLog) LOG("MPVR_BERETTA_FX_DEV10: %s %s %s", h ? "right" : "left", flash ? "flash" : "sound", play ? "played" : "silent (no own shot)");
    return play ? 0 : 1;
}
bool holster_shot_sound(const char* name, int hand);   // DEV655: only the guns in the player's hands
static bool shot_ear(const void* set, const void* msg) { GunT* g = gun_for(set); return g && msg_sound_name && holster_shot_sound(msg_sound_name(msg), g->left ? 0 : 1); }
static int beretta_fx_sound(const void* set, const void* msg) { return msg_sound_name ? beretta_fx_rule(set, msg_sound_name(msg), "shoot_beretta", false) : -1; }
static int beretta_fx_flash(const void* set, const void* msg) { return msg_particle_name ? beretta_fx_rule(set, msg_particle_name(msg), "muzzle_beretta", true) : -1; }

// ==== MPVR_UZI_FLASH_DEV9: each Uzi has its own muzzle flash at its own muzzle =====================================================
// Cause (default_skeleton.txt CHARANIM_SHOOTINGRAMDUAL + particles.txt, verified in x_data.ras): the Dual Ingram flash is ONE effect,
// muzzle_ingramdual ("two muzzle flashes in a single effect for CPU speed reasons", weapons\ingram_dual_cloned.rps), sent only to
// RightHandWeapon. Its second flash is a fixed clone beside the right gun, where the left gun is in the original third-person pose:
// in VR it floats left of the right Uzi, and the left Uzi never gets a flash (when only the left trigger fires, the right set is quiet
// and the whole effect is dropped). Fix (player's Dual Ingrams in VR only): that message becomes the game's own single-gun effect
// muzzle_ingram (the Ingram's flash), delivered to each set that is firing now - the same rule as the Uzi shot sound. Each set places
// it at its own muzzle (getLocationToSetAnotherObjectTo, already carried to that controller's gun). No shot, round or sound changes.
static void (*ps_msg_copy)(void*, const void*);    // X_ParticleSystemMessage_PlayAnimation copy constructor
static void (*ps_msg_set_name)(void*, const char*);
static void (*ps_msg_destroy)(void*);
// MPVR_UZI_FLASH_DEV14: own confirmed shot, independent of render registration,
// trigger history and the shared right-hand frame-0 event. Native message is
// 0x90 bytes; constructor(name,bone), C1 +0x92163c, verified against the engine.
static void (*uzi_flash_construct)(void*, const char*, const char*);
static void (*uzi_flash_destroy)(void*);
static uint8_t* ingram_flash_sets() {
    if (!uzi_flash_construct || !uzi_flash_destroy || !orig_ws_particle_play || !orig_ws_shoot_msg ||
        !g_ingram0951 || !g_stereoOn || !g_stereoWorldPrev || g_firstPerson < .5f || g_hideBody < .5f ||
        !g_isInGame || !*g_isInGame || !dual_wield_now() || !arsenal_for_character ||
        !arsenal_weapon_id_by_name || !arsenal_active_id) return nullptr;
    const void* player = player_now();
    if (!player) return nullptr;
    void* arsenal = arsenal_for_character(player);
    if (!arsenal) return nullptr;
    const int id = arsenal_weapon_id_by_name(arsenal, "ingramdual");
    if (id < 0 || id > 128 || arsenal_active_id(arsenal) != id) return nullptr;
    return (uint8_t*)arsenal_weapon_sets(arsenal);
}
static uint8_t* ingram_audio_sets();   // MPVR_UZI_AUDIO_DEV13 (below)
static void ingram_flash_shot(void* set) {
    uint8_t* sets = ingram_flash_sets();
    // MPVR_UZI_FLASH_0900: the Uzi as the second weapon: its set gets its flash by the same rule as its shot sound (DEV13).
    if (!sets && uzi_flash_construct && uzi_flash_destroy && orig_ws_particle_play && !ingram_sets(nullptr) && set == g_sec.set1) sets = ingram_audio_sets();
    if (!sets || (set != sets && set != sets + 0x394)) return;
    alignas(16) uint8_t one[0x90];
    uzi_flash_construct(one, "muzzle_ingram", "");
    muz_play1497(set, one);   /* MPVR_NATIVE_MUZ_AT_DEV1500 */ // existing native per-set muzzle transform   /* MPVR_MUZ_FIX_DEV1497: at the calibrated muzzle */
    uzi_flash_destroy(one);
}
static void install_uzi_flash_dev14() {
    const char* ctorName = "_ZN37X_ParticleSystemMessage_PlayAnimationC1EPKcS1_";
    const char* dtorName = "_ZN37X_ParticleSystemMessage_PlayAnimationD1Ev";
    void* ctor = dlsym(g_lib, ctorName);
    void* dtor = dlsym(g_lib, dtorName);
    const uint32_t ctorCode[] = {0xd10083ff, 0xa90053f3, 0xa9017bf5, 0xaa0003f3, 0xaa0103f5, 0xaa0203f4};
    const uint32_t dtorCode[] = {0xb0002401, 0xd10043ff, 0xf9457821, 0xa9007bf3};
    if (!msg_particle_name || !ctor || !dtor || memcmp(ctor, ctorCode, sizeof ctorCode) ||
        memcmp(dtor, dtorCode, sizeof dtorCode) || hook_symbol_size(g_libName, ctorName) != 0x68 ||
        hook_symbol_size(g_libName, dtorName) != 0x30) {
        LOG("MPVR_UZI_FLASH_DEV14: message ABI mismatch; previous flash path retained");
        return;
    }
    uzi_flash_construct = (void (*)(void*, const char*, const char*))ctor;
    uzi_flash_destroy = (void (*)(void*))dtor;
    LOG("MPVR_UZI_FLASH_DEV14: one native muzzle flash per confirmed Dual Ingram shot");
}
static bool ingram_set_firing(uint8_t* s) {
    GunT* g = gun_for(s);
    if (!g || gun_quiet(s)) return false;
    const double since = now_s() - g_gunShotAt[(int)(g - g_gun)];
    if (fire_value(g->left ? 4 : 5) < 0.2f && since >= 0.3) return false;
    return *(const int*)(s + 0x2dc) > 0 || since < 0.3;
}
static bool ingram_dual_flash(void* self, const void* msg) {
    if (msg_particle_name) {
        uint8_t* sets = ingram_flash_sets();
        if (sets && (self == sets || self == sets + 0x394)) {
            const char* name = msg_particle_name(msg);
            if (name && !strcasecmp(name, "muzzle_ingramdual")) return true; // replaced by actual own shots
        }
    }
    if (!msg_particle_name || !ps_msg_copy || !ps_msg_set_name || !ps_msg_destroy) return false;
    uint8_t* sets = ingram_sets(nullptr);
    if (!sets || (self != sets && self != sets + 0x394)) return false;
    const char* name = msg_particle_name(msg);
    if (!name || strcasecmp(name, "muzzle_ingramdual")) return false;
    alignas(16) uint8_t one[0x200];   // the message object is 0x90 bytes (fields up to +0x8f)
    ps_msg_copy(one, msg);
    ps_msg_set_name(one, "muzzle_ingram");
    int shown = 0;
    for (int k = 0; k < 2; k++) {
        uint8_t* s = sets + k * 0x394;
        if (ingram_set_firing(s)) { muz_play1497(s, one); shown++; }   /* MPVR_NATIVE_MUZ_AT_DEV1500: each Uzi flash on its calibrated muzzle */
    }
    ps_msg_destroy(one);
    if (g_objLog) { static unsigned n; if (n++ % 40 == 0) LOG("MPVR_UZI_FLASH_DEV9: dual flash -> %d single muzzle_ingram flash(es)", shown); }
    return true;
}
// MPVR_UZI_AUDIO_DEV12: shoot_ingram is a FOUR-shot burst (the single
// Ingram character cycle emits rounds at frames 2/5/8/11). Neither ORIGINAL
// nor NEW is a one-shot sample. Use one burst per hand's four actual rounds,
// with an independent phase reset on release. No new clock/cadence/ammo path.
static void (*uzi_sound_construct)(void*, const char*, const char*, const char*); // native Play3DSound constructor
static void (*uzi_sound_copy)(void*, const void*);
static void (*uzi_sound_name)(void*, const char*);
static void (*uzi_sound_destroy)(void*);
// DEV15: a constructed Play3DSound has no SharedDBSound until native post-parse.
// shouldPlay3DSound looks that pointer up without checking the end iterator.
static void* (*uzi_sound_shared)(const void*); // native singleton getter; argument unused
static void (*uzi_sound_postparse)(void*, void*);
alignas(16) static uint8_t uzi_sound_message[0xb0]; // last native field +0xad
static bool uzi_sound_cached;
static uint8_t* uzi_sound_sets;
static unsigned uzi_sound_phase[2];
// DEV13: Beretta first -> Ingram second uses the mixed-weapon frame path.
// No character Ingram animation runs there, so no native cycle sound exists.
static uint8_t* ingram_audio_sets() {
    if(uint8_t* sets=ingram_sets(nullptr))return sets;
    if(!g_sec.on || !g_stereoOn || !g_stereoWorldPrev || g_firstPerson<.5f || g_hideBody<.5f ||
       !g_isInGame || !*g_isInGame || !arsenal_for_character || !arsenal_weapon_id_by_name)return nullptr;
    const void* player=player_now();
    if(!player || arsenal_for_character(player)!=g_sec.arsenal)return nullptr;
    const int ingram=arsenal_weapon_id_by_name(g_sec.arsenal,"ingram");
    if(ingram<0 || g_sec.id!=ingram)return nullptr;
    uint8_t* sets=(uint8_t*)arsenal_weapon_sets(g_sec.arsenal);
    return sets && g_sec.set1==sets+0x394 ? sets : nullptr;
}
static void ingram_sound_reset() {uzi_sound_sets=nullptr;uzi_sound_phase[0]=uzi_sound_phase[1]=0;}
static void ingram_sound_frame(void* set) {
    uint8_t* sets=ingram_audio_sets();
    if(sets!=uzi_sound_sets){uzi_sound_sets=sets;uzi_sound_phase[0]=uzi_sound_phase[1]=0;}
    if(!sets || (set!=sets && set!=sets+0x394))return;
    for(int h=0;h<2;++h){
        GunT* gun=gun_for(sets+h*0x394);
        if(!gun || fire_value(gun->left?4:5)<.2f)uzi_sound_phase[h]=0;
    }
}
static bool ingram_tap_sound(void* set, const void* msg) {   // DEV837: the game's Ingram burst sound of a tap: one round instead, at once
    const char* name = msg_sound_name ? msg_sound_name(msg) : nullptr; if (!name || strncasecmp(name, "shoot_ingram", 12)) return false;
    { const void* pl = player_now(); void* ar = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; const uint8_t* ps = ar ? arsenal_weapon_sets(ar) : nullptr; if (gun_for(set) || (ps && (set == ps || set == ps + 0x394))) return true; return false; }   // DEV839: one or two Ingrams of Max's: the game's shot sound never
    GunT* g = gun_for(set); if (!g) return false; const int h = g->left ? 0 : 1; if (!(g_ingDownT[h] < 0.0 || now_s() - g_ingDownT[h] < 0.3)) return false;   // held: the burst
    if (now_s() - g_ingTapSndT[h] > 0.2) { void armory_uzi_tap_snd(int); armory_uzi_tap_snd(h); g_ingTapSndT[h] = now_s(); static double tl; if (now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_UZI_TAP_SND_DEV837: hand %d: the game's %s replaced by one round", h, name); } }
    return true; }
static bool ingram_sound_cycle(void* set,const void* msg) {
    if(!msg_sound_name || !uzi_sound_copy || !uzi_sound_name || !uzi_sound_destroy)return false;
    uint8_t* sets=ingram_sets(nullptr);
    if(!sets || (set!=sets && set!=sets+0x394))return false;
    const char* name=msg_sound_name(msg);
    if(!name || strcasecmp(name,"shoot_ingramdual"))return false;
    if(!uzi_sound_cached){
        uzi_sound_copy(uzi_sound_message,msg); // native copy owns its inherited fields
        uzi_sound_name(uzi_sound_message,"shoot_ingram"); // single-hand four-round burst
        uzi_sound_cached=true;
    }
    // Suppress only this native shared cycle sound once a valid copy exists.
    // The frame-0 sound precedes the frame-0 round in default_skeleton.txt.
    return uzi_sound_cached;
}
static void ingram_sound_shot(void* set,const void* msg) {
    uint8_t* sets=ingram_audio_sets();
    if(!sets || (set!=sets && set!=sets+0x394))return;
    if(!ingram_sets(nullptr) && set!=g_sec.set1)return; // never a mixed-pair Beretta
    if(set==g_sec.set1){ GunT* gg=gun_for(set); void armory_uzi_shot_snd(int); armory_uzi_shot_snd(gg?(gg->left?0:1):1); } return;   // DEV839: the mixed pair's Uzi here (the others in the shot message)
    if(!uzi_sound_cached){
        if(!uzi_sound_construct || !uzi_sound_shared || !uzi_sound_postparse)return;
        void* shared=uzi_sound_shared(nullptr);
        if(!shared)return;
        // Mixed pairs have no parsed Ingram cycle to copy. Complete the same
        // native DB binding and 3D factory registration as a parsed game message.
        uzi_sound_construct(uzi_sound_message,"weapons","shoot_ingram","");
        uzi_sound_postparse(shared,uzi_sound_message);
        uzi_sound_cached=true;
    }
    int animation;memcpy(&animation,(const uint8_t*)msg+0x48,4);
    if(animation!=1 && animation!=3)return;
    if(sets!=uzi_sound_sets){uzi_sound_sets=sets;uzi_sound_phase[0]=uzi_sound_phase[1]=0;}
    const int hand=set==sets?0:1;
    if(GunT* gg=gun_for(set)){const int h=gg->left?0:1;if(g_ingDownT[h]<0.0||now_s()-g_ingDownT[h]<0.3){if(now_s()-g_ingTapSndT[h]>0.2){void armory_uzi_tap_snd(int);armory_uzi_tap_snd(h);g_ingTapSndT[h]=now_s();}uzi_sound_phase[hand]=0;return;}}   /* DEV837: not twice */   // DEV836: a tap: one round, not the burst
    if(uzi_sound_phase[hand]==0&&!shot_ear(set,uzi_sound_message))orig_r3d_play((uint8_t*)set+0x1ec,uzi_sound_message);
    uzi_sound_phase[hand]=(uzi_sound_phase[hand]+1)%4;
}
// MPVR_HANDLING_SOUND_0900: holster draw / put-back (the game's pickup sounds) and the dry-fire click (Shoot_NoBulletsLeft), played as
// native 3D sounds by the active weapon set; each message is built and bound once, like the mixed-pair Uzi burst above. One call, one sound.
alignas(16) static uint8_t handling_message[5][0xb0];
static bool handling_cached[5];
void gun_sound_rebind1203(const char* why) {   /* MPVR_SOUND_REBIND_1203: a load frees the level's sound database: drop every message bound to it */
    int n = uzi_sound_cached ? 1 : 0; for (int k = 0; k < 5; k++) { n += handling_cached[k] ? 1 : 0; handling_cached[k] = false; } uzi_sound_cached = false;
    static int said; if (n && said++ < 40) LOG("MPVR_SOUND_REBIND_1203: %s: %d bound game sounds dropped, each is bound again at its next use", why, n); }
extern char g_ammoSoundEffect[48]; static char s_ammoSoundUsed[48];   // MPVR_AMMO_SOUND_0910 (weapon_sounds.cpp: learnt from the game's own ammo pick-up)
void gun_handling_sound(int kind) {
    if (kind == 3) { void armory_ammo_body_snd(); armory_ammo_body_snd(); return; }   // DEV815: ammo onto the body: the user's sound instead of the game's
    if (kind == 3 && strcmp(s_ammoSoundUsed, g_ammoSoundEffect)) { handling_cached[3] = false; strcpy(s_ammoSoundUsed, g_ammoSoundEffect); }
    if (kind < 0 || kind > 4 || !uzi_sound_construct || !uzi_sound_shared || !uzi_sound_postparse || !orig_r3d_play || !arsenal_for_character) return;
    const void* player = player_now();
    const void* arsenal = player ? arsenal_for_character(player) : nullptr;
    uint8_t* sets = arsenal ? (uint8_t*)arsenal_weapon_sets(arsenal) : nullptr;
    if (!sets) return;
    { const int id = arsenal_active_id ? arsenal_active_id(arsenal) : -1; if (!((id >= 3 && id <= 11) || id == 14 || id == 15)) { static double tl; if (now_s() - tl > 2.0) { tl = now_s(); LOG("MPVR_HANDLING_SOUND_DEV813: sound %d skipped: no gun active (id %d), its emitter is not a gun's", kind, id); } return; } }   // DEV813: crashed with a grenade / Molotov / nothing active
    if (!handling_cached[kind]) {
        void* shared = uzi_sound_shared(nullptr);
        if (!shared) return;
        static const char* const kCategory[5] = {"level_items", "level_items", "weapons", "level_items", "breakable"};
        const char* const kEffect[5] = {"pickup_handgun", "pickup_rifle", "Shoot_NoBulletsLeft", g_ammoSoundEffect, "glass_shatter"};
        uzi_sound_construct(handling_message[kind], kCategory[kind], kEffect[kind], "");
        uzi_sound_postparse(shared, handling_message[kind]);
        handling_cached[kind] = true;
        LOG("MPVR_HANDLING_SOUND_0900: %s/%s ready", kCategory[kind], kEffect[kind]);
    }
    orig_r3d_play(sets + 0x1ec, handling_message[kind]);
}
// UZI RELOAD SOUND = ENHANCED: the player's own Ingram sets play the ENHANCED clip instead of reload_ingram (dual Ingrams: one clip per reload).
static bool uzi_reload_enhanced(const void* set, const void* msg) {
    if (g_uziReloadSound < 0.5f || !msg_sound_name || !arsenal_for_character) return false;
    const char* name = msg_sound_name(msg);
    if (!name || strcasecmp(name, "reload_ingram")) return false;
    const void* player = player_now();
    const void* arsenal = player ? arsenal_for_character(player) : nullptr;
    const uint8_t* sets = arsenal ? arsenal_weapon_sets(arsenal) : nullptr;
    if (!sets || (set != sets && set != sets + 0x394)) return false;   // enemies keep the game's sound
    static double last = -10.0;
    const double t = now_s();
    if (t - last > 0.5) { last = t; holster_uzi_reload_sound(); }
    return true;
}
// MPVR_MELEE_HOLD_0900: the player's baseball bat / lead pipe is the active weapon in this gun slot.
static bool melee_drawn(const GunT* g) {
    if (!arsenal_for_character || !arsenal_active_id || !arsenal_weapon_id_by_name) return false;
    const void* player = player_now();
    const void* arsenal = player ? arsenal_for_character(player) : nullptr;
    const uint8_t* sets = arsenal ? arsenal_weapon_sets(arsenal) : nullptr;
    if (!sets || (g->ws != sets && g->ws != sets + 0x394)) return false;
    const int id = second_weapon_is_set(g->ws) ? g_sec.id : arsenal_active_id(arsenal);
    return id >= 0 && (id == arsenal_weapon_id_by_name(arsenal, "baseballbat") || id == arsenal_weapon_id_by_name(arsenal, "leadpipe"));
}
// Tips the drawn object up about the controller's right axis (forward towards up) around the grip point g->to.
static void melee_tilt(const GunT* g, float rot[9], float pos[3]) {
    const void* player=player_now();
    const void* arsenal=player && arsenal_for_character ? arsenal_for_character(player) : nullptr;
    const int id=arsenal ? (second_weapon_is_set(g->ws)?g_sec.id:arsenal_active_id(arsenal)) : -1;
    if (sw_pipe(arsenal,id)) {
        // Native +Y already stands up. Centre its grip in the existing rendered palm;
        // move only the pipe mesh, leaving controller, hands and all shot axes intact.
        for(int k=0;k<3;k++) pos[k]+=(g->left?-.010f:.008f)*g->ctrl[k]+.015f*g->ctrl[3+k]+.012f*g->ctrl[6+k];
        return;
    }
    static const float kTilt = 60.f * 0.0174533f;
    const float* u = g->ctrl + 3;
    const float* f = g->ctrl + 6;
    const float c = cosf(kTilt) - 1.f, s = sinf(kTilt);
    auto turn = [&](float* v) {
        const float vf = v[0] * f[0] + v[1] * f[1] + v[2] * f[2], vu = v[0] * u[0] + v[1] * u[1] + v[2] * u[2];
        for (int k = 0; k < 3; k++) v[k] += c * (f[k] * vf + u[k] * vu) + s * (u[k] * vf - f[k] * vu);
    };
    static bool logged;
    if (!logged) {   // once: where the object's own axes lay in the controller frame before the tilt (for tuning)
        logged = true;
        float m[9];
        for (int i = 0; i < 3; i++) for (int a = 0; a < 3; a++) m[i * 3 + a] = rot[i * 3] * g->ctrl[a * 3] + rot[i * 3 + 1] * g->ctrl[a * 3 + 1] + rot[i * 3 + 2] * g->ctrl[a * 3 + 2];
        LOG("MPVR_MELEE_HOLD_0900: melee axes in controller frame (right/up/fwd): x %.2f %.2f %.2f, y %.2f %.2f %.2f, z %.2f %.2f %.2f; tilt 60",
            m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8]);
    }
    for (int i = 0; i < 3; i++) turn(rot + i * 3);
    float d[3] = {pos[0] - g->to[0], pos[1] - g->to[1], pos[2] - g->to[2]};
    turn(d);
    for (int k = 0; k < 3; k++) pos[k] = g->to[k] + d[k];
}
// MPVR_MELEE_SWING_0900: a fast swing of the held weapon sends the game's own melee projectile to its set, aimed along the swing.
static void (*mel_msg_ctor)(void*, const char*, int);   // X_ProjectileMessage_CreateProjectile(name, amount)
static void (*mel_msg_dtor)(void*);
static bool weapon_push_gesture(int hand){
    return hand>=0&&hand<2&&grip_held(hand)&&trigger_value(hand?5:4)>=.6f;
}
void blade1209_swing(int hand, const char* name, const float* grip, const float* along, const float* edge); bool blade1209_test();   /* MPVR_BLADE_1209 (ragdoll_game1599.h) */
extern float g_melee1202; void rag1202_swing(int hand, int kind, int style, float speed);   /* MPVR_MELEE_1202 (ragdoll_game1599.h) */
static void melee_swing(GunT& g, int hand, const HostHand& hh, const CamSave& base, const float Pc[3], bool bare) {
    if (bare && g_classic936) return;   /* no fist fighting in CLASSIC */
    static const float kSwingSpeed = 2.5f;   // m/s of the controller in the room
    static float samples[2][2][3];
    static double stamps[2][2], cooldown[2][2];
    static bool history[2][2], resolved, armed[2]={true,true};
    auto& last=samples[bare?1:0]; auto& lastT=stamps[bare?1:0];
    auto& cool=cooldown[bare?1:0]; auto& have=history[bare?1:0];
    if (!resolved) {
        resolved = true;
        mel_msg_ctor = (void (*)(void*, const char*, int))dlsym(g_lib, "_ZN36X_ProjectileMessage_CreateProjectileC1EPKci");
        mel_msg_dtor = (void (*)(void*))dlsym(g_lib, "_ZN36X_ProjectileMessage_CreateProjectileD1Ev");
        LOG("MPVR_MELEE_SWING_0900: physical melee %s", mel_msg_ctor && mel_msg_dtor ? "ENABLED" : "off (message ABI missing)");
    }
    if (bare && !g.ws) {have[hand]=false;armed[hand]=true;return;}
    const double t = now_s();
    const float dt = (float)(t - lastT[hand]);
    const bool ok = have[hand] && dt > 0.004f && dt < 0.1f;
    const float v[3] = {hh.pos[0] - last[hand][0], hh.pos[1] - last[hand][1], hh.pos[2] - last[hand][2]};
    memcpy(last[hand], hh.pos, 12); lastT[hand] = t; have[hand] = true;
    if (!ok || t < cool[hand] || !mel_msg_ctor || !mel_msg_dtor || !orig_ws_create || !g.ws || (!bare && holster_stowed()) || !g_isInGame || !*g_isInGame) return;
    const float speed = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) / dt;
    if (bare) {
        if (speed < (g_melee1202 > .5f ? 1.5f : 1.f)) armed[hand]=true;   /* MPVR_PUNCH_NOT_GRAB_1352: a quick series of punches */
        if (!armed[hand] || !std::isfinite(speed) || speed > 12.f) return;
    }
    if (!std::isfinite(speed) || speed > 20.f) return;   // MPVR_JUMP_GUARD_0910: no hand moves like this: a tracking glitch
    if (speed < kSwingSpeed) return;
    if (bare) armed[hand]=false;
    // the swing direction in the game world (the room's velocity carried like hand_world carries the controller)
    const float c = cosf(-g_refYaw), sn = sinf(-g_refYaw);
    const float rel[3] = {v[0] * c + v[2] * sn, v[1], -(-v[0] * sn + v[2] * c)};
    float d[3];
    for (int k = 0; k < 3; k++) d[k] = rel[0] * base.rot[k] + rel[1] * base.rot[3 + k] + rel[2] * base.rot[6 + k];
    const float dl = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (dl < 1e-5f) return;
    for (int k = 0; k < 3; k++) d[k] /= dl;
    if(weapon_push_gesture(hand))thrown_shot_hit(Pc, d, 0.9f, 6.f); // DEV194: only grip + trigger may bat weapons; other melee targets retain their existing behavior
    cool[hand] = t + (bare && g_melee1202 > .5f ? 0.26 : 0.45);
    uint8_t* self = (uint8_t*)g.ws;
    const char* name = "bullet_leadpipe";
    if (!bare && arsenal_for_character && arsenal_weapon_id_by_name) {
        const void* player = player_now();
        const void* arsenal = player ? arsenal_for_character(player) : nullptr;
        const int bat = arsenal ? arsenal_weapon_id_by_name(arsenal, "baseballbat") : -1;
        if (bat >= 0 && *(const int*)(self + 0x2d0) == bat) name = "bullet_baseballbat";
    }
    {   /* MPVR_MELEE_1202: what hits and how, for the ragdoll's reaction: the swing seen from the eyes (rel: x right, y up, z forward) */
        int kind = 0; if (!bare) { kind = 1; const int wid = *(const int*)(self + 0x2d0); const void* pl = player_now(); const void* ar = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr;
            if (!strcmp(name, "bullet_baseballbat")) kind = 4; else if (ar && arsenal_weapon_id_by_name && wid >= 0 && wid == arsenal_weapon_id_by_name(ar, "leadpipe")) kind = 3; else if (vr_twohand_long_gun(wid)) kind = 2; }
        const float ux = rel[0] / dl, uy = rel[1] / dl, uz = rel[2] / dl; const int style = uy > .55f ? 2 : uy < -.60f ? 3 : fabsf(ux) > .60f && fabsf(ux) > fabsf(uz) ? 1 : 0; rag1202_swing(hand, kind, style, speed); }
    // emitting frame: its -y is the swing (the projectiles' own Direction is (0,-1,0)); x the controller's right made square to it
    float r[9];
    const float* cr = g.ctrl;
    float rd = cr[0] * d[0] + cr[1] * d[1] + cr[2] * d[2];
    for (int k = 0; k < 3; k++) r[k] = cr[k] - rd * d[k];
    float rl = sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
    if (rl < 0.2f) { const float* cu = g.ctrl + 3; rd = cu[0] * d[0] + cu[1] * d[1] + cu[2] * d[2]; for (int k = 0; k < 3; k++) r[k] = cu[k] - rd * d[k]; rl = sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]); }
    if (rl < 1e-5f) return;
    for (int k = 0; k < 3; k++) { r[k] /= rl; r[3 + k] = -d[k]; }
    r[6] = r[1] * r[5] - r[2] * r[4]; r[7] = r[2] * r[3] - r[0] * r[5]; r[8] = r[0] * r[4] - r[1] * r[3];   // x cross y, like the controller rows
    float* valid = (float*)(self + 0x358);
    float* start = (float*)(self + 0x364);
    float* rot = (float*)(self + 0x370);
    float saveV[3], saveS[3], saveR[9];
    memcpy(saveV, valid, 12); memcpy(saveS, start, 12); memcpy(saveR, rot, 36);
    for (int k = 0; k < 3; k++) start[k] = Pc[k] + 0.10f * d[k];
    memcpy(valid, g.eye, 12);   // the collision line runs from the shoulder, as for the shots
    memcpy(rot, r, 36);
    alignas(16) uint8_t msg[0x100];
    memset(msg, 0, sizeof msg);
    mel_msg_ctor(msg, name, 1);
    orig_ws_create(self, msg);
    mel_msg_dtor(msg);
    memcpy(rot, saveR, 36); memcpy(start, saveS, 12); memcpy(valid, saveV, 12);
    LOG("MPVR_MELEE_SWING_0900: hand %d swing %.1f m/s -> %s", hand, speed, name);
}
// MPVR_SHOOT_THROWABLE_0900: live enemy grenades / Molotovs; a player bullet passing by sets one off with its own EXPLODE animation.
static struct { void* p; bool fired; bool mol; double t0; } g_thr[8]; static struct { void* p; double at; } g_nadeLive[4];   // DEV660
static const void* g_thrPlayer;
static uintptr_t (*orig_proj_remove)(void*);
static void (*orig_proj_anim)(void*, int);
using ProjLocation=void(*)(void*,const void**,float*);
using ProjTransform=int(*)(const void*,const void*,float*);
static ProjLocation proj_location;
static ProjTransform proj_transform;
static void (*orig_proj_update)(void*,const void*);
static void kclog_shot(unsigned, const void*, const float*); static void kclog_step(unsigned, const void*, const float*); static void kclog_hit(unsigned, void*, float, float); static void kclog_death(void*); static void kclog_tick();   /* MPVR_KCLOG_DEV1055 (killcam_log.h) */
struct BulletFlight {void* p; const void* room; float last[3]; unsigned serial;};
static BulletFlight g_bullet[64];
static unsigned g_bulletNext, g_bulletSerial;
static bool projectile_position(void* p,const void*& room,float pos[3]) {
    if (!proj_location) return false;
    float m[12]; room=nullptr;
    proj_location(p,&room,m);
    memcpy(pos,m+9,12);
    return room && std::isfinite(pos[0]) && std::isfinite(pos[1]) && std::isfinite(pos[2]);
}
static bool projectile_point_in(const void* from,const void* to,const float in[3],float out[3]) {
    if (from==to) {memcpy(out,in,12);return true;}
    float m[12];
    if (!proj_transform || !proj_transform(to,from,m)) return false;
    for(int k=0;k<3;k++) out[k]=in[0]*m[k]+in[1]*m[3+k]+in[2]*m[6+k]+m[9+k];
    return true;
}
static void projectile_level() {
    const void* player=player_now();
    if (player==g_thrPlayer) return;
    g_thrPlayer=player;
    memset(g_thr,0,sizeof g_thr);memset(g_bullet,0,sizeof g_bullet);
}
static void throwable_created(void* p,const float*,const float*) {
    if (!proj_location) return;
    projectile_level();
    for (auto& t:g_thr) if (t.p==p || !t.p) {t={p,false,g_throwMol,now_s()};return;}
    // Full registry: leave additional projectiles entirely to the engine.
}
static void player_bullet_created(void* p) {
    if (!proj_location) return;
    projectile_level();
    auto& b=g_bullet[g_bulletNext++ & 63];
    b={};
    if (projectile_position(p,b.room,b.last)) {b.p=p;b.serial=++g_bulletSerial;kclog_shot(b.serial,b.room,b.last);}   /* MPVR_KCLOG_DEV1055 */
}
// Test the segment actually travelled by the native projectile, never a shot-time ray.
static void thrown_bullet_hit(const float A[3], const float B[3]);   // DEV896 (below)
const void* vr_max_room();   // game.cpp
static void bullet_step(void* p) {
    if (!proj_location || player_now()!=g_thrPlayer) return;
    BulletFlight* b=nullptr;
    for(auto& slot:g_bullet) if(slot.p==p) {b=&slot;break;}
    if (!b) return;
    const void* room;float end[3],start[3];
    if (!projectile_position(p,room,end) || !projectile_point_in(b->room,room,b->last,start)) {b->p=nullptr;return;}
    memcpy(b->last,end,12);b->room=room;kclog_step(b->serial,room,end);   /* MPVR_KCLOG_DEV1055 */
    const float d[3]={end[0]-start[0],end[1]-start[1],end[2]-start[2]};
    const float dd=d[0]*d[0]+d[1]*d[1]+d[2]*d[2];
    if (dd<1e-10f || !std::isfinite(dd)) return;
    { const void* mr896 = vr_max_room(); float a896[3], b896[3]; if (mr896 && projectile_point_in(room, mr896, start, a896) && projectile_point_in(room, mr896, end, b896)) thrown_bullet_hit(a896, b896); }   /* DEV896: the bullet where it really is */
    int hit=-1;float nearest=2.f;
    for(int i=0;i<8;i++) {
        auto& t=g_thr[i];if(!t.p || t.fired) continue;
        const void* tr;float pos[3],q[3];
        if(!projectile_position(t.p,tr,pos) || !projectile_point_in(tr,room,pos,q)) continue;
        const float v[3]={q[0]-start[0],q[1]-start[1],q[2]-start[2]};
        const float u=(v[0]*d[0]+v[1]*d[1]+v[2]*d[2])/dd;
        if(u<0.f || u>1.f || u>=nearest) continue;
        const float x=v[0]-u*d[0],y=v[1]-u*d[1],z=v[2]-u*d[2];
        if(x*x+y*y+z*z>0.10f*0.10f) continue;
        hit=i;nearest=u;
    }
    if(hit>=0 && orig_proj_anim) {
        void* target=g_thr[hit].p;
        g_thr[hit].fired=true; // before callbacks: a native timer cannot detonate it twice
        b->p=nullptr; // one bullet triggers at most one throwable
        orig_proj_anim(target,2); // existing grenade explosion / Molotov fire and damage
        LOG("MPVR_THROW_0911: native bullet flight hit enemy throwable");
    }
}
const void* vr_max_room();   // game.cpp
static void enemy_bullet_update(void* self);   // DEV244 (below)
static void hk_proj_update(void* self,const void* time) {
    // Removal clears the registry before returning. Never inspect a removed object.
    unsigned serial=0;
    for(auto& b:g_bullet) if(b.p==self) {serial=b.serial;break;}
    orig_proj_update(self,time);
    enemy_bullet_update(self);   // DEV244
    if(serial) for(auto& b:g_bullet) if(b.p==self && b.serial==serial) {bullet_step(self);break;}
}

static struct { void* p; float from[3]; int covered; const void* room; float last[3]; bool trk; } g_shot[64];   // MPVR_VR_COVER_0900: enemy bullets: start, -1 undecided / 0 open / 1 covered
static int g_shotNext;
static bool g_shotAdded[64];   // DEV598: fired by an added enemy
int gun_ce_id_of(const void* ch);
static void enemy_shot_created(void* p, const float* start) {
    { const void* who = g_enemySet ? gun_ce_char_of_set(g_enemySet) : nullptr; g_shotAdded[g_shotNext & 63] = who && gun_ce_id_of(who) > 0; }
    auto& s = g_shot[g_shotNext++ & 63];
    s.p = p; memcpy(s.from, start, 12); s.covered = -1;
    s.trk = projectile_position(p, s.room, s.last);   // DEV244
}
static void enemy_bullet_update(void* self) {   // DEV244: an enemy bullet in flight: the glasses on its way break too
    for (auto& s : g_shot) {
        if (s.p != self || !s.trk) continue;
        const void* room; float end[3], start[3];
        if (!projectile_position(self, room, end) || !projectile_point_in(s.room, room, s.last, start)) { s.trk = false; return; }
        memcpy(s.last, end, 12); s.room = room;
        const void* mr = vr_max_room(); float a[3], b[3];
        if (mr && projectile_point_in(room, mr, start, a) && projectile_point_in(room, mr, end, b)) prop_segment(a, b);
        return;
    }
}

bool vr_body_covered(const float from[3]);   // game.cpp
static uintptr_t (*orig_proj_hit_char)(void*, const void*, void*, void*, const void*, void*, bool);
void rag1612_shot(const void*, const void*, const void*, const void*, const void*, bool); void rag1612_done(); int rag1613_aim(const void*, const void*, const void*, const void*, const void*, float*, float*, float*);
struct Shot1612 { Shot1612(const void* p, const void* m, const void* v, const void* ch, const void* m2, bool mine) { rag1612_shot(p, m, v, ch, m2, mine); } ~Shot1612() { rag1612_done(); } };   /* MPVR_REAL_HIT_DEV1612 */
void rag1599_kill(const void*); void rag1599_tick(const void*); void rag1599_seen(const void*); void rag1601_placed(const void*, void*); void rag1599_reset();   /* MPVR_RAGDOLL_DEV1599 */
static uintptr_t hk_proj_hit_char(void* self, const void* m, void* v, void* ch, const void* m2, void* lc, bool flag) {
    bool en1612 = false; for (const auto& q : g_shot) en1612 |= q.p == self; const Shot1612 shot1612(self, m, v, ch, m2, !en1612);   /* MPVR_REAL_HIT_DEV1612 */
    float m13[12], v13[3], d13 = 0.f; const int a13 = ch && ch != (const void*)player_now() ? rag1613_aim(self, m, v, ch, m2, m13, v13, &d13) : 0; if (a13 < 0) return 0;   /* MPVR_ACTIVE_DEV1613: a staggering or fallen man is hit where he is seen */
    auto call13 = [&]() -> uintptr_t { if (a13 != 1) return orig_proj_hit_char(self, m, v, ch, m2, lc, flag); const uintptr_t r = orig_proj_hit_char(self, m13, v13, ch, m2, lc, flag); if (r & 0xff) { float* w = (float*)v; const float l = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]); if (l > d13 && l > 1e-6f) for (int k = 0; k < 3; k++) w[k] *= d13 / l; } return r; };
    if (ch && ch != (const void*)player_now()) for (auto& s : g_shot) if (s.p == self) {   // DEV598
        if (g_shotAdded[&s - g_shot] || gun_ce_id_of(ch) > 0) return 0;   // enemies of the editor do not shoot each other: the bullet flies on
        break;
    }
    if (ch && ch == (const void*)player_now()) {
        for (auto& s : g_shot) {
            if (s.p != self) continue;
            if (s.covered < 0) {
                s.covered = vr_body_covered(s.from) ? 1 : 0;
                if (s.covered) LOG("MPVR_VR_COVER_0900: an enemy bullet is blocked by cover (the player's body is behind the level)");
            }
            { bool shield1335(const void*, const void*, const void*); if (!s.covered && shield1335(m, v, m2)) s.covered = 1; }   /* MPVR_HOLD_1335 */ if (s.covered) return 0;   // a miss: no hit on the player, the bullet flies on
            break;
        }
    }
    if (ch && ch != (const void*)player_now()) { bool es885 = false; for (const auto& s : g_shot) es885 |= s.p == self; if (!es885) { bool gun_ce_hit_wake(const void*); gun_ce_hit_wake(ch); if (gun_ce_id_of(ch) >= 0 && ((uint8_t*)ch)[0x666]) { ((uint8_t*)ch)[0x666] = 0; LOG("MPVR_VULNERABLE_DEV900: added enemy %d was invulnerable (its template's script): it can be hurt now", gun_ce_id_of(ch)); } } }   /* DEV885: the player's hit wakes it */
    if (ch && ch != (const void*)player_now()) { bool enemyShot = false; for (const auto& s : g_shot) enemyShot |= s.p == self; if (!enemyShot) { static auto hp777 = (float (*)(const void*))dlsym(g_lib, "_ZNK11X_Character19getNormalizedHealthEv"); const float h0 = hp777 ? hp777(ch) : -1.f; const uintptr_t r777 = call13(); { unsigned sr = 0; for (const auto& bf : g_bullet) if (bf.p == self) sr = bf.serial; kclog_hit(sr, ch, h0, hp777 ? hp777(ch) : -1.f); }   /* MPVR_KCLOG_DEV1055 */ LOG("MPVR_HIT_DIAG_DEV777: the player's bullet hit enemy id %d (added > 0, original -1): health %.2f -> %.2f", gun_ce_id_of(ch), h0, hp777 ? hp777(ch) : -1.f); return r777; } }   /* DEV777: measurement */ return call13();
}
// MPVR_HAND_PICKUP_0910: a weapon lying on the ground: taken with a hand, collected behind the back.
extern float g_handWorld[2][3], g_handWorldRot[2][9]; extern double g_handWorldT; extern bool g_handWorldValid[2];   // game.cpp
static float g_rearRel[3]; static int g_rearFront = -1;   // DEV700: where the rear hand let go, in the front hand's frame
void gun_rear_mark(int front, int rear) {
    if (front < 0 || front > 1 || rear < 0 || rear > 1 || !g_handWorldValid[front] || !g_handWorldValid[rear]) return;
    for (int j = 0; j < 3; j++) { float v = 0.f; for (int k = 0; k < 3; k++) v += (g_handWorld[rear][k] - g_handWorld[front][k]) * g_handWorldRot[front][j * 3 + k]; g_rearRel[j] = v; }
    g_rearFront = front; LOG("MPVR_REGRAB_DEV700: the grip was let go %.0f %.0f %.0f cm from the front hand", g_rearRel[0] / g_worldScale * 100.f, g_rearRel[1] / g_worldScale * 100.f, g_rearRel[2] / g_worldScale * 100.f);
}
bool gun_rear_near(int from, int to) {
    if (g_rearFront != from || from < 0 || from > 1 || to < 0 || to > 1 || !g_handWorldValid[from] || !g_handWorldValid[to] || g_worldScale <= 0) return false;
    const float* h = g_handWorldRot[from]; float d2 = 0.f; for (int k = 0; k < 3; k++) { const float e = g_handWorld[from][k] + g_rearRel[0] * h[k] + g_rearRel[1] * h[3 + k] + g_rearRel[2] * h[6 + k] - g_handWorld[to][k]; d2 += e * e; }
    static double tl; if (now_s() - tl > 0.4) { tl = now_s(); LOG("MPVR_REGRAB_DEV700: the hand %d is %.0f cm from where the grip was let go", to, sqrtf(d2) / g_worldScale * 100.f); }
    return d2 < 0.16f * 0.16f * g_worldScale * g_worldScale;
}
void gun_front_seat(int h, int key, const HostHand* hand) {   // DEV727
    bool armory_front_rel(int, int, int, const HostHand*, float, float*); float Mc[16]; if (!armory_front_rel(h, key, 1 - h, hand, 1.f, Mc)) return;
    mc_to_bh(Mc); g_bhSupport = h; LOG("MPVR_BH_FRAME_DEV755: hand %d: the engine pose from the calibrated front place, origin %.0f %.0f %.0f cm", h, Mc[12] * 100.f, Mc[13] * 100.f, Mc[14] * 100.f);   /* DEV970: no visual seat when the rear hand lets go: frozen as drawn */
}
bool gun_forehold_at_handle(int from,int to){   // DEV659: the free hand is at the grip of the weapon the other holds by its front
 if(from<0||from>1||to<0||to>1||g_bhSupport!=from||!g_handWorldValid[from]||!g_handWorldValid[to]||g_worldScale<=0)return false;
 { bool armory_front_grip(int, int, float*); float d720; if (armory_front_grip(from, to, &d720)) { static double l725; if (now_s() - l725 > 0.4 || d720 < 0.15f) { l725 = now_s(); LOG("MPVR_GRIP_MENU_DEV720: hand %d is %.0f cm from the seen grip (front hand %d): %s", to, d720 * 100.f, from, d720 < 0.15f ? "taken" : "too far"); } return d720 < 0.15f; } }   /* DEV720: the menu's rule */ if (gun_rear_near(from, to)) return true;   /* DEV700 */ float a[3][3],b[3][3];memcpy(a,g_handWorldRot[from],36);memcpy(b,g_handWorldRot[to],36);
 const bool ok=hold_reanchor::at_handle(g_bhPos,a,g_handWorld[from],b,g_handWorld[to],g_gunOff,.18f*g_worldScale);
 if(!ok){static double tl;if(now_s()-tl>.4){tl=now_s();const float* h=g_handWorldRot[from];float d2=0.f;for(int k=0;k<3;k++){const float o=g_handWorld[from][k]+g_bhPos[0]*h[k]+g_bhPos[1]*h[3+k]+g_bhPos[2]*h[6+k]-g_handWorld[to][k];d2+=o*o;}LOG("MPVR_REGRAB_DEV698: the hand %d is %.0f cm from the weapon's own place (front hand %d)",to,sqrtf(d2)/g_worldScale*100.f,from);}}   // DEV698
 return ok;
}
bool gun_held_mesh_touch(int owner,int hand,int key){
 if(owner<0||owner>1||hand<0||hand>1||!g_handWorldValid[owner]||!g_handWorldValid[hand]||now_s()-g_handWorldT>.1||g_worldScale<=0)return false;
 float contact[3];for(int k=0;k<3;k++)contact[k]=g_handWorld[hand][k]-g_worldScale*(.015f*g_handWorldRot[hand][3+k]+.06f*g_handWorldRot[hand][6+k]);
 float axes[9],pos[3];bool found=false;
 if(g_bhSupport==owner&&holster_ground_key(g_bhWeaponId)==key){
  const float* h=g_handWorldRot[owner];
  for(int k=0;k<3;k++){pos[k]=g_handWorld[owner][k]+g_bhPos[0]*h[k]+g_bhPos[1]*h[3+k]+g_bhPos[2]*h[6+k];for(int a=0;a<3;a++)axes[a*3+k]=g_bhRot[a*3]*h[k]+g_bhRot[a*3+1]*h[3+k]+g_bhRot[a*3+2]*h[6+k];}found=true;
 }else for(const auto& g:g_gun)if(g.valid&&g.ws&&g.left==(owner==0)&&holster_ground_key(*(const int*)((const uint8_t*)g.ws+0x2d0))==key){memcpy(axes,g.ctrl,36);memcpy(pos,g.to,12);found=true;break;}
 if(!found)return false;
 float p[3]={};for(int a=0;a<3;a++)for(int k=0;k<3;k++)p[a]+=(contact[k]-pos[k])*axes[a*3+k]/g_worldScale;p[2]=-p[2];
 return holster_mesh_touch(key,p);
}

static world_grab::Policy g_worldGrab, g_worldGrabT;   /* DEV1106: T = the trigger: ground items (ammo) are taken by it */
void gun_world_grab_frame(bool leftTracked,bool rightTracked,bool active){
    const bool down[2]={grip_held(0),grip_held(1)},tracked[2]={leftTracked,rightTracked};
    g_worldGrab.frame(now_s(),active,down,tracked);
    { const bool dt[2]={trigger_value(4)>0.6f,trigger_value(5)>0.6f}; /* MPVR_ITEM_RAW_TRIGGER_1233 */ g_worldGrabT.frame(now_s(),active,dt,tracked); }   /* DEV1106 */
    for(int h=0;h<2;h++)if(g_worldGrab.available(h,now_s()))
        LOG("MPVR_MANUAL_GRAB_DEV188: hand %d fresh grip; one world grab permitted in this frame",h);
}
bool mpvr_hand_other_holds(int h, int except, const char* who);   /* DEV1108 */
bool gun_world_grab_requested_t(int hand){   /* DEV1106: the trigger asks for an item of the ground */
    return !g_panelOpen && g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu) && g_worldGrabT.available(hand,now_s()) && trigger_value(hand ? 5 : 4) > 0.6f /* MPVR_ITEM_RAW_TRIGGER_1233 */ && !mpvr_hand_other_holds(hand, 4, "ground (trigger)") && !(g_vrTwoHandAttached && g_vrTwoHandSupport==hand);
}
static bool pull_live1214(int h);   /* MPVR_WEAPON_PULL_CATCH_1214 */
bool gun_world_grab_requested(int hand){
    return !g_panelOpen && g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu) &&
           (g_worldGrab.available(hand,now_s()) || pull_live1214(hand)) && grip_held(hand) && !mpvr_hand_other_holds(hand, 4, "ground") &&
           !(g_vrTwoHandAttached && g_vrTwoHandSupport==hand);
}
void gun_world_grab_consume(int hand){
    g_worldGrab.consume(hand); g_worldGrabT.consume(hand);LOG("MPVR_MANUAL_GRAB_DEV188: hand %d grab consumed; release and press again for another item",hand);
}
float g_modManualReload = 1.f, g_modAutoAmmo = 0.f;   /* MPVR_REALISM_BOARD_DEV1555 */
float g_modHandPickup = 1.f;   // MODS > PICK UP WEAPONS BY HAND
static uintptr_t (*orig_item_pickup)(void*, void*);
static void* (*orig_item_render)(void*, bool);
static bool (*item_is_weapon)(const void*);
static constexpr int g_itemOff = 0x7c; // MPVR_ITEM_POSE_DEV184: verified X_LevelRuntimeObjectBase::getTransform()+9
struct HeldItem { void* item=nullptr; int hand=-1; double seen=0, offT=0, t0=0; bool haveRel=false; float rel[9], relPos[3]; uint8_t* obj=nullptr; float saveRot[9], savePos[3]; };
static HeldItem g_heldItems[2];
int gun_nb_type(int h);   // DEV665 (below)
int la_type_in(int);   // DEV781
int gun_item_type_in_hand(int h) { if (const int lt = la_type_in(h)) return lt; if (const int nt = gun_nb_type(h)) return nt;   // DEV501: the armory type of the item this hand carries (ammo by its game id, painkillers / grenade / Molotov)
    for (const auto& g : g_heldItems) if (g.item && g.hand == h) { const uint8_t* sh = nullptr; memcpy(&sh, (const uint8_t*)g.item + 0x1f4, sizeof sh); if (!sh) return -1; const int id = *(const int*)(sh + 0x6c);
        if (!sh[0x70] && sh[0x71]) return id == 3 ? 20 : id == 8 ? 21 : id == 5 ? 22 : id == 7 ? 23 : id == 10 ? 25 : id == 11 ? 26 : id == 15 ? 27 : id == 14 ? 28 : -1;
        return id == 16 ? 30 : id == 12 ? 31 : id == 13 ? 32 : -1; }
    return -1;
}
bool la_holds(int);   // DEV780
bool gun_item_in_hand(int h) { if (gun_nb_type(h) || la_holds(h)) return true; for (const auto& g : g_heldItems) if (g.item && g.hand == h) return true; return false; }   // DEV499
static HeldItem* held_find(const void* item){if(!item)return nullptr;for(auto& h:g_heldItems)if(h.item==item)return &h;return nullptr;}
static void held_release(HeldItem& g_held) {
    if (g_held.obj) { memcpy(g_held.obj + 0x58, g_held.saveRot, 36); memcpy(g_held.obj + 0x7c, g_held.savePos, 12); if (fn_invalidate) fn_invalidate(g_held.obj); }
    g_held.item = nullptr; g_held.obj = nullptr; g_held.haveRel = false;
}
static void item_drop(HeldItem& g_held); static bool item_body_pose(const void* item, float out[3]); static void item_body_forget(const void* item);   // DEV323 (below)
static void item_body_render(const void* item, uint8_t* o); static bool item_body_axes(const void* item, float ax[3][3]);   // DEV324 (below)
static void item_hand_cal(HeldItem& g);   // DEV325 (below)
// MPVR_GROUND_GUN_0910: weapons on the ground (seen in the last frames) as the game's weapon models.
static struct { const void* item; const void* room; int key; float pos[3], ax[3][3]; double t; } g_ground[48];   // ax: the holster frame in the world
float g_modGroundGun = 1.f;
static int ground_key(const void* item) {
    if (g_modGroundGun < 0.5f || !item_is_weapon || !item_is_weapon(item)) return 0;   // MODS > REALISTIC > REAL WEAPONS ON THE GROUND
    const uint8_t* sh; memcpy(&sh, (const uint8_t*)item + 0x1f4, sizeof sh);
    if (!sh) return 0;
    const int id = *(const int*)(sh + 0x6c);
    const int key = sh[0x70] ? holster_ground_key(id) : 0;
    static const void* seen[64]; static int ns;
    bool known = false; for (int i = 0; i < ns; i++) known |= seen[i] == item;
    if (!known) { if (ns < 64) seen[ns++] = item; else ns = 0;
        LOG("MPVR_GROUND_GUN_0910: item weapon id %d, new-weapon %d, ammo-not-full %d -> key %d %s", id, sh[0x70], sh[0x71], key, key ? "the game's weapon model" : "left as it is"); }
    return key;
}
bool holster_throw_bounds(int key,float lo[3],float hi[3]);
float holster_model_below(int key, const float ax[3][3]);   // holsters.cpp: how far the lowest point of the model is below its origin (metres)
static float floor_y(const void* room, float x, float y, float z, float s);
int armory_hd_slices(int key, float lo[12][3], float hi[12][3]);   // armory.h (DEV515)
// DEV513: the shapes things lean on each other with: a model's vertices in up to 6 slices along its longest side (holster frame, metres)
void holster_model_range(int t, int* f, int* c); void holster_model_vertex(int i, float o[11]);
int objcol_slices(int key, float lo[12][3], float hi[12][3]) {
    static float L[16][6][3], H[16][6][3]; static int N[16]; static bool done[16]; if (key < 0 || key >= 16) return 0;
    if (!done[key]) { done[key] = true; int f, c; holster_model_range(key, &f, &c);
        if (c > 0) { float lo3[3] = {1e9f, 1e9f, 1e9f}, hi3[3] = {-1e9f, -1e9f, -1e9f}, v[11];
            for (int i = f; i < f + c; i++) { holster_model_vertex(i, v); for (int k = 0; k < 3; k++) { lo3[k] = fminf(lo3[k], v[k]); hi3[k] = fmaxf(hi3[k], v[k]); } }
            int ax = 0; for (int k = 1; k < 3; k++) if (hi3[k] - lo3[k] > hi3[ax] - lo3[ax]) ax = k; const float len = hi3[ax] - lo3[ax];
            float sl[6][3], sh[6][3]; for (int s = 0; s < 6; s++) for (int k = 0; k < 3; k++) { sl[s][k] = 1e9f; sh[s][k] = -1e9f; }
            for (int i = f; i < f + c; i++) { holster_model_vertex(i, v); const int s = len > 1e-4f ? (int)fminf(5.f, fmaxf(0.f, (v[ax] - lo3[ax]) / len * 6.f)) : 0; for (int k = 0; k < 3; k++) { sl[s][k] = fminf(sl[s][k], v[k]); sh[s][k] = fmaxf(sh[s][k], v[k]); } }
            int n = 0; for (int s = 0; s < 6; s++) if (sl[s][0] <= sh[s][0]) { for (int k = 0; k < 3; k++) { L[key][n][k] = sl[s][k]; H[key][n][k] = sh[s][k]; } n++; }
            N[key] = n; } }
    memcpy(lo, L[key], (size_t)N[key] * 12); memcpy(hi, H[key], (size_t)N[key] * 12); return N[key];
}
bool objcol_line_top(const float* c, const float (*a)[3], const float* h, float x, float z, float* top) {   // the top of a box (centre, unit axes, half sizes) on the vertical line through x, z
    const float d[3] = {x - c[0], -c[1], z - c[2]}; float t0 = -1e30f, t1 = 1e30f;
    for (int k = 0; k < 3; k++) { const float L0 = a[k][0] * d[0] + a[k][1] * d[1] + a[k][2] * d[2], u = a[k][1];
        if (fabsf(u) < 1e-6f) { if (fabsf(L0) > h[k]) return false; continue; }
        float ta = (-h[k] - L0) / u, tb = (h[k] - L0) / u; if (ta > tb) std::swap(ta, tb); t0 = fmaxf(t0, ta); t1 = fminf(t1, tb); if (t0 > t1) return false; }
    if (t1 > 1e29f) return false; *top = t1; return true;
}
struct ColBox { float c[3], a[3][3], h[3]; };
static int col_boxes(const float (*lo)[3], const float (*hi)[3], int n, const float* P, const float* A0, const float* A1, const float* A2, float sc, ColBox* out) {   // local boxes -> world
    const float* A[3] = {A0, A1, A2};
    for (int i = 0; i < n; i++) { ColBox& b = out[i]; float lc[3]; for (int k = 0; k < 3; k++) { lc[k] = 0.5f * (lo[i][k] + hi[i][k]); b.h[k] = fmaxf(0.003f * sc, 0.5f * (hi[i][k] - lo[i][k]) * sc); }
        for (int a = 0; a < 3; a++) { const float l = sqrtf(A[a][0] * A[a][0] + A[a][1] * A[a][1] + A[a][2] * A[a][2]); for (int k = 0; k < 3; k++) b.a[a][k] = l > 1e-9f ? A[a][k] / l : 0.f; }
        for (int k = 0; k < 3; k++) b.c[k] = P[k] + (b.a[0][k] * lc[0] + b.a[1][k] * lc[1] + b.a[2][k] * lc[2]) * sc; }
    return n;
}
static void col_samples(const ColBox& b, float (*p)[3]) {   // its 8 corners and its middle
    for (int c = 0; c < 9; c++) for (int k = 0; k < 3; k++) { p[c][k] = b.c[k]; if (c < 8) for (int a = 0; a < 3; a++) p[c][k] += ((c >> a) & 1 ? 1.f : -1.f) * b.h[a] * b.a[a][k]; }
}
extern float g_groundMm;   // DEV523 (below)
struct Thrown; static float floor_obj(const void* room, float x, float y, float z, float s); static bool g_colHit; static const void* g_colSelf; static bool g_thrOnObj[32], g_itemOnObj[24]; static double g_thrWakeT[32], g_itemWakeT[24];   // DEV513 (below)
const void* vr_max_room();   // game.cpp
bool vr_level_blocked(const void* room, const float from[3], const float to[3]);   // game.cpp
static bool drop_managed(const void* item);
static bool drop_link(const void* item, int key, const float* ipos,const float roomToPlayer[12]);   // MPVR_ENEMY_DROP_0910 (below)
// MPVR_GROUND_ROOM_DEV181: engine pickup coordinates belong to their own room.
// Native rendering applies room transforms; the replacement mesh must do so too.
static void ground_transform(const float in[12], const float M[12], float out[12]) {
    for (int i=0;i<3;i++) for (int k=0;k<3;k++)
        out[i*3+k]=in[i*3]*M[k]+in[i*3+1]*M[3+k]+in[i*3+2]*M[6+k];
    for (int k=0;k<3;k++) out[9+k]=in[9]*M[k]+in[10]*M[3+k]+in[11]*M[6+k]+M[9+k];
}
static bool ground_room_matrix(const void* item, float M[12], bool* same=nullptr) {
    static auto getRoom=(const void* (*)(const void*))dlsym(g_lib,"_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    static auto findT=(int (*)(const void*,const void*,float*))dlsym(g_lib,"_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
    const void* from=item&&getRoom?getRoom(item):nullptr;
    const void* to=vr_max_room();
    if (!from||!to) return false;
    if (same) *same=from==to;
    if (from==to) { memset(M,0,48); M[0]=M[4]=M[8]=1.f; return true; }
    return findT&&findT(from,to,M)!=0;
}
static bool ground_point(const void* item,const float in[3],float out[3]) {
    float M[12]; if (!ground_room_matrix(item,M)) return false;
    for (int k=0;k<3;k++) out[k]=in[0]*M[k]+in[1]*M[3+k]+in[2]*M[6+k]+M[9+k];
    return true;
}
static bool ground_item_point(const void* item, float out[3]) {
    static auto getT=(const float* (*)(const void*))dlsym(g_lib,"_ZNK24X_LevelRuntimeObjectBase12getTransformEv");
    const float* transform=item&&getT?getT(item):nullptr;
    return transform && ground_point(item,transform+9,out);
}
// DEV189: the ABI and bounds coordinate convention were checked on supported Mobile 1.7.
struct PickupBounds {const void* item=nullptr;const void* room=nullptr;double stamp=0;float m[12],lo[3],hi[3];};
static PickupBounds g_pickupBounds[32];
template<class T>static T checked_bounds_api(unsigned index){
    const auto& a=kPickupBoundsABI[index];void* p=dlsym(g_lib,a.name);
    return p&&!memcmp(p,a.bytes,16)?reinterpret_cast<T>(p):nullptr;
}
static void pickup_bounds_diag(const void* item,const char* reason,float extent=-1.f){
    float point[3];if(!ground_item_point(item,point))return;
    static double last[2]={-1,-1};for(int h=0;h<2;h++){
        if(!gun_world_grab_requested(h)||last[h]==g_worldGrab.last)continue;
        float d2=0;for(int k=0;k<3;k++){float d=g_handWorld[h][k]-point[k];d2+=d*d;}
        if(d2>g_worldScale*g_worldScale)continue;last[h]=g_worldGrab.last;
        LOG("MPVR_AMMO_CONTACT_DEV190: hand %d item %p bounds %s origin-distance %.3f m extent %.3f m",h,item,reason,sqrtf(d2)/g_worldScale,extent/g_worldScale);
    }
}
static void pickup_touch_diag(int hand,const char* reason,float distance){
    static double last[2]={-1,-1};if(!gun_world_grab_requested(hand)||last[hand]==g_worldGrab.last||distance>g_worldScale)return;
    last[hand]=g_worldGrab.last;LOG("MPVR_AMMO_CONTACT_DEV190: hand %d contact %s distance %.3f m",hand,reason,distance/g_worldScale);
}
static bool read_rendered_bounds(void* object,float lo[3],float hi[3]){
    using namespace pickup_bounds_dispatch;
    static const Pair allowed[]={
        {checked_bounds_api<Getter>(1),checked_bounds_api<Getter>(2)},
        {checked_bounds_api<Getter>(3),checked_bounds_api<Getter>(4)},
        {checked_bounds_api<Getter>(5),checked_bounds_api<Getter>(6)},
        {checked_bounds_api<Getter>(7),checked_bounds_api<Getter>(8)},
        {checked_bounds_api<Getter>(9),checked_bounds_api<Getter>(10)}};
    if(!object)return false;
    // P_BaseObject::boundingBoxCheck uses these exact virtual slots on this ABI.
    const auto table=*reinterpret_cast<const Getter* const*>(object);if(!table)return false;
    return read(object,table[0x58/sizeof(Getter)],table[0x60/sizeof(Getter)],allowed,sizeof allowed/sizeof *allowed,lo,hi);
}
static bool stock_ammo_bounds(const void* item,float lo[3],float hi[3]){
    if(!item)return false;
    const uint8_t* shared=nullptr;memcpy(&shared,static_cast<const uint8_t*>(item)+0x1f4,sizeof shared);
    // Same inspected shared-item fields used by the native pickup path.
    if(!shared||shared[0x70]||!shared[0x71])return false;
    int id;memcpy(&id,shared+0x6c,sizeof id);
    const auto* box=ammo_mesh_bounds::find(id);if(!box)return false;
    memcpy(lo,box->lo,12);memcpy(hi,box->hi,12);return true;
}
static void cache_pickup_bounds(const void* item,void* object){
    static auto matrix=checked_bounds_api<void (*)(void*)>(0);
    if(!matrix){static bool logged=false;if(!logged){logged=true;LOG("MPVR_CONTACT_DEV189: matrix ABI unavailable; tight 6 cm point fallback only");}return;}
    float room[12];if(!object||!ground_room_matrix(item,room)){pickup_bounds_diag(item,"no object/room matrix");return;}
    matrix(object);
    float lo[3],hi[3];const bool stock=stock_ammo_bounds(item,lo,hi);
    if(!stock&&!read_rendered_bounds(object,lo,hi)){pickup_bounds_diag(item,"unsupported/unverified bounds override");return;}
    float pose[12];ground_transform(reinterpret_cast<const float*>(static_cast<const unsigned char*>(object)+0x88),room,pose);
    for(int i=0;i<12;i++)if(!pickup_surface::finite(pose[i])){pickup_bounds_diag(item,"nonfinite model pose");return;}
    for(int a=0;a<3;a++)if(!pickup_surface::finite(lo[a])||!pickup_surface::finite(hi[a])||hi[a]<lo[a]){pickup_bounds_diag(item,"invalid model bounds");return;}
    // Reject base-class sentinels/room-sized geometry instead of granting a huge grab zone.
    float extent=0;for(int a=0;a<3;a++)for(int k=0;k<3;k++)extent+=fabsf((hi[a]-lo[a])*pose[a*3+k]);
    if(!pickup_surface::finite(extent)||extent>2.f*g_worldScale){pickup_bounds_diag(item,"rejected oversized/nonfinite box",extent);return;}
    pickup_bounds_diag(item,stock?"validated stock KF2 geometry":"validated",extent);
    PickupBounds* slot=nullptr;double oldest=1.e30;
    for(auto& b:g_pickupBounds){if(b.item==item){slot=&b;break;}if(b.stamp<oldest){oldest=b.stamp;slot=&b;}}
    if(!slot)return;
    slot->item=item;slot->room=vr_max_room();slot->stamp=now_s();
    memcpy(slot->m,pose,sizeof pose);memcpy(slot->lo,lo,12);memcpy(slot->hi,hi,12);
}
// DEV254: GRAB RADIUS per ammo type (weapon id of the item, new-weapon flag 0): cm round the item origin, 0 = the old rule. File <root>/mpvr_ammo_radius.txt.
float g_ammoRadCm[32], g_ammoEdit;
static void ammo_rad_save() {
    char p[600]; snprintf(p, sizeof p, "%s/mpvr_ammo_radius.txt", g_root); FILE* f = fopen(p, "w"); if (!f) return;
    fprintf(f, "MPVR_AMMO_RADIUS 1\n"); for (int i = 0; i < 32; i++) if (g_ammoRadCm[i] > 0.f) fprintf(f, "%d %.1f\n", i, g_ammoRadCm[i]); fclose(f);
}
static void ammo_rad_load() {
    static bool done; if (done) return; done = true;
    char p[600]; snprintf(p, sizeof p, "%s/mpvr_ammo_radius.txt", g_root); FILE* f = fopen(p, "r"); if (!f) return;
    char l[64]; int v = 0; if (fgets(l, sizeof l, f)) sscanf(l, "MPVR_AMMO_RADIUS %d", &v);
    if (v == 1) while (fgets(l, sizeof l, f)) { int id; float cm; if (sscanf(l, "%d %f", &id, &cm) == 2 && id >= 0 && id < 32 && cm > 0.f && cm <= 40.f) g_ammoRadCm[id] = cm; }
    fclose(f);
}
static int ammo_id_of(const void* item) {   // the ammo type of a level item, or -1 (a weapon, or unknown)
    const uint8_t* sh = nullptr; if (!item) return -1; memcpy(&sh, (const uint8_t*)item + 0x1f4, sizeof sh); if (!sh || sh[0x70]) return -1;
    const int id = *(const int*)(sh + 0x6c); return id >= 0 && id < 32 ? id : -1;
}
static float ammo_radius_for(const void* item) { ammo_rad_load(); const int id = ammo_id_of(item); return id < 0 ? 0.f : g_ammoRadCm[id] * 0.01f; }
static bool pickup_small_item(const void* item){   // DEV247: painkillers, grenades, Molotovs
    const uint8_t* sh=nullptr;if(!item)return false;memcpy(&sh,(const uint8_t*)item+0x1f4,sizeof sh);if(!sh)return false;
    const int id=*(const int*)(sh+0x6c);return id==16||id==12||id==13;
}
static struct AmIt { const void* item; const void* room; int type; float pos[3], ax[3][3]; double t; bool held; float lo[3], hi[3]; unsigned fr; } g_amIt[24];   /* DEV559: + the frame of its pose */   // DEV505: declared here (the contact uses it)
static bool item_flying_near(const void* item, int hand);   // DEV687 (below)
static bool pickup_item_contact(const void* item,int hand){
    if(item_flying_near(item,hand))return true;
    if(hand<0||hand>1||!g_handWorldValid[hand])return false;
    // Same physical grip anchor as holsters, rather than a remote controller origin.
    float grip[3];for(int k=0;k<3;k++)grip[k]=g_handWorld[hand][k]-g_worldScale*(.015f*g_handWorldRot[hand][3+k]+.06f*g_handWorldRot[hand][6+k]);
    for (const auto& e : g_amIt) if (e.item == item && now_s() - e.t < 0.3 && !e.held) {   // DEV505: drawn with a custom model: taken at that model, with its radius
        bool am_item_center(int, const float*, const float (*)[3], float, const float*, const float*, float*); float am_item_radius(int); float c[3];
        if (am_item_center(e.type, e.pos, e.ax, g_worldScale, e.lo, e.hi, c)) { const float R = am_item_radius(e.type) * g_worldScale; float d2 = 0.f; for (int k = 0; k < 3; k++) { const float d = grip[k] - c[k]; d2 += d * d; } if (d2 <= R * R) { pickup_touch_diag(hand, "custom model radius", sqrtf(d2)); return true; } return false; } }
    const void* room=vr_max_room();
    if(const float Rm=ammo_radius_for(item)*g_worldScale; Rm>0.f&&room){   // DEV254: this ammo type has its own grab radius (round the item origin)
        float pt[3];
        if(ground_item_point(item,pt)){float d2=0;for(int k=0;k<3;k++){float d=grip[k]-pt[k];d2+=d*d;}
            if(d2<=Rm*Rm){float g2[3]={grip[0],grip[1]+.06f*g_worldScale,grip[2]},p2[3]={pt[0],pt[1]+.06f*g_worldScale,pt[2]};if(!vr_level_blocked(room,g2,p2)){pickup_touch_diag(hand,"own grab radius",sqrtf(d2));return true;}}}
    }
    for(const auto& b:g_pickupBounds)if(b.item==item&&b.room==room&&now_s()-b.stamp<.1){
        float closest[3]={b.m[9],b.m[10],b.m[11]};
        const bool touch=pickup_surface::near(b.m,b.lo,b.hi,grip,.025f*g_worldScale,closest);
        const bool blocked=touch&&room&&vr_level_blocked(room,grip,closest);
        float surfaceD2=0;for(int k=0;k<3;k++){float d=grip[k]-closest[k];surfaceD2+=d*d;}
        pickup_touch_diag(hand,touch?(blocked?"blocked by level":"surface accepted"):"outside mesh box + 2.5 cm",sqrtf(surfaceD2));
        if(touch && room && !blocked){
            LOG("MPVR_CONTACT_DEV189: hand %d contacts rendered item box, 2.5 cm margin",hand);return true;
        }
        return false;
    }
    float point[3];if(!ground_item_point(item,point))return false;
    float d2=0;for(int k=0;k<3;k++){float d=grip[k]-point[k];d2+=d*d;}
    pickup_touch_diag(hand,"no recent valid mesh box; 6 cm fallback",sqrtf(d2));
    const bool small=pickup_small_item(item);   // DEV247
    const float reach=small?.15f:.06f;
    if(d2>reach*reach*g_worldScale*g_worldScale||!room)return false;
    if(small){float g2[3]={grip[0],grip[1]+.06f*g_worldScale,grip[2]},p2[3]={point[0],point[1]+.06f*g_worldScale,point[2]};return !vr_level_blocked(room,g2,p2);}   // DEV249
    return !vr_level_blocked(room,grip,point);
}

static void drop_forget(const void* item);
static void ground_forget(const void* item) { for (auto& g : g_ground) if (g.item == item) g.item = nullptr; }
// DEV658: a two-handed weapon on the ground: only its grip and its front take it: -1 not such a weapon, 0 neither, 1 the grip, 2 the front
extern float g_weaponPull1161;   /* MPVR_WEAPON_PULL_1161 */
static struct { const void* item; double t0; } s_pull1163[2]; static bool pull_live1214(int h) { return h >= 0 && h < 2 && s_pull1163[h].item && grip_held(h) && now_s() - s_pull1163[h].t0 < 1.5; }   /* MPVR_WEAPON_PULL_CATCH_1214: the one grab of a fresh grip lasts while its weapon flies to the hand (it ran out on the way: the weapon hung at the hand) */ static float s_zoneEx1163 = 0.f;   /* MPVR_WEAPON_MAGNET_1163 */
static void pull_turn1164(float e, const float* from, const float* hand, float ax[3][3]) {   /* MPVR_WEAPON_MAGNET_1164: on its way: the barrel (-Z) forward, away from the player, the grip down to the hand */
    if (e <= 0.f) return; float b[3] = {from[0] - hand[0], 0.f, from[2] - hand[2]}; float bl = sqrtf(b[0] * b[0] + b[2] * b[2]); if (bl < 1e-4f) return; b[0] /= bl; b[2] /= bl;
    const float x0[3] = {ax[0][0], ax[0][1], ax[0][2]}; float cx[3] = {ax[1][1] * ax[2][2] - ax[1][2] * ax[2][1], ax[1][2] * ax[2][0] - ax[1][0] * ax[2][2], ax[1][0] * ax[2][1] - ax[1][1] * ax[2][0]}; const float hand_ = cx[0] * x0[0] + cx[1] * x0[1] + cx[2] * x0[2] < 0.f ? -1.f : 1.f;
    const float zt[3] = {-b[0], 0.f, -b[2]}, yt[3] = {0.f, 1.f, 0.f}; float z[3], y[3];
    for (int k = 0; k < 3; k++) { z[k] = ax[2][k] + (zt[k] - ax[2][k]) * e; y[k] = ax[1][k] + (yt[k] - ax[1][k]) * e; }
    float zl = sqrtf(z[0] * z[0] + z[1] * z[1] + z[2] * z[2]); if (zl < 1e-4f) return; for (float& c : z) c /= zl; const float d = y[0] * z[0] + y[1] * z[1] + y[2] * z[2]; for (int k = 0; k < 3; k++) y[k] -= d * z[k];
    float yl = sqrtf(y[0] * y[0] + y[1] * y[1] + y[2] * y[2]); if (yl < 1e-4f) return; for (float& c : y) c /= yl; const float x[3] = {hand_ * (y[1] * z[2] - y[2] * z[1]), hand_ * (y[2] * z[0] - y[0] * z[2]), hand_ * (y[0] * z[1] - y[1] * z[0])};
    for (int k = 0; k < 3; k++) { ax[0][k] = x[k]; ax[1][k] = y[k]; ax[2][k] = z[k]; } }
int gun_hand_key(int h);
static float pull_e1163(int h, const void* item) { if (h < 0 || h > 1 || !item || s_pull1163[h].item != item) return 0.f; if (!grip_held(h) || ::gun_hand_key(h) > 0) { s_pull1163[h].item = nullptr; return 0.f; }   /* MPVR_WEAPON_MAGNET_1166: let go or already in the hand: no pull */ float e = (float)((now_s() - s_pull1163[h].t0) / 0.20);   /* MPVR_WEAPON_MAGNET_1164: quicker */ e = fminf(1.f, fmaxf(0.f, e)); return e * e * (3.f - 2.f * e); }
static int ground_long_zone(const void* item, int key, int h) {
    if (key != 5 && key != 6 && key != 9 && key != 10 && key != 11) return -1;
    for (const auto& g : g_ground) if (g.item == item) { const float s = g_worldScale; float dg = 0.f, df = 0.f; for (int k = 0; k < 3; k++) { const float a = g_handWorld[h][k] - g.pos[k], b = a - (-0.02f * g.ax[1][k] - armory_front_dist(g.key) * g.ax[2][k]) * s; dg += a * a; df += b * b; } dg = sqrtf(dg) / s; df = sqrtf(df) / s;
        const int z = df < 0.10f + s_zoneEx1163 && df < dg ? 2 : dg < 0.15f + s_zoneEx1163 ? 1 : 0;   /* MPVR_WEAPON_PULL_1161 */   /* DEV723: 15 cm, as the menu */ static double tl; if (now_s() - tl > 0.5 && gun_world_grab_requested(h)) { tl = now_s(); LOG("MPVR_FRONT_PICK_DEV658: hand %d, key %d: %.0f cm from the grip, %.0f cm from the front: %s", h, key, dg * 100.f, df * 100.f, z == 2 ? "front" : z == 1 ? "grip" : "not taken"); } return z; }
    return -1;
}
static bool ground_reach(const void* item, int key, int h, float d2) {   /* MPVR_WEAPON_MAGNET_1163: the real reach takes it; within PULL it flies to the hand first */
    const float s2 = g_worldScale * g_worldScale; s_zoneEx1163 = 0.f; int z = ground_long_zone(item, key, h); if (z < 0 ? d2 < 0.35f * 0.35f * s2 : z > 0) return true;
    if (g_weaponPull1161 <= 0.f || h < 0 || h > 1) return false; s_zoneEx1163 = g_weaponPull1161; z = ground_long_zone(item, key, h); s_zoneEx1163 = 0.f; const float R = 0.35f + g_weaponPull1161; if (!(z < 0 ? d2 < R * R * s2 : z > 0)) return false;
    if (s_pull1163[h].item && s_pull1163[h].item != item) return false;
    if (s_pull1163[h].item != item) { s_pull1163[h].item = item; s_pull1163[h].t0 = now_s(); LOG("MPVR_WEAPON_MAGNET_1163: hand %d pulls the weapon key %d from %.2f m (game, on the ground)", h, key, sqrtf(d2 / s2)); }
    return pull_e1163(h, item) >= 1.f; }   /* MPVR_WEAPON_PULL_1161 */
static bool ground_weapon_near(int h, float ammoD2) {   // MPVR_NO_AMMO_GRAB_0910: a weapon on the ground (drawn in the last 0.3 s) within 0.30 m of this hand AND nearer to it than the ammo
    const double now = now_s();
    for (const auto& g : g_ground) {
        if (!g.item || g.room != vr_max_room() || now - g.t > 0.3) continue;
        const float dx = g_handWorld[h][0] - g.pos[0], dy = g_handWorld[h][1] - g.pos[1], dz = g_handWorld[h][2] - g.pos[2], d2 = dx * dx + dy * dy + dz * dz;
        if (d2 < (0.30f + g_weaponPull1161) * (0.30f + g_weaponPull1161) * g_worldScale * g_worldScale && d2 < ammoD2) return true;   /* MPVR_WEAPON_PULL_1161 */
    }
    return false;
}
// Existing native accessor: also used by the engine's own pickup guard.
static bool pickup_item_in_room(const void* item) {
    static auto get=(bool (*)(const void*))dlsym(g_lib,"_ZNK24X_LevelRuntimeObjectBase8isInRoomEv");
    return item && get && get(item);
}
static bool pickup_item_active(const void* item) {
    static auto get=(bool (*)(const void*))dlsym(g_lib,"_ZNK11X_LevelItem8isActiveEv");
    return item && get && get(item);
}
int holster_pair_second(int key); bool holster_pick_is_ammo(int key); bool holster_extra_pair(int key); bool holster_phys_missing(int key); bool holster_beretta_spare_ok(int key); bool holster_beretta_full(int key);   // DEV229 / DEV267 (holsters.cpp)
static const void* g_renderPickupAttempt[2]={nullptr,nullptr};
static double g_lastAskT; static int g_lastAskId, g_lastAskNew;
bool gren_dead(const void* item); static int gren_key(const void* item); bool armory_gren_armed(int key);   // DEV660 (below)
static int small_kind(const void* item); static bool small_kind_fwd(const void* item) { return small_kind(item) != 0; }   // DEV690
static const void* g_trigReach1232[2];   /* MPVR_ITEM_REACH_1232 */
static uintptr_t hk_item_pickup(void* item, void* ch) {
    if (gren_dead(item)) return 0;
    if(item && ch==(const void*)player_now() && drop_managed(item))return 0; // one physical owner: catch only the custom weapon, not its hidden native item
    const uint8_t* player = player_now();
    {   // MPVR_AMMO_WATCH_0910: what the game asks about, once per item per 2 s
        const uint8_t* sh0 = nullptr; if (item) memcpy(&sh0, (const uint8_t*)item + 0x1f4, sizeof sh0);
        g_lastAskT = now_s(); g_lastAskId = sh0 ? *(const int*)(sh0 + 0x6c) : -1; g_lastAskNew = sh0 ? sh0[0x70] : -1;
        static const void* li[16]; static double lt[16]; int sl = -1;
        for (int i = 0; i < 16; i++) if (li[i] == item) { sl = i; break; }
        if (sl < 0) { double o = 1e30; for (int i = 0; i < 16; i++) if (lt[i] < o) { o = lt[i]; sl = i; } li[sl] = nullptr; lt[sl] = -1e9; }
        if (li[sl] != item || g_lastAskT - lt[sl] > 5.0) { li[sl] = item; lt[sl] = g_lastAskT; LOG("MPVR_AMMO_WATCH_0910: the game asks to pick up item %p (weapon id %d, new-weapon %d)", item, g_lastAskId, g_lastAskNew); }
    }
    if (g_modAutoAmmo > 0.5f && ch && ch == (const void*)player && ammo_id_of(item) >= 0 && !ground_key(item)) { static double t1555; if (now_s() - t1555 > 2.0) { t1555 = now_s(); LOG("MPVR_REALISM_BOARD_DEV1555: AUTO AMMO PICKUP: ammo %d taken by walking over it", ammo_id_of(item)); } return orig_item_pickup(item, ch); }
    if (g_modHandPickup < 0.5f || !ch || ch != (const void*)player || !item_is_weapon) return orig_item_pickup(item, ch);   // every item the player finds (weapons, ammo, painkillers)
    // MPVR_ITEM_POSE_DEV184: never scan arbitrary floats for an item position.
    const double now = now_s();
    if (g_itemOff >= 0x10000) return orig_item_pickup(item, ch);   // cannot tell where the item is: the game's own rule
    if (now - g_handWorldT > 0.25) {   // MPVR_STALE_HAND_0910: no fresh hand (controllers put aside): nothing is taken by itself
        static double tl; if (now - tl > 2.0) { tl = now; LOG("MPVR_STALE_HAND_0910: no fresh hand position (%.2f s old): the game's own pick-up of this item is refused", now - g_handWorldT); }
        return 0;
    }
    if (auto* existing=held_find(item)) {
        auto& g_held=*existing;   // in a hand: collected behind the back, put back when let go
        g_held.seen = now;
        { static double tl; if (now - tl > 0.25) { tl = now; float w[3]; holster_hand_where(g_held.hand, w);   // diagnostics
            LOG("MPVR_HAND_PICKUP_0910: holding, hand from the neck: right %.2f up %.2f forward %.2f (%s)", w[0], w[1], w[2],
                holster_hand_behind_back(g_held.hand) ? "BEHIND THE BACK" : holster_hand_at_body(g_held.hand) ? "AT THE BODY" : "away"); } }
        if (grip_held(g_held.hand) || trigger_value(g_held.hand ? 5 : 4) > 0.3f) g_held.offT = 0.0;   /* MPVR_ITEM_RAW_TRIGGER_1233 */ else if (g_held.offT == 0.0) g_held.offT = now;   /* MPVR_ITEM_TRIGGER_1231: the trigger holds it too */   // a grip off for 0.12 s is a let-go (a short flicker of the button is not)
        if (g_held.offT > 0.0 && (small_kind_fwd(item) || now - g_held.offT > 0.12)) {   /* DEV690: a small item at once */   // let go: at the body or behind the back it is collected, anywhere else it goes back
            const int h = g_held.hand; const bool back = (holster_hand_at_body(h) || holster_hand_behind_back(h)) && !armory_gren_armed(gren_key(item)); float w[3]; holster_hand_where(h, w);   /* DEV660: not with its pin out */
            const double heldFor = now - g_held.t0;
            if (back) { held_release(g_held); item_body_forget(item); } else item_drop(g_held);   // DEV323
            LOG("MPVR_HAND_PICKUP_0910: hand %d let go after %.2f s at right %.2f up %.2f forward %.2f from the neck: %s", h, heldFor, w[0], w[1], w[2], back ? "collected" : "back on the ground");
            if (back) { host_haptic(40); return orig_item_pickup(item, ch); }
            return 0;
        }
        if (false && holster_hand_behind_back(g_held.hand)) {   // MPVR_RELEASE_AT_BODY_0910: not by touching: only on the let-go above
            const int h = g_held.hand; held_release(g_held);
            host_haptic(40);
            LOG("MPVR_HAND_PICKUP_0910: hand %d put it behind the back: collected", h);
            return orig_item_pickup(item, ch);
        }
        return 0;
    }
    if (const int key = ground_key(item)) {   // MPVR_REAL_PICK_0910: every weapon is taken as a real weapon   // MPVR_GROUND_GUN_0910: a weapon: a grip at it takes it into the hand as from a holster
        // (MPVR_EXTRA_GUN_0910: one more than Max can carry is held below like ammo: collected at the body or behind the back)
        float ip[3]; if (!ground_item_point(item,ip)) return 0; // MPVR_ITEM_POSE_DEV184
        for (int h = 0; h < 2; h++) {
            const float dx = g_handWorld[h][0] - ip[0], dy = g_handWorld[h][1] - ip[1], dz = g_handWorld[h][2] - ip[2];
            if (g_handWorldValid[h] && gun_world_grab_requested(h) && holster_hand_free(h) && ground_reach(item, key, h, dx * dx + dy * dy + dz * dz)) {
                const int zoneF = ground_long_zone(item, key, h);   // DEV658
                if (holster_beretta_full(key)) { static double tf; if (now - tf > 1.0) { tf = now; host_haptic(60); LOG("MPVR_BERETTA_DEV267: four Berettas already: the fifth stays in the world"); } return 0; }
                const bool can = holster_can_take(key) || holster_beretta_spare_ok(key);   // MPVR_REAL_PICK_0910: false: Max has all he can of this kind: the hand holds his (an extra one)
                const bool spare = (can && holster_spare_kind(key) && holster_owns(key) && !holster_phys_missing(key)) || holster_beretta_spare_ok(key);   // DEV234
                const int sec = holster_pair_second(key); const bool ammoOnly = holster_pick_is_ammo(key);   // DEV229   // MPVR_SPARE_0910: one more of a weapon Max has: a second one of its own
                int ammo_before(const void* item); void ammo_after(const void* item, int before, int key);   // MPVR_AMMO_LATER_0910 (below)
                const int before = ammo_before(item);
                extern double g_pickupQuietUntil; g_pickupQuietUntil = now + 0.6;   // MPVR_PICKUP_QUIET_0910
                { void holster_piece_new926(int); holster_piece_new926(sec ? sec : key); }   /* DEV926: a weapon of the level / an enemy's item */
                int holster_pocket_get(int); const int p919 = holster_pocket_get(sec ? sec : key);   /* DEV919 */
                const uintptr_t r = orig_item_pickup(item, ch);
                // pickup is a native void operation, not a success-valued return.
                // Its verified remove() takes the item out of its room without destroying it.
                if(pickup_item_in_room(item)) {
                    LOG("MPVR_PICKUP_DEV186: native pickup left item in its room; no hand weapon created");
                    return r;
                }
                gun_world_grab_consume(h);
                ground_forget(item);drop_forget(item); // verified native pickup removed the item
                if (auto& g_held=g_heldItems[h]; g_held.item) { item_drop(g_held); LOG("MPVR_NO_AMMO_GRAB_0910: hand %d took a weapon: the item it gripped with it stays on the ground", h); }
                if (sec && !holster_owns(sec)) { bool holster_grant(int k); holster_grant(sec); LOG("MPVR_PAIR_DEV229: the second %d is Max's", sec); }
                if (!ammoOnly && holster_take_ground(h, sec ? sec : key, spare)) { void holster_mark_ground(int h); holster_mark_ground(h); if (!can) holster_mark_extra(h); if (zoneF == 2) { g_frontPick.hand = h; g_frontPick.key = sec ? sec : key; g_frontPick.t = now_s(); } }
                else { if (holster_extra_pair(key)) { void holster_ammo_hold(int hd, int k); holster_ammo_hold(h, key); host_haptic(30); } else host_haptic(40); { void armory_ammo_pick_snd(int); armory_ammo_pick_snd(h); }   /* DEV814 */ LOG("MPVR_AMMO_ONLY_DEV209: hand %d: the weapon Max cannot hold as well became ammo", h); }   // DEV209: no weapon in the hand: the ammo is the pickup
                ammo_after(item, before, key);
                if (!ammoOnly && can) { void holster_rounds_take_later(int, int); void gun_ammo_forget(int); gun_ammo_forget(key); if (sec) gun_ammo_forget(sec); holster_rounds_take_later(sec ? sec : key, p919); }   /* DEV919: its rounds stay in it */
                return r;
            }
        }
        return 0;   // on the ground until a hand takes it
    }
    if (!held_find(item)) {
        float ip[3]; if (!ground_item_point(item,ip)) return 0; // MPVR_ITEM_POSE_DEV184
        for (int h = 0; h < 2; h++) {
            const float dx = g_handWorld[h][0] - ip[0], dy = g_handWorld[h][1] - ip[1], dz = g_handWorld[h][2] - ip[2];
            if (!g_heldItems[h].item && g_handWorldValid[h] && gun_world_grab_requested_t(h) && holster_hand_free(h) && (g_trigReach1232[h] == item || pickup_item_contact(item,h))) {   /* DEV1106: by the trigger */   /* MPVR_ITEM_REACH_1232 */
                auto& g_held=g_heldItems[h];
                if (ground_weapon_near(h, dx * dx + dy * dy + dz * dz)) {   // MPVR_NO_AMMO_GRAB_0910: the hand reaches for the weapon, not for the ammo next to it
                    static double tl; if (now - tl > 1.0) { tl = now; LOG("MPVR_NO_AMMO_GRAB_0910: hand %d: a weapon is in reach: the ammo / item next to it is not gripped", h); }
                    continue;
                }
                LOG("MPVR_ITEM_TRIGGER_1231: hand %d took item %p (weapon id %d) by the trigger", h, item, g_lastAskId);
                gun_world_grab_consume(h);
                item_body_forget(item);   // DEV323: in the hand again
                item_body_forget(item);   /* DEV687: no more flying */ g_held.item = item; g_held.hand = h; g_held.seen = now; g_held.offT = 0.0; g_held.t0 = now; g_held.haveRel = false; g_held.obj = nullptr;
                host_haptic(30);
                LOG("MPVR_HAND_PICKUP_0910: hand %d took a weapon from the ground", h);
                break;
            }
        }
    }
    return 0;   // held back until it is behind the back
}
static void drop_diag872(const void* item, int key, int stage, int held, int par);   // DEV872 (below)
static bool dual_near878(int key, const float* p);   // DEV878 (below)
static const void* g_flat878[16]; static int g_flatN878;   // DEV878: items laid flat
static bool drop_hide873(const void* item, int key, const float* ipos);   // DEV873 (below)
static void* hk_item_render_core(void* self, bool b) {   // the held weapon is drawn in the hand, rigidly as it was grabbed
    void* r = orig_item_render(self,b);
    if (r) if (const int k872 = ground_key(self)) drop_diag872(self, k872, 0, held_find(self) != nullptr, *(void* const*)((const uint8_t*)r + 0x130) != nullptr);   // DEV872
    if (r && !held_find(self)) item_body_render(self, (uint8_t*)r);   // DEV323 / DEV324: where and as it was let go
    // Resolve ownership before any generic visible-item pickup can create another hand object.
    if(r&&!held_find(self)){
        const int key=ground_key(self);float M[12],pose[12];
        if(key){   // DEV207: a drop's item is linked and hidden even when its pose cannot be converted (parent, other room)
            const bool haveM=!*(void* const*)((const uint8_t*)r+0x130)&&ground_room_matrix(self,M);
            if(haveM)ground_transform((const float*)((const uint8_t*)r+0x58),M,pose);
            if(drop_link(self,key,haveM?pose+9:nullptr,haveM?M:nullptr)){
                game_hide_native_weapon(r);ground_forget(self);return nullptr;
            }
            if(drop_hide873(self,key,haveM?pose+9:nullptr)){game_hide_native_weapon(r);return nullptr;}   // DEV873
        }
    }
    if(r && !held_find(self) && (gun_world_grab_requested(0)||gun_world_grab_requested(1)) && !ground_key(self))
        cache_pickup_bounds(self,r);
    // MPVR_PICKUP_DEV186: the old hook waited for the engine's player-body pickup
    // query. A hand can reach a visible item before that query ever happens.
    // Use only this live item supplied by the existing native render traversal;
    // never dereference a cached item pointer or install an additional hook.
    if(g_modHandPickup>.5f && !g_panelOpen && g_isInGame && *g_isInGame &&
       !(g_isInMenu && *g_isInMenu) && now_s()-g_handWorldT<.25 &&
       r && !held_find(self) && pickup_item_in_room(self) && pickup_item_active(self)) {
        float ip[3];
        if(ground_item_point(self,ip)) for(int h=0;h<2;h++) {
            if(!g_handWorldValid[h] || !(ground_key(self) ? gun_world_grab_requested(h) : gun_world_grab_requested_t(h)) || !holster_hand_free(h) || g_renderPickupAttempt[h]==self)continue;   /* MPVR_ITEM_TRIGGER_1231: an item by the trigger, a weapon by the grip */
            float d2=0;for(int k=0;k<3;k++){float d=g_handWorld[h][k]-ip[k];d2+=d*d;}
            if(ground_key(self)?!ground_reach(self,ground_key(self),h,d2):!pickup_item_contact(self,h))continue;   /* DEV658 */
            const void* room=vr_max_room();
            if(!room || (ground_key(self)&&vr_level_blocked(room,g_handWorld[h],ip)))continue; // DEV193: ammo uses the validated surface ray above
            const uint8_t* player=player_now();if(!player)break;
            g_renderPickupAttempt[h]=self;
            LOG("MPVR_PICKUP_DEV186: live visible-item grip, hand %d, distance %.3f m; invoking existing pickup path",h,sqrtf(d2)/g_worldScale);
            hk_item_pickup(self,(void*)player);
            if(!pickup_item_in_room(self))return nullptr;
            break;
        }
    }
    if (r && !held_find(self) && g_modHandPickup > 0.5f) {   // MPVR_GROUND_GUN_0910: a weapon is drawn as the game's weapon model instead
        const uint8_t* player = player_now();
        const int key = player ? ground_key(self) : 0;
        if (key) {
            const float* local = (const float*)((const uint8_t*)r + 0x58);
            float M[12], pose[12]; bool sameRoom=false;
            // Parented props keep the engine's complete hierarchy and placement.
            // A failed room conversion must never leave a replacement at raw local coordinates.
            if (*(void* const*)((const uint8_t*)r+0x130) || !ground_room_matrix(self,M,&sameRoom)) {
                drop_diag872(self, key, 1, 0, *(void* const*)((const uint8_t*)r+0x130) != nullptr);   // DEV872
                ground_forget(self); return r;
            }
            ground_transform(local,M,pose);
            const float* o=pose;
            if (!sameRoom) { static double tl; if(now_s()-tl>2.0) { tl=now_s(); LOG("MPVR_GROUND_ROOM_DEV181: key %d room-local %.2f %.2f %.2f -> player-room %.2f %.2f %.2f",key,local[9],local[10],local[11],o[9],o[10],o[11]); } }
            if (drop_link(self, key, o + 9,M)) { game_hide_native_weapon(r);ground_forget(self); return nullptr; }   // MPVR_ENEMY_DROP_0910: its fall from the enemy's hand is drawn instead
            const float* pp = (const float*)(player + 0x34 + 0x7c);
            const float dx = o[9] - pp[0], dy = o[10] - pp[1], dz = o[11] - pp[2];
            if (dx * dx + dy * dy + dz * dz < 1600.f * g_worldScale * g_worldScale) {   /* DEV1012: was 6 m: the game's own picture flashed at that distance */
                int slot = -1; double oldest = 1e30;
                for (int i = 0; i < 48; i++) { if (g_ground[i].item == self) { slot = i; break; } if (g_ground[i].t < oldest) { oldest = g_ground[i].t; slot = i; } }
                auto& g = g_ground[slot];
                g.item = self; g.room = vr_max_room(); g.key = key; g.t = now_s();
                memcpy(g.pos, o + 9, 12);
                for (int i = 0; i < 3; i++) {   // the item's own pose (a cabinet, a shelf, the floor): holster frame = the game model with X and Z turned (hm/gen.py)
                    const float* a = o + i * 3; const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), sg = i == 1 ? 1.f : -1.f;
                    for (int k = 0; k < 3; k++) g.ax[i][k] = l > 1e-6f ? sg * a[k] / l : (i == k ? 1.f : 0.f);
                }
                bool flat878 = false;
                bool known878 = false; for (int q = 0; q < 16; q++) if (g_flat878[q] == self) known878 = true;
                if (known878 || (fabsf(g.ax[0][1]) < 0.85f && dual_near878(key, g.pos))) {   // DEV878: the second of a pair, standing as the game left it: flat on its side
                    float Z[3] = {g.ax[2][0], 0.f, g.ax[2][2]}; float zl = sqrtf(Z[0] * Z[0] + Z[2] * Z[2]); if (zl < 1e-4f) { Z[0] = g.ax[1][0]; Z[2] = g.ax[1][2]; zl = sqrtf(Z[0] * Z[0] + Z[2] * Z[2]); }
                    if (zl > 1e-4f) { Z[0] /= zl; Z[2] /= zl; const float up = g.ax[0][1] >= 0.f ? 1.f : -1.f; const float X[3] = {0.f, up, 0.f};
                        const float det = g.ax[0][0] * (g.ax[1][1] * g.ax[2][2] - g.ax[1][2] * g.ax[2][1]) - g.ax[0][1] * (g.ax[1][0] * g.ax[2][2] - g.ax[1][2] * g.ax[2][0]) + g.ax[0][2] * (g.ax[1][0] * g.ax[2][1] - g.ax[1][1] * g.ax[2][0]), sgn = det < 0.f ? -1.f : 1.f;
                        const float Y[3] = {sgn * (Z[1] * X[2] - Z[2] * X[1]), sgn * (Z[2] * X[0] - Z[0] * X[2]), sgn * (Z[0] * X[1] - Z[1] * X[0])};
                        if (!known878) { LOG("MPVR_GROUND_FLAT_DEV878: the game's %d (second of a pair) stood (side up %.2f): laid flat", key, g.ax[0][1]); }
                        memcpy(g.ax[0], X, 12); memcpy(g.ax[1], Y, 12); memcpy(g.ax[2], Z, 12); flat878 = true; if (!known878) g_flat878[g_flatN878++ & 15] = self; } }
                {   // MPVR_REST_FLAT_0910: the model's lowest point is not below the surface it lies on
                    const void* rmF = vr_max_room(); const float sF = g_worldScale;
                    const float fl = rmF && dx * dx + dy * dy + dz * dz < 64.f * sF * sF ? floor_y(rmF, g.pos[0], g.pos[1], g.pos[2], sF) : NAN;   /* DEV1012: only near */
                    if (isfinite(fl)) { const float bottom = g.pos[1] - holster_model_below(key, g.ax) * sF; if (flat878 && fabsf(bottom - fl) < 0.5f * sF) g.pos[1] += fl - bottom + 0.003f * sF; else if (bottom < fl - 0.01f * sF && fl - bottom < 0.25f * sF) g.pos[1] += fl - bottom + 0.003f * sF; }   // DEV878: laid flat: down on the floor
                }
                {   // MPVR_SHELF_DIAG_0910: what surrounds a weapon lying in the level (a shelf, a cabinet, the floor), to tell them apart
                    static struct { const void* it; double t; } ds[8];
                    const double tn = now_s(); int sl = -1; bool recent = false;
                    for (int i = 0; i < 8; i++) if (ds[i].it == self) { sl = i; recent = tn - ds[i].t < 6.0; break; }
                    if (!recent && dx * dx + dy * dy + dz * dz < 9.f * g_worldScale * g_worldScale) {
                        if (sl < 0) { double o = 1e30; for (int i = 0; i < 8; i++) if (ds[i].t < o) { o = ds[i].t; sl = i; } }
                        ds[sl].it = self; ds[sl].t = tn;
                        const void* rmD = vr_max_room(); const float sD = g_worldScale;
                        if (rmD) {
                            auto clr = [&](float ox, float oy, float oz, float L) { const float a[3] = {g.pos[0], g.pos[1] + 0.05f * sD, g.pos[2]}, b[3] = {a[0] + ox * L * sD, a[1] + oy * L * sD, a[2] + oz * L * sD}; return !vr_level_blocked(rmD, a, b); };
                            const float fD = floor_y(rmD, g.pos[0], g.pos[1], g.pos[2], sD);
                            LOG("MPVR_SHELF_DIAG_0910: weapon key %d at %.2f %.2f %.2f, barrel up %.2f; open: up(0.6 m) %d +x %d -x %d +z %d -z %d (0.5 m); surface under it %.2f m", key, g.pos[0], g.pos[1], g.pos[2], g.ax[2][1], (int)clr(0, 1, 0, 0.6f), (int)clr(1, 0, 0, 0.5f), (int)clr(-1, 0, 0, 0.5f), (int)clr(0, 0, 1, 0.5f), (int)clr(0, 0, -1, 0.5f), isfinite(fD) ? (g.pos[1] - fD) / sD : -9.f);
                        }
                    }
                }
                return nullptr;   // the game's own item object is not drawn
            }
        }
    }
    if (r && held_find(self) && g_modHandPickup > 0.5f && ground_key(self)) return nullptr;   // MPVR_EXTRA_GUN_0910: drawn in the hand as its weapon model
    auto* held=held_find(self);
    if (!r || !held) return r;
    auto& g_held=*held;
    const double now = now_s();
    if (now - g_held.seen > 1.0 || now - g_handWorldT > 0.25) { item_drop(g_held); return r; }   // walked away or no hand: back on the ground
    uint8_t* o = (uint8_t*)r;
    const float* c = g_handWorldRot[g_held.hand];   // rows right, up, forward
    const float* P = g_handWorld[g_held.hand];
    if (!g_held.haveRel || g_held.obj != o) {   // first frame in the hand: its pose relative to the hand
        if (g_held.obj && g_held.obj != o) held_release(g_held);
        g_held.item = self; g_held.obj = o;
        memcpy(g_held.saveRot, o + 0x58, 36); memcpy(g_held.savePos, o + 0x7c, 12);
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) g_held.rel[i * 3 + j] = g_held.saveRot[i * 3] * c[j * 3] + g_held.saveRot[i * 3 + 1] * c[j * 3 + 1] + g_held.saveRot[i * 3 + 2] * c[j * 3 + 2];
        for (int j = 0; j < 3; j++) g_held.relPos[j] = (g_held.savePos[0] - P[0]) * c[j * 3] + (g_held.savePos[1] - P[1]) * c[j * 3 + 1] + (g_held.savePos[2] - P[2]) * c[j * 3 + 2];
        g_held.haveRel = true;
        item_hand_cal(g_held);   // DEV325
        { const int aid = ammo_id_of(self); const int at = aid == 3 ? 20 : aid == 8 ? 21 : aid == 5 ? 22 : aid == 7 ? 23 : aid == 10 ? 25 : aid == 11 ? 26 : aid == 15 ? 27 : aid == 14 ? 28 : -1; int am_model_of(int); void armory_box_center(int, float*);
          if (at > 0 && am_model_of(at) > 0) { static const float Rf[9] = {1, 0, 0, 0, 1, 0, 0, 0, -1}; memcpy(g_held.rel, Rf, 36); float cc[3]; armory_box_center(at, cc); const float s = g_worldScale;   // DEV559: as in the menu
              g_held.relPos[0] = cc[0] * s; g_held.relPos[1] = -cc[1] * s; g_held.relPos[2] = -cc[2] * s; } }
    }
    float rot[9], pos[3];
    for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) rot[i * 3 + k] = g_held.rel[i * 3] * c[k] + g_held.rel[i * 3 + 1] * c[3 + k] + g_held.rel[i * 3 + 2] * c[6 + k];
    for (int k = 0; k < 3; k++) pos[k] = P[k] + g_held.relPos[0] * c[k] + g_held.relPos[1] * c[3 + k] + g_held.relPos[2] * c[6 + k];
    memcpy(o + 0x58, rot, 36); memcpy(o + 0x7c, pos, 12);
    if (fn_invalidate) fn_invalidate(o);
    return r;
}
// MPVR_GROUND_GUN_0910: the ground weapons into the VR models (tracking space), per eye: the inverse of hand_world.
float g_burnP[3]; double g_burnT = -100.0;   // DEV816: where a Molotov burns, since when
static struct WdPend { int key; float p[3], sp; } g_wdPend[8]; static int g_wdN;   // DEV810: landings, heard at the next draw (from where the head is)
static void wd_pend(int key, const float* p, float sp) { if (g_wdN < 8) { WdPend& w = g_wdPend[g_wdN++]; w.key = key; memcpy(w.p, p, 12); w.sp = sp; } }
static void world_to_track(const CamSave& base, const float W[3], bool dir, float out[3]) {
    float rig[3];
    for (int i = 0; i < 3; i++) rig[i] = (W[0] - (dir ? 0.f : base.pos[0])) * base.rot[i * 3] + (W[1] - (dir ? 0.f : base.pos[1])) * base.rot[i * 3 + 1] + (W[2] - (dir ? 0.f : base.pos[2])) * base.rot[i * 3 + 2];
    const float s = g_worldScale > 1e-6f ? g_worldScale : 1.f;
    const float rel[3] = {rig[0] / s - (dir ? 0.f : g_leanCorr[0]), rig[1] / s - (dir ? 0.f : g_leanCorr[1]), -(rig[2] / s - (dir ? 0.f : g_leanCorr[2]))};
    const float c = cosf(-g_refYaw), sn = sinf(-g_refYaw);
    out[0] = rel[0] * c - rel[2] * sn + (dir ? 0.f : g_refPos[0]);
    out[1] = rel[1] + (dir ? 0.f : g_refPos[1]);
    out[2] = rel[0] * sn + rel[2] * c + (dir ? 0.f : g_refPos[2]);
}
// MPVR_THROW_WORLD_0910: thrown weapons in the game world of Max's room: flight, bounces off the level, lying where they land.
const void* vr_max_room();   // game.cpp
bool vr_level_blocked(const void* room, const float from[3], const float to[3]);
static struct Thrown { float surfDy, lift; int ammoId, ammoAmt; bool on, rest, spare, drop, nativeGone; const void* item; int key; const void* room; float pos[3], vel[3], ax[3][3], w[3], track[3], tgt[3][3], settle; bool rigid; float center[3],dimensions[3],ends[2]; double trackT, t0; bool stay, level; float lwp[3]; bool hasEx; int exPend; float ex[12]; int lwKey; const void* oRoom; float oPos[3], oAx[3][3]; bool pair879; int vis880 = -1; const void* phys890 = nullptr; bool pair2_894 = false; int clip917 = -1; int var1332 = -1; } g_thrown[32];   /* MPVR_OWN_VAR_1332: its own variant (-1: by the key) */   /* DEV917: the rounds in the enemy's clip */   /* DEV894: the second of a pair, a drop of its own */   /* DEV890: the room an enemy drop really lies in */   // DEV880: the second of a pair (index of the first), no item   /* DEV831: where it came to rest */   /* DEV681: stay */   // tgt / settle: lying down flat after it stopped (settle < 0: no)

static bool drop_hide873(const void* item, int key, const float* ipos) {   // DEV873: the game's item of a drop not linked yet is not drawn next to its fall
    { const int kf = key == 1 || key == 2 ? 1 : key == 7 || key == 8 ? 7 : 0;   /* DEV898: the pair's second lies without its item: that item is not drawn */
      if (kf) for (const auto& t : g_thrown) { if (!t.on || !t.drop || t.item || !(t.vis880 >= 0 || t.pair2_894)) continue; const int tf = t.key == 1 || t.key == 2 ? 1 : t.key == 7 || t.key == 8 ? 7 : 0; if (tf != kf) continue;
        if (ipos) { const float dx = t.pos[0] - ipos[0], dy = t.pos[1] - ipos[1], dz = t.pos[2] - ipos[2]; if (dx * dx + dy * dy + dz * dz > 900.f * g_worldScale * g_worldScale) continue; }
        static const void* told898; if (told898 != item) { told898 = item; LOG("MPVR_DROP_HIDE_DEV898: the game's %d item %p is not drawn: the pair's second lies without its item", key, item); }
        return true; } }
    for (const auto& t : g_thrown) { if (!t.on || !t.drop || t.item || t.vis880 >= 0 || t.key != key || now_s() - t.t0 > 15.0) continue;
        if (ipos) { const float dx = t.pos[0] - ipos[0], dy = t.pos[1] - ipos[1], dz = t.pos[2] - ipos[2]; if (dx * dx + dy * dy + dz * dz > 16.f * g_worldScale * g_worldScale) continue; }
        static const void* told931[8]; static double tt931[8]; int k931 = -1, o931 = 0; for (int q = 0; q < 8; q++) { if (told931[q] == item) { k931 = q; break; } if (tt931[q] < tt931[o931]) o931 = q; }   /* DEV931: once per 3 s per item */
        if (k931 < 0) { k931 = o931; told931[k931] = item; tt931[k931] = -1e9; }
        if (now_s() - tt931[k931] > 3.0) { tt931[k931] = now_s(); LOG("MPVR_DROP_HIDE_DEV873: the game's item %p of the falling %d is not drawn until it is linked (%.1f s after the drop, %s)", item, key, now_s() - t.t0, ipos ? "within 4 m" : "no position"); }
        return true; }
    return false;
}
static struct { float p[3]; int fam; double t; } g_drops878[16]; static int g_dropsN878;   // DEV878: the last drops (kept after the HD is taken)
static bool dual_near878(int key, const float* p) {   // DEV878: an HD drop of the same kind (Beretta 1/2, Uzi 7/8) within 4 m or in the last 5 minutes
    const int fam = key == 1 || key == 2 ? 1 : key == 7 || key == 8 ? 7 : 0; if (!fam) return false;
    for (const auto& t : g_thrown) { if (!t.on || !t.drop) continue; const int tf = t.key == 1 || t.key == 2 ? 1 : t.key == 7 || t.key == 8 ? 7 : 0; if (tf != fam) continue;
        const float dx = t.pos[0] - p[0], dy = t.pos[1] - p[1], dz = t.pos[2] - p[2]; if (dx * dx + dy * dy + dz * dz < 16.f * g_worldScale * g_worldScale) return true; }
    for (const auto& d : g_drops878) { if (d.fam != fam || now_s() - d.t > 300.0) continue; const float dx = d.p[0] - p[0], dy = d.p[1] - p[1], dz = d.p[2] - p[2]; if (dx * dx + dy * dy + dz * dz < 16.f * g_worldScale * g_worldScale) return true; }
    return false;
}
static void drop_diag872(const void* item, int key, int stage, int held, int par) {   // DEV872: why the game's item of a fresh drop is still drawn
    static const char* kSt[5] = {"drawn by the game", "ground path: parented or no room, drawn without a link", "its address was used by an older drop: never linked", "no pending drop matched", "held"};
    const Thrown* p = nullptr; for (const auto& t : g_thrown) if (t.on && t.drop && !t.item && t.key == key && now_s() - t.t0 < 20.0) { p = &t; break; }
    if (!p || stage < 0 || stage > 4) return; static double tl[5]; const double tn = now_s(); if (tn - tl[stage] < 0.5) return; tl[stage] = tn;
    LOG("MPVR_DROP_DIAG_DEV872: item %p key %d, %.1f s after the drop: %s (held %d, parented %d)", item, key, tn - p->t0, kSt[stage], held, par);
}
static const void* g_thrownPlayer;
// DEV207: Max's room changes while a weapon lies in the old one: its frame is carried over so it is neither lost nor drawn in the wrong place.
static void thrown_rebase() {
    static auto findT = (int (*)(const void*, const void*, float*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
    const void* room = vr_max_room();
    if (!room || !findT) return;
    for (auto& t : g_thrown) {
        if (!t.on || !t.room || t.room == room) continue;
        const bool still = t.rest && (t.settle < 0.f || t.settle >= 1.f);   // DEV831: at rest: from where it came to rest, not step by step
        if (still && !t.oRoom) { t.oRoom = t.room; memcpy(t.oPos, t.pos, 12); memcpy(t.oAx, t.ax, 36);
            float M890[12]; if (t.drop && t.phys890 && t.phys890 != t.room && findT(t.room, t.phys890, M890)) {   /* DEV890: its own room is the enemy's, its place converted into it */
                auto v890 = [&](const float* v, float* o) { o[0] = v[0] * M890[0] + v[1] * M890[3] + v[2] * M890[6]; o[1] = v[0] * M890[1] + v[1] * M890[4] + v[2] * M890[7]; o[2] = v[0] * M890[2] + v[1] * M890[5] + v[2] * M890[8]; };
                v890(t.pos, t.oPos); for (int k = 0; k < 3; k++) t.oPos[k] += M890[9 + k]; for (int i = 0; i < 3; i++) v890(t.ax[i], t.oAx[i]); t.oRoom = t.phys890;
                LOG("MPVR_OWN_ROOM_DEV890: the enemy's %d lies in his room, its place %.2f %.2f %.2f there", t.key, t.oPos[0], t.oPos[1], t.oPos[2]); } }
        if (!still) t.oRoom = nullptr;
        float M[12];
        if (still && t.oRoom == room) { const float b[3] = {t.pos[0], t.pos[1], t.pos[2]}; memcpy(t.pos, t.oPos, 12); memcpy(t.ax, t.oAx, 36); t.room = room; { int gun_ce_room_index(const void*); static double tl; if (now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_ROOM_REBASE_DEV831: weapon %d back in its own room %d: %.2f %.2f %.2f (was %.2f %.2f %.2f)", t.key, gun_ce_room_index(room), t.pos[0], t.pos[1], t.pos[2], b[0], b[1], b[2]); } } continue; }
        if (still) { if (!findT(t.oRoom, room, M)) continue; memcpy(t.pos, t.oPos, 12); memcpy(t.ax, t.oAx, 36); }
        else if (!findT(t.room, room, M)) continue;
        { int gun_ce_room_index(const void*); static double tl; if (now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_ROOM_REBASE_DEV831: weapon %d %s room %d -> room %d, at %.2f %.2f %.2f, transform move %.2f %.2f %.2f", t.key, still ? "resting, from its own" : "moving, from", gun_ce_room_index(still ? t.oRoom : t.room), gun_ce_room_index(room), t.pos[0], t.pos[1], t.pos[2], M[9], M[10], M[11]); } }
        auto vec = [&](float* v) { const float o[3] = {v[0] * M[0] + v[1] * M[3] + v[2] * M[6], v[0] * M[1] + v[1] * M[4] + v[2] * M[7], v[0] * M[2] + v[1] * M[5] + v[2] * M[8]}; v[0] = o[0]; v[1] = o[1]; v[2] = o[2]; };
        vec(t.pos); for (int k = 0; k < 3; k++) t.pos[k] += M[9 + k];
        vec(t.vel); vec(t.w);
        for (auto& a : t.ax) vec(a);
        for (auto& a : t.tgt) vec(a);
        t.room = room;
        LOG("MPVR_ROOM_REBASE_DEV207: weapon %d carried over to Max's new room", t.key);
    }
}
static void* ammo_inv(int id); static int ammo_pocket(void* inv); static void ammo_set_pocket(void* inv, int n); static int ammo_item_id(const void* item);   // (below)
static void drop_credit_ammo(Thrown* t);   // DEV209 (below)
void holster_ammo_mesh(const float p[3], const float Z[3], float below, int key); void holster_marker(const float p[3], bool red); bool holster_pick_is_ammo(int key); float holster_model_lowest(int key, const float ax[3][3], float off[3]); void holster_ammo_model(const float p[3], const float X[3], const float Y[3], const float Z[3], float below);   // DEV210 (holsters.cpp)
static Thrown* thrown_slot() {   // DEV207: a free slot; all busy: the oldest enemy drop lying still makes room (its game item is then drawn as any lying weapon)
    for (auto& e : g_thrown) if (!e.on) return &e;
    Thrown* old = nullptr;
    for (auto& e : g_thrown) if (e.rest && e.drop && (!old || e.t0 < old->t0)) old = &e;
    if (old) { LOG("MPVR_THROW_SLOT_DEV207: all slots busy: the oldest lying drop (%d) is retired", old->key); *old = {}; }
    return old;
}
float g_modThrowWorld = 1.f;   // MODS > REALISTIC > THROWN WEAPONS STAY
float g_vrTimeMul = 1.f;   // the game's time multiplier (bullet time < 1), from game.cpp
static double g_thrownT; unsigned g_stereoFrame773;   // DEV773: counts the frames (set before the first eye)
static void track_to_world(const HostHand& hand, int h, const float d[3], float out[3]) {   // a tracking-space direction in the world (unit length kept)
    const Quat q = {hand.quat[0], hand.quat[1], hand.quat[2], hand.quat[3]};
    const float ax[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, -1}};
    out[0] = out[1] = out[2] = 0.f;
    for (int i = 0; i < 3; i++) {
        float a[3]; qrot(q, ax[i], a);
        const float c = d[0] * a[0] + d[1] * a[1] + d[2] * a[2];
        for (int k = 0; k < 3; k++) out[k] += c * g_handWorldRot[h][i * 3 + k];
    }
}
static float surf_default();   // DEV218 (below)
struct HeldLw970 { bool on; int key; float p[3]; }; static HeldLw970 g_heldLw[2];   /* DEV970: the level entry of the weapon in each hand */
bool gun_throw(const HostHand& hand, int hi, int key, const float p[3], const float v[3], const float X[3], const float Y[3], const float Z[3], const float w[3], bool spare) { return false; }
// MPVR_SHOT_HITS_THROWN_0910: the shot's line from the gun along the barrel; a flying weapon within 0.25 m of it is hit: it is knocked along the shot
static void thrown_axis_diag(const float R[9], const float P[3]) {}
static void drop_forget(const void* item){for(auto& t:g_thrown)if(t.on&&t.drop&&t.item==item){t.on=false;for(auto& o:g_thrown)if(o.on&&o.vis880==(int)(&t-g_thrown)){o.vis880=-1;o.t0=now_s();o.pair2_894=true;LOG("MPVR_PAIR_DROP_DEV891: the first was taken: the second stays, a drop of its own");}}   /* DEV891 */}
static void thrown_bullet_hit(const float A[3], const float B[3]) {}
static void thrown_shot_hit(const float P[3], const float d[3], float maxAlong, float impulse) {}
bool gun_thrown(int key) { for (const auto& t : g_thrown) if (t.on && !t.spare && !t.drop && t.key == key) return true; return false; }
// MPVR_DROP_CATCH_0910: an enemy's weapon caught in the air before the game's item exists: the item is picked up when it joins
double g_dropT[2] = {-10.0, -10.0};   // DEV489: when each hand last let a weapon go (holsters.cpp)
double g_thrownHandT[2] = {-10.0, -10.0};   // DEV491: when each hand last threw its weapon
static struct { int key; float pos[3]; double t; } g_caught[4];
static struct { int key, n; double t; } g_clipSet917;   /* DEV917 */
static float g_thrownZ[32][3];   // DEV477: each flying weapon's own Z (tracking space; the barrel is -Z)
bool holster_grant(int key);   // holsters.cpp
int gun_catch(const float gp[3], bool* spare, int hand) {
    if (hand >= 0 && hand < 2 && s_pull1163[hand].item) { static double tl[2]; if (now_s() - tl[hand] > 0.2) { tl[hand] = now_s(); LOG("MPVR_PULL_TRACE_1216: hand %d pulling: e %.2f, push(trigger %.2f) %d, grip %d, fresh %d, live %d, holds %d, two-hand support %d, in hand %d", hand, pull_e1163(hand, s_pull1163[hand].item), trigger_value(hand ? 5 : 4), weapon_push_gesture(hand), grip_held(hand), g_worldGrab.available(hand, now_s()), pull_live1214(hand), mpvr_hand_other_holds(hand, 4, "pull trace"), g_vrTwoHandAttached && g_vrTwoHandSupport == hand, ::gun_hand_key(hand)); } }   /* MPVR_PULL_TRACE_1216: why a pulled weapon is not caught */
    if((weapon_push_gesture(hand)&&!pull_live1214(hand))||!gun_world_grab_requested(hand))return 0;   /* MPVR_PULL_TRACE_1216: a hand closing round the weapon flying to it still takes it */
/* DEV490: DEV489 undone */ // DEV194: closed fist pushes; grip alone catches
    // the nearest thrown weapon within 0.25 m of the grip (drawn this moment), taken out of the world
    const float reach = g_vrTimeMul < 0.9f ? 0.45f : 0.35f;   /* MPVR_WEAPON_MAGNET_1163: the real reach (PULL makes it fly to the hand) */   // in bullet time (Max dodging through the air) a wider reach
    Thrown* best = nullptr; float bd = reach * reach, nearest = 1e9f; bool flying = false, bestFront = false;   /* DEV659 */
    for (auto& t : g_thrown) {
        if (!t.on || now_s() - t.trackT > 0.3) continue;   // MPVR_DROP_CATCH_0910: an enemy's falling weapon can be caught too (see below)
        const float dx = t.track[0] - gp[0], dy = t.track[1] - gp[1], dz = t.track[2] - gp[2], d = dx * dx + dy * dy + dz * dz;
        if (d < nearest) { nearest = d; flying = !t.rest; }
        bool longKey = false; if (t.key == 5 || t.key == 6 || t.key == 9 || t.key == 10 || t.key == 11) {   // DEV659: a long weapon by its grip or its front only
            longKey = true; const float* z = g_thrownZ[&t - g_thrown]; float df = 0.f; for (int k = 0; k < 3; k++) { const float e = t.track[k] - armory_front_dist(t.key) * z[k] - gp[k]; df += e * e; }
            const float rf = t.rest ? 0.15f : g_vrTimeMul < 0.9f ? 0.30f : 0.22f; /* DEV723: lying: 15 cm, as the menu; in the air as before */ if (df < (t.rest ? 0.01f : rf * rf) && df < d) { if (df < bd) { bd = df; best = &t; bestFront = true; } continue; }
            if (d >= rf * rf) { static double tf; if (d < bd && now_s() - tf > 0.5) { tf = now_s(); LOG("MPVR_FRONT_PICK_DEV659: the flying %d not taken: %.2f m from its grip, %.2f m from its front", t.key, sqrtf(d), sqrtf(df)); } continue; } }
        (void)longKey; if (d < bd) { bd = d; best = &t; bestFront = false; }
    }
    if (!best && hand >= 0 && hand < 2 && s_pull1163[hand].item) for (auto& t : g_thrown) if (t.on && s_pull1163[hand].item == &t && pull_e1163(hand, &t) >= 1.f) { best = &t; bestFront = false; LOG("MPVR_WEAPON_PULL_CATCH_1214: hand %d caught the pulled weapon key %d", hand, t.key); break; }   /* MPVR_WEAPON_PULL_CATCH_1214: it flew to the hand: the hand takes it */
    if (!best && g_weaponPull1161 > 0.f && hand >= 0 && hand < 2 && !s_pull1163[hand].item) {   /* MPVR_WEAPON_MAGNET_1163: a lying weapon within PULL flies to the hand, then it is caught */
        const float R = reach + g_weaponPull1161; Thrown* pb = nullptr; float pd = R * R; const void* rm = vr_max_room();
        for (auto& t : g_thrown) { if (!t.on || !t.rest || t.room != rm || now_s() - t.trackT > 0.3) continue; const float dx = t.track[0] - gp[0], dy = t.track[1] - gp[1], dz = t.track[2] - gp[2], d = dx * dx + dy * dy + dz * dz; if (d < pd) { pd = d; pb = &t; } }
        if (pb) { s_pull1163[hand].item = pb; s_pull1163[hand].t0 = now_s(); LOG("MPVR_WEAPON_MAGNET_1163: hand %d pulls the weapon key %d from %.2f m (game, dropped / thrown)", hand, pb->key, sqrtf(pd)); } }
    if (!best) {   // diagnostics: a grip near a flying weapon that missed it
        static double tl;
        if (flying && nearest < 1.5f * 1.5f && now_s() - tl > 0.3) { tl = now_s(); LOG("MPVR_THROW_WORLD_0910: catch missed: the flying weapon is %.2f m from the hand (reach %.2f, game time x%.2f)", sqrtf(nearest), reach, g_vrTimeMul); }
        return 0;
    }
    bool enemySpare=false;int retKey=-1;   // DEV229
    if (best->drop) {   // MPVR_DROP_CATCH_0910: the enemy's weapon becomes Max's: a real weapon with a clip
        if((best->key==2||best->key==8)&&!holster_owns(best->key-1)){LOG("MPVR_PAIR_FIRST_DEV798: %d taken as the first of the pair",best->key);best->key-=1;}   /* DEV798: K_BERETTA2, K_INGRAM2 */ const bool owns=holster_owns(best->key);enemySpare=(owns&&holster_spare_kind(best->key)&&holster_can_take(best->key)&&!holster_phys_missing(best->key))||holster_beretta_spare_ok(best->key);   // DEV267
        int holster_pocket_get(int); void holster_rounds_take(int, int); const int p0916 = holster_pocket_get(best->key);   /* DEV916 */
        if(holster_beretta_full(best->key)){LOG("MPVR_BERETTA_DEV267: four Berettas already: the enemy's pistol stays in the world");return 0;}   // DEV234
        if(!enemySpare&&holster_pick_is_ammo(best->key)){   // DEV209/210: a weapon Max cannot hold as well turns into ammo for the one he has
            if(best->item){ if(!best->nativeGone) orig_item_pickup((void*)best->item,(void*)player_now()); else drop_credit_ammo(best); }
            else { static int nc2; g_caught[nc2++ % 4] = {best->key, {best->pos[0], best->pos[1], best->pos[2]}, now_s()}; }
            if (holster_extra_pair(best->key)) { void holster_ammo_hold(int hd, int k); holster_ammo_hold(hand, best->key); host_haptic(30); } else host_haptic(40); { void armory_ammo_pick_snd(int); armory_ammo_pick_snd(hand); }   /* DEV814 */
            gun_world_grab_consume(hand); best->on=false;
            LOG("MPVR_AMMO_ONLY_DEV209: the enemy's %d turned into ammo", best->key);
            return 0;
        }
        if(const int sec=holster_pair_second(best->key)){if(holster_grant(sec)){void holster_pocket_add(int,int);holster_pocket_add(sec,-12);}retKey=sec;LOG("MPVR_PAIR_DEV229: the second %d is Max's",sec);}   // DEV229, DEV918: without the made-up 12
        if(!owns&&!holster_grant(best->key)){LOG("MPVR_PICKUP_DEV205: catch rejected key %d: native inventory/spare capacity",best->key);return 0;}
        if(!owns){void holster_pocket_add(int,int);holster_pocket_add(best->key,-12);}   /* DEV918: the made-up 12 are not the enemy's */   // he has one of this kind already: it stays to be picked up from the ground
        if (best->item) { { extern double g_gamePick1453; g_gamePick1453 = now_s(); } if (!best->nativeGone) orig_item_pickup((void*)best->item, (void*)player_now()); else if (best->ammoAmt > 0) { LOG("MPVR_NO_AUTO_AMMO_DEV1453: the caught %d: its item's %d rounds do not go into the pocket (the weapon is full)", best->key, best->ammoAmt); best->ammoAmt = 0; } }   // the game's item is already there: used up
        else { static int nc; g_caught[nc++ % 4] = {best->key, {best->pos[0], best->pos[1], best->pos[2]}, now_s()}; }
        LOG("MPVR_DROP_CATCH_0910: caught the enemy's falling %d at %.2f m (item %s)", best->key, sqrtf(bd), best->item ? "used up" : "used up when it appears");
        holster_rounds_take(best->key, p0916);   /* DEV916: its rounds stay in it */
        { void holster_piece_new926(int); holster_piece_new926(retKey > 0 ? retKey : best->key); }   /* DEV926 */
        if (best->clip917 > 0 && !g_classic936) { g_clipSet917.key = retKey > 0 ? retKey : best->key; g_clipSet917.n = best->clip917; g_clipSet917.t = now_s() + 2.0; }   /* DEV917: loaded with the enemy's clip */
    }
    LOG("MPVR_THROW_WORLD_0910: caught at %.2f m (%s)", sqrtf(bd), best->rest ? "lying" : "flying");
    gun_world_grab_consume(hand);
    best->on=false; if(spare)*spare=enemySpare||(best->spare&&!best->drop);
    { void holster_catch_var1332(int, int, int); holster_catch_var1332(hand, best->key, best->var1332); }   /* MPVR_OWN_VAR_1332 */
    { const float* z724 = g_thrownZ[best - g_thrown]; float dg724 = 0.f, df724 = 0.f; for (int k = 0; k < 3; k++) { const float a = best->track[k] - gp[k], b = a - armory_front_dist(best->key) * z724[k]; dg724 += a * a; df724 += b * b; } LOG("MPVR_PICK_DEV724: hand %d took key %d by its %s: %.0f cm from the grip, %.0f cm from the front", hand, best->key, bestFront ? "front" : "grip", sqrtf(dg724) * 100.f, sqrtf(df724) * 100.f); }
    if(hand>=0&&hand<2){g_heldLw[hand].on=best->level;g_heldLw[hand].key=best->lwKey;memcpy(g_heldLw[hand].p,best->lwp,12);}   /* DEV970 */
    if(best->level){ void gun_lw_taken(const void*); gun_lw_taken(best); }   /* DEV682 */ if(bestFront){g_frontPick.hand=hand;g_frontPick.key=retKey>0?retKey:best->key;g_frontPick.t=now_s();}   /* DEV659 */
    return retKey>0?retKey:best->key;
}
static void turn(float v[3], const float k[3], float a) {   // v about the unit axis k by a radians
    const float c = cosf(a), s = sinf(a), d = k[0] * v[0] + k[1] * v[1] + k[2] * v[2];
    const float x[3] = {k[1] * v[2] - k[2] * v[1], k[2] * v[0] - k[0] * v[2], k[0] * v[1] - k[1] * v[0]};
    for (int i = 0; i < 3; i++) v[i] = v[i] * c + x[i] * s + k[i] * d * (1.f - c);
}
bool vr_level_blocked_rooms(const void* room, const float a[3], const float b[3]);   // game.cpp (DEV298)

static float floor_y(const void* room, float x, float y, float z, float s) {   // the floor under (x, z) from 0.4 m above y to 0.6 m below (NAN: none)
    float a[3] = {x, y + 0.4f * s, z}, b[3] = {x, y - 0.6f * s, z};
    if (!vr_level_blocked(room, a, b)) return NAN;
    float lo = a[1], hi = b[1];
    for (int i = 0; i < 10; i++) { const float m[3] = {x, 0.5f * (lo + hi), z}; if (vr_level_blocked(room, a, m)) hi = m[1]; else lo = m[1]; }
    return hi;
}
// DEV213 VR PHYSICS SURFACE CALIBRATION. Thrown / dropped weapons come to rest on the engine's level collision (a ray test) with the model's lowest point
// 4 mm above it; where the visible surface differs from that collision a weapon floats. A correction (mm) is kept per spot (room + position + radius) in
// <root>/mpvr_surface_cal.txt, loaded in every build, edited only in the DEV panel (HOLSTERS > HOLSTER POSITIONS). Only the resting height of VR weapons
// changes: the level, the AI and the game's own objects are not touched.
float g_surfMm, g_surfDbg, g_groundMm = -47.f;   // DEV523: the seen floor against the collision (mm, everywhere not calibrated)
struct SurfCal { unsigned room; float x, z, r, mm; };
static SurfCal g_surf[256]; static int g_nSurf; static bool g_surfLoaded;
static struct { bool valid; unsigned room; float x, z, coll, prevMm; int idx; Thrown* t; } g_spot;
static unsigned surf_room_id(const void* room) {
    if (!room) return 0u;   // DEV255
    static auto getIdx = (int (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom12getRoomIndexEv");
    static auto getName = (const void* (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom7getNameEv");
    unsigned h = 2166136261u;
    if (getName) { const void* nm = getName(room); const char* c = nm ? *(const char* const*)((const uint8_t*)nm + 8) : nullptr; for (int i = 0; c && i < 64 && c[i]; i++) h = (h ^ (unsigned char)c[i]) * 16777619u; }
    return h ^ (getIdx ? (unsigned)getIdx(room) * 977u : 0u);
}
static void surf_path(char* p, size_t n) { snprintf(p, n, "%s/mpvr_surface_cal.txt", g_root); }
static double s_gwDirtyT = -1.0;   // DEV552: saved a second after the last change
static float g_tiltW[16];   // DEV552: each weapon's tilt in play (deg, its front up)
static float g_groundW[16]; static bool g_groundWLoaded;   // DEV545: each weapon's own lying height (mm, on top of GROUND OFFSET)
static void ground_w_io(bool save) { char p[600]; snprintf(p, sizeof p, "%s/mpvr_ground_weapon.txt", g_root);
    if (!save) { g_groundWLoaded = true; FILE* f = fopen(p, "r"); if (!f) return; char ln[128]; while (fgets(ln, sizeof ln, f)) { int k; float v, tl = 0.f; if (sscanf(ln, "%d %f %f", &k, &v, &tl) >= 2 && k >= 0 && k < 16) { g_groundW[k] = v; g_tiltW[k] = tl; } } fclose(f); return; }
    FILE* f = fopen(p, "w"); if (!f) return; for (int k = 0; k < 16; k++) if (g_groundW[k] != 0.f || g_tiltW[k] != 0.f) fprintf(f, "%d %.0f %.1f\n", k, g_groundW[k], g_tiltW[k]); fclose(f); LOG("MPVR_GROUND_WEAPON_DEV545: saved"); }
void gun_ground_autosave() { if (s_gwDirtyT > 0.0 && now_s() - s_gwDirtyT > 1.0) { s_gwDirtyT = -1.0; ground_w_io(true); } }
float* gun_ground_w() { if (!g_groundWLoaded) ground_w_io(false); return g_groundW; }   // DEV560: the menu (armory.h) uses the same table
float* gun_tilt_w() { if (!g_groundWLoaded) ground_w_io(false); return g_tiltW; }
void gun_ground_w_io(bool save) { if (!g_groundWLoaded) ground_w_io(false); ground_w_io(save); }
static void surf_load() {
    if (g_surfLoaded) return; g_surfLoaded = true;
    char p[512]; surf_path(p, sizeof p); FILE* f = fopen(p, "r"); if (!f) return;
    unsigned room; float x, z, r, mm;
    while (g_nSurf < 256 && fscanf(f, "%u %f %f %f %f", &room, &x, &z, &r, &mm) == 5) g_surf[g_nSurf++] = {room, x, z, r, mm};
    fclose(f); LOG("MPVR_SURFACE_DEV213: %d saved surface corrections loaded", g_nSurf);
}
static void surf_write() {
    char p[512]; surf_path(p, sizeof p); FILE* f = fopen(p, "w"); if (!f) return;
    for (int i = 0; i < g_nSurf; i++) fprintf(f, "%u %.3f %.3f %.3f %.1f\n", g_surf[i].room, g_surf[i].x, g_surf[i].z, g_surf[i].r, g_surf[i].mm);
    fclose(f);
}
static int surf_find(unsigned room, float x, float z) {
    int best = -1; float bd = 1e30f;
    for (int i = 0; i < g_nSurf; i++) { if (g_surf[i].room != room) continue; const float dx = g_surf[i].x - x, dz = g_surf[i].z - z, d = dx * dx + dz * dz; if (d < g_surf[i].r * g_surf[i].r && d < bd) { bd = d; best = i; } }
    return best;
}
static bool surf_live() { return g_spot.valid && g_spot.t && g_spot.t->on && g_spot.t->rest; }
void gun_surface_apply() {   // the panel value changed: the resting weapon moves at once
    if (!surf_live()) return;
    const float s = g_worldScale, want = g_surfMm * 0.001f * s;
    g_spot.t->pos[1] += want - g_spot.t->surfDy; g_spot.t->surfDy = want;
    if (g_spot.idx < 0 && g_nSurf < 256) { g_spot.idx = g_nSurf; g_surf[g_nSurf++] = {g_spot.room, g_spot.x, g_spot.z, 0.35f, 0.f}; }
    if (g_spot.idx >= 0) g_surf[g_spot.idx].mm = g_surfMm;
}
static void tilt_rows(float (*ax)[3], float deg) {   // DEV552: the rows turned so the weapon's front goes up by deg
    const float* Z = ax[2]; const float zl = sqrtf(Z[0] * Z[0] + Z[2] * Z[2]); if (zl < 1e-5f || deg == 0.f) return; const float n[3] = {-Z[2] / zl, 0.f, Z[0] / zl}, an = -deg * 0.0174533f, c = cosf(an), sn = sinf(an);
    for (int r = 0; r < 3; r++) { float* v = ax[r]; const float d = n[0] * v[0] + n[2] * v[2], cx[3] = {n[1] * v[2] - n[2] * v[1], n[2] * v[0] - n[0] * v[2], n[0] * v[1] - n[1] * v[0]}; float o[3]; for (int k = 0; k < 3; k++) o[k] = v[k] * c + cx[k] * sn + n[k] * d * (1.f - c); memcpy(v, o, 12); }
}
void gun_surface_tilt(float deg) {   // DEV552: the lying weapon's front up / down, that weapon everywhere
    if (!g_spot.valid || !g_spot.t || g_spot.t->key < 0 || g_spot.t->key >= 16 || deg == 0.f) return; if (!g_groundWLoaded) ground_w_io(false); float& w = g_tiltW[g_spot.t->key]; const float o = w; w = fmaxf(-30.f, fminf(30.f, w + deg));
    tilt_rows(g_spot.t->ax, w - o); tilt_rows(g_spot.t->tgt, w - o); s_gwDirtyT = now_s(); static double tl; if (now_s() - tl > 0.5) { tl = now_s(); LOG("MPVR_GROUND_WEAPON_DEV552: weapon %d tilt %.1f deg", g_spot.t->key, w); }
}
void gun_surface_save() { ground_w_io(true); if (g_spot.valid) { surf_write(); LOG("MPVR_SURFACE_DEV213: saved: %d corrections (spot %.2f %.2f, %.0f mm)", g_nSurf, g_spot.x, g_spot.z, g_surfMm); } }
void gun_surface_undo() { g_surfMm = g_spot.prevMm; gun_surface_apply(); }
void gun_surface_reset() {
    if (!g_spot.valid) return;
    if (g_spot.idx >= 0) { g_surf[g_spot.idx] = g_surf[--g_nSurf]; g_spot.idx = -1; }
    g_surfMm = 0.f;
    if (surf_live()) { g_spot.t->pos[1] -= g_spot.t->surfDy; g_spot.t->surfDy = 0.f; }
    surf_write();
}
bool gun_surface_active() { return g_surfDbg > 0.5f && surf_live(); }   // DEV215: markers on and a weapon lies there: the controller buttons calibrate
void gun_surface_nudge(int mm) {   // DEV545: the lying weapon's own height, everywhere
    if (!g_spot.valid || !g_spot.t || g_spot.t->key < 0 || g_spot.t->key >= 16) return; if (!g_groundWLoaded) ground_w_io(false); float& w = g_groundW[g_spot.t->key]; const float o = w; w = fminf(80.f, fmaxf(-80.f, w + (float)mm));
    const float d = (w - o) * 0.001f * g_worldScale; g_spot.t->pos[1] += d; g_spot.t->surfDy += d; g_surfMm = w; s_gwDirtyT = now_s(); LOG("MPVR_GROUND_WEAPON_DEV545: weapon %d height %.0f mm", g_spot.t->key, w); }
// DEV216: the user's own calibration shows one common offset (74 saved spots on several surfaces: median about -46 mm): every surface that is not the floor
// under Max gets the median of the saved corrections until it has a correction of its own. The floor under Max is left as it is.
static float surf_default() {
    float v[256]; int n = 0; for (int i = 0; i < g_nSurf; i++) v[n++] = g_surf[i].mm;
    if (n < 3) return 0.f;
    for (int i = 1; i < n; i++) { const float x = v[i]; int j = i - 1; while (j >= 0 && v[j] > x) { v[j + 1] = v[j]; j--; } v[j + 1] = x; }
    return v[n / 2];
}
static bool surf_on_floor(const void* room, float collY, float s) {
    const uint8_t* player = player_now(); if (!player) return false;
    const float* pp = (const float*)(player + 0x34 + 0x7c);
    const float a[3] = {pp[0], pp[1], pp[2]}, b[3] = {pp[0], pp[1] - 2.5f * s, pp[2]};
    if (!vr_level_blocked(room, a, b)) return false;
    float lo = a[1], hi = b[1];
    for (int i = 0; i < 12; i++) { const float m[3] = {pp[0], 0.5f * (lo + hi), pp[2]}; if (vr_level_blocked(room, a, m)) hi = m[1]; else lo = m[1]; }
    return fabsf(collY - hi) < 0.12f * s;
}
static void surf_rest(Thrown& t, const void* room, float s) {   // a weapon has just come to rest at t.pos
    surf_load();
    const unsigned id = surf_room_id(room); const float x = t.pos[0] / s, z = t.pos[2] / s;
    const float below = holster_model_below(t.key, t.ax) * s, coll = floor_y(room, t.pos[0], t.pos[1], t.pos[2], s);
    const int k = surf_find(id, x, z);
    float mm = k >= 0 ? g_surf[k].mm : 0.f;
    if (k < 0) mm = g_groundMm;   // DEV523
    if (!g_groundWLoaded) ground_w_io(false); if (t.key >= 0 && t.key < 16) mm += g_groundW[t.key];   // DEV545: this weapon's own: as the calibrated Beretta (was: floors 0, the rest the median)
    t.lift = 0.f; t.surfDy = mm * 0.001f * s; t.pos[1] += t.surfDy;   // DEV219: at rest the model is where the physics put it, lowered by the correction
    g_spot = {true, id, x, z, coll, mm, k, &t}; g_surfMm = mm;
    LOG("MPVR_SURFACE_DEV213: weapon %d rests: collision floor %.3f, model lowest %.3f (gap %.1f mm), saved correction %.0f mm, spot %.2f %.2f room %u", t.key, isfinite(coll) ? coll / s : -99.f, (t.pos[1] - t.surfDy - below) / s, isfinite(coll) ? (t.pos[1] - t.surfDy - below - coll) / s * 1000.f : -1.f, g_spot.prevMm, x, z, id);
    {   // DEV214: what the engine says it hit under the weapon (probe for identifying the model)
        extern bool vr_level_hit_dump(const void* room, const float from[3], const float to[3], uint8_t out[0xc0]);
        static int pfd[2] = {-1, -1}; if (pfd[0] < 0 && pipe(pfd)) pfd[0] = -2;
        auto safe = [&](const void* p, void* o, size_t n) { return pfd[0] >= 0 && write(pfd[1], p, n) == (ssize_t)n && read(pfd[0], o, n) == (ssize_t)n; };
        uint8_t lc[0xc0]; const float a[3] = {t.pos[0], t.pos[1] + 0.02f * s, t.pos[2]}, b[3] = {t.pos[0], t.pos[1] - 0.3f * s, t.pos[2]};
        if (vr_level_hit_dump(room, a, b, lc)) for (int i = 0; i < 24; i++) {
            uint64_t v; memcpy(&v, lc + i * 8, 8); if (!v) continue;
            char cls[96] = "";
            if (v > 0x1000000000ull && !(v & 7)) { uint64_t vt, ti, nm; char name[64] = {0};
                if (safe((const void*)v, &vt, 8) && vt > 0x1000000 && safe((const void*)(vt - 8), &ti, 8) && ti > 0x1000000 && safe((const void*)(ti + 8), &nm, 8) && nm > 0x1000000 && safe((const void*)nm, name, 63)) snprintf(cls, sizeof cls, "class %s", name); }
            float f0, f1; memcpy(&f0, lc + i * 8, 4); memcpy(&f1, lc + i * 8 + 4, 4);
            LOG("MPVR_SURFHIT_DEV214: w%02d %016llx  f %.3f %.3f %s", i, (unsigned long long)v, f0, f1, cls);
        }
    }
}
#include <vector>
// DEV682: weapons placed in the level with the editor
extern const char* gun_ce_level(); bool gun_ce_active(); int gun_ce_room_index(const void* room); const void* gun_ce_room_rt(int idx);
extern float g_itEdit; bool it_gone(int, int, const char*, const float*);   // DEV780
struct LevelWeapon { char level[48]; int room, key; float lift, pos[3], ax[3][3]; bool hasEx; float ex[12]; }; static std::vector<LevelWeapon> g_lw; static bool g_lwLoaded, g_lwSpawned; static double g_lwResetT;
static void lw_io(bool save) { char p[600]; snprintf(p, sizeof p, "%s/mpvr_level_weapons.txt", g_root);
    if (!save) { g_lwLoaded = true; g_lw.clear(); FILE* f = fopen(p, "r"); if (!f) return; LevelWeapon w; while (fscanf(f, "%47s %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f", w.level, &w.room, &w.key, &w.lift, &w.pos[0], &w.pos[1], &w.pos[2], &w.ax[0][0], &w.ax[0][1], &w.ax[0][2], &w.ax[1][0], &w.ax[1][1], &w.ax[1][2], &w.ax[2][0], &w.ax[2][1], &w.ax[2][2]) == 16) { float* e = w.ex; int he = 0; char rest[400]; w.hasEx = false; if (fgets(rest, sizeof rest, f) && sscanf(rest, "%d %f %f %f %f %f %f %f %f %f %f %f %f", &he, &e[0], &e[1], &e[2], &e[3], &e[4], &e[5], &e[6], &e[7], &e[8], &e[9], &e[10], &e[11]) == 13) w.hasEx = he != 0; g_lw.push_back(w); } fclose(f); LOG("MPVR_LEVEL_WEAPON_DEV682: %d weapons in the file", (int)g_lw.size()); return; }
    char tp[620]; snprintf(tp, sizeof tp, "%s.tmp", p); FILE* f = fopen(tp, "w"); if (!f) return; for (const auto& w : g_lw) { fprintf(f, "%s %d %d %.4f %.4f %.4f %.4f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f ", w.level, w.room, w.key, w.lift, w.pos[0], w.pos[1], w.pos[2], w.ax[0][0], w.ax[0][1], w.ax[0][2], w.ax[1][0], w.ax[1][1], w.ax[1][2], w.ax[2][0], w.ax[2][1], w.ax[2][2]); fprintf(f, "%d %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n", (int)w.hasEx, w.ex[0], w.ex[1], w.ex[2], w.ex[3], w.ex[4], w.ex[5], w.ex[6], w.ex[7], w.ex[8], w.ex[9], w.ex[10], w.ex[11]); } fclose(f); rename(tp, p); }
static void lw_add(Thrown& t) { if (!g_lwLoaded) lw_io(false); LevelWeapon w{}; snprintf(w.level, sizeof w.level, "%s", gun_ce_level()); w.room = gun_ce_room_index(t.room); w.key = t.key; w.lift = t.lift; memcpy(w.pos, t.pos, 12); memcpy(w.ax, t.ax, 36); w.hasEx = t.hasEx; memcpy(w.ex, t.ex, 48); g_lw.push_back(w); lw_io(true); t.level = true; t.lwKey = t.key; memcpy(t.lwp, t.pos, 12); host_haptic(40); LOG("MPVR_LEVEL_WEAPON_DEV682: %d kept in %s, room %d at %.2f %.2f %.2f", w.key, w.level, w.room, w.pos[0], w.pos[1], w.pos[2]); }
static void lw_remove(const Thrown& t) { for (size_t i = 0; i < g_lw.size(); i++) { const auto& w = g_lw[i]; float d = 0.f; for (int k = 0; k < 3; k++) d += (w.pos[k] - t.lwp[k]) * (w.pos[k] - t.lwp[k]); if (w.key == t.lwKey && d < 0.01f && !strcmp(w.level, gun_ce_level())) { g_lw.erase(g_lw.begin() + (long)i); lw_io(true); LOG("MPVR_LEVEL_WEAPON_DEV682: %d taken out of the level", t.key); return; } } }
static void lw_spawn(double now) { if (g_lwSpawned || now - g_lwResetT < 1.0 || !player_now()) return; const char* lv = gun_ce_level(); if (!lv || !*lv) return; if (!g_lwLoaded) lw_io(false); g_lwSpawned = true;
    for (const auto& w : g_lw) { if (strcmp(w.level, lv) || it_gone(0, w.key, lv, w.pos)) continue; const void* rr = gun_ce_room_rt(w.room); if (!rr) continue; Thrown* t = nullptr; for (auto& e : g_thrown) if (!e.on) { t = &e; break; } if (!t) break; *t = {}; t->on = t->drop = t->rest = t->level = true; t->key = w.key; t->room = rr; t->lift = w.lift; t->settle = -1.f; t->trackT = -1.0; t->t0 = now; memcpy(t->pos, w.pos, 12); t->lwKey = w.key; memcpy(t->lwp, w.pos, 12); memcpy(t->ax, w.ax, 36); t->hasEx = w.hasEx; memcpy(t->ex, w.ex, 48); LOG("MPVR_LEVEL_WEAPON_DEV682: %d in the level at %.2f %.2f %.2f", w.key, w.pos[0], w.pos[1], w.pos[2]); } }
// DEV892: one physics step of an enemy drop in its own room (the floor is in that room's collision); carried there and back
static bool g_own902;   /* DEV902: a step in its own room: other weapons / items are in another frame */
struct OwnRoom892 {
    Thrown* t; float B[12], Fm[12]; bool on = false;   /* DEV902: Fm Max room -> its own room */
    static void apply(Thrown* t, const float* M) {
        auto vec = [&](float* v) { const float o[3] = {v[0] * M[0] + v[1] * M[3] + v[2] * M[6], v[0] * M[1] + v[1] * M[4] + v[2] * M[7], v[0] * M[2] + v[1] * M[5] + v[2] * M[8]}; v[0] = o[0]; v[1] = o[1]; v[2] = o[2]; };
        vec(t->pos); for (int k = 0; k < 3; k++) t->pos[k] += M[9 + k]; vec(t->vel); vec(t->w); for (auto& a : t->ax) vec(a); for (auto& a : t->tgt) vec(a);
    }
    OwnRoom892(Thrown* tt, const void* room) : t(tt) {
        static auto findT = (int (*)(const void*, const void*, float*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
        if (!findT || !t->drop || !t->phys890 || t->phys890 == room) return;
        float F[12]; if (!findT(room, t->phys890, F) || !findT(t->phys890, room, B)) return;
        apply(t, F); on = true; g_own902 = true; memcpy(Fm, F, 48);
        static double tl; if (now_s() - tl > 2.0) { tl = now_s(); LOG("MPVR_OWN_ROOM_STEP_DEV892: the enemy's %d falls in its own room (at %.2f %.2f %.2f there)", t->key, t->pos[0], t->pos[1], t->pos[2]); }
    }
    ~OwnRoom892() { if (on) { apply(t, B); g_own902 = false; } }
};
static void thrown_step(double now) {
    lw_spawn(now); const uint8_t* player = player_now(); if (player != g_thrownPlayer) { for (auto& t : g_thrown) t.on = false; g_thrownPlayer = player; }
    g_thrownT = now; const void* room = vr_max_room(); const float s = g_worldScale;
    for (auto& t : g_thrown) if (t.on && !t.rest && t.room == room) {   // straight onto the floor
        const float fy = floor_y(room, t.pos[0], t.pos[1], t.pos[2], s); if (isfinite(fy)) t.pos[1] = fy + 0.02f * s;
        t.rest = true; t.settle = -1.f; for (int k = 0; k < 3; k++) t.vel[k] = t.w[k] = 0.f; if (t.stay) { t.stay = false; lw_add(t); }
    }
}
// MPVR_ENEMY_DROP_0910: an enemy's weapon falls from his hand when he dies; the game's item joins it where it lies.
const void* vr_room_of(const void* ch);   // game.cpp
static void (*orig_kill)(void*);
static struct { const void* ws; const void* root; double seen; bool meshLogged; } g_deadSets[256];
static const void* g_dropSeen[256]; static int g_dropSeenCount; // reset with the level, never leak item pointers into a reload   // the weapon sets of enemies who died (their weapon falls / lies on the ground)
static bool drop_hides_set(const void* ws) {
    if (is_player_ws(ws)) return false;
    for (auto& d : g_deadSets) if (d.ws == ws && d.root &&
        d.root == *(void* const*)((const uint8_t*)ws+0x2c8)) {d.seen=now_s();return true;} // corpse weapon must not return after 30 seconds
    return false;
}
// DEV212: the game makes the dropped weapon's own model (a rigid animated object, not Max's and not the character's) when the enemy dies, and draws
// it falling at once; it is neither the weapon set's root nor the item. The first such object that appears at the death spot is hidden.
static float g_p2R883[9], g_p2P883[3]; static double g_p2T883 = -1.0;   /* DEV883: his other hand's weapon at the death */
static int g_p2clip917 = -1;   /* DEV917: his other hand's clip */
static float g_deathPos[3]; static double g_deathT = -1e9; static int g_deathKey874; static Thrown* g_lastDrop879; static const void* g_deathRoom888;   // DEV879   // DEV874: the key of the last drop
static struct { const void* top; double until; } g_deadTops[16];
static const void* g_bulletTop911[32]; static int g_nBulletTop911;   /* DEV911: tops of the bullets' meshes */
static const char* rtti_name_212(const void* o) {
    const void* const* vt = *(const void* const* const*)o; if (!vt) return nullptr;
    const void* ti = vt[-1]; return ti ? *(const char* const*)((const char*)ti + 8) : nullptr;
}
void gun_note_new_object(const void* object) {
    const double now = now_s();
    const double timeSlow = g_vrTimeMul > 0.1f ? 1.0 / g_vrTimeMul : 10.0;   // DEV600
    if (!object || now - g_deathT > 0.8 * timeSlow) return;
    const float* wp = (const float*)((const uint8_t*)object + 0xac); const float s = g_worldScale;
    const float dx = wp[0] - g_deathPos[0], dy = wp[1] - g_deathPos[1], dz = wp[2] - g_deathPos[2];
    if (!(dx * dx + dy * dy + dz * dz < 1.3f * 1.3f * s * s)) return;
    { bool gun_near_live_bullet(const void*, float); if (gun_near_live_bullet(object, 1.0f)) { static double tl907; if (now - tl907 > 1.0) { tl907 = now; LOG("MPVR_DEADWEAPON_DEV907: %p is by a flying bullet: not hidden", object); } return; } }   /* DEV907 / DEV912: from the 4 ms cache */
    const void* top = object; bool vertex = false;
    for (int d = 0; d < 12; d++) {
        const char* n = rtti_name_212(top); if (n && strstr(n, "VertexAnimation")) vertex = true;
        const void* p = *(void* const*)((const uint8_t*)top + 0x130); if (!p) break; top = p;
    }
    const char* tn = rtti_name_212(top);
    const bool ber874 = g_deathKey874 > 0 /* DEV903: every weapon */ && !vertex && tn && strstr(tn, "ObjectAnimation") && !strstr(tn, "ObjectAnimationLODs") && dx * dx + dy * dy + dz * dz < 1.0f * s * s;   // DEV874, DEV875: within 1 m: the Beretta's second falling model
    if (!ber874 && (vertex || !tn || !strstr(tn, "ObjectAnimationLODs"))) return;
    if (ber874) LOG("MPVR_DEADWEAPON_DEV874: the %d's second falling model %p (%s) hidden too", g_deathKey874, object, tn);
    for (int i = 0; i < g_nPlayerWs; i++) {   // never Max's own weapon
        const void* root = *(void* const*)((const uint8_t*)g_playerWs[i] + 0x2c8); const void* n = object;
        for (int d = 0; root && n && d < 13; d++, n = *(void* const*)((const uint8_t*)n + 0x130)) if (n == root) return;
    }
    for (const auto& d904 : g_deadTops) if (d904.top == top && d904.until > now) return;   /* DEV904: already hidden */
    for (int i911 = 0; i911 < 32 && i911 < g_nBulletTop911; i911++) if (g_bulletTop911[i911] == top) return;   /* DEV911: a bullet's model */
    int slot = 0; double oldest = 1e30;
    for (int i = 0; i < 16; i++) { if (g_deadTops[i].top == top) { slot = i; oldest = -1; break; } if (!g_deadTops[i].top || g_deadTops[i].until < now) { slot = i; oldest = -1; } else if (g_deadTops[i].until < oldest) { oldest = g_deadTops[i].until; slot = i; } }
    { static double tD879 = -1.0; static const void* top879;   // DEV879: a second falling model at the same death: the enemy held two
      if (g_deathT != tD879) { tD879 = g_deathT; top879 = top; } else if (top != top879 && g_lastDrop879 && g_lastDrop879->on && g_lastDrop879->drop && !g_lastDrop879->pair879 && now - g_deathT < 0.4 * timeSlow && (g_lastDrop879->key == 1 || g_lastDrop879->key == 2 || g_lastDrop879->key == 7 || g_lastDrop879->key == 8)) {   /* DEV887: only Berettas / Uzis, only at the death */ g_lastDrop879->pair879 = true; LOG("MPVR_PAIR_DROP_DEV879: the enemy held two (%d): the HD falls as a pair", g_lastDrop879->key);
        for (auto& o : g_thrown) if (!o.on) { o = *g_lastDrop879; o.clip917 = g_p2clip917; o.room = g_deathRoom888; o.oRoom = nullptr; o.pair879 = false;   /* DEV888: in the enemy's room, carried over like the first */ o.vis880 = (int)(g_lastDrop879 - g_thrown); o.item = nullptr; o.rest = false; o.settle = -1.f; o.trackT = -1.0; o.t0 = now;
            for (int k = 0; k < 3; k++) { o.pos[k] = wp[k]; o.w[k] = -g_lastDrop879->w[k]; }
            if (g_p2T883 >= 0.0 && now - g_p2T883 < 1.0) { memcpy(o.pos, g_p2P883, 12); for (int i = 0; i < 3; i++) { const float* a = g_p2R883 + i * 3; const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); const float sg = i == 1 ? 1.f : -1.f; for (int k = 0; k < 3; k++) o.ax[i][k] = l > 1e-6f ? sg * a[k] / l : (i == k ? 1.f : 0.f); } LOG("MPVR_DROP_START_DEV883: the second %d falls from his other hand %.2f %.2f %.2f", o.key, o.pos[0], o.pos[1], o.pos[2]); }   /* DEV883 */
            LOG("MPVR_PAIR_DROP_DEV880: the second %d falls from the other hand %.2f %.2f %.2f (%.2f m from the first)", o.key, wp[0], wp[1], wp[2], sqrtf((wp[0] - g_lastDrop879->pos[0]) * (wp[0] - g_lastDrop879->pos[0]) + (wp[1] - g_lastDrop879->pos[1]) * (wp[1] - g_lastDrop879->pos[1]) + (wp[2] - g_lastDrop879->pos[2]) * (wp[2] - g_lastDrop879->pos[2])) / s); break; } } }
    const bool uzi877 = g_deathKey874 == 7 || g_deathKey874 == 8;   // DEV877: two Uzis, one HD: the game's second one would lie on its magazine after 12 s
    g_deadTops[slot] = {top, now + (uzi877 ? 600.0 : 12.0) * timeSlow}; if (uzi877) LOG("MPVR_DEADWEAPON_DEV877: an Uzi drop: its game model %p stays hidden 10 minutes", top);
    LOG("MPVR_DEADWEAPON_DEV212: the game's falling weapon model %p (top %p) hidden for 12 s, %.2f s after the death", object, top, now - g_deathT);
}
static const void* g_banRoots[64]; static int g_nBan;   // MPVR_BANISH_WEAPONS_DEV351
void gun_hide_character_weapons(const void* ch) {
    void* ar = arsenal_for_character && ch ? arsenal_for_character(ch) : nullptr; const uint8_t* sets = ar ? arsenal_weapon_sets(ar) : nullptr; if (!sets || is_player_ws(sets)) return;
    for (int side = 0; side < 2; side++) { const void* root = *(void* const*)(sets + side * 0x394 + 0x2c8); if (!root) continue;
        bool have = false; for (int i = 0; i < g_nBan; i++) have |= g_banRoots[i] == root; if (!have) { g_banRoots[g_nBan++ % 64] = root; if (g_nBan > 64) g_nBan = 64; LOG("MPVR_BANISH_WEAPONS_DEV351: weapon root %p hidden", root); } }
}
bool gun_hide_enemy_mesh(const void* object){
    if(!object)return false;
    const void* chain[13];int count=0;const void* node=object;
    while(node&&count<13){chain[count++]=node;node=*(void* const*)((const uint8_t*)node+0x130);}
    // Never suppress a player's current weapon, even if native object storage was reused.
    for(int i=0;i<g_nPlayerWs;i++){
        const void* root=*(void* const*)((const uint8_t*)g_playerWs[i]+0x2c8);
        for(int j=0;j<count;j++)if(root&&chain[j]==root)return false;
    }
    for(auto& d:g_deadSets)if(d.root&&now_s()-d.seen<.25){
        for(int j=0;j<count;j++)if(chain[j]==d.root){
            if(!d.meshLogged){d.meshLogged=true;LOG("MPVR_MESH_DEV205: native corpse weapon primitives suppressed root=%p",d.root);}
            return true;
        }
    }
    for(auto& d:g_deadTops)if(d.top&&now_s()<d.until)for(int j=0;j<count;j++)if(chain[j]==d.top){bool b911=false;for(int i=0;i<32&&i<g_nBulletTop911;i++)if(g_bulletTop911[i]==d.top)b911=true;if(!b911)return true;}   // DEV212, DEV911: never a bullet model
    for(int b=0;b<g_nBan;b++)for(int j=0;j<count;j++)if(chain[j]==g_banRoots[b])return true;   // DEV351
    return false;
}
static void drop_spawn(void* ch) {
    void* ar = arsenal_for_character && arsenal_active_id ? arsenal_for_character(ch) : nullptr;
    const int key = ar ? holster_ground_key(arsenal_active_id(ar)) : 0;
    const uint8_t* sets = ar ? arsenal_weapon_sets(ar) : nullptr;
    const void* room = vr_room_of(ch);
    float R[9], P[3];
    if (!key || !sets || !room || drop_hides_set(sets) /* DEV888: any room */ || !weapon_frame((void*)sets, R, P)) return; // MPVR_DROP_LIFETIME_DEV182: one fall per death/root
    float R883[9], P883[3]; memcpy(R883, R, 36); memcpy(P883, P, 12); const void* frame889 = room;   /* DEV889: the room P883 is in */   /* DEV883: the fall's start; P stays the death point (DEV212) */
    { float M883[12]; if (ground_room_matrix((const uint8_t*)ch + 0x34, M883, nullptr)) {   /* DEV883: where and as the HD was drawn in his hand */
        float loc[12], pz[12]; memcpy(loc, R, 36); memcpy(loc + 9, P, 12); ground_transform(loc, M883, pz);
        LOG("MPVR_DROP_START_DEV883: the %d falls from his hand %.2f %.2f %.2f (was %.2f %.2f %.2f)", key, pz[9], pz[10], pz[11], P[0], P[1], P[2]); memcpy(R883, pz, 36); memcpy(P883, pz + 9, 12); frame889 = vr_max_room();
        float R2[9], P2[3]; g_p2T883 = -1.0; if (weapon_frame((void*)(sets + 0x394), R2, P2)) { memcpy(loc, R2, 36); memcpy(loc + 9, P2, 12); ground_transform(loc, M883, pz); memcpy(g_p2R883, pz, 36); memcpy(g_p2P883, pz + 9, 12); g_p2T883 = now_s(); } } }
    Thrown* t = thrown_slot();
    if (!t) return;
    *t = {};
    const float s = g_worldScale;
    memcpy(t->pos, P883, 12);   /* DEV883 */
    for (int i = 0; i < 3; i++) { const float* a = R883 + i * 3; const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); const float sg = i == 1 ? 1.f : -1.f; for (int k = 0; k < 3; k++) t->ax[i][k] = l > 1e-6f ? sg * a[k] / l : (i == k ? 1.f : 0.f); }   // holster frame: X and Z turned (hm/gen.py)
    const float rx = (float)(rand() % 200 - 100) / 100.f, rz = (float)(rand() % 200 - 100) / 100.f;
    t->vel[0] = rx * 0.6f * s; t->vel[1] = 0.8f * s; t->vel[2] = rz * 0.6f * s;   // out of the opening hand
    t->w[0] = rz * 6.f; t->w[1] = 2.f; t->w[2] = -rx * 6.f; { float fx = -t->ax[2][0], fz = -t->ax[2][2]; const float fl = sqrtf(fx * fx + fz * fz); if (fl > 0.2f) { fx /= fl; fz /= fl; const float sp = 0.4f + (float)(rand() % 100) * 0.003f, tw = 3.f + (float)(rand() % 100) * 0.03f; t->vel[0] = (fx * sp + rx * 0.2f) * s; t->vel[1] = 0.5f * s; t->vel[2] = (fz * sp + rz * 0.2f) * s; t->w[0] = fz * tw + rx; t->w[1] = rz; t->w[2] = -fx * tw + rz; } float lo799[3], hi799[3]; t->rigid = holster_throw_bounds(key, lo799, hi799); if (t->rigid) { for (int a = 0; a < 3; a++) { t->center[a] = 0.5f * (lo799[a] + hi799[a]); t->dimensions[a] = hi799[a] - lo799[a]; } t->ends[0] = lo799[2]; t->ends[1] = hi799[2]; } LOG("MPVR_DROP_FALL_DEV799: key %d, rigid %d, speed %.1f %.1f %.1f, spin %.1f %.1f %.1f", key, (int)t->rigid, t->vel[0], t->vel[1], t->vel[2], t->w[0], t->w[1], t->w[2]); }   // DEV799
    { const float up889 = 2.0f * s; if (t->vel[1] < up889) { t->vel[1] = up889; static double tl889; if (now_s() - tl889 > 2.0) { tl889 = now_s(); LOG("MPVR_DROP_TOSS_DEV889: the %d flies up %.1f m/s", key, up889 / s); } } }   /* DEV889: higher, longer in the air */
    for (int side=0;side<2;side++) {
        const void* ws=sets+side*0x394;
        const void* root=*(void* const*)((const uint8_t*)ws+0x2c8);
        for (auto& d:g_deadSets) if (!d.ws || d.ws==ws) { d={ws,root,now_s(),false}; break; }
    }   // his hand weapon is not drawn any more
    t->on = t->drop = true; t->key = key; t->room = frame889; t->phys890 = room; t->clip917 = *(const int*)(sets + 0x2dc); g_p2clip917 = *(const int*)(sets + 0x394 + 0x2dc); /* DEV889, DEV890, DEV917 */ t->trackT = -1.0; t->pair879 = false; g_lastDrop879 = t; g_deathRoom888 = frame889; if (room != vr_max_room()) LOG("MPVR_DROP_ROOM_DEV888: the enemy died in another room: his %d falls there", key); /* DEV879, DEV881, DEV888 */ t->t0 = now_s();
    g_thrownPlayer = player_now();
    { extern double g_deathWindowUntil; g_deathWindowUntil = now_s() + 4.0; }   // DEV211 diagnostic
    g_deathT = now_s(); memcpy(g_deathPos, P883, 12); /* DEV889 */ g_deathKey874 = key; { auto& d878 = g_drops878[g_dropsN878++ & 15]; memcpy(d878.p, P883, 12); d878.fam = key == 1 || key == 2 ? 1 : key == 7 || key == 8 ? 7 : 0; d878.t = now_s(); }   /* DEV878 */   // DEV212, DEV874
    LOG("MPVR_ENEMY_DROP_0910: an enemy died: his %d falls from %.0f %.0f %.0f", key, P[0], P[1], P[2]);
}
static void enc_killed(void* ch);   // DEV251 (encounters.h)
static double g_dropQuietUntil;   // DEV307: set by gun_level_reset (a level is being thrown away / loaded)
static void hk_kill(void* ch) { { bool roscoe_no_kill1027(const void*); if (roscoe_no_kill1027(ch)) return; }   /* DEV1027 */
    { const float hpNow = 0.f; (void)hpNow; int gun_ce_id_of(const void*); LOG("MPVR_WHO_DIED_DEV598: enemy id %d (added > 0, original -1)", gun_ce_id_of(ch)); }
    kclog_death(ch);   /* MPVR_KCLOG_DEV1055 */
    enc_killed(ch);
    if (now_s() < g_dropQuietUntil || (g_isInMenu && *g_isInMenu)) { static double told; if (now_s() - told > 2.0) { told = now_s(); LOG("MPVR_DROP_GUARD_DEV307: a death during a level change or in the menu: no weapon falls"); } }
    else if (g_modGroundGun > 0.5f && ch && (const void*)ch != (const void*)player_now()) drop_spawn(ch);
    orig_kill(ch);
    rag1599_kill(ch);   /* MPVR_RAGDOLL_DEV1599 */
}
static bool drop_managed(const void* item){for(const auto& t:g_thrown)if(t.on&&t.drop&&t.item==item)return true;return false;}
static bool ground_untransform(const float M[12],const float world[12],float out[12]){
    float c[3][3];
    for(int i=0;i<3;i++){const float* a=M+((i+1)%3)*3;const float* b=M+((i+2)%3)*3;c[i][0]=a[1]*b[2]-a[2]*b[1];c[i][1]=a[2]*b[0]-a[0]*b[2];c[i][2]=a[0]*b[1]-a[1]*b[0];}
    const float det=M[0]*c[0][0]+M[1]*c[0][1]+M[2]*c[0][2];if(!isfinite(det)||fabsf(det)<1.e-6f)return false;
    for(int row=0;row<4;row++)for(int i=0;i<3;i++){
        float value=0;for(int k=0;k<3;k++)value+=(world[row*3+k]-(row==3?M[9+k]:0.f))*c[i][k];
        out[row*3+i]=value/det;if(!isfinite(out[row*3+i]))return false;
    }return true;
}
static void drop_credit_ammo(Thrown* t) {   // DEV209: the ammo of the weapon's item, into the pocket
    if (t->ammoAmt <= 0) return;
    void* inv = ammo_inv(t->ammoId); const int p = ammo_pocket(inv);
    if (p >= 0) { ammo_set_pocket(inv, p + t->ammoAmt); LOG("MPVR_AMMO_ONLY_DEV209: %d rounds into the pocket (%d -> %d)", t->ammoAmt, p, p + t->ammoAmt); }
    t->ammoAmt = 0;
}
static void drop_consume_native(Thrown* e) {   // DEV208: the game's weapon item of an enemy drop is gone for good: no second object can be drawn, hit or taken
    static auto removeItem = (uintptr_t (*)(void*))dlsym(g_lib, "_ZN11X_LevelItem6removeEv");
    const void* item = e->item;
    if (!item || e->nativeGone || !removeItem) return;
    if (holster_owns(e->key)) {   // DEV209: Max has this weapon: the item is only ammo for it; the rounds are kept until the weapon is grabbed
        extern double g_pickupQuietUntil; g_pickupQuietUntil = now_s() + 0.6;
        const int id = ammo_item_id(item); void* inv = ammo_inv(id); const int before = ammo_pocket(inv);
        { extern double g_gamePick1453; g_gamePick1453 = now_s(); } orig_item_pickup((void*)item, (void*)player_now());
        const int after = ammo_pocket(inv);
        if (before >= 0 && after > before) { e->ammoId = id; e->ammoAmt = after - before; ammo_set_pocket(inv, before); }
    }
    if (pickup_item_in_room(item)) removeItem((void*)item);                          // a new weapon: the ammo comes with the weapon when it is taken
    e->nativeGone = !pickup_item_in_room(item);
    LOG("MPVR_DROP_DEV208: the game's item of the falling %d %s", e->key, e->nativeGone ? "replaced (ammo / removed)" : "could not be removed");
}
static struct { const void* it; double first, last; } g_itemFirst[64];   // DEV207: when each native item was first drawn (a fresh drop's item appears after the death)
static double drop_item_first(const void* item) {
    const double now = now_s(); int slot = 0; double oldest = 1e30;
    for (int i = 0; i < 64; i++) { if (g_itemFirst[i].it == item) { slot = i; break; } if (g_itemFirst[i].last < oldest) { oldest = g_itemFirst[i].last; slot = i; } }
    auto& f = g_itemFirst[slot];
    if (f.it != item || now - f.last > 5.0) { f.it = item; f.first = now; }   // out of sight for 5 s: a reused address counts as new
    f.last = now; return f.first;
}
static bool drop_link(const void* item, int key, const float* ipos,const float roomToPlayer[12]) {   // true: the item is not drawn (its fall is, or it was just moved)
    thrown_rebase();
    Thrown* e = nullptr;
    for (auto& t : g_thrown) if (t.on && t.drop && t.item == item) { e = &t; break; }
    if (!e) {
        const double first = drop_item_first(item);
        bool caught899 = false; for (const auto& c : g_caught) if (c.key && now_s() - c.t <= 60.0 && (c.key == key || (((c.key == 1 || c.key == 2) && (key == 1 || key == 2)) || ((c.key == 7 || c.key == 8) && (key == 7 || key == 8))))) caught899 = true;   /* DEV899: a caught one waits for this kind's item */
        if (!caught899) for (int i=0;i<g_dropSeenCount;i++) if (g_dropSeen[i]==item) { drop_diag872(item, key, 2, 0, 0); return false; }
        for (auto& c : g_caught) {   // MPVR_DROP_CATCH_0910: the game's item of a weapon already caught in the air: used up
            const bool fam895 = ((c.key == 1 || c.key == 2) && (key == 1 || key == 2)) || ((c.key == 7 || c.key == 8) && (key == 7 || key == 8));   /* DEV895: the item of its kind */
            if (!ipos || !c.key || (c.key != key && !fam895) || now_s() - c.t > 60.0) continue;   /* DEV914: 60 s */
            const float dx = c.pos[0] - ipos[0], dy = c.pos[1] - ipos[1], dz = c.pos[2] - ipos[2];
            if (dx * dx + dy * dy + dz * dz > 900.f /* DEV914: 30 m for every kind */ * g_worldScale * g_worldScale) continue;   /* DEV897: the pair's item within 30 m */
            if(g_dropSeenCount<256)g_dropSeen[g_dropSeenCount++]=item; // DEV201: consumed match only, never blacklist an unmatched render
            { int holster_pocket_get(int); void holster_rounds_take(int, int); const int ck916 = c.key, cp916 = holster_pocket_get(ck916); c.key = 0; { extern double g_gamePick1453; g_gamePick1453 = now_s(); } orig_item_pickup((void*)item, (void*)player_now()); holster_rounds_take(ck916, cp916); }   /* DEV916 */
            LOG("MPVR_DROP_CATCH_0910: the game's item of the caught %d appeared and was used up", key);
            return true;
        }
        float bd = 4.f * g_worldScale; bd *= bd;
        const char* how = "distance";
        if (ipos) for (auto& t : g_thrown) {
            const bool fam894 = t.pair2_894 && (((t.key == 1 || t.key == 2) && (key == 1 || key == 2)) || ((t.key == 7 || t.key == 8) && (key == 7 || key == 8)));   /* DEV894 */
            if (!t.on || !t.drop || t.item || t.vis880 >= 0 || (t.key != key && !fam894)) continue;
            if (fam894) { bd = -1.f; e = &t; how = "the pair's second"; break; }
            const float dx = t.pos[0] - ipos[0], dy = t.pos[1] - ipos[1], dz = t.pos[2] - ipos[2], d = dx * dx + dy * dy + dz * dz;
            if (d < bd) { bd = d; e = &t; }
        }
        if (!e) {   // DEV207: the item of a fresh drop is the first weapon item of its kind drawn after the death (no room / distance / parent dependence)
            how = "appearance"; float best = 1e30f; double bestT = 1e30;
            for (auto& t : g_thrown) {
                if (!t.on || !t.drop || t.item || t.vis880 >= 0 || t.key != key || t.pair2_894 || now_s() - t.t0 > 40.0 || first < t.t0 - 0.1) continue;   /* DEV894: a pair's second is linked above */
                float d2 = 0.f;
                if (ipos) { const float dx = t.pos[0] - ipos[0], dy = t.pos[1] - ipos[1], dz = t.pos[2] - ipos[2]; d2 = dx * dx + dy * dy + dz * dz; if (d2 > 400.f * g_worldScale * g_worldScale) continue; }
                if (d2 < best || (d2 == best && t.t0 < bestT)) { best = d2; bestT = t.t0; e = &t; }
            }
            bd = best < 1e29f ? best : 0.f;
        }
        if (!e) {
            static const void* logged[32]; static int nl; bool seen = false; for (int i = 0; i < 32; i++) seen |= logged[i] == item;
            if (!seen) for (auto& t : g_thrown) if (t.on && t.drop && !t.item && t.key == key) {
                logged[nl++ % 32] = item;
                LOG("MPVR_DROP_DEV207: item %p key %d not linked to the pending drop (age %.1f s, item first drawn %.1f s after it)", item, key, now_s() - t.t0, first - t.t0);
                break;
            }
            drop_diag872(item, key, 3, 0, ipos ? 0 : 1); return false;
        }
        if (e->pair2_894) { LOG("MPVR_PAIR_LINK_DEV894: the pair's second %d takes the game's %d item where it lies", e->key, key); e->key = key; e->pair2_894 = false; if (bd < 0.f) bd = 0.f; }
        e->item = item;
        if(g_dropSeenCount<256)g_dropSeen[g_dropSeenCount++]=item; // DEV201: retry until a real fall is matched
        drop_consume_native(e);
        LOG("MPVR_ENEMY_DROP_0910: the game's item joined the falling %d after %.1f s (%.1f m apart, by %s)", key, now_s() - e->t0, sqrtf(bd) / g_worldScale, how);
    }
    if (e->nativeGone || !e->rest) return true;   // item removed, or still falling
    static auto getT = (const float* (*)(const void*))dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase12getTransformEv");
    if (float* T = getT ? (float*)getT(item) : nullptr) {   // the item now lies where and as its weapon fell (rows: the holster frame turned back)
        float world[12],local[12];
        for(int i=0;i<3;i++){const float l=sqrtf(T[i*3]*T[i*3]+T[i*3+1]*T[i*3+1]+T[i*3+2]*T[i*3+2]),sg=i==1?1.f:-1.f;for(int k=0;k<3;k++)world[i*3+k]=sg*e->ax[i][k]*l;}
        memcpy(world+9,e->pos,12);
        if(!roomToPlayer||!ground_untransform(roomToPlayer,world,local))return true;
        memcpy(T,local,48); // native transform stays in its own room, never player-room coordinates
    }
    // getTransform above is the verified native item transform; no raw cross-room position overwrite.
    // DEV200: never hand the visible weapon back to the still-animating native item.
    // Keep its validated native pickup transform synchronized, and hide only its render.
    // drop_forget retires this model after a verified successful pickup.
    return true;
}
#include "level_editor_stub.h"
// DEV248: painkillers (weapon id 16), grenades (12) and Molotovs (13), on the ground or in a hand, are drawn as real 3D models (holsters.cpp); the game flat item picture is not drawn.
// The item itself stays the game own object: the existing hand pick-up (grip, hold, collect at the body) is unchanged and works on it.
void holster_small_model(int kind, const float p[3], const float X[3], const float Y[3], const float Z[3]);
float g_pkHandOff[3], g_pkHandRot[3];
float g_itemEdit; static float g_itemHandOff[2][3], g_ammoHandOff[32][3]; static bool g_ammoHandSet[32], g_itemCalLoaded;   // DEV325: grenade / Molotov, ammo types (m, hand right / up / forward)
static float* item_small_off(int kind) { return kind == 1 ? g_pkHandOff : g_itemHandOff[kind - 2]; }
static void item_cal_load() {
    if (g_itemCalLoaded) return; g_itemCalLoaded = true;
    char p[600]; snprintf(p, sizeof p, "%s/mpvr_item_hand.txt", g_root); FILE* f = fopen(p, "r"); if (!f) return;
    char l[96]; int v = 0; if (fgets(l, sizeof l, f)) sscanf(l, "MPVR_ITEM_HAND %d", &v);
    if (v == 1) while (fgets(l, sizeof l, f)) { int k; float o[3]; if (sscanf(l, "%d %f %f %f", &k, &o[0], &o[1], &o[2]) != 4) continue;
        if (k >= 1 && k <= 3) memcpy(item_small_off(k), o, 12); else if (k >= 100 && k < 132) { memcpy(g_ammoHandOff[k - 100], o, 12); g_ammoHandSet[k - 100] = true; } }
    fclose(f); LOG("MPVR_ITEM_HAND_DEV325: hand offsets loaded");
}
void gun_item_cal_save() {
    item_cal_load();
    char p[600]; snprintf(p, sizeof p, "%s/mpvr_item_hand.txt", g_root); FILE* f = fopen(p, "w"); if (!f) return;
    fprintf(f, "MPVR_ITEM_HAND 1\n");
    for (int k = 1; k <= 3; k++) { const float* o = item_small_off(k); fprintf(f, "%d %.4f %.4f %.4f\n", k, o[0], o[1], o[2]); }
    for (int i = 0; i < 32; i++) if (g_ammoHandSet[i]) fprintf(f, "%d %.4f %.4f %.4f\n", 100 + i, g_ammoHandOff[i][0], g_ammoHandOff[i][1], g_ammoHandOff[i][2]);
    fclose(f);
}   // DEV253: PAINKILLER IN HAND calibration (HOLSTER POSITIONS page): m along the hand right / up / forward, degrees pitch / yaw / roll
static struct { const void* item; const void* room; int kind; float pos[3]; double t; float ax[3][3]; bool hasAx; } g_small[48];   // DEV324: was 16
int am_model_of(int); float armory_am_size(int t);   /* DEV661 */ static int small_kind(const void* item) {
    const uint8_t* sh = nullptr; if (!item) return 0; memcpy(&sh, (const uint8_t*)item + 0x1f4, sizeof sh); if (!sh) return 0;
    const int id = *(const int*)(sh + 0x6c);
    return id == 16 ? 1 : id == 12 ? 2 : id == 13 ? 3 : 0;
}
// DEV254: ammo items seen (while the radius editor is on): their radius is drawn as rings; the item nearest to a hand is the one A / B change.
static struct { const void* item; const void* room; int id; float pos[3]; double t; } g_ammoSeen[16];
static int g_ammoSel = -1;
static void ammo_note(const void* item) {
    if (g_ammoEdit < 0.5f) return; const int id = ammo_id_of(item); if (id < 0) return;
    float p[3]; if (!ground_item_point(item, p)) return;
    int slot = -1; double oldest = 1e30;
    for (int i = 0; i < 16; i++) { if (g_ammoSeen[i].item == item) { slot = i; break; } if (g_ammoSeen[i].t < oldest) { oldest = g_ammoSeen[i].t; slot = i; } }
    auto& a = g_ammoSeen[slot]; a.item = item; a.room = vr_max_room(); a.id = id; a.t = now_s(); memcpy(a.pos, p, 12);
}
static void ammo_frame(const CamSave& base) {
    g_ammoSel = -1; if (g_ammoEdit < 0.5f || g_panelOpen || !(g_isInGame && *g_isInGame)) return;
    const void* room = vr_max_room(); if (!room) return; const double now = now_s(); const float s = g_worldScale; float bd = 0.6f * 0.6f * s * s; int best = -1;
    for (int i = 0; i < 16; i++) {
        const auto& a = g_ammoSeen[i]; if (!a.item || a.room != room || now - a.t > 0.3) continue;
        for (int h = 0; h < 2; h++) { if (!g_handWorldValid[h]) continue; float d2 = 0; for (int k = 0; k < 3; k++) { const float d = g_handWorld[h][k] - a.pos[k]; d2 += d * d; } if (d2 < bd) { bd = d2; best = i; } }
    }
    if (best >= 0) g_ammoSel = g_ammoSeen[best].id;
    for (int i = 0; i < 16; i++) {
        const auto& a = g_ammoSeen[i]; if (!a.item || a.room != room || now - a.t > 0.3) continue;
        const float R = (g_ammoRadCm[a.id] > 0.f ? g_ammoRadCm[a.id] : 6.f) * 0.01f * s; const bool sel = i == best;
        for (int k = 0; k < 10; k++) for (int pl = 0; pl < 2; pl++) {
            const float an = 6.2831853f * k / 10.f, c = cosf(an) * R, sn = sinf(an) * R; const float w[3] = {a.pos[0] + c, a.pos[1] + (pl ? sn : 0.f), a.pos[2] + (pl ? 0.f : sn)};
            float t[3]; world_to_track(base, w, false, t); holster_marker(t, sel);
        }
    }
}
bool gun_ammo_edit_active() { return g_ammoEdit > 0.5f && g_isInGame && *g_isInGame; }
void gun_ammo_save() { ammo_rad_save(); }
void gun_ammo_button(int dir) {   // +1 / -1: the radius of the ammo type nearest to a hand, 0.5 cm
    ammo_rad_load(); if (g_ammoSel < 0) { host_haptic(40); return; }
    float& r = g_ammoRadCm[g_ammoSel]; if (r <= 0.f) r = 6.f; r = fminf(30.f, fmaxf(1.f, r + dir * 0.5f)); host_haptic(6);
    static double lt; const double now = now_s(); if (now - lt > 0.3) { lt = now; LOG("MPVR_AMMO_RADIUS_DEV254: ammo type %d grab radius %.1f cm", g_ammoSel, r); }
    ammo_rad_save();
}
   // DEV497: ammo pickups with a custom model
float g_amFr[24][21]; int g_amNFr;   /* DEV498: + held, the game mesh box */   // their frames this eye (tracking space) + the armory type, drawn by armory.h
static void* am_item_replace(void* self, void* r) {
    if (!r || !self) return r; int am_model_of(int t);
    const uint8_t* shared = nullptr; memcpy(&shared, (const uint8_t*)self + 0x1f4, sizeof shared); if (!shared || shared[0x70] || !shared[0x71]) return r;
    int id; memcpy(&id, shared + 0x6c, 4);
    const int at = id == 3 ? 20 : id == 8 ? 21 : id == 5 ? 22 : id == 7 ? 23 : id == 10 ? 25 : id == 11 ? 26 : id == 15 ? 27 : id == 14 ? 28 : -1;
    if (at < 0 || am_model_of(at) <= 0 || *(void* const*)((const uint8_t*)r + 0x130)) return r;
    float M[12], pose[12]; if (!ground_room_matrix(self, M)) return r; ground_transform((const float*)((const uint8_t*)r + 0x58), M, pose);
    int slot = -1; double oldest = 1e30; for (int i = 0; i < 24; i++) { if (g_amIt[i].item == self) { slot = i; break; } if (g_amIt[i].t < oldest) { oldest = g_amIt[i].t; slot = i; } }
    unsigned mpvr_frame(); if (g_amIt[slot].item == self && g_amIt[slot].held && g_amIt[slot].fr == mpvr_frame() && held_find(self)) { g_amIt[slot].t = now_s(); return nullptr; }   // DEV559: one pose for both eyes
    auto& e = g_amIt[slot]; e.item = self; e.room = vr_max_room(); e.type = at; e.t = now_s(); memcpy(e.pos, pose + 9, 12); e.held = held_find(self) != nullptr; e.fr = mpvr_frame();
    const int ehand = e.held ? held_find(self)->hand : -1;
    if (const auto* bx = ammo_mesh_bounds::find(id)) { e.lo[0] = -bx->hi[0]; e.lo[1] = bx->lo[1]; e.lo[2] = -bx->hi[2]; e.hi[0] = -bx->lo[0]; e.hi[1] = bx->hi[1]; e.hi[2] = -bx->lo[2]; } else { e.lo[0] = 1.f; e.hi[0] = -1.f; }   // DEV498: in the holster frame
    for (int i = 0; i < 3; i++) { const float* a = pose + i * 3; const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), sg = i == 1 ? 1.f : -1.f; for (int k = 0; k < 3; k++) e.ax[i][k] = l > 1e-6f ? a[k] * sg / l : 0.f; }   // the holster frame (as the house's models)
    if (ehand >= 0 && ehand < 2 && g_handWorldValid[ehand]) { void itemgrip_xform(int, int, const float*, const float*, const float*, const float*, float, float*, float (*)[3]); const float* R = g_handWorldRot[ehand];   // DEV504: in the palm (world: right, up, back)
        const float HX[3] = {R[0], R[1], R[2]}, HY[3] = {R[3], R[4], R[5]}, HZ[3] = {-R[6], -R[7], -R[8]}; itemgrip_xform(at, ehand, g_handWorld[ehand], HX, HY, HZ, g_worldScale, e.pos, e.ax); }
    static bool told[33]; if (!told[at]) { told[at] = true; LOG("MPVR_AMMO_MODELS_DEV497: game ammo id %d (type %d) drawn with its custom model", id, at); }
    return nullptr;
}
static void* hk_item_render_in(void* self, bool b);
static void* hk_item_render(void* self, bool b) { if (gren_dead(self)) return nullptr; return am_item_replace(self, hk_item_render_in(self, b)); }   // DEV497
template <class G> static void small_held_place(G& g, int kind, int h, float s) { float pos[3];   /* DEV1012 */
        const float* R = g_handWorldRot[h];   // rows: right, up, forward
        for (int k = 0; k < 3; k++) pos[k] = g_handWorld[h][k] - s * (0.015f * R[3 + k] + 0.06f * R[6 + k]);
        if (kind == 1) {   // DEV253: the painkillers in the hand: calibrated place (m, hand frame) and turn (degrees); saved with the settings
            for (int k = 0; k < 3; k++) pos[k] += s * (g_pkHandOff[0] * R[k] + g_pkHandOff[1] * R[3 + k] + g_pkHandOff[2] * R[6 + k]);
            const float ax = g_pkHandRot[0] * 0.0174533f, ay = g_pkHandRot[1] * 0.0174533f, az = g_pkHandRot[2] * 0.0174533f;
            const float cx = cosf(ax), sx = sinf(ax), cy = cosf(ay), sy = sinf(ay), cz = cosf(az), sz = sinf(az);
            for (int i = 0; i < 3; i++) {   // the model axis i in the hand frame: Rz, then Rx, then Ry
                float v[3] = {i == 0 ? 1.f : 0.f, i == 1 ? 1.f : 0.f, i == 2 ? 1.f : 0.f};
                float t0 = v[0] * cz - v[1] * sz, t1 = v[0] * sz + v[1] * cz; v[0] = t0; v[1] = t1;
                t1 = v[1] * cx - v[2] * sx; float t2 = v[1] * sx + v[2] * cx; v[1] = t1; v[2] = t2;
                t0 = v[0] * cy + v[2] * sy; t2 = -v[0] * sy + v[2] * cy; v[0] = t0; v[2] = t2;
                for (int k = 0; k < 3; k++) g.ax[i][k] = v[0] * R[k] + v[1] * R[3 + k] + v[2] * R[6 + k];
            }
            g.hasAx = true;
        } else { const float* o = g_itemHandOff[kind - 2]; for (int k = 0; k < 3; k++) pos[k] += s * (o[0] * R[k] + o[1] * R[3 + k] + o[2] * R[6 + k]); g.hasAx = false; }   // DEV325
        memcpy(g.pos, pos, 12);
}
static void* hk_item_render_in(void* self, bool b) {
    void* r = hk_item_render_core(self, b);
    ammo_note(self);
    if (g_modHandPickup > 0.5f && !g_panelOpen && g_isInGame && *g_isInGame && !ground_key(self) && !held_find(self) && pickup_item_in_room(self)) {   /* MPVR_ITEM_REACH_1232 */   /* MPVR_ITEM_FAR_1232: also not yet active */
        float ip[3]; const uint8_t* pl = player_now();
        if (pl && now_s() - g_handWorldT < .25 && ground_item_point(self, ip)) for (int h = 0; h < 2; h++) {
            if (g_handWorldValid[h] && !g_heldItems[h].item && trigger_value(h ? 5 : 4) > 0.6f) { static double tl[2]; float d2 = 0.f; for (int k = 0; k < 3; k++) { const float d = g_handWorld[h][k] - ip[k]; d2 += d * d; }
                if (d2 < 0.40f * 0.40f * g_worldScale * g_worldScale && now_s() - tl[h] > 0.5) { tl[h] = now_s(); LOG("MPVR_ITEM_RAW_TRIGGER_1233: hand %d trigger, item %p %.0f cm: fresh %d, hand free %d", h, self, sqrtf(d2) / g_worldScale * 100.f, (int)gun_world_grab_requested_t(h), (int)holster_hand_free(h)); } }
            if (!g_handWorldValid[h] || g_heldItems[h].item || !gun_world_grab_requested_t(h) || !holster_hand_free(h)) continue;
            float d2 = 0.f; for (int k = 0; k < 3; k++) { const float d = g_handWorld[h][k] - ip[k]; d2 += d * d; } const float rr = 0.22f * g_worldScale;
            if (d2 > rr * rr) continue;
            g_trigReach1232[h] = self; LOG("MPVR_ITEM_REACH_1232: hand %d trigger %.0f cm from item %p: taking it", h, sqrtf(d2) / g_worldScale * 100.f, self);
            hk_item_pickup(self, (void*)pl); g_trigReach1232[h] = nullptr;
            if (!pickup_item_in_room(self)) return nullptr;
            break; } }
    if (g_modHandPickup > 0.5f && held_find(self) && !small_kind(self)) { const uint8_t* pl = player_now();   /* MPVR_ITEM_RAW_TRIGGER_1233: a held ammo item: its let-go every frame */
        if (pl) { hk_item_pickup(self, (void*)pl); if (!pickup_item_in_room(self)) { LOG("MPVR_ITEM_RAW_TRIGGER_1233: item %p collected", self); return nullptr; } } }
    if (g_modGroundGun < 0.5f || g_modHandPickup < 0.5f) return r;
    const int kind = small_kind(self); if (!kind) return r;
    const uint8_t* player = player_now(); if (!player || !pickup_item_in_room(self)) return r;   /* MPVR_ITEM_FAR_1232: not only when active (= Max next to it) */
    { static const void* seen[32]; static int ns; bool k = false; for (int i = 0; i < ns; i++) k |= seen[i] == self; if (!k) { seen[ns++ % 32] = self; ns %= 32; LOG("MPVR_ITEM_FAR_1232: item %p kind %d drawn with its model (active now %d)", self, kind, (int)pickup_item_active(self)); } }
    const float s = g_worldScale; const double now = now_s(); float pos[3];
    if (auto* held = held_find(self)) {   // in a hand: drawn at the grip; the existing pick-up logic runs every frame (let go at the body = collected, elsewhere = back on the ground)
        item_cal_load();   // DEV325
        const int h = held->hand; const bool ok = g_handWorldValid[h] && now - g_handWorldT < 0.25;
        hk_item_pickup(self, (void*)player);
        if (!pickup_item_in_room(self)) return nullptr;   // collected
        held = held_find(self); if (!held || !ok) goto lying;
        int slot = -1; double oldest = 1e30;
        for (int i = 0; i < 48; i++) { if (g_small[i].item == self) { slot = i; break; } if (g_small[i].t < oldest) { oldest = g_small[i].t; slot = i; } }
        auto& g = g_small[slot]; g.item = self; g.room = vr_max_room(); g.kind = kind; g.t = now;
        small_held_place(g, kind, h, s);
        return nullptr;
    }
lying:
    if (!ground_item_point(self, pos)) {   // DEV326: no room transform this frame: the last 3D model stays, never the flat picture
        for (auto& e : g_small) if (e.item == self && now - e.t < 1.0) { e.t = now; static double tl; if (now - tl > 2.0) { tl = now; LOG("MPVR_SMALL_STEADY_DEV326: item %p: no room transform, last model kept", self); } return nullptr; }
        return r;
    }
    if (player) { const float* pp = (const float*)(player + 0x34 + 0x7c); const float dx = pos[0] - pp[0], dy = pos[1] - pp[1], dz = pos[2] - pp[2]; if (dx * dx + dy * dy + dz * dz > 1600.f * s * s) return r; }   // DEV324: the 3D model at any sight distance (was 6 m)
    int slot = -1; double oldest = 1e30;
    for (int i = 0; i < 48; i++) { if (g_small[i].item == self) { slot = i; break; } if (g_small[i].t < oldest) { oldest = g_small[i].t; slot = i; } }
    auto& g = g_small[slot];
    if (g.item != self) LOG("MPVR_REAL_ITEM_DEV248: item %p drawn as the %s model (native picture %s)", self, kind == 1 ? "painkillers" : kind == 2 ? "grenade" : "Molotov", r ? "hidden" : "none");
    g.item = self; g.room = vr_max_room(); g.kind = kind; g.t = now; memcpy(g.pos, pos, 12); g.hasAx = item_body_axes(self, g.ax);   // DEV324
    {   // lying: the lowest point of the model does not go below the surface under it
        const float fl = g.room ? floor_y(g.room, g.pos[0], g.pos[1], g.pos[2], s) : NAN, below = (kind == 3 ? 0.14f : kind == 2 ? (am_model_of(31) > 0 ? 0.075f * fmaxf(0.1f, armory_am_size(31) * 0.01f) : 0.05f) : 0.045f) * s;
        if (!item_body_pose(self, nullptr) && isfinite(fl) && g.pos[1] - below < fl - 0.01f * s && fl - (g.pos[1] - below) < 0.25f * s) g.pos[1] = fl + below + 0.003f * s;
    }
    return nullptr;   // the game own picture is not drawn
}
static void small_emit(const CamSave& base) {
    const void* room = vr_max_room(); if (!room) return; const double now = now_s();
    {   // DEV326: Max walked into another room: the kept models are carried over (as thrown weapons are, DEV207)
        static auto findT = (int (*)(const void*, const void*, float*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
        for (auto& e : g_small) {
            if (!e.item || !e.room || e.room == room || now - e.t > 0.25) continue;
            float M[12]; if (!findT || !findT(e.room, room, M)) { static double tl; if (now - tl > 2.0) { tl = now; LOG("MPVR_SMALL_STEADY_DEV326: a model could not be carried into the new room"); } continue; }
            auto vec = [&](float* v) { const float o[3] = {v[0] * M[0] + v[1] * M[3] + v[2] * M[6], v[0] * M[1] + v[1] * M[4] + v[2] * M[7], v[0] * M[2] + v[1] * M[5] + v[2] * M[8]}; memcpy(v, o, 12); };
            vec(e.pos); for (int k = 0; k < 3; k++) e.pos[k] += M[9 + k];
            if (e.hasAx) for (auto& a : e.ax) vec(a);
            e.room = room;
        }
    }
    int am_model_of(int); static const int kSmallType[4] = {0, 30, 31, 32};   // DEV625: with an HD model it is drawn by armory.h
    for (const auto& g : g_small) {
        if (!g.item || g.room != room || now - g.t > 0.25 || am_model_of(kSmallType[g.kind & 3]) > 0) continue;
        static const float kId[3][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}}; const float (*ax)[3] = g.hasAx ? g.ax : kId;
        float P[3], a[3][3]; world_to_track(base, g.pos, false, P);
        for (int i = 0; i < 3; i++) { world_to_track(base, ax[i], true, a[i]); const float l = sqrtf(a[i][0] * a[i][0] + a[i][1] * a[i][1] + a[i][2] * a[i][2]); if (l > 1e-6f) for (float& c : a[i]) c /= l; }
        holster_small_model(g.kind, P, a[0], a[1], a[2]);
    }
}
// DEV323 MPVR_ITEM_PHYS_DEV323: held items (not weapons) are carried with the hand; let go away from the body they fall / fly and rest where they land.
// The game's own item is moved (its verified native transform, as drop_link does for weapons): a grip never consumes it; collecting stays the let-go at the body.
static struct ItemBody { const void* item; const void* room; float pos[3], vel[3], below; bool rest; double t0; float rot[9], ax[3][3]; bool hasRot, hasAx; float rw[9], w[3]; bool tumble, smallTurn, roll; } g_itemBody[24];   /* DEV661: roll */   /* DEV543: + the world rows, the spin */
static float g_handAngThr1357[2][3]; static struct { bool on; int type, nb; const void* item; double t; } g_rel1357[2];   /* MPVR_TOSS_1357: the hand's turn at its fastest swing; a thing just let go */
static float g_handAngPk[2][3], g_handAngPkT[2]; static double g_handAngT736[2];   /* DEV737: the hand angular velocity (peak of 0.25 s) */ static float g_handPeak[2][3]; static double g_handPeakT[2];   /* DEV661: the swing, not what is left of it after the 0.12 s of a let-go */ static float g_handVel[2][3], g_handPrev[2][3]; static double g_handPrevT[2], g_itemT;
static ItemBody* body_find(const void* item) { if (!item) return nullptr; for (auto& b : g_itemBody) if (b.item == item) return &b; return nullptr; }
static bool item_flying_near(const void* item, int hand) { return false; }
static float* item_native_T(const void* item) { static auto getT = (float* (*)(const void*))dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase12getTransformEv"); return item && getT ? getT(item) : nullptr; }
static bool item_body_pose(const void* item, float out[3]) { const float* T = body_find(item) ? item_native_T(item) : nullptr; if (T && out) memcpy(out, T + 9, 12); return T != nullptr; }
static bool item_move_native(const void* item, const float w[3]) {   // a Max-room point -> the item's own room transform
    float* T = item_native_T(item); float M[12], world[12], local[12];
    if (!T || !ground_room_matrix(item, M)) return false;
    ground_transform(T, M, world); memcpy(world + 9, w, 12);
    if (!ground_untransform(M, world, local)) return false;
    memcpy(T + 9, local + 9, 12); return true;
}
static void item_hand_point(const HeldItem& g_held, float w[3]) {   // where the held item is drawn: its own grip offset (ammo) or the grip (small models)
    const int h = g_held.hand; const float* c = g_handWorldRot[h]; const float* P = g_handWorld[h]; const float s = g_worldScale;
    if (g_held.haveRel && !small_kind(g_held.item)) for (int k = 0; k < 3; k++) w[k] = P[k] + g_held.relPos[0] * c[k] + g_held.relPos[1] * c[3 + k] + g_held.relPos[2] * c[6 + k];
    else { const int kd = small_kind(g_held.item); static const float kZero[3] = {0.f, 0.f, 0.f}; const float* o = kd ? item_small_off(kd) : kZero;   // DEV325: with its hand offset
        for (int k = 0; k < 3; k++) w[k] = P[k] - s * (0.015f * c[3 + k] + 0.06f * c[6 + k]) + s * (o[0] * c[k] + o[1] * c[3 + k] + o[2] * c[6 + k]); }
}
// DEV513: play: thrown weapons and let-go items lean on the resting ones (weapons: their model in up to 6 boxes; items: a box round them)






static float floor_obj(const void* room, float x, float y, float z, float s) { return floor_y(room, x, y, z, s); }
extern int g_molFlyKey, g_molHitKey;   // DEV621: armory.h: a thrown Molotov's flight and landing
static int mol_key(const void* item) { const uint8_t* sh = nullptr; memcpy(&sh, (const uint8_t*)item + 0x1f4, sizeof sh); if (!sh || (!sh[0x70] && sh[0x71]) || *(const int*)(sh + 0x6c) != 13) return 0; for (int i = 0; i < 48; i++) if (g_small[i].item == item) return 2000 + i; return 0; }   // DEV625: the small items
// DEV660: the fuse of an HD grenade is out: the game's own grenade, made where it is, and its own explosion (as a shot sets one off). The item stays in the level, dead: it is neither drawn nor taken
extern int g_grenBoom[4]; static const void* g_grenDead[16]; static int g_grenDeadN;
bool gren_dead(const void* item) { if (item) for (const void* d : g_grenDead) if (d == item) return true; return false; }
static int gren_key(const void* item) { for (int i = 0; i < 48; i++) if (g_small[i].item == item && g_small[i].kind == 2) return 2000 + i; return 0; }
static void nb_boom(int key); static void nb_step(); static void nb_frames(const CamSave& base); static void gren_make(const float* pos, const char* kName);   // DEV665
static void gren_boom(int key) {
    if (key >= 1900 && key < 1908) { nb_boom(key); return; }
    const int si = key - 2000; if (si < 0 || si >= 48 || !g_small[si].item) return; void* item = (void*)g_small[si].item; const char* kName = g_small[si].kind == 3 ? "molotov" : "grenade"; float pos[3]; memcpy(pos, g_small[si].pos, 12);
    g_grenDead[g_grenDeadN++ % 16] = item; if (auto* h = held_find(item)) held_release(*h); item_body_forget(item); gren_make(pos, kName);
}
static void gren_make(const float* pos, const char* kName) {
    const uint8_t* pl = player_now(); void* ar = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; uint8_t* ws = ar ? (uint8_t*)arsenal_weapon_sets(ar) : nullptr;
    static auto ctor = (void (*)(void*, const char*, int))dlsym(g_lib, "_ZN36X_ProjectileMessage_CreateProjectileC1EPKci"); static auto dtor = (void (*)(void*))dlsym(g_lib, "_ZN36X_ProjectileMessage_CreateProjectileD1Ev");
    if (!ws || !ctor || !dtor || !orig_ws_create) { LOG("MPVR_GRENADE_DEV660: cannot make the explosion here"); return; }
    float* valid = (float*)(ws + 0x358); float* start = (float*)(ws + 0x364); float* rot = (float*)(ws + 0x370); float sv[3], ss[3], sr[9]; memcpy(sv, valid, 12); memcpy(ss, start, 12); memcpy(sr, rot, 36);
    memcpy(valid, pos, 12); memcpy(start, pos, 12); static const float kI[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}; memcpy(rot, kI, 36);
    alignas(16) uint8_t msg[0x200]; memset(msg, 0, sizeof msg); ctor(msg, kName, 1); g_nadeSpawn = true; g_nadeMade = nullptr; orig_ws_create(ws, msg); g_nadeSpawn = false; dtor(msg);
    memcpy(valid, sv, 12); memcpy(start, ss, 12); memcpy(rot, sr, 36);
    if (g_nadeMade) for (auto& L : g_nadeLive) if (!L.p) { L.p = g_nadeMade; L.at = now_s() + 0.03; break; }
    LOG("MPVR_GRENADE_DEV660: the explosion at %.0f %.0f %.0f: %s", pos[0], pos[1], pos[2], g_nadeMade ? "made" : "NOT made");
    if (!strcmp(kName, "molotov")) { extern float g_burnP[3]; extern double g_burnT; memcpy(g_burnP, pos, 12); g_burnT = now_s(); LOG("MPVR_MOLOTOV_BURN_DEV816: its fire is heard there for 8 s"); }   // DEV816
}
extern float g_molLitOnly; bool armory_mol_lit(int key); static void mol_dud(int key); static struct { int key; double at; bool fire; } g_molBoom[4];   // DEV664: a moment later: its own landing clip first
static void mol_boom_later(int key) { const bool fire = g_molLitOnly < 0.5f || armory_mol_lit(key); for (auto& m : g_molBoom) if (m.key == key) return; for (auto& m : g_molBoom) if (!m.key) { m.key = key; m.fire = fire; m.at = now_s() + 0.06; LOG("MPVR_MOLOTOV_DEV664: it hit, key %d, fire %d", key, fire ? 1 : 0); return; } }
static void gren_update() { nb_step(); for (auto& m : g_molBoom) if (m.key && now_s() >= m.at) { const int k = m.key; m.key = 0; if (m.fire) gren_boom(k); else mol_dud(k); } for (int& b : g_grenBoom) if (b) { const int k = b; b = 0; gren_boom(k); } const double now = now_s(); for (auto& L : g_nadeLive) if (L.p && now >= L.at) { void* p = L.p; L.p = nullptr; if (orig_proj_anim) orig_proj_anim(p, 2); } }
static void item_drop(HeldItem& g_held) {
    void* item = g_held.item; const int h = g_held.hand; const float s = g_worldScale; float w[3];
    const bool ok = item && !ground_key(item) && h >= 0 && h < 2 && vr_max_room() && g_handWorldValid[h]; if (ok) item_hand_point(g_held, w);
    held_release(g_held); if (!ok) return; const float fy = floor_y(vr_max_room(), w[0], w[1], w[2], s); if (isfinite(fy)) w[1] = fy + 0.05f * s; item_move_native(item, w);
}



static bool item_wall1358(const void* room, const ItemBody& b, const float* a, const float* e) {   /* MPVR_MOL_ROOM_1358: also the room past a door (only the small things: painkillers, grenade, Molotov) */
    if (!small_kind(b.item)) return vr_level_blocked(room, a, e); const void* R = vr_room_of_point1358(room, b.pos); float M[12];
    if (R == room || !vr_room_map1358(room, R, M)) return vr_level_blocked(room, a, e); float a2[3], e2[3]; map1358(M, a, a2); map1358(M, e, e2); return vr_level_blocked(R, a2, e2);
}
static void item_frame() {   // once a frame: hand velocity, held items, flying items (resting ones sleep)
    const double now = now_s(); const float dt = (float)fmin(0.05, fmax(0.0, now - g_itemT)); if (dt < 0.004f) return; g_itemT = now;
    const float s = g_worldScale;
    for (int h = 0; h < 2; h++) {
        if (!g_handWorldValid[h] || now - g_handWorldT > 0.25) { g_handPrevT[h] = 0; for (float& c : g_handVel[h]) c = 0.f; continue; }
        const double d = now - g_handPrevT[h];
        for (int k = 0; k < 3; k++) { const float v = d > 0.003 && d < 0.1 ? (g_handWorld[h][k] - g_handPrev[h][k]) / (float)d : 0.f; g_handVel[h][k] = 0.5f * g_handVel[h][k] + 0.5f * v; g_handPrev[h][k] = g_handWorld[h][k]; } { const float* a = g_handVel[h]; const float* p = g_handPeak[h]; if (a[0] * a[0] + a[1] * a[1] + a[2] * a[2] > p[0] * p[0] + p[1] * p[1] + p[2] * p[2] || now - g_handPeakT[h] > 0.25) { memcpy(g_handPeak[h], a, 12); g_handPeakT[h] = now; } }
        {   // DEV737: angular velocity of the hand from its axes
            static float pr[2][9]; static bool pok[2]; const float* R = g_handWorldRot[h];
            if (pok[h] && d > 0.003 && d < 0.1) { float w[3] = {0.f, 0.f, 0.f}; for (int a = 0; a < 3; a++) { const float* p0 = pr[h] + a * 3; const float* p1 = R + a * 3; w[0] += p0[1] * p1[2] - p0[2] * p1[1]; w[1] += p0[2] * p1[0] - p0[0] * p1[2]; w[2] += p0[0] * p1[1] - p0[1] * p1[0]; }
                const float k2 = 0.5f / (float)d; static float sm[2][3]; for (int k = 0; k < 3; k++) sm[h][k] = 0.5f * sm[h][k] + 0.5f * w[k] * k2;
                const float m2 = sm[h][0] * sm[h][0] + sm[h][1] * sm[h][1] + sm[h][2] * sm[h][2], p2 = g_handAngPk[h][0] * g_handAngPk[h][0] + g_handAngPk[h][1] * g_handAngPk[h][1] + g_handAngPk[h][2] * g_handAngPk[h][2];
                if (m2 > p2 || now - g_handAngT736[h] > 0.25) { memcpy(g_handAngPk[h], sm[h], 12); g_handAngT736[h] = now; } if (g_handPeakT[h] == now) memcpy(g_handAngThr1357[h], sm[h], 12); }   /* MPVR_TOSS_1357 */
            memcpy(pr[h], R, 36); pok[h] = true; }
        g_handPrevT[h] = now;
    }
    if (g_panelOpen || !(g_isInGame && *g_isInGame) || (g_isInMenu && *g_isInMenu)) return;
    const uint8_t* player = player_now(); const void* room = vr_max_room();
    for (auto& g_held : g_heldItems) {   // the root fix: the hand keeps its item even when the game stops asking (a few steps away)
        void* item = g_held.item; if (!item || ground_key(item) || !player) continue;
        hk_item_pickup(item, (void*)player);   // grip / let-go / collect at the body, every frame
        if (g_held.item == item && g_handWorldValid[g_held.hand]) { float w[3]; item_hand_point(g_held, w); item_move_native(item, w); }
    }
    (void)room; (void)s; (void)dt;
}
static void item_body_forget(const void* item) { if (auto* b = body_find(item)) *b = {}; }
static void item_hand_cal(HeldItem& g) {   // DEV325: a calibrated ammo type sits where it was set, not where it was grabbed
    item_cal_load(); if (!g.item || small_kind(g.item) || ground_key(g.item)) return;
    const int id = ammo_id_of(g.item); if (id >= 0 && g_ammoHandSet[id]) for (int k = 0; k < 3; k++) g.relPos[k] = g_ammoHandOff[id][k] * g_worldScale;
}
static int g_ihPlane; static bool g_ihDirty; static double g_ihT;
int am_model_of(int t); extern float g_amShowR; void am_grab_edit(int, const float*, const float*, const float*, const float*, const float*, const float*, float, float, bool, float);   // armory.h (DEV512)
static const AmIt* am_grab_held(const HeldItem** out) {   // DEV512: play: SHOW GRAB RADIUS and a held item drawn with a custom model
    if (g_amShowR < 0.5f || g_panelOpen || !(g_isInGame && *g_isInGame) || (g_isInMenu && *g_isInMenu)) return nullptr;
    for (const auto& h : g_heldItems) if (h.item && !ground_key(h.item)) for (const auto& e : g_amIt) if (e.item == h.item && e.held && now_s() - e.t < 0.3 && am_model_of(e.type) > 0) { if (out) *out = &h; return &e; }
    for (const auto& h : g_heldItems) if (h.item && !ground_key(h.item) && h.hand >= 0 && h.hand < 2) { const int kd = small_kind(h.item), ty = kd == 1 ? 30 : kd == 2 ? 31 : kd == 3 ? 32 : 0; if (!ty || am_model_of(ty) <= 0) continue;   // DEV626: the small items: the hand's axes, as armory.h draws them from it
        static AmIt st; st = AmIt{}; st.item = h.item; st.type = ty; st.held = true; st.t = now_s(); const float* c = g_handWorldRot[h.hand]; for (int k = 0; k < 3; k++) { st.ax[0][k] = c[k]; st.ax[1][k] = c[3 + k]; st.ax[2][k] = -c[6 + k]; } if (out) *out = &h; return &st; }
    return nullptr;
}
bool gun_item_am_edit() { return am_grab_held(nullptr) != nullptr; }   // DEV602
bool gun_item_edit_active() {
    if (am_grab_held(nullptr)) return true;   // DEV512: the right stick moves the grab radius
    if (g_itemEdit < 0.5f || g_panelOpen || !(g_isInGame && *g_isInGame) || (g_isInMenu && *g_isInMenu)) return false;
    for (const auto& h : g_heldItems) if (h.item && !ground_key(h.item)) return true;
    return false;
}
void gun_item_edit_stick(float x, float y, bool click) {   // once a frame from holsters.cpp while gun_item_edit_active()
    const double now = now_s(); const float dt = (float)fmin(0.05, fmax(0.0, now - g_ihT)); g_ihT = now;
    { const HeldItem* hg = nullptr; if (const AmIt* e = am_grab_held(&hg)) { const float* c = g_handWorldRot[hg->hand];   // DEV512: rows right, up, forward
        { extern void armory_am_buttons(int, float); armory_am_buttons(e->type, dt); } am_grab_edit(e->type, c, c + 3, c + 6, e->ax[0], e->ax[1], e->ax[2], x, y, click, dt); return; } }
    HeldItem* g = nullptr; for (auto& h : g_heldItems) if (h.item && !ground_key(h.item)) { g = &h; break; }
    if (!g) return;
    item_cal_load();
    if (click) { g_ihPlane ^= 1; host_haptic(20); LOG("MPVR_ITEM_HAND_DEV325: stick Y now moves %s", g_ihPlane ? "up / down" : "forward / back"); }
    x = fabsf(x) > 0.2f ? x : 0.f; y = fabsf(y) > 0.2f ? y : 0.f;
    if (x == 0.f && y == 0.f) { if (g_ihDirty) { g_ihDirty = false; gun_item_cal_save(); host_haptic(10); LOG("MPVR_ITEM_HAND_DEV325: saved"); } return; }
    const float v = 0.10f * dt, d[3] = {x * v, g_ihPlane ? -y * v : 0.f, g_ihPlane ? 0.f : -y * v};   // 10 cm/s at full stick
    const int kind = small_kind(g->item); float* o;
    if (kind) o = item_small_off(kind);
    else {
        const int id = ammo_id_of(g->item); if (id < 0 || !g->haveRel) return;
        o = g_ammoHandOff[id]; if (!g_ammoHandSet[id]) { for (int k = 0; k < 3; k++) o[k] = g->relPos[k] / g_worldScale; g_ammoHandSet[id] = true; }
    }
    for (int k = 0; k < 3; k++) o[k] = fminf(0.4f, fmaxf(-0.4f, o[k] + d[k]));
    if (!kind) for (int k = 0; k < 3; k++) g->relPos[k] = o[k] * g_worldScale;
    g_ihDirty = true;
}
static void item_body_render(const void* item, uint8_t* o) {   // DEV324: the native picture where and as it was let go
    const ItemBody* b = body_find(item); const float* T = b ? item_native_T(item) : nullptr; if (!T) return;
    memcpy(o + 0x7c, T + 9, 12); if (b->hasRot) memcpy(o + 0x58, b->rot, 36); if (fn_invalidate) fn_invalidate(o);
}
static bool item_body_axes(const void* item, float ax[3][3]) { const ItemBody* b = body_find(item); if (!b || !b->hasAx) return false; memcpy(ax, b->ax, 36); return true; }
#include "encounters.h"   // DEV251
#include "mpvr_nav.h"   /* MPVR_NAV_DEV1056 */
#include "char_editor_stub.h"
#include "killcam_log_stub.h"
#include "ragdoll_stub.h"
bool shield1335(const void* m, const void* v, const void* c) { return ragg::shield1335((const float*)m, (const float*)v, (const float*)c); }   /* MPVR_HOLD_1335 */
bool hold_busy1335(int h) { return ragg::hold_busy1335(h); }
#include "ragna_dancer.h"   // DEV310
// DEV650: a Discman put down in the game: kept in the world, given back in tracking space every frame
static struct { bool on, pending; const void* room; float w[3], wa[3][3]; DiscmanDraw t; } g_dmPut;
void gun_dm_put(const DiscmanDraw& d) { g_dmPut.on = g_dmPut.pending = true; g_dmPut.t = d; }
void gun_dm_clear() { g_dmPut.on = g_dmPut.pending = false; }
bool gun_dm_pose(DiscmanDraw* o) { if (!g_dmPut.on) return false; *o = g_dmPut.t; return true; }
static void gun_dm_emit(const CamSave& base) {
    if (!g_dmPut.on) return; const void* room = vr_max_room(); if (!room) return;
    if (g_dmPut.pending) { g_dmPut.pending = false; HostHand tmp{}; tmp.valid = true; tmp.quat[3] = 1.f; float cax[3][3], W0[3]; memcpy(tmp.pos, g_dmPut.t.c, 12); hand_world(tmp, base, cax, W0); const float* a3[3] = {g_dmPut.t.ax, g_dmPut.t.ay, g_dmPut.t.az};
        for (int a = 0; a < 3; a++) { float W1[3]; for (int k = 0; k < 3; k++) tmp.pos[k] = g_dmPut.t.c[k] + a3[a][k]; hand_world(tmp, base, cax, W1); float l = 0.f; for (int k = 0; k < 3; k++) { g_dmPut.wa[a][k] = W1[k] - W0[k]; l += g_dmPut.wa[a][k] * g_dmPut.wa[a][k]; } l = sqrtf(l) + 1e-6f; for (int k = 0; k < 3; k++) g_dmPut.wa[a][k] /= l; }
        memcpy(g_dmPut.w, W0, 12); g_dmPut.room = room; const float s = g_worldScale, fl = floor_y(room, W0[0], W0[1], W0[2], s); if (std::isfinite(fl)) g_dmPut.w[1] = fl + 0.02f * s; LOG("MPVR_DISCMAN_DEV650: put down in the game"); }
    if (g_dmPut.room != room) { g_dmPut.on = false; return; }
    world_to_track(base, g_dmPut.w, false, g_dmPut.t.c); world_to_track(base, g_dmPut.wa[0], true, g_dmPut.t.ax); world_to_track(base, g_dmPut.wa[1], true, g_dmPut.t.ay); world_to_track(base, g_dmPut.wa[2], true, g_dmPut.t.az);
    for (float* a : {g_dmPut.t.ax, g_dmPut.t.ay, g_dmPut.t.az}) { const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) + 1e-6f; for (int k = 0; k < 3; k++) a[k] /= l; }
}
static void char_hooks_once() {   // DEV764: at the start of the game
        static bool tried;
        if (!tried) {
            tried = true;
            const char* kn = "_ZN11X_Character4killEv";
            void* k = dlsym(g_lib, kn);
            const bool ok = k && hook_symbol_size(g_libName, kn) >= 32 && hook_trampoline(k, (void*)hk_kill, (void**)&orig_kill); rag1611_install();   /* MPVR_HURT_DEV1611 */
            LOG("MPVR_ENEMY_DROP_0910: enemy weapons fall at death: %s", ok ? "ENABLED" : "off (no hook)");
            LOG("MPVR_ITEM_PHYS_DEV323: items carried, put down and thrown by hand");
            LOG("MPVR_ITEM_POSE_DEV324: let-go pose kept, small items 3D at any distance");
            LOG("MPVR_ITEM_HAND_DEV325: ITEM IN HAND EDIT available");
            LOG("MPVR_SMALL_STEADY_DEV326: lying small items keep their 3D model across rooms");
            const char* un = "_ZN11X_Character6updateERK12X_TimeUpdate"; void* u = dlsym(g_lib, un);   // DEV251: every character, once a frame: where it spawned
            const bool ok2 = u && hook_symbol_size(g_libName, un) >= 32 && hook_trampoline(u, (void*)hk_char_update, (void**)&orig_char_update);
            LOG("MPVR_ENCOUNTER_DEV251: character tracking %s", ok2 ? "ENABLED" : "off (no hook)");
            { const char* an = "_ZN30MaxPayne_ArtificialPlayerInput6updateERK12X_TimeUpdate"; void* ap = dlsym(g_lib, an);   /* MPVR_NPC_RATE_1115 */
              const bool ok3 = ap && hook_symbol_size(g_libName, an) >= 32 && hook_trampoline(ap, (void*)hk_ai_input1115, (void**)&orig_ai_input1115); LOG("MPVR_NPC_RATE_1115: the enemies' own cadence %s", ok3 ? "ENABLED" : "off (no hook)"); }
        }
}
// DEV782: the final model matrix of a hand (tracking space) into the room's coordinates: position + 3 axes, drawn back exactly
extern float g_heldM[2][16], g_laHeldM[2][16]; extern int g_heldRp[2]; int armory_rep_of(int key);
static void track_to_world(const CamSave& base, const float* m, float* ex) { static const float E[3][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}}; const float zero[3] = {0.f, 0.f, 0.f}; float q0[3], T[3][3]; world_to_track(base, zero, false, q0); for (int a = 0; a < 3; a++) world_to_track(base, E[a], true, T[a]); const float k2 = T[0][0] * T[0][0] + T[0][1] * T[0][1] + T[0][2] * T[0][2]; if (k2 < 1e-9f) return;
    for (int j = 0; j < 3; j++) { ex[j] = ((m[12] - q0[0]) * T[j][0] + (m[13] - q0[1]) * T[j][1] + (m[14] - q0[2]) * T[j][2]) / k2; for (int a = 0; a < 3; a++) ex[3 + a * 3 + j] = (m[a * 4] * T[j][0] + m[a * 4 + 1] * T[j][1] + m[a * 4 + 2] * T[j][2]) / k2; } }
static void toss_pose1357(const CamSave& base);   /* MPVR_TOSS_1357 */
static CamSave g_bNow1204, g_bPrev1204; static int g_bSeq1204; static double g_bT1204;   /* MPVR_BRASS_STAY_DEV1204: the camera base of this frame and the last */
int gun_base_seq1204() { return g_bSeq1204; }
void gun_base_move1204(float* v, bool dir) {   /* a tracking point / direction of the last frame -> this frame (the level stays) */
    static const float E[3][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}}; const float zero[3] = {0.f, 0.f, 0.f}; float q0[3], T[3][3]; world_to_track(g_bPrev1204, zero, false, q0); for (int a = 0; a < 3; a++) world_to_track(g_bPrev1204, E[a], true, T[a]);
    const float k2 = T[0][0] * T[0][0] + T[0][1] * T[0][1] + T[0][2] * T[0][2]; if (k2 < 1e-9f) return; float w[3]; for (int j = 0; j < 3; j++) w[j] = ((v[0] - (dir ? 0.f : q0[0])) * T[j][0] + (v[1] - (dir ? 0.f : q0[1])) * T[j][1] + (v[2] - (dir ? 0.f : q0[2])) * T[j][2]) / k2;
    world_to_track(g_bNow1204, w, dir, v); }
static void exact_to_track(const CamSave& base, const float* ex, float* d) { world_to_track(base, ex, false, d); for (int a = 0; a < 3; a++) world_to_track(base, ex + 3 + a * 3, true, d + 3 + a * 3); }
// DEV780: ITEM EDITOR: ammo boxes added to a level (the weapons are the DEV682 level weapons)
float g_itEdit;
static void g_lwRespawn() { g_lwSpawned = false; g_lwResetT = now_s(); for (auto& t : g_thrown) if (t.on && t.level) t.on = false; }
struct LevelAmmo { char level[48]; int room, type; float pos[3], ax[3][3]; bool taken; int hand; bool moved; float cur[3], cax[3][3]; float gd[2]; bool fix; float fixAt[3]; bool hasEx, fly, settle, movedEx; int exPend, stuck; double flyT; float fy, ex[12], rex[12], v[3], w[3]; };   // pos, ax: where the editor put it; cur, cax: where the player let it go
static std::vector<LevelAmmo> g_la; static bool g_laLoaded; static double g_laReset = -1.0;
struct ItRec { char level[48]; int kind, type; float b[3], c[3], a[3][3]; };   // kind 0 a level weapon taken, 1 a box taken, 2 a box moved
static std::vector<ItRec> g_itRec; static bool g_laDirty = true;
static void it_gone_add(int kind, int type, const char* lv, const float* b) { ItRec r{}; snprintf(r.level, sizeof r.level, "%s", lv); r.kind = kind; r.type = type; memcpy(r.b, b, 12); g_itRec.push_back(r); LOG("MPVR_ITEM_SAVE_DEV780: kind %d type %d is gone from %s", kind, type, lv); }
bool it_gone(int kind, int type, const char* lv, const float* b) { for (const auto& r : g_itRec) { if (r.kind != kind || r.type != type || strcmp(r.level, lv)) continue; float d = 0.f; for (int k = 0; k < 3; k++) d += (r.b[k] - b[k]) * (r.b[k] - b[k]); if (d < 0.0004f) return true; } return false; }
void gun_lw_gone(int key, const char* lv, const float* b) { it_gone_add(0, key, lv, b); }
void gun_items_fresh() { g_itRec.clear(); g_laDirty = true; g_lwRespawn(); LOG("MPVR_ITEM_SAVE_DEV780: a new start: every placed item is back"); }
void gun_items_load(const char* save) {   // a save is being loaded: what it holds
    g_itRec.clear(); g_laDirty = true; int n = 0; char p[700]; snprintf(p, sizeof p, "%s/mpvr_item_saves%s.txt", g_root, mpvr_mode_sfx943());
    if (FILE* f = fopen(p, "r")) { char fn[128]; ItRec r{}; while (fscanf(f, "%127s %47s %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f", fn, r.level, &r.kind, &r.type, &r.b[0], &r.b[1], &r.b[2], &r.c[0], &r.c[1], &r.c[2], &r.a[0][0], &r.a[0][1], &r.a[0][2], &r.a[1][0], &r.a[1][1], &r.a[1][2], &r.a[2][0], &r.a[2][1], &r.a[2][2]) == 19) if (save[0] && (strstr(fn, save) || strstr(save, fn))) { g_itRec.push_back(r); n++; } fclose(f); }
    g_lwRespawn(); LOG("MPVR_ITEM_SAVE_DEV780: save %s: %d items taken or moved", save, n); }
void gun_items_record(const char* file) {   // a save file was written: what is taken or moved now
    char p[700], t[710]; snprintf(p, sizeof p, "%s/mpvr_item_saves%s.txt", g_root, mpvr_mode_sfx943()); snprintf(t, sizeof t, "%s.tmp", p); FILE* o = fopen(t, "w"); if (!o) return;
    auto line = [&](const char* fn, const ItRec& r) { fprintf(o, "%s %s %d %d %.4f %.4f %.4f %.4f %.4f %.4f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n", fn, r.level, r.kind, r.type, r.b[0], r.b[1], r.b[2], r.c[0], r.c[1], r.c[2], r.a[0][0], r.a[0][1], r.a[0][2], r.a[1][0], r.a[1][1], r.a[1][2], r.a[2][0], r.a[2][1], r.a[2][2]); };
    if (FILE* f = fopen(p, "r")) { char fn[128]; ItRec r{}; while (fscanf(f, "%127s %47s %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f", fn, r.level, &r.kind, &r.type, &r.b[0], &r.b[1], &r.b[2], &r.c[0], &r.c[1], &r.c[2], &r.a[0][0], &r.a[0][1], &r.a[0][2], &r.a[1][0], &r.a[1][1], &r.a[1][2], &r.a[2][0], &r.a[2][1], &r.a[2][2]) == 19) if (strcmp(fn, file)) line(fn, r); fclose(f); }
    int n = 0; for (const auto& r : g_itRec) if (r.kind < 2) { line(file, r); n++; }
    for (const auto& w : g_la) if (w.moved && !w.taken) { ItRec r{}; snprintf(r.level, sizeof r.level, "%s", w.level); r.kind = w.movedEx ? 3 : 2; r.type = w.type; memcpy(r.b, w.pos, 12); memcpy(r.c, w.cur, 12); memcpy(r.a, w.cax, 36); line(file, r); n++; }
    fclose(o); rename(t, p); LOG("MPVR_ITEM_SAVE_DEV780: %s written: %d items taken or moved", file, n); }
static void la_apply() { g_laDirty = false; for (auto& w : g_la) { w.taken = it_gone(1, w.type, w.level, w.pos); w.hand = -1; w.moved = false; w.movedEx = false; w.fly = false; w.settle = false; w.exPend = 0; for (const auto& r : g_itRec) { if (r.kind < 2 || r.type != w.type || strcmp(r.level, w.level)) continue; float d = 0.f; for (int k = 0; k < 3; k++) d += (r.b[k] - w.pos[k]) * (r.b[k] - w.pos[k]); if (d < 0.0004f) { w.moved = true; w.movedEx = r.kind == 3; memcpy(w.cur, r.c, 12); memcpy(w.cax, r.a, 36); } } } }
static const float* la_p(const LevelAmmo& w) { return w.moved ? w.cur : w.pos; }
static const float (*la_a(const LevelAmmo& w))[3] { return w.moved ? w.cax : w.ax; }
static void la_io(bool save) { char p[600]; snprintf(p, sizeof p, "%s/mpvr_level_ammo.txt", g_root);
    if (!save) { g_laLoaded = true; g_la.clear(); FILE* f = fopen(p, "r"); if (!f) return; LevelAmmo w{}; while (fscanf(f, "%47s %d %d %f %f %f %f %f %f %f %f %f %f %f %f", w.level, &w.room, &w.type, &w.pos[0], &w.pos[1], &w.pos[2], &w.ax[0][0], &w.ax[0][1], &w.ax[0][2], &w.ax[1][0], &w.ax[1][1], &w.ax[1][2], &w.ax[2][0], &w.ax[2][1], &w.ax[2][2]) == 15) { float* e = w.ex; int he = 0; char rest[400]; w.hasEx = false; if (fgets(rest, sizeof rest, f) && sscanf(rest, "%d %f %f %f %f %f %f %f %f %f %f %f %f", &he, &e[0], &e[1], &e[2], &e[3], &e[4], &e[5], &e[6], &e[7], &e[8], &e[9], &e[10], &e[11]) == 13) w.hasEx = he != 0; w.taken = false; w.hand = -1; w.fly = false; w.exPend = 0; g_la.push_back(w); } fclose(f); LOG("MPVR_LEVEL_AMMO_DEV780: %d boxes in the file", (int)g_la.size()); return; }
    char tp[620]; snprintf(tp, sizeof tp, "%s.tmp", p); FILE* f = fopen(tp, "w"); if (!f) return; for (const auto& w : g_la) { fprintf(f, "%s %d %d %.4f %.4f %.4f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f ", w.level, w.room, w.type, w.pos[0], w.pos[1], w.pos[2], w.ax[0][0], w.ax[0][1], w.ax[0][2], w.ax[1][0], w.ax[1][1], w.ax[1][2], w.ax[2][0], w.ax[2][1], w.ax[2][2]); fprintf(f, "%d %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n", (int)w.hasEx, w.ex[0], w.ex[1], w.ex[2], w.ex[3], w.ex[4], w.ex[5], w.ex[6], w.ex[7], w.ex[8], w.ex[9], w.ex[10], w.ex[11]); } fclose(f); rename(tp, p); }
static bool la_here(const LevelAmmo& w, const char* lv, const void* room) { return lv && !strcmp(w.level, lv) && !w.taken && room && gun_ce_room_rt(w.room) == room; }
bool la_holds(int h) { for (const auto& w : g_la) if (w.hand == h) return true; return false; }
int la_type_in(int h) { for (const auto& w : g_la) if (w.hand == h) return w.type; return 0; }   // DEV781: its fingers
bool vr_level_blocked_rooms(const void* room, const float a[3], const float b[3]);
static void la_hand_axes(int h, float ax[3][3]) { const float* c = g_handWorldRot[h]; for (int k = 0; k < 3; k++) { ax[0][k] = c[k]; ax[1][k] = c[3 + k]; ax[2][k] = -c[6 + k]; } }
static void la_step() {   // once a frame
    if (!g_laLoaded) la_io(false);
    if (g_laDirty) la_apply();
    if (g_laReset != g_lwResetT) { g_laReset = g_lwResetT; for (auto& w : g_la) w.hand = -1; }
    static bool prev[2]; const char* lv = gun_ce_level(); const void* room = vr_max_room(); const float s = g_worldScale; const bool menu = g_isInMenu && *g_isInMenu;
    bool holster_hand_free(int); bool holster_hand_at_body(int); bool holster_hand_behind_back(int); void gun_handling_sound(int);
    for (int h = 0; h < 2; h++) { const bool g = !menu && g_handWorldValid[h] && grip_held(h);
        LevelAmmo* held = nullptr; for (auto& w : g_la) if (w.hand == h) held = &w;
        if (!held && g && !prev[h]) { float am_item_radius(int); float nd = 1e9f; int nt = 0; for (const auto& w : g_la) if (la_here(w, lv, room) && w.gd[h] < nd) { nd = w.gd[h]; nt = w.type; } if (nd < 1.f) LOG("MPVR_BOX_GRIP_DEV783: hand %d grip: box type %d is %.2f m from it (radius %.2f), hand free %d", h, nt, nd, am_item_radius(nt), (int)holster_hand_free(h)); }
        if (held && !g && !menu) { LevelAmmo& w = *held; w.hand = -1;
            if (g_itEdit > 0.5f || gun_ce_active()) { memcpy(w.pos, g_handWorld[h], 12); la_hand_axes(h, w.ax); w.moved = false; w.movedEx = false; w.fly = false; w.settle = false; w.room = gun_ce_room_index(room); w.exPend = h + 1; la_io(true); host_haptic(40); LOG("MPVR_LEVEL_AMMO_DEV780: type %d placed at %.2f %.2f %.2f, room %d", w.type, w.pos[0], w.pos[1], w.pos[2], w.room); }
            else if (holster_hand_at_body(h) || holster_hand_behind_back(h)) { static const int kId[9] = {3, 8, 5, 7, 6, 10, 11, 15, 14}, kN[9] = {36, 100, 14, 16, 16, 60, 24, 10, 4}; const int ti = w.type - 20; void* inv = ti >= 0 && ti < 9 ? ammo_inv(kId[ti]) : nullptr; const int p = inv ? ammo_pocket(inv) : -1; if (p >= 0) ammo_set_pocket(inv, p + kN[ti]); w.taken = true; it_gone_add(1, w.type, w.level, w.pos); gun_handling_sound(3); host_haptic(40); LOG("MPVR_LEVEL_AMMO_DEV780: type %d collected: pocket %d, + %d", w.type, p, ti >= 0 && ti < 9 ? kN[ti] : 0); }
            else { w.moved = false; w.movedEx = false; w.fly = true; w.settle = false; w.stuck = 0; w.flyT = now_s(); w.exPend = h + 1; memcpy(w.v, g_handVel[h], 12); memcpy(w.w, g_handAngPk[h], 12); const float sp = sqrtf(w.v[0] * w.v[0] + w.v[1] * w.v[1] + w.v[2] * w.v[2]); if (sp > 12.f * s) for (float& c : w.v) c *= 12.f * s / sp; LOG("MPVR_EXACT_DEV782: box type %d let go at %.1f", w.type, sp); } }
        else if (!held && g && !prev[h] && holster_hand_free(h)) { float am_item_radius(int); LevelAmmo* best = nullptr; float bd = 1e9f; for (auto& w : g_la) { if (w.hand >= 0 || !la_here(w, lv, room)) continue; const float d = w.gd[h]; if (d <= am_item_radius(w.type) && d < bd) { bd = d; best = &w; } }   /* DEV781: at the drawn middle, the calibrated radius */ if (best) { best->hand = h; best->fly = false; best->exPend = 0; host_haptic(20); { void armory_ammo_pick_snd(int); armory_ammo_pick_snd(h); }   /* DEV814 */ LOG("MPVR_LEVEL_AMMO_DEV780: hand %d took type %d", h, best->type); } }
        prev[h] = g; }
    for (auto& w : g_la) if (w.fly && !w.exPend && la_here(w, lv, room)) {   // straight onto the floor
        const float fy = floor_y(room, w.rex[0], w.rex[1], w.rex[2], g_worldScale); if (isfinite(fy)) w.rex[1] = fy + 0.02f * g_worldScale;
        w.fly = w.settle = false; w.moved = w.movedEx = true; memcpy(w.cur, w.rex, 12); memcpy(w.cax, w.rex + 3, 36); }
}
static void la_frames(const CamSave& base) {   // this eye
    const char* lv = gun_ce_level(); const void* room = vr_max_room(); int am_model_of(int);
    for (int i = 0; i < (int)g_la.size() && g_amNFr < 24; i++) { const LevelAmmo& w = g_la[i]; if (!la_here(w, lv, room) || am_model_of(w.type) <= 0) continue; float* d = g_amFr[g_amNFr++]; world_to_track(base, la_p(w), false, d);
        for (int a = 0; a < 3; a++) { float* v = d + 3 + a * 3; world_to_track(base, la_a(w)[a], true, v); const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (l > 1e-6f) for (int k = 0; k < 3; k++) v[k] /= l; }
        d[12] = (float)w.type; d[13] = w.hand >= 0 ? 1.f + (float)w.hand : 0.f; for (int k = 14; k < 20; k++) d[k] = 0.f; d[14] = 1.f; d[17] = -1.f; d[20] = (float)(5000 + i);
        { LevelAmmo& we = g_la[i]; if (we.exPend) { const int eh = we.exPend - 1; we.exPend = 0; if (we.fly) { track_to_world(base, g_laHeldM[eh], we.rex); } else { track_to_world(base, g_laHeldM[eh], we.ex); we.hasEx = true; la_io(true); LOG("MPVR_EXACT_DEV782: box type %d kept as drawn in hand %d", we.type, eh); } }
          float mx[12]; if (we.moved && we.movedEx) { extern float g_amGroundMm; memcpy(mx, we.cur, 12); memcpy(mx + 3, we.cax, 36); mx[1] += g_amGroundMm * 0.001f * g_worldScale; } const float* ee = we.hand >= 0 ? nullptr : we.fly ? we.rex : we.moved ? (we.movedEx ? mx : nullptr) : we.hasEx ? we.ex : nullptr; if (ee) { exact_to_track(base, ee, d); d[13] = 5.f; } }
        if (w.hand < 0) { void armory_rest_center(const float*, float*); float c[3]; armory_rest_center(d, c); LevelAmmo& wm = g_la[i];   // DEV781: the model as drawn
            if (wm.fix) { wm.fix = false; float at[3], dt[3], T[3][3], dw[3]; world_to_track(base, wm.fixAt, false, at); static const float E[3][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}}; float k2 = 1.f; for (int a = 0; a < 3; a++) { dt[a] = at[a] - c[a]; world_to_track(base, E[a], true, T[a]); } k2 = T[0][0] * T[0][0] + T[0][1] * T[0][1] + T[0][2] * T[0][2]; for (int a = 0; a < 3; a++) dw[a] = k2 > 1e-9f ? (dt[0] * T[a][0] + dt[1] * T[a][1] + dt[2] * T[a][2]) / k2 : 0.f;
                float* tp = wm.moved ? wm.cur : wm.pos; for (int a = 0; a < 3; a++) { tp[a] += dw[a]; d[a] += dt[a]; c[a] += dt[a]; } if (!wm.moved) la_io(true); LOG("MPVR_LEVEL_AMMO_DEV781: type %d: its middle put at the hand, moved %.3f %.3f %.3f", wm.type, dw[0], dw[1], dw[2]); }
            for (int hh = 0; hh < 2; hh++) { float ht[3]; world_to_track(base, g_handWorld[hh], false, ht); float e = 0.f; for (int a = 0; a < 3; a++) e += (ht[a] - c[a]) * (ht[a] - c[a]); wm.gd[hh] = g_handWorldValid[hh] ? sqrtf(e) : 1e9f; } } }
}
double g_itDelT[2];   /* DEV970 */ bool g_itDel[2];   // DEV829: the weapon in this hand is deleted when let go
bool holster_hand_free(int);
const char* gun_it_action(int what, int sel) {   // 0 add the item at the right hand, 1 delete the nearest
    static const int kIt[18] = {1, 3, 4, 5, 6, 7, 9, 10, 11, 20, 21, 22, 23, 24, 25, 26, 27, 28};
    const char* lv = gun_ce_level(); const void* room = vr_max_room(); const int h = g_handWorldValid[1] ? 1 : 0; if (!player_now() || !lv || !*lv || !room || !g_handWorldValid[h]) return "START A LEVEL FIRST"; if (!g_laLoaded) la_io(false); if (!g_lwLoaded) lw_io(false);
    const float s = g_worldScale; const float* c = g_handWorldRot[h];
    if (what == 0) { if (sel < 0 || sel > 17) return "CHOOSE AN ITEM"; const int t = kIt[sel]; float P[3], A[3][3]; for (int k = 0; k < 3; k++) P[k] = g_handWorld[h][k] + c[6 + k] * 0.25f * s; la_hand_axes(h, A);
        if (t < 20) { Thrown* e = nullptr; for (auto& o : g_thrown) if (!o.on) { e = &o; break; } if (!e) return "TOO MANY WEAPONS"; *e = {}; e->on = e->drop = e->rest = e->level = true; e->key = t; e->room = room; e->settle = -1.f; e->trackT = -1.0; e->t0 = now_s(); memcpy(e->pos, P, 12); memcpy(e->ax, A, 36); lw_add(*e); }
        else { LevelAmmo w{}; snprintf(w.level, sizeof w.level, "%s", lv); w.room = gun_ce_room_index(room); w.type = t; w.hand = -1; memcpy(w.pos, P, 12); memcpy(w.ax, A, 36); g_la.push_back(w); la_io(true); host_haptic(40); }
        LOG("MPVR_ITEM_EDIT_DEV780: type %d added at %.2f %.2f %.2f", t, P[0], P[1], P[2]); return "ADDED: TAKE IT WITH THE GRIP TO MOVE IT"; }
    if (what == 1) {   // DEV829: what the hand holds, not the nearest
        for (int i = 0; i < (int)g_la.size(); i++) if (g_la[i].hand >= 0) { const int hh = g_la[i].hand; g_la.erase(g_la.begin() + i); la_io(true); host_haptic(40); LOG("MPVR_ITEM_EDIT_DEV829: the box in hand %d deleted", hh); return "BOX DELETED"; }
        bool any = false; for (int hh = 0; hh < 2; hh++) if (!holster_hand_free(hh)) { g_itDel[hh] = true; g_itDelT[hh] = 0.0; any = true; int holster_hold_key(int); if (g_heldLw[hh].on && holster_hold_key(hh) == g_heldLw[hh].key) { Thrown tmp970{}; tmp970.lwKey = g_heldLw[hh].key; memcpy(tmp970.lwp, g_heldLw[hh].p, 12); lw_remove(tmp970); LOG("MPVR_ITEM_DELETE_DEV970: hand %d: weapon %d removed from the level for good", hh, g_heldLw[hh].key); } else { const int k1027 = holster_hold_key(hh); const char* lv1027 = gun_ce_level(); if (k1027 > 0 && lv1027) { if (!g_lwLoaded) lw_io(false); const int ri1027 = gun_ce_room_index(vr_max_room()); int bi = -1; float bd = 1e30f; for (int i = 0; i < (int)g_lw.size(); i++) { const auto& w = g_lw[i]; if (w.key != k1027 || strcmp(w.level, lv1027)) continue; float d = w.room == ri1027 ? 0.f : 1e6f; for (int q = 0; q < 3; q++) d += (w.pos[q] - g_handWorld[hh][q]) * (w.pos[q] - g_handWorld[hh][q]); if (d < bd) { bd = d; bi = i; } } if (bi >= 0) { g_lw.erase(g_lw.begin() + bi); lw_io(true); LOG("MPVR_ITEM_DELETE_DEV1027: hand %d: the nearest level weapon %d removed for good", hh, k1027); } } } g_heldLw[hh].on = false; }
        if (any) { LOG("MPVR_ITEM_EDIT_DEV829: the weapon in the hand goes now (%d %d)", (int)g_itDel[0], (int)g_itDel[1]); return "WEAPON DELETED (CLOSE THE MENU)"; }
        return "NOTHING IN THE HANDS"; }
    Thrown* bt = nullptr; int bi = -1; float bd = 3.f * s * 3.f * s; for (auto& o : g_thrown) { if (!o.on || !o.level || o.room != room) continue; float d = 0.f; for (int k = 0; k < 3; k++) d += (o.pos[k] - g_handWorld[h][k]) * (o.pos[k] - g_handWorld[h][k]); if (d < bd) { bd = d; bt = &o; } }
    for (int i = 0; i < (int)g_la.size(); i++) { if (!la_here(g_la[i], lv, room) || g_la[i].hand >= 0) continue; const float* wp = la_p(g_la[i]); float d = 0.f; for (int k = 0; k < 3; k++) d += (wp[k] - g_handWorld[h][k]) * (wp[k] - g_handWorld[h][k]); if (d < bd) { bd = d; bi = i; bt = nullptr; } }
    if (bi >= 0) { g_la.erase(g_la.begin() + bi); la_io(true); LOG("MPVR_ITEM_EDIT_DEV780: box deleted"); return "BOX DELETED"; }
    if (bt) { lw_remove(*bt); bt->on = false; LOG("MPVR_ITEM_EDIT_DEV780: weapon deleted"); return "WEAPON DELETED"; }
    return "NOTHING WITHIN 3 M";
}
float ingram_tap_axis() {   // DEV835: 1 while a press of an Ingram hand waits for the game to take its first shot
    const void* pl = player_now(); void* ar = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; const int id = ar && arsenal_active_id ? arsenal_active_id(ar) : -1; if (id != 8 && id != 9) { g_ingLatchT[0] = g_ingLatchT[1] = -1.0; return 0.f; }
    extern float g_vrTimeMul; const double lim = 0.6 / (g_vrTimeMul > 0.2f && g_vrTimeMul < 1.f ? g_vrTimeMul : g_vrTimeMul >= 1.f ? 1.f : 0.2f); bool on = false;
    for (int h = 0; h < 2; h++) if (g_ingLatchT[h] > 0.0) { if (now_s() - g_ingLatchT[h] > lim) { g_ingLatchT[h] = -1.0; LOG("MPVR_INGRAM_TAP_DEV835: hand %d: the game did not take the press", h); } else on = true; }
    return on ? 1.f : 0.f; }
static bool tap_id1604(int id) { return id == 6 || id == 10 || id == 11 || id == 14 || id == 15; }   /* the others have a rule of their own (Beretta, Uzi, pump, Deagle family) */
bool tap_id1604x(int id) { return tap_id1604(id); }
float mixed_tap1604() {   /* MPVR_MIXED_TAP_DEV1604: 1 while a press of the mixed pair's main weapon waits for the game's shot */
    if (!second_weapon_on()) return 0.f; const void* pl = player_now(); void* ar = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; const uint8_t* st = ar ? (const uint8_t*)arsenal_weapon_sets(ar) : nullptr; if (!st) return 0.f;
    if (!tap_id1604(*(const int*)(st + 0x2d0)) || *(const int*)(st + 0x2dc) <= 0) return 0.f;
    for (const GunT& g : g_gun) if (g.valid && g.ws == (const void*)st) return pr_open1501(g.left ? 0 : 1) ? 1.f : 0.f;
    return 0.f; }
static void trig_diag_774() {   // DEV774: each press of a hand that grips
    { const double now = now_s(); static double lg; for (int h = 0; h < 2; h++) if (s_prOpen1501[h] && now - s_prT1501[h] >= pr_win1501()) { s_prOpen1501[h] = false; s_prN1501[3]++; const void* pl = player_now(); const void* ar = pl ? arsenal_for_character(pl) : nullptr; const uint8_t* st = ar ? arsenal_weapon_sets((void*)ar) : nullptr; extern float g_vrTimeMul;
          LOG("MPVR_SHOT_LEDGER_DEV1501: hand %d: a press got NO shot in %.0f ms (time x%.2f, weapon %d, clips %d %d: the game never sent the shot)", h, (now - s_prT1501[h]) * 1000.0, g_vrTimeMul, ar ? arsenal_active_id((void*)ar) : -1, st ? *(const int*)(st + 0x2dc) : -1, st ? *(const int*)(st + 0x394 + 0x2dc) : -1); }
      if (now - lg > 5.0 && s_prN1501[0]) { lg = now; LOG("MPVR_SHOT_LEDGER_DEV1501: so far %d presses, %d shots, %d rescued from a drop, %d presses with no shot", s_prN1501[0], s_prN1501[1], s_prN1501[2], s_prN1501[3]); } }
    { extern double g_ingDownT[2]; extern int g_ingShots[2]; for (int h = 0; h < 2; h++) { const float v = fire_value(h ? 5 : 4); if (v >= 0.55f && g_ingDownT[h] < 0.0) { g_ingDownT[h] = now_s(); g_ingShots[h] = 0; extern double g_ingLatchT[2]; g_ingLatchT[h] = now_s(); }   /* DEV835: waits for its first shot */ else if (v < 0.3f) g_ingDownT[h] = -1.0; } }   // DEV834
    static bool down[2]; static double at[2]; const double now = now_s();
    const void* player = player_now(); const void* ar = player ? arsenal_for_character(player) : nullptr; const uint8_t* sets = ar ? arsenal_weapon_sets((void*)ar) : nullptr;
    for (int h = 0; h < 2; h++) { const float v = fire_value(h ? 5 : 4);
        if (!down[h] && v >= 0.55f && grip_held(h)) { down[h] = true; at[h] = now; s_prOpen1501[h] = true; s_prT1501[h] = now; s_prN1501[0]++;   /* MPVR_SHOT_LEDGER_DEV1501 */ LOG("MPVR_TRIG_DIAG_DEV774: hand %d press, time x%.2f, active id %d, kind %d, clips %d %d", h, g_vrTimeMul, ar ? arsenal_active_id((void*)ar) : -1, beretta_active_kind(), sets ? *(const int*)(sets + 0x2dc) : -1, sets ? *(const int*)(sets + 0x394 + 0x2dc) : -1); }
        else if (down[h] && v <= 0.30f) { down[h] = false; LOG("MPVR_TRIG_DIAG_DEV774: hand %d release after %.0f ms", h, (now - at[h]) * 1000.0); } }
}
int gun_hand_clip1131(int h, int setTo) {   /* DEV1131: the clip of the weapon set in hand h (each sawed-off its own); setTo >= 0: set it, no auto reload */
    if (!g_isInGame || !*g_isInGame || h < 0 || h > 1) return -1;
    for (int i = 0; i < 2; i++) if (g_gun[i].valid && g_gun[i].ws && g_gun[i].left == (h == 0)) { uint8_t* ws = (uint8_t*)g_gun[i].ws; const int c = *(const int*)(ws + 0x2dc);
        if (setTo >= 0 && setTo != c) { *(int*)(ws + 0x2dc) = setTo; our_w1458(ws); const int id = *(const int*)(ws + 0x2d0); gun_no_auto922(id); if (id >= 0 && id < 256) g_magOwn1111[id] = true; LOG("MPVR_SAWED_DEV1131: hand %d (weapon %d): its own clip %d -> %d", h, id, c, setTo); }
        return c; }
    return -1; }
int gun_mag_clip1071(int key, int setTo, int autoOk);
static int fam1459(int key) { return key == 2 ? 1 : key == 8 ? 7 : key; }
uint8_t* gun_hand_ws1458(int h, int key, int other) {   /* MPVR_GUN_SET_DEV1459: the arsenal set of the gun in hand h (by its family; a pair: right [0], left [1]) */
    if (!g_isInGame || !*g_isInGame || h < 0 || h > 1 || key <= 0) return nullptr; const auto pl = player_now(); void* ars = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr;
    uint8_t* sets = ars ? (uint8_t*)arsenal_weapon_sets(ars) : nullptr; if (!sets) return nullptr; uint8_t* s0 = sets; uint8_t* s1 = sets + 0x394; const int i0 = *(const int*)(s0 + 0x2d0), i1 = *(const int*)(s1 + 0x2d0); const int f = fam1459(key);
    const bool m0 = i0 >= 0 && i0 < 64 && fam1459(holster_ground_key(i0)) == f, m1 = i1 >= 0 && i1 < 64 && fam1459(holster_ground_key(i1)) == f;
    if (m0 && m1) return h == 1 ? s0 : s1; if (fam1459(other) == f) return nullptr;   /* both hands this family, the pair not formed yet: no set for either this frame */
    if (m0) return s0; if (m1) return s1; return nullptr; }
int gun_ws_clip1458(uint8_t* ws, int setTo) { if (!ws) return -1; const int c = *(const int*)(ws + 0x2dc); const int id = *(const int*)(ws + 0x2d0); if (id >= 0 && id < 256) g_magOwn1111[id] = true;   /* DEV924 leaves it */
    if (setTo >= 0 && setTo != c) { *(int*)(ws + 0x2dc) = setTo; our_w1458(ws); } return c; }
void gun_ws_raw1619(uint8_t* ws, int v) { if (ws && v >= 0) *(int*)(ws + 0x2dc) = v; }   /* MPVR_ROUND_GUARD_DEV1619: not counted as our loading */
float gun_trigger1619(int h) { return fire_value(h ? 5 : 4); }
int gun_ws_id1458(const uint8_t* ws) { return ws ? *(const int*)(ws + 0x2d0) : -1; }
void gun_slots_txt1458(char* o, int n, int k0, int k1) { const auto pl = player_now(); const void* ars = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; const uint8_t* sets = ars ? arsenal_weapon_sets(ars) : nullptr;
    const uint8_t* w0 = gun_hand_ws1458(0, k0, k1); const uint8_t* w1 = gun_hand_ws1458(1, k1, k0);
    snprintf(o, n, "active %d, sets [0] id %d clip %d [1] id %d clip %d, hand0 set %s id %d clip %d, hand1 set %s id %d clip %d", ars && arsenal_active_id ? arsenal_active_id(ars) : -1,
        sets ? *(const int*)(sets + 0x2d0) : -1, sets ? *(const int*)(sets + 0x2dc) : -1, sets ? *(const int*)(sets + 0x394 + 0x2d0) : -1, sets ? *(const int*)(sets + 0x394 + 0x2dc) : -1,
        !w0 ? "-" : w0 == sets ? "[0]" : sets && w0 == sets + 0x394 ? "[1]" : "other", gun_ws_id1458(w0), w0 ? *(const int*)(w0 + 0x2dc) : -1,
        !w1 ? "-" : w1 == sets ? "[0]" : sets && w1 == sets + 0x394 ? "[1]" : "other", gun_ws_id1458(w1), w1 ? *(const int*)(w1 + 0x2dc) : -1); }
int gun_hand_id1457(int h) {   /* MPVR_DUAL_KEEP_DEV1457: the weapon id of the set in hand h (-1: none) */
    if (!g_isInGame || !*g_isInGame || h < 0 || h > 1) return -1; for (int i = 0; i < 2; i++) if (g_gun[i].valid && g_gun[i].ws && g_gun[i].left == (h == 0)) return *(const int*)((const uint8_t*)g_gun[i].ws + 0x2d0); return -1; }
int gun_clip_size1457(int key) {   /* MPVR_DUAL_KEEP_DEV1457: the clip size of Max's weapon of that kind (-1: none) */
    if (key == 2) key = 1; else if (key == 8) key = 7; const auto pl = player_now(); if (!pl || !sw_weapon_db || !sw_clip_size) return -1; const void* ars = arsenal_for_character(pl); if (!ars) return -1;
    for (int i = 0; i < g_nPlayerWs; i++) { const uint8_t* ws = (const uint8_t*)g_playerWs[i]; if (!ws || holster_ground_key(*(const int*)(ws + 0x2d0)) != key) continue; const void* db = sw_weapon_db(ars, *(const int*)(ws + 0x2d0)); const int n = db ? sw_clip_size(db) : 0; return n > 0 && n <= 1000 ? n : -1; }
    return -1; }
int gun_mag_clip_hand1456(int h, int key, int setTo, int autoOk) {   /* MPVR_DUAL_MAG_DEV1456: a dual pair: the clip of the set in that hand */
    { int holster_hold_key1459(int); uint8_t* ws = gun_hand_ws1458(h, key, holster_hold_key1459(1 - h)); if (ws) { const int c = gun_ws_clip1458(ws, setTo); if (setTo >= 0) { if (autoOk == 0) gun_no_auto922(gun_ws_id1458(ws)); LOG("MPVR_GUN_ROUNDS_DEV1458: hand %d magazine: the set of weapon %d: clip %d -> %d", h, gun_ws_id1458(ws), c, setTo); } return c; } }   /* DEV1458: always the set in that hand */
    if (g_isInGame && *g_isInGame && h >= 0 && h < 2) for (int i = 0; i < 2; i++) if (g_gun[i].valid && g_gun[i].ws && g_gun[i].left == (h == 0)) { const int id = *(const int*)((const uint8_t*)g_gun[i].ws + 0x2d0);
        const int kk = key == 2 ? 1 : key == 8 ? 7 : key; if ((id == 4 && kk == 1) || (id == 9 && kk == 7)) { const int c = gun_hand_clip1131(h, setTo); if (setTo >= 0) LOG("MPVR_DUAL_MAG_DEV1456: hand %d: the pair (weapon %d): its own clip %d -> %d", h, id, c, setTo); return c; } }
    return gun_mag_clip1071(key, setTo, autoOk); }
int gun_clip919(int key, int setTo) {   /* DEV919: the clip of Max's weapon set of that kind (-1: none) */
    if (key == 2) key = 1; else if (key == 8) key = 7;   /* DEV925: BERETTA 2 / INGRAM 2 in one hand: the single weapon */
    for (int i = 0; i < g_nPlayerWs; i++) { uint8_t* ws = (uint8_t*)g_playerWs[i]; if (!ws || holster_ground_key(*(const int*)(ws + 0x2d0)) != key) continue;
        const int c = *(const int*)(ws + 0x2dc); if (setTo >= 0) { *(int*)(ws + 0x2dc) = setTo; our_w1458(ws); } return c; }
    return -1;
}
int gun_mag_clip1071(int key, int setTo, int autoOk) {   /* MPVR_MAGSYS_DEV1071: the clip of Max's weapon of that kind; autoOk 0: the game does not reload it, 1: it may */
    const int c = gun_clip919(key, setTo); for (int i = 0; i < g_nPlayerWs; i++) { const uint8_t* ws = (const uint8_t*)g_playerWs[i]; if (ws && holster_ground_key(*(const int*)(ws + 0x2d0)) == key) { const int id = *(const int*)(ws + 0x2d0); if (autoOk == 0) gun_no_auto922(id); else if (autoOk == 1) gun_auto_ok923(id); if (id >= 0 && id < 256) { if (autoOk == 0) g_magOwn1111[id] = true; else if (autoOk == 1) g_magOwn1111[id] = false; }   /* DEV1115: owned at once (DEV924 emptied the clip when the reload was turned off) */   /* DEV1111 */ break; } }
    LOG("MPVR_MAGSYS_DEV1071: key %d clip %d -> %d (auto %d)", key, c, setTo, autoOk); return c; }
/* MPVR_DROP_CULL_1252 */
int g_gdn1252, g_gsk1252;
static bool wall_between1253(const void* room, const float* e, const float* p) { extern bool vr_level_hit_dump(const void*, const float[3], const float[3], uint8_t[0xc0]);   /* MPVR_DROP_VIS_1253 */
    const float s = g_worldScale; const float b[3] = {p[0], p[1] + .08f * s, p[2]}; float ab[3], L = 0.f; for (int k = 0; k < 3; k++) { ab[k] = b[k] - e[k]; L += ab[k] * ab[k]; } L = sqrtf(L); if (L < .5f * s) return false;
    alignas(8) uint8_t lc[0xc0]; if (!vr_level_hit_dump(room, e, b, lc)) return false; const float* f = (const float*)lc;
    for (int q = 0; q < 2; q++) { float u = 0.f, off = 0.f; for (int k = 0; k < 3; k++) u += (f[q * 3 + k] - e[k]) * ab[k] / L; if (!(u > .02f * s && u < L - .3f * s)) continue;
        for (int k = 0; k < 3; k++) { const float d = f[q * 3 + k] - (e[k] + ab[k] / L * u); off += d * d; } if (off < .02f * s * .02f * s) return true; }
    return false; }
namespace dcull1252 { static unsigned char s_hid1253[2][64]; static unsigned s_tk1253; static int s_wall1253;   /* MPVR_DROP_VIS_1253 */
static float d2(const float* p, const CamSave& b) { float s = 0.f; for (int k = 0; k < 3; k++) { const float d = p[k] - b.pos[k]; s += d * d; } return s; }
/* marks the n nearest within r (world units) */
template <class T, class F> static void pick(const T* a, int n, const CamSave& b, F ok, bool* out, int& drawn, int& skipped) { const float R = 25.f * g_worldScale, R2 = R * R; float dd[64]; int ix[64], m = 0;   /* MPVR_DROP_VIS_1253: 25 m, walls */
    const int c = n == 48 ? 1 : 0; s_tk1253++; const void* rm = vr_max_room();
    for (int i = 0; i < n && i < 64; i++) { out[i] = false; if (!ok(a[i])) continue; const float q = d2(a[i].pos, b); if (q > R2) { skipped++; continue; }
      if ((s_tk1253 + i) % 8 == 0) s_hid1253[c][i] = wall_between1253(rm, b.pos, a[i].pos) ? 1 : 0; if (s_hid1253[c][i]) { skipped++; s_wall1253++; continue; } dd[m] = q; ix[m++] = i; }
    for (int x = 0; x < m; x++) for (int y = x + 1; y < m; y++) if (dd[y] < dd[x]) { float t = dd[x]; dd[x] = dd[y]; dd[y] = t; int u = ix[x]; ix[x] = ix[y]; ix[y] = u; }
    for (int x = 0; x < m; x++) if (x < 12) { out[ix[x]] = true; drawn++; } else skipped++; } }
void gun_ground_emit(const CamSave& base) {
    if (g_clipSet917.key) { if (now_s() > g_clipSet917.t) { LOG("MPVR_WEAPON_ROUNDS_DEV917: %d: no weapon set of Max to load", g_clipSet917.key); g_clipSet917.key = 0; }   /* DEV917 */
      else for (int i = 0; i < g_nPlayerWs; i++) { uint8_t* ws = (uint8_t*)g_playerWs[i]; const int bk925 = g_clipSet917.key == 2 ? 1 : g_clipSet917.key == 8 ? 7 : g_clipSet917.key; if (!ws || holster_ground_key(*(const int*)(ws + 0x2d0)) != bk925) continue;   /* DEV925 */
        if (*(const int*)(ws + 0x2dc) > 0) { int holster_pocket_get(int); void holster_pocket_back925(int, int); holster_pocket_back925(bk925, *(const int*)(ws + 0x2dc)); }   /* DEV925: what the game had in its clip goes back into the pocket */
        { void holster_piece_clip925(int, int); holster_piece_clip925(bk925, g_clipSet917.n); }
        { void gun_auto_ok923(int); gun_auto_ok923(*(const int*)(ws + 0x2d0)); }   /* DEV923: loaded with the enemy's clip */
        *(int*)(ws + 0x2dc) = g_clipSet917.n; our_w1458(ws); LOG("MPVR_WEAPON_ROUNDS_DEV917: %d loaded with the enemy's %d rounds (set %d)", g_clipSet917.key, g_clipSet917.n, i); g_clipSet917.key = 0; break; } }
    { static double tPrev; static float pPrev[3]; static void* bPrev; const double tn = now_s();   /* DEV903: a bullet's place at each eye's draw */
      for (auto& b : g_bullet) if (b.p) { const void* rm; float p[3]; if (!projectile_position(b.p, rm, p)) continue;
        if (b.p == bPrev && tn - tPrev < 0.025) { const float dx = p[0] - pPrev[0], dy = p[1] - pPrev[1], dz = p[2] - pPrev[2]; static double tl; if (tn - tl > 0.5) { tl = tn; LOG("MPVR_BULLET_EYES_DEV903: one bullet, two draws %.1f ms apart: it moved %.3f m between them", (tn - tPrev) * 1000.0, sqrtf(dx * dx + dy * dy + dz * dz) / g_worldScale); } }
        bPrev = b.p; tPrev = tn; memcpy(pPrev, p, 12); break; } }
    gun_dm_emit(base);
    { void armory_game_tick(); armory_game_tick(); }   // DEV344
    small_emit(base);   // DEV248
    ammo_frame(base);   // DEV254
    { static double t766; if (now_s() - t766 > 0.5) { t766 = now_s(); gun_enc_action(7); } } enc::frame(base);   // DEV251 / DEV766: the row follows the scene marked
    mpe_pc_drawn();   // MPVR_PCSAFE_DEV1051
    kclog_tick();   /* MPVR_KCLOG_DEV1055 */
    ragna_markers(base);   // DEV310
    char_hooks_once();   // DEV764
    // DEV190: a failed press must be diagnosable even with no eligible item nearby.
    { static bool logged[2];for(int h=0;h<2;h++){
        if(!grip_held(h)){logged[h]=false;continue;}
        if(logged[h]||!gun_world_grab_requested(h))continue;logged[h]=true;
        float nearest=1.e30f;int key=0;const char* kind="none";float point[3];
        const void* rm=vr_max_room();const double tn=now_s();
        for(const auto& g:g_ground)if(g.item&&g.room==rm&&tn-g.t<.3){
            float d2=0;for(int k=0;k<3;k++){float d=g_handWorld[h][k]-g.pos[k];d2+=d*d;}
            if(d2<nearest){nearest=d2;key=g.key;kind="native ground";memcpy(point,g.pos,12);}
        }
        for(const auto& t:g_thrown)if(t.on&&t.room==rm&&!(t.oRoom&&t.oRoom!=rm&&!(t.drop&&t.phys890))){   /* DEV832 / DEV893 / DEV901 */
            float d2=0;for(int k=0;k<3;k++){float d=g_handWorld[h][k]-t.pos[k];d2+=d*d;}
            if(d2<nearest){nearest=d2;key=t.key;kind=t.drop?"enemy drop":"player throw";memcpy(point,t.pos,12);}
        }
        const bool blocked=key&&rm&&vr_level_blocked(rm,g_handWorld[h],point);
        { int holster_hold_key1146(int); int holster_dm_hand1146(); int holster_pk_hand1146(); int mpvr_book_hand(int); bool gun_item_in_hand(int);   /* MPVR_PICKUP_WHY_1146 */
          LOG("MPVR_PICKUP_WHY_1146: hand %d: holster key %d, Discman hand %d, painkiller hand %d, item %d, nb %d, book %d",h,holster_hold_key1146(h),holster_dm_hand1146(),holster_pk_hand1146(),(int)gun_item_in_hand(h),gun_nb_type(h),mpvr_book_hand(h)); }
        LOG("MPVR_PICKUP_DEV190: fresh hand %d tracked %d free %d nearest key %d kind %s origin-distance %.3f m blocked %d hand-age %.3f s native-query-age %.3f s",h,g_handWorldValid[h],holster_hand_free(h),key,kind,key?sqrtf(nearest)/g_worldScale:-1.f,blocked,tn-g_handWorldT,tn-g_lastAskT);
    }}
    // One diagnostic per grip press/state change, not per frame.
    { static bool held[2]; static int lastState[2]={-1,-1};
      for(int h=0;h<2;h++) {
        const bool grip=grip_held(h);
        if(!grip){held[h]=false;lastState[h]=-1;g_renderPickupAttempt[h]=nullptr;s_pull1163[h].item=nullptr;continue;}   /* MPVR_WEAPON_MAGNET_1163: let go = no pull */
        float nearest=1e30f,vertical=0;int key=0;
        for(const auto& g:g_ground)if(g.item && g.room==vr_max_room() && now_s()-g.t<.1) {
            float d2=0;for(int k=0;k<3;k++){float d=g_handWorld[h][k]-g.pos[k];d2+=d*d;}
            if(d2<nearest){nearest=d2;vertical=g_handWorld[h][1]-g.pos[1];key=g.key;}
        }
        const int state=(g_handWorldValid[h]?0:1)|(holster_hand_free(h)?0:2)|
                        (nearest<.35f*.35f*g_worldScale*g_worldScale?0:4)|(key?0:8);
        if(key && nearest<1.5f*1.5f*g_worldScale*g_worldScale && (!held[h] || lastState[h]!=state)) {
            LOG("MPVR_PICKUP_DIAG_DEV186: hand %d key %d distance %.3f m vertical %.3f m state %d [1=untracked 2=hand occupied 4=out of reach 8=no visible item] native-query age %.2f s",h,key,sqrtf(nearest)/g_worldScale,vertical/g_worldScale,state,now_s()-g_lastAskT);
            lastState[h]=state;
        }
        held[h]=true;
      }
    }
    { extern float g_rsW2T[12]; const float z0[3] = {0.f, 0.f, 0.f}; world_to_track(base, z0, false, g_rsW2T + 9); for (int a = 0; a < 3; a++) { const float ax[3] = {a == 0 ? 1.f : 0.f, a == 1 ? 1.f : 0.f, a == 2 ? 1.f : 0.f}; world_to_track(base, ax, true, g_rsW2T + a * 3); } }   /* DEV1019 */
    holster_ground_begin();
    { const double tn = now_s(); for (const auto& e : g_npcHd) { if (!e.set || e.key < 0 || tn - e.t > 0.1 || gun_ce_weapon_hidden(e.owner)) continue;   // DEV583, DEV595
        float R[9], P0[3], M[12], local[12], pose[12]; if (!weapon_frame((void*)e.set, R, P0) || !ground_room_matrix((const uint8_t*)e.owner + 0x34, M, nullptr)) continue; rag1616_gun(e.owner, e.set, R, P0);   // DEV587: once a frame: the same place for both eyes
        memcpy(local, R, 36); memcpy(local + 9, P0, 12); ground_transform(local, M, pose);
        { static const void* seenHd[64]; static int nh; bool k = false; for (int i = 0; i < nh; i++) k |= seenHd[i] == e.set; if (!k && nh < 64) { seenHd[nh++] = e.set; LOG("MPVR_NPC_WEAPON_DEV588: set %p draws HD key %d | frame X %.3f %.3f %.3f Y %.3f %.3f %.3f Z %.3f %.3f %.3f at %.2f %.2f %.2f", e.set, e.key, R[0], R[1], R[2], R[3], R[4], R[5], R[6], R[7], R[8], P0[0], P0[1], P0[2]); } }
        float p[3], a[3][3]; world_to_track(base, pose + 9, false, p);
        for (int i = 0; i < 3; i++) { world_to_track(base, pose + i * 3, true, a[i]); const float l = sqrtf(a[i][0] * a[i][0] + a[i][1] * a[i][1] + a[i][2] * a[i][2]); if (l > 1e-6f) for (float& c : a[i]) c /= l; }
        for (int k = 0; k < 3; k++) { a[0][k] = -a[0][k]; a[2][k] = -a[2][k]; } { extern float g_remFr[64][13]; extern int g_remNFr; const int nFr = g_remNFr; holster_world_model(p, a[0], a[1], a[2], e.key); if (g_remNFr > nFr) g_remFr[g_remNFr - 1][12] += 10.f; } } }   // + 10: an enemy's: its own calibration
    { extern float g_burnP[3]; extern double g_burnT; void armory_burn_snd(const float*, float); const double tb = now_s() - g_burnT; if (tb < 8.0) { float tp[3]; world_to_track(base, g_burnP, false, tp); armory_burn_snd(tp, (float)((8.0 - tb) / 1.5)); } }   // DEV816: the Molotov's fire on the ground
    { int armory_wd_play(int, const float*, float, bool); void armory_wd_move(int, const float*); static float wp[9][3]; static double wt[9]; const double tw = now_s();   // DEV811: each take's place in the world, heard where it lies as Max moves
      for (int i = 0; i < g_wdN; i++) { float tp[3]; world_to_track(base, g_wdPend[i].p, false, tp); const int c = armory_wd_play(g_wdPend[i].key, tp, g_wdPend[i].sp / 3.f, false); if (c >= 0) { memcpy(wp[c], g_wdPend[i].p, 12); wt[c] = tw; } } g_wdN = 0;
      for (int c = 0; c < 9; c++) if (tw - wt[c] < 1.5) { float tp[3]; world_to_track(base, wp[c], false, tp); armory_wd_move(c, tp); } }   // DEV810
    {   // MPVR_THROW_WORLD_0910 (also with PICK UP WEAPONS BY HAND off)
        const double tn = now_s();
        { static double tg; if (tn - tg > 0.004) { tg = tn; gren_update(); } }   // DEV660
        for (auto& t : g_thrown) if (t.on && t.exPend) { const int eh = t.exPend - 1; t.exPend = 0; if (eh >= 0 && eh < 2 && g_heldRp[eh] == armory_rep_of(t.key) && g_heldRp[eh] >= 0) { track_to_world(base, g_heldM[eh], t.ex); t.hasEx = true; LOG("MPVR_EXACT_DEV782: weapon %d kept as drawn in hand %d", t.key, eh); } }
        { static unsigned lastFrame; if (lastFrame != g_stereoFrame773) { lastFrame = g_stereoFrame773; trig_diag_774(); la_step(); if (tn - g_thrownT > 0.004) { thrown_step(g_thrownT + (tn - g_thrownT) * 0.5); thrown_step(tn); } }   // DEV773: once per frame, before the first eye: one position for both eyes (two half steps: the fall as before)
          else { static double told; if (tn - told > 1.0) for (const auto& t : g_thrown) if (t.on && t.drop && !t.rest) { told = tn; LOG("MPVR_DROP_STEREO_DEV773: weapon %d is falling, this draw %.1f ms after its step, same position (before: stepped again if > 4 ms)", t.key, (tn - g_thrownT) * 1000.0); break; } } }
        const void* room = vr_max_room();
        static bool thOk1252[64]; static int dn1252, sk1252; extern int g_gdn1252, g_gsk1252; int& gdn1252 = g_gdn1252; int& gsk1252 = g_gsk1252; static double tl1252; const int nth1252 = (int)(sizeof g_thrown / sizeof g_thrown[0]);   /* MPVR_DROP_CULL_1252 */
        dcull1252::pick(g_thrown, nth1252, base, [&](const auto& t) { return t.on && !(t.room != room || (t.oRoom && t.oRoom != room && !(t.drop && t.phys890))); }, thOk1252, dn1252, sk1252);
        if (now_s() - tl1252 > 5.0) { tl1252 = now_s(); LOG("MPVR_DROP_CULL_1252 MPVR_DROP_VIS_1253: thrown / dropped weapons drawn %d, skipped %d; lying weapons drawn %d, skipped %d; of the skipped behind a wall %d (per eye, 5 s)", dn1252, sk1252, gdn1252, gsk1252, dcull1252::s_wall1253); dn1252 = sk1252 = gdn1252 = gsk1252 = 0; dcull1252::s_wall1253 = 0; }
        for (auto& t : g_thrown) {
            if (t.on && t.vis880 >= 0 && !g_thrown[t.vis880].on) { t.vis880 = -1; t.t0 = now_s(); t.pair2_894 = true; LOG("MPVR_PAIR_DROP_DEV891: the first of the pair was taken: the second %d stays where it lies, a drop of its own", t.key); }   /* DEV891 */
            if ((t.vis880 >= 0 || t.pair879) && now_s() - t.t0 < 4.0) { static double tl882[32]; const int ti = (int)(&t - g_thrown); if (now_s() - tl882[ti] > 0.2) { tl882[ti] = now_s();   /* DEV882 */
                LOG("MPVR_PAIR_DIAG_DEV882: %s %d (slot %d): on %d, room ok %d (own room ok %d), rest %d, at %.2f %.2f %.2f, ammo box %d, exact %d", t.vis880 >= 0 ? "second" : "first", t.key, ti, (int)t.on, (int)(t.room == room), (int)(!t.oRoom || t.oRoom == room), (int)t.rest, t.pos[0], t.pos[1], t.pos[2], (int)(t.drop && holster_extra_pair(t.key) && !holster_beretta_spare_ok(t.key)), (int)t.hasEx); } }
            if (!t.on || t.room != room || (t.oRoom && t.oRoom != room && !(t.drop && t.phys890))) continue;
            if (!thOk1252[&t - g_thrown] && !(t.on && !t.rest && now_s() - t.t0 < 3.0)) continue;   /* MPVR_DROP_CULL_1252: far or past the 10 nearest (a falling one always) */   // DEV833 / DEV893 / DEV901: an enemy's drop from every room, other resting weapons only in their own room
            float p[3], a[3][3];
            float tax1164[3][3]; memcpy(tax1164, t.ax, sizeof tax1164);
            { float dp[3] = {t.pos[0], t.pos[1] - t.lift, t.pos[2]}; for (int h = 0; h < 2; h++) { const float e = g_handWorldValid[h] ? pull_e1163(h, &t) : 0.f; if (e > 0.f) { pull_turn1164(e, t.pos, g_handWorld[h], tax1164); for (int k = 0; k < 3; k++) dp[k] += (g_handWorld[h][k] - dp[k]) * e; } } world_to_track(base, dp, false, p); }   // DEV219   /* MPVR_WEAPON_MAGNET_1163/1164 */
            for (int i = 0; i < 3; i++) { world_to_track(base, tax1164[i], true, a[i]); const float l = sqrtf(a[i][0] * a[i][0] + a[i][1] * a[i][1] + a[i][2] * a[i][2]); if (l > 1e-6f) for (float& c : a[i]) c /= l; }
            memcpy(t.track, p, 12); t.trackT = tn; memcpy(g_thrownZ[&t - g_thrown], a[2], 12);   // DEV477
            { extern float g_remFr[64][13]; extern int g_remNFr; if (t.hasEx && g_remNFr < 64) { float* d = g_remFr[g_remNFr++]; exact_to_track(base, t.ex, d); d[12] = (float)(armory_rep_of(t.key) + 20); { extern bool g_remFrAnton[64]; extern int g_remFrVar[64]; int holster_world_var1257(int); const int v1189 = !t.drop || g_classic936 ? holster_world_var1257(t.key) : 0;   /* DEV1257 */ g_remFrVar[g_remNFr - 1] = v1189; g_remFrAnton[g_remNFr - 1] = v1189 == 1; }   /* MPVR_VARIANT_DEV1189 */ continue; } }   // DEV782
            if (t.drop && holster_extra_pair(t.key) && !holster_beretta_spare_ok(t.key)) holster_ammo_mesh(p, a[2], t.rest ? holster_model_below(t.key, t.ax) : 0.f, t.key);   // DEV231: the ammo box
            else { { extern int g_frAntonCtx; int holster_world_var1257(int); int armory_variant_key(int); g_frAntonCtx = t.var1332 >= 0 ? t.var1332 : holster_world_var1257(t.key); { extern bool g_frWorld1331; g_frWorld1331 = true; } }   /* MPVR_GAME_REST_DRAW_1331 */   /* MPVR_GROUND_OWN_1237: lying / dropped: the variant the hand will get, never the loadout's */   /* MPVR_GROUND_VAR_1229 */   /* DEV1257 */   /* MPVR_VARIANT_DEV1189 */ holster_world_model(p, a[0], a[1], a[2], t.key); { extern int g_frAntonCtx; g_frAntonCtx = -1; extern bool g_frWorld1331; g_frWorld1331 = false; }   /* DEV1170 */   // flying, or lying on its side (set when it settled)
            }   // DEV880: 8.79's copy beside it removed
            if (g_surfDbg > 0.5f && g_spot.valid && g_spot.t == &t && t.rest) {   // DEV213 markers: red = engine collision under it, green = the model's lowest point
                const float lo[3] = {t.pos[0], t.pos[1] - holster_model_below(t.key, t.ax) * g_worldScale, t.pos[2]}, co[3] = {t.pos[0], g_spot.coll, t.pos[2]};
                float q[3]; world_to_track(base, lo, false, q); holster_marker(q, false);
                if (isfinite(g_spot.coll)) { world_to_track(base, co, false, q); holster_marker(q, true); }
            }
        }
    }
    { static unsigned lf; static int eye, armed; static double t0; if (lf != g_stereoFrame773) { lf = g_stereoFrame773; eye = 0; } else eye++; const double tn = now_s(); bool falling = false; for (const auto& t : g_thrown) falling |= t.on && t.drop && !t.rest;
      if (falling && eye == 0 && tn - t0 > 0.5) { t0 = tn; armed = 2; }
      if (armed > 0) { armed--; extern float g_remFr[64][13]; extern int g_remNFr; char b[300]; int o = snprintf(b, sizeof b, "eye %d, %d entries:", eye, g_remNFr); for (int i = 0; i < g_remNFr && i < 6 && o < 260; i++) o += snprintf(b + o, sizeof b - o, " [%d %.3f %.3f %.3f]", (int)g_remFr[i][12], g_remFr[i][0], g_remFr[i][1], g_remFr[i][2]); LOG("MPVR_FALL_EYES_DEV797: %s", b); } }
    if (g_modHandPickup < 0.5f) return;
    const double now = now_s();
    static decltype(g_ground) ground1621; static decltype(g_amIt) amIt1621; static decltype(g_small) small1621; static unsigned eyes1621 = ~0u, eyesS1621 = ~0u;   /* MPVR_ITEM_STEREO_DEV1621: their places come while an eye is being rendered: the first eye had the last frame's, the second this one's */
    if (eyes1621 != g_stereoFrame773) { eyes1621 = g_stereoFrame773; memcpy(&ground1621, &g_ground, sizeof g_ground); memcpy(&amIt1621, &g_amIt, sizeof g_amIt); }
    else { static double tl; float mx = 0.f; int key = 0; for (int i = 0; i < 48; i++) if (g_ground[i].item && g_ground[i].item == ground1621[i].item && now - g_ground[i].t < 0.1) { float d = 0.f; for (int k = 0; k < 3; k++) d += (g_ground[i].pos[k] - ground1621[i].pos[k]) * (g_ground[i].pos[k] - ground1621[i].pos[k]); if (d > mx) { mx = d; key = g_ground[i].key; } } if (sqrtf(mx) > 0.002f * g_worldScale && now - tl > 0.5) { tl = now; LOG("MPVR_ITEM_STEREO_DEV1621: the game's %d moves: the eyes would have been %.1f cm apart, now one place", key, sqrtf(mx) / g_worldScale * 100.f); } }
    static bool gOk1252[48]; { extern int g_gdn1252, g_gsk1252; dcull1252::pick(ground1621, 48, base, [&](const auto& g) { return g.item && g.room == vr_max_room() && now - g.t <= 0.3; }, gOk1252, g_gdn1252, g_gsk1252); }   /* MPVR_DROP_CULL_1252 */
    for (const auto& g : ground1621) {
        if (!g.item || g.room != vr_max_room() || now - g.t > 0.3) continue;
        if (!gOk1252[&g - ground1621]) continue;   /* MPVR_DROP_CULL_1252 */
        { bool still = false; for (const auto& q : g_ground) still |= q.item == g.item; if (!still) continue; }
        float p[3], a[3][3];
        float gax1164[3][3]; memcpy(gax1164, g.ax, sizeof gax1164);
        { float gw[3] = {g.pos[0], g.pos[1], g.pos[2]}; for (int h = 0; h < 2; h++) { const float e = g_handWorldValid[h] ? pull_e1163(h, g.item) : 0.f; if (e > 0.f) { pull_turn1164(e, g.pos, g_handWorld[h], gax1164); for (int k = 0; k < 3; k++) gw[k] += (g_handWorld[h][k] - gw[k]) * e; } } world_to_track(base, gw, false, p); }   /* MPVR_WEAPON_MAGNET_1163/1164: on its way to the hand, turning */
        for (int i = 0; i < 3; i++) { world_to_track(base, gax1164[i], true, a[i]); const float l = sqrtf(a[i][0] * a[i][0] + a[i][1] * a[i][1] + a[i][2] * a[i][2]); if (l > 1e-6f) for (float& c : a[i]) c /= l; }
        if (holster_extra_pair(g.key) && !holster_beretta_spare_ok(g.key)) holster_ammo_mesh(p, a[2], holster_model_below(g.key, g.ax), g.key);   // DEV231
        else { extern int g_frAntonCtx; int armory_variant_key(int); int holster_world_var1257(int); g_frAntonCtx = holster_world_var1257(g.key); { extern bool g_frWorld1331; g_frWorld1331 = true; holster_world_model(p, a[0], a[1], a[2], g.key); g_frWorld1331 = false; } g_frAntonCtx = -1;   /* MPVR_GAME_REST_DRAW_1331 */   /* MPVR_GROUND_OWN_1237 */   /* MPVR_GROUND_VAR_1229: as it will be in the hand */
            static int lk = -1, lv = -9; const int v = holster_world_var1257(g.key); if (g.key != lk && armory_variant_key(g.key) != v) LOG("MPVR_GROUND_OWN_1237: key %d lying in the level drawn as ITS OWN weapon (variant %d), not as the loadout's variant %d", g.key, v, armory_variant_key(g.key)); if (g.key != lk || v != lv) { lk = g.key; lv = v; LOG("MPVR_GROUND_VAR_1229: key %d lying in the level drawn as variant %d (the one the hand gets)", g.key, v); } }   // exactly as the game places it
    }
    if (const uint8_t* pl1012 = player_now()) for (auto& hi : g_heldItems) { if (!hi.item || hi.hand < 0) continue; for (auto& g : g_small) if (g.item == hi.item && now - g.t > 0.03) { void* it = hi.item; const int h = hi.hand, kd = g.kind; if (g_handWorldValid[h] && now - g_handWorldT < 0.25 && pickup_item_in_room(it)) { hk_item_pickup(it, (void*)pl1012); if (held_find(it) && pickup_item_in_room(it)) { g.room = vr_max_room(); g.t = now; small_held_place(g, kd, h, g_worldScale); hi.seen = now; static double tl; if (now - tl > 3.0) { tl = now; LOG("MPVR_HELD_ROOM_DEV1012: the game does not draw the item in hand %d (its room): placed at the hand", h); } } } break; } }   /* DEV1012 */
    toss_pose1357(base);   /* MPVR_TOSS_1357 */
    g_amNFr = 0; for (const auto& e : amIt1621) {   // DEV497: the custom ammo models this eye
        if (!e.item || e.room != vr_max_room() || now - e.t > 0.3 || g_amNFr >= 24) continue; float* d = g_amFr[g_amNFr++]; world_to_track(base, e.pos, false, d);
        for (int i = 0; i < 3; i++) { world_to_track(base, e.ax[i], true, d + 3 + i * 3); float* a = d + 3 + i * 3; const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); if (l > 1e-6f) for (int k = 0; k < 3; k++) a[k] /= l; }
        d[12] = (float)e.type; { const HeldItem* hi = e.held ? held_find(e.item) : nullptr; d[13] = hi ? 1.f + (float)hi->hand : e.held ? 1.f : 0.f; }   /* DEV561: + which hand */ memcpy(d + 14, e.lo, 12); memcpy(d + 17, e.hi, 12); d[20] = (float)(1000 + (int)(&e - amIt1621)); }   /* DEV621: which item */
    { for (int si = 0; si < 24 && g_amNFr < 24; si++) { const auto& e = g_npcHd[si]; if (!e.set || e.key != -32 || now - e.t > 0.1 || gun_ce_weapon_hidden(e.owner)) continue;   // DEV647: in an enemy's hand
          float R[9], P0[3], M[12], local[12], pose[12]; if (!weapon_frame((void*)e.set, R, P0) || !ground_room_matrix((const uint8_t*)e.owner + 0x34, M, nullptr)) continue; rag1616_gun(e.owner, e.set, R, P0); memcpy(local, R, 36); memcpy(local + 9, P0, 12); ground_transform(local, M, pose);
          float* d = g_amFr[g_amNFr++]; world_to_track(base, pose + 9, false, d); for (int i = 0; i < 3; i++) { float* a = d + 3 + i * 3; world_to_track(base, pose + i * 3, true, a); const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); if (l > 1e-6f) for (int k = 0; k < 3; k++) a[k] /= l; if (i != 1) for (int k = 0; k < 3; k++) a[k] = -a[k]; }
          d[12] = 32.f; d[13] = 0.f; for (int k = 14; k < 20; k++) d[k] = 0.f; d[14] = 1.f; d[17] = -1.f; d[20] = (float)(3000 + si); }
      extern float g_molotovHd; int am_model_of(int); for (int ti = 0; ti < 8 && g_amNFr < 24; ti++) { const auto& th = g_thr[ti]; if (!th.p || th.fired || am_model_of(th.mol ? 32 : 31) <= 0 || (th.mol && g_molotovHd <= 0.5f)) continue;   /* DEV660: + a grenade */   // DEV647: flying, turning end over end
          const void* prm = nullptr; float wp[3], tp[3]; if (!projectile_position(th.p, prm, wp) || !projectile_point_in(prm, vr_max_room(), wp, tp)) continue; float* d = g_amFr[g_amNFr++]; world_to_track(base, tp, false, d); const float an = (float)(now - th.t0) * 9.f, ca = cosf(an), sa = sinf(an); d[3] = 1.f; d[4] = 0.f; d[5] = 0.f; d[6] = 0.f; d[7] = ca; d[8] = sa; d[9] = 0.f; d[10] = -sa; d[11] = ca;
          d[12] = th.mol ? 32.f : 31.f; d[13] = 0.f; for (int k = 14; k < 20; k++) d[k] = 0.f; d[14] = 1.f; d[17] = -1.f; d[20] = (float)(4000 + ti); } }
    { /* MPVR_GAME_MAG_DEV1067 */ struct VMag { bool on; int type, rnd, hand; float pos[3], vel[3], rot[9]; bool rest; const void* room; }; static VMag vm[8]; static bool noMag[16], tPrev[2], gPrev[2]; static double last; static float hPrev[2][3];
      bool grip_held(int); extern int g_repHeld[2]; extern double g_repHeldT[2]; int gun_clip919(int, int); void gun_no_auto922(int); void gun_auto_ok923(int);
      const double tn = now_s(); const float dt = (float)fminf(0.05, fmax(0.0, tn - last)); const bool step = tn - last > 0.004; if (step) last = tn; const float s = g_worldScale; const void* room = vr_max_room();
      auto wsid = [](int key) { for (int i = 0; i < g_nPlayerWs; i++) { const uint8_t* ws = (const uint8_t*)g_playerWs[i]; if (ws && holster_ground_key(*(const int*)(ws + 0x2d0)) == key) return *(const int*)(ws + 0x2d0); } return -1; };
      { float M[16]; int ty, rn, mi7; bool magsys_drop1071(float*, int*, int*, int*, bool); while (magsys_drop1071(M, &ty, &rn, &mi7, true)) { float ex[12]; track_to_world(base, M, ex); int fi = -1; for (int i = 0; i < 8; i++) if (!vm[i].on) { fi = i; break; } if (fi < 0) fi = 0;   /* DEV1071: a let-go magazine where it was */
          VMag& m = vm[fi]; m = VMag(); m.on = true; m.type = ty; m.rnd = rn; m.hand = -1; memcpy(m.pos, ex, 12); for (int r = 0; r < 3; r++) { const float* a = ex + 3 + r * 3; const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) + 1e-9f; for (int k = 0; k < 3; k++) m.rot[r * 3 + k] = a[k] / l; } m.room = room; } }
      if (step && !g_classic936 && player_now()) { HostInput in; host_get_input(&in);
        for (int h = 0; h < 2; h++) { const bool tr = in.axes[h ? 5 : 4] > 0.6f, te = tr && !tPrev[h], gp = grip_held(h), ge = gp && !gPrev[h]; tPrev[h] = tr; gPrev[h] = gp; if (!g_handWorldValid[h]) continue;
          const float* hp = g_handWorld[h]; float hv[3]; for (int k = 0; k < 3; k++) { hv[k] = dt > 1e-4f ? (hp[k] - hPrev[h][k]) / dt : 0.f; hPrev[h][k] = hp[k]; }
          int held = -1; for (int i = 0; i < 8; i++) if (vm[i].on && vm[i].hand == h) held = i;
          const int G = 1 - h, rp = now_s() - g_repHeldT[G] < 0.25 ? g_repHeld[G] : -1, key = rp == 2 ? 1 : rp == 1 ? 3 : 0, mt = rp == 2 ? 20 : 22;
          float wp[3] = {0, 0, 0}, d2 = 1e9f; if (key && g_handWorldValid[G]) { d2 = 0.f; for (int k = 0; k < 3; k++) { wp[k] = g_handWorld[G][k] - g_handWorldRot[G][3 + k] * 0.08f * s; d2 += (hp[k] - wp[k]) * (hp[k] - wp[k]); } }
          if (false && held < 0 && key && te && !noMag[key] && d2 < 0.12f * 0.12f * s * s) { const int c = gun_clip919(key, -1); int fi = -1; for (int i = 0; i < 8; i++) if (!vm[i].on) { fi = i; break; } if (fi < 0) fi = 0;
            if (c >= 0) { gun_clip919(key, 0); gun_no_auto922(wsid(key)); noMag[key] = true; VMag& m = vm[fi]; m = VMag(); m.on = true; m.type = mt; m.rnd = c; m.hand = h; memcpy(m.pos, hp, 12); m.room = room; host_haptic(40); LOG("MPVR_GAME_MAG_DEV1067: hand %d took the magazine out of key %d: %d rounds", h, key, c); continue; } }
          if (held < 0 && (ge || te)) { int bi = -1; float bd = 0.12f * 0.12f * s * s; for (int i = 0; i < 8; i++) { if (!vm[i].on || vm[i].hand >= 0) continue; float e = 0.f; for (int k = 0; k < 3; k++) e += (vm[i].pos[k] - hp[k]) * (vm[i].pos[k] - hp[k]); if (e < bd) { bd = e; bi = i; } } if (bi >= 0) { float ex[12], d16[12], M[16]; memcpy(ex, vm[bi].pos, 12); memcpy(ex + 3, vm[bi].rot, 36); exact_to_track(base, ex, d16); for (int c = 0; c < 3; c++) { const float* a = d16 + 3 + c * 3; const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) + 1e-9f; for (int k = 0; k < 3; k++) M[c * 4 + k] = a[k] / l; M[c * 4 + 3] = 0.f; } memcpy(M + 12, d16, 12); M[15] = 1.f;
            bool magsys_take1071(int, int, int, const float*); if (magsys_take1071(h, vm[bi].type, vm[bi].rnd, M)) { vm[bi].on = false; host_haptic(20); } } }   /* DEV1071: taken where it lies */
          if (held >= 0) { VMag& m = vm[held];
            if (false && key && noMag[key] && m.type == mt && d2 < 0.07f * 0.07f * s * s) { gun_clip919(key, m.rnd); gun_auto_ok923(wsid(key)); noMag[key] = false; LOG("MPVR_GAME_MAG_DEV1067: magazine in key %d: %d rounds", key, m.rnd); m.on = false; host_haptic(70); continue; }
            if (!gp && in.axes[h ? 5 : 4] < 0.3f) { m.hand = -1; memcpy(m.vel, hv, 12);   /* DEV1070: the trigger holds it too */ m.rest = false; continue; }
            memcpy(m.pos, hp, 12); memcpy(m.rot, g_handWorldRot[h], 36); m.room = room; } } }
      if (step) for (auto& m : vm) if (m.on && m.hand < 0 && !m.rest) { const float fy = floor_y(m.room, m.pos[0], m.pos[1], m.pos[2], s); if (isfinite(fy)) m.pos[1] = fy + 0.01f * s; m.rest = true; }
      int am_model_of(int); for (int i = 0; i < 8 && g_amNFr < 24; i++) { const VMag& m = vm[i]; if (!m.on || m.room != vr_max_room() || am_model_of(m.type) <= 0) continue; float* d = g_amFr[g_amNFr++]; world_to_track(base, m.pos, false, d);
        for (int r = 0; r < 3; r++) { float* a = d + 3 + r * 3; world_to_track(base, m.rot + r * 3, true, a); const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); if (l > 1e-6f) for (int k = 0; k < 3; k++) a[k] /= l; else a[r] = 1.f; }
        d[12] = (float)m.type; d[13] = m.hand >= 0 ? 1.f + (float)m.hand : 0.f; for (int k = 14; k < 20; k++) d[k] = 0.f; d[14] = 1.f; d[17] = -1.f; d[20] = (float)(5000 + i); } }
    { static const int kSmallType[4] = {0, 30, 31, 32}; static const float kId[3][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}}; if (eyesS1621 != g_stereoFrame773) { eyesS1621 = g_stereoFrame773; memcpy(&small1621, &g_small, sizeof g_small); } for (int si = 0; si < 48 && g_amNFr < 24; si++) {   // DEV625: the small items with an HD model
        const auto& g = small1621[si]; const int ty = g.item ? kSmallType[g.kind & 3] : 0; if (!ty || am_model_of(ty) <= 0 || g.room != vr_max_room() || now - g.t > 0.25) continue; float* d = g_amFr[g_amNFr++]; world_to_track(base, g.pos, false, d); const float (*ax)[3] = g.hasAx ? g.ax : kId;
        for (int i = 0; i < 3; i++) { float* a = d + 3 + i * 3; world_to_track(base, ax[i], true, a); const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); if (l > 1e-6f) for (int k = 0; k < 3; k++) a[k] /= l; }
        const HeldItem* hi = held_find(g.item); d[12] = (float)ty; d[13] = hi ? 1.f + (float)hi->hand : 0.f; for (int k = 14; k < 20; k++) d[k] = 0.f; d[14] = 1.f; d[17] = -1.f; d[20] = (float)(2000 + si); } }
    nb_frames(base);   // DEV665
    la_frames(base);   // DEV780
    { extern bool holster_lighter_frame(float*); if (g_amNFr < 24 && holster_lighter_frame(g_amFr[g_amNFr])) g_amNFr++; }   // DEV609
    item_frame();   // DEV323
    for(auto& g_held:g_heldItems){
    if (g_held.item && now - g_held.seen > 1.0) item_drop(g_held);   // walked away from it: back on the ground
    if (const int hk = g_held.item && now - g_handWorldT < 0.25 ? ground_key(g_held.item) : 0) {   // MPVR_EXTRA_GUN_0910: a weapon held only for its ammo: its model in the hand
        const float* c = g_handWorldRot[g_held.hand];   // rows right, up, forward
        const float back[3] = {-c[6], -c[7], -c[8]};
        float p[3], a[3][3];
        world_to_track(base, g_handWorld[g_held.hand], false, p);
        world_to_track(base, c, true, a[0]); world_to_track(base, c + 3, true, a[1]); world_to_track(base, back, true, a[2]);
        for (auto& v : a) { const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (l > 1e-6f) for (float& x : v) x /= l; }
        holster_world_model(p, a[0], a[1], a[2], hk);
    }
    }
}
// MPVR_AMMO_LATER_0910: the ammo a weapon from the ground brings waits with the weapon until it is put on the body
static struct { int id, amount; } g_ammoLater[HOLSTER_KEY_COUNT];
static void* ammo_inv(int id) {
    static auto accessInv = (void* (*)(void*, int))dlsym(g_lib, "_ZN15X_WeaponArsenal21accessWeaponInventoryEi");
    const uint8_t* pl = player_now(); void* ar = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr;
    return ar && accessInv && id >= 0 ? accessInv(ar, id) : nullptr;
}
static int ammo_pocket(void* inv) { static auto get = (int (*)(const void*))dlsym(g_lib, "_ZNK17X_WeaponInventory13getPocketAmmoEv"); return inv && get ? get(inv) : -1; }
static void ammo_set_pocket(void* inv, int n) { { void pk_known1453(void*, int); pk_known1453(inv, n); } static auto set = (void (*)(void*, int))dlsym(g_lib, "_ZN17X_WeaponInventory13setPocketAmmoEi"); if (inv && set) set(inv, n); }
static int ammo_item_id(const void* item) { const uint8_t* sh; memcpy(&sh, (const uint8_t*)item + 0x1f4, sizeof sh); return sh ? *(const int*)(sh + 0x6c) : -1; }
void gun_add_item(int id, int n) {   // DEV364: grenades / Molotovs / painkillers: available, with n more
    static auto setGun = (void (*)(void*, int, bool))dlsym(g_lib, "_ZN17X_WeaponInventory15setGunAvailableEib");
    void* inv = ammo_inv(id); if (!inv) return; if (setGun) setGun(inv, id, true); const int p = ammo_pocket(inv); if (p >= 0) ammo_set_pocket(inv, p + n);
}

// DEV665: a grenade / Molotov from the belt holster: no item of the level behind it: in a hand, then its own flight (keys 1900 + i)
struct NbOne { const void* own; /* MPVR_MOL_ROOM_1358 */ bool on, rest; int hand, type; float pos[3], vel[3], ax[3][3], below; const void* room; double offT; float w[3]; };   // DEV737: w = spin (world, rad/s)
static NbOne g_nb[8]; static int g_nbNext; extern int g_nbLastPocket[3];
int gun_pocket_of(int id) { const int n = ammo_pocket(ammo_inv(id)); return n > 0 ? n : 0; }
int gun_nb_type(int h) { for (const NbOne& n : g_nb) if (n.on && n.hand == h) return n.type; return 0; }
bool gun_nb_take(int h, int type) {
    const int id = type == 31 ? 12 : 13; void* inv = ammo_inv(id); const int have = ammo_pocket(inv); if (have <= 0) { host_haptic(10); LOG("MPVR_BELT_NADE_DEV665: none of type %d", type); return false; }
    for (int k = 0; k < 8; k++) { const int i = (g_nbNext + k) % 8; if (g_nb[i].on) continue; g_nbNext = i + 1; g_nb[i] = {}; g_nb[i].on = true; g_nb[i].hand = h; g_nb[i].type = type; ammo_set_pocket(inv, have - 1); g_nbLastPocket[type == 31 ? 0 : 1] = have - 1; LOG("MPVR_BELT_NADE_DEV665: hand %d took type %d, %d left", h, type, have - 1); return true; }
    return false;
}
static void nb_boom(int key) { NbOne& n = g_nb[key - 1900]; if (!n.on) return; float p[3]; if (n.hand >= 0) memcpy(p, g_handWorld[n.hand], 12); else memcpy(p, n.pos, 12); const char* nm = n.type == 32 ? "molotov" : "grenade"; n.on = false; g_nadeOwn1358 = n.hand >= 0 ? nullptr : n.own; gren_make(p, nm); g_nadeOwn1358 = nullptr; }
static void mol_dud(int key) {   // DEV666: unlit, broken: gone
    if (key >= 1900 && key < 1908) { g_nb[key - 1900].on = false; return; } const int si = key - 2000; if (si < 0 || si >= 48 || !g_small[si].item) return; void* item = (void*)g_small[si].item; g_grenDead[g_grenDeadN++ % 16] = item; if (auto* h = held_find(item)) held_release(*h); item_body_forget(item);
}
int g_nbLastPocket[3] = {-1, -1, -1};   // DEV689: grenades, Molotovs, painkillers
static void nb_pocket_guard() {
    static const int kId[3] = {12, 13, 16}; const uint8_t* pl = player_now(); const void* ar = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; if (!ar) return; const int act = arsenal_active_id(ar); extern double g_pkPressUntil; bool wipe = false;
    for (int i = 0; i < 2; i++) { const int p = ammo_pocket(ammo_inv(kId[i])); if (p >= 0 && g_nbLastPocket[i] > p && act != kId[i]) wipe = true; }
    for (int i = 0; i < 3; i++) { void* inv = ammo_inv(kId[i]); const int p = ammo_pocket(inv); if (p < 0) continue; if (g_nbLastPocket[i] > p && act != kId[i] && (i < 2 || (wipe && now_s() > g_pkPressUntil))) { ammo_set_pocket(inv, g_nbLastPocket[i]); LOG("MPVR_BELT_NADE_DEV689: id %d back in the pocket: %d -> %d", kId[i], p, g_nbLastPocket[i]); continue; } g_nbLastPocket[i] = p; }
}
static void nb_step() {
    nb_pocket_guard();
    static double last; const double now = now_s(); const float dt = last > 0.0 ? (float)fmin(0.05, now - last) : 0.f; last = now; const float s = g_worldScale, dtG = dt * fmaxf(0.02f, g_vrTimeMul); const void* room = vr_max_room();
    for (int i = 0; i < 8; i++) { NbOne& n = g_nb[i]; if (!n.on) continue; const int key = 1900 + i, id = n.type == 31 ? 12 : 13; const bool armed = n.type == 31 && armory_gren_armed(key);
        if (n.hand >= 0) { const int h = n.hand; if (grip_held(h) && g_handWorldValid[h]) n.offT = 0.0; else if (n.offT == 0.0) n.offT = now; if (n.offT == 0.0) continue;   /* DEV690: at once */
            const float* v = g_handPeak[h]; float sp = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) / s; if (sp < 2.5f && !armed && (holster_hand_at_body(h) || holster_hand_behind_back(h))) { gun_add_item(id, 1); n.on = false; host_haptic(20); LOG("MPVR_BELT_NADE_DEV665: type %d back in the holster", n.type); continue; }
            memcpy(n.pos, g_handWorld[h], 12); memcpy(n.vel, v, 12); if (sp > 12.f) for (float& c : n.vel) c *= 12.f / sp; { memcpy(n.w, g_handAngThr1357[h], 12); void toss_spin1357(float*, const char*); toss_spin1357(n.w, "belt"); g_rel1357[h] = {true, n.type, i, nullptr, now}; const float wl = sqrtf(n.w[0] * n.w[0] + n.w[1] * n.w[1] + n.w[2] * n.w[2]); if (wl > 25.f) for (float& c : n.w) c *= 25.f / wl; }   /* DEV737 */ if (g_vrTimeMul < 0.9f) { const float bf = fminf(2.2f, 1.f / sqrtf(fmaxf(0.2f, g_vrTimeMul))); for (float& c : n.vel) c *= bf; }   /* DEV736: slow motion: a harder first swing */ const float* c = g_handWorldRot[h]; for (int k = 0; k < 3; k++) { n.ax[0][k] = c[k]; n.ax[1][k] = c[3 + k]; n.ax[2][k] = -c[6 + k]; }
            n.below = (n.type == 31 ? 0.075f : 0.14f) * fmaxf(0.1f, armory_am_size(n.type) * 0.01f) * s; n.room = room; n.own = nullptr; n.hand = -1; n.rest = false; if (n.type == 32) g_molFlyKey = key; LOG("MPVR_BELT_NADE_DEV665: type %d thrown at %.1f m/s, armed %d", n.type, sp, armed ? 1 : 0); continue; }
        if (n.room != room && room && n.room) {   // DEV745: carried over into the new room
            typedef bool (*FindT)(const void*, const void*, float*); static auto findT = (FindT)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE"); float M[12];
            if (findT && findT(n.room, room, M)) {
                auto pt = [&](const float* v, float* o) { for (int k = 0; k < 3; k++) o[k] = v[0] * M[k] + v[1] * M[3 + k] + v[2] * M[6 + k] + M[9 + k]; };
                auto dr = [&](const float* v, float* o) { for (int k = 0; k < 3; k++) o[k] = v[0] * M[k] + v[1] * M[3 + k] + v[2] * M[6 + k]; };
                float t3[3]; pt(n.pos, t3); memcpy(n.pos, t3, 12); dr(n.vel, t3); memcpy(n.vel, t3, 12); for (int r = 0; r < 3; r++) { dr(n.ax[r], t3); memcpy(n.ax[r], t3, 12); }
                LOG("MPVR_NADE_DIAG_DEV743: type %d key %d carried into the new room (%p -> %p)", n.type, key, n.room, room); n.room = room;
            }
        }
        if (n.room != room) { LOG("MPVR_NADE_DIAG_DEV743: type %d key %d REMOVED: Max room changed (%p -> %p) at %.2f %.2f %.2f", n.type, key, n.room, room, n.pos[0], n.pos[1], n.pos[2]); if (!armed) gun_add_item(id, 1); n.on = false; continue; }
        { const float rc = g_vrTimeMul < 0.9f ? 0.40f : 0.30f; for (int h = 0; h < 2; h++) { if (!holster_hand_free(h) || !gun_world_grab_requested(h)) continue; float d2 = 0.f; for (int k = 0; k < 3; k++) { const float e = g_handWorld[h][k] - n.pos[k]; d2 += e * e; } if (d2 < rc * rc * s * s) { n.hand = h; n.offT = 0.0; n.rest = false; host_haptic(30); LOG("MPVR_BELT_NADE_DEV686: hand %d caught type %d", h, n.type); break; } static double tm; if (now - tm > 0.3) { tm = now; LOG("MPVR_BELT_NADE_DEV686: hand %d missed type %d by %.2f m", h, n.type, sqrtf(d2) / s); } } if (n.hand >= 0 || n.rest) continue; }   // DEV686: in the air too
        if (!n.own) { n.own = vr_room_of_point1358(room, n.pos); if (n.own != room) LOG("MPVR_MOL_ROOM_1358: type %d key %d let go past a door: in room %p, Max in %p", n.type, key, n.own, room); }
        float Mo[12]; bool away = n.own != room; if (away && !vr_room_map1358(room, n.own, Mo)) { n.own = room; away = false; }
        const float was1358[3] = {n.pos[0], n.pos[1], n.pos[2]};
        auto wall1358 = [&](const float* a, const float* b) { if (!away) return vr_level_blocked_rooms(room, a, b); float a2[3], b2[3]; map1358(Mo, a, a2); map1358(Mo, b, b2); return vr_level_blocked(n.own, a2, b2); };
        auto floor1358 = [&](float x, float y, float z) { if (!away) return floor_y(room, x, y, z, s); const float p[3] = {x, y, z}; float p2[3]; map1358(Mo, p, p2); const float f = floor_y(n.own, p2[0], p2[1], p2[2], s); return std::isfinite(f) ? y + (f - p2[1]) : NAN; };
        const float fy = floor_y(room, n.pos[0], n.pos[1], n.pos[2], s); if (isfinite(fy)) n.pos[1] = fy + n.below;
        n.rest = true; for (int k = 0; k < 3; k++) n.vel[k] = n.w[k] = 0.f; (void)dtG; if (n.type == 32) { g_molHitKey = key; mol_boom_later(key); }
    }
}
static void toss_pose1357(const CamSave& base) {   /* MPVR_TOSS_1357: it leaves the hand as it was drawn there, no jump to another pose */
    extern float g_relM1357[2][16]; extern double g_relT1357[2]; extern int g_relType1357[2];
    for (int h = 0; h < 2; h++) { auto& r = g_rel1357[h]; if (!r.on) continue; r.on = false; const double now = now_s();
        if (now - r.t > 0.2 || now - g_relT1357[h] > 0.2 || g_relType1357[h] != r.type) { LOG("MPVR_TOSS_1357: hand %d type %d: no fresh pose of the hand (%.2f s, type %d)", h, r.type, now - g_relT1357[h], g_relType1357[h]); continue; }
        float ex[12]; for (float& c : ex) c = NAN; track_to_world(base, g_relM1357[h], ex); float ax[3][3]; bool ok = true;
        for (int a = 0; a < 3; a++) { const float* v = ex + 3 + a * 3; const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (!(l > 1e-6f) || !std::isfinite(l)) { ok = false; break; } for (int k = 0; k < 3; k++) ax[a][k] = v[k] / l; }
        if (!ok) continue; float* pos = nullptr; const void* room = nullptr; ItemBody* b = nullptr;
        if (r.nb >= 0) { NbOne& n = g_nb[r.nb]; if (!n.on || n.hand >= 0) continue; memcpy(n.ax, ax, 36); pos = n.pos; room = n.room; }
        else { b = body_find(r.item); if (!b || b->rest) continue; memcpy(b->ax, ax, 36); b->hasAx = true; pos = b->pos; room = b->room; for (auto& g : g_small) if (g.item == r.item) { memcpy(g.ax, ax, 36); g.hasAx = true; } }
        const float d[3] = {ex[0] - pos[0], ex[1] - pos[1], ex[2] - pos[2]}, dl = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / g_worldScale; const bool mv = dl < 0.4f && !vr_level_blocked_rooms(room, pos, ex);
        if (mv) memcpy(pos, ex, 12);
        LOG("MPVR_TOSS_1357: hand %d type %d (%s) leaves the hand as drawn, its middle %.0f cm from the hand's point (%s)", h, r.type, b ? "level item" : "belt", dl * 100.f, mv ? "moved there" : "kept"); }
}
static void nb_frames(const CamSave& base) {
    extern bool holster_nb_frame(float*); if (g_amNFr < 24 && holster_nb_frame(g_amFr[g_amNFr])) g_amNFr++;
    static const float kId[3][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}};
    for (int i = 0; i < 8 && g_amNFr < 24; i++) { const NbOne& n = g_nb[i]; if (!n.on || (n.hand < 0 && n.room != vr_max_room())) continue; float* d = g_amFr[g_amNFr++]; const float (*ax)[3] = n.hand >= 0 ? kId : n.ax; world_to_track(base, n.hand >= 0 ? g_handWorld[n.hand] : n.pos, false, d);
        for (int a = 0; a < 3; a++) { float* o = d + 3 + a * 3; world_to_track(base, ax[a], true, o); const float l = sqrtf(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]); if (l > 1e-6f) for (int k = 0; k < 3; k++) o[k] /= l; }
        d[12] = (float)n.type; d[13] = n.hand >= 0 ? 1.f + (float)n.hand : 0.f; for (int k = 14; k < 20; k++) d[k] = 0.f; d[14] = 1.f; d[17] = -1.f; d[20] = (float)(1900 + i); }
}
static void nade_segment(const float A[3], const float B[3]) {   // DEV688: a bullet's path
    const float s = g_worldScale, r2 = 0.22f * 0.22f * s * s; const float D[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]}; const float dd = D[0] * D[0] + D[1] * D[1] + D[2] * D[2]; if (dd < 1e-8f) return;
    auto near = [&](const float* p) { const float V[3] = {p[0] - A[0], p[1] - A[1], p[2] - A[2]}; const float u = fmaxf(0.f, fminf(1.f, (V[0] * D[0] + V[1] * D[1] + V[2] * D[2]) / dd)); float d2 = 0.f; for (int k = 0; k < 3; k++) { const float e = V[k] - u * D[k]; d2 += e * e; } return d2 < r2; };
    auto go = [&](int key) { for (int& b : g_grenBoom) { if (b == key) return; } for (int& b : g_grenBoom) if (!b) { b = key; LOG("MPVR_NADE_SHOT_DEV688: a bullet set off key %d", key); return; } };
    for (int i = 0; i < 8; i++) { const NbOne& n = g_nb[i]; if (n.on && n.hand < 0 && n.room == vr_max_room() && near(n.pos)) go(1900 + i); }
    const double now = now_s(); for (int i = 0; i < 48; i++) { const auto& g = g_small[i]; if (!g.item || (g.kind != 2 && g.kind != 3) || g.room != vr_max_room() || now - g.t > 0.25 || held_find(g.item)) continue; if (near(g.pos)) go(2000 + i); }
}
void gun_add_pocket_ammo(int id, int n) { void* inv = ammo_inv(id); const int p = ammo_pocket(inv); if (p >= 0) ammo_set_pocket(inv, p + n); }   // DEV344: the armory loadout
int ammo_before(const void* item) { return ammo_pocket(ammo_inv(ammo_item_id(item))); }
void ammo_after(const void* item, int before, int key) {
    const int id = ammo_item_id(item); void* inv = ammo_inv(id);
    const int now = ammo_pocket(inv);
    if (before < 0 || now <= before || key <= 0 || key >= HOLSTER_KEY_COUNT) { LOG("MPVR_AMMO_LATER_0910: no ammo came with it (pocket %d -> %d)", before, now); return; }
    /* MPVR_AMMO_KEEP_0910: the rounds stay where the game put them (loaded into the weapon on equip); the amount is only noted for a conversion to ammo */
    g_ammoLater[key].id = id; g_ammoLater[key].amount += now - before;
    LOG("MPVR_AMMO_LATER_0910: %d rounds stay with the weapon (pocket kept at %d) until it goes on the body", now - before, before);
}
void gun_ammo_forget(int key) { if (key > 0 && key < HOLSTER_KEY_COUNT) g_ammoLater[key].amount = 0; }
void gun_ammo_release_amount(int key);
void gun_ammo_release(int key) {   // MPVR_AMMO_SOUND_0910: the ammo rattle when a weapon turns into ammo at the body
    { void gun_handling_sound(int kind); gun_handling_sound(3); }
    gun_ammo_release_amount(key);
}
void gun_ammo_release_amount(int key) {   // holsters.cpp: the weapon is on the body (a holster, or turned into ammo): its ammo into the pocket
    if (key <= 0 || key >= HOLSTER_KEY_COUNT || g_ammoLater[key].amount <= 0) return;
    void* inv = ammo_inv(g_ammoLater[key].id); const int p = ammo_pocket(inv);
    if (p < 0) return;
    ammo_set_pocket(inv, p + g_ammoLater[key].amount);
    LOG("MPVR_AMMO_LATER_0910: on the body: %d rounds into the pocket (%d -> %d)", g_ammoLater[key].amount, p, p + g_ammoLater[key].amount);
    g_ammoLater[key].amount = 0;
}
void gun_lw_gone(int, const char*, const float*); void gun_lw_taken(const void* p) { if (!gun_ce_active() && g_itEdit <= 0.5f) { const Thrown& tk = *(const Thrown*)p; gun_lw_gone(tk.lwKey, gun_ce_level(), tk.lwp); } if (gun_ce_active() || g_itEdit > 0.5f) lw_remove(*(const Thrown*)p); }   // DEV682
void gun_level_reset() {   // MPVR_LEVEL_RESET_0910
    { int th = 0, gr = 0, he = 0; for (auto& t : g_thrown) th += t.on ? 1 : 0; for (auto& g : g_ground) gr += g.item ? 1 : 0; for (auto& h : g_heldItems) he += h.item ? 1 : 0;
      LOG("MPVR_LEVEL_LEFTOVER_1271: a new level: left from the old one %d thrown / dropped weapons, %d lying weapons, %d held items (all cleared now, ragdolls and gore too)", th, gr, he); }
    rag1599_reset();   /* MPVR_RAGDOLL_DEV1599 */
    { int gone = 0, held = 0; for (auto& n : g_nb) { if (!n.on) continue; if (n.hand >= 0) { n.room = n.own = nullptr; held++; } else { n = {}; n.hand = -1; gone++; } }   /* MPVR_NADE_LEVEL_1362: never a room of the old level */
      LOG("MPVR_NADE_LEVEL_1362: belt grenades / Molotovs of the old level: %d lying cleared, %d held kept in the hand", gone, held); }
    g_lwSpawned = false; g_lwResetT = now_s(); for (int& lp : g_nbLastPocket) lp = -1;   // DEV689
    g_dropQuietUntil = now_s() + 3.0;   // DEV307
    for(auto& b:g_pickupBounds)b={};
    g_foreholdTransfer={};g_continuedFore={};g_bhSupport=-1;g_bhWeaponId=-1;
    g_worldGrab.reset();
    g_renderPickupAttempt[0]=g_renderPickupAttempt[1]=nullptr;
    for (auto& d:g_deadSets) d={};
    g_nBan = 0;   // DEV351
    for (auto& item:g_dropSeen) item=nullptr;
    for (auto& f:g_itemFirst) f={};
    g_dropSeenCount=0; // MPVR_DROP_LIFETIME_DEV182: reused addresses must join their new falling weapon
    for (auto& g : g_ground) g = {}; // MPVR_GROUND_ROOM_DEV181: discard old level item references
    for (auto& t : g_thrown) t = {};
    for (auto& b : g_itemBody) b = {};   // DEV323
    for (auto& c : g_caught) c = {};
    for (auto& a : g_ammoLater) a = {};
    for(auto& g_held:g_heldItems)held_release(g_held);
    { void gun_editor_reset(); gun_editor_reset(); }   // DEV238
    LOG("MPVR_LEVEL_RESET_0910: thrown weapons, held items and carried ammo cleared");
}
bool gun_script_strip1604() {   /* MPVR_STRIP_CLIP_DEV1604: a script just took the ammo (two or more pockets changed in one frame, at least one down) */
    static int last[20]; static bool have; static double t = -100.0; static const void* pl0; const void* pl = player_now(); if (pl != pl0) { pl0 = pl; have = false; t = -100.0; } if (!pl) return false;
    int pools = 0, downs = 0; bool seen[20] = {};
    for (int id = 0; id < 20; id++) { const int c = ammo_pocket(ammo_inv(id)); if (have && c >= 0 && last[id] >= 0 && c != last[id]) { const int pool = id == 4 ? 3 : id == 6 ? 7 : id == 9 ? 8 : id; if (!seen[pool]) { seen[pool] = true; pools++; } if (c < last[id]) downs++; } last[id] = c; }
    have = true; if (pools >= 2 && downs > 0) t = now_s(); return now_s() - t < 0.15; }
// MPVR_AMMO_WATCH_0910: every change of the pocket ammo of a weapon is logged (with the last item the game asked about), to find who takes ammo
void gun_ammo_watch() {
    static int last[20]; static bool have;
    static double tl; const double now = now_s(); if (now - tl < 0.05) return; tl = now;
    // DEV818: the clips of the active weapon's sets, as the last look saw them; given back after a script took them
    static int clipNow[20][2], clipKeep[20][2]; static double keepT[20]; static int prevId = -1, prevClip[2] = {-1, -1};
    const uint8_t* pl = player_now(); void* ar = pl && arsenal_for_character ? arsenal_for_character(pl) : nullptr; uint8_t* sets = ar ? (uint8_t*)arsenal_weapon_sets(ar) : nullptr; const int aid = ar && arsenal_active_id ? arsenal_active_id(ar) : -1;
    int pNow[20], pools = 0, downs = 0; bool seen[20] = {};
    for (int id = 0; id < 20; id++) { pNow[id] = ammo_pocket(ammo_inv(id)); }
    if (have) for (int id = 0; id < 20; id++) if (pNow[id] >= 0 && last[id] >= 0 && pNow[id] != last[id]) { const int pool = id == 4 ? 3 : id == 6 ? 7 : id == 9 ? 8 : id; if (!seen[pool]) { seen[pool] = true; pools++; } if (pNow[id] < last[id]) downs++; }
    extern double g_sceneStripT; const bool cand = have && pools >= 2 && downs > 0 && now - g_lastAskT > 2.0; const bool script = false;   // DEV823: remembered, put back when a scene starts within 0.5 s
    static int pendPrev[20], pendClipId = -1, pendClip[2]; static double pendT = -100.0; static bool pendCine;   // DEV864: the change came while a story scene was on
    if (cand) { extern bool g_storyCine; pendCine = g_storyCine; if (pendCine) LOG("MPVR_AMMO_KEEP_DEV864: a script changed the ammo during a story scene: put back"); for (int id = 0; id < 20; id++) pendPrev[id] = pNow[id] >= 0 && last[id] > pNow[id] ? last[id] : -1; pendClipId = prevId; pendClip[0] = prevClip[0]; pendClip[1] = prevClip[1]; pendT = now; }
    for (int id = 0; id < 20; id++) {
        void* inv = ammo_inv(id); const int p = pNow[id];
        if (p < 0) { last[id] = -1; continue; }
        if (have && last[id] != p && last[id] >= 0 && (last[id] != p)) LOG("MPVR_AMMO_WATCH_0910: weapon id %d pocket %d -> %d (%+d); last item asked about %.2f s ago: id %d new-weapon %d", id, last[id], p, p - last[id], now - g_lastAskT, g_lastAskId, g_lastAskNew);
        if (script && p < last[id]) { ammo_set_pocket(inv, last[id]); LOG("MPVR_AMMO_KEEP_DEV818: a script took weapon id %d's pocket %d -> %d: back to %d", id, last[id], p, last[id]); last[id] = ammo_pocket(inv); continue; }
        last[id] = p;
    }
    if (pendT > 0.0 && now - pendT < 1.5 && (fabs(g_sceneStripT - pendT) < 0.5 || pendCine)) {   // DEV823: a scene started with it: put back; DEV864: or a scene was on
        for (int id = 0; id < 20; id++) { if (pendPrev[id] < 0) continue; void* inv = ammo_inv(id); const int c = ammo_pocket(inv); if (inv && c >= 0 && c < pendPrev[id]) { ammo_set_pocket(inv, pendPrev[id]); { extern double g_pkGive1184; g_pkGive1184 = now; } /* MPVR_SCENE_POCKET_1184 */ last[id] = ammo_pocket(inv); LOG("MPVR_AMMO_KEEP_DEV823: the scene's script took weapon id %d's pocket: %d -> back to %d", id, c, pendPrev[id]); } }
        if (pendClipId >= 0 && pendClipId < 20) { clipKeep[pendClipId][0] = pendClip[0]; clipKeep[pendClipId][1] = pendClip[1]; keepT[pendClipId] = now; LOG("MPVR_AMMO_KEEP_DEV823: weapon id %d's clips %d / %d kept for after the scene", pendClipId, pendClip[0], pendClip[1]); }
        pendT = -100.0; }
    if (pendT > 0.0 && now - pendT >= 1.5) pendT = -100.0;
    if (script && prevId >= 0 && prevId < 20) { for (int k = 0; k < 2; k++) clipKeep[prevId][k] = prevClip[k]; keepT[prevId] = now; LOG("MPVR_AMMO_KEEP_DEV818: weapon id %d's clips %d / %d kept for when it is back in the hands", prevId, prevClip[0], prevClip[1]); }
    if (sets && aid >= 0 && aid < 20) {
        { auto pool = [](int a) { return a == 4 ? 3 : a == 6 ? 7 : a; }; extern bool g_storyCine;   /* MPVR_DUAL_CARRY_DEV1429 */
          if (false /* MPVR_GUN_ROUNDS_DEV1458: each gun keeps its own rounds */ && !cand && !g_storyCine && ws_set_clip && prevId >= 0 && prevId < 20 && prevId != aid && pool(prevId) == pool(aid) && (aid == 3 || aid == 4 || aid == 6 || aid == 7)) {
            const bool toDual = aid == 4 || aid == 6; int n = toDual ? prevClip[0] : (prevClip[0] > prevClip[1] ? prevClip[0] : prevClip[1]); void* inv = ammo_inv(pool(aid)); const int pk = ammo_pocket(inv); int* c0 = (int*)(sets + 0x2dc);
            if (n > 0 && pk >= 0 && *c0 < n) { const int give = n - *c0 <= pk ? n : *c0 + pk; ammo_set_pocket(inv, pk - (give - *c0)); const int was = *c0; ws_set_clip(sets, give);
                LOG("MPVR_DUAL_CARRY_DEV1429: weapon %d -> %d: its clip goes along (%d -> %d rounds), pocket %d -> %d", prevId, aid, was, *c0, pk, ammo_pocket(inv)); } } }
        extern bool g_storyCine; const bool ready = !g_storyCine && now - keepT[aid] > 0.5 && now - keepT[aid] < 600.0;   // after the scene, in the hands again
        for (int k = 0; k < 2; k++) { int* c = (int*)(sets + k * 0x394 + 0x2dc); if (ready && clipKeep[aid][k] > *c && ws_set_clip) { const int was = *c; ws_set_clip(sets + k * 0x394, clipKeep[aid][k]); LOG("MPVR_AMMO_KEEP_DEV818: weapon id %d set %d: the clip back %d -> %d", aid, k, was, *c); } if (ready) clipKeep[aid][k] = -1; clipNow[aid][k] = *c; }
        if (!cand) { prevId = aid; for (int k = 0; k < 2; k++) prevClip[k] = clipNow[aid][k]; }   // DEV823
    }
    have = true;
}
static uintptr_t hk_proj_remove(void* self) {   // the engine removes a projectile: never touch it again
    for (const auto& b : g_bullet) if (b.p == self) { const void* rm = nullptr; float M[12]; if (proj_location && bullet_log_ok()) { proj_location(self, &rm, M); LOG("MPVR_BULLET_DEV1016: %p ended in room %s at %.2f %.2f %.2f", self, bullet_room_name(rm), M[9], M[10], M[11]); } break; }
    bullet_step(self); // final native position, before the object can be removed
    for (auto& b : g_bullet) if (b.p == self) b.p=nullptr;
    for (auto& t : g_thr) if (t.p == self) t = {nullptr, false}; for (auto& L : g_nadeLive) if (L.p == self) L.p = nullptr;
    for (auto& s : g_shot) if (s.p == self) s.p = nullptr;   // MPVR_VR_COVER_0900
    return orig_proj_remove(self);
}
static void hk_proj_anim(void* self, int anim) {   // a projectile already set off by a bullet does not explode a second time
    if (anim == 2) for (auto& t : g_thr) if (t.p == self) {if (t.fired) return; t.fired=true;break;}
    orig_proj_anim(self, anim);
}
void gun_unarmed_frame(const HostStereoFrame& sf,const CamSave& base,bool enabled) {
    static const void* previousPlayer;
    const void* player=player_now();
    const bool fresh=player!=previousPlayer;previousPlayer=player;
    { void sword1210_frame(const HostStereoFrame&); sword1210_frame(sf); }   /* MPVR_SWORD_BACK_1212: the sheath on the back */
    for(int hand=0;hand<2;hand++) {
        bool occupied=false;
        if (!holster_stowed()) for(const auto& held:g_gun)
            if(held.valid && (held.left?0:1)==hand) occupied=true;
        if(g_vrTwoHandAttached && g_vrTwoHandSupport==hand) occupied=true;
        if(holster_hand_has_prop(hand)) occupied=true;
        HostHand hm1353 = sf.hand[hand];   /* MPVR_SKIN_GRAB_1353: the hand that is drawn, not the controller */
        if (!g_classic936 && enabled && !fresh && player && sf.valid && sf.hand[hand].valid) { float m[3]; if (fpsarms_hand_mid1353(hand, m) && fabsf(m[0] - hm1353.pos[0]) + fabsf(m[1] - hm1353.pos[1]) + fabsf(m[2] - hm1353.pos[2]) < .35f) memcpy(hm1353.pos, m, 12); float ax[3][3], c[3]; hand_world(hm1353, base, ax, c);
            if (!occupied && ragg::man_near1353(c)) { static float b[4096 * 3]; const int n = fpsarms_hand_pts1303(hand, b, 4096); if (n > 0) { rag::V o[48]; const int k = n < 48 ? n : 48; for (int i = 0; i < k; i++) { HostHand q = sf.hand[hand]; memcpy(q.pos, b + (size_t)((long long)i * n / k) * 3, 12); hand_world(q, base, ax, c); o[i] = {c[0], c[1], c[2]}; } ragg::hand_points1353(hand, o, k, vr_room_of(player)); } } }
        {   /* MPVR_HOLD_1335 */ const bool can = !g_classic936 /* MPVR_CLASSIC_SEPARATE_1350 */ && enabled && !fresh && player && sf.valid && sf.hand[hand].valid && !occupied && grip_held(hand); float hx[3][3] = {}, hp[3] = {}; if (can) hand_world(sf.hand[hand], base, hx, hp); ragg::hold_palm1335(hand, hx, hp, player, can ? vr_room_of(player) : nullptr, can); }
        {   /* MPVR_TOUCH_1352: the hand, whatever it does or holds */ const bool can = !g_classic936 && enabled && !fresh && player && sf.valid && sf.hand[hand].valid; float hx[3][3] = {}, hp[3] = {}; if (can) hand_world(hm1353, base, hx, hp); ragg::hand1352(hand, hp, base.pos, player, can ? vr_room_of(player) : nullptr, can, occupied); }
        GunT fist={};
        if(enabled && !fresh && player && sf.valid && sf.hand[hand].valid &&
           !occupied && !ragg::hold_busy1335(hand) && g_nPlayerWs>0) {
            fist.ws=g_playerWs[0];
            float axes[3][3],pos[3];hand_world(sf.hand[hand],base,axes,pos);
            memcpy(fist.ctrl,axes,sizeof axes);
            const float side=hand==0?-.17f:.17f;
            for(int k=0;k<3;k++) fist.eye[k]=base.pos[k]+side*base.rot[k]-.20f*base.rot[3+k];
            if ([&] { bool sword1210_game(int, const float[3][3], const float*); return sword1210_game(hand, axes, pos); }()) {} else /* MPVR_BLADE_TEST_1209, MPVR_SWORD_1210: NIGHTWALKER, the other hand on its grip */ melee_swing(fist,hand,sf.hand[hand],base,pos,true);
        } else {
            // Explicitly invalidate old samples on pause, occupancy, tracking loss or level change.
            melee_swing(fist,hand,sf.hand[hand],base,base.pos,true);
        }
    }
}

bool gun_second_out_of_ammo() {   // MPVR_DRY_LEFT_DEV339: the second weapon (set 1): its own clip and its pocket are empty
    static auto accessInv = (void* (*)(void*, int))dlsym(g_lib, "_ZN15X_WeaponArsenal21accessWeaponInventoryEi");
    if (!g_sec.on || !g_sec.set1 || !g_sec.arsenal || sw_clip(g_sec.set1) > 0) return false;
    void* inv = accessInv ? accessInv(g_sec.arsenal, g_sec.id) : nullptr;
    return inv && sw_pocket && sw_pocket(inv) <= 0;
}
bool gun_active_out_of_ammo() {
    if (!arsenal_for_character || !arsenal_pockets_empty || !weapon_clip_ammo) return false;
    const void* player = player_now();
    const void* arsenal = player ? arsenal_for_character(player) : nullptr;
    const uint8_t* sets = arsenal ? arsenal_weapon_sets(arsenal) : nullptr;
    return sets && weapon_clip_ammo(sets) <= 0 && arsenal_pockets_empty(arsenal) &&
           (second_weapon_on() || weapon_clip_ammo(sets+0x394)<=0); // shared dual ammo counts both clips; mixed counts only its own
}
static void install_uzi_sound_dev12() {
    struct Entry {const char* symbol;uint32_t words[4];unsigned size;void** target;};
    const Entry entries[]={
      {"_ZN26X_AudioMessage_Play3DSoundC1EPKcS1_S1_",{0xd10083ff,0xa90053f3,0xf9000bfe,0xaa0003f3},0x60,(void**)&uzi_sound_construct},
      {"_ZN26X_AudioMessage_Play3DSoundC1ERKS_",{0xd10083ff,0xa90053f3,0xf9000bfe,0xaa0003f3},0x60,(void**)&uzi_sound_copy},
      {"_ZN24X_AudioMessage_PlaySound13setEffectNameEPKc",{0xd10043ff,0xd28003e2,0xa9007bf3,0xaa0003f3},0x28,(void**)&uzi_sound_name},
      {"_ZN26X_AudioMessage_Play3DSoundD1Ev",{0xf0002f01,0xd10043ff,0xf940ec21,0xa9007bf3},0x30,(void**)&uzi_sound_destroy},
      {"_ZNK21X_AudioImplementation28getSharedAudioImplementationEv",{0xb0002f00,0xf9427400,0xf9400000,0xd65f03c0},0x10,(void**)&uzi_sound_shared},
      {"_ZN27X_AudioImplementationShared26postParsePlay3DSoundSharedEP24X_AudioMessage_PlaySound",{0xd10243ff,0xa90053f3,0xb0003254,0xf9002bfe},0x478,(void**)&uzi_sound_postparse}
    };
    for(const auto& e:entries){
        void* fn=dlsym(g_lib,e.symbol);
        if(!fn || memcmp(fn,e.words,sizeof e.words) || hook_symbol_size(g_libName,e.symbol)!=e.size){
            uzi_sound_construct=nullptr;uzi_sound_copy=nullptr;uzi_sound_name=nullptr;uzi_sound_destroy=nullptr;uzi_sound_shared=nullptr;uzi_sound_postparse=nullptr;
            LOG("MPVR_UZI_AUDIO_DEV12: audio message ABI mismatch; original cycle sound retained");return;
        }
        *e.target=fn;
    }
    LOG("MPVR_UZI_AUDIO_DEV13: independent burst audio including Beretta-first mixed Uzi; cadence/ammo preserved");
    LOG("MPVR_UZI_CRASH_DEV15: constructed mixed-pair Uzi sound receives native DB/factory post-parse before playback");
}

static void install_fx_dev9() {
    struct { const char* sym; uint32_t code[2]; void** fn; } g[] = {
        {"_ZNK24X_AudioMessage_PlaySound13getEffectNameEv", {0x9101dc00, 0xd65f03c0}, (void**)&msg_sound_name},
        {"_ZNK37X_ParticleSystemMessage_PlayAnimation21getParticleSystemNameEv", {0x91018c00, 0xd65f03c0}, (void**)&msg_particle_name},
    };
    for (auto& e : g) {
        void* p = dlsym(g_lib, e.sym);
        if (!p || memcmp(p, e.code, sizeof e.code)) { LOG("MPVR_FX_DEV9: %s mismatch; native effects rule kept", e.sym); msg_sound_name = nullptr; msg_particle_name = nullptr; return; }
        *e.fn = p;
    }
    void* setName = dlsym(g_lib, "_ZN37X_ParticleSystemMessage_PlayAnimation21setParticleSystemNameEPKc");
    static const uint32_t setNameCode[] = {0xd10043ff, 0xd28003e2, 0xa9007bf3, 0xaa0003f3, 0x91018c00};   // strncpy(this + 0x63, name, 31)
    void* copy = dlsym(g_lib, "_ZN37X_ParticleSystemMessage_PlayAnimationC1ERKS_");
    void* destroy = dlsym(g_lib, "_ZN37X_ParticleSystemMessage_PlayAnimationD1Ev");
    if (setName && copy && destroy && !memcmp(setName, setNameCode, sizeof setNameCode)) {
        ps_msg_set_name = (void (*)(void*, const char*))setName;
        ps_msg_copy = (void (*)(void*, const void*))copy;
        ps_msg_destroy = (void (*)(void*))destroy;
    }
    LOG("MPVR_BERETTA_FX_DEV10: Dual Beretta shot sound/flash per accepted shot of each hand %s; MPVR_UZI_FLASH_DEV9: %s",
        g_bs.ok ? "ENABLED" : "off (no Beretta rule)", ps_msg_copy ? "per-gun Uzi muzzle flash ENABLED" : "particle message mismatch, native Uzi flash kept");
}

// Hooks the weapon-set functions (called from install_stereo, once the stereo world is on).
static bool (*orig_evaluate_shooting)(void*,bool*,unsigned*,bool);
static const void* (*shooting_arsenal)(const void*);
static bool hk_evaluate_shooting(void* self,bool* reload,unsigned* animation,bool shooting) {
    { const void* pl1385 = player_now(); const void* ar1385 = pl1385 && arsenal_for_character ? arsenal_for_character(pl1385) : nullptr;   /* MPVR_EMPTY_NO_ANIM_DEV1385 */
      if (ar1385 && shooting_arsenal && weapon_clip_ammo && arsenal_active_id && shooting_arsenal(self) == ar1385 && noauto923(arsenal_active_id(ar1385))) { const uint8_t* s1385 = arsenal_weapon_sets(ar1385);
        if (s1385 && weapon_clip_ammo(s1385) <= 0 && (!dual_wield_now() || second_weapon_on() || weapon_clip_ammo(s1385 + 0x394) <= 0)) { *reload = false;
            static double t1385; if (shooting && now_s() - t1385 > 1.0) { t1385 = now_s(); LOG("MPVR_EMPTY_NO_ANIM_DEV1385: weapon %d: clip 0: the trigger pull is not a shot (no shooting animation)", arsenal_active_id(ar1385)); }
            return false; } } }
    const bool result=(g_bs.ok && orig_eval_shooting) ? hk_eval_shooting(self,reload,animation,shooting) : orig_evaluate_shooting(self,reload,animation,shooting);   // DEV270: semi-automatic rule around the original
    { static double lastT; if (result && now_s() - lastT > 0.1) { lastT = now_s(); LOG("MPVR_TRIG_DIAG_DEV774: the game accepted a shot (time x%.2f, kind %d)", g_vrTimeMul, beretta_active_kind()); } }
    const void* player=player_now();
    if (player && shooting_arsenal && arsenal_for_character &&
        shooting_arsenal(self)==arsenal_for_character(player) && holster_held_empty_id()>=0) {
        *reload=false; // State_WeaponSpecific must not request RELOAD -> DISCARD with zero reserves
        static bool logged;
        if(!logged){logged=true;LOG("MPVR_EMPTY_KEEP_0914: native empty-discard request suppressed; held gun and zero ammo preserved");}
        return false;
    }
    return result;
}
static bool (*orig_read_change_0915)(const void*,int*);
static void (*orig_char_set_active_0915)(void*,int);
static bool hk_read_change_0915(const void* self,int* id) {
    const int held=holster_held_empty_id();
    if (held>=0) {
        holster_cancel_auto_change(held);
        return false; // pickup/best-weapon queue; the shooting-state guard handles empty discard separately
    }
    return orig_read_change_0915(self,id);
}
double g_sceneStripT = -100.0;   // DEV819: when a scene started or its script took the gun in the hands
static void hk_char_set_active_0915(void* self,int id) {
    // DEV820: 8.19's scene hook removed (it crashed loading a save)
    const int held=holster_held_empty_id();
    if (held>=0 && held!=id && self==player_now()) {
        holster_cancel_auto_change(held);
        LOG("MPVR_EMPTY_KEEP_0915: native character switch %d -> %d cancelled before releasing model",held,id);
        return;
    }
    orig_char_set_active_0915(self,id);
}
void gun_install() {
    char_hooks_once();   // DEV764
    navcap::install();   /* MPVR_NAV_DEV1056 */
    {
        struct Hook {const char* sym;void* replacement;void** original;uint32_t code[4];};
        const Hook hooks[]={
            {"_ZNK20MaxPayne_PlayerInput16readChangeWeaponERi",(void*)hk_read_change_0915,(void**)&orig_read_change_0915,{0xd100c3ff,0xa90053f3,0xa9017bf5,0xaa0103f4}},
            {"_ZN11X_Character15setActiveWeaponEi",(void*)hk_char_set_active_0915,(void**)&orig_char_set_active_0915,{0xd10083ff,0xa9007bf3,0xf9000fe1,0xaa0003f3}},
        };
        for(const auto& h:hooks) {
            void* addr=dlsym(g_lib,h.sym);
            const bool ok=addr && hook_symbol_size(g_libName,h.sym)>=32 && !memcmp(addr,h.code,sizeof h.code) && hook_trampoline(addr,h.replacement,h.original);
            LOG("MPVR_EMPTY_KEEP_0915: %s %s",h.sym,ok?"ENABLED":"off (ABI guard)");
        }
    }

    {
        const char* sym="_ZN22X_PlayerInputEvaluator18State_ShootingBase16evaluateShootingERbRjb";
        shooting_arsenal=(const void*(*)(const void*))dlsym(g_lib,"_ZNK22X_PlayerInputEvaluator18State_ShootingBase16getWeaponArsenalEv");
        const uint32_t code[]={0xd100c3ff,0xa90053f3,0xa9015bf5,0xf90013fe};
        void* addr=dlsym(g_lib,sym);
        const bool ok=shooting_arsenal && addr && hook_symbol_size(g_libName,sym)>=32 && !memcmp(addr,code,sizeof code) &&
            hook_trampoline(addr,(void*)hk_evaluate_shooting,(void**)&orig_evaluate_shooting);
        g_evalHooked0914=ok; orig_eval_shooting=orig_evaluate_shooting;   // DEV270
        LOG("MPVR_EMPTY_KEEP_0914: native shooting-state discard guard %s",ok?"ENABLED":"off (ABI guard)");
    }

    if (void* r = dlsym(g_lib, "_ZN11X_WeaponSet6updateERK12X_TimeUpdateP24X_LevelRuntimeObjectBaseRK17M_Vector3TemplateIfERK17M_Matrix3TemplateIfE"))
        LOG("hook X_WeaponSet::update: %d", (int)hook_trampoline(r, (void*)hk_ws_update, (void**)&orig_ws_update));
    if (void* r = dlsym(g_lib, "_ZN11X_WeaponSet17getObjectToRenderEb"))
        LOG("hook X_WeaponSet::getObjectToRender: %d", (int)hook_trampoline(r, (void*)hk_ws_render, (void**)&orig_ws_render));
    if (void* r = dlsym(g_lib, "_ZN11X_WeaponSet31getLocationToSetAnotherObjectToERP18X_LevelRuntimeRoomR19M_Matrix4x3TemplateIfE"))
        LOG("hook X_WeaponSet::getLocationToSetAnotherObjectTo: %d", (int)hook_trampoline(r, (void*)hk_ws_loc, (void**)&orig_ws_loc));
    { void* p1358 = dlsym(g_lib, "_ZN16X_ParticleSystem11setLocationEP18X_LevelRuntimeRoomRK19M_Matrix4x3TemplateIfES5_");
      LOG("MPVR_FLASH_RIDE_1358: X_ParticleSystem::setLocation hook: %d", (int)(p1358 && hook_trampoline(p1358, (void*)hk_ps_loc1358, (void**)&orig_ps_loc1358))); }
    if (void* r = dlsym(g_lib, "_ZN11X_WeaponSet7receiveEPK36X_ProjectileMessage_CreateProjectile"))
        LOG("hook X_WeaponSet::receive(CreateProjectile): %d", (int)hook_trampoline(r, (void*)hk_ws_create, (void**)&orig_ws_create));
    {
        struct { const char* sym; void* hk; void** orig; } qh[] = {
            {"_ZN11X_WeaponSet7receiveEPK37X_ParticleSystemMessage_PlayAnimation", (void*)hk_ws_particle_play, (void**)&orig_ws_particle_play},
            {"_ZN17X_Receiver3DSound18receivePlay3DSoundEPK26X_AudioMessage_Play3DSound", (void*)hk_r3d_play, (void**)&orig_r3d_play},
            {"_ZN17X_Receiver3DSound26receivePlayFloating3DSoundEPK34X_AudioMessage_PlayFloating3DSound", (void*)hk_r3d_floating, (void**)&orig_r3d_floating},
            {"_ZN17X_Receiver3DSound22receiveStopAll3DSoundsEPK30X_AudioMessage_StopAll3DSounds", (void*)hk_r3d_stopall, (void**)&orig_r3d_stopall},
        };
        for (auto& h : qh) {   // only whole functions: a trampoline patch is 16 bytes, so a tiny thunk would take its neighbours with it
            void* r = dlsym(g_lib, h.sym);
            unsigned long sz = hook_symbol_size(g_libName, h.sym);
            if (!r || sz < 32) { LOG("quiet-gun hook skipped (%s, size %lu)", h.sym, sz); continue; }
            if (!hook_trampoline(r, h.hk, h.orig)) LOG("quiet-gun hook failed: %s", h.sym);
        }
    }
    if (void* r = dlsym(g_lib, "_ZN11X_WeaponSet7receiveEPK34X_WeaponSetMessage_AnimateShooting"))
        LOG("hook X_WeaponSet::receive(AnimateShooting): %d", (int)hook_trampoline(r, (void*)hk_ws_shoot_msg, (void**)&orig_ws_shoot_msg));
    {   // MPVR_SHOOT_THROWABLE_0900: projectile removal and animation switch (whole functions, 0x48 / 0x108 bytes)
        const char* rm = "_ZN12X_Projectile6removeEv"; const char* an = "_ZN12X_Projectile19setCurrentAnimationEi";
        void* r1 = dlsym(g_lib, rm); void* r2 = dlsym(g_lib, an);
        const bool ok = r1 && r2 && hook_symbol_size(g_libName, rm) >= 32 && hook_symbol_size(g_libName, an) >= 32 &&
                        hook_trampoline(r1, (void*)hk_proj_remove, (void**)&orig_proj_remove) && hook_trampoline(r2, (void*)hk_proj_anim, (void**)&orig_proj_anim);
        if (!ok) orig_proj_anim = nullptr;   // without the removal hook no projectile is ever touched
        if (ok) {
            proj_location=(ProjLocation)dlsym(g_lib,"_ZN12X_Projectile31getLocationToSetAnotherObjectToERP18X_LevelRuntimeRoomR19M_Matrix4x3TemplateIfE");
            proj_transform=(ProjTransform)dlsym(g_lib,"_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
            const char* up="_ZN12X_Projectile6updateERK12X_TimeUpdate";
            const uint32_t expected[]={0xd10283ff,0x6d03a7e8,0xfd0027ea,0xa90053f3};
            void* addr=dlsym(g_lib,up);
            if (!proj_location || !proj_transform || !addr || hook_symbol_size(g_libName,up)<32 ||
                memcmp(addr,expected,sizeof expected) || !hook_trampoline(addr,(void*)hk_proj_update,(void**)&orig_proj_update)) proj_location=nullptr;
            LOG("MPVR_THROW_0911: native flight segments %s",proj_location?"ENABLED":"off (ABI guard)");
        }
        const char* hc = "_ZN12X_Projectile13collideObjectERK19M_Matrix4x3TemplateIfER17M_Vector3TemplateIfEP11X_CharacterS3_PN24X_LevelRuntimeObjectBase14LevelCollisionEb";
        void* r3 = ok ? dlsym(g_lib, hc) : nullptr;   // MPVR_VR_COVER_0900: only with the removal hook (no stale bullet is ever matched)
        const bool cover = r3 && hook_symbol_size(g_libName, hc) >= 32 && hook_trampoline(r3, (void*)hk_proj_hit_char, (void**)&orig_proj_hit_char);
        LOG("MPVR_VR_COVER_0900: physical cover %s", cover ? "ENABLED" : "off");
        LOG("MPVR_SHOOT_THROWABLE_0900: shooting thrown grenades / Molotovs %s", ok ? "ENABLED" : "off (hook failed)");
        {   // MPVR_HAND_PICKUP_0910
            const char* pk = "_ZN11X_LevelItem6pickupEP11X_Character"; const char* rn = "_ZN11X_LevelItem17getObjectToRenderEb";
            item_is_weapon = (bool (*)(const void*))dlsym(g_lib, "_ZNK11X_LevelItem21isMatchingWeaponIDSetEv");
            void* r4 = dlsym(g_lib, pk); void* r5 = dlsym(g_lib, rn);
            const bool hp = item_is_weapon && r4 && r5 && hook_symbol_size(g_libName, pk) >= 32 && hook_symbol_size(g_libName, rn) >= 32 &&
                            hook_trampoline(r5, (void*)hk_item_render, (void**)&orig_item_render) && hook_trampoline(r4, (void*)hk_item_pickup, (void**)&orig_item_pickup);
            LOG("MPVR_HAND_PICKUP_0910: weapons from the ground by hand %s", hp ? "ENABLED" : "off (the game picks them up)");
        }
    }
    if (void* r = dlsym(g_lib, "_ZN12X_Projectile14setupForFlyingEiRK17M_Vector3TemplateIfEP18X_LevelRuntimeRoomS3_S3_RK17M_Matrix3TemplateIfE"))   // MPVR_SHOOT_THROWABLE_0900: always (was DEV only)
        LOG("hook X_Projectile::setupForFlying: %d", (int)hook_trampoline(r, (void*)hk_setup_flying, (void**)&orig_setup_flying));

    install_dual_beretta_reload_fix();
    install_dual_ingram_0951();
    install_second_weapon_0955();
    install_beretta_semi_dev8();   // after install_dual_beretta_reload_fix: it uses the arsenal accessors resolved there
    install_uzi_sound_dev12();
    install_fx_dev9();   // MPVR_BERETTA_FX_DEV9 (active only with the DEV 0.8 Beretta rule) / MPVR_UZI_FLASH_DEV9
    install_uzi_flash_dev14();
}
double gun_last_shot_time() { return fmax(g_gunShotAt[0], g_gunShotAt[1]); }   // DEV909 (game.cpp)

static float g_bpos912[64][3]; static int g_bn912; static double g_bt912 = -1.0;   // DEV912: the live bullets' places in Max's room, once every 4 ms
static void bullets_cache912() {
    const double tn = now_s(); if (tn - g_bt912 < 0.004) return; g_bt912 = tn; g_bn912 = 0;
    if (!(g_isInGame && *g_isInGame) || !player_now() || player_now() != g_thrPlayer) return;   /* DEV913: only in play (no room asked while a level loads) */
    bool any913 = false; for (const auto& b : g_bullet) if (b.p) { any913 = true; break; } if (!any913) return;
    const void* mr = vr_max_room();
    for (auto& b : g_bullet) if (b.p && g_bn912 < 64) { const void* rm; float bp[3]; if (!projectile_position(b.p, rm, bp)) continue; if (mr && rm != mr) { float q[3]; if (projectile_point_in(rm, mr, bp, q)) memcpy(bp, q, 12); } memcpy(g_bpos912[g_bn912++], bp, 12); }
}
int gun_live_bullets() { bullets_cache912(); return g_bn912; }   // DEV910 / DEV912 (game.cpp)
bool gun_near_live_bullet(const void* obj, float r) {   // DEV910 / DEV912: the object within r m of a live player bullet
    bullets_cache912(); const float* wp = (const float*)((const uint8_t*)obj + 0xac); const float s = g_worldScale, rr = r * r * s * s;
    for (int k = 0; k < g_bn912; k++) { const float dx = wp[0] - g_bpos912[k][0], dy = wp[1] - g_bpos912[k][1], dz = wp[2] - g_bpos912[k][2]; if (dx * dx + dy * dy + dz * dz < rr) return true; }
    return false;
}

void gun_note_bullet_mesh(const void* obj) {   // DEV911: this mesh flies with a bullet: its top is a bullet's, never a dropped weapon's
    const void* top = obj; for (int d = 0; d < 12; d++) { const void* p = *(void* const*)((const uint8_t*)top + 0x130); if (!p) break; top = p; }
    for (int i = 0; i < g_nBulletTop911; i++) if (g_bulletTop911[i] == top) return;
    if (g_nBulletTop911 < 32) g_bulletTop911[g_nBulletTop911++] = top; else g_bulletTop911[(g_nBulletTop911++) & 31] = top;
    for (auto& d : g_deadTops) if (d.top == top) { d.top = nullptr; LOG("MPVR_BULLET_TOP_DEV911: %p is a bullet's model: no longer hidden", top); }
    LOG("MPVR_BULLET_TOP_DEV911: bullet model %p kept drawn", top);
}

int gun_hand_key(int h) { if (!g_isInGame || !*g_isInGame) return -1;   /* DEV1094: only while a game runs (in the house after a game g_gun stayed valid: 10.93 crashed) */ for (int i = 0; i < 2; i++) if (g_gun[i].valid && g_gun[i].ws && g_gun[i].left == (h == 0)) return holster_ground_key(*(const int*)((const uint8_t*)g_gun[i].ws + 0x2d0)); return -1; }   /* DEV1092 */

int gun_pump_pocket(int delta) {   /* DEV1120: the pump shotgun's shells by its weapon id (7), owned or not: 0 = how many, - takes, + gives back */
    if (!g_isInGame || !*g_isInGame) return 0; void* inv = ammo_inv(7); const int p = inv ? ammo_pocket(inv) : -1; if (p < 0) { LOG("MPVR_POCKET_TRACE_DEV1120: no pump inventory"); return 0; } if (delta == 0) return p;
    int n = delta; if (delta < 0) { n = -delta < p ? -delta : p; ammo_set_pocket(inv, p - n); } else ammo_set_pocket(inv, p + n); LOG("MPVR_POCKET_TRACE_DEV1120: the pump's shells %d -> %d", p, delta < 0 ? p - n : p + n); return n; }
int gun_pocket_count(int key) {   /* DEV1105: the rounds in the pocket of the weapon of that kind, no log; -1: not in a game / no such weapon */ if (!g_isInGame || !*g_isInGame) return -1; if (key == 2) key = 1; for (int i = 0; i < g_nPlayerWs; i++) { const uint8_t* ws = (const uint8_t*)g_playerWs[i]; if (!ws || holster_ground_key(*(const int*)(ws + 0x2d0)) != key) continue; void* inv = ammo_inv(*(const int*)(ws + 0x2d0)); if (!inv) return -1; return ammo_pocket(inv); } { int holster_grant_id1295(int); const int id = holster_grant_id1295(key); void* inv = id >= 0 ? ammo_inv(id) : nullptr; if (inv) return ammo_pocket(inv); }   /* MPVR_CASE_POCKET_DEV1295: no weapon set yet: its ammo by its id */ return -1; }
int gun_mag_pocket(int key, int delta) {   /* DEV1092: the game's pocket of that weapon: + gives rounds back, - takes (returns how many moved) */
    if (!g_isInGame || !*g_isInGame) return 0; if (key == 2) key = 1; for (int i = 0; i < g_nPlayerWs; i++) { const uint8_t* ws = (const uint8_t*)g_playerWs[i]; if (!ws || holster_ground_key(*(const int*)(ws + 0x2d0)) != key) continue;
        void* inv = ammo_inv(*(const int*)(ws + 0x2d0)); const int p = inv ? ammo_pocket(inv) : -1; if (p <= 0 && delta < 0) LOG("MPVR_POCKET_TRACE_DEV1115: key %d (weapon %d): pocket %d, clip %d: nothing to take", key, *(const int*)(ws + 0x2d0), p, *(const int*)(ws + 0x2dc)); if (!inv || p < 0) return 0; int n = delta;
        if (delta < 0) { n = -delta < p ? -delta : p; ammo_set_pocket(inv, p - n); } else ammo_set_pocket(inv, p + n);
        LOG("MPVR_GAME_MAG_DEV1092: pocket of key %d: %d -> %d", key, p, delta < 0 ? p - n : p + n); return n; }
    { int holster_grant_id1295(int); const int id = holster_grant_id1295(key); void* inv = id >= 0 ? ammo_inv(id) : nullptr; const int p = inv ? ammo_pocket(inv) : -1;   /* MPVR_CASE_POCKET_DEV1295: no weapon set yet: its ammo by its id */
      if (inv && p >= 0) { int n = delta; if (delta < 0) { n = -delta < p ? -delta : p; ammo_set_pocket(inv, p - n); } else ammo_set_pocket(inv, p + n); LOG("MPVR_CASE_POCKET_DEV1295: pocket of key %d (weapon %d, no set yet): %d -> %d", key, id, p, delta < 0 ? p - n : p + n); return n; } }
    LOG("MPVR_POCKET_TRACE_DEV1115: key %d: no such weapon of the player (%d sets)", key, g_nPlayerWs); return 0; }

void sword1226_w2t(const float* W, bool dir, float* out) { world_to_track(g_bNow1204, W, dir, out); }   /* MPVR_SWORD_THROW_1226 */
float sword1226_floor(float x, float y, float z) { const void* r = vr_max_room(); return r ? floor_y(r, x, y, z, g_worldScale) : NAN; }
bool sword1226_blocked(const float* a, const float* b) { const void* r = vr_max_room(); return r && vr_level_blocked(r, a, b); }
float sword1226_tmul() { extern float g_vrTimeMul; return g_vrTimeMul; }
void gun_base_push1204(const CamSave& b) { g_bPrev1204 = g_bSeq1204 ? g_bNow1204 : b; g_bNow1204 = b; g_bSeq1204++; g_bT1204 = now_s(); }   /* DEV1204 */
static const char* particle_name1256(const void* msg) { return msg_particle_name ? msg_particle_name(msg) : nullptr; }   /* DEV1256 */
int gun_recent_shot_hand1256(int key, double win) { const double t = now_s(); for (int i = 0; i < 2; i++) { if (!g_gun[i].valid) continue; const int h = g_gun[i].left ? 0 : 1; if (t - g_gunShotAt[i] < win && gun_hand_key(h) == key) return h; } return -1; }   /* DEV1256: the hand whose gun of that key just fired */

int gun_clip_full1453(int key) {   /* MPVR_ENEMY_FULL_DEV1453: Max's weapon set of that kind filled to its clip size; returns the size (-1: none) */
    if (key == 2) key = 1; else if (key == 8) key = 7; const auto pl = player_now(); if (!pl || !sw_weapon_db || !sw_clip_size) return -1; const void* ars = arsenal_for_character(pl); if (!ars) return -1;
    for (int i = 0; i < g_nPlayerWs; i++) { uint8_t* ws = (uint8_t*)g_playerWs[i]; if (!ws || holster_ground_key(*(const int*)(ws + 0x2d0)) != key) continue; const int id = *(const int*)(ws + 0x2d0);
        const void* db = sw_weapon_db(ars, id); const int size = db ? sw_clip_size(db) : 0; if (size <= 0 || size > 1000) return -1; if (*(int*)(ws + 0x2dc) < size) { *(int*)(ws + 0x2dc) = size; our_w1458(ws); } return size; }
    return -1; }
int gun_fill_new1454() {   /* MPVR_HOUSE_GUNS_FULL_DEV1454: a level from the house: each firearm weapon set full when it first appears */
    static const void* s_pl; static bool seen[256]; const auto pl = player_now(); if (!pl || !sw_weapon_db || !sw_clip_size) return 0; if (pl != s_pl) { s_pl = pl; memset(seen, 0, sizeof seen); }
    const void* ars = arsenal_for_character(pl); if (!ars) return 0; int n = 0;
    for (int i = 0; i < g_nPlayerWs; i++) { uint8_t* ws = (uint8_t*)g_playerWs[i]; if (!ws) continue; const int id = *(const int*)(ws + 0x2d0); if (id < 3 || id > 15 || id == 12 || id == 13 || seen[id]) continue;
        const void* db = sw_weapon_db(ars, id); const int size = db ? sw_clip_size(db) : 0; if (size <= 0 || size > 1000) continue; seen[id] = true; g_magOwn1111[id] = true;
        if (*(int*)(ws + 0x2dc) < size) { LOG("MPVR_HOUSE_GUNS_FULL_DEV1454: weapon %d appeared in the level from the house: clip %d -> %d (loaded, ready)", id, *(const int*)(ws + 0x2dc), size); { *(int*)(ws + 0x2dc) = size; our_w1458(ws); } n++; } }
    return n; }
int gun_firearm_sets1452() {   /* MPVR_FULL_WAIT_DEV1452: firearm weapon sets Max has now */
    if (!player_now()) return 0; int n = 0; for (int i = 0; i < g_nPlayerWs; i++) { const uint8_t* ws = (const uint8_t*)g_playerWs[i]; if (!ws) continue; const int id = *(const int*)(ws + 0x2d0); if (id >= 3 && id <= 15 && id != 12 && id != 13) n++; }
    return n; }
static bool s_filled1573[256]; void gun_fill_reset1573() { memset(s_filled1573, 0, sizeof s_filled1573); LOG("MPVR_FILL_ONCE_DEV1573: a mission start: every weapon set gets filled once"); }
int gun_fill_all1432() {   /* MPVR_FULL_START_DEV1432: every firearm weapon set of Max full (its clip size) */
    const auto pl = player_now(); if (!pl || !sw_weapon_db || !sw_clip_size) return 0; const void* ars = arsenal_for_character(pl); if (!ars) return 0; int n = 0;
    for (int i = 0; i < g_nPlayerWs; i++) { uint8_t* ws = (uint8_t*)g_playerWs[i]; if (!ws) continue; const int id = *(const int*)(ws + 0x2d0); if (id < 3 || id > 15 || id == 12 || id == 13) continue;
        const void* db = sw_weapon_db(ars, id); const int size = db ? sw_clip_size(db) : 0; if (size <= 0 || size > 1000) continue; g_magOwn1111[id] = true;
        if (s_filled1573[id]) { if (*(int*)(ws + 0x2dc) < size) { static double l1573; if (now_s() - l1573 > 1.0) { l1573 = now_s(); LOG("MPVR_FILL_ONCE_DEV1573: weapon %d: clip %d of %d after its fill: a shot / unloaded, not filled again", id, *(const int*)(ws + 0x2dc), size); } } continue; }   /* MPVR_FILL_ONCE_DEV1573 */
        s_filled1573[id] = true; if (*(int*)(ws + 0x2dc) < size) { LOG("MPVR_FULL_START_DEV1432: weapon %d: clip %d -> %d (full at the mission start)", id, *(const int*)(ws + 0x2dc), size); { *(int*)(ws + 0x2dc) = size; our_w1458(ws); } n++; } }
    return n; }

/* MPVR_GAME_RECOIL_DEV1537: the recoil of every gun in the game, as in the house (armory kKickDeg / kKickCm by weapon): latched once a frame, applied to
   the gun hand's pose before the gun is placed and before the hands are drawn (the hand and the gun kick together); the other hand on it = 60 %. */
float armory_kick_key1537(int key, float* cm); int holster_ground_key(int weaponId);
static float s_kA1537[2], s_kB1537[2]; static double s_kT1537 = -10.0; static unsigned s_kF1537 = 0xffffffffu;
void gmuz_frame1545();
void gun_kick_frame1537(unsigned frame) { gmuz_frame1545();
    if (frame == s_kF1537) return; s_kF1537 = frame; const double t = now_s(); s_kT1537 = t; s_kA1537[0] = s_kA1537[1] = s_kB1537[0] = s_kB1537[1] = 0.f;
    { static double l1543; static unsigned n1543; n1543++; const double d0 = t - g_gunShotAt[0], d1 = t - g_gunShotAt[1]; if (t - l1543 > 1.0 && (d0 < 1.0 || d1 < 1.0 || t - l1543 > 10.0)) { l1543 = t; LOG("MPVR_RECOIL_TRACE_DEV1543: called %u frames, in game %d, gun0 valid %d ws %d left %d shot %.2f s ago, gun1 valid %d ws %d left %d shot %.2f s ago", n1543, g_isInGame ? (int)*g_isInGame : -1, (int)g_gun[0].valid, g_gun[0].ws ? 1 : 0, (int)g_gun[0].left, d0, (int)g_gun[1].valid, g_gun[1].ws ? 1 : 0, (int)g_gun[1].left, d1); } }   /* MPVR_RECOIL_TRACE_DEV1543 */
    if (!g_isInGame || !*g_isInGame) return;
    for (int i = 0; i < 2; i++) { if (!g_gun[i].ws) continue; const double dt = t - g_gunShotAt[i];   /* MPVR_GAME_RECOIL_DEV1545: valid is 0 for a fired gun */ if (dt < 0.0 || dt > 0.4) continue;
        const int h = g_gun[i].left ? 0 : 1; const int wid = *(const int*)((const uint8_t*)g_gun[i].ws + 0x2d0); const int key = holster_ground_key(wid); float cm = 0.f; const float deg = armory_kick_key1537(key, &cm);
        const bool two = g_vrTwoHandAttached && g_vrTwoHandSupport >= 0 && g_vrTwoHandSupport != h; const float e = expf(-(float)dt / 0.07f) * (two ? 0.6f : 1.f);
        { extern float g_gunRecoil1592; const float rc = g_gunRecoil1592 * 0.01f; s_kA1537[h] = rc * deg * e * 0.0174533f; s_kB1537[h] = rc * 0.01f * cm * e; }   /* MPVR_ARM_STEADY_DEV1592 */
        static double tl; if (dt < 0.02 && t - tl > 0.25) { tl = t; LOG("MPVR_GAME_RECOIL_DEV1537: hand %d weapon %d key %d: %.1f deg up, %.1f cm back%s", h, wid, key, deg * (two ? 0.6f : 1.f), cm * (two ? 0.6f : 1.f), two ? " (two hands: 60 %)" : ""); } } }
bool gun_kick_hands1537(HostHand* hh) {
    if (!hh || now_s() - s_kT1537 > 0.05) return false; bool any = false;
    for (int h = 0; h < 2; h++) { const float a = s_kA1537[h], b = s_kB1537[h]; if (a <= 0.f && b <= 0.f) continue; if (!hh[h].valid) continue; any = true; float* q = hh[h].quat; const float x = q[0], y = q[1], z = q[2], w = q[3];
        { const float v[3] = {0.f, 0.f, 1.f}; const float t[3] = {2.f * (y * v[2] - z * v[1]), 2.f * (z * v[0] - x * v[2]), 2.f * (x * v[1] - y * v[0])}; const float o[3] = {v[0] + w * t[0] + (y * t[2] - z * t[1]), v[1] + w * t[1] + (z * t[0] - x * t[2]), v[2] + w * t[2] + (x * t[1] - y * t[0])}; for (int k = 0; k < 3; k++) hh[h].pos[k] += b * o[k]; }   /* back along the hand */
        const float c = cosf(0.5f * a), sn = sinf(0.5f * a); q[0] = w * sn + x * c; q[1] = y * c + z * sn; q[2] = z * c - y * sn; q[3] = w * c - x * sn; }   /* the muzzle up (about the hand's own x) */
    return any; }

/* MPVR_GAME_MUZ_DEV1545: the game flash's own place per weapon (game key + 16 * variant) and hand, cm in the weapon's axes (x right, y up, z forward) */
int holster_hand_var1257(int h);
float g_gmuzHand1545 = 0.f, g_gmuzEd1545[3], g_gmuzShow1545 = 0.f; char g_gmuzStatus1545[96] = "TAKE A WEAPON INTO THE HAND";
extern const char* const kGmuzHand1545[2] = {"LEFT HAND", "RIGHT HAND"}; extern const char* const kGmuzShow1545[2] = {"OFF", "ON"};
static float s_gmuz1545[304][2][3]; static bool s_gmuzLd1545; static int s_gmuzCur1545 = -2; static double s_gmuzDirty1545 = -1.0;
static double s_gmuzSeen1591 = -100.0;   /* MPVR_GAME_FLASH_AT_DEV1591: the point is shown 8 s after a change */
static int gun_hand_wid1545(int h) { for (int i = 0; i < 2; i++) if (g_gun[i].ws && (g_gun[i].left ? 0 : 1) == h) return *(const int*)((const uint8_t*)g_gun[i].ws + 0x2d0); return -1; }
static int gun_hand_key1545(int h) { if (h < 0 || h > 1 || !g_isInGame || !*g_isInGame) return -1; const int wid = gun_hand_wid1545(h); if (wid < 0) return -1; const int key = holster_ground_key(wid); if (key <= 0 || key > 15) return -1;
    int v = holster_hand_var1257(h); if (v < 0 || v > 18) v = 0; return key + 16 * v; }
static void gmuz_io1545(bool save) { char p[640]; snprintf(p, sizeof p, "%s/mpvr_gmuz1545.txt", g_root);
    if (save) { FILE* f = fopen(p, "w"); if (!f) return; for (int k = 0; k < 304; k++) for (int h = 0; h < 2; h++) { const float* o = s_gmuz1545[k][h]; if (o[0] != 0.f || o[1] != 0.f || o[2] != 0.f) fprintf(f, "%d %d %.3f %.3f %.3f\n", k, h, o[0], o[1], o[2]); } fclose(f); return; }
    FILE* f = fopen(p, "r"); int n = 0; if (f) { int k, h; float a, b, c; while (fscanf(f, "%d %d %f %f %f", &k, &h, &a, &b, &c) == 5) if (k >= 0 && k < 304 && h >= 0 && h < 2) { s_gmuz1545[k][h][0] = a; s_gmuz1545[k][h][1] = b; s_gmuz1545[k][h][2] = c; n++; } fclose(f); }
    LOG("MPVR_GAME_MUZ_DEV1545: %d game flash places loaded (mpvr_gmuz1545.txt)", n); }
void gmuz_frame1545() { if (!s_gmuzLd1545) { s_gmuzLd1545 = true; gmuz_io1545(false); }
    const int h = g_gmuzHand1545 > 0.5f ? 1 : 0; const int k = gun_hand_key1545(h); const int cur = k >= 0 ? k * 2 + h : -1;
    if (cur != s_gmuzCur1545) { s_gmuzCur1545 = cur; if (k >= 0) memcpy(g_gmuzEd1545, s_gmuz1545[k][h], 12); else g_gmuzEd1545[0] = g_gmuzEd1545[1] = g_gmuzEd1545[2] = 0.f;
        if (k >= 0) snprintf(g_gmuzStatus1545, sizeof g_gmuzStatus1545, "%s: WEAPON %d (KEY %d, MODEL %d)", h ? "RIGHT HAND" : "LEFT HAND", gun_hand_wid1545(h), k % 16, k / 16); else snprintf(g_gmuzStatus1545, sizeof g_gmuzStatus1545, "%s: NO WEAPON IN THE HAND (IN THE GAME)", h ? "RIGHT HAND" : "LEFT HAND");
        LOG("MPVR_GAME_MUZ_DEV1545: editing %s", g_gmuzStatus1545); }
    else if (k >= 0 && memcmp(g_gmuzEd1545, s_gmuz1545[k][h], 12)) { memcpy(s_gmuz1545[k][h], g_gmuzEd1545, 12); s_gmuzDirty1545 = now_s(); s_gmuzSeen1591 = now_s(); }
    if (s_gmuzDirty1545 > 0.0 && now_s() - s_gmuzDirty1545 > 1.0) { s_gmuzDirty1545 = -1.0; gmuz_io1545(true); if (k >= 0) LOG("MPVR_GAME_MUZ_DEV1545: saved: key %d model %d hand %d: %.2f %.2f %.2f cm (x right, y up, z forward)", k % 16, k / 16, h, g_gmuzEd1545[0], g_gmuzEd1545[1], g_gmuzEd1545[2]); } }
const float* gun_gmuz1545(int h) { if (!s_gmuzLd1545) { s_gmuzLd1545 = true; gmuz_io1545(false); } const int k = gun_hand_key1545(h); return k >= 0 ? s_gmuz1545[k][h] : nullptr; }
bool gun_gmuz_show1545() { return (g_gmuzShow1545 > 0.5f || now_s() - s_gmuzSeen1591 < 8.0) && g_isInGame && *g_isInGame; }
void death1262_tick() { enc::death1262_now(); }   /* MPVR_DEATH_AB_1262 (encounters.h) */
