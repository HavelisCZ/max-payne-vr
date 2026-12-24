#include "mpvr_legik1316.h"   /* MPVR_LEG_IK_1316 */
#include "mpvr_legstr1324.h"   /* MPVR_STRAIGHT_LEGS_1324 */
static float g_w1328;   /* MPVR_STRAIGHT_AFTER_1328 */
extern "C" { extern float g_floorY1299, g_eyeP1299; extern int g_floorOk1299, g_floorStill1299; }   /* MPVR_FLOOR_1299 (core/main.cpp) */
extern double g_reloadBack1294;   /* MPVR_DEATH_LOAD_1294 */
int g_bookPtH1297 = -1; float g_bookHit1297[3];   /* MPVR_BOOK_POINTER_1297 */
double g_bookBack1296 = -99.0;   /* MPVR_BOOK_LSR_1296: RESUME in the book */
#include <algorithm>
namespace dc1248 { static void begin(); static void end(); }   /* MPVR_DRAW_COUNT_1248 */
#include <thread>
#include <unistd.h>
extern float g_mbShow;   /* MPVR_HANDS_ONLY_DEV1431 */
// Loads the Android build of Max Payne (libMaxPayne.so) into this process and replaces its
// Java-backed platform layer (OS_*, AND_*, NvAPK*, ...) with native implementations.
// The approach (load the game's own libMaxPayne.so and replace its Java-backed platform layer with native functions) was shown by TheOfficialFloW's PS Vita
// port (max_vita) and fgsfds's AArch64 Switch port (max_nx); this file shares no code with them (see NOTICE.md).

#include "game.h"
#include "height_calibration.h"
bool vr_crouch_on();
extern float g_modCrouch;
#include "mission_dev.h"
#include "cinemenu_ui.h"
#include "cinemenu_bridge.h"

#include <GLES3/gl3.h>
#include <android/log.h>
#include <android/looper.h>
#include <cmath>
#include <cxxabi.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <pthread.h>
#include <stdarg.h>
#include <unistd.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/system_properties.h>
#include <time.h>
#include <string>
#include <unordered_map>
#include <unwind.h>
#include <vector>

#include "audio.h"
#include "hook.h"
#include "host.h"
#include "internal.h"
#include "quat.h"
#include "cutscene_camera.h"
#include "panel.h"
#include "missing_files_screen.h"
#include "controls.h"
#include "gun.h"
#include "war_platform.h"
#include "settings.h"
#include "setup.h"
#include "sha256.h"
#include "trace.h"
#include "subtitles.h"
#include "holsters.h"   // MPVR_HOLSTERS_0954
#include "pclang1441.h"   // MPVR_PCLANG_DEV1441
extern bool g_classic936;
#include "vr_hands.h"
#include "vr_weapon_test.h"
namespace vr_weapon_test { int pending_choice = -1; }



static GLuint g_color, g_depth;
float armory_spin(int h);   // DEV447: armory.h
bool g_stereoOn;         // stereo world rendering is enabled for this run
bool g_stereoWorldPrev;  // the previous frame carried a stereo world, so this frame's 2D picture is an overlay
// Snap turning (comfort): the right stick's yaw is replaced by discrete turns of g_snapDeg, done by injecting full stick
// until the camera has turned that far, with the world hidden (blink) while it sweeps.
float g_snapDeg = 30.f;    // 0 = smooth turning as in the original game
float g_turnSpeed = 100.f; // degrees per second at full stick when smooth turning with controller aiming
bool g_snapActive;
int g_snapDir;
static int g_snapTicks, g_blinkFrames;
static float g_snapStartYaw, g_snapLastYaw;
// Settings (all editable in the options panel and saved to <root>/mpvr_settings.txt; floats so the panel can edit them in place)
float g_firstPerson = 1.f;   // 1 = first person (view point at Max's head), 0 = third person
float g_snapBlink = 1.f;     // hide the world while a snap turn sweeps
float g_vignette = 0.6f;     // comfort vignette strength while moving/turning (0 = off)
float g_hudDist = 1.5f, g_hudWidth = 1.2f, g_hudFollow = 1.f;
float g_infBT;   // DEV493: INFINITE BULLET TIME
float g_crouchExtra = 0.15f; // MPVR_HEIGHT_DEV186: metres of extra R3 crouch, adjustable 0..0.35
extern "C" { float g_maxSole1299 = 1e9f; double g_maxSoleT1299 = -10.0; float g_floorT1316 = -1e9f; }
extern "C" { extern float g_stat1313, g_natGame1313, g_maxLegR1313, g_ph1300, g_feetUp1327; }   /* MPVR_FEET_SET_1327 */   /* MPVR_STATURE_GAME_1313 */   /* MPVR_FEET_FLOOR_1299 */
float g_eyeTweak = 0.f;      // metres added to the eye height
float g_aimMode = 2.f;       // 0 = right stick aims (original), 1 = right controller aims, 2 = right controller aims while the grip is held
float g_redDot1204 = 0.f;   /* MPVR_RED_DOT_1204: SETTINGS > COMFORT > RED DOT (AIM) */
float g_loco1120 = 1.f;   /* MPVR_LOCO_OFF_1120: 0 = the left stick does not move the player */
float g_moveHead = 1.f;      // 1 = walk relative to where the head faces, 0 = relative to the aim
bool g_aimActive;            // controller aiming is in effect (stereo world, first person, not a cutscene)
static float g_bodyYaw;             // heading of the body frame the head and hand poses are relative to (game world, radians)
static bool g_bodyInit;
float g_aimOutX, g_aimOutY;  // injected right-stick values that steer the game camera onto the controller's aim
float g_headYawWorld;        // world yaw the head faces (head-relative walking)
static float g_pitchStickSign = -1.f; // which way the right stick's Y axis pitches the game camera
static int g_aimDelay = 2;           // frames between computing a stick command and the camera moving
float g_camYawNow;           // game camera yaw as of the latest render
static unsigned g_gmFrame;          // counts hk_gm_render calls
static unsigned g_pcFrame;          // g_gmFrame when MaxPayne_PlayerCamera::update last ran
static void* g_camTarget;           // X_CameraTarget the player camera is following (set by hk_pc_update)
static float g_toCam[12], g_toPlayer[12];  // room transforms: player's room -> camera's room, and back (translation + rotation rows)
static bool g_roomOk;
static float g_cmdAimYaw, g_cmdAimPitch;  // what the controller asks for (world yaw/pitch, radians)
static bool g_aimEngaged;           // the aiming hand is raised (grip/trigger, or always in 'controller' mode)
static bool g_aimOverride;          // the aim ray starts at the controller instead of Max's shoulder
static float g_aimOriginW[3];       // position of the aiming hand, in Max's room
static float g_aimDirP[3];          // direction the controller points, in Max's room
static float g_tintFake[4];         // debug.mpvr.tint: a screen tint that does not come from the game (see draw_tint)
bool g_objLog;               // debug.mpvr.objlog 1: log the objects the scene draws in the eye renders, and other per-frame details
int g_startPressFrames;      // frames of a synthetic Start press (opens the game's pause menu when the panel opens in play)
static GLuint g_eyeFbo;       // stereo: framebuffer the eye images are rendered through (also seen by the game as 'the screen')
static GLuint g_eyeFboMain;   // MPVR_SCOPE_FBO_09555: the real eye framebuffer id, also while the optic renders
static GLuint g_redirectFbo;  // while set, the game's 'default framebuffer' is this one (stereo eye rendering)

// ---- GL redirection -----------------------------------------------------------------------------

static void make_target() {
    glGenTextures(1, &g_color);
    glBindTexture(GL_TEXTURE_2D, g_color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, g_w, g_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenRenderbuffers(1, &g_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, g_depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, g_w, g_h);
    glGenFramebuffers(1, &g_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_color, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, g_depth);
    GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    LOG("game target %dx%d fbo=%u status=0x%x", g_w, g_h, g_fbo, st);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

static void (*real_glBindFramebuffer)(GLenum, GLuint);
// MPVR_MENUTRACE_DEV37 (diagnostics): a few frames of what the game draws in the city menu, written to the .dev camera log
static int g_mdTrace, g_mdLines;
bool g_cineMenuOn;   // the menu is drawn over the city this frame
static GLuint g_menuFbo;          // MPVR_CINEMENU_DEV31: the game's own target the menu is drawn into (its back buffer)
static GLint g_menuVp[4];         // ... and the part of it the menu uses
static void cam_diag(const char* fmt, ...);
#define MDLOG(...) do { if (g_mdTrace > 0 && g_mdLines++ < 120) cam_diag(__VA_ARGS__); } while (0)
static void hk_glBindFramebuffer(GLenum target, GLuint fb) {
    g_boundFbo_fwd = fb;
    // The game knows our offscreen target either as 0 or by its own id (it queried the binding); both mean "the screen".
    // (The game may have noted the eye framebuffer's id as the screen while an eye was being rendered.)
    GLuint real = (fb == 0 || fb == g_fbo || (g_eyeFbo && fb == g_eyeFbo) || (g_eyeFboMain && fb == g_eyeFboMain)) ? (g_redirectFbo ? g_redirectFbo : g_fbo) : fb;
    real_glBindFramebuffer(target, real);
    MDLOG("  bind t=%x fb=%u -> %u (redirect %u)", target, fb, real, g_redirectFbo);
}



// On a real Android window the depth/stencil contents are discarded at every buffer swap, and some of the game's
// 2D screens (the graphic-novel pages) draw with the depth test on without clearing first. Our offscreen target
// keeps the old contents, so emulate the discard by clearing depth and stencil after each present.
static bool g_clearDepthOnSwap = true;
static void clear_depth_stencil() {
    GLint prevFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
    GLboolean dm = GL_TRUE, sc = glIsEnabled(GL_SCISSOR_TEST);
    GLint sm = 0xFF, cs = 0;
    GLfloat cd = 1.f;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &dm);
    glGetIntegerv(GL_STENCIL_WRITEMASK, &sm);
    glGetFloatv(GL_DEPTH_CLEAR_VALUE, &cd);
    glGetIntegerv(GL_STENCIL_CLEAR_VALUE, &cs);
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
    glDepthMask(GL_TRUE);
    glStencilMask(0xFF);
    glClearDepthf(1.f);
    glClearStencil(0);
    if (sc) glDisable(GL_SCISSOR_TEST);
    glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    if (sc) glEnable(GL_SCISSOR_TEST);
    glDepthMask(dm);
    glStencilMask((GLuint)sm);
    glClearDepthf(cd);
    glClearStencil(cs);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prevFbo);
}

static bool g_stereoWorldFrame;   // this frame's 3D world was rendered per eye (see the stereo section)
// MPVR_CINE_VR_DEV30: a story scene (scripted camera) rendered in stereo VR from the game's own film camera. It is not VR play: weapons, hands,
// controls and snap turning treat it like the old flat cinema; only the picture (stereo layer, HUD overlay, screen tint) is the VR one.
static bool g_cineFrame, g_cinePrev;   // this / the previous frame was such a scene
static bool g_cineRender;             // an eye of such a scene is being rendered
static bool g_cineHideBody;           // ... and the film camera is at Max's head (a first-person shot): his own mesh is not drawn
static float g_cineVR = 1.f;          // debug.mpvr.cinevr 0 (DEV only): story scenes flat as before 0.30
static float g_cineTurn;
float g_cutsceneMode = 0.f; // DEV50: index 2 = ORIGINAL CAMERA VR, old indices preserved
//      // MPVR_CUTSCENE_MODE_DEV31: VR menu CUTSCENE MODE: 0 IMMERSIVE VR, 1 CINEMA SCREEN (the game's film on the virtual screen)
static bool g_cineUseVR = true;  // the mode shown now (follows CUTSCENE MODE at once: the VR menu or R3 in the scene)
// MPVR_CUTSCENE_DIAG_09557: the detection's own inputs, copied for the diagnostic log only
static const char* g_cutWhy = "-";
static bool g_cutPathOn;
static int g_cutPathKind;
static float g_cutDist = -1.f, g_cutCos;
double g_storyCineT = -10.0;   // DEV760
bool g_storyCine;                // MPVR_CUTSCENE_R3_DEV31: a story scene is on (the kill cam never is): R3 switches CUTSCENE MODE
              // MPVR_CINE_TURN_DEV30C: radians the right stick turned the view in the current story scene
static bool g_inSwapScreen;       // inside P_Driver::swapScreen (touch-control overlay + present)
bool g_recenterReq;
static bool is_player_part(void* obj);
static void* g_probeObjs[64];
static int g_nProbeObjs;
static bool g_probeRec;
static void* g_probeOnly;   // measurement: hide this one scene object (all its instances) as well
static bool g_probeHideAll;   // measurement: this eye render hides every instance of the player's mesh (compared with the render that keeps the gun)



// ---- stereo world rendering ---------------------------------------------------------------------------------
// MaxPayne_GameMode::renderMode draws the whole 3D world (sky, level scenes, post-process composite) for one camera
// into "the screen". It is run once per eye with the game camera moved to that eye's head-tracked pose, the screen
// redirected to the eye's image, and the field of view replaced by the headset's. The 2D picture the game draws
// afterwards (HUD) stays on the virtual screen and is composited over the world as a transparent overlay.
//
// Engine conventions (from disassembly and logged matrices): world is left-handed with y up; a camera's world
// rotation is 3 rows (right, up, forward) of floats at +0x88 (local copy at +0x58, position +0x7c / world +0xac);
// projection is built from tan(half angles) at +0x240 (x) and +0x244 (y) by P_Camera::validate, in prepare().

extern float g_chaptersOpen;   // DEV581 (settings.cpp)
float g_worldScale = 1.f;  // game units per metre
static uint8_t* g_hiddenFlag[512];   // enabled bytes of the player's primitive instances switched off for an eye render
static uint8_t g_hiddenOld[512];
static int g_nHidden;
static int g_hideCalls, g_hideDone;   // debug: hk_get_prim calls for the player's mesh / instances actually hidden in this eye render
static void restore_hidden_prims() {
    for (int i = 0; i < g_nHidden; i++) *g_hiddenFlag[i] = g_hiddenOld[i];
    g_nHidden = 0;
}
static float g_aimFromHand = 1.f;   // the aim ray (and the bullets) start at the controller instead of Max's eye
static float g_blackFix = 1.f;      // redraw an eye that came out black from Max's head position (debug.mpvr.blackfix 0 turns it off)
float g_dodgeBoost = 0.10f;   // MPVR_DODGE_09539: metres added to the apex of a sideways shoot-dodge (`debug.mpvr.dodgeboost`)
float g_eyeWall = 1.f;        // MPVR_6DOF_09539: `debug.mpvr.eyewall 0` switches the head-offset wall test off
float g_jumpDodge = 0.f;     // jump with a stick direction answers the game's dodge modifier as well, which makes it a shoot-dodge (the modifier is otherwise Y, on the move stick's controller)
float g_laser = 1.f;        // draw an aim line from the right controller while the grip is held
static int g_eyeDraws;               // glDrawElements calls during the current eye render (a black eye draws almost nothing)
static bool g_dbgProject;          // debug.mpvr.dbgproject 1: log the camera and hand-bone geometry of every eye render
static float g_keepMask = 0.f;     // debug.mpvr.keepmask: extra primitive instances of the player's mesh to keep (bit i = instance i)
static float g_keepPrim = -2.f;    // debug.mpvr.keepprim N: the hidden player mesh keeps its primitive instance N (the weapon)
float g_hideBody = 1.f;     // first person: Max's own body is not drawn (debug.mpvr.hidebody 0 shows it)
static bool g_refValid;
float g_refPos[3], g_refYaw;
static float g_turnHead[3]; static double g_turnHeadT=-1e9;
static void turn_reference_for_head(float ref[3], const float head[3], float c, float s) {
    const float x=head[0]-ref[0], z=head[2]-ref[2];
    ref[0]=head[0]-(x*c+z*s);
    ref[2]=head[2]-(-x*s+z*c);
}
static void turn_about_head(float delta) {
    // MPVR_TURN_PIVOT_DEV184: inverse-rotate the roomscale offset so yaw turns
    // around the current head, not the old recenter point. Hands use this same rig.
    if (g_refValid && g_firstPerson>.5f && now_s()-g_turnHeadT<.2) {
        turn_reference_for_head(g_refPos,g_turnHead,cosf(delta),sinf(delta));
        if (g_objLog) { static double tl; if(now_s()-tl>.25) {tl=now_s();LOG("MPVR_TURN_PIVOT_DEV184: yaw %.2f deg around head %.3f %.3f; ref %.3f %.3f",delta*57.2958f,g_turnHead[0],g_turnHead[2],g_refPos[0],g_refPos[2]);} }
    }
    g_bodyYaw+=delta;
}
static bool g_overrideOn;
void game_hide_native_weapon(void* object){
    if(!g_overrideOn||!object||g_nHidden>=512)return;
    // P_BaseObject::enable(bool), verified Mobile1.7: bit0 of uint16 at0x10c.
    // Save/restore only the low byte through the existing per-eye restoration list.
    uint8_t* flag=(uint8_t*)object+0x10c;
    if(*flag&1){g_hiddenFlag[g_nHidden]=flag;g_hiddenOld[g_nHidden++]=*flag;*flag&=~1u;}
}

static float g_tanX = 1.f, g_tanY = 1.f;
static GLuint g_hlEyeTex[2];

typedef void* (*GetCameraFn)(void*);
typedef bool (*LevelInitFn)(void*);
static GetCameraFn fn_getCamera;
InvalidateFn fn_invalidate;
static LevelInitFn fn_levelInit;

// Headless testing: a synthetic head, `debug.mpvr.fakehead=<yaw deg>,<pitch deg>,<x>,<y>,<z>`.
static void fake_stereo_frame(HostStereoFrame* sf) {
    char p[PROP_VALUE_MAX] = {0};
    __system_property_get(WARVR_PROP("fakehead"), p);
    float yaw = 0, pitch = 0, x = 0, y = 0, z = 0;
    sscanf(p, "%f,%f,%f,%f,%f", &yaw, &pitch, &x, &y, &z);
    float ya = yaw * 0.0174533f * 0.5f, pa = pitch * 0.0174533f * 0.5f;
    Quat qy = {0, sinf(ya), 0, cosf(ya)}, qp = {sinf(pa), 0, 0, cosf(pa)};
    Quat q = qmul(qy, qp);
    for (int e = 0; e < 2; e++) {
        float off[3] = {e == 0 ? -0.0315f : 0.0315f, 0, 0}, r[3];
        qrot(q, off, r);
        sf->eye[e].pos[0] = x + r[0]; sf->eye[e].pos[1] = y + r[1]; sf->eye[e].pos[2] = z + r[2];
        sf->eye[e].quat[0] = q.x; sf->eye[e].quat[1] = q.y; sf->eye[e].quat[2] = q.z; sf->eye[e].quat[3] = q.w;
        sf->eye[e].tanX = 1.2f; sf->eye[e].tanY = 1.2f;
    }
    sf->valid = true;
    // fake right hand: `debug.mpvr.fakehand=<yaw deg>,<pitch deg>` (in the same frame as the head)
    char h[PROP_VALUE_MAX] = {0};
    __system_property_get(WARVR_PROP("fakehand"), h);
    float hy = 0, hp = 0;
    sscanf(h, "%f,%f", &hy, &hp);
    float hya = hy * 0.0174533f * 0.5f, hpa = hp * 0.0174533f * 0.5f;
    Quat hq = qmul(Quat{0, sinf(hya), 0, cosf(hya)}, Quat{sinf(hpa), 0, 0, cosf(hpa)});
    Quat lq = hq;   // `debug.mpvr.fakelhand=<yaw deg>,<pitch deg>`: the left hand's own orientation (default: the same as the right one)
    {
        char l[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("fakelhand"), l);
        float ly = 0, lp = 0;
        if (sscanf(l, "%f,%f", &ly, &lp) == 2) { float lya = ly * 0.0174533f * 0.5f, lpa = lp * 0.0174533f * 0.5f; lq = qmul(Quat{0, sinf(lya), 0, cosf(lya)}, Quat{sinf(lpa), 0, 0, cosf(lpa)}); }
    }
    for (int i = 0; i < 2; i++) {
        sf->hand[i].valid = !(i == 1 && h[0] == 'x');   // fakehand=x: the right controller is not tracked (tests the tracking-loss handling)
        sf->hand[i].pos[0] = i == 0 ? -0.2f : 0.2f; sf->hand[i].pos[1] = -0.3f; sf->hand[i].pos[2] = -0.3f;
        {  // debug.mpvr.fakehandpos / fakelhandpos=<x>,<y>,<z>: where the fake right / left hand is (metres from the head's start position)
            char hp[PROP_VALUE_MAX] = {0};
            __system_property_get(i == 1 ? WARVR_PROP("fakehandpos") : WARVR_PROP("fakelhandpos"), hp);
            float px, py, pz;
            if (sscanf(hp, "%f,%f,%f", &px, &py, &pz) == 3) { sf->hand[i].pos[0] = px; sf->hand[i].pos[1] = py; sf->hand[i].pos[2] = pz; }
        }
        const Quat& q = i == 0 ? lq : hq;
        sf->hand[i].quat[0] = q.x; sf->hand[i].quat[1] = q.y; sf->hand[i].quat[2] = q.z; sf->hand[i].quat[3] = q.w;
    }
}

float g_leanCorr[3];  // metres, in the body frame: pulls the view point back inside Max's head when the user leans away

// Sets the level camera object `obj` (X_LevelRuntimeCamera; rotation rows at +0x58, position at +0x7c) to the pose of `eye`
// relative to the recentered head, carried by the game's own camera pose `base`. X_LevelRuntimeCamera::getCamera() copies
// this pose into the embedded P_Camera every time the renderer asks for it.
void gun_ground_emit(const CamSave& base);   // MPVR_GROUND_GUN_0910 (gun.cpp)
static void geocap_eye_begin(int eye); static void geocap_eye_end();   // MPVR_GEOCAP_DEV1046 (mp_geo_capture.h)
static void maxcap_eye_begin1358(int eye); static void maxcap_eye_end1358();   /* MPVR_MAXCAP_DEV1358 (mp_maxcap1358.h) */
bool g_handWorldValid[2]={false,false};
float g_handWorld[2][3], g_handWorldRot[2][9]; double g_handWorldT;   // MPVR_HAND_PICKUP_0910: the controllers in the game world (rows right, up, forward)
float g_vrHeadWorld[3]; double g_vrHeadT;   // MPVR_VR_COVER_0900: the last VR eye placed in the game world (gun.cpp: cover)
void maxbody_reapply1038(); float g_mbR1035[9], g_mbF1035[3], g_mbBase1037[3], g_mbCam1041[12], g_mbLatch1041[2][12], g_mbHandRoom1041[2][3]; double g_mbPlaced1035; static bool g_eyeInMax1177, g_mbInMax1177; static bool g_mbMoved1178; static float g_mbRoomM1178[12];   /* MPVR_BODY_DOOR_1178: the view point moved into the neighbouring room by this */   /* MPVR_BODY_DOOR_1177: the view point is given in Max's room already */   /* DEV1035: the camera's base rows, the head's forward in the room */
static void prob_eyes1179(int e, const float* at, const HostStereoFrame& sf);
static void place_camera_for_eye(uint8_t* obj, const CamSave& base, const HostStereoEye& eye) {
    const float* R0 = &base.rot[0];
    const float* R1 = &base.rot[3];
    const float* R2 = &base.rot[6];
    float c = cosf(-g_refYaw), s = sinf(-g_refYaw);
    float d[3] = {eye.pos[0] - g_refPos[0], eye.pos[1] - g_refPos[1], eye.pos[2] - g_refPos[2]};
    float rel[3] = {d[0] * c + d[2] * s, d[1], -d[0] * s + d[2] * c};  // rotated into the recentered heading
    Quat qy = {0, sinf(-g_refYaw * 0.5f), 0, cosf(-g_refYaw * 0.5f)};
    Quat qr = qmul(qy, Quat{eye.quat[0], eye.quat[1], eye.quat[2], eye.quat[3]});
    const float ax[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, -1}};  // head right, up, forward in OpenXR
    float axes[3][3];
    for (int i = 0; i < 3; i++) {
        float v[3];
        qrot(qr, ax[i], v);
        v[2] = -v[2];  // OpenXR (z back) -> engine camera space (z forward)
        for (int k = 0; k < 3; k++) axes[i][k] = v[0] * R0[k] + v[1] * R1[k] + v[2] * R2[k];  // -> game world
    }
    memcpy(g_mbR1035, base.rot, 36); memcpy(g_mbBase1037, base.pos, 12); g_mbInMax1177 = g_eyeInMax1177; g_mbMoved1178 = false; memcpy(g_mbF1035, axes[2], 12); g_mbPlaced1035 = now_s();
    float rig[3] = {(rel[0] + g_leanCorr[0]) * g_worldScale, (rel[1] + g_leanCorr[1]) * g_worldScale, (-rel[2] + g_leanCorr[2]) * g_worldScale};
    float pos[3];
    for (int k = 0; k < 3; k++) pos[k] = base.pos[k] + rig[0] * R0[k] + rig[1] * R1[k] + rig[2] * R2[k];
    memcpy(obj + 0x58, axes[0], 12);
    memcpy(obj + 0x64, axes[1], 12);
    memcpy(obj + 0x70, axes[2], 12);
    memcpy(obj + 0x7c, pos, 12);
    memcpy(g_mbCam1041, axes, 36); memcpy(g_mbCam1041 + 9, pos, 12);   /* DEV1041 */
    maxbody_reapply1038();
}


// First person: the view point moves from the game's third-person camera to Max's head. The player object (an X_Character
// from Helper_GetPlayerCharacter) holds an X_LevelRuntimeObjectBase at +0x34 whose position is at +0x7c and rotation rows at +0x58.
static char g_fpLastProp;
static float g_headUp = 0.14f;    // from the neck bone up to the eyes, metres (character-local)
static float g_headFwd = 0.08f;   // and forward
static float g_eyeHeight = 0.75f;   // metres above the character origin
static float g_eyeForward = 0.1f;  // metres ahead of it along the camera's horizontal heading
// `debug.mpvr.*` float properties override a setting at start and whenever they are set again; the options panel and the saved
// settings file otherwise stay in charge.
static bool prop_float(const char* name, float* out) {
    static std::unordered_map<std::string, std::string> last;
    char v[PROP_VALUE_MAX] = {0};
    __system_property_get(name, v);
    auto it = last.find(name);
    bool first = it == last.end();
    if (!first && it->second == v) return false;
    last[name] = v;
    if (!v[0]) return false;
    *out = (float)atof(v);
    return true;
}
static void poll_stereo_props() {
    if (!g_dev) return;
    char p[PROP_VALUE_MAX] = {0};
    static bool fpInit;
    __system_property_get(WARVR_PROP("fp"), p);
    if (!fpInit) { fpInit = true; if (p[0]) g_firstPerson = p[0] == '1' ? 1.f : 0.f; }  // later changes come from the controller
    else if (p[0] && p[0] != g_fpLastProp) { g_firstPerson = p[0] == '1' ? 1.f : 0.f; }
    g_fpLastProp = p[0];
    prop_float(WARVR_PROP("eyeh"), &g_eyeHeight);
    prop_float(WARVR_PROP("eyefwd"), &g_eyeForward);
    prop_float(WARVR_PROP("headup"), &g_headUp);
    prop_float(WARVR_PROP("headfwd"), &g_headFwd);
    prop_float(WARVR_PROP("hidebody"), &g_hideBody);
    prop_float(WARVR_PROP("keepprim"), &g_keepPrim);
    prop_float(WARVR_PROP("keepmask"), &g_keepMask);
    prop_float(WARVR_PROP("gunhand"), &g_gunAtHand);
    prop_float(WARVR_PROP("laser"), &g_laser);
    prop_float(WARVR_PROP("aim"), &g_aimMode);
    prop_float(WARVR_PROP("blackfix"), &g_blackFix);
    prop_float(WARVR_PROP("aimhand"), &g_aimFromHand);
    prop_float(WARVR_PROP("gunx"), &g_gunOff[0]);
    prop_float(WARVR_PROP("guny"), &g_gunOff[1]);
    prop_float(WARVR_PROP("gunz"), &g_gunOff[2]);
    { float o = g_objLog ? 1.f : 0.f; if (prop_float(WARVR_PROP("objlog"), &o)) g_objLog = o > 0.5f; }
    { float o = g_dbgProject ? 1.f : 0.f; if (prop_float(WARVR_PROP("dbgproject"), &o)) g_dbgProject = o > 0.5f; }
    prop_float(WARVR_PROP("snap"), &g_snapDeg);
    prop_float(WARVR_PROP("turnspeed"), &g_turnSpeed);
    prop_float(WARVR_PROP("scale3d"), &g_scale3d);
    prop_float(WARVR_PROP("fullaspect"), &g_fullAspect);
    prop_float(WARVR_PROP("weaponhand"), &g_weaponHand);
    prop_float(WARVR_PROP("bullettime"), &g_btButton);
    prop_float(WARVR_PROP("dodgeboost"), &g_dodgeBoost);   // MPVR_DODGE_09539
    prop_float(WARVR_PROP("eyewall"), &g_eyeWall);
    { extern float g_bodyFollowOn; prop_float(WARVR_PROP("bodyfollow"), &g_bodyFollowOn); }   // DEV220: debug.mpvr.bodyfollow 0 switches BODY FOLLOWS HEAD off         // MPVR_6DOF_09539
    prop_float(WARVR_PROP("painkiller"), &g_painkiller);
    prop_float(WARVR_PROP("vignette"), &g_vignette);
    { float d = (float)g_aimDelay; if (prop_float(WARVR_PROP("aimdelay"), &d)) g_aimDelay = (int)d; }
    {   // debug.mpvr.tint=<r>,<g>,<b>,<a> (0..1): a screen tint of its own (empty = none); debug.mpvr.hurt=<anything new>: Max takes 1 point of damage
        char t[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("tint"), t);
        float v[4] = {0, 0, 0, 0};
        if (t[0] && sscanf(t, "%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3]) == 4) memcpy(g_tintFake, v, sizeof v); else g_tintFake[3] = 0.f;
        static char lastHurt[PROP_VALUE_MAX];
        static bool hurtPrimed;
        char h[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("hurt"), h);
        if (!hurtPrimed) { hurtPrimed = true; strcpy(lastHurt, h); }
        if (h[0] && strcmp(h, lastHurt) != 0) {
            strcpy(lastHurt, h);
            static void* (*getPlayer)() = (void* (*)())dlsym(g_lib, "_Z25Helper_GetPlayerCharacterv");
            static bool (*causeDamage)(void*, float, int) = (bool (*)(void*, float, int))dlsym(g_lib, "_ZN11X_Character11causeDamageEfNS_9DeathAnimE");
            if (getPlayer && causeDamage && getPlayer()) { causeDamage(getPlayer(), 1.f, 0); LOG("debug: Max takes 1 damage"); }
        }
    }
}
// MPVR_STABLE_VIEW_096 (0.9.5.3: adaptive, OFF / ON / MAX). The first-person view point is Max's animated head ("neck") bone. In the
// walk and run cycles that bone bobs and sways by several centimetres every step, so the whole world swung with it although the headset
// was still. STABLE VIEW follows the bone through a low-pass in the CHARACTER's own frame. Small deviations (the per-step bob, a few cm)
// are followed very slowly; a large one (crouch, shoot-dodge, lying down: > 12 cm) is followed fast, so posture changes still move the
// view promptly. MAX also ignores the bone's sideways/forward sway almost entirely. Only the game's animated head offset is filtered:
// the character position and heading, the headset pose (place_camera_for_eye) and the hands/guns (placed from this same eye point)
// stay instant. OFF = the bone as before. Changes apply at once.
float g_stableView = 1.f;   // 0 OFF, 1 ON, 2 MAX
static bool idle1204() {   /* MPVR_STILL_VIEW_1204: Max stands = the left stick idle for 0.4 s */
    HostInput in{}; host_get_input(&in); static double tMove; const double t = now_s(); if (fabsf(in.axes[0]) > 0.15f || fabsf(in.axes[1]) > 0.15f) tMove = t; return t - tMove > 0.4; }
static void sway1204(bool still, const float raw[3], const float out[3], int mode) {   /* MPVR_IDLE_SWAY_1204: the head bone's sway and the view's, while Max stands */
    static double t0; static float rl[2], rh[2], ol[2], oh[2]; static bool on; static int said; const double t = now_s();
    if (!still) { on = false; return; }
    if (!on) { on = true; t0 = t; for (int i = 0; i < 2; i++) { rl[i] = rh[i] = raw[i ? 2 : 0]; ol[i] = oh[i] = out[i ? 2 : 0]; } return; }
    for (int i = 0; i < 2; i++) { const int k = i ? 2 : 0; rl[i] = fminf(rl[i], raw[k]); rh[i] = fmaxf(rh[i], raw[k]); ol[i] = fminf(ol[i], out[k]); oh[i] = fmaxf(oh[i], out[k]); }
    if (t - t0 >= 2.0) { if (said++ < 400) LOG("MPVR_IDLE_SWAY_1204: Max stands (STABLE VIEW %s): his head bone swayed %.1f cm sideways / %.1f cm forward in 2 s, the view %.1f / %.1f cm", mode <= 0 ? "OFF" : mode >= 3 ? "STILL" : mode == 2 ? "MAX" : "ON",
        (rh[0] - rl[0]) * 100.f, (rh[1] - rl[1]) * 100.f, (oh[0] - ol[0]) * 100.f, (oh[1] - ol[1]) * 100.f); on = false; } }
static void stable_head_offset(const void* player, float local[3]) {
    static float filt[3];
    static bool valid;
    static const void* who;
    static unsigned frame;
    static double last;
    const int mode = (int)(g_stableView + 0.5f);
    float raw1204[3]; memcpy(raw1204, local, 12); const bool still1204 = idle1204();   /* MPVR_STILL_VIEW_1204 */
    if (mode <= 0) { valid = false; sway1204(still1204, raw1204, local, mode); return; }
    const double t = now_s();
    const float jump = fabsf(local[0] - filt[0]) + fabsf(local[1] - filt[1]) + fabsf(local[2] - filt[2]);
    if (!valid || player != who || t - last > 0.5 || jump > 1.5f) {   // new character, level, resume or a teleport: no blend
        memcpy(filt, local, 12); valid = true; who = player; frame = g_gmFrame; last = t;
        return;
    }
    if (frame != g_gmFrame) {   // once per rendered game frame; further calls in the same frame reuse the value
        const float dt = (float)fmin(0.1, fmax(0.0, t - last));
        //                         sideways        up/down        forward
        const float slowOn[3]  = {0.60f,          0.45f,         0.60f};
        const float slowMax[3] = {1.50f,          0.80f,         1.50f};
        const float* slow = mode == 2 ? slowMax : slowOn;   /* MPVR_STILL_VIEW_1204: STILL (3) follows like ON while walking */
        for (int k = 0; k < 3; k++) {
            const float dev = local[k] - filt[k];
            if (mode >= 3 && still1204 && k != 1 && fabsf(dev) < 0.12f) continue;   /* MPVR_STILL_VIEW_1204: standing: no sideways / forward sway */
            // MPVR_6DOF_09539: the follow speed grows continuously with the deviation (slow up to 4 cm, fast from 12 cm). The former hard switch at
            // 12 cm let a dive, a landing or a crouch build up 12 cm of lag and then caught it up within a tenth of a second: the jolt of the
            // view at a shoot-dodge's take-off and landing.
            const float a = fminf(1.f, fmaxf(0.f, (fabsf(dev) - 0.04f) / 0.08f));
            const float tau = slow[k] * powf(0.08f / slow[k], a * a * (3.f - 2.f * a));
            filt[k] += dev * (1.f - expf(-dt / tau));
        }
        frame = g_gmFrame;
        last = t;
    }
    memcpy(local, filt, 12); sway1204(still1204, raw1204, local, mode);   /* MPVR_IDLE_SWAY_1204 */
}
// ---- MPVR_DODGE_09539: shoot-dodge view and height ---------------------------------------------------------------------------------------
// Max's character properties are at X_Character + 0x3a0 (airborne +0x40, shoot-dodging +0x47 / +0x72); his X_Gravity at X_Character + 0x610 holds the
// gravity and the velocity his physics integrates (a jump adds to it: X_Character::receive(X_CharacterMessage_Jump)).
// View: the first-person eye is Max's animated head bone. A dive throws that bone sideways and forwards by tens of centimetres and turns it with the body,
// so the view jumped and swung at take-off and landing. During a dodge the eye's horizontal place relative to Max is held where it was at take-off, in the
// body (view) frame; Max's trajectory (his position) and the head's height still move it, and the headset adds its own 6DOF on top as always. The hold
// blends in (0.15 s) and out (0.45 s) smoothly, so neither take-off nor landing moves the view at once. The body heading is not carried along by turns of
// the game's third-person camera during and just after a dodge.
// Height: a sideways dodge flies 0.10 m higher. Once Max is in the air and still rising, his upward speed v becomes sqrt(v^2 + 2 g h): the apex of his own
// ballistic flight is h higher, the game's physics carries him up and down (collisions, landing, bullet time unchanged). Forward / backward dodges keep
// their height.
namespace dodge_view {
static bool active;          // the game says Max is shoot-dodging
static double lastActiveT;   // when it last did
static bool back1430;        // MPVR_DODGE_BACK_DEV1430: this dodge flies backward
static float p;              // blend progress 0..1
static bool capture;         // take the horizontal hold from the next normal eye
static float hr, hf;         // held horizontal eye offset from Max's position, along the body's right / forward (world units)
static bool boostArmed;
static double startT;
static float startPos[3];
static float weight() { return p * p * (3.f - 2.f * p); }
static void body_axes(float right[3], float fwd[3]) {
    const float yb = g_bodyYaw;
    right[0] = -cosf(yb); right[1] = 0.f; right[2] = sinf(yb);
    fwd[0] = -sinf(yb); fwd[1] = 0.f; fwd[2] = -cosf(yb);
}
}  // namespace dodge_view
static bool dodge_recent() { return dodge_view::active || now_s() - dodge_view::lastActiveT < 1.0; }
bool dodge_now1265() { return dodge_view::active; }   /* DEV1265: armory.h MPVR_AIM_SYNC */
// Once per stereo frame, before the body heading and the eye are worked out.
static void dodge_poll(const uint8_t* pl) {
    using namespace dodge_view;
    static double lastT;
    const double t = now_s();
    const float dt = (float)fmin(0.1, fmax(0.0, t - lastT));
    lastT = t;
    const uint8_t* props = pl ? pl + 0x3a0 : nullptr;
    const bool dodging = props && g_firstPerson > 0.5f && (props[0x47] || props[0x72]);
    if (dodging && !active) { back1430 = false;
        capture = true;
        boostArmed = g_dodgeBoost > 0.f;
        startT = t;
        memcpy(startPos, pl + 0x34 + 0x7c, 12);
        LOG("MPVR_DODGE_09539: shoot-dodge start (view hold, sideways boost %.2f m)", g_dodgeBoost);
    }
    if (!dodging && active) LOG("MPVR_DODGE_09539: shoot-dodge end after %.2f s", t - startT);
    active = dodging;
    if (active) lastActiveT = t;
    if (active && pl && !back1430) { const float* ps = (const float*)(pl + 0x34 + 0x7c); const float d[3] = {ps[0] - startPos[0], ps[1] - startPos[1], ps[2] - startPos[2]}; float rr[3], ff[3]; body_axes(rr, ff); const float dr = d[0] * rr[0] + d[2] * rr[2], df = d[0] * ff[0] + d[2] * ff[2];   /* MPVR_DODGE_BACK_DEV1430 */
        if (sqrtf(dr * dr + df * df) > 0.04f * g_worldScale && df < 0.f && -df > fabsf(dr) * 0.7f) { back1430 = true; LOG("MPVR_DODGE_ARMS_DEV1432: a backward dodge: only the arms. MPVR_DODGE_BACK_DEV1430: a BACKWARD shoot-dodge: MAX BODY hidden while it lasts"); } }
    p = active ? fminf(1.f, p + dt / 0.15f) : fmaxf(0.f, p - dt / 0.45f);
    if (!pl) { p = 0.f; boostArmed = false; return; }
    if (!boostArmed || !active) { if (!active) boostArmed = false; return; }
    typedef const float* (*VecGetFn)(const void*);
    typedef void (*VecSetFn)(void*, const float*);
    static auto getG = (VecGetFn)dlsym(g_lib, "_ZNK9X_Gravity10getGravityEv");
    static auto getV = (VecGetFn)dlsym(g_lib, "_ZNK9X_Gravity11getVelocityEv");
    static auto setV = (VecSetFn)dlsym(g_lib, "_ZN9X_Gravity11setVelocityERK17M_Vector3TemplateIfE");
    if (!getG || !getV || !setV) { boostArmed = false; LOG("MPVR_DODGE_09539: X_Gravity not found, height unchanged"); return; }
    if (t - startT > 0.6) { boostArmed = false; LOG("MPVR_DODGE_09539: no rising flight seen, height unchanged"); return; }
    void* grav = (void*)(pl + 0x610);
    const float* G = getG(grav);
    const float* V = getV(grav);
    const float g = sqrtf(G[0] * G[0] + G[1] * G[1] + G[2] * G[2]);
    const float* pos = (const float*)(pl + 0x34 + 0x7c);
    const float d[3] = {pos[0] - startPos[0], pos[1] - startPos[1], pos[2] - startPos[2]};
    float right[3], fwd[3];
    body_axes(right, fwd);
    const float dr = d[0] * right[0] + d[2] * right[2], df = d[0] * fwd[0] + d[2] * fwd[2];
    // decided once Max is airborne and has moved 4 cm: the direction he actually flies, relative to the body heading
    if (!(isfinite(g) && g > 1e-3f) || !props[0x40] || sqrtf(dr * dr + df * df) < 0.04f * g_worldScale) return;
    boostArmed = false;
    const float up[3] = {-G[0] / g, -G[1] / g, -G[2] / g};
    const float vUp = V[0] * up[0] + V[1] * up[1] + V[2] * up[2];
    if (fabsf(dr) < fabsf(df)) { LOG("MPVR_DODGE_09539: forward/backward dodge, height unchanged"); return; }   // DEV301: as before 2.99
    if (!(vUp > 0.f)) { LOG("MPVR_DODGE_09539: sideways dodge already falling (v %.3f), height unchanged", vUp); return; }
    const float v2 = sqrtf(vUp * vUp + 2.f * g * g_dodgeBoost * g_worldScale);
    float nv[3];
    for (int k = 0; k < 3; k++) nv[k] = V[k] + (v2 - vUp) * up[k];
    setV(grav, nv);
    LOG("MPVR_DODGE_09539: sideways dodge %s: upward speed %.3f -> %.3f (g %.2f): apex +%.2f m", dr > 0.f ? "right" : "left", vUp, v2, g, g_dodgeBoost);
}
// Called by player_eye_position with the normal eye: during a dodge the eye's horizontal place is blended toward the held one.
static void dodge_view_apply(const float pos[3], float out[3]) {
    using namespace dodge_view;
    float right[3], fwd[3];
    body_axes(right, fwd);
    if (capture) {
        const float o[3] = {out[0] - pos[0], out[1] - pos[1], out[2] - pos[2]};
        hr = o[0] * right[0] + o[2] * right[2];
        hf = o[0] * fwd[0] + o[2] * fwd[2];
        capture = false;
    }
    const float w = weight();
    if (w <= 0.f) return;
    const float held[3] = {pos[0] + hr * right[0] + hf * fwd[0], out[1], pos[2] + hr * right[2] + hf * fwd[2]};
    for (int k = 0; k < 3; k++) out[k] += (held[k] - out[k]) * w;
}
static bool player_eye_position_raw(float out[3]);
// MPVR_PERF_09543: the eye point is asked for 4 to 6 times per frame (the view, the aim, the gun, the wall test...); it is the same within a frame, so the
// skeleton is read once per stereo frame.
static bool player_eye_position(float out[3]) {
    static unsigned gmFrame = ~0u;
    static uint64_t frame = ~0ull;
    static bool ok;
    static float cached[3];
    if (gmFrame != g_gmFrame || frame != g_frame) { ok = player_eye_position_raw(cached); gmFrame = g_gmFrame; frame = g_frame; }
    if (ok) memcpy(out, cached, 12);
    return ok;
}
static bool player_eye_position_raw(float out[3]) {
    static void* (*getPlayer)() = (void* (*)())dlsym(g_lib, "_Z25Helper_GetPlayerCharacterv");
    typedef void* (*GetSkelFn)(const void*);
    typedef void* (*GetNameFn)(const void*);
    typedef void (*BoneFn)(const void*, const char*, float*, bool);
    static auto getSkel = (GetSkelFn)dlsym(g_lib, "_ZNK11X_Character19getSharedDBSkeletonEv");
    static auto getHeadName = (GetNameFn)dlsym(g_lib, "_ZNK18X_SharedDBSkeleton25getDeathAngleHeadBoneNameEv");
    static auto getBone = (BoneFn)dlsym(g_lib, "_ZNK11X_Character13getBoneOffsetEPKcR19M_Matrix4x3TemplateIfEb");
    if (!getPlayer) return false;
    const uint8_t* pl = (const uint8_t*)getPlayer();
    if (!pl) return false;
    float pos[3], rot[9];
    memcpy(pos, pl + 0x34 + 0x7c, 12);
    memcpy(rot, pl + 0x34 + 0x58, 36);
    if (!isfinite(pos[0]) || !isfinite(pos[1]) || !isfinite(pos[2])) return false;
    // Head: the skeleton's head ("neck") bone, character-local, so crouching, diving and lying down move the view point with it.
    float local[3] = {0.f, g_eyeHeight - g_headUp, 0.f};  // fallback: fixed height above the character origin
    if (getSkel && getHeadName && getBone) {
        void* skel = getSkel(pl);
        void* nm = skel ? getHeadName(skel) : nullptr;
        const char* bone = nm ? *(const char* const*)((const char*)nm + 8) : nullptr;
        if (bone) {
            float m[12] = {0};
            getBone(pl, bone, m, false);
            if (isfinite(m[9]) && isfinite(m[10]) && isfinite(m[11]) && fabsf(m[10]) > 0.05f) { local[0] = m[9]; local[1] = m[10]; local[2] = m[11]; }
        }
    }
    stable_head_offset(pl, local);
    { static bool cOn; static double cT; static float cY;   // DEV492: crouched: not higher than the crouched head
        if (vr_crouch_on()) { const double tn = now_s(); if (!cOn) { cOn = true; cT = tn; cY = 1e9f; } if (tn - cT > 0.5) { cY = fminf(cY, local[1]); local[1] = fminf(local[1], cY); } }
        else cOn = false; }
    // All eyes, hands, weapon placement and pickup tests share this one base.
    // Animate extra crouch once per game frame; repeated eye queries see the same value.
    static float extra=0;static double extraTime=0;static unsigned extraFrame=~0u;
    if(extraFrame!=g_gmFrame){
        double t=now_s();extra=height_calibration::advance(extra,(g_modCrouch>.5f && vr_crouch_on())?g_crouchExtra:0.f,float(t-extraTime));
        extraTime=t;extraFrame=g_gmFrame;
    }
    local[1] += g_headUp + g_eyeTweak - extra;
    local[2] += g_headFwd;
    for (int k = 0; k < 3; k++)
        out[k] = pos[k] + (local[0] * rot[k] + local[1] * rot[3 + k] + local[2] * rot[6 + k]) * g_worldScale;
    dodge_view_apply(pos, out);   // MPVR_DODGE_09539
    return true;
}


// ---- comfort vignette ------------------------------------------------------------------------------------------
// While Max moves or the view turns, the edges of each eye image are darkened (narrowing the field of view reduces the
// sense of motion that causes discomfort). The amount follows a smoothed "motion level" times the user's strength setting.
static GLuint g_vigProg, g_vigVao, g_vigUAmount;
static float g_comfortLevel;

// ---- screen tint (damage flash, fades) ------------------------------------------------------------------------------------------------
// The game tints the whole screen by drawing a full-screen sprite in the HUD scene (MaxPayne_HUDFadeLayer: the red flash when Max is hit, fades to and from
// black). On the floating HUD picture that is a coloured rectangle, so in the stereo world the sprite is switched off (hk_fade_layer_update) and its colour is
// drawn over each eye's whole view instead.
static float g_tint[4];            // r, g, b, a of the game's screen tint (gamma-encoded colour, plain alpha)
static unsigned g_tintFrame;       // g_gmFrame when it was last set
static GLuint g_tintProg, g_tintVao, g_tintUCol;
static void tint_init() {
    const char* vs = "#version 300 es\nvoid main(){ vec2 p = vec2((gl_VertexID<<1)&2, gl_VertexID&2); gl_Position = vec4(p*2.0-1.0, 0.0, 1.0); }\n";
    const char* fs = "#version 300 es\nprecision mediump float;\nuniform vec4 col; out vec4 o; void main(){ o = col; }\n";
    auto compile = [](GLenum type, const char* src) {
        GLuint sh = glCreateShader(type);
        glShaderSource(sh, 1, &src, nullptr);
        glCompileShader(sh);
        GLint ok = 0;
        glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[256]; glGetShaderInfoLog(sh, sizeof log, nullptr, log); LOG("tint shader: %s", log); }
        return sh;
    };
    g_tintProg = glCreateProgram();
    glAttachShader(g_tintProg, compile(GL_VERTEX_SHADER, vs));
    glAttachShader(g_tintProg, compile(GL_FRAGMENT_SHADER, fs));
    glLinkProgram(g_tintProg);
    g_tintUCol = (GLuint)glGetUniformLocation(g_tintProg, "col");
    glGenVertexArrays(1, &g_tintVao);
}

static void vignette_init() {
    const char* vs = "#version 300 es\nout vec2 uv; void main(){ vec2 p = vec2((gl_VertexID<<1)&2, gl_VertexID&2);\n"
                     "  uv = p; gl_Position = vec4(p*2.0-1.0, 0.0, 1.0); }\n";
    const char* fs = "#version 300 es\nprecision mediump float;\nin vec2 uv; uniform float amount; out vec4 o;\n"
                     "void main(){ float d = length((uv - 0.5) * 2.0); float inner = 1.3 - amount; \n"
                     "  o = vec4(0.0, 0.0, 0.0, smoothstep(inner, inner + 0.55, d)); }\n";
    auto compile = [](GLenum type, const char* src) {
        GLuint sh = glCreateShader(type);
        glShaderSource(sh, 1, &src, nullptr);
        glCompileShader(sh);
        GLint ok = 0;
        glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[256]; glGetShaderInfoLog(sh, sizeof log, nullptr, log); LOG("vignette shader: %s", log); }
        return sh;
    };
    g_vigProg = glCreateProgram();
    glAttachShader(g_vigProg, compile(GL_VERTEX_SHADER, vs));
    glAttachShader(g_vigProg, compile(GL_FRAGMENT_SHADER, fs));
    glLinkProgram(g_vigProg);
    g_vigUAmount = (GLuint)glGetUniformLocation(g_vigProg, "amount");
    glGenVertexArrays(1, &g_vigVao);
}

// motion = how hard the view is moving this frame (0..1): Max's speed and the camera's turn rate.
static void update_comfort(const float* r2, const float* playerPos, float dt) {   // MPVR_KILLCAM_CALM_DEV30: r2 = the view's forward row (kept still during the kill cam)
    static float lastPos[3], lastYaw;
    static bool have;
    float yaw = atan2f(-r2[0], -r2[2]);
    float motion = 0.f;
    if (have && dt > 0.0005f && dt < 0.25f) {
        float dx = playerPos[0] - lastPos[0], dz = playerPos[2] - lastPos[2];
        float speed = sqrtf(dx * dx + dz * dz) / dt;  // units (metres) per second
        float dy = yaw - lastYaw;
        while (dy > 3.14159f) dy -= 6.28318f;
        while (dy < -3.14159f) dy += 6.28318f;
        float turn = fabsf(dy) / dt * 57.2958f;  // degrees per second
        if (speed > 12.f) speed = 0.f;           // a teleport (level change), not movement
        motion = fminf(1.f, fmaxf(speed / 4.5f, turn / 90.f));
    }
    have = true;
    memcpy(lastPos, playerPos, 12);
    lastYaw = yaw;
    float k = motion > g_comfortLevel ? fminf(1.f, dt * 12.f) : fminf(1.f, dt * 2.5f);  // rises quickly, fades slowly
    g_comfortLevel += (motion - g_comfortLevel) * k;
}


// ---- aim line ------------------------------------------------------------------------------------------------------------------
// The game only raises Max's gun while he is shooting, so holding the grip would show nothing of where you are aiming. While the grip
// is held a faint line is drawn from the right controller along its pointing direction, straight into each eye image (the geometry
// comes from the tracked poses alone, so it is the same ray the game's aim dot sits on).
static GLuint g_lasProg, g_lasVao, g_lasUPts, g_lasUCol;
static void laser_init() {
    const char* vs = "#version 300 es\nuniform vec4 pts[4]; out float a; void main(){ vec4 q = pts[gl_VertexID]; a = q.z; gl_Position = vec4(q.xy, 0.0, 1.0); }\n";
    const char* fs = "#version 300 es\nprecision mediump float;\nin float a; uniform vec3 col; out vec4 o; void main(){ o = vec4(col, a); }\n";
    auto compile = [](GLenum type, const char* src) {
        GLuint sh = glCreateShader(type);
        glShaderSource(sh, 1, &src, nullptr);
        glCompileShader(sh);
        GLint ok = 0;
        glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[256]; glGetShaderInfoLog(sh, sizeof log, nullptr, log); LOG("laser shader: %s", log); }
        return sh;
    };
    g_lasProg = glCreateProgram();
    glAttachShader(g_lasProg, compile(GL_VERTEX_SHADER, vs));
    glAttachShader(g_lasProg, compile(GL_FRAGMENT_SHADER, fs));
    glLinkProgram(g_lasProg);
    g_lasUPts = (GLuint)glGetUniformLocation(g_lasProg, "pts");
    g_lasUCol = (GLuint)glGetUniformLocation(g_lasProg, "col");
    glGenVertexArrays(1, &g_lasVao);
}
static void laser_quad1204(int w, int h, const float* pts, float cr, float cg, float cb);   /* MPVR_RED_DOT_1204 */
static float g_lasLen1208 = 5.f;
static void draw_laser(int w, int h, const HostStereoEye& eye, const HostHand& hand) {
    if (!g_lasProg) laser_init();
    if (!g_lasProg || !hand.valid) return;
    Quat qe = {-eye.quat[0], -eye.quat[1], -eye.quat[2], eye.quat[3]};  // conjugate: world -> eye
    float rel[3] = {hand.pos[0] - eye.pos[0], hand.pos[1] - eye.pos[1], hand.pos[2] - eye.pos[2]};
    float S[3], d0[3], d[3];
    qrot(qe, rel, S);
    const float fwd[3] = {0, 0, -1};
    qrot(Quat{hand.quat[0], hand.quat[1], hand.quat[2], hand.quat[3]}, fwd, d0);
    qrot(qe, d0, d);
    // keep the part in front of the eye
    float t0 = 0.f;
    if (S[2] > -0.08f) {
        if (d[2] > -0.05f) return;
        t0 = (-0.08f - S[2]) / d[2];
    }
    float A[3] = {S[0] + d[0] * t0, S[1] + d[1] * t0, S[2] + d[2] * t0};
    const float len = g_lasLen1208;   /* MPVR_AIM_DOT_1208: up to what it hits */
    float B[3] = {S[0] + d[0] * (t0 + len), S[1] + d[1] * (t0 + len), S[2] + d[2] * (t0 + len)};
    if (B[2] > -0.08f) return;
    auto proj = [&](const float P[3], float out[2]) { out[0] = P[0] / (-P[2]) / eye.tanX; out[1] = P[1] / (-P[2]) / eye.tanY; };
    float a2[2], b2[2];
    proj(A, a2);
    proj(B, b2);
    // thickness in pixels, perpendicular to the line on the screen
    float ax = a2[0] * w * 0.5f, ay = a2[1] * h * 0.5f, bx = b2[0] * w * 0.5f, by = b2[1] * h * 0.5f;
    float dx = bx - ax, dy = by - ay, dl = sqrtf(dx * dx + dy * dy);
    if (dl < 1e-3f) return;
    float nx = -dy / dl, ny = dx / dl;
    const float wa = 3.5f, wb = 1.2f;  // half widths in pixels (thicker near the hand)
    float pts[16] = {
        (ax + nx * wa) / (w * 0.5f), (ay + ny * wa) / (h * 0.5f), 0.55f, 0.f,
        (ax - nx * wa) / (w * 0.5f), (ay - ny * wa) / (h * 0.5f), 0.55f, 0.f,
        (bx + nx * wb) / (w * 0.5f), (by + ny * wb) / (h * 0.5f), 0.f, 0.f,
        (bx - nx * wb) / (w * 0.5f), (by - ny * wb) / (h * 0.5f), 0.f, 0.f};
    laser_quad1204(w, h, pts, 1.0f, 0.35f, 0.25f);
}
static void laser_quad1204(int w, int h, const float* pts, float cr, float cg, float cb) {   /* MPVR_RED_DOT_1204: the aim line draw, shared with the red dot */
    GLint prog = 0, vao = 0, vp[4], src = 0, dst = 0, srcA = 0, dstA = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_VIEWPORT, vp);
    glGetIntegerv(GL_BLEND_SRC_RGB, &src); glGetIntegerv(GL_BLEND_DST_RGB, &dst);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcA); glGetIntegerv(GL_BLEND_DST_ALPHA, &dstA);
    GLboolean blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST), cull = glIsEnabled(GL_CULL_FACE), scissor = glIsEnabled(GL_SCISSOR_TEST);
    glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(g_lasProg);
    glUniform4fv((GLint)g_lasUPts, 4, pts);
    glUniform3f((GLint)g_lasUCol, cr, cg, cb);
    glBindVertexArray(g_lasVao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray((GLuint)vao);
    glUseProgram((GLuint)prog);
    glBlendFuncSeparate((GLenum)src, (GLenum)dst, (GLenum)srcA, (GLenum)dstA);
    (blend ? glEnable : glDisable)(GL_BLEND);
    (depth ? glEnable : glDisable)(GL_DEPTH_TEST);
    (cull ? glEnable : glDisable)(GL_CULL_FACE);
    (scissor ? glEnable : glDisable)(GL_SCISSOR_TEST);
    glViewport(vp[0], vp[1], vp[2], vp[3]);
}

static GLuint s_adProg1208, s_adURect1208;
static void draw_aimdot1208(int w, int h, const HostStereoEye& eye, const HostHand& hand, float m) {   /* MPVR_AIM_DOT_1208: a round red dot where the aim ray hits (a 3D point: right in both eyes) */
    if (!s_adProg1208) {
        const char* vs = "#version 300 es\nuniform vec4 rect; out vec2 uv; void main(){ vec2 c = vec2(float(gl_VertexID & 1), float(gl_VertexID >> 1)) * 2.0 - 1.0; uv = c; gl_Position = vec4(rect.xy + c * rect.zw, 0.0, 1.0); }\n";
        const char* fs = "#version 300 es\nprecision mediump float;\nin vec2 uv; out vec4 o; void main(){ float r = length(uv); float core = 1.0 - smoothstep(0.30, 0.42, r); float glow = exp(-r * r * 7.0) * 0.45; vec3 c = mix(vec3(1.0, 0.05, 0.03), vec3(1.0, 0.6, 0.5), (1.0 - smoothstep(0.0, 0.25, r)) * core); o = vec4(c * (core + glow), 1.0); }\n";
        auto cs = [](GLenum t, const char* src) { GLuint sh = glCreateShader(t); glShaderSource(sh, 1, &src, nullptr); glCompileShader(sh); GLint ok = 0; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok); if (!ok) { char l[256]; glGetShaderInfoLog(sh, sizeof l, nullptr, l); LOG("MPVR_AIM_DOT_1208: shader %s", l); } return sh; };
        s_adProg1208 = glCreateProgram(); glAttachShader(s_adProg1208, cs(GL_VERTEX_SHADER, vs)); glAttachShader(s_adProg1208, cs(GL_FRAGMENT_SHADER, fs)); glLinkProgram(s_adProg1208);
        s_adURect1208 = (GLuint)glGetUniformLocation(s_adProg1208, "rect");
    }
    if (!g_lasProg) laser_init();
    if (!s_adProg1208 || !g_lasVao || !hand.valid) return;
    const Quat qe = {-eye.quat[0], -eye.quat[1], -eye.quat[2], eye.quat[3]}; const float fwd[3] = {0, 0, -1}; float d0[3], P[3];
    qrot(Quat{hand.quat[0], hand.quat[1], hand.quat[2], hand.quat[3]}, fwd, d0);
    const float rel[3] = {hand.pos[0] + d0[0] * m - eye.pos[0], hand.pos[1] + d0[1] * m - eye.pos[1], hand.pos[2] + d0[2] * m - eye.pos[2]}; qrot(qe, rel, P);
    if (P[2] > -0.08f) return;
    const float z = -P[2], ang = fmaxf(0.012f / z, 0.0045f);   /* a dot about 2.4 cm across, never under 0.5 degrees */
    const float x = P[0] / z / eye.tanX, y = P[1] / z / eye.tanY;
    GLint prog = 0, vao = 0, vp[4], src = 0, dst = 0, srcA = 0, dstA = 0; glGetIntegerv(GL_CURRENT_PROGRAM, &prog); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao); glGetIntegerv(GL_VIEWPORT, vp);
    glGetIntegerv(GL_BLEND_SRC_RGB, &src); glGetIntegerv(GL_BLEND_DST_RGB, &dst); glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcA); glGetIntegerv(GL_BLEND_DST_ALPHA, &dstA);
    const GLboolean blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST), cull = glIsEnabled(GL_CULL_FACE), scissor = glIsEnabled(GL_SCISSOR_TEST);
    glViewport(0, 0, w, h); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST); glEnable(GL_BLEND); glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
    glUseProgram(s_adProg1208); glUniform4f((GLint)s_adURect1208, x, y, ang / eye.tanX, ang / eye.tanY);
    glBindVertexArray(g_lasVao); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray((GLuint)vao); glUseProgram((GLuint)prog); glBlendFuncSeparate((GLenum)src, (GLenum)dst, (GLenum)srcA, (GLenum)dstA);
    (blend ? glEnable : glDisable)(GL_BLEND); (depth ? glEnable : glDisable)(GL_DEPTH_TEST); (cull ? glEnable : glDisable)(GL_CULL_FACE); (scissor ? glEnable : glDisable)(GL_SCISSOR_TEST); glViewport(vp[0], vp[1], vp[2], vp[3]);
}
static void draw_tint(int w, int h) {
    float c[4] = {g_tint[0], g_tint[1], g_tint[2], g_tint[3]};
    if (g_gmFrame - g_tintFrame > 3) c[3] = 0.f;   // the game stopped updating it (a stale tint must not stay on)
    if (g_tintFake[3] > c[3]) memcpy(c, g_tintFake, sizeof c);
    if (c[3] < 0.004f || !g_tintProg) return;
    GLint prog = 0, vao = 0, vp[4], src = 0, dst = 0, srcA = 0, dstA = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_VIEWPORT, vp);
    glGetIntegerv(GL_BLEND_SRC_RGB, &src); glGetIntegerv(GL_BLEND_DST_RGB, &dst);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcA); glGetIntegerv(GL_BLEND_DST_ALPHA, &dstA);
    GLboolean blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST), cull = glIsEnabled(GL_CULL_FACE), scissor = glIsEnabled(GL_SCISSOR_TEST);
    glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(g_tintProg);
    glUniform4f((GLint)g_tintUCol, c[0], c[1], c[2], fminf(c[3], 1.f));
    glBindVertexArray(g_tintVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray((GLuint)vao);
    glUseProgram((GLuint)prog);
    glBlendFuncSeparate((GLenum)src, (GLenum)dst, (GLenum)srcA, (GLenum)dstA);
    (blend ? glEnable : glDisable)(GL_BLEND);
    (depth ? glEnable : glDisable)(GL_DEPTH_TEST);
    (cull ? glEnable : glDisable)(GL_CULL_FACE);
    (scissor ? glEnable : glDisable)(GL_SCISSOR_TEST);
    glViewport(vp[0], vp[1], vp[2], vp[3]);
}

static void draw_vignette(int w, int h) {
    float amount = g_comfortLevel * g_vignette;
    if (amount < 0.02f || !g_vigProg) return;
    GLint prog = 0, vao = 0, vp[4], src = 0, dst = 0, srcA = 0, dstA = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_VIEWPORT, vp);
    glGetIntegerv(GL_BLEND_SRC_RGB, &src); glGetIntegerv(GL_BLEND_DST_RGB, &dst);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcA); glGetIntegerv(GL_BLEND_DST_ALPHA, &dstA);
    GLboolean blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST), cull = glIsEnabled(GL_CULL_FACE), scissor = glIsEnabled(GL_SCISSOR_TEST);
    glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(g_vigProg);
    glUniform1f((GLint)g_vigUAmount, amount);
    glBindVertexArray(g_vigVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray((GLuint)vao);
    glUseProgram((GLuint)prog);
    glBlendFuncSeparate((GLenum)src, (GLenum)dst, (GLenum)srcA, (GLenum)dstA);
    (blend ? glEnable : glDisable)(GL_BLEND);
    (depth ? glEnable : glDisable)(GL_DEPTH_TEST);
    (cull ? glEnable : glDisable)(GL_CULL_FACE);
    (scissor ? glEnable : glDisable)(GL_SCISSOR_TEST);
    glViewport(vp[0], vp[1], vp[2], vp[3]);
}


// Object positions are relative to the room the object is in. To compare the camera with Max (or place a view point), Max's position
// has to be moved into the camera's room with the room-to-room transform (X_LevelRuntimeRoom::findTransform).
typedef const void* (*GetRoomFn)(const void*);
typedef int (*FindTransformFn)(const void*, const void*, float*);  // (this room, other room, out Matrix4x3) -> found
static bool room_transform(const uint8_t* camObj, const uint8_t* playerObj, int mode, float M[12]) {
    static auto getRoom = (GetRoomFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    static auto findT = (FindTransformFn)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
    if (!getRoom || !findT) return false;
    const void* rc = getRoom(camObj);
    const void* rp = getRoom(playerObj + 0x34);
    if (!rc || !rp) return false;
    if (rc == rp) { memset(M, 0, 48); M[0] = M[4] = M[8] = 1.f; return true; }  // same room: identity
    return (mode == 0 ? findT(rc, rp, M) : findT(rp, rc, M)) != 0;
}
static void apply_m43(const float M[12], const float v[3], float out[3]) {
    for (int k = 0; k < 3; k++) out[k] = v[0] * M[k] + v[1] * M[3 + k] + v[2] * M[6 + k] + M[9 + k];
}


// The room that contains the view point. The renderer starts from the camera object's room, and a view point that has crossed a doorway
// while Max's own room is still the one behind it makes the portals cull everything: black. The eye is at most about half a metre from Max,
// so the question is whether the segment from a point inside Max's room to the eye crosses one of the room's exits (the game's own
// X_LevelRuntimeObjectBase::isLineInExit); if so the eye is in the room that exit leads to. Falls back to the room bounding boxes.
static const void* room_for_point(const void* A, const uint8_t* playerBase, const float from[3], const float p[3], float outP[3], float outM[12]) {
    typedef bool (*InsideFn)(const void*, const float*);
    typedef int (*CountFn)(const void*);
    typedef const void* (*ByIndexFn)(const void*, int);
    typedef const void* (*GetExitFn)(const void*, int);
    typedef int (*ExitCountFn)(const void*);
    typedef const void* (*DestRoomFn)(const void*);
    typedef bool (*LineInExitFn)(const float*, const float*, const void*);   // static member: (from, to, exit)
    static auto inside = (InsideFn)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom19isInsideBoundingBoxERK17M_Vector3TemplateIfE");
    static auto count = (CountFn)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom19getRuntimeRoomCountEv");
    static auto byIndex = (ByIndexFn)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom25getRuntimeRoomByRoomIndexEi");
    static auto findT = (FindTransformFn)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
    static auto exitCount = (ExitCountFn)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom12getExitCountEv");
    static auto getExit = (GetExitFn)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom7getExitEi");
    static auto destRoom = (DestRoomFn)dlsym(g_lib, "_ZNK13X_LevelDBExit18getDestinationRoomEv");
    static auto lineInExit = (LineInExitFn)dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase12isLineInExitERK17M_Vector3TemplateIfES3_PK19X_LevelDBImportExit");
    memcpy(outP, p, 12);
    memset(outM, 0, 48);
    outM[0] = outM[4] = outM[8] = 1.f;
    if (!A || !findT || !byIndex) return A;
    auto move_to = [&](const void* R) -> const void* {
        float M[12];
        if (!R || R == A || !findT(A, R, M)) return nullptr;
        apply_m43(M, p, outP);
        memcpy(outM, M, 48);
        return R;
    };
    if (exitCount && getExit && destRoom && lineInExit && playerBase) {
        int ne = exitCount(A);
        if (ne > 0 && ne < 256) {
            for (int i = 0; i < ne; i++) {
                const void* ex = getExit(A, i);
                if (!ex || !lineInExit(from, p, ex)) continue;
                const void* db = destRoom(ex);
                if (!db) continue;
                const void* R = byIndex(A, *(const int*)((const uint8_t*)db + 0x308));
                if (const void* r = move_to(R)) return r;
            }
        }
    }
    if (!inside || !count) return A;
    if (inside(A, p)) return A;
    int n = count(A);
    if (n <= 1 || n > 4096) return A;
    for (int i = 0; i < n; i++) {
        const void* R = byIndex(A, i);
        if (!R || R == A) continue;
        float M[12], q[3];
        if (!findT(A, R, M)) continue;
        apply_m43(M, p, q);
        if (inside(R, q)) { memcpy(outP, q, 12); memcpy(outM, M, 48); return R; }
    }
    return A;
}

// MPVR_CZ_V18_9_16_SCENE_SPACE_OCCLUSION_20261019
#include "vr_scope.h"
static void painkiller_bottle_draw(const HostStereoEye& eye, float depthA, float depthB);   // MPVR_PAINKILLER_0900 (after painkillers.h)
static void rec_badge_draw(const HostStereoEye& eye);   // DEV308 (after chapvid.h)
void ragna_dancer_draw(const HostStereoEye& eye, float depthA, float depthB);   // DEV310 (gun.cpp, ragna_dancer.h)
void ragna_dancer_frame(const HostStereoFrame& sf, const CamSave& base);
void roscoe_draw(const HostStereoEye& e, float depthA, float depthB);   /* DEV1019 */
#include "vr_hands_scene.h"
static uintptr_t (*orig_gm_render)(void*);

/* MPVR_DOOR_BOTH_1182: see patch_doorboth1182_apply.py */
struct Door1182Go { uint64_t x0, pc; };
static uint8_t* s_door1182;   /* the game library's base */
extern "C" __attribute__((visibility("hidden"), used)) Door1182Go door1182_decide(const uint8_t* cam, int64_t off, const uint8_t* ex, float side) {
    uint8_t* const B = s_door1182;
    const Door1182Go normal = {(uint64_t)(B + 0xe16000), (uint64_t)(B + (side <= 0.f ? 0x824d50 : 0x824434))};
    if (!g_overrideOn) return normal;
    const uint8_t* ent0 = *(uint8_t* const*)(cam + 0x740); const uint8_t* entE = *(uint8_t* const*)(cam + 0x748); const uint8_t* ent = ent0 + off;
    static const void* done[16]; static int nDone;   /* rooms drawn over the whole picture in this view */
    if (off == 0 && entE - ent0 == 0x80) { nDone = 0; done[nDone++] = *(const void* const*)(ent0 + 0x70); }
    const float* M = (const float*)(ent + 0x20);   /* room -> camera */
    const uint8_t* hull = ((const uint8_t* (*)(const void*))(B + 0x9d00ac))(ex);
    const float* hb = *(const float* const*)(hull + 8); const float* he = *(const float* const*)(hull + 16);
    const int n = hb ? (int)((he - hb) / 3) : 0; if (n < 3 || n > 32) return normal;
    float P[32][3], len[3]; for (int k = 0; k < 3; k++) { len[k] = sqrtf(M[k] * M[k] + M[3 + k] * M[3 + k] + M[6 + k] * M[6 + k]); if (!(len[k] > 1e-6f)) return normal; }
    for (int i = 0; i < n; i++) { float q[3]; apply_m43(M, hb + i * 3, q); for (int k = 0; k < 3; k++) P[i][k] = q[k] / len[k]; }
    float N[3] = {0, 0, 0}; for (int i = 0; i < n; i++) { const float *a = P[i], *b = P[(i + 1) % n]; N[0] += (a[1] - b[1]) * (a[2] + b[2]); N[1] += (a[2] - b[2]) * (a[0] + b[0]); N[2] += (a[0] - b[0]) * (a[1] + b[1]); }
    const float nl = sqrtf(N[0] * N[0] + N[1] * N[1] + N[2] * N[2]); if (!(nl > 1e-6f)) return normal; for (float& v : N) v /= nl;
    const float near = 0.35f * g_worldScale, plane = P[0][0] * N[0] + P[0][1] * N[1] + P[0][2] * N[2]; if (fabsf(plane) > near) return normal;
    bool inside = true; float best = 1e30f;   /* the eye is the origin: how far is the opening itself */
    for (int i = 0; i < n; i++) { const float *a = P[i], *b = P[(i + 1) % n]; const float e[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, w[3] = {plane * N[0] - a[0], plane * N[1] - a[1], plane * N[2] - a[2]};
        if ((e[1] * w[2] - e[2] * w[1]) * N[0] + (e[2] * w[0] - e[0] * w[2]) * N[1] + (e[0] * w[1] - e[1] * w[0]) * N[2] < 0.f) inside = false;
        const float ee = e[0] * e[0] + e[1] * e[1] + e[2] * e[2]; float t = ee > 1e-9f ? -(a[0] * e[0] + a[1] * e[1] + a[2] * e[2]) / ee : 0.f; t = fminf(1.f, fmaxf(0.f, t));
        const float c[3] = {a[0] + e[0] * t, a[1] + e[1] * t, a[2] + e[2] * t}; best = fminf(best, sqrtf(c[0] * c[0] + c[1] * c[1] + c[2] * c[2])); }
    const float dist = inside ? fabsf(plane) : best; if (dist > near) return normal;
    const uint8_t* db = ((const uint8_t* (*)(const void*))(B + 0xa13fec))(ex); if (!db) return normal;
    const void* R = ((const void* (*)(const void*, int))(B + 0xa5cb88))(*(const void* const*)(ent + 0x70), *(const int*)(db + 0x308)); if (!R) return normal;
    for (int i = 0; i < nDone; i++) if (done[i] == R) return {normal.x0, (uint64_t)(B + 0x824d48)};
    const int v0 = *(const int*)(ent + 0x50), v1 = *(const int*)(ent + 0x54); const uint8_t* vb = *(uint8_t* const*)(cam + 0x7b0);
    if (nDone >= 16 || v1 - v0 < 3 || !vb || !(B[0xe16e60 + 0x550] & 1)) return normal;   /* the game's own polygon list is not set up yet */
    const void* whole[4] = {nullptr, vb + (int64_t)v0 * 12, vb + (int64_t)v1 * 12, vb + (int64_t)v1 * 12};   /* the picture of the room this exit is in */
    ((void* (*)(void*, const void*))(B + 0x794698))(B + 0xe16e60 + 0x558, whole);
    done[nDone++] = R;
    static double l1182; const double tn = now_s(); if (tn - l1182 > 1.0) { l1182 = tn; LOG("MPVR_DOOR_BOTH_1182: a threshold: the eye is %.0f cm from the exit (%s its plane), both rooms are drawn whole, room %p, depth %d", 100.f * dist / g_worldScale, side > 0.f ? "in front of" : "BEHIND", R, *(const int*)(ent + 0x78)); }
    return {normal.x0, (uint64_t)(B + 0x824e68)};
}
extern "C" __attribute__((visibility("hidden"))) void door1182_stub();
__asm__(".text\n.p2align 2\n.hidden door1182_stub\n.globl door1182_stub\n.type door1182_stub,%function\ndoor1182_stub:\n"
        "fmadd s0, s5, s0, s6\nmov x0, x28\nmov x1, x19\nmov x2, x20\nbl door1182_decide\nbr x1\n.size door1182_stub, .-door1182_stub\n");
static void door1182_install() {
    uint8_t* f = (uint8_t*)dlsym(g_lib, "_ZN20X_LevelRuntimeCamera13exitRecursionEii"); static const uint32_t was[4] = {0x1f0018a0u, 0x1e202018u, 0x5400492du, 0xd0002f80u};
    if (!f || memcmp(f - 0x825ac8 + 0x824424, was, 16)) { LOG("MPVR_DOOR_BOTH_1182: OFF, the game's exit code is not the known one"); return; }
    s_door1182 = f - 0x825ac8; LOG("MPVR_DOOR_BOTH_1182: both rooms on every threshold: %d", (int)hook_inline(s_door1182 + 0x824424, (void*)door1182_stub));
}
// Developer trace (`debug.mpvr.gltrace`): the camera, the player and the camera target for this stereo frame.
static void log_stereo_frame(const uint8_t* lrc, const uint8_t* cam) {
    if (g_traceFrames > 0) {
        LOG("[stereo] GameMode::renderMode x2 (level camera %p, P_Camera %p)", lrc, cam);
        if (void* hp = sym("_Z25Helper_GetPlayerCharacterv")) {
            const uint8_t* pl = (const uint8_t*)((void* (*)())hp)();
            auto f = [&](const uint8_t* b, int off) { float v; memcpy(&v, b + off, 4); return v; };
            LOG("  player %p: pos %.3f %.3f %.3f", pl, f(pl, 0x34 + 0x7c), f(pl, 0x34 + 0x80), f(pl, 0x34 + 0x84));
            for (int r = 0; r < 3; r++) LOG("  player rot row%d %.3f %.3f %.3f", r, f(pl, 0x34 + 0x58 + r * 12), f(pl, 0x34 + 0x5c + r * 12), f(pl, 0x34 + 0x60 + r * 12));
            {
                typedef void* (*GetSkelFn)(const void*);
                typedef void* (*GetNameFn)(const void*);
                typedef void (*BoneFn)(const void*, const char*, float*, bool);
                auto getSkel = (GetSkelFn)dlsym(g_lib, "_ZNK11X_Character19getSharedDBSkeletonEv");
                auto getHead = (GetNameFn)dlsym(g_lib, "_ZNK18X_SharedDBSkeleton25getDeathAngleHeadBoneNameEv");
                auto getBone = (BoneFn)dlsym(g_lib, "_ZNK11X_Character13getBoneOffsetEPKcR19M_Matrix4x3TemplateIfEb");
                if (getSkel && getHead && getBone) {
                    void* skel = getSkel(pl);
                    void* nm = skel ? getHead(skel) : nullptr;
                    const char* bone = nm ? *(const char* const*)((const char*)nm + 8) : nullptr;
                    LOG("  head bone name: '%s'", bone ? bone : "(none)");
                    if (bone) for (int flag = 0; flag < 2; flag++) {
                        float m[12] = {0};
                        getBone(pl, bone, m, flag != 0);
                        LOG("  bone(flag=%d): rot %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f  pos %.3f %.3f %.3f", flag, m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8], m[9], m[10], m[11]);
                    }
                }
            }
            LOG("  camera target %p (player pointer %p, difference %ld)", g_camTarget, pl, (long)((const uint8_t*)g_camTarget - pl));
            if (g_camTarget) {
                typedef const float* (*TgtFn)(void*);
                void** vt = *(void***)g_camTarget;
                for (int slot : {3, 4, 5}) {
                    const float* pv = ((TgtFn)vt[slot])(g_camTarget);
                    if (pv) LOG("    target vtable[%d] -> %.3f %.3f %.3f", slot, pv[0], pv[1], pv[2]);
                }
            }
            LOG("  camera pos %.3f %.3f %.3f", f(lrc, 0x7c), f(lrc, 0x80), f(lrc, 0x84));
            for (int r = 0; r < 3; r++) LOG("  camera rot row%d %.3f %.3f %.3f", r, f(lrc, 0x58 + r * 12), f(lrc, 0x5c + r * 12), f(lrc, 0x60 + r * 12));
        }
    }
}

// ---- cinema mode: scripted cameras (cutscenes, the last-kill camera, death cam) are shown flat on the big virtual screen ----
// The normal player camera sits a few metres behind Max looking at him; anything else is a scripted camera that would
// drag the head-tracked view around, so it is rendered the old way and the user watches it like a movie.
// MPVR_CINEMA_DIAG_DEV21 (.dev package only): every switch into / out of cinema (flat) mode, and about 3 times a second while it lasts, goes to
// <files>/mpvr_cinema_log.txt: why, camera distance / angle to Max, camera path flag, how stale the player camera is. Capped at 600 lines. No behaviour change.
static void cinema_diag(const char* what, const char* why, float dist, float cosang, int camPath, int stale) {
    static int lines;
    static int on = -1;
    if (on < 0) on = strstr(g_root, ".dev") != nullptr;
    if (!on || lines >= 600) return;
    char path[640];
    snprintf(path, sizeof path, "%s/mpvr_cinema_log.txt", g_root);
    if (FILE* f = fopen(path, lines == 0 ? "w" : "a")) {
        fprintf(f, "%.2f %s why=%s dist=%.2f cos=%.2f camPath=%d pcAge=%d inGame=%d\n", now_s(), what, why, (double)dist, (double)cosang, camPath, stale, g_isInGame ? (int)*g_isInGame : -1);
        fclose(f);
        lines++;
    }
}
// MPVR_CAMDIAG_DEV30 (.dev package only): camera mode switches, story-scene camera cuts and kill cam steadiness go to <files>/mpvr_camera_log.txt
// (capped at 1500 lines, a few lines a second at most). The production package writes nothing.
static void cam_diag(const char* fmt, ...) {
    static int lines;
    static int on = -1;
    if (on < 0) on = strstr(g_root, ".dev") != nullptr;
    if (!on || lines >= 1500) return;
    char path[640];
    snprintf(path, sizeof path, "%s/mpvr_camera_log.txt", g_root);
    if (FILE* f = fopen(path, lines == 0 ? "w" : "a")) {
        va_list ap; va_start(ap, fmt);
        fprintf(f, "%.2f ", now_s()); vfprintf(f, fmt, ap); fputc('\n', f);
        va_end(ap); fclose(f); lines++;
    }
}
static bool g_killCamVR;   // MPVR_KILLCAM_STEADY_DEV28: this frame is a short camera path (the last-kill camera) kept in VR
static bool in_cinema_mode(void* gm, uint8_t* lrc, const uint8_t* player, const float* camR2) {
    g_killCamVR = false;
    static bool* camPathRunning = (bool*)dlsym(g_lib, "_ZN11X_Crosshair21sm_bCameraPathRunningE");
    {
        bool scripted = false;
        const char* why = "";
        // MPVR_KILLCAM_VR_DEV22: the last-kill camera is a short camera path (3 - 10.5 s in the DEV 0.21 logs). A camera path younger than kKillCamMaxS stays in
        // stereo VR; one that runs longer (a scripted scene) goes flat as before. Nothing else about the path (events, scripts, slow motion) is touched.
        static double pathT0;
        static int pathKind;   // MPVR_CINE_VR_DEV30: 0 = not decided yet, 1 = the last-kill camera (slow motion), 2 = a story scene at normal speed
        const bool pathOn = camPathRunning && *camPathRunning;
        static auto timeMul = (float (*)(void*))dlsym(g_lib, "_ZNK17MaxPayne_GameMode17getTimeMultiplierEv");
        static auto isBT = (bool (*)())dlsym(g_lib, "_Z12IsBulletTimev");
        const float tmul = timeMul && gm ? timeMul(gm) : 1.f;
        { extern float g_vrTimeMul; g_vrTimeMul = isfinite(tmul) && tmul >= 0.f && tmul <= 4.f ? tmul : 1.f; }   // MPVR_THROW_WORLD_0910: thrown weapons follow the game's time (bullet time)
        const bool slowMo = (isfinite(tmul) && tmul < 0.95f) || (isBT && isBT());
        if (g_infBT > 0.5f) { static float* bonus = (float*)dlsym(g_lib, "_ZN11X_Character28sm_fCollectedBulletTimeBonusE"); static bool told; if (bonus) *bonus = 1.f; if (!told) { told = true; LOG("MPVR_INF_BT_DEV493: infinite bullet time %s", bonus ? "on (the hourglass kept full)" : "UNAVAILABLE (symbol missing)"); } }   // DEV493
        if (pathOn) {
            if (pathT0 == 0.0) { pathT0 = now_s(); pathKind = 0; }
            if (pathKind == 0) {   // the kill cam runs in slow motion from its start; a story scene at the game's normal speed
                // MPVR_CAR_SCENE_0900: a slowed path under a script's letterbox (widescreen target +0x19a8 < 1) is a story scene, not the kill cam
                const bool letterbox = gm && *(const float*)((const uint8_t*)gm + 0x19a8) < 0.99f;
                if (slowMo && !letterbox) pathKind = 1; else if (now_s() - pathT0 > 0.25) pathKind = 2;
                if (pathKind) { LOG("camera path: %s (time x%.2f)", pathKind == 1 ? "kill cam, VR from Max's eyes" : "story scene, VR from the film camera", tmul); cam_diag("PATH %s tmul=%.2f", pathKind == 1 ? "killcam" : "story", tmul); }
            }
        } else { pathT0 = 0.0; pathKind = 0; }
        const bool pathLong = pathOn && (pathKind == 2 || now_s() - pathT0 > 14.0);
        float dbgDist = -1.f, dbgCos = 0.f;   // MPVR_CINEMA_DIAG_DEV21
        char forced[PROP_VALUE_MAX] = {0};
        if (g_dev) __system_property_get(WARVR_PROP("cinema"), forced);  // test hook: `setprop debug.mpvr.cinema 1`
        if (forced[0] == '1') { scripted = true; why = "forced"; }
        else if (forced[0] == '0') { scripted = false; }  // test hook: never use cinema mode
        else if (pathLong) { scripted = true; why = "camera path"; }
        else if (!player) { scripted = true; why = "no player"; }
        else if (!g_roomOk) { scripted = true; why = "player in an unconnected room"; }
        else if (pathOn) { scripted = false; why = "short camera path (kill cam): stays VR"; g_killCamVR = true; }   // MPVR_KILLCAM_VR_DEV22: its distance / angle test is skipped too
        else {
            const float* cp = (const float*)(lrc + 0x7c);
            float pp[3];
            apply_m43(g_toCam, (const float*)(player + 0x34 + 0x7c), pp);
            float d[3] = {pp[0] - cp[0], pp[1] - cp[1], pp[2] - cp[2]};
            float dist = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            float cosang = dist > 0.01f ? (d[0] * camR2[0] + d[1] * camR2[1] + d[2] * camR2[2]) / dist : 1.f;
            // The third-person camera sits about a metre from Max, at an angle, in stairwells and doorways, so distance and angle alone
            // are not enough; a scripted camera is one the player camera is no longer driving, or one that looks away from him.
            bool pcStale = g_gmFrame - g_pcFrame > 4;
            dbgDist = dist; dbgCos = cosang;
            if (!dodge_recent() && (dist > 7.f || (cosang < -0.3f && (pcStale || dist > 1.5f)) || (cosang < 0.6f && pcStale))) {   /* MPVR_WALLCAM_DEV99: a close camera pushed by a wall is not a scene */   // MPVR_DODGE_09539: a dodge's camera is never a scripted one
                scripted = true; why = "camera is not following the player"; }
        }
        {   // diagnostics for tuning the detection: where the game camera is relative to Max, about twice a second
            static int tick;
            if (player && g_roomOk && tick++ % 288 == 0) {
                const float* cp = (const float*)(lrc + 0x7c);
                float pp[3];
                apply_m43(g_toCam, (const float*)(player + 0x34 + 0x7c), pp);
                float dd[3] = {pp[0] - cp[0], pp[1] - cp[1], pp[2] - cp[2]};
                float dist = sqrtf(dd[0] * dd[0] + dd[1] * dd[1] + dd[2] * dd[2]);
                LOG("camera diag: dist %.2f cos %.2f camPath %d (room offset %.1f %.1f %.1f) pcAge %u", dist, dist > 0.01f ? (dd[0] * camR2[0] + dd[1] * camR2[1] + dd[2] * camR2[2]) / dist : 1.f,
                    camPathRunning ? (int)*camPathRunning : -1, g_toCam[9], g_toCam[10], g_toCam[11], g_gmFrame - g_pcFrame);
            }
        }
        g_cutWhy = scripted ? why : "-"; g_cutPathOn = pathOn; g_cutPathKind = pathKind; g_cutDist = dbgDist; g_cutCos = dbgCos;   // MPVR_CUTSCENE_DIAG_09557
        static int bad, good;
        static bool cinema;
        if (scripted) { bad++; good = 0; } else { good++; bad = 0; }
        static int cinemaFrames;
        static bool cineByPath;
        if (!cinema && (bad >= 6 || (scripted && pathKind == 2))) { cinema = true; cinemaFrames = 0; cineByPath = pathKind == 2; LOG("cinema mode on (%s)", why); cinema_diag("ON ", why, dbgDist, dbgCos, camPathRunning ? (int)*camPathRunning : -1, (int)(g_gmFrame - g_pcFrame)); }
        if (cinema && (good >= 10 || (cineByPath && !pathOn && good >= 3))) { cinema = false; LOG("cinema mode off"); cinema_diag("OFF", "-", dbgDist, dbgCos, camPathRunning ? (int)*camPathRunning : -1, (int)(g_gmFrame - g_pcFrame)); }
        if (cinema && cinemaFrames > 0 && cinemaFrames % 100 == 0) cinema_diag("...", why, dbgDist, dbgCos, camPathRunning ? (int)*camPathRunning : -1, (int)(g_gmFrame - g_pcFrame));
        if (cinema && ++cinemaFrames == 40) host_recenter_screen();  // bring the screen in front of you once it is clearly a longer scene
        g_storyCine = cinema; if (cinema) g_storyCineT = now_s();
        { extern void gun_ce_story(bool); gun_ce_story(pathOn && pathKind == 2); /* the actual engine story path */ }   // DEV565
        if (cinema) {
            g_aimActive = false;
            g_aimOverride = false;
            g_bodyInit = false;  // the body heading is re-read from the game camera when normal play resumes
            return true;
        }
        return false;
    }
}

// Body heading, controller aim and head-relative walking for this frame. Fills bodyRows (right, up, forward in the game world) and the aim state
// (g_aimActive, g_aimEngaged, g_aimOutX/Y, g_headYawWorld, g_cmdAim*).
static HostHand spin_aim(const HostHand& h, int ah) {   // DEV483: while the gun spins round the finger the aim keeps the hand's turn from before
    static float fq[2][4]; static bool fz[2]; HostHand o = h; if (ah < 0 || ah > 1) return o;
    if (armory_spin(ah) != 0.f) { if (!fz[ah]) { memcpy(fq[ah], h.quat, 16); fz[ah] = true; } memcpy(o.quat, fq[ah], 16); } else fz[ah] = false; return o;
}
static void steer_aim(HostStereoFrame& sf, const float* camR2, float* bodyRows) {
    struct QR { HostHand& h; float q[4]; ~QR() { memcpy(h.quat, q, 16); } };   // DEV483: the spin-held turn for the aim only (put back after)
    const int ahs = aim_hand(); QR qr{sf.hand[ahs], {sf.hand[ahs].quat[0], sf.hand[ahs].quat[1], sf.hand[ahs].quat[2], sf.hand[ahs].quat[3]}}; { const HostHand t = spin_aim(sf.hand[ahs], ahs); memcpy(sf.hand[ahs].quat, t.quat, 16); }
    float camYaw = atan2f(-camR2[0], -camR2[2]), camPitch = asinf(fmaxf(-1.f, fminf(1.f, camR2[1])));
    g_camYawNow = camYaw;
    // A right controller that drops out of tracking (asleep, out of view, put down) must not throw the view to wherever it last pointed: the last pose is
    // used for half a second, after that the aim disengages (the camera goes back to the body heading, level) but controller mode stays on.
    const int ah = aim_hand();   // the controller that holds the gun (WEAPON HAND)
    static bool handEver[2];
    static double handValidT[2];
    static HostHand handLast[2];
    {
        double tn = now_s();
        if (sf.hand[ah].valid) { handEver[ah] = true; handValidT[ah] = tn; handLast[ah] = sf.hand[ah]; }
        else if (handEver[ah] && tn - handValidT[ah] < 0.5) sf.hand[ah] = handLast[ah];
    }
    bool ctrlAim = g_firstPerson > 0.5f && g_aimMode > 0.5f && (sf.hand[ah].valid || handEver[ah]);
    {
        auto wrap = [](float a) { while (a > 3.14159f) a -= 6.28318f; while (a < -3.14159f) a += 6.28318f; return a; };
        static float lastCamYaw, lastInject;
        static bool haveLast;
        if (!ctrlAim || !g_bodyInit) {   // not steering: the body follows the game camera
            if (g_objLog && fabsf(wrap(camYaw - g_bodyYaw)) > 0.05f) LOG("body heading re-read from the game camera: %.1f -> %.1f (ctrlAim %d init %d)", g_bodyYaw * 57.2958f, camYaw * 57.2958f, (int)ctrlAim, (int)g_bodyInit);
            g_bodyYaw = camYaw; g_bodyInit = true;
        }
        else if (haveLast) {  // a turn the game made on its own (checkpoint load, end of a cutscene) carries the body along
            // The camera follows what was injected over the last few frames and the game can run several ticks in one frame, so a turn
            // while the aim has been steering recently says nothing about the game turning Max by itself. Only a jump while no steering
            // was going on (a checkpoint load, the end of a cutscene) carries the body.
            static float injHist[8];
            float recent = fabsf(lastInject);
            for (int i = 0; i < 8; i++) recent += fabsf(injHist[i]);
            float d = wrap(camYaw - lastCamYaw - lastInject * 0.09f);
            // (Starting or stopping the aim also turns the game's camera at once, because the camera follows the character's aim.)
            static bool lastEng;
            static unsigned engChangeFrame;
            if (lastEng != g_aimEngaged) { lastEng = g_aimEngaged; engChangeFrame = g_gmFrame; }
            if (recent < 0.05f && g_gmFrame - engChangeFrame > 40 && fabsf(d) > 0.35f && !dodge_recent()) {   // MPVR_DODGE_09539: not a dodge's camera swing
                LOG("body heading carried along a turn of %.1f degrees the game made on its own", d * 57.2958f); g_bodyYaw += d; }
            for (int i = 7; i > 0; i--) injHist[i] = injHist[i - 1];
            injHist[0] = g_aimActive ? g_aimOutX : 0.f;
        }
        haveLast = true;
        lastCamYaw = camYaw;
        lastInject = g_aimActive ? g_aimOutX : 0.f;
        float yb = g_bodyYaw;
        bodyRows[0] = -cosf(yb); bodyRows[1] = 0; bodyRows[2] = sinf(yb);     // right
        bodyRows[3] = 0; bodyRows[4] = 1; bodyRows[5] = 0;                    // up
        bodyRows[6] = -sinf(yb); bodyRows[7] = 0; bodyRows[8] = -cosf(yb);    // forward

        g_aimActive = ctrlAim;
        if (ctrlAim) {
            auto to_world = [&](const float v_xr[3], float out[3]) {  // OpenXR vector in the recentered frame -> game world
                float x = v_xr[0], y = v_xr[1], z = -v_xr[2];
                for (int k = 0; k < 3; k++) out[k] = x * bodyRows[k] + y * bodyRows[3 + k] + z * bodyRows[6 + k];
            };
            Quat qyaw = {0, sinf(-g_refYaw * 0.5f), 0, cosf(-g_refYaw * 0.5f)};
            // where the head faces (walking direction)
            Quat qh = qmul(qyaw, Quat{sf.eye[0].quat[0], sf.eye[0].quat[1], sf.eye[0].quat[2], sf.eye[0].quat[3]});
            const float fwdv[3] = {0, 0, -1};
            float hv[3], hw[3];
            qrot(qh, fwdv, hv);
            to_world(hv, hw);
            g_headYawWorld = atan2f(-hw[0], -hw[2]);
            // where the aiming hand points
            HostInput in;
            host_get_input(&in);
            const uint32_t gripBit = ah ? 0x80u : 0x40u;
            bool grip = (in.buttons & gripBit) || (g_inject.active && (g_inject.buttons & gripBit));
            bool engaged = (g_aimMode < 1.5f || (grip && !holster_hand_free(ah))) && sf.hand[ah].valid;   // MPVR_GRIP_AIM_EMPTY_DEV378: an empty hand's grip does not aim
            g_aimEngaged = engaged;
            float aimYaw = g_bodyYaw, aimPitch = 0.f;
            if (engaged) {
                Quat qa = qmul(qyaw, Quat{sf.hand[ah].quat[0], sf.hand[ah].quat[1], sf.hand[ah].quat[2], sf.hand[ah].quat[3]});
                float av[3], aw[3];
                qrot(qa, fwdv, av);
                to_world(av, aw);
                aimYaw = atan2f(-aw[0], -aw[2]);
                aimPitch = asinf(fmaxf(-1.f, fminf(1.f, aw[1])));
            }
            // steer the game camera onto that aim: it turns 0.09 rad per game tick at full right stick
            // A command computed now reaches the camera `delay` frames later; subtract what is still on its way so it does not overshoot.
            static float histX[4], histY[4];
            float pendX = 0.f, pendY = 0.f;
            for (int i = 0; i < g_aimDelay - 1 && i < 4; i++) { pendX += histX[i]; pendY += histY[i]; }
            g_cmdAimYaw = aimYaw; g_cmdAimPitch = aimPitch;
            float ey = wrap(aimYaw - camYaw) - pendX * 0.09f, ep = aimPitch - camPitch - pendY * 0.09f * g_pitchStickSign;
            float ox = fabsf(ey) < 0.002f ? 0.f : fmaxf(-1.f, fminf(1.f, ey / 0.09f));
            float oy = fabsf(ep) < 0.002f ? 0.f : fmaxf(-1.f, fminf(1.f, ep / 0.09f * g_pitchStickSign));
            for (int i = 3; i > 0; i--) { histX[i] = histX[i - 1]; histY[i] = histY[i - 1]; }
            histX[0] = ox; histY[0] = oy;
            g_aimOutX = ox;
            g_aimOutY = oy;
        } else {
            g_aimOutX = g_aimOutY = 0.f;
        }
    }

}

// Snap turn progress: stop injecting once the camera has turned far enough.
static void snap_progress(const uint8_t* lrc) {
    {
        const float* r2 = (const float*)(lrc + 0x70);
        float yaw = atan2f(-r2[0], -r2[2]);
        g_snapLastYaw = yaw;
        if (g_snapActive) {
            float d = yaw - g_snapStartYaw;
            while (d > 3.14159f) d -= 6.28318f;
            while (d < -3.14159f) d += 6.28318f;
            if (fabsf(d) >= g_snapDeg * 0.0174533f - 0.09f || ++g_snapTicks > 40) {  // 0.09 rad = the game's turn per tick; stopping is noticed a frame late
                g_snapActive = false;
                g_blinkFrames = 2;
                if (g_traceFrames > 0 || g_snapTicks > 40) LOG("snap turn done: %.1f degrees in %d ticks", d * 57.2958f, g_snapTicks);
            }
        }
    }
}

bool armory_aim_ray1335(int hand, float lp[3], float ld[3]);   /* MPVR_AIM_BARREL_1335 */
static bool s_ray1335; static float s_rayO1335[3], s_rayD1335[3];
static HostHand barrel1335(const HostHand& h, int hand) {   /* the "hand" the line and the dot are drawn from: at the muzzle, looking along the barrel */
    float p[3], d[3]; HostHand o = h; if (!h.valid || !armory_aim_ray1335(hand, p, d)) return o; const Quat q{h.quat[0], h.quat[1], h.quat[2], h.quat[3]}; const float lp[3] = {p[0], p[1], -p[2]}, ld[3] = {d[0], d[1], -d[2]}; float wp[3]; qrot(q, lp, wp); for (int k = 0; k < 3; k++) o.pos[k] = h.pos[k] + wp[k];
    Quat t{ld[1] * 1.f, -ld[0] * 1.f, 0.f, 1.f + ld[2]}; const float l = sqrtf(t.x * t.x + t.y * t.y + t.w * t.w); if (l < 1e-4f) return h; t.x /= l; t.y /= l; t.w /= l; const Quat f = qmul(q, t); o.quat[0] = f.x; o.quat[1] = f.y; o.quat[2] = f.z; o.quat[3] = f.w; return o; }
static float g_aimHitM1208 = -1.f; static unsigned g_aimHitF1208;   /* MPVR_AIM_DOT_1208: metres from the aiming controller to what the aim ray hits (-1 none) */
static int g_aimHitWhat1208;   /* 1 the level, 2 a character */
float gun_enc_ray1208(const void* room, const float o[3], const float d[3], float maxT, float sc);
const void* vr_max_room(); bool vr_level_blocked(const void* room, const float from[3], const float to[3]);
static void aim_hit1208() {
    g_aimHitM1208 = -1.f; extern float g_laser; if (g_laser < 0.5f || !g_aimOverride) return;
    const void* room = vr_max_room(); if (!room) return;
    const float sc = g_worldScale > 1e-6f ? g_worldScale : 1.f, maxT = 40.f * sc; const float* o = s_ray1335 ? s_rayO1335 : g_aimOriginW; const float* d = s_ray1335 ? s_rayD1335 : g_aimDirP;   /* MPVR_AIM_BARREL_1335 */
    float hit = maxT; int what = 0;
    const float end[3] = {o[0] + d[0] * maxT, o[1] + d[1] * maxT, o[2] + d[2] * maxT};
    if (vr_level_blocked(room, o, end)) { float lo = 0.f, hi = maxT; for (int i = 0; i < 11; i++) { const float m = 0.5f * (lo + hi), p[3] = {o[0] + d[0] * m, o[1] + d[1] * m, o[2] + d[2] * m}; if (vr_level_blocked(room, o, p)) hi = m; else lo = m; } hit = hi; what = 1; }
    const float ch = gun_enc_ray1208(room, o, d, hit, sc); if (ch < hit) { hit = ch; what = 2; }
    static int lw = -1; static unsigned n; if (what != lw || n++ % 600 == 0) { lw = what; LOG("MPVR_AIM_DOT_1208: the aim ray hits %s at %.2f m", what == 1 ? "a wall / the level" : what == 2 ? "a character" : "nothing within 40 m", hit / sc); }
    if (what) { g_aimHitM1208 = (s_ray1335 ? 0.f : 0.10f) + hit / sc; g_aimHitWhat1208 = what; g_aimHitF1208 = g_gmFrame; } }
static void update_aim_override(const HostStereoFrame& sf, const CamSave& base) {
    g_aimOverride = false;
    if (g_aimActive && g_aimEngaged && g_firstPerson > 0.5f && g_roomOk) {
        float eyeP[3];
        if (player_eye_position(eyeP)) {
            memcpy(g_aimOriginW, eyeP, 12); s_ray1335 = false;
            if (g_aimFromHand > 0.5f && sf.hand[aim_hand()].valid) {   // the shot starts at the controller, so what you see along the barrel is what it hits
                CamSave tb = base;
                memcpy(tb.pos, eyeP, 12);
                float cax[3][3], Pc[3];
                hand_world(spin_aim(sf.hand[aim_hand()], aim_hand()), tb, cax, Pc);   /* DEV483 */
                for (int k = 0; k < 3; k++) g_aimOriginW[k] = Pc[k] + cax[2][k] * 0.10f;
                { float p[3], d[3]; s_ray1335 = armory_aim_ray1335(aim_hand(), p, d); if (s_ray1335) for (int k = 0; k < 3; k++) { s_rayO1335[k] = Pc[k] + g_worldScale * (p[0] * cax[0][k] + p[1] * cax[1][k] + p[2] * cax[2][k]); s_rayD1335[k] = d[0] * cax[0][k] + d[1] * cax[1][k] + d[2] * cax[2][k]; } }
            }
            float cp = cosf(g_cmdAimPitch);
            const float dc[3] = {-sinf(g_cmdAimYaw) * cp, sinf(g_cmdAimPitch), -cosf(g_cmdAimYaw) * cp};  // engine forward for (yaw, pitch)
            for (int k = 0; k < 3; k++) g_aimDirP[k] = dc[0] * g_toPlayer[k] + dc[1] * g_toPlayer[3 + k] + dc[2] * g_toPlayer[6 + k];
            g_aimOverride = true;
            aim_hit1208();   /* MPVR_AIM_DOT_1208 */
        }
    }
}

// ---- MPVR_6DOF_09539: full head tracking, walls --------------------------------------------------------------------------------------------
// The headset's offset from where it was recentered moves the view 1:1 from Max's eye in all three axes (rotation as always), with NO range limit
// (0.9.5.38 clamped it to 0.25 m sideways, 0.15 m down, 0.06 m up, 0.10 m back, 0.45 m forward and pulled the view back beyond that). Only a wall stops it.
// Walls: the offset is tested against the level's own collision geometry with the engine's level collision test (X_LevelRuntimeObjectBase::collideLevel
// on a point object, the way the game's explosions test their line of sight; static geometry, through doorways into the next rooms), as two legs from
// Max's eye: first the vertical part (ducking, standing up), then the horizontal part (leaning, peeking round a corner). A leg that hits is shortened to its
// free part (bisection) keeping 10 cm from the surface; shortening is immediate, lengthening follows within about 0.1 s. A small range round Max's eye,
// inside his own collision capsule, is always allowed. Without a wall test (symbols missing, `debug.mpvr.eyewall 0`) nothing limits the head.
namespace eyewall {
alignas(16) static uint8_t s_obj[0x800];   // an X_LevelRuntimePointObjectBase (well under 0x200 bytes) built in place for the frame's tests
alignas(16) static uint8_t s_lc[0x400];    // an X_LevelRuntimeObjectBase::LevelCollision (under 0xc0 bytes)
alignas(16) static uint8_t s_mask[16];     // an X_CollisionMask (4 bytes)
typedef void (*CtorFn)(void*, unsigned);
typedef void (*ObjFn)(void*);
typedef void (*SetBoolFn)(void*, bool);
typedef void (*SetRoomFn)(void*, const void*, const float*, const float*);
typedef void (*MaskCtorFn)(void*, int);
typedef void (*SetMaskFn)(void*, const void*);
typedef void (*DefaultFn)(void*, void*);
typedef bool (*CollideFn)(void*, const float*, void*);
static CtorFn ctor;
static ObjFn dtor, lcCtor, removeFromRoom;
static SetBoolFn thisAgainstOthers, othersAgainstThis;
static SetRoomFn setRoom;
static MaskCtorFn maskCtor;
static SetMaskFn setMask;
static DefaultFn setDefault;
static CollideFn collide;
static const float* noCollision;
static int state;   // 0 not looked up yet, 1 ready, -1 a symbol is missing (no wall test)
static unsigned tests, hits;
static const float kIdentity[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
static bool ready() {
    if (state == 0) {
        ctor = (CtorFn)dlsym(g_lib, "_ZN29X_LevelRuntimePointObjectBaseC1Ej");
        dtor = (ObjFn)dlsym(g_lib, "_ZN29X_LevelRuntimePointObjectBaseD1Ev");
        lcCtor = (ObjFn)dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase14LevelCollisionC1Ev");
        removeFromRoom = (ObjFn)dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase21removeFromCurrentRoomEv");
        thisAgainstOthers = (SetBoolFn)dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase30setCollisionsThisAgainstOthersEb");
        othersAgainstThis = (SetBoolFn)dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase30setCollisionsOthersAgainstThisEb");
        setRoom = (SetRoomFn)dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase43setCurrentRoomWithoutUpdatingSecondaryRoomsEP18X_LevelRuntimeRoomRK17M_Vector3TemplateIfERK17M_Matrix3TemplateIfE");
        maskCtor = (MaskCtorFn)dlsym(g_lib, "_ZN15X_CollisionMaskC1ENS_9StateTypeE");
        setMask = (SetMaskFn)dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase16setCollisionMaskERK15X_CollisionMask");
        setDefault = (DefaultFn)dlsym(g_lib, "_Z25setDefaultCollisionResultP24X_LevelRuntimeObjectBasePNS_14LevelCollisionE");
        collide = (CollideFn)dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase12collideLevelERK17M_Vector3TemplateIfEPNS_14LevelCollisionE");
        noCollision = (const float*)dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase14LevelCollision21NO_COLLISION_DISTANCEE");
        const bool all = ctor && dtor && lcCtor && removeFromRoom && thisAgainstOthers && othersAgainstThis && setRoom && maskCtor && setMask && setDefault && collide && noCollision;
        state = all ? 1 : -1;
        LOG("MPVR_6DOF_09540: unlimited head range, wall test %s", all ? "ready (engine level collision)" : "UNAVAILABLE: a symbol is missing, the small range only");
    }
    return state > 0;
}
static void begin(const void* room, const float* p) {
    memset(s_obj, 0, sizeof s_obj);
    ctor(s_obj, 0);
    thisAgainstOthers(s_obj, true);
    othersAgainstThis(s_obj, false);
    setRoom(s_obj, room, p, kIdentity);
    memset(s_mask, 0, sizeof s_mask);
    maskCtor(s_mask, 2);
    setMask(s_obj, s_mask);
}
// Does the straight path from `from` to `to` (coordinates of `room`) hit the level?
static bool blocked(const void* room, const float* from, const float* to) {
    setRoom(s_obj, room, from, kIdentity);
    memset(s_lc, 0, sizeof s_lc);
    lcCtor(s_lc);
    setDefault(s_obj, s_lc);
    const bool hit = collide(s_obj, to, s_lc);
    float dist;
    memcpy(&dist, s_lc + 0xa0, 4);
    tests++;
    const bool b = hit || dist != *noCollision;
    if (b) hits++;
    return b;
}
static void end() {
    removeFromRoom(s_obj);
    dtor(s_obj);
}
}  // namespace eyewall
// MPVR_VR_COVER_0900: is the player's real body behind the level as seen from `from` (where an enemy bullet was fired)? Head and 0.3 / 0.6 m below it.
bool vr_body_covered(const float from[3]) {
    static auto getRoom = (GetRoomFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    const uint8_t* player = player_now();
    if (!player || !getRoom || g_eyeWall < 0.5f || !g_roomOk || now_s() - g_vrHeadT > 0.25 || !eyewall::ready()) return false;
    const void* room = getRoom(player + 0x34);
    if (!room) return false;
    bool all = true;
    eyewall::begin(room, g_vrHeadWorld);
    for (int k = 0; k < 3 && all; k++) {
        const float p[3] = {g_vrHeadWorld[0], g_vrHeadWorld[1] - 0.3f * k * g_worldScale, g_vrHeadWorld[2]};
        if (!eyewall::blocked(room, p, from)) all = false;
    }
    eyewall::end();
    return all;
}

// MPVR_THROW_WORLD_0910: Max's room and the engine's level test of a straight path in it (for thrown weapons, gun.cpp).
const void* vr_room_of(const void* ch) {   // MPVR_ENEMY_DROP_0910: a character's room
    static auto getRoom = (GetRoomFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    return ch && getRoom && g_roomOk ? getRoom((const uint8_t*)ch + 0x34) : nullptr;
}
const void* vr_max_room() {
    static auto getRoom = (GetRoomFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    const uint8_t* player = player_now();
    return player && getRoom && g_roomOk ? getRoom(player + 0x34) : nullptr;
}
bool vr_level_hit_dump(const void* room, const float from[3], const float to[3], uint8_t out[0xc0]) {   // DEV214: the engine's LevelCollision after a ray test (to find the hit model)
    if (!room || !eyewall::ready()) return false;
    eyewall::begin(room, from);
    const bool b = eyewall::blocked(room, from, to);
    memcpy(out, eyewall::s_lc, 0xc0);
    eyewall::end();
    return b;
}
bool vr_level_blocked(const void* room, const float from[3], const float to[3]);
bool vr_level_blocked_rooms(const void* room, const float a[3], const float b[3]) {   // DEV298: Max's room and the rooms the two points lie in
    if (vr_level_blocked(room, a, b)) return true;
    const uint8_t* player = player_now(); if (!room || !player) return false;
    const uint8_t* pb = player + 0x34; const float* pp = (const float*)(pb + 0x7c);
    const float from[3] = {pp[0], pp[1] + 0.3f * g_worldScale, pp[2]};
    const void* seen = room;
    for (const float* P : {a, b}) {
        float q[3], M[12];
        const void* R = room_for_point(room, pb, from, P, q, M);
        if (!R || R == room || R == seen) continue;
        seen = R;
        float a2[3], b2[3]; apply_m43(M, a, a2); apply_m43(M, b, b2);
        if (vr_level_blocked(R, a2, b2)) return true;
    }
    return false;
}
const void* vr_room_of_point1358(const void* room, const float p[3]) {   /* MPVR_MOL_ROOM_1358: the room a point (in Max's room's coordinates) lies in, seen from Max */
    const uint8_t* player = player_now(); if (!room || !player) return room; const uint8_t* pb = player + 0x34; const float* pp = (const float*)(pb + 0x7c);
    const float from[3] = {pp[0], p[1], pp[2]}; float q[3], M[12]; const void* R = room_for_point(room, pb, from, p, q, M); return R ? R : room;
}
bool vr_room_map1358(const void* a, const void* b, float M[12]) {   /* room a's coordinates -> room b's */
    static auto findT = (FindTransformFn)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
    if (a == b) { memset(M, 0, 48); M[0] = M[4] = M[8] = 1.f; return a != nullptr; } return a && b && findT && findT(a, b, M);
}
const void* vr_room_step1358(const void* R, const float a[3], const float b[3]) {   /* from a to b (in room R's coordinates): the room it is in then */
    static auto exitCount = (int (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom12getExitCountEv");
    static auto getExit = (const void* (*)(const void*, int))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom7getExitEi");
    static auto destRoom = (const void* (*)(const void*))dlsym(g_lib, "_ZNK13X_LevelDBExit18getDestinationRoomEv");
    static auto lineInExit = (bool (*)(const float*, const float*, const void*))dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase12isLineInExitERK17M_Vector3TemplateIfES3_PK19X_LevelDBImportExit");
    static auto byIndex = (const void* (*)(const void*, int))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom25getRuntimeRoomByRoomIndexEi");
    if (!R || !exitCount || !getExit || !destRoom || !lineInExit || !byIndex) return R; const int ne = exitCount(R); if (ne <= 0 || ne >= 256) return R;
    for (int i = 0; i < ne; i++) { const void* ex = getExit(R, i); if (!ex || !lineInExit(a, b, ex)) continue; const void* db = destRoom(ex); if (!db) continue; const void* N = byIndex(R, *(const int*)((const uint8_t*)db + 0x308)); if (N && N != R) return N; }
    return R;
}
bool vr_level_blocked(const void* room, const float from[3], const float to[3]) {
    if (!room || !eyewall::ready()) return false;
    eyewall::begin(room, from);
    const bool b = eyewall::blocked(room, from, to);
    eyewall::end();
    return b;
}
// MPVR_HAND_WALL_0910: the hands stop at walls (an offset per hand in tracking space, added where the frame reads the controllers).
float g_handOff[2][3];
static double g_handContactT[2];   // MPVR_WALL_MOVE_0910: when each hand last touched a wall
bool vr_hand_at_wall(int h) { return h >= 0 && h < 2 && now_s() - g_handContactT[h] < 0.3; }
float g_modWallPush = 1.f;   // MODS > REALISTIC > HANDS STOP AT WALLS
int holster_wall_grab();   // MPVR_WALL_LEAN_0910 (holsters.cpp): the hand holding on to a wall is not stopped as well (it is held where it holds)
float g_handWallGap = 4.f;   // DEV522: cm the hand keeps off walls / sides (0: none)
float g_handFloorGap = 1.f;   // DEV332: cm the hand keeps off the floor
static void hand_wall_update(const HostStereoFrame& sf) {
    extern float g_groundMm; const void* room0 = vr_max_room(); const float gl = fmaxf(0.f, -g_groundMm) * 0.001f * g_worldScale;   // DEV523: the hands reach the seen floor
    auto blk = [&](const float* p, const float* q) { const float A[3] = {p[0], p[1] + gl, p[2]}, B[3] = {q[0], q[1] + gl, q[2]}; return vr_level_blocked(room0, A, B); };   // after g_handWorld (from the moved hands): the offsets for the next frame
    // The drawn hand follows the real one from where it was last frame, but only as far as it can go: at a wall (the hand, or the reach in
    // front of it: fingers / the barrel) it stops where it touched and slides on along the wall (the part of the motion into the wall is
    // taken out, the rest goes through); it keeps 5 mm off the wall so that the next frame slides freely; it is never pushed back.
    static float last[2][3]; static bool have[2]; static const void* lastRoom;
    const void* room = vr_max_room();
    const float s = g_worldScale;
    if (room != lastRoom) { have[0] = have[1] = false; lastRoom = room; }
    for (int h = 0; h < 2; h++) {
        float want[3] = {0.f, 0.f, 0.f};
        if (g_modWallPush > 0.5f && room && sf.hand[h].valid && s > 1e-6f && h != holster_wall_grab()) {
            const float* C = g_handWorldRot[h];   // the controller in the world: rows right, up, forward
            const Quat q = {sf.hand[h].quat[0], sf.hand[h].quat[1], sf.hand[h].quat[2], sf.hand[h].quat[3]};
            const float ax[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, -1}};
            float A[3][3]; for (int i = 0; i < 3; i++) qrot(q, ax[i], A[i]);   // the same axes in tracking space
            float raw[3];   // the real hand: the drawn one without the offset in use
            for (int k = 0; k < 3; k++) raw[k] = g_handWorld[h][k];
            for (int i = 0; i < 3; i++) { const float c = (g_handOff[h][0] * A[i][0] + g_handOff[h][1] * A[i][1] + g_handOff[h][2] * A[i][2]) * s; for (int k = 0; k < 3; k++) raw[k] -= c * C[i * 3 + k]; }
            const float L = holster_hand_reach(h) * s; const float* F = C + 6;   // its reach forward: fingers or the barrel
            const float jump = sqrtf((raw[0] - last[h][0]) * (raw[0] - last[h][0]) + (raw[1] - last[h][1]) * (raw[1] - last[h][1]) + (raw[2] - last[h][2]) * (raw[2] - last[h][2]));
            if (!have[h] || jump > 1.0f * s || blk(g_vrHeadWorld, last[h])) { memcpy(last[h], raw, 12); have[h] = true; }   // start, a jump, or lost
            float P[3] = {last[h][0], last[h][1], last[h][2]};
            auto free_move = [&](const float from[3], const float to[3]) {   // the hand from -> to crosses nothing and its reach at `to` is clear
                const float tip[3] = {to[0] + F[0] * L, to[1] + F[1] * L, to[2] + F[2] * L};
                return !blk(from, to) && !blk(to, tip);
            };
            auto go = [&](const float r[3]) {   // P moves by r as far as it can
                const float Q1[3] = {P[0] + r[0], P[1] + r[1], P[2] + r[2]};
                if (free_move(P, Q1)) { memcpy(P, Q1, 12); return true; }
                float lo = 0.f, hi = 1.f;
                for (int i = 0; i < 6; i++) { const float m = 0.5f * (lo + hi), Q[3] = {P[0] + r[0] * m, P[1] + r[1] * m, P[2] + r[2] * m}; if (free_move(P, Q)) lo = m; else hi = m; }
                for (int k = 0; k < 3; k++) P[k] += r[k] * lo;
                return false;
            };
            float r[3] = {raw[0] - P[0], raw[1] - P[1], raw[2] - P[2]};
            if (free_move(g_vrHeadWorld, raw)) memcpy(P, raw, 12);   // MPVR_CORNER_0910: the real hand is in the open (seen from the head, its reach clear): there it is (round a corner too)
            else if (!go(r)) {
                // the wall's normal where it touches: the short probes (3 cm, both ways along each axis) from the hand and from its reach end that hit
                const float pr = 0.03f * s, tipP[3] = {P[0] + F[0] * L, P[1] + F[1] * L, P[2] + F[2] * L};
                float n[3] = {0.f, 0.f, 0.f};
                for (const float* X : {static_cast<const float*>(P), tipP})
                    for (int a = 0; a < 3; a++) for (int sd = -1; sd <= 1; sd += 2) {
                        float Y[3] = {X[0], X[1], X[2]}; Y[a] += sd * pr;
                        if (blk(X, Y)) n[a] -= (float)sd;
                    }
                float nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                if (nl < 1e-6f) { for (int k = 0; k < 3; k++) n[k] = -r[k]; nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); }
                if (nl > 1e-6f) for (float& c : n) c /= nl;
                g_handContactT[h] = now_s();   // MPVR_WALL_MOVE_0910: this hand touches a wall
                for (int it = 0; it < 2; it++) {   // slide: the rest of the way without its part into the wall
                    float rr[3] = {raw[0] - P[0], raw[1] - P[1], raw[2] - P[2]};
                    const float into = rr[0] * n[0] + rr[1] * n[1] + rr[2] * n[2];
                    if (into < 0.f) for (int k = 0; k < 3; k++) rr[k] -= n[k] * into;
                    if (go(rr)) break;
                }
                const float og = fminf(0.005f, fmaxf(0.f, g_handWallGap * 0.01f)) * s; const float off[3] = {P[0] + n[0] * og, P[1] + n[1] * og, P[2] + n[2] * og};   /* DEV522 */   // 5 mm off the wall
                if (free_move(P, off)) memcpy(P, off, 12);
            }
            {   // MPVR_HAND_RADIUS_0910: the hand is a fist with a sleeve, not a point: 4 cm round it stay out of the level (pushed off, 1.5 cm a step)
                const float rr = fmaxf(0.f, fminf(0.04f, g_handWallGap * 0.01f)) * s, rf = fmaxf(0.f, fminf(0.04f, g_handFloorGap * 0.01f)) * s;   /* DEV522: down to 0 */   // MPVR_FLOOR_GAP_DEV332: down only
                for (int it = 0; it < 3; it++) {
                    float push[3] = {0.f, 0.f, 0.f}; bool any = false;
                    for (int a = 0; a < 3; a++) for (int sd = -1; sd <= 1; sd += 2) { const float gp = a == 1 && sd < 0 ? rf : rr; if (gp < 1e-5f) continue; float Y[3] = {P[0], P[1], P[2]}; Y[a] += sd * gp; if (blk(P, Y)) { push[a] -= (float)sd; any = true; } }
                    const float pl = sqrtf(push[0] * push[0] + push[1] * push[1] + push[2] * push[2]);
                    if (!any || pl < 1e-6f) break;
                    const float Q[3] = {P[0] + push[0] / pl * 0.015f * s, P[1] + push[1] / pl * 0.015f * s, P[2] + push[2] / pl * 0.015f * s};
                    if (blk(P, Q)) break;
                    memcpy(P, Q, 12);
                }
            }
            memcpy(last[h], P, 12);
            const float W[3] = {P[0] - raw[0], P[1] - raw[1], P[2] - raw[2]};   // world -> tracking (metres)
            for (int i = 0; i < 3; i++) { const float c = (W[0] * C[i * 3] + W[1] * C[i * 3 + 1] + W[2] * C[i * 3 + 2]) / s; for (int k = 0; k < 3; k++) want[k] += c * A[i][k]; }
            static double tl;
            if (want[0] * want[0] + want[1] * want[1] + want[2] * want[2] > 0.0004f && now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_HAND_WALL_0910: hand %d sliding on a wall (the real hand %.2f m further)", h, sqrtf(want[0] * want[0] + want[1] * want[1] + want[2] * want[2])); }
        } else have[h] = false;
        memcpy(g_handOff[h], want, 12);
    }
}
bool vr_crouch_on();   // controls.cpp
static void drift_log(const CamSave& base, const uint8_t* player, const HostStereoEye& eye) {   // DEV765
    if (!player) return; static float pp[3], cp[3], hp[3], cf[3]; static float sum; static double tl; static bool have; const float* P = (const float*)(player + 0x34 + 0x7c); const float s = g_worldScale > 1e-6f ? g_worldScale : 1.f;
    if (have) { float st = 0.f; for (int k = 0; k < 3; k++) st += (base.pos[k] - cf[k]) * (base.pos[k] - cf[k]); sum += sqrtf(st) / s; } memcpy(cf, base.pos, 12);
    const double t = now_s(); if (have && t - tl < 0.25) return;
    if (have) { float dp = 0.f, dc = 0.f, dh = 0.f; for (int k = 0; k < 3; k++) { dp += (P[k] - pp[k]) * (P[k] - pp[k]); dc += (base.pos[k] - cp[k]) * (base.pos[k] - cp[k]); dh += (eye.pos[k] - hp[k]) * (eye.pos[k] - hp[k]); }
        HostInput in{}; host_get_input(&in); LOG("MPVR_DRIFT_DEV765: Max %.1f cm, camera %.1f cm (steps %.1f), head %.1f cm | sticks %.2f %.2f %.2f %.2f", sqrtf(dp) / s * 100.f, sqrtf(dc) / s * 100.f, sum * 100.f, sqrtf(dh) * 100.f, in.axes[0], in.axes[1], in.axes[2], in.axes[3]); }
    memcpy(pp, P, 12); memcpy(cp, base.pos, 12); memcpy(hp, eye.pos, 12); sum = 0.f; tl = t; have = true;
}
static void cam_still_diag(const CamSave& base, const uint8_t* player) {   // MPVR_CAM_STILL_DIAG_0910: Max stands still, does the view move?
    if (!player) return;
    static float pp[3], cp[3], cf[3]; static bool have; static double tl;
    const float* P = (const float*)(player + 0x34 + 0x7c);
    const float s = g_worldScale > 1e-6f ? g_worldScale : 1.f;
    if (have) {
        const float dp = sqrtf((P[0] - pp[0]) * (P[0] - pp[0]) + (P[1] - pp[1]) * (P[1] - pp[1]) + (P[2] - pp[2]) * (P[2] - pp[2])) / s;
        const float dc = sqrtf((base.pos[0] - cp[0]) * (base.pos[0] - cp[0]) + (base.pos[1] - cp[1]) * (base.pos[1] - cp[1]) + (base.pos[2] - cp[2]) * (base.pos[2] - cp[2])) / s;
        const float df = acosf(fminf(1.f, fmaxf(-1.f, base.rot[6] * cf[0] + base.rot[7] * cf[1] + base.rot[8] * cf[2]))) * 57.3f;
        if (dp < 0.002f && (dc > 0.004f || df > 0.3f) && now_s() - tl > 0.2) {
            tl = now_s();
            LOG("MPVR_CAM_STILL_DIAG_0910: Max still, the view moved %.3f m / turned %.2f deg (crouch %d, hands %d/%d, hand offsets %.2f %.2f m)", dc, df, (int)vr_crouch_on(),
                (int)!holster_hand_free(0), (int)!holster_hand_free(1), sqrtf(g_handOff[0][0] * g_handOff[0][0] + g_handOff[0][1] * g_handOff[0][1] + g_handOff[0][2] * g_handOff[0][2]),
                sqrtf(g_handOff[1][0] * g_handOff[1][0] + g_handOff[1][1] * g_handOff[1][1] + g_handOff[1][2] * g_handOff[1][2]));
        }
    }
    memcpy(pp, P, 12); memcpy(cp, base.pos, 12); memcpy(cf, base.rot + 6, 12); have = true;
}
// mc: the wanted offset (right, up, forward; metres, body frame), shortened here where a wall is in the way; mo: what is always allowed.
static void eye_wall_limit(const CamSave& base, const uint8_t* player, float mc[3], const float mo[3]) {
    static float fV = 1.f, fH = 1.f;   // free fractions of the vertical and the horizontal leg, smoothed
    static double lastT;
    const double t = now_s();
    const float dt = (float)fmin(0.1, fmax(0.0, t - lastT));
    lastT = t;
    if (mc[0] == mo[0] && mc[1] == mo[1] && mc[2] == mo[2]) { fV = fH = 1.f; return; }   // MPVR_PERF_09543: inside the always-allowed range: nothing to test
    static auto getRoomFn = (GetRoomFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    const void* room = (g_eyeWall > 0.5f && g_roomOk && player && getRoomFn) ? getRoomFn(player + 0x34) : nullptr;
    float E[3];
    if (!room || !eyewall::ready() || !player_eye_position(E)) {   // no test possible: nothing limits the head
        fV = fH = 1.f;
        return;
    }
    const float* R0 = &base.rot[0];
    const float* R1 = &base.rot[3];
    const float* R2 = &base.rot[6];
    const float S = g_worldScale, margin = 0.05f;   // DEV282: 10 -> 5 cm from a surface
    float Vv[3], Hv[3];
    for (int k = 0; k < 3; k++) { Vv[k] = mc[1] * R1[k] * S; Hv[k] = (mc[0] * R0[k] + mc[2] * R2[k]) * S; }
    auto leg = [&](const float* from, const float* L, float len) -> float {   // the free fraction of from -> from + L (len: its length in metres)
        if (len < 0.01f) return 1.f;
        auto freeAt = [&](float f) {
            float to[3];
            for (int k = 0; k < 3; k++) to[k] = from[k] + L[k] * (f + margin / len);
            return !eyewall::blocked(room, from, to);
        };
        if (freeAt(1.f)) return 1.f;
        float a = 0.f, b = 1.f;
        for (int i = 0; i < 5; i++) { const float mid = 0.5f * (a + b); if (freeAt(mid)) a = mid; else b = mid; }
        return a;
    };
    auto smooth = [&](float& f, float target) { f = target < f ? target : f + (target - f) * (1.f - expf(-dt / 0.1f)); };
    eyewall::begin(room, E);
    smooth(fV, leg(E, Vv, fabsf(mc[1])));
    float E2[3];
    for (int k = 0; k < 3; k++) E2[k] = E[k] + Vv[k] * fV;
    smooth(fH, leg(E2, Hv, sqrtf(mc[0] * mc[0] + mc[2] * mc[2])));
    eyewall::end();
    const float f[3] = {fH, fV, fH};
    for (int k = 0; k < 3; k++) { const float v = mc[k] * f[k]; mc[k] = fabsf(v) >= fabsf(mo[k]) ? v : mo[k]; }
    static double tLog;
    if (t - tLog > 5.0 && (fV < 0.999f || fH < 0.999f)) { tLog = t; LOG("MPVR_6DOF_09539: wall limits the head offset (vertical %.2f, horizontal %.2f; %u tests, %u hits)", fV, fH, eyewall::tests, eyewall::hits); }
}

// MPVR_EYE_SIDES_0910: each eye kept out of the level. The head limit tests the path of the head's centre; at a wall edge one eye (3 cm to
// the side, plus the near plane) could still be beyond it, each eye seeing another side of the edge (no stereo). From the limited head, a
// probe along the line between the eyes (9 cm each way): where one hits the level, the head's sideways / forward offset is taken back
// towards Max (only if that clears it). MODS > REALISTIC > EYES STOP AT WALLS (modeyewall), apart from REALISTIC MOD.
float g_modEyeWall = 1.f;
float g_modRealistic = 1.f;   // MODS > REALISTIC > REALISTIC MOD: switches all the realistic toggles at once (settings.cpp)
static void eye_side_limit(const CamSave& base, const uint8_t* player, const HostStereoFrame& sf, float mc[3]) {
    if (g_modEyeWall < 0.5f || g_eyeWall < 0.5f || !g_roomOk || !player || !eyewall::ready()) return;
    static auto getRoomFn = (GetRoomFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    const void* room = getRoomFn ? getRoomFn(player + 0x34) : nullptr;
    float E[3];
    if (!room || !player_eye_position(E)) return;
    const float* R0 = &base.rot[0]; const float* R1 = &base.rot[3]; const float* R2 = &base.rot[6];
    const float S = g_worldScale;
    const float c = cosf(-g_refYaw), sn = sinf(-g_refYaw);   // the line between the eyes, in the body frame (as update_lean), then the world
    const float d[3] = {sf.eye[1].pos[0] - sf.eye[0].pos[0], sf.eye[1].pos[1] - sf.eye[0].pos[1], sf.eye[1].pos[2] - sf.eye[0].pos[2]};
    const float m[3] = {d[0] * c + d[2] * sn, d[1], -(-d[0] * sn + d[2] * c)};
    float side[3]; for (int k = 0; k < 3; k++) side[k] = m[0] * R0[k] + m[1] * R1[k] + m[2] * R2[k];
    const float sl = sqrtf(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]);
    if (sl < 1e-6f) return;
    for (float& v : side) v *= 0.06f * S / sl;   // DEV282: 9 -> 6 cm each way
    auto head = [&](float f, float P[3]) { for (int k = 0; k < 3; k++) P[k] = E[k] + (mc[0] * f * R0[k] + mc[1] * R1[k] + mc[2] * f * R2[k]) * S; };
    auto hit = [&](const float P[3]) { for (int sd = -1; sd <= 1; sd += 2) { const float Q[3] = {P[0] + sd * side[0], P[1] + sd * side[1], P[2] + sd * side[2]}; if (eyewall::blocked(room, P, Q)) return true; } return false; };
    float f = 1.f, P[3];
    eyewall::begin(room, E);
    head(1.f, P);
    float shiftW[3] = {0.f, 0.f, 0.f};   // MPVR_EYE_SIDES_0910: Max himself stands at the edge: the view moves sideways off it (to the free side, at most 12 cm)
    if (hit(P)) {
        float P0[3]; head(0.f, P0);
        if (!hit(P0)) { float lo = 0.f, hi = 1.f; for (int i = 0; i < 6; i++) { const float m = 0.5f * (lo + hi); head(m, P); if (hit(P)) hi = m; else lo = m; } f = lo; }   // the most it can keep
        else {
            const float Rr[3] = {P[0] + side[0], P[1] + side[1], P[2] + side[2]}, Ll[3] = {P[0] - side[0], P[1] - side[1], P[2] - side[2]};
            const bool bR = eyewall::blocked(room, P, Rr), bL = eyewall::blocked(room, P, Ll);
            if (bR != bL) {
                const float sgn = bR ? -1.f : 1.f, ul = sqrtf(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]);
                for (float t = 0.02f; t <= 0.121f; t += 0.02f) {
                    float Q[3]; for (int k = 0; k < 3; k++) Q[k] = P[k] + sgn * side[k] / ul * t * S;
                    if (eyewall::blocked(room, P, Q)) break;
                    if (!hit(Q)) { for (int k = 0; k < 3; k++) shiftW[k] = Q[k] - P[k]; break; }
                }
            }
        }
    }
    eyewall::end();
    {   // the sideways move, eased, into the head offset (right, up, forward)
        static float sh[3];
        float want[3]; for (int i = 0; i < 3; i++) want[i] = (shiftW[0] * base.rot[i * 3] + shiftW[1] * base.rot[i * 3 + 1] + shiftW[2] * base.rot[i * 3 + 2]) / S;
        for (int i = 0; i < 3; i++) { sh[i] += (want[i] - sh[i]) * 0.2f; mc[i] += sh[i]; }
        static double tl2; if ((fabsf(sh[0]) + fabsf(sh[2])) > 0.01f && now_s() - tl2 > 2.0) { tl2 = now_s(); LOG("MPVR_EYE_SIDES_0910: Max at a wall edge: the view moved %.2f m sideways off it", sqrtf(sh[0] * sh[0] + sh[2] * sh[2])); }
    }
    static float fs = 1.f;   // eased: in at once, out slowly (no stepping at an edge)
    fs = f < fs ? f : fs + (f - fs) * 0.08f;
    f = fs;
    if (f < 0.999f) {
        mc[0] *= f; mc[2] *= f;
        static double tl; if (now_s() - tl > 2.0) { tl = now_s(); LOG("MPVR_EYE_SIDES_0910: an eye was beyond a wall edge: head offset x%.2f", f); }
    }
}
// MPVR_WALL_LEAN_0910: a hand holding on to a wall stays where it holds (in the world); moving the real hand moves the body the other way, as
// leaning on the wall (at most 0.6 m, still limited by the walls for the head). Max walks after the lean (sideways, in, out: the game's own
// walking and collisions), so the lean shrinks while the hand stays: hand over hand along a wall. Another hand taking hold starts exactly where
// the body is (no jump); letting go of the wall eases the lean back.
int holster_wall_grab();   // holsters.cpp
float g_wallWalk[2];   // the walking from the lean (camera frame: right, forward), controls.cpp
static void wall_grab_lean(const HostStereoFrame& sf, const CamSave& base, const uint8_t* player, float mc[3]) {
    static int hand = -1; static float anchor[3], hold[3], lastRoot[3]; static bool haveRoot;
    const float S = g_worldScale > 1e-6f ? g_worldScale : 1.f;
    float dR[3] = {0.f, 0.f, 0.f};   // Max's own motion since the last frame, in the head-offset frame: the hold point stays put in the world
    if (player) {
        const float* R = (const float*)(player + 0x34 + 0x7c);
        if (haveRoot) { const float dW[3] = {R[0] - lastRoot[0], R[1] - lastRoot[1], R[2] - lastRoot[2]}; for (int i = 0; i < 3; i++) dR[i] = (dW[0] * base.rot[i * 3] + dW[1] * base.rot[i * 3 + 1] + dW[2] * base.rot[i * 3 + 2]) / S; }
        memcpy(lastRoot, R, 12); haveRoot = true;
    }
    g_wallWalk[0] = g_wallWalk[1] = 0.f;
    const int h = holster_wall_grab();
    if (h < 0 || !sf.hand[h].valid) {   // let go: the lean eases back
        if (hand >= 0) LOG("MPVR_WALL_LEAN_0910: let go of the wall");
        hand = -1;
        for (int k = 0; k < 3; k++) { hold[k] *= 0.85f; mc[k] += hold[k]; }
        return;
    }
    const float c = cosf(-g_refYaw), sn = sinf(-g_refYaw);   // the real hand in the head-offset frame (right, up, forward)
    const float d[3] = {sf.hand[h].pos[0] - g_handOff[h][0] - g_refPos[0], sf.hand[h].pos[1] - g_handOff[h][1] - g_refPos[1], sf.hand[h].pos[2] - g_handOff[h][2] - g_refPos[2]};
    const float b[3] = {d[0] * c + d[2] * sn, d[1], -(-d[0] * sn + d[2] * c)};
    if (hand != h) { hand = h; for (int k = 0; k < 3; k++) anchor[k] = b[k] + hold[k]; LOG("MPVR_WALL_LEAN_0910: hand %d holds the wall", h); }
    for (int k = 0; k < 3; k++) anchor[k] -= dR[k];
    // MPVR_PEEK_0910: only a peek from cover: left / right, at most 20 cm, eased (no walking, no up / down / in / out)
    const float want = fmaxf(-0.20f, fminf(0.20f, anchor[0] - b[0]));
    hold[0] += (want - hold[0]) * 0.15f; hold[1] = hold[2] = 0.f;
    mc[0] += hold[0];
    static double tl; if (now_s() - tl > 0.5) { tl = now_s(); LOG("MPVR_PEEK_0910: hand %d on the wall: peek %.2f m (wanted %.2f)", h, hold[0], anchor[0] - b[0]); }
}
// DEV220 BODY FOLLOWS HEAD. Physical walking only moves the view point (the head offset from the recentered reference, added to Max's head); Max's body, his
// collision and the game logic stay where they were, so after a walk the stick moved a body that was somewhere else. Now, while the stick is idle, Max walks
// (the game's own walking and collisions: the injected stick input of the wall lean) to where the head is, and the reference moves by exactly the walking
// Max did for it: the view point does not move in the world at that moment. The stick, used again, continues from the head. Nothing is added twice: only the
// walking commanded here is taken off the head offset; the stick's own walking keeps moving the view with Max as before.
float g_stickMagNow, g_bodyFollow[2], g_bodyFollowOn = 1.f; double g_stickMagT;
static struct { float lastRoot[3]; bool haveRoot; const void* room; bool inj; double off0T, suspendUntil; float off0; } g_fol;
static void follow_rebase(const CamSave& base, const uint8_t* player) {
    g_bodyFollow[0] = g_bodyFollow[1] = 0.f;
    if (!player || g_firstPerson < 0.5f) { g_fol.haveRoot = false; g_fol.inj = false; return; }
    const float S = g_worldScale > 1e-6f ? g_worldScale : 1.f;
    const float* R = (const float*)(player + 0x34 + 0x7c); const void* room = vr_max_room();
    const bool ok = g_fol.haveRoot && room == g_fol.room;
    float dW[3] = {0.f, 0.f, 0.f}; if (ok) for (int k = 0; k < 3; k++) dW[k] = R[k] - g_fol.lastRoot[k];
    memcpy(g_fol.lastRoot, R, 12); g_fol.haveRoot = true; g_fol.room = room;
    if (!ok || !g_fol.inj) return;
    const float dR0 = (dW[0] * base.rot[0] + dW[1] * base.rot[1] + dW[2] * base.rot[2]) / S, dR2 = (dW[0] * base.rot[6] + dW[1] * base.rot[7] + dW[2] * base.rot[8]) / S;
    if (!isfinite(dR0) || !isfinite(dR2) || sqrtf(dR0 * dR0 + dR2 * dR2) > 0.15f) return;   // a jump or a push of the game's: not our walking
    const float c = cosf(-g_refYaw), s = sinf(-g_refYaw);
    g_refPos[0] += dR0 * c + dR2 * s; g_refPos[2] += dR0 * s - dR2 * c;
}
static void follow_command(const float m[3], const uint8_t* player) {   // m: the head offset (right, up, forward) from Max, metres
    bool on = false; const double now = now_s();
    const bool stick = now - g_stickMagT < 0.2 && g_stickMagNow > 0.2f;
    static bool blocked; static float bm[2];   // MPVR_FOLLOW_WALL_DEV379: where the head was when a wall stopped the body
    if (blocked) { const float dx = m[0] - bm[0], dz = m[2] - bm[2];
        if (stick || sqrtf(m[0] * m[0] + m[2] * m[2]) < 0.10f || (now > g_fol.suspendUntil && dx * dx + dz * dz > 0.15f * 0.15f)) { blocked = false; LOG("MPVR_FOLLOW_WALL_DEV379: the head moved (or the stick walked): following again"); }
        else g_fol.suspendUntil = fmax(g_fol.suspendUntil, now + 0.05); }
    if (g_bodyFollowOn > 0.5f && player && g_refValid && !stick && !dodge_view::active && holster_wall_grab() < 0 && now > g_fol.suspendUntil) {
        const float L = sqrtf(m[0] * m[0] + m[2] * m[2]);
        if (isfinite(L) && L > (g_fol.inj ? 0.10f : 0.25f)) {
            on = true;
            const float mag = fminf(1.f, fmaxf(0.35f, 0.35f + 1.2f * (L - 0.25f)));
            g_bodyFollow[0] = m[0] / L * mag; g_bodyFollow[1] = m[2] / L * mag;
            if (!g_fol.inj) { g_fol.off0 = L; g_fol.off0T = now; LOG("MPVR_FOLLOW_DEV220: the body walks to the head (offset %.2f m)", L); }
            else if (now - g_fol.off0T > 1.5) {   // no progress (a wall, an object): leave it for a while, the view keeps its offset
                if (L > g_fol.off0 - 0.05f) { g_fol.suspendUntil = now + 1.0; blocked = true; bm[0] = m[0]; bm[1] = m[2]; on = false; g_bodyFollow[0] = g_bodyFollow[1] = 0.f; LOG("MPVR_FOLLOW_DEV220: blocked at offset %.2f m, waits until the head moves 15 cm (DEV379)", L); }
                g_fol.off0 = L; g_fol.off0T = now;
            }
        }
    }
    if (g_fol.inj && !on) LOG("MPVR_FOLLOW_DEV220: stopped (offset %.2f m, stick %d)", sqrtf(m[0] * m[0] + m[2] * m[2]), (int)stick);
    g_fol.inj = on;
}
static void update_lean(const HostStereoFrame& sf, const CamSave& base, const uint8_t* player) {
    g_leanCorr[0] = g_leanCorr[1] = g_leanCorr[2] = 0.f;
    follow_rebase(base, player);   // DEV220
    if (g_firstPerson > 0.5f) {
        float c = cosf(-g_refYaw), s = sinf(-g_refYaw);
        float d[3];
        for (int k = 0; k < 3; k++) d[k] = 0.5f * (sf.eye[0].pos[k] + sf.eye[1].pos[k]) - g_refPos[k];
        float m[3] = {d[0] * c + d[2] * s, d[1], -(-d[0] * s + d[2] * c)};  // right, up, forward
        if (isfinite(m[0]) && isfinite(m[2]) && m[0] * m[0] + m[2] * m[2] > 1.0f) {   // DEV824: the head far from Max (the body could not follow): the view back to Max
            LOG("MPVR_FOLLOW_SNAP_DEV824: the head %.2f m from Max across the floor: the view goes back to Max", sqrtf(m[0] * m[0] + m[2] * m[2]));
            g_refPos[0] += d[0]; g_refPos[2] += d[2]; d[0] = d[2] = 0.f; m[0] = m[2] = 0.f;
        }
        follow_command(m, player);   // DEV220
        const float inLo[3] = {-0.12f, -0.15f, -0.10f}, inHi[3] = {0.12f, 0.06f, 0.12f};      // inside Max's capsule: always allowed
        float mc[3], mo[3];
        for (int k = 0; k < 3; k++) { mc[k] = isfinite(m[k]) ? m[k] : 0.f; mo[k] = fminf(inHi[k], fmaxf(inLo[k], mc[k])); }   // no range limit
        wall_grab_lean(sf, base, player, mc);   // MPVR_WALL_LEAN_0910
        eye_wall_limit(base, player, mc, mo);
        eye_side_limit(base, player, sf, mc);   // MPVR_EYE_SIDES_0910
        for (int k = 0; k < 3; k++) g_leanCorr[k] = mc[k] - m[k];
    }
}

// ---- the size of the game's 3D target ---------------------------------------------------------------------------
// SetupPostProcessing sizes the target the 3D world is drawn into as the screen size times two scale factors of its own (about 0.78 here), then calls
// GenerateBackBuffer(w, h), which creates the target and stores w and h for everything that follows (bloom buffers, viewports). Asking for a different
// size there changes the 3D resolution on its own, without touching the screen size: `g_scale3d` is the target's size as a fraction of the screen (0 = the game's choice).
float g_scale3d = 0.f;
float g_fullAspect = 0.f;   // experiment (`debug.mpvr.fullaspect 1`): do not letterbox the 3D view to 16:9 on a screen of another aspect
static void (*orig_safe_viewport)(int, int, unsigned, unsigned);
#include "dynres1189.h"   /* MPVR_DYNRES_1189 */
// The game fits its 3D view into the largest 16:9 area of the screen: a band like (0, 523, 2064, 1161) on a 2064x2208 screen. With g_fullAspect such a band is widened to the whole screen.
static void hk_safe_viewport(int x, int y, unsigned w, unsigned h) {
    if (g_traceFrames > 0) LOG("SafeSetViewport(%d, %d, %u, %u)", x, y, w, h);
    if (g_fullAspect > 0.5f && g_overrideOn && y > 0 && (int)w == dyn1189::tw() && (int)h < dyn1189::th()) { x = 0; y = 0; h = (unsigned)dyn1189::th(); }   /* MPVR_DYNRES_1189 */
    else if (g_fullAspect > 0.5f && g_overrideOn && y > 0 && (int)w == g_w && (int)h < g_h) { x = 0; y = 0; h = (unsigned)g_h; }   // only for an eye render: the flat passes (HUD, cutscenes) keep the game's band
    orig_safe_viewport(x, y, w, h);
}
static void hk_gen_back_buffer(int w, int h) {
    g_gameBBw = w; g_gameBBh = h;
    if (dyn1189::usable()) { dyn1189::select(g_targetEye ? 1 : 0, g_targetEye ? dyn1189::s_want : 0); return; }   /* MPVR_DYNRES_1189: kept, only swapped */
    int nw = w, nh = h;
    if (g_fullAspect > 0.5f && g_targetEye) {   // the whole eye picture (a fraction of it: the game's own choice is about 0.78)
        float sc = g_scale3d > 0.f ? g_scale3d : 0.776f;
        nw = (int)((float)g_w * sc + 0.5f);
        nh = (int)((float)g_h * sc + 0.5f);
    } else if (g_scale3d > 0.f) {                 // the game's own proportions, scaled
        nw = (int)((float)g_w * g_scale3d + 0.5f);
        nh = (int)((float)g_w * (float)h / (float)w * g_scale3d + 0.5f);
    }
    LOG("3D target: the game asked for %dx%d, using %dx%d (screen %dx%d, %s)", w, h, nw, nh, g_w, g_h, g_targetEye ? "eye proportions" : "game proportions");
    orig_gen_back_buffer(nw, nh);
}
// The eye renders want a target with the eye picture's proportions; the flat passes (menus, cutscenes) want the game's 16:9, or they come out squeezed. The game
// can re-create its target at any time (it does so twice at start-up), so it is switched only when the kind of pass changes.
static void ensure_target(bool eye) {
    if (g_gameBBw && dyn1189::usable()) { if (eye) dyn1189::tick(); const int l = eye ? dyn1189::s_want : 0; if (eye != g_targetEye || l != dyn1189::s_l) { g_targetEye = eye; dyn1189::select(eye ? 1 : 0, l); } return; }   /* MPVR_DYNRES_1189 */
    if (g_fullAspect < 0.5f || eye == g_targetEye || !g_gameBBw) return;
    g_targetEye = eye;
    if (auto del = (void (*)())dlsym(g_lib, "_Z18DeleteBloomBuffersv")) del();
    hk_gen_back_buffer(g_gameBBw, g_gameBBh);
}

int dyn_pct1189() { return g_targetEye ? dyn1189::pct() : 0; }   /* MPVR_DYNRES_1189 */
static uintptr_t flat_render(void* self) { ensure_target(false); return orig_gm_render(self); }
// ---- MPVR_CINEMENU_DEV31 (DEV test): the main menu over the loaded startup_level, its night city drawn in stereo VR -------------------------------
// mission_dev loads startup_level and goes back to the menu; the level stays loaded but the game no longer draws it. Here its first camera pose (the
// city shot) is kept and, while the game's main menu is up, the world is drawn from it by the story-scene renderer (free look, no film motion); the
// menu's wallpaper is taken away, so the menu itself is the 2D panel in front of the user. Anything unexpected (another level, no level) turns it off.
static void* g_gmSelf;
static uint8_t* g_cmLrc;
static float g_cmRot[9], g_cmPos[3];
static void* g_cmRoom;
static bool g_cmHave;
static bool g_cineMenuRender;   // cine_render is drawing the city behind the menu (not a story scene)
static void cinemenu_capture(void* self, uint8_t* lrc) {
    g_gmSelf = self;
    const int ph = mission_dev::cinematic_phase();
    if (ph == 1 && g_cmHave && lrc != g_cmLrc) g_cmHave = false;   // a new load: take its pose again
    if ((ph == 1 || ph == 2) && !g_cmHave && lrc) {
        memcpy(g_cmRot, lrc + 0x58, 36); memcpy(g_cmPos, lrc + 0x7c, 12); g_cmRoom = *(void**)(lrc + 0x88); g_cmLrc = lrc; g_cmHave = true;
        cam_diag("CINEMENU pose captured pos=%.1f,%.1f,%.1f fwd=%.2f,%.2f,%.2f", g_cmPos[0], g_cmPos[1], g_cmPos[2], g_cmRot[6], g_cmRot[7], g_cmRot[8]);
    }
}
static uintptr_t cine_render(void* self, const HostStereoFrame& sf, uint8_t* lrc, const uint8_t* player);
static void real_glClear_fwd(GLbitfield m);
// ---- MPVR_CINEMENU_DEV43: the Cinematic main menu, independent of the game -----------------------------------------------------------------
// In the game's main menu (MAIN MENU STYLE = CINEMATIC VR) the port shows its own stereo 3D scene (cinemenu_scene.h: a rooftop over a night city in
// a snowstorm, no game level is loaded and no game state is touched) and its own menu panel over it: the original Univers menu font and the MAX PAYNE
// logo, read at run time from the player's own x_english.ras (nothing of the game is in the APK). The game's own menu keeps running underneath, unseen
// and without buttons. DEV49 copies the native rows and delegates their actions on the update thread;
// only this custom panel is visible. Any failure (font, scene) shows the Classic menu.
#include <strings.h>
static bool g_ieOn;   /* DEV1005 */
float g_menuEnv = 0.f;   // MPVR_CINEMENU_ENV_DEV52: VR menu MENU ENVIRONMENT (settings.cpp): 0 Max's house, 1 night city, 2 skyline
/* MPVR_GPU_GUARD_1116: a file says "the menu is being drawn"; still there at the next start = the last one died in it */
#include <signal.h>
static char s_logPath1160[600]; static struct sigaction s_old1160[40];   /* MPVR_CRASH_LOG_1160 */
struct Bt1160 { void** p; int n, m; };
static _Unwind_Reason_Code bt_cb1160(struct _Unwind_Context* c, void* a) { Bt1160* b = (Bt1160*)a; const uintptr_t pc = _Unwind_GetIP(c); if (pc && b->n < b->m) b->p[b->n++] = (void*)pc; return b->n < b->m ? _URC_NO_REASON : _URC_END_OF_STACK; }
static void crash_line1160(int fd, const char* b, int n) { __android_log_write(ANDROID_LOG_FATAL, "MPVR", b); if (fd >= 0 && n > 0) { const ssize_t r = write(fd, b, (size_t)n); (void)r; } }
static char s_guardRun1346[640]; static bool gpu_lib1346(const char* n) { return n && (strstr(n, "adreno") || strstr(n, "libgsl") || strstr(n, "libllvm") || strstr(n, "libGLES") || strstr(n, "libEGL") || strstr(n, "vulkan")); }   /* MPVR_GPU_GUARD_1346 */
static void crash_sig1160(int sig, siginfo_t* si, void* uc) {
    static volatile int in1160; if (in1160++) { sigaction(sig, &s_old1160[sig], nullptr); return; }
    const int fd = s_logPath1160[0] ? open(s_logPath1160, O_WRONLY | O_APPEND | O_CREAT, 0666) : -1; char b[700];
    const char* nm = sig == SIGSEGV ? "SIGSEGV (bad memory)" : sig == SIGABRT ? "SIGABRT (abort)" : sig == SIGBUS ? "SIGBUS" : sig == SIGFPE ? "SIGFPE" : sig == SIGILL ? "SIGILL" : "?";
    uintptr_t fpc = 0;
#if defined(__aarch64__)
    if (uc) fpc = (uintptr_t)((ucontext_t*)uc)->uc_mcontext.pc;
#endif
    int n = snprintf(b, sizeof b, "\n%s MPVR_CRASH_1160: THE GAME CRASHED: signal %d %s, address %p\n", "F", sig, nm, si ? si->si_addr : nullptr); crash_line1160(fd, b, n);
    if (fpc) { Dl_info d; if (dladdr((void*)fpc, &d) && d.dli_fname) n = snprintf(b, sizeof b, "MPVR_CRASH_1160:   at %s +0x%lx %s\n", d.dli_fname, (unsigned long)(fpc - (uintptr_t)d.dli_fbase), d.dli_sname ? d.dli_sname : "?"); else n = snprintf(b, sizeof b, "MPVR_CRASH_1160:   at %p\n", (void*)fpc); crash_line1160(fd, b, n); }
    void* pc[40]; Bt1160 bt{pc, 0, 40}; _Unwind_Backtrace(bt_cb1160, &bt);
    for (int i = 0; i < bt.n; i++) { Dl_info d; if (dladdr(pc[i], &d) && d.dli_fname) n = snprintf(b, sizeof b, "MPVR_CRASH_1160:   #%02d %s +0x%lx %s\n", i, d.dli_fname, (unsigned long)((uintptr_t)pc[i] - (uintptr_t)d.dli_fbase), d.dli_sname ? d.dli_sname : "?"); else n = snprintf(b, sizeof b, "MPVR_CRASH_1160:   #%02d %p\n", i, pc[i]); crash_line1160(fd, b, n); }
    if (s_guardRun1346[0]) { bool gpu = false; Dl_info d; if (fpc && dladdr((void*)fpc, &d)) gpu = gpu_lib1346(d.dli_fname); for (int i = 0; i < bt.n && !gpu; i++) if (dladdr(pc[i], &d)) gpu = gpu_lib1346(d.dli_fname);
        if (!gpu) unlink(s_guardRun1346); n = snprintf(b, sizeof b, "MPVR_GPU_GUARD_1346: the crash in the menu was %s\n", gpu ? "in the GPU driver: the next start is in the safe mode" : "the game's own: no safe mode, full speed"); crash_line1160(fd, b, n); }
    n = snprintf(b, sizeof b, "MPVR_CRASH_1160: end of the crash report (send this file: Download/MaxPayneVR_log.txt)\n"); crash_line1160(fd, b, n);
    if (fd >= 0) close(fd);
    sigaction(sig, &s_old1160[sig], nullptr); if (sig == SIGABRT) raise(sig); }
static void crash_hook1160(const char* path) { snprintf(s_logPath1160, sizeof s_logPath1160, "%s", path);
    for (const int sg : {SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL}) { struct sigaction a; memset(&a, 0, sizeof a); a.sa_sigaction = crash_sig1160; a.sa_flags = SA_SIGINFO | SA_ONSTACK; sigaction(sg, &a, &s_old1160[sg]); }
    LOG("MPVR_CRASH_LOG_1160: crashes are written into %s", path); }
static void file_log1149() {   /* MPVR_FILE_LOG_1149: the game's own log in a file on the Quest, for the players' reports */
    std::string cur = "/sdcard/Download/MaxPayneVR_log.txt", prev = "/sdcard/Download/MaxPayneVR_log_previous.txt";   /* the user: in Download */
    remove(prev.c_str()); rename(cur.c_str(), prev.c_str()); remove((cur + ".1").c_str());
    if (FILE* t = fopen(cur.c_str(), "w")) fclose(t); else { cur = std::string(g_root) + "/MaxPayneVR_log.txt"; prev = std::string(g_root) + "/MaxPayneVR_log_previous.txt"; remove(prev.c_str()); rename(cur.c_str(), prev.c_str()); LOG("MPVR_FILE_LOG_1149: Download is not writable: the log goes to %s", cur.c_str()); }
    crash_hook1160(cur.c_str());   /* MPVR_CRASH_LOG_1160 */
    char cmd[1400]; snprintf(cmd, sizeof cmd, "logcat -v time --pid=%d -f '%s' -r 16384 -n 1 >/dev/null 2>&1", (int)getpid(), cur.c_str());
    std::thread([c = std::string(cmd)] { const int r = system(c.c_str()); (void)r; }).detach();
    LOG("MPVR_FILE_LOG_1149: the log of this run is written to %s (the last run: mpvr_log_previous.txt)", cur.c_str()); }
static bool g_choice1116 = false, g_gpuSafe1116 = false; static double g_guardTo1116 = 0.0;
static void gpu_guard_arm1116(const char* where) {
    const std::string run = std::string(g_root) + "/mpvr_menu_run.txt", safe = std::string(g_root) + "/mpvr_gpu_safe.txt"; static bool first = true;
    if (first) { first = false; file_log1149(); struct stat st; g_gpuSafe1116 = stat(safe.c_str(), &st) == 0; const bool died = stat(run.c_str(), &st) == 0; if (died && !g_gpuSafe1116) { if (FILE* f = fopen(safe.c_str(), "w")) { fputs("1\n", f); fclose(f); } g_gpuSafe1116 = true; }
        LOG("MPVR_GPU_GUARD_1116: the last start %s; the menu frame finished in parts for good: %s", died ? "DIED in the menu" : "was fine", g_gpuSafe1116 ? "ON" : "off"); }
    if (FILE* f = fopen(run.c_str(), "w")) { fputs(where, f); fclose(f); } g_guardTo1116 = now_s() + 12.0; snprintf(s_guardRun1346, sizeof s_guardRun1346, "%s", run.c_str());   /* MPVR_GPU_GUARD_1346 */
}
static void gpu_guard_off1116() { if (g_guardTo1116 > 0.0) { g_guardTo1116 = 0.0; s_guardRun1346[0] = 0; remove((std::string(g_root) + "/mpvr_menu_run.txt").c_str()); } }
void gpu_guard_pause1116() { gpu_guard_off1116(); }   /* the player leaves the app: not a crash */
static void gpu_guard_tick1116() { if (g_guardTo1116 > 0.0 && now_s() > g_guardTo1116) { gpu_guard_off1116(); LOG("MPVR_GPU_GUARD_1116: 12 s of the menu went well"); } }
static bool menu_finish928() {   /* DEV928: the Quest 3S driver needs the menu frame's GPU work finished in parts */
    static int v = -1;
    if (v < 0) { char m[PROP_VALUE_MAX] = {0}; __system_property_get("ro.product.model", m); v = strstr(m, "3S") != nullptr ? 1 : 0; LOG("MPVR_MENU_FINISH_DEV928: headset '%s': menu frame finished in parts %s", m, v ? "ON" : "off"); }
    static int q3 = -1; if (q3 < 0) { char m[PROP_VALUE_MAX] = {0}; __system_property_get("ro.product.model", m); q3 = strstr(m, "Quest 3") != nullptr ? 1 : 0; }
    gpu_guard_tick1116(); return v == 1 || g_gpuSafe1116 || (g_choice1116 && q3 == 1);   /* MPVR_GPU_GUARD_1116 */
}
#define MENU_FINISH928() do { if (menu_finish928()) glFinish(); } while (0)
void menu_rain_tick(const float* h, float yaw, const char* root);   // DEV950 (molotov_audio.h)
void menu_audio_prewarm(const char* root);   // DEV955 (molotov_audio.h)
float g_menuFlash = 0.f, g_menuFlashDir[3] = {0.f, -0.57f, -0.82f}, g_menuFlashAim[3] = {0.f, 0.f, 0.f}; bool g_menuFlashNew = false;   // DEV951: the lightning flash of the house menu, 0..1 (menu_rain)
#include "gfx1483.h"   /* MPVR_GFX_EXTRA_DEV1483 */
#include "cinemenu_scene.h"
#include <zlib.h>
#include "mode_select_data.h"   /* DEV937 */
static GLuint s_ibTex, s_ibFbo, s_ibProg, s_ibVao; static GLint s_ibT, s_ibF; static bool s_ibFail;   /* DEV1002: the night behind the window of the mode choice */
static const char* kIbVS = R"(#version 300 es
out vec2 uv; void main(){ vec2 p=vec2((gl_VertexID==1)?3.0:-1.0,(gl_VertexID==2)?3.0:-1.0); uv=p*0.5+0.5; gl_Position=vec4(p,0.0,1.0); })";
static const char* kIbFS = R"(#version 300 es
precision highp float; in vec2 uv; uniform float uT; uniform float uF; out vec4 o;
float h(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }
float n(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.0-2.0*f); return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y); }
void main(){ vec2 q=uv; float dr=n(vec2(q.x*40.0,q.y*6.0+uT*0.9)); q+=vec2(0.004,0.002)*(dr-0.5);
 float cl=n(q*vec2(5.0,9.0)+vec2(uT*0.015,0.0))*0.6+n(q*vec2(13.0,21.0)+vec2(uT*0.03,0.0))*0.4;
 vec3 c=mix(vec3(0.075,0.065,0.085),vec3(0.012,0.018,0.04),smoothstep(0.3,0.85,q.y)); c+=vec3(0.03,0.035,0.05)*cl; c+=vec3(0.55,0.6,0.8)*uF*(0.25+cl*0.9);
 for(int i=0;i<3;i++){ float fi=float(i),s=7.0+fi*5.0,x=q.x*s+fi*3.7,id=floor(x),t=0.3+0.34*h(vec2(id,fi+1.0))-fi*0.05; if(q.y<t){ vec3 b=vec3(0.012+0.009*(2.0-fi))*vec3(0.9,0.95,1.2)+vec3(0.09,0.1,0.13)*uF*(0.3-fi*0.08); vec2 w=vec2(fract(x)*(5.0+fi),q.y*(55.0+fi*12.0)); vec2 wi=floor(w); vec2 wf=fract(w); float m=step(0.18,wf.x)*step(wf.x,0.78)*step(0.25,wf.y)*step(wf.y,0.72); float lit=step(0.74,h(wi+vec2(id*7.0,fi))); vec3 wc=mix(vec3(1.0,0.72,0.38),vec3(0.65,0.8,1.0),h(wi+vec2(id,3.0))); c=b+m*lit*wc*(0.24+0.34*h(wi+vec2(1.0,id)))*(1.0-fi*0.0); } }
 float st=0.0; for(int i=0;i<3;i++){ float fi=float(i),sx=55.0+fi*40.0; float cx=floor(q.x*sx); float sp=0.25+0.5*h(vec2(cx,fi)); float y=fract(q.y*(1.5+fi)+uT*sp+h(vec2(cx,fi+5.0))); float xf=abs(fract(q.x*sx)-0.5); st+=smoothstep(0.32,0.0,xf)*smoothstep(0.12,0.0,y)*step(0.7,h(vec2(cx,fi+9.0)))*(0.28-fi*0.05); } c+=vec3(0.32,0.38,0.5)*st*(1.0+uF*2.5);
 float bx=abs(q.x-0.5),by=abs(q.y-0.56); float fr=max(step(0.47,bx),step(0.47,abs(q.y-0.5))); fr=max(fr,step(bx,0.009)); fr=max(fr,step(by,0.008)); vec3 wood=vec3(0.018,0.014,0.012)+vec3(0.1,0.1,0.12)*uF*0.5; c=mix(c,wood,fr);
 o=vec4(c,1.0); })";
static GLuint intro_bg(double t, float flash) { if (s_ibFail) return 0; GLint fbo = 0, vp[4], prog = 0, vao = 0, tx = 0, act = 0; glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fbo); glGetIntegerv(GL_VIEWPORT, vp); glGetIntegerv(GL_CURRENT_PROGRAM, &prog); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao); glGetIntegerv(GL_ACTIVE_TEXTURE, &act); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &tx);
    if (!s_ibProg) { GLuint a = glCreateShader(GL_VERTEX_SHADER), b = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(a, 1, &kIbVS, nullptr); glCompileShader(a); glShaderSource(b, 1, &kIbFS, nullptr); glCompileShader(b); s_ibProg = glCreateProgram(); glAttachShader(s_ibProg, a); glAttachShader(s_ibProg, b); glLinkProgram(s_ibProg); glDeleteShader(a); glDeleteShader(b); GLint ok = 0; glGetProgramiv(s_ibProg, GL_LINK_STATUS, &ok); if (!ok) { char e[300] = ""; glGetProgramInfoLog(s_ibProg, sizeof e, nullptr, e); LOG("MPVR_INTRO_DEV1002: shader failed %s", e); s_ibFail = true; glActiveTexture((GLenum)act); return 0; } s_ibT = glGetUniformLocation(s_ibProg, "uT"); s_ibF = glGetUniformLocation(s_ibProg, "uF"); glGenVertexArrays(1, &s_ibVao); glGenTextures(1, &s_ibTex); glBindTexture(GL_TEXTURE_2D, s_ibTex); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, 1536, 1536); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glGenFramebuffers(1, &s_ibFbo); glBindFramebuffer(GL_FRAMEBUFFER, s_ibFbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_ibTex, 0); LOG("MPVR_INTRO_DEV1002: the night behind the window ready"); }
    const GLboolean dt = glIsEnabled(GL_DEPTH_TEST), bl = glIsEnabled(GL_BLEND), sc = glIsEnabled(GL_SCISSOR_TEST), cu = glIsEnabled(GL_CULL_FACE); glBindFramebuffer(GL_FRAMEBUFFER, s_ibFbo); glViewport(0, 0, 1536, 1536); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_SCISSOR_TEST); glDisable(GL_CULL_FACE); glUseProgram(s_ibProg); glUniform1f(s_ibT, (float)fmod(t, 1000.0)); glUniform1f(s_ibF, flash); glBindVertexArray(s_ibVao); glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray((GLuint)vao); glUseProgram((GLuint)prog); glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fbo); glViewport(vp[0], vp[1], vp[2], vp[3]); if (dt) glEnable(GL_DEPTH_TEST); if (bl) glEnable(GL_BLEND); if (sc) glEnable(GL_SCISSOR_TEST); if (cu) glEnable(GL_CULL_FACE); glBindTexture(GL_TEXTURE_2D, (GLuint)tx); glActiveTexture((GLenum)act); return s_ibTex; }
void intro_audio(const char* root, float rainG, float droneG, int thunder); void intro_audio_stop(); void settings_extract_bundle();   /* DEV1002 */

bool g_classic936 = false;   /* DEV936: MAX PAYNE CLASSIC chosen at the start */
const char* mpvr_mode_sfx943() { return g_classic936 ? "_classic" : ""; }   /* DEV943 */
extern float g_mainMenuStyle;     // VR menu MAIN MENU STYLE (mission_dev.cpp): 0 Classic, 1 Cinematic VR
static bool g_cmClassic;          // the Classic menu took over (until the next game)
static bool g_ownWorld;           // this frame's stereo world is the menu scene
bool g_lighterStickBusy;   // DEV610
bool g_ceStickBusy;   // DEV583: the right stick turns the selected enemy
int next1339(); bool next1339_go(const char* who); void next1339_set(int m);   /* MPVR_NEXT_CHAPTER_1339 */
bool g_cmChapterDone;   // DEV579: back in the menu after a finished chapter (mission_dev.cpp)
void armory_mission_start();   // armory.h
static bool g_cmPlayed;           // a game was played in this run (RESUME is offered)
static int g_cmUi;                // 0 not loaded, 1 ready, -1 failed
static int g_cmSel, g_cmShown = -1, g_cmShownN = -1;
static bool g_cmBusy;             // a game message was sent: no more input
static double g_cmBusyT;
static GLuint g_cmTex, g_cmFb;
static cinemenu_ui::Font* g_cmFont;
static cinemenu_ui::Image* g_cmBg;
static void* g_bgSelf;
static void (*orig_menu_bg_display)(void*, bool, bool);
static void cinemenu_to_classic(const char* why) {
    if (g_cmClassic) return;
    g_cmClassic = true;
    cam_diag("CINEMENU classic menu: %s", why);
    LOG("MPVR_CINEMENU_DEV43: classic menu (%s)", why);
}
// MPVR_CINEMENU_DEV44: pages of our own menu. Every item calls the game's own function (its menu messages, checked by mission_dev); the game's
// Classic menu is never shown on the way. OPTIONS opens the port's VR options panel. LOAD GAME lists the player's saves (read-only, by file name
// and date) and loads one with the game's own S_LoadGame message.
static int g_cmN, g_cmPage;
static std::string g_cmKey;
static cinemenu_bridge::Page g_cmNativePage{};
static uintptr_t g_cmPageIdentity;
static int g_cmFirst, g_cmCount; static bool g_cmHeading, g_cmCreditShown;   // MPVR_CINEMENU_ENV_DEV52: the rows on the panel now
static int g_cmPointHand = -1; static float g_cmPointHit[3];                   // the hand pointing at the panel, and where
bool g_bookHeld = false;   // DEV276: a chapter book is in a hand (menu input held)
bool g_flashbackOn = false;   // MPVR_FLASHBACK_PLAY_DEV60: a flashback scene is playing (menu input held)
bool g_creditsOn = false;   // DEV305: the journey credits are playing (menu input held)
const char* mpvr_lang_slot1451();   // MPVR_CZ_INSTALLER_DEV1451 (after the language tables)
static bool cinemenu_panel(const HostStereoFrame& sf) {
    if (g_cmUi == 0) {
        g_cmFont = new cinemenu_ui::Font; g_cmBg = new cinemenu_ui::Image;
        g_cmUi = cinemenu_ui::load(g_root, g_cmFont, g_cmBg) ? 1 : -1;
        LOG("MPVR_CINEMENU_UI_DEV41: menu font from x_english.ras: %s (%.0f ms)",g_cmUi>0?"ok":"FAILED",0.0);
        { int mpvr_game_language(); const int gl = mpvr_game_language(); static const char* const kRas1448[7] = {nullptr, "x_french.ras", "x_spanish.ras", "x_italian.ras", "x_russian.ras", nullptr, "x_german.ras"};
          if (g_cmUi > 0 && gl >= 1 && gl <= 6 && kRas1448[gl]) { const bool ok = cinemenu_ui::load_lang_font(g_root, kRas1448[gl], g_cmFont);
              LOG("MPVR_MENU_FONT_DEV1448: menu font from %s (game language %d): %s", kRas1448[gl], gl, ok ? "ok, the language's letters" : "not there, English font kept"); }
          else if (g_cmUi > 0 && gl == 0 && mpvr_lang_slot1451()) { char rp[96]; snprintf(rp, sizeof rp, "localization/%s/x_english.ras", mpvr_lang_slot1451()); const bool ok = cinemenu_ui::load_lang_font(g_root, rp, g_cmFont);   /* MPVR_CZ_INSTALLER_DEV1451: the Czech letters */
              LOG("MPVR_MENU_FONT_DEV1448: menu font from %s (English slot): %s", rp, ok ? "ok, the language's letters" : "not there, English font kept"); }
          else LOG("MPVR_MENU_FONT_DEV1448: game language %d: English menu font", gl); }
    }
    if (g_cmUi < 0) { cinemenu_to_classic("menu font not found"); return false; }
    const bool available=cinemenu_bridge::snapshot(&g_cmNativePage);
    const int originalCount=available?g_cmNativePage.count:0;
    const bool extraVr0=available&&g_cmNativePage.root,extraVr=extraVr0&&g_classic936;   /* MPVR_REL_NO_VRMENU_1100: no VR OPTIONS row */
    g_cmN=originalCount+(extraVr?1:0);
    if (g_cmPageIdentity!=g_cmNativePage.identity) {g_cmPageIdentity=g_cmNativePage.identity;g_cmSel=0;g_cmKey.clear();}
    if(g_cmSel>=g_cmN)g_cmSel=g_cmN?g_cmN-1:0;
    auto resumeRow=[&](int i){return (g_cmPlayed||next1339()>=0)&&g_cmNativePage.root&&i>=0&&i<originalCount&&g_cmNativePage.rows[i].label&&strcasestr(g_cmNativePage.rows[i].label,"resume");};   // DEV579
    auto enabled=[&](int i){return i==originalCount&&extraVr?true:i>=0&&i<originalCount&&(resumeRow(i)?next1339()>=0:g_cmNativePage.rows[i].enabled);   /* MPVR_CHAPTER_BOOK_DEV1427: never resume / next chapter here */};
    // The native menu runs only as a source of rows/actions. Its picture is cleared below.
    g_swallowButtons=0xffffffffu;
    g_cmPointHand=-1;
    cinemenu_rig::r.panelCrop=available&&g_cmNativePage.root?300.f:240.f;
    if(cinemenu_rig::r.panelDocked)cinemenu_rig::anchor_panel();
    static bool introGuard;
    const bool introHidden=nightmare_title::menu_alpha()<0.999f;
    if(introHidden)introGuard=true;
    if(g_cineMenuOn&&!g_panelOpen&&g_cmN&&!introHidden&&!g_flashbackOn&&!g_bookHeld&&!g_creditsOn) {   // MPVR_FLASHBACK_PLAY_DEV60: nothing chosen unseen
        HostInput in;host_get_input(&in);
        if(g_dev&&g_inject.active){in.buttons|=g_inject.buttons;for(int i=0;i<4;i++)if(fabsf(g_inject.axes[i])>fabsf(in.axes[i]))in.axes[i]=g_inject.axes[i];}
        static bool armed,sideArmed,aPrev=true,bPrev=true,trigPrev[2]={true,true};
        static int grace;
        if(introGuard){grace=10;introGuard=false;}
        static double lastT;
        const double tn=now_s(); const float dt=lastT>0?(float)fmin(0.1,tn-lastT):0.f; lastT=tn;
        if(grace>0){--grace;aPrev=bPrev=true;trigPrev[0]=trigPrev[1]=true;}
        // MPVR_CINEMENU_ENV_DEV52: a hand pointed at the panel chooses a row (the right hand first); the sticks then work the menu as before.
        // Pointing elsewhere, the left stick walks and the right stick turns, in the menu environment only.
        float pu=0,pv=0;
        for(int hnd:{1,0})if(::g_fireMenu1196>0.95f/* MPVR_FIRE_MENU_HIDE_1196: the hidden menu cannot be pointed at; walking and turning go on (1197) */&&cinemenu_rig::panel_hit(sf.hand[hnd],&pu,&pv,g_cmPointHit)){g_cmPointHand=hnd;break;}
        if(g_cmPointHand>=0){
            const int row=cinemenu_ui::row_at(g_cmCount,g_cmHeading,g_cmCreditShown,cinemenu_rig::panel_image_y(pv));
            if(row>=0&&g_cmFirst+row<g_cmN&&enabled(g_cmFirst+row)&&g_cmSel!=g_cmFirst+row){g_cmSel=g_cmFirst+row;host_haptic(10);}
            float ly=fabsf(in.axes[1])>=fabsf(in.axes[3])?in.axes[1]:in.axes[3];   // DEV343: either stick again
            float lx=fabsf(in.axes[0])>=fabsf(in.axes[2])?in.axes[0]:in.axes[2];
            (void)ly;   // MPVR_MENU_POINTER_09542: rows are chosen by pointing only, never by a stick up / down
            if(fabsf(ly)<.3f&&!(in.buttons&0x300))armed=true;
            if(sideArmed&&fabsf(lx)>.6f&&g_cmSel<originalCount){sideArmed=false;cinemenu_bridge::request(g_cmNativePage,g_cmSel,lx<0?cinemenu_bridge::Left:cinemenu_bridge::Right);}
            if(fabsf(lx)<.3f)sideArmed=true;
            // DEV580: pointing at the panel keeps the crouch (R3 alone changes it)
            cinemenu_rig::update(sf,dt,0,0,0,true,sf.hand[0],g_snapDeg,g_turnSpeed,cinemenu_scene::walk_now);   // (keeps the floor and the panel)
        } else {
            armed=sideArmed=false;
            { static bool lDown, lR3; static double lT; bool armory_calib_active(); bool am_grab_edit_active(); bool armory_fh_edit_on(); const double tn = now_s(); HostInput li{}; host_get_input(&li);   /* MPVR_L3_JUMP_DEV1487: the house jump = a short left stick click */
              if (li.recenter && !lDown) { lDown = true; lT = tn; lR3 = false; } if (lDown && (li.buttons & 0x20u)) lR3 = true;
              if (!li.recenter && lDown) { lDown = false; if (!lR3 && tn - lT < 0.35 && !g_ieOn && !armory_calib_active() && !am_grab_edit_active() && !armory_fh_edit_on()) cinemenu_rig::r.hopReq = true; } }
            { static bool r3Prev, crouchOn; bool armory_calib_active(); bool am_grab_edit_active(); bool holster_discman_r3(); const bool r3=(in.buttons&0x20u)!=0&&!in.recenter&&!g_ieOn&&!armory_calib_active()&&!am_grab_edit_active()&&!holster_discman_r3();   /* DEV512, DEV1006 */ { static int gen1341=-1; if(gen1341!=cinemenu_rig::s_placeGen){gen1341=cinemenu_rig::s_placeGen;crouchOn=false;r3Prev=true;} } /* MPVR_HOUSE_STANDS_1341 */ if(r3&&!r3Prev){crouchOn=!crouchOn;LOG("MPVR_MENU_CROUCH_DEV261: crouch %s",crouchOn?"ON":"OFF");} r3Prev=r3; cinemenu_rig::r.crouchIn=crouchOn?1.f:0.f; }   // DEV261: R3 toggles
            { bool armory_stick_busy(); bool armory_fh_edit_on(); const float turnX=g_snapDeg<-0.5f||g_ieOn||armory_stick_busy()||armory_fh_edit_on()||g_lighterStickBusy?0.f:in.axes[2];   /* MPVR_TURN_OFF_1204 */   // MPVR_PLACE_HAND_DEV383: placing an armory object: the right stick turns the object, not the player
            bool armory_calib_active(); const bool calW=g_ieOn||armory_calib_active()||armory_fh_edit_on();   // DEV390: calibrating a weapon: the left stick moves the weapon, not the player
            int holster_dm_stick1267(bool*); bool dmY1267; const bool dmL1267=holster_dm_stick1267(&dmY1267)==0;   /* MPVR_DISCMAN_HAND_1267 */
            if(cinemenu_rig::update(sf,dt,(calW||g_loco1120<0.5f||dmL1267)?0.f:in.axes[0],(calW||g_loco1120<0.5f||(dmL1267&&dmY1267))?0.f:in.axes[1],turnX,g_moveHead>0.5f,sf.hand[0],g_snapDeg,g_turnSpeed,cinemenu_scene::walk_now))g_blinkFrames=3; }
            if(fabsf(in.axes[1])<.3f&&fabsf(in.axes[3])<.3f&&!(in.buttons&0x300))armed=true;
            if(fabsf(in.axes[0])<.3f&&fabsf(in.axes[2])<.3f)sideArmed=true;
        }
        bool a=in.buttons&1,b=in.buttons&2;
        bool trig=false;
        for(int hnd=0;hnd<2;hnd++){const bool tv=trigger_value(hnd?5:4)>0.6f;if(tv&&!trigPrev[hnd]&&hnd==g_cmPointHand)trig=true;trigPrev[hnd]=tv;}
        if(b&&!bPrev&&originalCount&&g_cmPointHand>=0&&!(g_cmPlayed&&g_cmNativePage.root))cinemenu_bridge::request(g_cmNativePage,0,cinemenu_bridge::Back);   // MPVR_MENU_POINT_DEV389: only pointing at the panel
        { const double tb = now_s() - ::g_reloadBack1294;   /* MPVR_DEATH_LOAD_1294: the death reload was sent in the main menu: close the house menu like the menu button */
          if (tb > 0.5 && tb < 8.0 && grace <= 0 && g_cmNativePage.root && originalCount) { ::g_reloadBack1294 = -99.0; cinemenu_bridge::request(g_cmNativePage, 0, cinemenu_bridge::Back); LOG("MPVR_DEATH_LOAD_1294: the death reload sent: the house menu closes by itself (%.1f s)", tb); } }
        if (now_s() - ::g_bookBack1296 < 1.0 && grace <= 0 && g_cmPlayed && !g_cmChapterDone && g_cmNativePage.root && originalCount) { ::g_bookBack1296 = -99.0; cinemenu_bridge::request(g_cmNativePage, 0, cinemenu_bridge::Back); LOG("MPVR_BOOK_LSR_1296: RESUME: back to the game"); }
        {   // MPVR_PAUSE_TOGGLE_0900: the menu button closes the pause menu it opened (the first page's Back, as B), after it was let go
            static bool mArmed; static double mSeen;
            const bool m=(in.buttons&0x10u)!=0;
            if(tn-mSeen>0.25)mArmed=false;   // the menu (re)appeared: the press that opened it must be let go first
            mSeen=tn;
            if(!m)mArmed=true;
            else if(mArmed&&grace<=0&&g_cmPlayed&&!g_cmChapterDone&&g_cmNativePage.root&&originalCount){
                mArmed=false;g_swallowButtons|=0x10u;   // hidden from the game until let go
                cinemenu_bridge::request(g_cmNativePage,0,cinemenu_bridge::Back);
                LOG("MPVR_PAUSE_TOGGLE_0900: menu button -> back to the game");
            }
        }
        if(((a&&!aPrev&&g_cmPointHand>=0)||trig)&&enabled(g_cmSel)) {   // DEV389: A only pointing at the panel
            if(extraVr&&g_cmSel==originalCount){options_open();grace=10;}
            else if(resumeRow(g_cmSel))next1339_go("the fireplace");
            else { cinemenu_bridge::request(g_cmNativePage,g_cmSel,cinemenu_bridge::Select); }
            host_haptic(30);
        }
        aPrev=a;bPrev=b;
    }
    if(!g_cmTex){
        glGenTextures(1,&g_cmTex);glBindTexture(GL_TEXTURE_2D,g_cmTex);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,cinemenu_ui::kPanelW,cinemenu_ui::kPanelH,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        glGenFramebuffers(1,&g_cmFb);glBindFramebuffer(GL_FRAMEBUFFER,g_cmFb);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,g_cmTex,0);
    }
    // Scroll in windows; every original row remains reachable, including long load/save lists.
    const int pageSize=extraVr0&&g_cmN<=12?12:8;
    const int first=(g_cmSel/pageSize)*pageSize;
    const char* labels[16];bool states[16];int count=0;
    const int rowStart=first==0&&g_cmN>1&&resumeRow(0)?1:first;if(rowStart==1&&g_cmSel==0)g_cmSel=1;   // DEV580: in a pause the first row (RESUME) is not shown: the menu button resumes
    for(int i=rowStart;i<g_cmN&&count<pageSize;i++){labels[count]=resumeRow(i)?(next1339()>=0?"RESUME: NEXT CHAPTER":"RESUME: MENU BUTTON"):i<originalCount?g_cmNativePage.rows[i].label:"VR OPTIONS";states[count]=enabled(i);++count;}
    if(!count){labels[0]="LOADING MENU...";states[0]=false;count=1;}
    g_cmFirst=rowStart;g_cmCount=count;
    std::string key=std::to_string(g_cmNativePage.identity)+"|"+std::to_string(g_cmSel)+"|"+std::to_string(cinemenu_house::s_env*2+(cinemenu_house::s_state>0));
    for(int i=0;i<count;i++){key+='|';key+=labels[i];key+=states[i]?"1":"0";}
    if(key!=g_cmKey){
        g_cmKey=key;
        const char* heading=available&&!g_cmNativePage.root?g_cmNativePage.heading:nullptr;
        if(available&&g_cmNativePage.credits)heading="CREDITS";
        g_cmHeading=heading!=nullptr;g_cmCreditShown=available&&g_cmNativePage.credits&&cinemenu_ui::credits(g_root);
        std::vector<uint8_t> px;
        cinemenu_ui::render_panel(*g_cmFont,*g_cmBg,g_cmSel-rowStart,labels,count,heading,
            cinemenu_house::s_state>0&&cinemenu_house::s_env==0?"HOUSE: MAX PAYNE HOUSE MAP REMAKE BY NEO_MINIGAN, CC BY 4.0":
            cinemenu_house::s_state>0&&cinemenu_house::s_env==2?"SKYLINE: CITY AT NIGHT LOW POLY SKYSCRAPERS (SKETCHFAB)":cinemenu_house::s_state>0&&cinemenu_house::s_env==3?"CITY: LOW-POLY CITY NIGHT BY SMOOTH998 (SKETCHFAB)":nullptr,&px,states,
            available&&g_cmNativePage.credits?cinemenu_ui::credits(g_root):nullptr,cinemenu_rig::r.panelDocked);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ALIGNMENT,4);glBindTexture(GL_TEXTURE_2D,g_cmTex);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,cinemenu_ui::kPanelW,cinemenu_ui::kPanelH,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    }
    // MPVR_CINEMENU_ENV_DEV52: the panel is a fixed place in the 3D scene (cinemenu_draw_actors); the screen picture only has to stay clear
    glDisable(GL_SCISSOR_TEST);glDisable(0x8DB9);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glBindFramebuffer(GL_FRAMEBUFFER,g_fbo);glClearColor(0,0,0,0);real_glClear_fwd(GL_COLOR_BUFFER_BIT);
    return true;
}

// DEV51: reuse existing tracked hands/Discman assets and the menu scene's projection/depth.
// MPVR_CINEMENU_ENV_DEV52: the menu panel in the scene (premultiplied picture, always on top), the pointer ray from the hand that points.
static GLuint g_cqProg,g_cqVao,g_cqVbo,g_clProg,g_clVao,g_clVbo;static GLint g_cqVP,g_cqC,g_cqR,g_cqU,g_cqT,g_cqAlpha,g_cqVMax,g_cqBacking,g_clVP,g_clCol;
static GLuint cq_program(const char* vs,const char* fs){GLuint v=glCreateShader(GL_VERTEX_SHADER),f=glCreateShader(GL_FRAGMENT_SHADER);glShaderSource(v,1,&vs,nullptr);glCompileShader(v);glShaderSource(f,1,&fs,nullptr);glCompileShader(f);
    GLuint p=glCreateProgram();glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);glDeleteShader(v);glDeleteShader(f);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){LOG("MPVR_CINEMENU_ENV_DEV52: panel shader failed");glDeleteProgram(p);return 0;}return p;}
static void cinemenu_draw_panel(const HostStereoFrame& sf,int eye,const float* vpScene){
    const float fade=nightmare_title::menu_alpha()*::g_fireMenu1196;   /* MPVR_FIRE_MENU_HIDE_1196 */
    if(fade<=0.f&&::g_bookPtH1297<0)return;   /* MPVR_BOOK_POINTER_1297: the book line needs the programs */
    if(!g_cqProg){
        g_cqProg=cq_program("#version 300 es\nlayout(location=0) in vec2 aC; uniform mat4 uVP; uniform vec3 uC,uR,uU; out vec2 vT;\nvoid main(){ vT=aC+0.5; gl_Position=uVP*vec4(uC+uR*aC.x+uU*aC.y,1.0); }",
            "#version 300 es\nprecision mediump float; in vec2 vT; uniform sampler2D uT; uniform float uAlpha,uVMax,uBacking; out vec4 o; void main(){ vec4 c=texture(uT,vec2(vT.x,vT.y*uVMax)); float edge=min(min(vT.x,1.0-vT.x),min(vT.y,1.0-vT.y)); float back=smoothstep(0.0,0.025,edge)*0.76*uBacking; c.a+=back*(1.0-c.a); o=c*uAlpha; }");
        g_clProg=cq_program("#version 300 es\nlayout(location=0) in vec3 aP; uniform mat4 uVP; void main(){ gl_Position=uVP*vec4(aP,1.0); }",
            "#version 300 es\nprecision mediump float; uniform vec4 uCol; out vec4 o; void main(){ o=uCol; }");
        if(!g_cqProg||!g_clProg)return;
        g_cqVP=glGetUniformLocation(g_cqProg,"uVP");g_cqC=glGetUniformLocation(g_cqProg,"uC");g_cqR=glGetUniformLocation(g_cqProg,"uR");g_cqU=glGetUniformLocation(g_cqProg,"uU");g_cqT=glGetUniformLocation(g_cqProg,"uT");g_cqAlpha=glGetUniformLocation(g_cqProg,"uAlpha");g_cqVMax=glGetUniformLocation(g_cqProg,"uVMax");g_cqBacking=glGetUniformLocation(g_cqProg,"uBacking");
        g_clVP=glGetUniformLocation(g_clProg,"uVP");g_clCol=glGetUniformLocation(g_clProg,"uCol");
        static const float quad[]={-.5f,-.5f, .5f,-.5f, .5f,.5f, -.5f,-.5f, .5f,.5f, -.5f,.5f};
        glGenVertexArrays(1,&g_cqVao);glBindVertexArray(g_cqVao);glGenBuffers(1,&g_cqVbo);glBindBuffer(GL_ARRAY_BUFFER,g_cqVbo);glBufferData(GL_ARRAY_BUFFER,sizeof quad,quad,GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,8,(void*)0);
        glGenVertexArrays(1,&g_clVao);glBindVertexArray(g_clVao);glGenBuffers(1,&g_clVbo);glBindBuffer(GL_ARRAY_BUFFER,g_clVbo);glBufferData(GL_ARRAY_BUFFER,6*3*4,nullptr,GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,12,(void*)0);glBindVertexArray(0);
    }
    if(fade<=0.f)return;
    if(!g_cmTex||!cinemenu_rig::r.panelPlaced)return;
    const auto& R=cinemenu_rig::r;
    const float c=cosf(R.panelYaw),s2=sinf(R.panelYaw);
    const float rv[3]={c*cinemenu_rig::panel_width(),0,-s2*cinemenu_rig::panel_width()},uv[3]={0,cinemenu_rig::panel_height(),0};
    glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(g_cqProg);glUniformMatrix4fv(g_cqVP,1,GL_FALSE,vpScene);glUniform3fv(g_cqC,1,R.panel);glUniform3fv(g_cqR,1,rv);glUniform3fv(g_cqU,1,uv);glUniform1i(g_cqT,0);glUniform1f(g_cqAlpha,fade);glUniform1f(g_cqBacking,0.f);   /* MPVR_MENU_VISUAL_09559: no backing */glUniform1f(g_cqVMax,R.panelDocked?(815.f-R.panelCrop)/815.f:1.f);
    glActiveTexture(GL_TEXTURE0);glBindSampler(0,0);glBindTexture(GL_TEXTURE_2D,g_cmTex);glBindVertexArray(g_cqVao);glDrawArrays(GL_TRIANGLES,0,6);
    // the pointer: from the pointing hand to the panel, or a short faint ray from the right hand
    int hnd=g_cmPointHand>=0?g_cmPointHand:1;
    const HostHand& hh=sf.hand[hnd];
    { static int w1198=-1; const int n1198=g_cmPointHand>=0?1:0; if(n1198!=w1198){ static int c; w1198=n1198; if(c++<40)LOG("MPVR_MENU_LINE_AIMED_1198: the menu's line %s",n1198?"shown: a hand points at the menu":"hidden: no hand points at the menu"); } }
    if(g_cmPointHand>=0&&hh.valid&&!g_panelOpen&&fade>=0.999f){   /* MPVR_MENU_LINE_AIMED_1198: no idle ray from the right hand */
        const float* q=hh.quat;const float fw[3]={-(2*(q[0]*q[2]+q[1]*q[3])),-(2*(q[1]*q[2]-q[0]*q[3])),-(1-2*(q[0]*q[0]+q[1]*q[1]))};
        float B[3];for(int k=0;k<3;k++)B[k]=g_cmPointHand>=0?g_cmPointHit[k]:hh.pos[k]+fw[k]*0.6f;
        const float* E=sf.eye[eye].pos;float d[3]={B[0]-hh.pos[0],B[1]-hh.pos[1],B[2]-hh.pos[2]},e2[3]={E[0]-hh.pos[0],E[1]-hh.pos[1],E[2]-hh.pos[2]};
        float sd[3]={d[1]*e2[2]-d[2]*e2[1],d[2]*e2[0]-d[0]*e2[2],d[0]*e2[1]-d[1]*e2[0]};const float l=sqrtf(sd[0]*sd[0]+sd[1]*sd[1]+sd[2]*sd[2]);
        if(l>1e-6f){
            for(int k=0;k<3;k++)sd[k]*=0.0025f/l;
            const float v[18]={hh.pos[0]-sd[0],hh.pos[1]-sd[1],hh.pos[2]-sd[2], B[0]-sd[0],B[1]-sd[1],B[2]-sd[2], B[0]+sd[0],B[1]+sd[1],B[2]+sd[2],
                               hh.pos[0]-sd[0],hh.pos[1]-sd[1],hh.pos[2]-sd[2], B[0]+sd[0],B[1]+sd[1],B[2]+sd[2], hh.pos[0]+sd[0],hh.pos[1]+sd[1],hh.pos[2]+sd[2]};
            float ev[16];cinemenu_scene::eye_matrix(sf.eye[eye],ev);
            glUseProgram(g_clProg);glUniformMatrix4fv(g_clVP,1,GL_FALSE,ev);
            if(g_cmPointHand>=0)glUniform4f(g_clCol,0.55f,0.08f,0.05f,0.75f);else glUniform4f(g_clCol,0.25f,0.25f,0.25f,0.35f);
            glBindVertexArray(g_clVao);glBindBuffer(GL_ARRAY_BUFFER,g_clVbo);glBufferSubData(GL_ARRAY_BUFFER,0,sizeof v,v);glDrawArrays(GL_TRIANGLES,0,6);
        }
    }
    glBindVertexArray(0);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
}
#include "painkillers.h"   // MPVR_PROPS_DEV56
#include "chapvid.h"   // MPVR_CHAPVIDEO_DEV256
void armory_mission_start();   // DEV344 (armory.h)
#include "menu_books.h"   // MPVR_BOOKS_DEV246
#include "menu_i18n.h"   /* MPVR_POSTER_DEV1598 */
#include "armory.h"   // DEV344
#include "endcredits.h"   // DEV305
#ifdef MPVR_DEV_PACKAGE
#include "wardrobe1594.h"   /* MPVR_OUTFITS_DEV1594 */
#include "lamp1193.h"   /* MPVR_HOUSE_LAMP_1193 */
#include "tv1338.h"   /* MPVR_TV_1338 */
#include "belt1342.h"   /* MPVR_BELT_1342 */
#include "rec_badge.h"   // DEV308
static void rec_badge_frame(const HostStereoFrame& sf) { rec_badge::frame(sf); }
#else
static void rec_badge_draw(const HostStereoEye&) {}
static void rec_badge_frame(const HostStereoFrame&) {}
#endif
static void painkiller_bottle_draw(const HostStereoEye& eye, float depthA, float depthB) {   // MPVR_PAINKILLER_0900
    float m[16];
    if (holster_painkiller_pose(m)) painkillers::draw_bottle(eye, m, depthA, depthB);
    else { bool holster_active1606(); if (holster_active1606()) painkillers::draw_bottle(eye, nullptr, depthA, depthB); }   /* MPVR_FREE_PASS_DEV1606 */
}
bool settings_q2perf1397();
int g_q2ab1412 = 0; double g_q2abT1412 = -1.0;   /* MPVR_Q2_AB_DEV1412 */
bool q2ab_skip1412(int ph) { return g_q2ab1412 == ph && now_s() - g_q2abT1412 < 0.5; }
static void q2ab_tick1412() { static const char* const nm[4] = {"NORMAL", "NO LYING WEAPONS", "NO HOUSE", "NO OBJECTS (table, rack, cabinet, lying weapons)"};
    static double t0 = -1.0, last = 0.0, sum[4]; static int n[4], slow[4]; const double t = now_s(); if (t0 < 0.0) { t0 = t; last = t; }
    const double dt = t - last; last = t; g_q2abT1412 = t; const int ph = 0;   /* MPVR_Q2_HOUSE_DEV1413: the A/B phases off (measured) */ const int c = g_q2ab1412;
    if (dt > 0.0 && dt < 0.5) { sum[c] += dt; n[c]++; if (dt > 1.5 / 72.0) slow[c]++; }
    if (ph != c) { LOG("MPVR_Q2_AB_DEV1412: phase %s ended: %.2f ms/frame avg (%.1f fps), %d frames, %d over 20.8 ms; now: %s", nm[c], n[c] ? sum[c] / n[c] * 1000.0 : 0.0, n[c] && sum[c] > 0 ? n[c] / sum[c] : 0.0, n[c], slow[c], nm[ph]); sum[c] = 0.0; n[c] = slow[c] = 0; g_q2ab1412 = ph; } }
// DEV805: the optic in the house: only the house in the lens
/* MPVR_GL_TRACE_DEV1520: which drawing the GL driver was in when it fell */
#include <signal.h>
static const char* volatile s_glTag1520 = "none"; static const char* volatile s_glPrev1520 = "none"; static volatile int s_glEye1520 = -1; static volatile unsigned s_glFr1520; static struct sigaction s_glOld1520; static bool s_glHk1520;
static void gl_sig1520(int sig, siginfo_t* si, void* uc) { char b[256]; snprintf(b, sizeof b, "MPVR_GL_TRACE_DEV1520: CRASH IN '%s' (eye %d, frame %u), the drawing before it: '%s', fault addr %p", s_glTag1520, s_glEye1520, s_glFr1520, s_glPrev1520, si ? si->si_addr : nullptr);
    __android_log_write(ANDROID_LOG_FATAL, "MPVR", b); sigaction(SIGSEGV, &s_glOld1520, nullptr); (void)sig; (void)uc; }
extern "C" void gltag1520(const char* tag, int eye) { if (!s_glHk1520) { s_glHk1520 = true; struct sigaction a; memset(&a, 0, sizeof a); a.sa_sigaction = gl_sig1520; a.sa_flags = SA_SIGINFO | SA_ONSTACK; sigaction(SIGSEGV, &a, &s_glOld1520); LOG("MPVR_GL_TRACE_DEV1520: the GL trace is on (each house section flushed, the crash names it)"); }
    glFlush(); s_glPrev1520 = s_glTag1520; s_glTag1520 = tag; if (eye >= 0) s_glEye1520 = eye; s_glFr1520++; }
namespace gpt1188 { enum { kN = 8, kF = 4 }; static const char* const kName[kN] = {"house", "scope", "panel", "props", "armory", "hands", "objects", "after"};
static GLuint q[kF][kN][2]; static bool used[kF][kN][2], ok; static int fr, cur = -1; static double acc[kN], last; static int nfr; static double c0, cacc[kN], clast; static int cfr;   /* MPVR_CPU_SPLIT_DEV1488 */
static void begin(int k, int eye) { if (eye < 0 || eye > 1 || cur >= 0) return; ::gltag1520(kName[k], eye); c0 = now_s(); if (!ok) { glGenQueries(kF * kN * 2, &q[0][0][0]); ok = true; } const int f = fr % kF; glBeginQuery(0x88BF, q[f][k][eye]); used[f][k][eye] = true; cur = k; }
static void end() { if (cur < 0) return; ::gltag1520("between sections", -1); glEndQuery(0x88BF); cacc[cur] += now_s() - c0; cur = -1; }
static void frame() { if (!ok) return; fr++; cfr++;
    { const double tc = now_s(); if (clast <= 0.0) clast = tc; if (tc - clast > 5.0 && cfr > 0) { double tt = 0; for (int k = 0; k < kN; k++) tt += cacc[k];
        LOG("MPVR_CPU_SPLIT_DEV1488: CPU ms/frame (both eyes): house %.2f scope %.2f panel %.2f props %.2f armory(before loop) %.2f hands %.2f objects(loop) %.2f after %.2f | in the drawing %.2f of the frame %.2f", cacc[0] * 1000.0 / cfr, cacc[1] * 1000.0 / cfr, cacc[2] * 1000.0 / cfr, cacc[3] * 1000.0 / cfr, cacc[4] * 1000.0 / cfr, cacc[5] * 1000.0 / cfr, cacc[6] * 1000.0 / cfr, cacc[7] * 1000.0 / cfr, tt * 1000.0 / cfr, (tc - clast) * 1000.0 / cfr);
        for (int k = 0; k < kN; k++) cacc[k] = 0.0; cfr = 0; clast = tc; } } const int f = fr % kF; double s[kN] = {0}; bool any = false;   /* the slot reused now was written 4 frames ago */
    for (int k = 0; k < kN; k++) for (int e = 0; e < 2; e++) if (used[f][k][e]) { GLuint av = 0; glGetQueryObjectuiv(q[f][k][e], GL_QUERY_RESULT_AVAILABLE, &av); if (av) { GLuint ns = 0; glGetQueryObjectuiv(q[f][k][e], GL_QUERY_RESULT, &ns); s[k] += ns * 1e-6; any = true; } used[f][k][e] = false; }
    if (any) { for (int k = 0; k < kN; k++) acc[k] += s[k]; nfr++; }
    const double t = now_s(); if (t - last > 5.0 && nfr > 0) { double tot = 0; for (int k = 0; k < kN; k++) tot += acc[k];
        const long long vx = ::armory_vtx_take1189(); LOG("MPVR_PERF_MENU_GPU_DEV1188 MPVR_GPU_SPLIT_DEV1336 MPVR_HOUSE_GPU_DEV1340: GPU ms/frame (both eyes): house %.2f scope %.2f panel %.2f props %.2f armory(before loop) %.2f objects(loop: rack, table, lying + held weapons) %.2f after(mags, shells, flash) %.2f hands %.2f | total %.2f (%d frames) | armory %lld vertices/frame", acc[0] / nfr, acc[1] / nfr, acc[2] / nfr, acc[3] / nfr, acc[4] / nfr, acc[6] / nfr, acc[7] / nfr, acc[5] / nfr, tot / nfr, nfr, vx / (nfr > 0 ? nfr : 1));
        for (int k = 0; k < kN; k++) acc[k] = 0; nfr = 0; last = t; } } }
void gpt_begin1340(int k, int eye) { gpt1188::begin(k, eye); } void gpt_end1340() { if (gpt1188::cur == 0) gpt1188::end(); }   /* MPVR_HOUSE_GPU_DEV1340 */
void gpt_switch1336(int from, int to, int eye) { if (gpt1188::cur != from) return; gpt1188::end(); gpt1188::begin(to, eye); }   /* MPVR_GPU_SPLIT_DEV1336 */
static void cinemenu_scope(const HostStereoFrame& sf,int eye,int w,int h){
    vr_scope::s_menu=true;
    if(!vr_scope::held_frame()){vr_scope::haveLens=false;return;}
    vr_scope::enabled=true;vr_scope::set_optic(sf.eye[0]);
    const float n=.05f,f=3000.f;vr_scope::s_menuDepth[0]=(f+n)/(f-n);vr_scope::s_menuDepth[1]=-2.f*f*n/(f-n);
    GLint prev;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&prev);
    const GLboolean cull=glIsEnabled(GL_CULL_FACE),blend=glIsEnabled(GL_BLEND);
    if(eye==0){
        vr_scope::imageReady=false;
        if(vr_scope::enabled&&(vr_scope::aligned(sf.eye[0])||vr_scope::aligned(sf.eye[1]))&&vr_scope::init(w,h)){   /* MPVR_SCOPE_TOUCH_1242 */
            float ev[16],vp[16],keep[16];cinemenu_scene::eye_matrix(vr_scope::opticEye,ev);
            for(int c=0;c<4;c++)for(int r=0;r<4;r++){float s=0;for(int k=0;k<4;k++)s+=ev[k*4+r]*cinemenu_scene::s_lastM[c*4+k];vp[c*4+r]=s;}
            memcpy(keep,cinemenu_house::s_vpLater,64);const double t=cinemenu_house::s_timeLater;
            glBindFramebuffer(GL_FRAMEBUFFER,vr_scope::fbo);glViewport(0,0,w,h);
            glDepthMask(GL_TRUE);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
            glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);gpt1188::begin(1,0);cinemenu_house::draw(vp,t);gpt1188::end();
            memcpy(cinemenu_house::s_vpLater,keep,64);vr_scope::imageReady=true;
        }
        glBindFramebuffer(GL_FRAMEBUFFER,prev);glViewport(0,0,w,h);
    }
    vr_scope::draw(sf.eye[eye],nullptr,w,h);
    glBindFramebuffer(GL_FRAMEBUFFER,prev);glViewport(0,0,w,h);
    if(cull)glEnable(GL_CULL_FACE);else glDisable(GL_CULL_FACE);if(blend)glEnable(GL_BLEND);else glDisable(GL_BLEND);
}
/* DEV1020: the secret level */
namespace mission_dev { void return_to_menu(); }
bool g_roscoeMode, g_roscoeWalk, g_roscoeArmed; extern float g_roscoeP[4], g_roscoeMir; extern float g_rsW2T[12]; static bool g_roscoeSeen1021; static void (*orig_set_level1020)(void*, const void*); static void hk_set_level1020(void* self, const void* m) { if (g_roscoeMode) { LOG("MPVR_ROSCOE_DEV1020: the level's end ignored"); return; } orig_set_level1020(self, m); }
static uintptr_t (*orig_fsm_a1022)(void*, void*, void*, void*, void*, void*); static uintptr_t hk_fsm_a1022(void* a, void* b, void* c, void* d, void* e, void* f) { if (g_roscoeMode) return 0; return orig_fsm_a1022(a, b, c, d, e, f); }
static uintptr_t (*orig_fsm_b1022)(void*, void*, void*, void*, void*, void*); static uintptr_t hk_fsm_b1022(void* a, void* b, void* c, void* d, void* e, void* f) { if (g_roscoeMode) return 0; return orig_fsm_b1022(a, b, c, d, e, f); }
static uintptr_t (*orig_trig1022)(void*, void*); static uintptr_t hk_trig1022(void* a, void* b) { if (g_roscoeMode) return 0; return orig_trig1022(a, b); }
static void roscoe_scripts_install() { void* p; int ok = 0; if ((p = dlsym(g_lib, "_ZN17X_LevelRuntimeFSM14handleMessagesERKNS_8MessagesERKSbIcSt6R_CTrISaIcEEfP11X_Character"))) ok += hook_trampoline(p, (void*)hk_fsm_a1022, (void**)&orig_fsm_a1022); if ((p = dlsym(g_lib, "_ZN17X_LevelRuntimeFSM14handleMessagesERKSt2rvIP9X_MessageEfPK23X_MessageLocalReceiversS8_"))) ok += hook_trampoline(p, (void*)hk_fsm_b1022, (void**)&orig_fsm_b1022); if ((p = dlsym(g_lib, "_ZN21X_LevelRuntimeTrigger8activateEP11X_Character"))) ok += hook_trampoline(p, (void*)hk_trig1022, (void**)&orig_trig1022); LOG("MPVR_ROSCOE_DEV1022: script hooks %d of 3", ok); }
static void roscoe_install() { roscoe_scripts_install(); void* p = dlsym(g_lib, "_ZN17MaxPayne_GameMode7receiveEPK37MaxPayne_GameModeMessage_SetGameLevel"); const bool ok = p && hook_symbol_size(g_libName, "_ZN17MaxPayne_GameMode7receiveEPK37MaxPayne_GameModeMessage_SetGameLevel") >= 32 && hook_trampoline(p, (void*)hk_set_level1020, (void**)&orig_set_level1020); LOG("MPVR_ROSCOE_DEV1020: level end hook %d", (int)ok); }
static const void* rs_level_exit() { static auto count = (int (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom19getRuntimeRoomCountEv"); static auto byIdx = (const void* (*)(const void*, int))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom25getRuntimeRoomByRoomIndexEi"); static auto getName = (const void* (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom7getNameEv"); static const void* key, *ex; const void* m = vr_max_room(); if (!m || !count || !byIdx || !getName) return nullptr; const void* k = *(const void* const*)((const uint8_t*)m + 8); if (k != key) { key = k; ex = nullptr; if (count(m) == 36) for (int i = 0; i < 36; i++) { const void* r = byIdx(m, i); const void* nm = r ? getName(r) : nullptr; const char* s = nm ? *(const char* const*)((const uint8_t*)nm + 8) : nullptr; if (s && !strcmp(s, "::exit")) { ex = r; LOG("MPVR_ROSCOE_DEV1019: this level has the street"); break; } } } return ex; }
static bool rs_out1026(const void* self) { if (!g_roscoeWalk || self != (const void*)player_now()) return false; const void* ex = rs_level_exit(); if (!ex) return false; const float* pp = (const float*)((const uint8_t*)self + 0x34 + 0x7c); const float a[3] = {pp[0], 24.f, pp[2]}, b[3] = {pp[0], -24.f, pp[2]}; return !vr_level_blocked(ex, a, b); }
static void rs_said1026(const char* w) { static double t; if (now_s() - t > 1.0) { t = now_s(); const float* pp = (const float*)((const uint8_t*)player_now() + 0x34 + 0x7c); LOG("MPVR_ROSCOE_DEV1026: %s ignored for Max past the level at %.1f %.1f %.1f", w, pp[0], pp[1], pp[2]); } }
bool roscoe_no_kill1027(const void* s) { if (rs_out1026(s)) { rs_said1026("kill"); return true; } return false; }
static uintptr_t (*orig_seth1026)(void*, float, int, bool); static uintptr_t hk_seth1026(void* s, float h, int d, bool b) { if (h <= 0.f && rs_out1026(s)) { rs_said1026("setHealth"); return 0; } return orig_seth1026(s, h, d, b); }
float rag1612_damage(const void* ch, float f); static uintptr_t (*orig_dmg1026)(void*, float, int); static uintptr_t hk_dmg1026(void* s, float f, int d) { if (rs_out1026(s)) { rs_said1026("causeDamage"); return 0; } return orig_dmg1026(s, rag1612_damage(s, f), d); }
static uintptr_t (*orig_dmg2_1026)(void*, float, int, void*, const void*); static uintptr_t hk_dmg2_1026(void* s, float f, int d, void* c, const void* w) { if (rs_out1026(s)) { rs_said1026("causeDamage 2"); return 0; } return orig_dmg2_1026(s, f, d, c, w); }
static void roscoe_life_install() { void* p; int ok = 0; if ((p = dlsym(g_lib, "_ZN11X_Character9setHealthEfNS_9DeathAnimEb"))) ok += hook_trampoline(p, (void*)hk_seth1026, (void**)&orig_seth1026); if ((p = dlsym(g_lib, "_ZN11X_Character11causeDamageEfNS_9DeathAnimE"))) ok += hook_trampoline(p, (void*)hk_dmg1026, (void**)&orig_dmg1026); if ((p = dlsym(g_lib, "_ZN11X_Character11causeDamageEfNS_9DeathAnimEPS_RKSt2rs"))) ok += hook_trampoline(p, (void*)hk_dmg2_1026, (void**)&orig_dmg2_1026); LOG("MPVR_ROSCOE_DEV1026: life hooks %d of 3", ok); }
static double g_secretHint1020;
static void roscoe_tick() { if (!g_roscoeMode) { g_roscoeWalk = false; return; } { const void* m = vr_max_room(); static const void* lk; if (m) { const void* k = *(const void* const*)((const uint8_t*)m + 8); if (k != lk) { lk = k; if (g_roscoeArmed) g_roscoeArmed = false; else { g_roscoeMode = false; g_roscoeWalk = false; LOG("MPVR_ROSCOE_DEV1024: another level: the secret mode ends"); return; } } } } const void* ex = rs_level_exit(); const uint8_t* pl = player_now(); if (!ex || !pl) return; g_roscoeSeen1021 = true; const double tn = now_s(); static const void* lastEx; static double t0, tTry; static int tries; static bool arrived; if (lastEx != ex) { lastEx = ex; t0 = tn; tTry = 0.0; tries = 0; arrived = false; }
    static auto setRoom = (void (*)(void*, const void*, const float*, const float*))dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase43setCurrentRoomWithoutUpdatingSecondaryRoomsEP18X_LevelRuntimeRoomRK17M_Vector3TemplateIfERK17M_Matrix3TemplateIfE");
    if (vr_max_room() != ex && tn - t0 > 1.0 && tn - t0 < 12.0 && tn - tTry > 1.0 && setRoom) { tTry = tn; tries++; float rot[9]; memcpy(rot, pl + 0x34 + 0x58, 36); static const float p[3] = {1.0f, -3.5f, 0.0f}; setRoom((void*)(pl + 0x34), ex, p, rot); LOG("MPVR_ROSCOE_DEV1020: Max put on the street (try %d)", tries); g_secretHint1020 = tn + 9.0; }
    if (vr_max_room() == ex && !arrived) { arrived = true; LOG("MPVR_ROSCOE_DEV1020: Max is on the street"); }
    HostInput in{}; host_get_input(&in); static double tx; const bool xy = (in.buttons & 12u) == 12u; if (!xy) tx = 0.0; else if (tx == 0.0) tx = tn; else if (tn - tx > 1.0) { tx = 0.0; host_haptic(60); g_roscoeMode = false; LOG("MPVR_ROSCOE_DEV1020: back to the menu"); mission_dev::return_to_menu(); return; }
    /* DEV1024: the whole map: the model's walk grid */
    if (vr_max_room() == ex && arrived && cinemenu_house::s_state > 0 && cinemenu_house::s_env == 4 && setRoom) { g_roscoeWalk = true; { static const void* fd; if (fd != pl) { fd = pl; static auto noFall = (void (*)(void*, bool))dlsym(g_lib, "_ZN11X_Character18setAllowFallDamageEb"); if (noFall) noFall((void*)pl, false); static auto thr = (void (*)(void*, float))dlsym(g_lib, "_ZN11X_Character27setFallingVelocityThresholdEf"); if (thr) thr((void*)pl, 1e9f); LOG("MPVR_ROSCOE_DEV1025: no falling on the street"); } }
        static float pos[3]; static const void* pk; if (pk != ex) { pk = ex; memcpy(pos, pl + 0x34 + 0x7c, 12); } static double tp; const float dt = tp > 0.0 ? fminf(0.05f, (float)(tn - tp)) : 0.f; tp = tn;
        static const float Cx = 26.0f, Cz = 41.3f, Cy = -1.6f; const float a = g_roscoeP[3] * 0.0174533f, cy = cosf(a), sy = sinf(a), mz = g_roscoeMir > 0.5f ? -1.f : 1.f; const float c0x = cy, c0z = -sy, c2x = sy * mz, c2z = cy * mz; float sceneY = -1.6f;
        auto floorAt = [&](float x, float z, float* gy) { const float dx = x - g_roscoeP[0], dz = z - g_roscoeP[2]; const float sx = Cx + c0x * dx + c0z * dz, sz = Cz + c2x * dx + c2z * dz; float y = sceneY; if (!cinemenu_house::floor_at(sx, sz, &y)) return false; sceneY = y; *gy = g_roscoeP[1] + (y - Cy) + 0.95f; return true; };
        const float lx = fabsf(in.axes[0]) > 0.15f ? in.axes[0] : 0.f, ly = fabsf(in.axes[1]) > 0.15f ? in.axes[1] : 0.f; float gy0; const bool on = floorAt(pos[0], pos[2], &gy0);
        if ((lx != 0.f || ly != 0.f) && dt > 0.f) { HostStereoFrame f{}; if (host_stereo_frame(&f)) { const float* q = f.eye[0].quat; float fx = -(2.f * (q[0] * q[2] + q[3] * q[1])), fz = -(1.f - 2.f * (q[0] * q[0] + q[1] * q[1])); const float l = sqrtf(fx * fx + fz * fz); if (l > 0.05f) { fx /= l; fz /= l; const float tx = fx * -ly + -fz * lx, tz = fz * -ly + fx * lx; float d[2]; for (int i = 0; i < 2; i++) { const float* c = g_rsW2T + (i == 0 ? 0 : 6); d[i] = tx * c[0] + tz * c[2]; } const float dl = sqrtf(d[0] * d[0] + d[1] * d[1]); const float mag = fminf(1.f, sqrtf(lx * lx + ly * ly)); if (dl > 1e-4f) { const float ax = d[0] / dl * 4.f * mag * dt, az = d[1] / dl * 4.f * mag * dt; float gy; if (!on || floorAt(pos[0] + ax, pos[2] + az, &gy)) { pos[0] += ax; pos[2] += az; } else if (floorAt(pos[0] + ax, pos[2], &gy)) pos[0] += ax; else if (floorAt(pos[0], pos[2] + az, &gy)) pos[2] += az; } } } }
        float gy; if (floorAt(pos[0], pos[2], &gy)) { const float st = 3.f * dt; pos[1] += fmaxf(-st, fminf(st, gy - pos[1])); } float rot[9]; memcpy(rot, pl + 0x34 + 0x58, 36); setRoom((void*)(pl + 0x34), ex, pos, rot); } else g_roscoeWalk = false;
    /* the engine's floor over the street's box, once: 1 m cells, a few columns a frame */
    static int fx = -1, fz; static FILE* ff; if (fx == -1 && vr_max_room() == ex) { char q[640]; snprintf(q, sizeof q, "%s/mpvr_roscoe_floor.txt", g_root); if (FILE* o = fopen(q, "r")) { fclose(o); fx = -3; } else { ff = fopen(q, "w"); fx = ff ? 0 : -3; fz = 0; } } if (fx >= 0 && ff && vr_max_room() == ex) for (int n = 0; n < 40 && fx >= 0; n++) { const float x = -47.f + fx, z = -56.f + fz; float a[3] = {x, 24.f, z}, b[3] = {x, -24.f, z}; if (vr_level_blocked(ex, a, b)) { float lo = a[1], hi = b[1]; for (int i = 0; i < 14; i++) { const float m[3] = {x, 0.5f * (lo + hi), z}; if (vr_level_blocked(ex, a, m)) hi = m[1]; else lo = m[1]; } fprintf(ff, "%.0f %.0f %.2f\n", x, z, hi); } if (++fz > 109) { fz = 0; if (++fx > 82) { fx = -3; fclose(ff); ff = nullptr; LOG("MPVR_ROSCOE_DEV1020: floor measured"); } } } }
/* DEV1019: Roscoe Street over the level */
extern float g_roscoeOn, g_roscoeP[4], g_roscoeMir; float g_rsW2T[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
static const void* rs_exit() { static auto getName = (const void* (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom7getNameEv"); if (!g_roscoeMode || !getName) return nullptr; const void* ex = rs_level_exit(); if (!ex) return nullptr; const void* nm = getName(vr_max_room()); const char* s = nm ? *(const char* const*)((const uint8_t*)nm + 8) : ""; return strcmp(s, "::exit") && strcmp(s, "::Exit07") && strcmp(s, "::stairway") ? nullptr : ex; }
static void roscoe_eye_begin() { const void* ex = rs_exit(); if (!ex) return; const int a = cinemenu_house::prepare(g_root, 4); if (a <= 0) return; static auto cnt = (int (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom18getStaticMeshCountEv"); static auto get = (void* (*)(const void*, int))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13getStaticMeshEi"); if (!cnt || !get) return; const int n = cnt(ex); for (int i = 0; i < n && i < 256; i++) game_hide_native_weapon(get(ex, i)); static bool once; if (!once) { once = true; LOG("MPVR_ROSCOE_DEV1019: %d static meshes of the street hidden", n); } }
static void rs_mul(const float* a, const float* b, float* o) { float t[16]; for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) { float s = 0.f; for (int k = 0; k < 4; k++) s += a[k * 4 + r] * b[c * 4 + k]; t[c * 4 + r] = s; } memcpy(o, t, 64); }
void roscoe_draw(const HostStereoEye& e, float depthA, float depthB) { const void* ex = rs_exit(); if (!ex || cinemenu_house::s_state <= 0 || cinemenu_house::s_env != 4) return; static auto findT = (int (*)(const void*, const void*, float*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE"); float F[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}; const void* m = vr_max_room(); if (m != ex && (!findT || !findT(ex, m, F))) return;
    const float x = e.quat[0], y = e.quat[1], z = e.quat[2], w = e.quat[3]; const float R[9] = {1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)}; float V[16] = {0}; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) V[j * 4 + i] = R[i * 3 + j]; for (int i = 0; i < 3; i++) V[12 + i] = -(V[i] * e.pos[0] + V[4 + i] * e.pos[1] + V[8 + i] * e.pos[2]); V[15] = 1.f;
    float P[16] = {0}; P[0] = 1.f / e.tanX; P[5] = 1.f / e.tanY; P[10] = -depthA; P[11] = -1.f; P[14] = depthB;
    float T[16] = {0}; for (int c = 0; c < 4; c++) { for (int k = 0; k < 3; k++) T[c * 4 + k] = g_rsW2T[c * 3 + k]; } T[15] = 1.f; float FM[16] = {0}; for (int c = 0; c < 4; c++) { for (int k = 0; k < 3; k++) FM[c * 4 + k] = F[c * 3 + k]; } FM[15] = 1.f;
    static const float Cm[3] = {26.0f, -1.6f, 41.3f}; const float a = g_roscoeP[3] * 0.0174533f, cy = cosf(a), sy = sinf(a), mz = g_roscoeMir > 0.5f ? -1.f : 1.f; float A[16] = {cy, 0, -sy, 0, 0, 1, 0, 0, sy * mz, 0, cy * mz, 0, 0, 0, 0, 1}; for (int k = 0; k < 3; k++) A[12 + k] = g_roscoeP[k] - (A[k] * Cm[0] + A[4 + k] * Cm[1] + A[8 + k] * Cm[2]);
    float vp[16]; rs_mul(P, V, vp); rs_mul(vp, T, vp); rs_mul(vp, FM, vp); rs_mul(vp, A, vp);
    GLint pProg, pVao, pAb, pEb, pTex, pAct, pSm, pDf, pBs, pBd; GLboolean pDm; glGetIntegerv(GL_CURRENT_PROGRAM, &pProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pAb); glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &pEb); glGetIntegerv(GL_ACTIVE_TEXTURE, &pAct); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex); glGetIntegerv(GL_SAMPLER_BINDING, &pSm); glGetIntegerv(GL_DEPTH_FUNC, &pDf); glGetBooleanv(GL_DEPTH_WRITEMASK, &pDm); glGetIntegerv(GL_BLEND_SRC_RGB, &pBs); glGetIntegerv(GL_BLEND_DST_RGB, &pBd); const GLboolean cull = glIsEnabled(GL_CULL_FACE), bl = glIsEnabled(GL_BLEND), dp = glIsEnabled(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); cinemenu_house::s_blendLater = false; cinemenu_house::s_z1024[0] = depthA < 1.f ? depthB / (1.f - depthA) : 0.f; cinemenu_house::s_z1024[1] = depthA; cinemenu_house::s_z1024[2] = depthB; { static bool lg; if (!lg) { lg = true; LOG("MPVR_ROSCOE_DEV1024: the game camera far %.1f (A %.5f B %.5f)", cinemenu_house::s_z1024[0], depthA, depthB); } } { static int ge = 0; gpt1188::begin(0, ge); ge ^= 1; } cinemenu_house::draw(vp, now_s()); gpt1188::end(); cinemenu_house::s_z1024[0] = 0.f;
    glUseProgram((GLuint)pProg); glBindVertexArray((GLuint)pVao); glBindBuffer(GL_ARRAY_BUFFER, (GLuint)pAb); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, (GLuint)pEb); glBindTexture(GL_TEXTURE_2D, (GLuint)pTex); glBindSampler(0, (GLuint)pSm); glActiveTexture((GLenum)pAct); glDepthFunc((GLenum)pDf); glDepthMask(pDm); glBlendFunc((GLenum)pBs, (GLenum)pBd); if (cull) glEnable(GL_CULL_FACE); if (bl) glEnable(GL_BLEND); else glDisable(GL_BLEND); if (!dp) glDisable(GL_DEPTH_TEST); }
/* DEV1005: the setup of the mode choice: both stick clicks. DEV1006: and in the city menu */
static double g_ieHint1009; static int g_iePage; static bool g_ieMenu; static float g_ie[11] = {12.f, 9.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f}; static bool g_ieLoaded;   /* width, distance, height; choice: x y z yaw; menu: x y z yaw */
static void ie_io(bool save) { char p[640]; snprintf(p, sizeof p, "%s/mpvr_choice.txt", g_root); if (!save) { g_ieLoaded = true; if (FILE* f = fopen(p, "r")) { for (int i = 0; i < 11; i++) { float v; if (fscanf(f, "%f", &v) != 1) break; g_ie[i] = v; } fclose(f); } return; } if (FILE* f = fopen(p, "w")) { for (int i = 0; i < 11; i++) fprintf(f, "%.3f ", g_ie[i]); fprintf(f, "\n"); fclose(f); } }
extern int g_secretEnv; static double g_secretHintEnd(); const char* intro_strip(char* l1, size_t n1, char* l2, size_t n2) { if ((g_secretEnv && now_s() < g_secretHintEnd()) || (g_roscoeMode && now_s() < g_secretHint1020)) { snprintf(l1, n1, "ROSCOE STREET"); snprintf(l2, n2, g_secretEnv == 5 ? "HOLD X + Y: BACK" : "HOLD X + Y: BACK TO THE MENU"); return "MAP: NEO_MINIGAN, CC BY 4.0"; } if (!g_ieOn) return nullptr; if (g_iePage == 0) { snprintf(l1, n1, "SCREEN: %.1f M WIDE, %.1f M AWAY, HEIGHT %.1f", g_ie[0], g_ie[1], g_ie[2]); snprintf(l2, n2, "L UP/DOWN: DISTANCE   R UP/DOWN: SIZE   R LEFT/RIGHT: HEIGHT"); } else { const float* v = g_ie + (g_ieMenu ? 7 : 3); snprintf(l1, n1, "WHERE YOU START: %.1f  %.1f  %.1f", v[0], v[1], v[2]); snprintf(l2, n2, "L: MOVE   R UP/DOWN: HEIGHT   R LEFT/RIGHT: TURN"); } if (g_ieMenu) return "BOTH STICKS: SAVE"; return g_iePage == 0 ? "A: WHERE YOU START   BOTH STICKS: SAVE" : "A: THE SCREEN   BOTH STICKS: SAVE"; }
static float ie_dz(float v) { return fabsf(v) < 0.2f ? 0.f : (v - (v > 0.f ? 0.2f : -0.2f)) / 0.8f; }
static void ie_player(float* v, const HostInput& in, float dt) { const float lx = ie_dz(in.axes[0]), ly = ie_dz(in.axes[1]), rx = ie_dz(in.axes[2]), ry = ie_dz(in.axes[3]), c = cosf(v[3]), s = sinf(v[3]); v[0] += (-ly * s + lx * c) * 6.f * dt; v[2] += (ly * c + lx * s) * 6.f * dt; v[1] -= ry * 3.f * dt; const float dY = rx * 0.7f * dt; v[3] += dY; cinemenu_rig::r.theta += dY; }
static void ie_tick() { if (!g_ieLoaded) { char q1011[640]; snprintf(q1011, sizeof q1011, "%s/mpvr_menu_city.bin", g_root); remove(q1011); snprintf(q1011, sizeof q1011, "%s/mpvr_menu_skyline.bin", g_root); remove(q1011); ie_io(false); host_panel_set(g_ie[0], g_ie[1], g_ie[2]); } HostInput in{}; host_get_input(&in); static bool pB, pA; static double tp; const double tn = now_s(); const float dt = tp > 0.0 ? fminf(0.05f, (float)(tn - tp)) : 0.f; tp = tn; const bool both = (in.buttons & 0x20u) != 0 && in.recenter, a = in.buttons & 1u; float* v = g_ie + 3; g_ieMenu = false;
    { static int gen = -1; if (gen != cinemenu_rig::s_placeGen) { gen = cinemenu_rig::s_placeGen; cinemenu_rig::r.theta += v[3]; cinemenu_rig::r.P[0] = v[0]; cinemenu_rig::r.P[1] = v[1]; cinemenu_rig::r.P[2] = v[2]; cinemenu_scene::s_cityY = v[1]; } }
    if (false && both && !pB) { g_ieOn = !g_ieOn; host_haptic(40); if (!g_ieOn) ie_io(true); else { v[0] = cinemenu_rig::r.P[0]; v[1] = cinemenu_rig::r.P[1]; v[2] = cinemenu_rig::r.P[2]; } LOG("MPVR_CHOICE_DEV1005: setup %s", g_ieOn ? "on" : "saved"); } pB = both; if (g_ieOn) { if (a && !pA) { g_iePage = 1 - g_iePage; host_haptic(25); }
        const float ly = ie_dz(in.axes[1]), rx = ie_dz(in.axes[2]), ry = ie_dz(in.axes[3]);
        if (g_iePage == 0) { if (ly != 0.f || ry != 0.f || rx != 0.f) { g_ie[1] = fmaxf(1.5f, fminf(40.f, g_ie[1] - ly * 5.f * dt)); g_ie[0] = fmaxf(2.2f, fminf(60.f, g_ie[0] - ry * 6.f * dt)); g_ie[2] = fmaxf(-20.f, fminf(20.f, g_ie[2] + rx * 2.f * dt)); host_panel_set(g_ie[0], g_ie[1], g_ie[2]); } }
        else { ie_player(v, in, dt); cinemenu_rig::r.P[0] = v[0]; cinemenu_rig::r.P[1] = v[1]; cinemenu_rig::r.P[2] = v[2]; cinemenu_scene::s_cityY = v[1]; } } pA = a; }
static void ie_menu_tick() { if (!g_ieLoaded) ie_io(false); HostInput in{}; host_get_input(&in); static bool pB; static double tp; const double tn = now_s(); const float dt = tp > 0.0 ? fminf(0.05f, (float)(tn - tp)) : 0.f; tp = tn; const bool both = (in.buttons & 0x20u) != 0 && in.recenter; float* v = g_ie + 7; auto& r = cinemenu_rig::r;
    { static int gen = -1; if (gen != cinemenu_rig::s_placeGen) { gen = cinemenu_rig::s_placeGen; r.theta += v[3]; r.P[0] = v[0]; r.P[1] = v[1]; r.P[2] = v[2]; cinemenu_scene::s_cityY = v[1]; r.panelPlaced = false; LOG("MPVR_CITY_DEV1006: the menu starts at %.1f %.1f %.1f", v[0], v[1], v[2]); } }
    if (both && !pB) { g_ieOn = !g_ieOn; g_ieMenu = true; g_iePage = 1; host_haptic(40); if (g_ieOn) { v[0] = r.P[0]; v[1] = r.P[1]; v[2] = r.P[2]; } else { ie_io(true); r.panelPlaced = false; LOG("MPVR_CITY_DEV1006: start place saved %.1f %.1f %.1f", v[0], v[1], v[2]); } } pB = both;
    if (g_ieOn) { ie_player(v, in, dt); r.P[0] = v[0]; r.P[1] = v[1]; r.P[2] = v[2]; cinemenu_scene::s_cityY = v[1]; } }
void intro_audio(const char* root, float rainG, float droneG, int thunder); void intro_audio_stop();
static void city_storm(bool on) { static bool was; static double fl = -100.0, nextF = 0.0, thAt = 0.0; if (!on) { if (was) { was = false; intro_audio_stop(); ::g_menuFlash = 0.f; } return; } const double tn = now_s(); if (!was) { was = true; nextF = tn + 5.0; thAt = 0.0; LOG("MPVR_CITY_DEV1006: the storm of the city menu on"); } if (tn >= nextF) { fl = tn; thAt = tn + 0.9; nextF = tn + 14.0 + (rand() % 120) * 0.1; } const double d = tn - fl; float f = 0.f; if (d >= 0.0 && d < 2.0) { f = (float)exp(-d * 7.0); if (d > 0.22) f = fmaxf(f, 0.85f * (float)exp(-(d - 0.22) * 9.0)); if (d > 0.5) f = fmaxf(f, 0.5f * (float)exp(-(d - 0.5) * 5.0)); } int th = 0; if (thAt > 0.0 && tn >= thAt) { thAt = 0.0; th = 2; } intro_audio(g_root, 0.14f, 0.f, th); ::g_menuFlash = f; }
void settings_peek_body();
/* DEV1008: the choice's panel, fixed in the scene; a laser and a smooth cursor from each hand */
static const uint32_t* g_ipx[2]; static int g_ipHover = 1, g_ipW, g_ipH; static bool g_ipPlaced, g_ipHit[2], g_ipSeen[2]; static float g_ipO[3], g_ipF[2], g_ipUV[2][2], g_ipRaw[2][2], g_ipEnd[2][3]; static int g_ipActive = 1;
static GLuint s_ipProg, s_ipTex[2], s_ipVao, s_ipVbo; static GLint s_ipVP, s_ipMode, s_ipCol;
static void ip_frame(float* c, float* rt, float* w, float* h) { *w = g_ie[0]; *h = *w * (g_ipW > 0 ? (float)g_ipH / g_ipW : 0.5625f); c[0] = g_ipO[0] + g_ipF[0] * g_ie[1]; c[1] = g_ipO[1] - 0.05f + g_ie[2]; c[2] = g_ipO[2] + g_ipF[1] * g_ie[1]; rt[0] = -g_ipF[1]; rt[1] = 0.f; rt[2] = g_ipF[0]; }
static void ip_tick(const HostStereoFrame& sf) { if (!g_ipPlaced) { const float* q = sf.eye[0].quat; float fx = -(2.f * (q[0] * q[2] + q[3] * q[1])), fz = -(1.f - 2.f * (q[0] * q[0] + q[1] * q[1])); const float l = sqrtf(fx * fx + fz * fz); if (l < 0.1f) { fx = 0.f; fz = -1.f; } else { fx /= l; fz /= l; } for (int k = 0; k < 3; k++) g_ipO[k] = 0.5f * (sf.eye[0].pos[k] + sf.eye[1].pos[k]); g_ipF[0] = fx; g_ipF[1] = fz; g_ipPlaced = true; LOG("MPVR_CHOICE_DEV1008: the panel placed, it stays there"); }
    float c[3], rt[3], w, h; ip_frame(c, rt, &w, &h); float best = -1.f; for (int s = 0; s < 2; s++) { const HostHand& a = sf.hand[s]; g_ipHit[s] = false; if (!a.valid) { g_ipSeen[s] = false; continue; } const float* q = a.quat; const float d[3] = {-(2 * (q[0] * q[2] + q[1] * q[3])), -(2 * (q[1] * q[2] - q[0] * q[3])), -(1 - 2 * (q[0] * q[0] + q[1] * q[1]))}; const float dn = d[0] * g_ipF[0] + d[2] * g_ipF[1]; if (dn < 0.05f) { g_ipSeen[s] = false; continue; } const float t = ((c[0] - a.pos[0]) * g_ipF[0] + (c[2] - a.pos[2]) * g_ipF[1]) / dn; if (t <= 0.f) { g_ipSeen[s] = false; continue; } const float p[3] = {a.pos[0] + d[0] * t, a.pos[1] + d[1] * t, a.pos[2] + d[2] * t}; const float u = ((p[0] - c[0]) * rt[0] + (p[2] - c[2]) * rt[2]) / w + 0.5f, v = 0.5f - (p[1] - c[1]) / h; if (u < 0.f || u > 1.f || v < 0.f || v > 1.f) { g_ipSeen[s] = false; continue; }
        g_ipHit[s] = true; g_ipRaw[s][0] = u; g_ipRaw[s][1] = v; float mv = 1.f; if (g_ipSeen[s]) { mv = fabsf(u - g_ipUV[s][0]) + fabsf(v - g_ipUV[s][1]); g_ipUV[s][0] += (u - g_ipUV[s][0]) * 0.3f; g_ipUV[s][1] += (v - g_ipUV[s][1]) * 0.3f; } else { g_ipUV[s][0] = u; g_ipUV[s][1] = v; g_ipSeen[s] = true; } if (mv > best) { best = mv; if (mv > 0.002f || !g_ipHit[g_ipActive]) g_ipActive = s; } }
    if (g_ipHit[g_ipActive]) { const float u = g_ipUV[g_ipActive][0]; const int hv = u < 0.48f ? 0 : u > 0.52f ? 1 : g_ipHover; if (hv != g_ipHover) { g_ipHover = hv; host_haptic(15); } }
    for (int s = 0; s < 2; s++) if (g_ipHit[s]) { const float lx = (g_ipUV[s][0] - 0.5f) * w, ly = (0.5f - g_ipUV[s][1]) * h; for (int k = 0; k < 3; k++) g_ipEnd[s][k] = c[k] + rt[k] * lx - (k == 0 ? g_ipF[0] : k == 2 ? g_ipF[1] : 0.f) * 0.03f; g_ipEnd[s][1] += ly; } }
static void ip_quad(const float (*p)[3], const float* uv) { float b[20]; for (int i = 0; i < 4; i++) { float s[3]; cinemenu_rig::to_scene(p[i], s); b[i * 5] = s[0]; b[i * 5 + 1] = s[1]; b[i * 5 + 2] = s[2]; b[i * 5 + 3] = uv[i * 2]; b[i * 5 + 4] = uv[i * 2 + 1]; } glBindBuffer(GL_ARRAY_BUFFER, s_ipVbo); glBufferData(GL_ARRAY_BUFFER, sizeof b, b, GL_STREAM_DRAW); glDrawArrays(GL_TRIANGLE_FAN, 0, 4); }
static void ip_draw(const HostStereoFrame& sf, int eye, const float* vp) { if (!g_ipPlaced || !g_ipx[0]) return; GLint pProg, pVao, pTex, pAb; glGetIntegerv(GL_CURRENT_PROGRAM, &pProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pAb);
    if (!s_ipProg) { static const char* vs = R"(#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec2 aU; uniform mat4 uVP; out vec2 vU; void main(){ vU=aU; gl_Position=uVP*vec4(aP,1.0); })"; static const char* fs = R"(#version 300 es
precision mediump float; in vec2 vU; uniform sampler2D uT; uniform int uM; uniform vec4 uC; out vec4 o; void main(){ if(uM==0){ o=vec4(texture(uT,vU).rgb,1.0); } else if(uM==1){ float d=length(vU-0.5)*2.0; float a=(1.0-smoothstep(0.72,1.0,d))*uC.a; float r=1.0-smoothstep(0.34,0.5,d); o=vec4(mix(uC.rgb,vec3(1.0),r),a); } else { float e=1.0-abs(vU.x-0.5)*2.0; o=vec4(uC.rgb,uC.a*e*e*(0.25+0.75*vU.y)); } })";
        const GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f); s_ipProg = glCreateProgram(); glAttachShader(s_ipProg, v); glAttachShader(s_ipProg, f); glLinkProgram(s_ipProg); glDeleteShader(v); glDeleteShader(f); s_ipVP = glGetUniformLocation(s_ipProg, "uVP"); s_ipMode = glGetUniformLocation(s_ipProg, "uM"); s_ipCol = glGetUniformLocation(s_ipProg, "uC");
        glGenTextures(2, s_ipTex); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); for (int q = 0; q < 2; q++) { glBindTexture(GL_TEXTURE_2D, s_ipTex[q]); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, g_ipW, g_ipH, 0, GL_RGBA, GL_UNSIGNED_BYTE, g_ipx[q]); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameterf(GL_TEXTURE_2D, 0x84FE /* GL_TEXTURE_MAX_ANISOTROPY_EXT */, 8.f);   /* MPVR_MODE_PICS_HIRES_DEV1476 */ glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
        glGenVertexArrays(1, &s_ipVao); glGenBuffers(1, &s_ipVbo); glBindVertexArray(s_ipVao); glBindBuffer(GL_ARRAY_BUFFER, s_ipVbo); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void*)12); }
    float c[3], rt[3], w, h; ip_frame(c, rt, &w, &h); glUseProgram(s_ipProg); glUniformMatrix4fv(s_ipVP, 1, GL_FALSE, vp); glBindVertexArray(s_ipVao); glActiveTexture(GL_TEXTURE0); glBindSampler(0, 0); glDisable(GL_CULL_FACE); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    { const float hw = w * 0.5f, hh = h * 0.5f; const float p[4][3] = {{c[0] - rt[0] * hw, c[1] + hh, c[2] - rt[2] * hw}, {c[0] + rt[0] * hw, c[1] + hh, c[2] + rt[2] * hw}, {c[0] + rt[0] * hw, c[1] - hh, c[2] + rt[2] * hw}, {c[0] - rt[0] * hw, c[1] - hh, c[2] - rt[2] * hw}}; static const float uv[8] = {0, 0, 1, 0, 1, 1, 0, 1}; glUniform1i(s_ipMode, 0); glBindTexture(GL_TEXTURE_2D, s_ipTex[g_ipHover]); ip_quad(p, uv); }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glDisable(GL_DEPTH_TEST);   /* MPVR_CHOICE_CURSOR_1200: the laser and the cursor always on top */
    { static int lh = -1; const int nh = (g_ipHit[0] ? 1 : 0) + (g_ipHit[1] ? 2 : 0); if (eye == 0 && nh != lh) { static int c; lh = nh; if (c++ < 40) LOG("MPVR_CHOICE_CURSOR_1200: the cursor on the edition panel: left %s, right %s", (nh & 1) ? "shown" : "off the panel", (nh & 2) ? "shown" : "off the panel"); } }
    for (int s = 0; s < 2; s++) { if (!g_ipHit[s] || !sf.hand[s].valid) continue; const float* e = g_ipEnd[s]; const float* a = sf.hand[s].pos; const float* ep = sf.eye[eye].pos; float d[3] = {e[0] - a[0], e[1] - a[1], e[2] - a[2]}, v[3] = {ep[0] - a[0], ep[1] - a[1], ep[2] - a[2]}; float sd[3] = {d[1] * v[2] - d[2] * v[1], d[2] * v[0] - d[0] * v[2], d[0] * v[1] - d[1] * v[0]}; const float l = sqrtf(sd[0] * sd[0] + sd[1] * sd[1] + sd[2] * sd[2]); if (l > 1e-5f) { const float k = 0.004f / l; const float p[4][3] = {{a[0] - sd[0] * k, a[1] - sd[1] * k, a[2] - sd[2] * k}, {a[0] + sd[0] * k, a[1] + sd[1] * k, a[2] + sd[2] * k}, {e[0] + sd[0] * k, e[1] + sd[1] * k, e[2] + sd[2] * k}, {e[0] - sd[0] * k, e[1] - sd[1] * k, e[2] - sd[2] * k}}; static const float uv[8] = {0, 1, 1, 1, 1, 0, 0, 0}; glUniform1i(s_ipMode, 2); glUniform4f(s_ipCol, 0.95f, 0.25f, 0.18f, 0.75f); ip_quad(p, uv); }
        const float r = w * 0.014f; const float p[4][3] = {{e[0] - rt[0] * r, e[1] + r, e[2] - rt[2] * r}, {e[0] + rt[0] * r, e[1] + r, e[2] + rt[2] * r}, {e[0] + rt[0] * r, e[1] - r, e[2] + rt[2] * r}, {e[0] - rt[0] * r, e[1] - r, e[2] - rt[2] * r}}; static const float uv[8] = {0, 0, 1, 0, 1, 1, 0, 1}; glUniform1i(s_ipMode, 1); glUniform4f(s_ipCol, 0.95f, 0.25f, 0.18f, s == g_ipActive ? 1.f : 0.55f); ip_quad(p, uv); }
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glBindVertexArray((GLuint)pVao); glBindBuffer(GL_ARRAY_BUFFER, (GLuint)pAb); glBindTexture(GL_TEXTURE_2D, (GLuint)pTex); glUseProgram((GLuint)pProg); }
/* DEV1008: the secret maps */
int g_secretEnv; static double g_secretHint; void armory_env_enter(); void armory_env_exit();
static void secret_exit(const char* why) { if (!g_secretEnv) return; g_secretEnv = 0; cinemenu_rig::r.panelHide = false; cinemenu_rig::r.walkSpeed = 1.7f; armory_env_exit(); LOG("MPVR_SECRET_DEV1008: back (%s)", why); }
static double g_secretHintEnd() { return g_secretHint; }
static void secret_tick() { if (!g_secretEnv) return; if (cinemenu_house::s_state > 0 && cinemenu_house::s_env == g_secretEnv && g_secretHint == 0.0) g_secretHint = now_s() + 9.0; HostInput in{}; host_get_input(&in); static double t0; const bool xy = (in.buttons & 12u) == 12u; if (!xy) t0 = 0.0; else if (t0 == 0.0) t0 = now_s(); else if (now_s() - t0 > 1.0) { t0 = 0.0; host_haptic(60); secret_exit("X + Y"); } }
static bool host_panel_pointer_none1008() { HostStereoFrame f{}; return host_stereo_frame(&f) && !f.hand[0].valid && !f.hand[1].valid; }
static bool g_ih1007; static void ih_done() { if (!g_ih1007) return; g_ih1007 = false; char p[640]; snprintf(p, sizeof p, "%s/mpvr_intro_hands.try", g_root); remove(p); }
static void intro_actors(const HostStereoFrame& sf, int eye, int w, int h, const float* vp1008) { ip_draw(sf, eye, vp1008); static int st, n; if (st == 0) { char p[640]; snprintf(p, sizeof p, "%s/mpvr_intro_hands.try", g_root); if (FILE* f = fopen(p, "r")) { fclose(f); remove(p); st = -1; LOG("MPVR_CITY_DEV1007: the hands at the choice did not finish last time: skipped once"); } else { if (FILE* o = fopen(p, "w")) fclose(o); st = 1; g_ih1007 = true; } }
    if (eye == 0) { g_frame++; if (st == 1 && ++n == 300) { ih_done(); LOG("MPVR_CITY_DEV1007: the hands at the choice run"); } }
    if (st == 1) { const float hm = g_handsModel, ct = g_bodyCoat; g_handsModel = 1.f; g_bodyCoat = 1.f; constexpr float nearPlane = .05f, farPlane = 3000.f; vrhands::draw(sf.eye[eye], sf.hand, grip_held(0), grip_held(1), trigger_value(4), trigger_value(5), w, h, (farPlane + nearPlane) / (farPlane - nearPlane), -2.f * farPlane * nearPlane / (farPlane - nearPlane), true); g_handsModel = hm; g_bodyCoat = ct; }
    g_ieHint1009 = -1.0; if (g_ieOn || now_s() < g_ieHint1009) { if (eye == 0) rec_badge_frame(sf); rec_badge_draw(sf.eye[eye]); } }
static void book_line1298(const HostStereoFrame& sf,int eye){   /* MPVR_BOOK_LINE_AFTER_1298: after the book, on top */
    if(!g_clProg)return;
    if(::g_bookPtH1297>=0&&::g_bookPtH1297<2&&sf.hand[::g_bookPtH1297].valid){   /* MPVR_BOOK_POINTER_1297: the line to the book and the cursor */
        const HostHand& bh=sf.hand[::g_bookPtH1297];const float* B=::g_bookHit1297;const float* E=sf.eye[eye].pos;
        float d[3]={B[0]-bh.pos[0],B[1]-bh.pos[1],B[2]-bh.pos[2]},e2[3]={E[0]-bh.pos[0],E[1]-bh.pos[1],E[2]-bh.pos[2]};
        float sd[3]={d[1]*e2[2]-d[2]*e2[1],d[2]*e2[0]-d[0]*e2[2],d[0]*e2[1]-d[1]*e2[0]};const float l=sqrtf(sd[0]*sd[0]+sd[1]*sd[1]+sd[2]*sd[2]);
        if(l>1e-6f){
            glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            float ev[16];cinemenu_scene::eye_matrix(sf.eye[eye],ev);glUseProgram(g_clProg);glUniformMatrix4fv(g_clVP,1,GL_FALSE,ev);glBindVertexArray(g_clVao);glBindBuffer(GL_ARRAY_BUFFER,g_clVbo);
            for(int k=0;k<3;k++)sd[k]*=0.002f/l;
            const float v[18]={bh.pos[0]-sd[0],bh.pos[1]-sd[1],bh.pos[2]-sd[2], B[0]-sd[0],B[1]-sd[1],B[2]-sd[2], B[0]+sd[0],B[1]+sd[1],B[2]+sd[2],
                               bh.pos[0]-sd[0],bh.pos[1]-sd[1],bh.pos[2]-sd[2], B[0]+sd[0],B[1]+sd[1],B[2]+sd[2], bh.pos[0]+sd[0],bh.pos[1]+sd[1],bh.pos[2]+sd[2]};
            glUniform4f(g_clCol,0.75f,0.10f,0.06f,0.8f);glBufferSubData(GL_ARRAY_BUFFER,0,sizeof v,v);glDrawArrays(GL_TRIANGLES,0,6);
            float ed[3]={E[0]-B[0],E[1]-B[1],E[2]-B[2]};float a1[3];for(int k=0;k<3;k++)a1[k]=sd[k]*(0.006f/0.002f);
            float a2[3]={ed[1]*a1[2]-ed[2]*a1[1],ed[2]*a1[0]-ed[0]*a1[2],ed[0]*a1[1]-ed[1]*a1[0]};const float l2=sqrtf(a2[0]*a2[0]+a2[1]*a2[1]+a2[2]*a2[2]);
            if(l2>1e-6f){for(int k=0;k<3;k++)a2[k]*=0.006f/l2;
                const float c[18]={B[0]-a1[0]-a2[0],B[1]-a1[1]-a2[1],B[2]-a1[2]-a2[2], B[0]+a1[0]-a2[0],B[1]+a1[1]-a2[1],B[2]+a1[2]-a2[2], B[0]+a1[0]+a2[0],B[1]+a1[1]+a2[1],B[2]+a1[2]+a2[2],
                                   B[0]-a1[0]-a2[0],B[1]-a1[1]-a2[1],B[2]-a1[2]-a2[2], B[0]+a1[0]+a2[0],B[1]+a1[1]+a2[1],B[2]+a1[2]+a2[2], B[0]-a1[0]+a2[0],B[1]-a1[1]+a2[1],B[2]-a1[2]+a2[2]};
                glUniform4f(g_clCol,1.0f,0.92f,0.70f,0.95f);glBufferSubData(GL_ARRAY_BUFFER,0,sizeof c,c);glDrawArrays(GL_TRIANGLES,0,6);}
            glBindVertexArray(0);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
            static double lg;if(now_s()-lg>5.0){lg=now_s();LOG("MPVR_BOOK_LINE_AFTER_1298 MPVR_BOOK_POINTER_1297: hand %d points at the book: line and cursor drawn after the book",::g_bookPtH1297);}
        }
    }
}
static void cinemenu_draw_actors(const HostStereoFrame& sf,int eye,int w,int h,const float* vpScene) {
    const bool credits=eye==0?endcredits::update(sf):g_creditsOn;   // DEV305: the journey credits own the menu while they play
    if(eye==0){q2ab_tick1412();gpt1188::frame();}   /* MPVR_Q2_AB_DEV1412 */ gpt1188::begin(2,eye); if(!credits&&!g_secretEnv)cinemenu_draw_panel(sf,eye,vpScene); gpt1188::end();
    MENU_FINISH928();   /* DEV928 */
    if((g_ieOn&&cinemenu_scene::env_now()==1)||(g_secretEnv&&now_s()<g_secretHint)){if(eye==0)rec_badge_frame(sf);rec_badge_draw(sf.eye[eye]);}   /* DEV1006, DEV1008 */
    if(eye==0&&(credits||g_secretEnv||cinemenu_house::s_env!=0))tv1338::leave();   /* MPVR_TV_1338 */
    if((cinemenu_house::s_env==0||cinemenu_house::s_env>=4)&&cinemenu_house::s_state>0){   // MPVR_PROPS_DEV56: Max's house only (DEV306: during the credits drawn, not worked)
        HostStereoFrame sfA844=sf; arms_cal_follow(sfA844.hand);   // DEV844: what the hands hold follows the hand calibration (DEV982: first, for the painkillers and the books too)
        if(eye==0){void holster_snd_frame(const HostStereoFrame&);holster_snd_frame(sf);armory_wd_frame(sf);}   /* DEV810 */   /* DEV657 */ if(eye==0&&!credits&&!g_secretEnv)painkillers::update(sfA844,!g_panelOpen&&nightmare_title::menu_alpha()>=0.999f);
        gpt1188::begin(3,eye); if(!g_secretEnv)painkillers::draw(sfA844,eye,vpScene); gpt1188::end();
        if(eye==0&&!credits&&!g_secretEnv&&cinemenu_house::s_env==0)belt1342::house(sfA844,!g_panelOpen&&nightmare_title::menu_alpha()>=0.999f);   /* MPVR_BELT_1342 */
        if(eye==0&&!credits&&!g_secretEnv)menu_books::update(sfA844,!g_panelOpen&&nightmare_title::menu_alpha()>=0.999f);   // MPVR_BOOKS_DEV246
        gpt1188::begin(3,eye); if(!g_secretEnv)menu_books::draw(sfA844,eye,vpScene); gpt1188::end();
        if(!g_secretEnv&&cinemenu_house::s_env==0){if(eye==0&&!credits)tv1338::update(sfA844,!g_panelOpen&&nightmare_title::menu_alpha()>=0.999f);gpt1188::begin(3,eye);tv1338::draw(sfA844,eye,vpScene);gpt1188::end();}   /* MPVR_TV_1338 */
        if(!g_secretEnv&&!credits)book_line1298(sfA844,eye);   /* MPVR_BOOK_LINE_AFTER_1298 */
        if(eye==0&&!credits&&!g_secretEnv)lamp_update1193(sf,!g_panelOpen&&nightmare_title::menu_alpha()>=0.999f);   /* MPVR_HOUSE_LAMP_1193 */
        if(!g_secretEnv&&cinemenu_house::s_env==0){if(eye==0&&!credits)wardrobe1594::update(sfA844,!g_panelOpen&&nightmare_title::menu_alpha()>=0.999f);gpt1188::begin(3,eye);wardrobe1594::draw(vpScene);gpt1188::end();}   /* MPVR_OUTFITS_DEV1594 */
        { const double t0h = ::now_s();
        if(eye==0&&!credits)armory::update(sfA844,!g_panelOpen&&nightmare_title::menu_alpha()>=0.999f);   // DEV344
          const double dh = (::now_s() - t0h) * 1000.0; static double lh; if (eye == 0 && !credits && dh > 6.0 && ::now_s() - lh > 0.5) { lh = ::now_s(); armory::hitch_log(sfA844, dh); } }
        gpt1188::begin(4,eye); armory::s_flDefer1491 = true; armory::draw(sfA844,eye,vpScene); gpt1188::end();   /* MPVR_FLAME_LAST_DEV1491 */
        if(!g_secretEnv)painkillers::draw_glass(sfA844,eye,vpScene);   /* MPVR_GLASS_LAST_DEV1420 */
        if(::g_wiz987){if(eye==0)rec_badge_frame(sf);rec_badge_draw(sf.eye[eye]);}   /* DEV987: the guided calibration's strip */
        if(cinemenu_house::s_blendLater){glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);cinemenu_house::draw(cinemenu_house::s_vpLater,cinemenu_house::s_timeLater,1);}   // DEV792
        armory::flame_flush1491();   /* MPVR_FLAME_LAST_DEV1491 */
        {bool has=false;for(const auto& ob:armory::s_obj)has|=ob.type==42;cinemenu_house::s_blendLater=has;}
        cinemenu_scope(sf,eye,w,h);   // DEV805
    }
    if(credits)endcredits::draw(sf,eye,vpScene);   // DEV306: over the house (dimmed) and its props
    MENU_FINISH928();   /* DEV928 */
    constexpr float nearPlane=.05f,farPlane=3000.f;
    HostHand knobHands[2]={sf.hand[0],sf.hand[1]};armory::knob_pin(knobHands);wardrobe1594::pin(knobHands);   // DEV807: the hand on the cabinet knob
    const float hm1007=g_handsModel,ct1007=g_bodyCoat;if(cinemenu_scene::env_now()==1&&!(g_classic936&&g_handsModel>1.5f)){g_handsModel=1.f;g_bodyCoat=1.f;}   /* DEV1007 */
    gpt1188::begin(5,eye); vrhands::draw(sf.eye[eye],knobHands,grip_held(0),grip_held(1),trigger_value(4),trigger_value(5),w,h,
        (farPlane+nearPlane)/(farPlane-nearPlane),-2.f*farPlane*nearPlane/(farPlane-nearPlane),true); gpt1188::end();
    g_handsModel=hm1007;g_bodyCoat=ct1007;
    MENU_FINISH928();   /* DEV928 */
}
static void cinemenu_frame() {
    endcredits::sim_tick();   // DEV306: SIMULATE GAME END
    static bool activate=true;
    if(activate){activate=false;if(g_menuEnv>1.5f)g_menuEnv=1.f;if(!g_classic936)g_mainMenuStyle=1.f;   /* DEV936 */ LOG("MPVR_MENU_09549: VR menu restored; sniper alignment preserved");}
   // from the swap, before the frame goes to the headset
    const bool inGame = g_isInGame && *g_isInGame;
    { static bool doneInMenu; if (g_cmChapterDone && !inGame) doneInMenu = true; if (g_cmChapterDone && inGame && doneInMenu) { doneInMenu = false; g_cmChapterDone = false; next1339_set(-1); LOG("MPVR_CHAPTER_DONE_DEV579: a game runs again"); } }
    if(inGame)nightmare_title::mark_gameplay();
    if (inGame) { if (!g_cmPlayed) { next1339_set(-1); LOG("MPVR_CINEMENU_DEV43: a game is running"); } g_cmPlayed = true; g_cmClassic = false; g_cmBusy = false; g_cmSel = 0; g_cmPage = 0; }
    const bool want = g_stereoOn && g_xr && !g_cmClassic && g_mainMenuStyle > 0.5f && g_isInMenu && *g_isInMenu && g_isInGame && !inGame &&
                      mission_dev::main_menu_ready();
    if(!want)secret_exit("the menu left"); else secret_tick();   /* DEV1008 */
    if(want&&g_classic936)g_menuEnv=1.f;   /* DEV1006 */
    { const bool city=want&&cinemenu_scene::env_now()==1; city_storm(city); if(city)ie_menu_tick(); else if(want&&g_ieMenu)g_ieOn=false; }   /* DEV1006 */
    if(!want){
        // DEV568: menu books stop updating in gameplay; release their transient hand ownership.
        menu_books::s_held[0] = menu_books::s_held[1] = -1;
        menu_books::s_gripPrev[0] = menu_books::s_gripPrev[1] = true;
        menu_books::s_trigPrev[0] = menu_books::s_trigPrev[1] = true;
        g_bookHeld = false; tv1338::leave();   /* MPVR_TV_1338 */
        holster_menu_end();nightmare_title::update(false, 0.0);
    }
    bool ok = false;
    if (want) {
        HostStereoFrame sf{};
        if (host_stereo_frame(&sf)) {
            // the game's renderer keeps its own idea of the GL state between frames: all we touch is saved and put back exactly
            GLint sProg, sVao, sArr, sAct, sTex, sVp[4], sBs[4], sBe[2], sDf, sRfb, sDfb, sUnpack, sPbo, sRb;
            GLfloat cc[4], sDc;
            GLboolean sBlend = glIsEnabled(GL_BLEND), sDepth = glIsEnabled(GL_DEPTH_TEST), sCull = glIsEnabled(GL_CULL_FACE), sScis = glIsEnabled(GL_SCISSOR_TEST),
                      sStencil = glIsEnabled(GL_STENCIL_TEST), sSrgb = glIsEnabled(0x8DB9), sMask[4], sDmask;
            glGetIntegerv(GL_CURRENT_PROGRAM, &sProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &sVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &sArr);
            glGetIntegerv(GL_ACTIVE_TEXTURE, &sAct); glGetIntegerv(GL_VIEWPORT, sVp); glGetIntegerv(GL_DEPTH_FUNC, &sDf);
            glGetIntegerv(GL_BLEND_SRC_RGB, &sBs[0]); glGetIntegerv(GL_BLEND_DST_RGB, &sBs[1]); glGetIntegerv(GL_BLEND_SRC_ALPHA, &sBs[2]); glGetIntegerv(GL_BLEND_DST_ALPHA, &sBs[3]);
            glGetIntegerv(GL_BLEND_EQUATION_RGB, &sBe[0]); glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &sBe[1]);
            glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &sRfb); glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &sDfb); glGetIntegerv(GL_RENDERBUFFER_BINDING, &sRb);
            glGetIntegerv(GL_UNPACK_ALIGNMENT, &sUnpack); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &sPbo);
            glGetBooleanv(GL_COLOR_WRITEMASK, sMask); glGetBooleanv(GL_DEPTH_WRITEMASK, &sDmask);
            glGetFloatv(GL_COLOR_CLEAR_VALUE, cc); glGetFloatv(GL_DEPTH_CLEAR_VALUE, &sDc);
            glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &sTex);
            GLint sSamp0; glGetIntegerv(GL_SAMPLER_BINDING, &sSamp0);   // MPVR_CINEMENU_HOUSE_DEV45
            static double t0 = now_s();
            {   // MPVR_CINEMENU_HOUSE_DEV45: frame rate of the menu scene in the camera log; the house gives way to the city if it is too slow
                static double last = now_s(), winT = now_s(); static int frames, slow;
                const double tn = now_s(); last = tn; frames++;
                if (tn - winT > 2.0) {
                    const double fps = frames / (tn - winT);
                    HostInput ci; host_get_input(&ci);
                    cam_diag("CINEMENU %.1f fps, env %d/%d, sel %d/%d page %d busy %d panel %d, input buttons %x ly %.2f connected %d", fps, cinemenu_house::s_env, cinemenu_house::s_state, g_cmSel, g_cmN, g_cmPage, (int)g_cmBusy, (int)g_panelOpen, ci.buttons, ci.axes[1], (int)ci.connected);
                    (void)slow;   // MPVR_CINEMENU_ENV_DEV52: no automatic switch to the city any more (the pause menu opened on the city after slow first frames)
                    frames = 0; winT = tn;
                }
            }
            holster_menu_update(sf);
            const bool scene = cinemenu_scene::render(sf, lamp_size1194(g_houseW1485 > 0 ? g_houseW1485 : g_w), lamp_size1194(g_houseH1485 > 0 ? g_houseH1485 : g_h), now_s() - t0, g_root,cinemenu_draw_actors);   /* MPVR_HOUSE_RES_DEV1485 */
            if (!scene) cinemenu_to_classic("the menu scene could not be drawn");
            else ok = cinemenu_panel(sf);
            glBindSampler(0, (GLuint)sSamp0);
            glBindTexture(GL_TEXTURE_2D, (GLuint)sTex); glActiveTexture((GLenum)sAct);
            glUseProgram(sProg); glBindVertexArray(sVao); glBindBuffer(GL_ARRAY_BUFFER, sArr); glBindRenderbuffer(GL_RENDERBUFFER, sRb);
            glViewport(sVp[0], sVp[1], sVp[2], sVp[3]); glDepthFunc(sDf); glBlendFuncSeparate(sBs[0], sBs[1], sBs[2], sBs[3]); glBlendEquationSeparate(sBe[0], sBe[1]);
            (sBlend ? glEnable : glDisable)(GL_BLEND); (sDepth ? glEnable : glDisable)(GL_DEPTH_TEST); (sCull ? glEnable : glDisable)(GL_CULL_FACE);
            (sScis ? glEnable : glDisable)(GL_SCISSOR_TEST); (sStencil ? glEnable : glDisable)(GL_STENCIL_TEST); (sSrgb ? glEnable : glDisable)(0x8DB9);
            glColorMask(sMask[0], sMask[1], sMask[2], sMask[3]); glDepthMask(sDmask); glClearColor(cc[0], cc[1], cc[2], cc[3]); glClearDepthf(sDc);
            glPixelStorei(GL_UNPACK_ALIGNMENT, sUnpack); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)sPbo);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)sRfb); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)sDfb);
            { static double tl; if (ok && now_s() - tl > 5.0) { tl = now_s(); cam_diag("CINEMENU scene on, sel=%d err=%x", g_cmSel, glGetError()); } }
        }
    }
    if(!ok){holster_menu_end();cinemenu_rig::r.placed=false;}   // MPVR_CINEMENU_ENV_DEV52: the next menu starts at the spawn, the panel in front
    if (ok != g_cineMenuOn) {
        cam_diag("CINEMENU %s", ok ? "on: own scene and menu" : "off");
        if (!ok && g_bgSelf && orig_menu_bg_display && g_isInMenu && *g_isInMenu && !inGame) orig_menu_bg_display(g_bgSelf, true, false);   // the wallpaper back (Classic)
    }
    g_cineMenuOn = ok;
    g_ownWorld = ok;
}
static void hk_menu_bg_display(void* self, bool show, bool destroy) {   // no wallpaper under our own menu
    g_bgSelf = self;
    if (show && g_cineMenuOn) show = false;
    orig_menu_bg_display(self, show, destroy);
}

// ---- MPVR_CINE_VR_DEV30: story scenes in stereo VR from the game's own film camera -------------------------------------------------------
// A scripted camera (a story camera path at normal speed, or a camera that no longer follows Max) used to be shown flat on the virtual screen.
// Now each eye is rendered from where the film camera is: its position, and its heading levelled (no roll, no pitch: the horizon stays where the
// real one is; the head looks up and down freely). The head pose is applied on top, relative to an anchor taken when the scene starts and at every
// cut (a jump of the film camera), so each shot opens straight ahead of wherever the user is looking and standing. A pan or a tracking shot of the
// film camera moves the view with it. Max is drawn (it is a shot of him), except when the film camera sits at his head (a first-person shot).
#include "flashback_rec.h"   // MPVR_FLASHBACK_REC_DEV57
static void cine_place_eye(uint8_t* obj, const CamSave& base, const HostStereoEye& eye, const float anchorRel[3]) {
    const float* R0 = &base.rot[0];
    const float* R1 = &base.rot[3];
    const float* R2 = &base.rot[6];
    float c = cosf(-g_refYaw), s = sinf(-g_refYaw);
    float d[3] = {eye.pos[0] - g_refPos[0], eye.pos[1] - g_refPos[1], eye.pos[2] - g_refPos[2]};
    float rel[3] = {d[0] * c + d[2] * s - anchorRel[0], d[1] - anchorRel[1], -d[0] * s + d[2] * c - anchorRel[2]};
    Quat qy = {0, sinf(-g_refYaw * 0.5f), 0, cosf(-g_refYaw * 0.5f)};
    Quat qr = qmul(qy, Quat{eye.quat[0], eye.quat[1], eye.quat[2], eye.quat[3]});
    const float ax[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, -1}};
    float axes[3][3];
    for (int i = 0; i < 3; i++) {
        float v[3];
        qrot(qr, ax[i], v);
        v[2] = -v[2];
        for (int k = 0; k < 3; k++) axes[i][k] = v[0] * R0[k] + v[1] * R1[k] + v[2] * R2[k];
    }
    float rig[3] = {rel[0] * g_worldScale, rel[1] * g_worldScale, -rel[2] * g_worldScale};
    float pos[3];
    for (int k = 0; k < 3; k++) pos[k] = base.pos[k] + rig[0] * R0[k] + rig[1] * R1[k] + rig[2] * R2[k];
    memcpy(obj + 0x58, axes[0], 12);
    memcpy(obj + 0x64, axes[1], 12);
    memcpy(obj + 0x70, axes[2], 12);
    memcpy(obj + 0x7c, pos, 12);
}
static uintptr_t cine_render(void* self, const HostStereoFrame& sf, uint8_t* lrc, const uint8_t* player) {
    if (g_dev) prop_float(WARVR_PROP("cinevr"), &g_cineVR);
    static float lastP[3], lastF[3] = {0, 0, 1}, anchorYaw, anchorRel[3];
    static float rigF[3] = {0, 0, 1};   // MPVR_CINE_FREELOOK_DEV30B: the rig's heading, fixed for the whole scene (the film camera only moves it)
    static unsigned lastFrame;
    static bool lastOriginal;
    static Quat filmHeadAnchor{0,0,0,1};
    const bool originalCamera = !g_cineMenuRender && cutscene_camera::original(g_cutsceneMode);
    const bool cameraModeChanged = originalCamera != lastOriginal;
    static float lastRefYaw = 1e9f;
    const float* r = (const float*)(lrc + 0x58);
    const float* p = (const float*)(lrc + 0x7c);
    if (!isfinite(p[0]) || !isfinite(p[1]) || !isfinite(p[2]) || !isfinite(r[6]) || !isfinite(r[8])) return flat_render(self);
    if (originalCamera && !cutscene_camera::finite_rows(r)) return flat_render(self);
    float f[3] = {r[6], 0.f, r[8]};
    const float fl = sqrtf(f[0] * f[0] + f[2] * f[2]);
    if (fl > 1e-3f) { f[0] /= fl; f[2] /= fl; } else memcpy(f, lastF, 12);   // looking straight up or down: keep the last heading
    // the head relative to the recentered reference: heading and the point between the eyes
    Quat qh = qmul(Quat{0, sinf(-g_refYaw * 0.5f), 0, cosf(-g_refYaw * 0.5f)}, Quat{sf.eye[0].quat[0], sf.eye[0].quat[1], sf.eye[0].quat[2], sf.eye[0].quat[3]});
    const float fwdv[3] = {0, 0, -1};
    float hv[3];
    qrot(qh, fwdv, hv);
    const float headYaw = atan2f(-hv[0], -hv[2]);
    float mid[3], midRel[3];
    for (int k = 0; k < 3; k++) mid[k] = 0.5f * (sf.eye[0].pos[k] + sf.eye[1].pos[k]) - g_refPos[k];
    { float c = cosf(-g_refYaw), s = sinf(-g_refYaw); midRel[0] = mid[0] * c + mid[2] * s; midRel[1] = mid[1]; midRel[2] = -mid[0] * s + mid[2] * c; }
    // a cut: the scene starts, the film camera jumps (over 1 m or 25 degrees in one frame), or the user recentered
    const float dp[3] = {p[0] - lastP[0], p[1] - lastP[1], p[2] - lastP[2]};
    const float jump = sqrtf(dp[0] * dp[0] + dp[1] * dp[1] + dp[2] * dp[2]) / g_worldScale;
    const float turnCos = f[0] * lastF[0] + f[2] * lastF[2];
    const bool start = g_gmFrame - lastFrame > 2;
    const bool cut = start || jump > 1.0f || turnCos < 0.906f || lastRefYaw != g_refYaw || cameraModeChanged;
    if (cut) {
        if (start || lastRefYaw != g_refYaw || cameraModeChanged) { anchorYaw = headYaw; memcpy(rigF, f, 12); g_cineTurn = 0.f; filmHeadAnchor = qh; }   // FREE LOOK: the heading is set once (scene start, or the user recentered); a cut keeps it
        memcpy(anchorRel, midRel, 12);   // a cut re-anchors the position only
        float eyeDist = -1.f;
        if (player && g_roomOk) { float e[3], ec[3]; if (player_eye_position(e)) { apply_m43(g_toCam, e, ec); eyeDist = sqrtf((ec[0]-p[0])*(ec[0]-p[0]) + (ec[1]-p[1])*(ec[1]-p[1]) + (ec[2]-p[2])*(ec[2]-p[2])) / g_worldScale; } }
        LOG("story scene VR: %s (camera at %.1f %.1f %.1f heading %.0f deg, %.1f m from Max's eyes)", start ? "start" : "cut", p[0], p[1], p[2], atan2f(-f[0], -f[2]) * 57.2958f, eyeDist);
        cam_diag("CINE %s pos=%.2f,%.2f,%.2f yaw=%.1f pitch=%.1f jump=%.2fm turn=%.1fdeg maxEye=%.2fm player=%d room=%d", start ? "start" : "cut", p[0], p[1], p[2], atan2f(-f[0], -f[2]) * 57.2958f,
                 asinf(fmaxf(-1.f, fminf(1.f, r[7]))) * 57.2958f, start ? 0.f : jump, start ? 0.f : acosf(fmaxf(-1.f, fminf(1.f, turnCos))) * 57.2958f, eyeDist, player ? 1 : 0, (int)g_roomOk);
    }
    if (cameraModeChanged || start) LOG("MPVR_CUTSCENE_CAMERA_DEV50: %s",originalCamera?"ORIGINAL CAMERA VR":"FREE LOOK VR");
    lastOriginal = originalCamera;
    memcpy(lastP, p, 12); memcpy(lastF, f, 12); lastFrame = g_gmFrame; lastRefYaw = g_refYaw;
    // the rig: the film camera's levelled heading, turned back by the head's heading at the anchor (that heading then looks along the film camera)
    const float R[3] = {rigF[2], 0.f, -rigF[0]};   // FREE LOOK: the film camera's turning is not carried into the view
    auto rig_rows = [&](float yaw, float rows[9]) {
        if (g_cineMenuRender) yaw += 3.14159265f;   // MPVR_CINEMENU_DEV31: the city lies behind the startup camera's first heading
        const float c = cosf(yaw), s = sinf(yaw);
        for (int k = 0; k < 3; k++) { rows[k] = c * R[k] - s * rigF[k]; rows[3 + k] = k == 1 ? 1.f : 0.f; rows[6 + k] = c * rigF[k] + s * R[k]; }
    };
    // MPVR_CINE_TURN_DEV30C: the right stick turns the view as in play (g_cineTurn, see snap_poll). The turn is about the head: the anchor offset is
    // re-expressed in the turned frame so the point between the eyes stays where it is (no orbiting, no shift).
    static float lastTurn;
    if (!originalCamera && !cut && g_cineTurn != lastTurn) {
        float o[9], n[9];
        rig_rows(anchorYaw + lastTurn, o);
        rig_rows(anchorYaw + g_cineTurn, n);
        const float d[3] = {midRel[0] - anchorRel[0], midRel[1] - anchorRel[1], -(midRel[2] - anchorRel[2])};   // rig coordinates (right, up, forward)
        float w[3], q[3];
        for (int k = 0; k < 3; k++) w[k] = d[0] * o[k] + d[1] * o[3 + k] + d[2] * o[6 + k];   // the head's offset in the world
        for (int i = 0; i < 3; i++) q[i] = w[0] * n[i * 3] + w[1] * n[i * 3 + 1] + w[2] * n[i * 3 + 2];   // ... in the turned frame
        anchorRel[0] = midRel[0] - q[0]; anchorRel[1] = midRel[1] - q[1]; anchorRel[2] = midRel[2] + q[2];
    }
    lastTurn = g_cineTurn;
    CamSave base;
    if (originalCamera) cutscene_camera::follow_rows(r, filmHeadAnchor, base.rot);
    else rig_rows(anchorYaw + g_cineTurn, base.rot);
    memcpy(base.pos, p, 12);
    g_cineHideBody = false;   // a first-person shot: the film camera within 0.45 m of Max's eyes
    if (player && g_roomOk) {
        float e[3], ec[3];
        if (player_eye_position(e)) {
            apply_m43(g_toCam, e, ec);
            const float dx = ec[0] - p[0], dy = ec[1] - p[1], dz = ec[2] - p[2];
            g_cineHideBody = sqrtf(dx * dx + dy * dy + dz * dz) < 0.45f * g_worldScale;
        }
    }
    float origRot[9], origPos[3];
    memcpy(origRot, lrc + 0x58, 36);
    memcpy(origPos, lrc + 0x7c, 12);
#ifdef MPVR_DEV_PACKAGE
    mission_dev::cutscene_camera_sample(origPos, origRot, base.pos, base.rot, g_cutsceneMode);   // MPVR_CUTSCENE_TEST_DEV64: read only
#endif
    ensure_target(true);
    GLboolean srgbWas = glIsEnabled(0x8DB9);
    bool ok = true;
    for (int e = 0; e < 2 && ok; e++) {
        GLuint tex = g_xr ? host_stereo_acquire(e) : g_hlEyeTex[e];
        if (!tex) { ok = false; break; }
        glBindFramebuffer(GL_FRAMEBUFFER, g_eyeFbo);
        msaa_attach1483(tex);   /* MPVR_GFX_EXTRA_DEV1483 */
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, eye_depth1483(g_depth, g_w, g_h));
        if (e == 0) { perf_hud_begin1483(); g_hostRefresh1483 = g_refreshGame1483; host_stereo_rect1485(g_w, g_h); }   /* MPVR_GAME_RES_SLIDER_DEV1484: the game: its refresh rate */
        glDisable(0x8DB9);
        g_tanX = sf.eye[e].tanX;
        g_tanY = sf.eye[e].tanY;
        cine_place_eye(lrc, base, sf.eye[e], anchorRel);
        g_eyeDraws = 0;
        g_overrideOn = true;
        g_cineRender = true;
        g_redirectFbo = g_eyeFbo;
        vrhands_scene::context = {};   // no VR hands, guns, watch or Discman in a film shot
        gore_eye_begin1183(lrc, (const uint8_t*)fn_getCamera(lrc));   /* MPVR_GORE_1183 */
        orig_gm_render(self);
        restore_hidden_prims();
        g_redirectFbo = 0;
        g_cineRender = false;
        g_overrideOn = false;
        glBindFramebuffer(GL_FRAMEBUFFER, g_eyeFbo);
        draw_tint(g_w, g_h);   // fades and flashes of the scene, over both eyes
        perf_hud_eye1483(e, g_w, g_h);   /* MPVR_PERF_HUD_DEV1483 */
        chapvid::capture_eye(e, tex);   // MPVR_CHAPVIDEO_DEV256: the left eye of a marked firefight (nothing unless recording)
        flashback_rec::capture_eye(e, tex);   // MPVR_FLASHBACK_REC_DEV62: this eye's image (nothing unless recording)
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
        if (g_xr) host_stereo_release(e);
    }
    if (srgbWas) glEnable(0x8DB9);
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
    memcpy(lrc + 0x58, origRot, 36);   // the game keeps its own film camera
    memcpy(lrc + 0x7c, origPos, 12);
    fn_getCamera(lrc);
    g_gun[0].valid = g_gun[1].valid = false;
    g_cineFrame = ok;
    return 0;
}
// MPVR_CUTSCENE_DIAG_09557: what the cutscene / camera code really decides each frame. Transitions are logged at once,
// the camera state at 10 Hz only while a camera path, a cinema scene or an unconnected player room is active.
static void cutscene_diag(const HostStereoFrame& sf, const uint8_t* lrc, const uint8_t* player, bool cinema) {
    static bool lastCinema, lastPath, lastRoomOk = true, first = true;
    static int lastKind = -1;
    static float lastMode = -1.f;
    static double tSample;
#ifdef MPVR_DEV_PACKAGE
    mission_dev::cutscene_cinema(cinema, g_cutPathOn);   // MPVR_CUTSCENE_TEST_DEV64
#endif
    const double t = now_s();
    const char* render = !cinema ? (g_firstPerson > 0.5f ? "GAMEPLAY_FIRST_PERSON" : "GAMEPLAY_THIRD_PERSON")
                       : !cutscene_camera::immersive(g_cutsceneMode) ? "CINEMA_SCREEN_FLAT"
                       : g_cineVR < 0.5f ? "FLAT (cinevr 0)"
                       : cutscene_camera::original(g_cutsceneMode) ? "CINE_VR_ORIGINAL_CAMERA" : "CINE_VR_FREE_LOOK_FILM_CAMERA";
    if (first || cinema != lastCinema)
        LOG("MPVR_CUTSCENE %.3f %s reason=%s camPath=%d pathKind=%d roomOk=%d render=%s", t, cinema ? "CUTSCENE_STARTED" : "CUTSCENE_FINISHED",
            g_cutWhy, (int)g_cutPathOn, g_cutPathKind, (int)g_roomOk, render);
    if (!first && g_cutPathOn && !lastPath) { extern double g_sceneStripT; g_sceneStripT = now_s(); }   // DEV819: a scene starts: its script may change the ammo now
    if (!first && (g_cutPathOn != lastPath || g_cutPathKind != lastKind))
        LOG("MPVR_CUTSCENE %.3f CAMERA_SWITCH engine camera path %s kind=%d (1 kill cam, 2 story) cinema=%d render=%s", t, g_cutPathOn ? "RUNNING" : "STOPPED",
            g_cutPathKind, (int)cinema, render);
    if (!first && g_roomOk != lastRoomOk)
        LOG("MPVR_CUTSCENE %.3f CAMERA_SWITCH player room %s camera room (first person needs it) cinema=%d render=%s", t, g_roomOk ? "CONNECTED TO" : "NOT CONNECTED TO", (int)cinema, render);
    if (!first && g_cutsceneMode != lastMode)
        LOG("MPVR_CUTSCENE %.3f CUTSCENE_MODE %.0f render=%s", t, g_cutsceneMode, render);
    static double cutEnd1150 = -100.0; if (!first && lastCinema && !cinema) { cutEnd1150 = t; LOG("MPVR_CUT_AFTER_TRACE_1150: the story scene is over: the camera state for 12 s"); }   /* MPVR_CUT_AFTER_TRACE_1150 */
    first = false; lastCinema = cinema; lastPath = g_cutPathOn; lastKind = g_cutPathKind; lastRoomOk = g_roomOk; lastMode = g_cutsceneMode;
    if (!(cinema || g_cutPathOn || !g_roomOk || t - cutEnd1150 < 12.0) || t - tSample < (cinema ? 0.1 : 0.5)) return;
    tSample = t;
    static auto getRoom = (GetRoomFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    const float* cp = (const float*)(lrc + 0x7c);
    const float* cr = (const float*)(lrc + 0x58);
    const void* camRoom = getRoom ? getRoom(lrc) : nullptr;
    const void* plRoom = player && getRoom ? getRoom(player + 0x34) : nullptr;
    float pp[3] = {0, 0, 0}, pyaw = 0.f, eye[3] = {0, 0, 0};
    bool haveEye = false;
    if (player) {
        memcpy(pp, player + 0x34 + 0x7c, 12);
        pyaw = atan2f(-*(const float*)(player + 0x34 + 0x70), -*(const float*)(player + 0x34 + 0x78)) * 57.2958f;
        haveEye = player_eye_position(eye);
    }
    float mid[3], hv[3];
    for (int k = 0; k < 3; k++) mid[k] = 0.5f * (sf.eye[0].pos[k] + sf.eye[1].pos[k]);
    const float fwd[3] = {0, 0, -1};
    qrot(Quat{sf.eye[0].quat[0], sf.eye[0].quat[1], sf.eye[0].quat[2], sf.eye[0].quat[3]}, fwd, hv);
    LOG("MPVR_CUTSCENE %.3f STATE cinema=%d render=%s reason=%s path=%d kind=%d dist=%.2f cos=%.2f roomOk=%d camRoom=%p playerRoom=%p "
        "film pos=%.2f,%.2f,%.2f yaw=%.1f pitch=%.1f | max pos=%.2f,%.2f,%.2f yaw=%.1f eye%s=%.2f,%.2f,%.2f | "
        "hmd mid=%.2f,%.2f,%.2f yaw=%.1f | ref=%.2f,%.2f,%.2f refYaw=%.1f lean=%.2f,%.2f,%.2f scale=%.2f",
        t, (int)cinema, render, g_cutWhy, (int)g_cutPathOn, g_cutPathKind, g_cutDist, g_cutCos, (int)g_roomOk, camRoom, plRoom,
        cp[0], cp[1], cp[2], atan2f(-cr[6], -cr[8]) * 57.2958f, asinf(fmaxf(-1.f, fminf(1.f, cr[7]))) * 57.2958f,
        pp[0], pp[1], pp[2], pyaw, haveEye ? "" : "(none)", eye[0], eye[1], eye[2],
        mid[0], mid[1], mid[2], atan2f(-hv[0], -hv[2]) * 57.2958f,
        g_refPos[0], g_refPos[1], g_refPos[2], g_refYaw * 57.2958f, g_leanCorr[0], g_leanCorr[1], g_leanCorr[2], g_worldScale);
}
// Keep raw OpenXR eye/hand poses in one frame during the black-eye retry.
// Move the virtual base instead: the retry camera stays at the old fallback
// location, while hands, cached hand vertices and weapons keep their eye-relative pose.
static CamSave black_eye_base(const HostStereoFrame& sf,const CamSave& base) {
    HostHand midpoint{};midpoint.valid=true;
    for(int k=0;k<3;k++)midpoint.pos[k]=.5f*(sf.eye[0].pos[k]+sf.eye[1].pos[k]);
    memcpy(midpoint.quat,sf.eye[0].quat,16);
    float axes[3][3],head[3];hand_world(midpoint,base,axes,head);
    CamSave fallback=base;
    for(int k=0;k<3;k++)fallback.pos[k]=base.pos[k]-(head[k]-base.pos[k]);
    return fallback;
}

#ifdef MPVR_DEV_PACKAGE
/* DEV1015: the level's vertices, kept when they are loaded */
#include <mutex>
struct LevelGeo1015 { const void* m; std::vector<float> v; }; static std::vector<LevelGeo1015> g_geo1015; static std::mutex g_geoMx1015; static size_t g_geoN1015;
static void* (*orig_mesh_load1015)(void*, void*); static void* hk_mesh_load1015(void* self, void* f) { void* r = orig_mesh_load1015(self, f); static auto nV = (int (*)(const void*))dlsym(g_lib, "_ZNK19X_LevelDBStaticMesh14getVertexCountEv"); static auto vt = (const float* (*)(const void*, int))dlsym(g_lib, "_ZNK19X_LevelDBStaticMesh9getVertexEi"); if (nV && vt) { const int n = nV(self); if (n > 0 && n < 2000000 && g_geoN1015 + (size_t)n * 12 < 120000000u) { LevelGeo1015 g; g.m = self; g.v.resize((size_t)n * 3); for (int i = 0; i < n; i++) memcpy(&g.v[(size_t)i * 3], vt(self, i), 12); std::lock_guard<std::mutex> lk(g_geoMx1015); g_geoN1015 += (size_t)n * 12; g_geo1015.push_back(std::move(g)); } } return r; }
void level_geo_install1015() { void* p = dlsym(g_lib, "_ZN19X_LevelDBStaticMesh4loadER12R_MemoryFile"); const bool ok = p && hook_trampoline(p, (void*)hk_mesh_load1015, (void**)&orig_mesh_load1015); LOG("MPVR_LEVELGEO_DEV1015: mesh load hook %d", (int)ok); }
const std::vector<float>* level_geo_find1015(const void* m) { std::lock_guard<std::mutex> lk(g_geoMx1015); for (auto it = g_geo1015.rbegin(); it != g_geo1015.rend(); ++it) if (it->m == m) return &it->v; return nullptr; }
void level_geo_clear1015() { std::lock_guard<std::mutex> lk(g_geoMx1015); LOG("MPVR_LEVELGEO_DEV1015: %zu meshes, %zu bytes kept", g_geo1015.size(), g_geoN1015); g_geo1015.clear(); g_geoN1015 = 0; }
#endif
namespace cpu1258 {   /* MPVR_CPU_SPLIT_1258 */
static double acc[3], mx[4], tl, tPrev; static int nf; static double cur[3];
static double nowms() { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1e3 + ts.tv_nsec * 1e-6; }
struct Scope { int k; double t0; Scope(int a) : k(a), t0(nowms()) {} ~Scope() { const double d = nowms() - t0; acc[k] += d; cur[k] += d; } };
static void frame_start() { const double t = nowms(); if (tPrev > 0.0) { const double per = t - tPrev; const double rest = per - cur[0] - cur[2]; nf++;
        if (per > mx[0]) { mx[0] = per; mx[1] = cur[0]; mx[2] = cur[2]; mx[3] = rest; } }
    tPrev = t; cur[0] = cur[1] = cur[2] = 0.0;
    if (t - tl > 5000.0 && nf > 0) { const double per = (t - tl) / nf; LOG("MPVR_CPU_SPLIT_1258: CPU ms a frame (5 s): frame %.2f | our render (both eyes) %.2f of it the game's render calls %.2f | swap / headset wait %.2f | the game's update and the rest %.2f | worst frame %.1f: render %.1f, swap %.1f, the rest %.1f",
        per, acc[0] / nf, acc[1] / nf, acc[2] / nf, per - acc[0] / nf - acc[2] / nf, mx[0], mx[1], mx[2], mx[3]); tl = t; nf = 0; acc[0] = acc[1] = acc[2] = 0.0; mx[0] = mx[1] = mx[2] = mx[3] = 0.0; } }
}
static uintptr_t hk_gm_render(void* self) {
    cpu1258::frame_start(); cpu1258::Scope sc1258(0);   /* MPVR_CPU_SPLIT_1258 */
    vrhands_scene::cpu1271_frame();   /* MPVR_CPU_PARTS_1271 */
    { void death1262_tick(); death1262_tick(); }   /* MPVR_DEATH_AB_1262: every frame, also in the death scene */
    roscoe_tick();   /* DEV1020 */
    MDLOG("  GameMode::renderMode called by the game");
    if (g_objLog) {   // debug: when does bullet time start and stop?
        static auto isBT = (bool (*)())dlsym(g_lib, "_Z12IsBulletTimev");
        static int last = -1;
        int now = isBT ? (int)isBT() : -1;
        if (now != last) { last = now; LOG("bullet time: %d", now); }
    }
    // MPVR_CZ_V18_9_15_DEFERRED_WEAPON_SELECTION_20261019
    vr_weapon_test::process_pending();
    { void gun_ammo_watch(); void holster_state_log(); gun_ammo_watch(); holster_state_log(); }   // MPVR_AMMO_WATCH_0910, MPVR_STATE_0910
    g_gun[0].valid = g_gun[1].valid = false;   // set again once the gun has been placed this frame (cutscenes and flat views leave the weapon alone)
    if (g_isInMenu && *g_isInMenu) g_gmSelf = self;   // MPVR_CINEMENU_SCENE_DEV42: the game mode, known in the menu too (the menu scene is never played)
    if (g_isInMenu && *g_isInMenu) {   // MPVR_CINEMENU_DEV31 (diagnostics, .dev log only): does the game draw its 3D world behind a menu?
        static unsigned calls; static double t0; calls++;
        if (now_s() - t0 > 1.0) { cam_diag("MENU renderMode calls/s=%u inGame=%d levelInit=%d", calls, g_isInGame ? (int)*g_isInGame : -1, fn_levelInit ? (int)fn_levelInit(self) : -1); calls = 0; t0 = now_s(); }
    }
    if (!g_stereoOn || !fn_getCamera || !fn_invalidate || !fn_levelInit || !fn_levelInit(self)) return flat_render(self);
    g_gmFrame++; { extern unsigned g_stereoFrame773; g_stereoFrame773++; }   // DEV773
    HostStereoFrame sf{};
    if (g_xr) { if (!host_stereo_frame(&sf)) return flat_render(self); }
    else fake_stereo_frame(&sf);   // MPVR_FAKE_FRAME_0910: only without OpenXR
    if (sf.valid) { for(int k=0;k<3;k++)g_turnHead[k]=.5f*(sf.eye[0].pos[k]+sf.eye[1].pos[k]);g_turnHeadT=now_s(); }
    for (int h = 0; h < 2; h++) if (sf.hand[h].valid) for (int k = 0; k < 3; k++) sf.hand[h].pos[k] += g_handOff[h][k];   // MPVR_HAND_WALL_0910
    uint8_t* lrc = *(uint8_t**)((char*)self + 0x16d0);
    cinemenu_capture(self, lrc);   // MPVR_CINEMENU_DEV31
    uint8_t* cam = lrc ? (uint8_t*)fn_getCamera(lrc) : nullptr;
    if (!cam) return flat_render(self);
    if (*(void**)(cam + 0x130) != nullptr) {  // parented camera: its local transform is not world space
        static bool warned;
        if (!warned) { warned = true; LOG("stereo: camera has a parent, falling back to the flat view"); }
        return flat_render(self);
    }

    if (!g_refValid || g_recenterReq) {  // the current head pose becomes "straight ahead, here"
        const HostStereoEye& a = sf.eye[0];
        const HostStereoEye& b = sf.eye[1];
        for (int k = 0; k < 3; k++) g_refPos[k] = 0.5f * (a.pos[k] + b.pos[k]);
        float f[3], fwd[3] = {0, 0, -1};
        qrot(Quat{a.quat[0], a.quat[1], a.quat[2], a.quat[3]}, fwd, f);
        g_refYaw = atan2f(-f[0], -f[2]);
        g_refValid = true;
        if (g_floorOk1299 && g_eyeP1299 > 0.8f) { LOG("MPVR_FLOOR_1299: game recenter: the head was %.1f cm above the floor, the base = floor + %.1f cm (standing): the feet on the floor", (g_refPos[1] - g_floorY1299) * 100.f, g_eyeP1299 * 100.f); g_refPos[1] = g_floorY1299 + g_eyeP1299; }   /* MPVR_FLOOR_1299 */
        g_recenterReq = false;
        LOG("stereo: reference head at (%.2f %.2f %.2f) yaw %.0f deg", g_refPos[0], g_refPos[1], g_refPos[2], g_refYaw * 57.2958f);
    }

    { static cinemenu_rig::Stand1199 sg; cinemenu_rig::stand1199(sg, 0.5f * (sf.eye[0].pos[1] + sf.eye[1].pos[1]), &g_refPos[1], "the game"); }   /* MPVR_STAND_HEIGHT_1199 */
    cinemenu_rig::height1300(0.5f * (sf.eye[0].pos[1] + sf.eye[1].pos[1]), sf.eye[0].quat, &g_refPos[1], "the game");   /* MPVR_HEIGHT_1301 */   /* MPVR_HEIGHT_1300 (was MPVR_FLOOR_1299: the base followed any steady rise) */
    log_stereo_frame(lrc, cam);
    static void* (*getPlayerFn)() = (void* (*)())dlsym(g_lib, "_Z25Helper_GetPlayerCharacterv");
    const uint8_t* player = getPlayerFn ? (const uint8_t*)getPlayerFn() : nullptr;
    const float* camR2 = (const float*)(lrc + 0x70);
    dodge_poll(player);   // MPVR_DODGE_09539: before the body heading and the eye
    // positions are room-relative: bring Max into the camera's room (and keep the way back for the aim ray)
    g_eyeInMax1177 = false;
    g_roomOk = player && room_transform(lrc, player, 1, g_toCam) && room_transform(lrc, player, 0, g_toPlayer);

    vr_scope::refresh(player);
    const bool cinemaNow = in_cinema_mode(self, lrc, player, camR2);
    cutscene_diag(sf, lrc, player, cinemaNow);
    flashback_rec::update(g_recCutscenes > 0.5f && ((cinemaNow && cutscene_camera::immersive(g_cutsceneMode)) || g_cutPathOn));   // MPVR_FLASHBACK_REC_DEV57   // MPVR_CUTSCENE_DIAG_09557: log only
    if (cinemaNow) {   // MPVR_CINE_VR_DEV30 / MPVR_CUTSCENE_R3_DEV31
        const bool vr = cutscene_camera::immersive(g_cutsceneMode);
        if (!vr && g_cineUseVR) host_recenter_screen();   // to the screen: in front of the user
        g_cineUseVR = vr;
        return (g_cineVR > 0.5f && g_cineUseVR) ? cine_render(self, sf, lrc, player) : flat_render(self);
    }   // MPVR_CINE_VR_DEV30
    // MPVR_KILLCAM_STEADY_DEV28: during the last-kill camera the game's camera follows its scripted path and keeps turning; its rotation was the base of
    // the VR view (and of the body heading), so the view swung and jerked by itself. While it runs, the view keeps the rotation of the last normal frame:
    // Max's eyes, head tracking as always. The game's own camera object is left as the game sets it (restored after the eye renders as before).
    static float gameRot[9];
    static bool haveGameRot;
    const bool killCamSteady = g_killCamVR && haveGameRot;
    if (!g_killCamVR) { memcpy(gameRot, lrc + 0x58, 36); haveGameRot = true; }
    if (killCamSteady) camR2 = gameRot + 6;

    float bodyRows[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    steer_aim(sf, camR2, bodyRows);
    const float kcAimX = g_aimOutX, kcAimY = g_aimOutY;
    if (killCamSteady) g_aimOutX = g_aimOutY = 0.f;   // MPVR_KILLCAM_CALM_DEV30: the aim stays at the controller (shots unchanged), the game is not turned

    poll_stereo_props();
    {
        static char camlog[PROP_VALUE_MAX];
        if (g_dev) __system_property_get(WARVR_PROP("camlog"), camlog);
        if (camlog[0] == '1') {
            const float* r2 = (const float*)(lrc + 0x70);
            const uint8_t* pl = player;
            LOG("camlog t=%.3f yaw=%.2f pitch=%.2f body=%.2f head=%.2f aim=%d eng=%d px=%.3f pz=%.3f py=%.3f pyaw=%.2f", now_s(), atan2f(-r2[0], -r2[2]) * 57.2958f, asinf(r2[1]) * 57.2958f, g_bodyYaw * 57.2958f, g_headYawWorld * 57.2958f, (int)g_aimActive, (int)g_aimEngaged,
                pl ? *(const float*)(pl + 0x34 + 0x7c) : 0.f, pl ? *(const float*)(pl + 0x34 + 0x84) : 0.f, pl ? *(const float*)(pl + 0x34 + 0x80) : 0.f,
                pl ? atan2f(-*(const float*)(pl + 0x34 + 0x70), -*(const float*)(pl + 0x34 + 0x78)) * 57.2958f : 0.f);
        }
    }
    snap_progress(lrc);
    {
        static void* (*getPlayer)() = (void* (*)())dlsym(g_lib, "_Z25Helper_GetPlayerCharacterv");
        static double lastT;
        double t = now_s();
        const uint8_t* pl = getPlayer ? (const uint8_t*)getPlayer() : nullptr;
        if (pl) update_comfort(camR2, (const float*)(pl + 0x34 + 0x7c), (float)(t - lastT));
        lastT = t;
    }
    CamSave base;
    memcpy(base.rot, lrc + 0x58, 36);
    memcpy(base.pos, lrc + 0x7c, 12);
    CamSave original = base;  // what the game had; restored afterwards
    if (killCamSteady) memcpy(base.rot, gameRot, 36);   // MPVR_KILLCAM_STEADY_DEV28
    if (g_firstPerson > 0.5f) {
        float eye[3], eyeCam[3];
        if (g_roomOk && player_eye_position(eye)) {
            apply_m43(g_toCam, eye, eyeCam);   // the eye is computed in Max's room; the camera object lives in its own room
            memcpy(base.pos, eyeCam, 12);
            {   // MPVR_CROUCH_STEADY_0910: crouching and standing still, Max's idle animation sways his eye 0.5 - 1.4 cm: the view follows it slowly
                static float sm[3], lastRoot[3]; static bool have;
                const float* R = (const float*)(player + 0x34 + 0x7c); const float s = g_worldScale;
                const float dr = sqrtf((R[0] - lastRoot[0]) * (R[0] - lastRoot[0]) + (R[1] - lastRoot[1]) * (R[1] - lastRoot[1]) + (R[2] - lastRoot[2]) * (R[2] - lastRoot[2]));
                const float ds = sqrtf((base.pos[0] - sm[0]) * (base.pos[0] - sm[0]) + (base.pos[1] - sm[1]) * (base.pos[1] - sm[1]) + (base.pos[2] - sm[2]) * (base.pos[2] - sm[2]));
                memcpy(lastRoot, R, 12);
                // MPVR_STILL_STEADY_0910: standing too: aiming turns Max's animated body and his eye moves 4 - 5 mm (the hand sliding on a wall);
                // only once a crouch / stand-up has settled (1 s), only small sways (3 cm), only while Max's feet stay put
                static double stanceT; static bool lastC; if (vr_crouch_on() != lastC) { lastC = vr_crouch_on(); stanceT = now_s(); }
                (void)ds;
                // MPVR_STILL_FREEZE_0910: Max standing still (a settled stance, feet put): the view is fixed to his feet (his animated head - aiming,
                // crouched aiming down moves it several cm - is not followed: the player's own head moves the view); walking, a crouch or standing
                // up: the eye's place relative to his feet follows again, eased in. MPVR_DOOR_FIX_0910: his feet in the camera's room, as the eye.
                float Rc[3]; apply_m43(g_toCam, R, Rc);
                const float live[3] = {base.pos[0] - Rc[0], base.pos[1] - Rc[1], base.pos[2] - Rc[2]};
                if (!have) memcpy(sm, live, 12);
                const bool still = now_s() - stanceT > 1.0 && dr < 0.003f * s;
                if (!still) for (int k = 0; k < 3; k++) sm[k] += (live[k] - sm[k]) * 0.25f;
                static float heldRc[3]; static bool haveRc;   // DEV303: the root the view uses: held while Max stands still, eased after him otherwise (no step)
                const float d2 = (Rc[0] - heldRc[0]) * (Rc[0] - heldRc[0]) + (Rc[1] - heldRc[1]) * (Rc[1] - heldRc[1]) + (Rc[2] - heldRc[2]) * (Rc[2] - heldRc[2]);
                if (!haveRc || d2 > 1.f * s * s) { memcpy(heldRc, Rc, 12); haveRc = true; }   // the first frame, a teleport / new level
                else if (!still || d2 > 0.06f * 0.06f * s * s) for (int k = 0; k < 3; k++) heldRc[k] += (Rc[k] - heldRc[k]) * 0.35f;
                const float* Ru = heldRc;
                for (int k = 0; k < 3; k++) base.pos[k] = Ru[k] + sm[k];
                have = true;
            }
        }
        if (g_aimActive) memcpy(base.rot, bodyRows, 36);  // the view's heading is the body frame, not where the gun points
    }
    if (g_killCamVR) {   // MPVR_CAMDIAG_DEV30: how much the view point and Max move per frame while the head is the only thing that should move the view
        static float lastEye[3], lastPl[3], lastPy, mxEye, mxPl, mxPy, mxAim;
        static unsigned lastF;
        static double tLog;
        const float* pp = player ? (const float*)(player + 0x34 + 0x7c) : nullptr;
        const float py = player ? atan2f(-*(const float*)(player + 0x34 + 0x70), -*(const float*)(player + 0x34 + 0x78)) : 0.f;
        if (pp && lastF + 1 == g_gmFrame) {
            auto d3 = [](const float* a, const float* b) { return sqrtf((a[0]-b[0])*(a[0]-b[0]) + (a[1]-b[1])*(a[1]-b[1]) + (a[2]-b[2])*(a[2]-b[2])); };
            float dy = py - lastPy; while (dy > 3.14159f) dy -= 6.28318f; while (dy < -3.14159f) dy += 6.28318f;
            mxEye = fmaxf(mxEye, d3(base.pos, lastEye) / g_worldScale * 100.f); mxPl = fmaxf(mxPl, d3(pp, lastPl) / g_worldScale * 100.f); mxPy = fmaxf(mxPy, fabsf(dy) * 57.2958f);
        }
        mxAim = fmaxf(mxAim, fmaxf(fabsf(kcAimX), fabsf(kcAimY)));
        if (pp) { memcpy(lastEye, base.pos, 12); memcpy(lastPl, pp, 12); lastPy = py; lastF = g_gmFrame; }
        if (now_s() - tLog > 0.25) {
            cam_diag("KILLCAM steady=%d eyeStepMax=%.1fcm maxStepMax=%.1fcm maxTurnMax=%.1fdeg stickWas=%.2f aim=%d", (int)killCamSteady, mxEye, mxPl, mxPy, mxAim, (int)g_aimActive);
            mxEye = mxPl = mxPy = mxAim = 0.f; tLog = now_s();
        }
    }
    // Aim from the controller: the game's aim ray is replaced by one that starts at Max's eye and points exactly where the controller
    // points (the game's own ray starts at his shoulder and aims at a point on a ray cast from near his head, which pitched it
    // several degrees upward). Coordinates here are Max's room's.
    // MPVR_CUTSCENE_HOLD_09558: a slow-motion camera path counts as a kill cam and stays first person. In the prologue's last scene
    // (p1l0a_06 "NYPD") the script then moves the player character ~19 m away into an empty room while a stand-in plays the scene,
    // so the eyes saw almost nothing (1 draw, black-eye fallback every frame). When a jump of over 1.5 m in one frame happens during
    // such a path, the view stays at Max's real eye and heading from the frame before the jump (facing the door), in that room, until
    // the path ends. Head tracking (6DoF) works as always on top of it. Real kill cams never move the player like that.
    static float holdEye[3], holdRows[9], lastEyeP[3], lastEyeCam[3], lastRows[9];
    static const void* holdRoom;
    static const void* lastRoomP;
    static bool holdOn, haveLastP;
    if (g_firstPerson > 0.5f && player) {
        static auto getRoomH = (GetRoomFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
        const void* r = getRoomH ? getRoomH(player + 0x34) : nullptr;
        float e[3], ec[3];
        const bool okE = r && g_roomOk && player_eye_position(e);
        if (okE) apply_m43(g_toCam, e, ec);   // the camera's room: the same coordinates every frame of the path
        if (!g_killCamVR) {
            if (holdOn) LOG("MPVR_CUTSCENE %.3f VR_FIRST_PERSON_HOLD_END camera path finished: normal first person", now_s());
            holdOn = false;
        } else if (!holdOn && haveLastP && okE) {
            // MPVR_KILLCAM_FIX_09561: the player's own movement, in the room he was in the frame before (a doorway is not a jump);
            // never the camera's room, which a kill cam changes on its own.
            static auto findT = (FindTransformFn)dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
            float el[3]; bool comparable = r == lastRoomP;
            if (comparable) memcpy(el, e, 12);
            else { float M[12]; if (findT && findT(r, lastRoomP, M)) { apply_m43(M, e, el); comparable = true; } }
            const float d = comparable ? sqrtf((el[0]-lastEyeP[0])*(el[0]-lastEyeP[0]) + (el[1]-lastEyeP[1])*(el[1]-lastEyeP[1]) + (el[2]-lastEyeP[2])*(el[2]-lastEyeP[2])) / g_worldScale : 0.f;
            if (d > 1.5f) {
                holdOn = true; memcpy(holdEye, lastEyeP, 12); memcpy(holdRows, lastRows, 36); holdRoom = lastRoomP;
                LOG("MPVR_CUTSCENE %.3f VR_FIRST_PERSON_ENABLED script moved the player %.1f m (room %p -> %p): view held at Max's eye %.2f,%.2f,%.2f heading %.1f, head tracking on",
                    now_s(), d, lastRoomP, r, holdEye[0], holdEye[1], holdEye[2], atan2f(-holdRows[6], -holdRows[8]) * 57.2958f);
            }
        }
        if (!holdOn) {
            haveLastP = okE;
            if (okE) { memcpy(lastEyeP, e, 12); memcpy(lastEyeCam, ec, 12); memcpy(lastRows, player + 0x34 + 0x58, 36); lastRoomP = r; }
        }
    } else holdOn = haveLastP = false;
    if (holdOn) {
        float fx = holdRows[6], fz = holdRows[8];
        const float fl = sqrtf(fx * fx + fz * fz);
        if (fl > 1e-3f) { fx /= fl; fz /= fl; } else { fx = 0.f; fz = 1.f; }
        const float rows[9] = {fz, 0.f, -fx, 0.f, 1.f, 0.f, fx, 0.f, fz};   // levelled: right, up, forward (as the story-scene rig)
        memcpy(base.rot, rows, 36);
        memcpy(base.pos, holdEye, 12);
        static double tLog;
        if (now_s() - tLog > 1.0) { tLog = now_s(); LOG("MPVR_CUTSCENE %.3f CAMERA_TRANSFORM_OVERRIDDEN by VR_FIRST_PERSON_HOLD (engine moved the player; the eye stays at the door)", now_s()); }
    }
    update_aim_override(sf, base);

    // First person: keep the view point near Max's head. Moving the head far from where it was recentered would put the view behind or
    // above his head (his hair and collar fill the view) or inside his torso. Allowed range around his eye, in metres, recentered frame:
    // a little backwards and upwards, a little sideways, more forwards (leaning in) and some downwards (ducking). Both eyes get the
    // same correction, computed from their midpoint.
    update_lean(sf, base, holdOn ? nullptr : player);   // MPVR_6DOF_09539 (no wall test against the moved player while held)

    // The camera object must be in the room its view point is in (the renderer starts from the camera's room), so for the eye renders it
    // is put into Max's room, in Max's own room coordinates; both are restored afterwards.
    void* origRoom = *(void**)(lrc + 0x88);
    bool movedRoom = false;
    const void* maxRoom = nullptr;   // Max's room, once the eye renders are set up to find the room each eye is in
    if (g_firstPerson > 0.5f && (g_roomOk || holdOn) && player) {
        static auto getRoomFn = (GetRoomFn)dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
        const void* pr = holdOn ? holdRoom : getRoomFn(player + 0x34);   // MPVR_CUTSCENE_HOLD_09558
        maxRoom = holdOn ? nullptr : pr;   // held: no per-eye room search from the moved player
        if (pr && pr != origRoom) {
            float eyeP[3];
            if (holdOn ? (memcpy(eyeP, holdEye, 12), true) : player_eye_position(eyeP)) { memcpy(base.pos, eyeP, 12); *(const void**)(lrc + 0x88) = pr; movedRoom = true; g_eyeInMax1177 = !holdOn; }
            static double l1177; const double t1177 = now_s(); if (g_eyeInMax1177 && t1177 - l1177 > 2.0) { l1177 = t1177; LOG("MPVR_BODY_DOOR_1177: the game's camera is still in another room (%.1f %.1f %.1f away): the body stays with the head", g_toCam[9], g_toCam[10], g_toCam[11]); }
        }
    }

    if (g_objLog) { static unsigned lg; if (g_gmFrame - lg > 60) { lg = g_gmFrame; LOG("gun conditions: fp %.1f hide %.1f gunhand %.1f aimActive %d hand valid %d roomOk %d player %p", g_firstPerson, g_hideBody, g_gunAtHand, (int)g_aimActive, (int)sf.hand[1].valid, (int)g_roomOk, (const void*)player); } }
    bool roomTouched = false;
    bool gunMoved = false;
    gun_world_grab_frame(sf.hand[0].valid,sf.hand[1].valid,
                         sf.valid && !g_panelOpen && g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu));
    armory_wd_frame(sf);   // DEV810
    holster_update(sf, player);   // MPVR_HOLSTERS_0954: draw / return by grip at the body holsters, before the gun is placed
    if (g_firstPerson > 0.5f && g_hideBody > 0.5f && g_gunAtHand > 0.5f && g_aimActive && sf.hand[aim_hand()].valid && g_roomOk && player)
        { bool armory_case_aim_hands(HostHand*); HostHand ch1292[2] = {sf.hand[0], sf.hand[1]}; const bool cs1292 = armory_case_aim_hands(ch1292); (void)cs1292; void gun_kick_frame1537(unsigned); bool gun_kick_hands1537(HostHand*); gun_kick_frame1537(g_gmFrame); gun_kick_hands1537(ch1292); gunMoved = place_gun(ch1292, base); }   /* MPVR_GAME_RECOIL_DEV1537 */   /* MPVR_CASE_GAMEFIRE_DEV1292 */

    gun_unarmed_frame(sf, base, gunMoved && !holdOn && !g_panelOpen &&
                      g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu));

    vr_scope::begin(sf,base,g_aimEngaged&&!holster_stowed()&&g_firstPerson>.5f);
    ensure_target(true);
    GLboolean srgbWas = glIsEnabled(0x8DB9);
    bool ok = true;
    for (int e = 0; e < 2 && ok; e++) {
        GLuint tex = g_xr ? host_stereo_acquire(e) : g_hlEyeTex[e];
        if (!tex) { ok = false; break; }
        glBindFramebuffer(GL_FRAMEBUFFER, g_eyeFbo);
        msaa_attach1483(tex);   /* MPVR_GFX_EXTRA_DEV1483 */
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, eye_depth1483(g_depth, g_w, g_h));
        if (e == 0) { perf_hud_begin1483(); g_hostRefresh1483 = g_refreshGame1483; host_stereo_rect1485(g_w, g_h); }   /* MPVR_GAME_RES_SLIDER_DEV1484: the game: its refresh rate */
        glDisable(0x8DB9);  // the game writes gamma-encoded colours; the eye image is an sRGB texture
        g_tanX = sf.eye[e].tanX;
        g_tanY = sf.eye[e].tanY;
        // One eye's world, from `eye`'s pose: the camera object goes where the eye is (in the room the eye is in, in that room's coordinates).
        auto render_world = [&](const HostStereoEye& eyePose) {
            place_camera_for_eye(lrc, base, eyePose);
            memcpy(g_vrHeadWorld, lrc + 0x7c, 12); g_vrHeadT = now_s();   // MPVR_VR_COVER_0900: where the headset is in the game world
            const int handWallEye = e;   // MPVR_HAND_WALL_0910 (below, once per frame)
            HostHand hw982[2] = {sf.hand[0], sf.hand[1]}; arms_cal_follow(hw982);   /* DEV982: carried items follow the hand calibration */
            for (int hh = 0; hh < 2; hh++) { g_handWorldValid[hh]=sf.hand[hh].valid; if (sf.hand[hh].valid) { float ca[3][3]; hand_world(hw982[hh], base, ca, g_handWorld[hh]); memcpy(g_handWorldRot[hh], ca, 36); } }   // MPVR_HAND_PICKUP_0910
            g_handWorldT = now_s();
            if (handWallEye == 0) { void gun_flash_ride1358(); gun_flash_ride1358(); }   /* MPVR_FLASH_RIDE_1358 */
            if (handWallEye == 0) { hand_wall_update(sf); cam_still_diag(base, player); drift_log(base, player, eyePose); }   // MPVR_HAND_WALL_0910, MPVR_CAM_STILL_DIAG_0910
            gun_ground_emit(base);   // MPVR_GROUND_GUN_0910
            if (handWallEye == 0) ragna_dancer_frame(sf, base);   // DEV310: the club dancer and its music, once a frame
            if (maxRoom) {   // the eye may be in the next room (doorways): start the renderer there, in that room's own coordinates
                float p[3], q[3], M[12];
                memcpy(p, lrc + 0x7c, 12);
                const uint8_t* pb = player + 0x34;
                const float* pp = (const float*)(pb + 0x7c);
                float from[3] = {pp[0], pp[1] + 0.3f, pp[2]};   // a point inside Max's own room
                float head1178[3]; { const float yc = cosf(-g_refYaw), ys = sinf(-g_refYaw), d[3] = {0.5f * (sf.eye[0].pos[0] + sf.eye[1].pos[0]) - g_refPos[0], 0.5f * (sf.eye[0].pos[1] + sf.eye[1].pos[1]) - g_refPos[1], 0.5f * (sf.eye[0].pos[2] + sf.eye[1].pos[2]) - g_refPos[2]};
                    const float q3[3] = {(d[0] * yc + d[2] * ys + g_leanCorr[0]) * g_worldScale, (d[1] + g_leanCorr[1]) * g_worldScale, (-(-d[0] * ys + d[2] * yc) + g_leanCorr[2]) * g_worldScale}; for (int k = 0; k < 3; k++) head1178[k] = base.pos[k] + q3[0] * g_mbR1035[k] + q3[1] * g_mbR1035[3 + k] + q3[2] * g_mbR1035[6 + k]; }
                float qd1153[3]; const void* R = room_for_point(maxRoom, pb, from, head1178, qd1153, M);
                { static double l1178; const double t1178 = now_s(); if (t1178 - l1178 > 1.0) { float qe[3], Me[12]; const void* Rb0 = room_for_point(maxRoom, pb, from, base.pos, qe, Me); const void* Re = room_for_point(maxRoom, pb, from, p, qe, Me); if (Rb0 != R || Re != R) { l1178 = t1178; LOG("MPVR_BODY_DOOR_1178: threshold: room of the head %p, of the base point %p, of eye %d alone %p (Max's %p), head %.0f cm from the base point", R, Rb0, e, Re, maxRoom, 100.f * sqrtf((head1178[0] - base.pos[0]) * (head1178[0] - base.pos[0]) + (head1178[2] - base.pos[2]) * (head1178[2] - base.pos[2]))); } } }
                g_mbMoved1178 = R != maxRoom; memcpy(g_mbRoomM1178, M, 48); apply_m43(M, p, q);   /* MPVR_EYES_ONE_ROOM_1153: one room for both eyes, from the middle of the head */
                { static double l1153; const double t1153 = now_s(); if (R != maxRoom && t1153 - l1153 > 2.0) { l1153 = t1153; LOG("MPVR_EYES_ONE_ROOM_1153: both eyes in the neighbouring room %p (the head's middle is there)", R); } }
                *(const void**)(lrc + 0x88) = R;
                roomTouched = true;
                if (R != maxRoom) {
                    memcpy(lrc + 0x7c, q, 12);
                    for (int r = 0; r < 3; r++) {
                        const float* v = (const float*)(lrc + 0x58 + r * 12);
                        float w[3] = {v[0] * M[0] + v[1] * M[3] + v[2] * M[6], v[0] * M[1] + v[1] * M[4] + v[2] * M[7], v[0] * M[2] + v[1] * M[5] + v[2] * M[8]};
                        memcpy(lrc + 0x58 + r * 12, w, 12);
                    }
                    static unsigned lastLog;
                    if (g_gmFrame - lastLog > 36) { lastLog = g_gmFrame; LOG("eye %d is in the neighbouring room %p (Max's room %p)", e, R, maxRoom); }
                }
            }
            g_eyeDraws = 0;
            g_hideCalls = g_hideDone = 0;
            g_overrideOn = true;
            g_redirectFbo = g_eyeFbo;
            rec_badge_frame(sf);   // DEV308
            roscoe_eye_begin();   /* DEV1019 */
            if(!vr_scope::rendering)vrhands_scene::context={&eyePose,sf.hand,cam,false};else vrhands_scene::context={&eyePose,nullptr,cam,false};   /* MPVR_SCOPE_ENEMY_GUNS_1270: the optic: no hands = only the enemies' weapons */
            geocap_eye_begin(e);   // MPVR_GEOCAP_DEV1046
            maxcap_eye_begin1358(e);   /* MPVR_MAXCAP_DEV1358 */
            gore_eye_begin1183(lrc, cam);   /* MPVR_GORE_1183 */
            if (e == 0 && !vr_scope::rendering) { vrhands_scene::gsc1244::frame(); dc1248::begin(); } vrhands_scene::gsc1244::begin(vr_scope::rendering ? 3 : 0);   /* MPVR_SCENE_GPU_1244 */
            { cpu1258::Scope sg1258(1); orig_gm_render(self); }   /* MPVR_CPU_SPLIT_1258 */
            vrhands_scene::gsc1244::end();   /* MPVR_SCENE_GPU_1244 */
            if (e == 0 && !vr_scope::rendering) dc1248::end();   /* MPVR_DRAW_COUNT_1248 */
            geocap_eye_end();
            maxcap_eye_end1358();
            vrhands_scene::context={};
            restore_hidden_prims();
            g_redirectFbo = 0;
            g_overrideOn = false;
        };
        render_world(sf.eye[e]);
        if (g_eyeShot && g_dbgProject && g_firstPerson > 0.5f) {   // measurement: the same frame once more without the player's mesh; the two images differ by the gun and hand only
            dump_eye_bmp(e, g_eyeFbo, "A");
            int drawsA = g_eyeDraws;
            g_probeHideAll = true;
            render_world(sf.eye[e]);
            g_probeHideAll = false;
            LOG("probe eye %d: first render %d draws, second (player mesh hidden) %d draws; second: %d instance lookups of the player mesh, %d hidden", e, drawsA, g_eyeDraws, g_hideCalls, g_hideDone);
            dump_eye_bmp(e, g_eyeFbo, "B");
            if (e == 0) {   // which scene object is the gun? hide each object in turn and see how many pixels change
                auto grab = [&](std::vector<uint8_t>& v) {
                    v.resize((size_t)g_w * g_h * 4);
                    glBindFramebuffer(GL_FRAMEBUFFER, g_eyeFbo);
                    glReadPixels(0, 0, g_w, g_h, GL_RGBA, GL_UNSIGNED_BYTE, v.data());
                };
                std::vector<uint8_t> base, img;
                g_nProbeObjs = 0; g_probeRec = true;
                render_world(sf.eye[e]);
                g_probeRec = false;
                grab(base);
                int n = g_nProbeObjs;
                void* objs[64];
                memcpy(objs, g_probeObjs, sizeof objs);
                for (int q = 0; q < n; q++) {
                    g_probeOnly = objs[q];
                    render_world(sf.eye[e]);
                    g_probeOnly = nullptr;
                    grab(img);
                    long cnt = 0; double sx = 0, sy = 0; int x0 = g_w, x1 = -1, y0 = g_h, y1 = -1;
                    for (int y = 0; y < g_h; y++) for (int x = 0; x < g_w; x++) {
                        const uint8_t* a = &base[((size_t)y * g_w + x) * 4];
                        const uint8_t* b = &img[((size_t)y * g_w + x) * 4];
                        int d = abs(a[0] - b[0]); d = std::max(d, (int)abs(a[1] - b[1])); d = std::max(d, (int)abs(a[2] - b[2]));
                        if (d > 30) { cnt++; sx += x; sy += y; x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
                    }
                    if (cnt > 0) LOG("probe-hide object %p%s: %ld pixels change, centroid %.0f %.0f (of %dx%d), bbox %d-%d x %d-%d", objs[q], is_player_part(objs[q]) ? " (player mesh)" : "", cnt, sx / cnt, sy / cnt, g_w, g_h, x0, x1, y0, y1);
                }
                LOG("probe-hide: %d objects tried", n);
            }
        }
        {   // An actually empty render may be retried; low draw counts at close walls are valid.
            // The retry must retain the shared base, tracked eye pose and stereo separation.
            if (g_blackFix > 0.5f && g_firstPerson > 0.5f && maxRoom && g_eyeDraws == 0) {
                render_world(sf.eye[e]);
                static bool logged;
                if (!logged) { logged=true; LOG("MPVR_WALL_0911: empty-eye retry keeps tracked stereo pose; no per-eye camera relocation"); }
            }
        }
        if (g_firstPerson > 0.5f) prob_eyes1179(e, g_mbCam1041 + 9, sf);   /* MPVR_PROBLEM_1179 */
        // Only one additional scene render for the physical optic, and only while
        // the equipped sniper is raised and either eye is within its eye box.
        if(e==0&&vr_scope::haveLens&&vr_scope::enabled&&
           (vr_scope::aligned(sf.eye[0])||vr_scope::aligned(sf.eye[1]))){
            const GLuint eyeFbo=g_eyeFbo;
            const float tanX=g_tanX,tanY=g_tanY;
            glActiveTexture(GL_TEXTURE0);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
            if(vr_scope::init(g_w,g_h)){
                g_eyeFbo=vr_scope::fbo;vr_scope::rendering=true;
                g_tanX=vr_scope::opticEye.tanX;g_tanY=vr_scope::opticEye.tanY;
                glBindFramebuffer(GL_FRAMEBUFFER,g_eyeFbo);glViewport(0,0,g_w,g_h);
                glDepthMask(GL_TRUE);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
                render_world(vr_scope::opticEye);
                vr_scope::imageReady=true;
            }
            vr_scope::rendering=false;g_eyeFbo=eyeFbo;g_tanX=tanX;g_tanY=tanY;
            glBindFramebuffer(GL_FRAMEBUFFER,g_eyeFbo);glViewport(0,0,g_w,g_h);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,g_eyeFbo);
        vr_scope::draw(sf.eye[e],cam,g_w,g_h);
        glBindFramebuffer(GL_FRAMEBUFFER, g_eyeFbo);
        if (g_laser > 0.5f && g_aimActive && g_firstPerson > 0.5f) {
            const int gh = aim_hand();
            { const bool hit1208 = g_aimHitM1208 > 0.f && g_gmFrame - g_aimHitF1208 < 3;   /* MPVR_AIM_DOT_1208: the line ends at what it hits, the dot there */
              if (g_aimEngaged && !holster_stowed() && fabsf(armory_spin(gh)) < 0.05f) { g_lasLen1208 = hit1208 ? fminf(40.f, g_aimHitM1208) : 5.f; const HostHand bh1335 = barrel1335(sf.hand[gh], gh); draw_laser(g_w, g_h, sf.eye[e], bh1335); g_lasLen1208 = 5.f; if (hit1208) draw_aimdot1208(g_w, g_h, sf.eye[e], bh1335, g_aimHitM1208); } }
            if (g_dualLeft && (g_aimMode < 1.5f ? g_aimEngaged : grip_held(1 - gh))) draw_laser(g_w, g_h, sf.eye[e], barrel1335(sf.hand[1 - gh], 1 - gh));   // the second gun's line (two guns): always up, or with its grip
        }
        draw_tint(g_w, g_h);
        draw_vignette(g_w, g_h);
        perf_hud_eye1483(e, g_w, g_h);   /* MPVR_PERF_HUD_DEV1483 */
        if (g_eyeShot) dump_eye_bmp(e, g_eyeFbo);
        if (false && g_dev) { static double last909,   /* DEV912: 9.09 measurement off (it stuttered) */ sched909[2]; static int n909, now909 = -1; double gun_last_shot_time(); const double ls = gun_last_shot_time(), tn = now_s();   /* DEV909: both eyes 0.1 s / 0.3 s after each shot */
            if (e == 0) { now909 = -1; if (ls > last909 + 0.05) { last909 = ls; sched909[0] = ls + 0.1; sched909[1] = ls + 0.3; n909++; } for (int k = 0; k < 2; k++) if (sched909[k] > 0.0 && tn >= sched909[k]) { now909 = k; sched909[k] = 0.0; break; } }
            if (now909 >= 0) { char sfx[16]; snprintf(sfx, sizeof sfx, "_%02d%c", n909 % 20, 'a' + now909); dump_eye_bmp(e, g_eyeFbo, sfx); if (e == 1) LOG("MPVR_SHOT_EYES_DEV909: shot %d, %.1f s after: eye_L%s / eye_R%s", n909, now909 ? 0.3 : 0.1, sfx, sfx); } }
        glBindFramebuffer(GL_FRAMEBUFFER, g_eyeFbo);
        chapvid::capture_eye(e, tex);   // MPVR_CHAPVIDEO_DEV256: the left eye of a marked firefight (nothing unless recording)
        flashback_rec::capture_eye(e, tex);   // MPVR_FLASHBACK_REC_DEV62: this eye's image (nothing unless recording)
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
        if (g_xr) host_stereo_release(e);
    }
    if (gunMoved) restore_gun();
    else g_gun[0].valid = g_gun[1].valid = false;
    if (srgbWas) glEnable(0x8DB9);
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);  // as the game left it after its own composite
    g_eyeShot = false;

    // Give the game its own camera back (the P_Camera follows on the next getCamera()).
    if (movedRoom || roomTouched) *(void**)(lrc + 0x88) = origRoom;
    memcpy(lrc + 0x58, original.rot, 36);
    memcpy(lrc + 0x7c, original.pos, 12);
    fn_getCamera(lrc);
    g_stereoWorldFrame = ok;
    return 0;
}

static uintptr_t (*orig_cam_prepare)(void*);
static uintptr_t hk_cam_prepare(void* cam) {
    if (!g_overrideOn) return orig_cam_prepare(cam);
    *(uint16_t*)((char*)cam + 0x10c) |= 0x40;  // force a rebuild so every camera takes the eye's field of view
    return orig_cam_prepare(cam);
}
static uintptr_t (*orig_cam_validate)(void*);
static uintptr_t hk_cam_validate(void* cam) {
    uintptr_t r = orig_cam_validate(cam);
    if (g_overrideOn) {
        *(float*)((char*)cam + 0x240) = g_tanX;
        *(float*)((char*)cam + 0x244) = g_tanY;
    }
    return r;
}

// P_Driver::swapScreen draws the touch-screen controls (pause button, weapon/jump/shoot icons and a dot at the
// screen centre) before presenting. They mean nothing with Quest controllers and the centre dot is not the real aim.
static uintptr_t (*orig_swap_screen)(void*);
void settings_armsets_tick();   /* DEV1034 */
static uintptr_t hk_swap_screen(void* drv) {
    cpu1258::Scope sw1258(2);   /* MPVR_CPU_SPLIT_1258 */
    settings_armsets_tick();
    g_inSwapScreen = true;
    uintptr_t r = orig_swap_screen(drv);
    g_inSwapScreen = false;
    return r;
}


// The game's aim ray belongs to the character, not the camera: X_Character::updateCrosshair sets the aim start (around Max's
// shoulder), then the target = start + direction x cast length, in three trivial setters. With controller aiming the start is
// moved to the hand (at most 0.8 m from where the game put it) and the targets move with it, so the ray keeps the game's
// direction but starts where the controller is: the crosshair lands where the controller points.
const uint8_t* player_now() {
    static auto fn = (void* (*)())dlsym(g_lib, "_Z25Helper_GetPlayerCharacterv");
    return fn ? (const uint8_t*)fn() : nullptr;
}
// First person: Max's own body (head, face, arms) is not drawn in the eye renders; it only gets in the way of the view (the eye sits
// inside his head, and the arms are animated for a camera behind him, not for the controller). P_Scene::render walks every visible
// P_VirtualObject and asks it for each of its primitive instances (skipping those whose enabled byte at +0x81 is clear), so the
// player's mesh answers with a disabled dummy.
static void* (*orig_get_prim)(void*, int);
static bool is_player_part(void* obj) {  // the object, or one of its ancestors (parent pointer at +0x130), is the player's mesh
    const uint8_t* p = player_now();
    void* mesh = p ? *(void* const*)(p + 0x768) : nullptr;
    for (int d = 0; obj && d < 12; d++) {
        if (obj == mesh) return true;
        obj = *(void* const*)((const uint8_t*)obj + 0x130);
    }
    return false;
}
double g_deathWindowUntil;   // DEV211 diagnostic: set by gun.cpp when an enemy dies
static void newobj_diag(void* self, void* r) {
    static struct { const void* o; double t; } kn[8192]; static int logged;
    const double now = now_s();
    unsigned h = (unsigned)(((uintptr_t)self >> 4) * 2654435761u) & 8191; int slot = -1;
    for (int k = 0; k < 8192; k++) { const unsigned j = (h + k) & 8191; if (kn[j].o == self) { slot = j; break; } if (!kn[j].o) { slot = j; break; } }
    if (slot < 0) return;
    const bool fresh = kn[slot].o != self || now - kn[slot].t > 2.0;
    kn[slot].o = self; kn[slot].t = now;
    gun_note_new_object(self);   // DEV212; DEV904: also an object drawn before the death (the weapon in the dying enemy's hand)
    if (!fresh || now > g_deathWindowUntil || logged >= 160) return;
    logged++;
    auto cname = [](const void* o) -> const char* {
        const void* const* vt = *(const void* const* const*)o; if (!vt) return "?";
        const void* ti = vt[-1]; const char* nm = ti ? *(const char* const*)((const char*)ti + 8) : nullptr; return nm ? nm : "?"; };
    char chain[260] = {0}; int o = 0; const void* a = *(void* const*)((const uint8_t*)self + 0x130);
    for (int d = 0; a && d < 6 && o < 220; d++) { o += snprintf(chain + o, sizeof chain - o, " <- %p %s", a, cname(a)); a = *(void* const*)((const uint8_t*)a + 0x130); }
    const float* wp = (const float*)((const uint8_t*)self + 0xac);
    LOG("MPVR_NEWOBJ_DEV211: %.2f s after death: %s %p enabled %d flags %04x world %.2f %.2f %.2f |%s", g_deathWindowUntil - now > 4.0 ? 0.0 : 4.0 - (g_deathWindowUntil - now), cname(self), self, r ? ((const uint8_t*)r)[0x81] : -1, *(const uint16_t*)((const uint8_t*)self + 0x10c), wp[0], wp[1], wp[2], chain);
}
/* DEV1035: MAX BODY: the body with the head, the arms on the controllers. Bones: 0 hip, 2 neck, 3 head, 13 14 15 16 right arm to gun, 17 18 19 left arm, 20 and 24 the legs' roots */
float g_slv1165[2][2][10]; double g_slvT1165[2][2] = {{-1e9, -1e9}, {-1e9, -1e9}};   /* MPVR_HUD_PATCH_1165 */
extern float g_mbCal[5]; float g_mbHand1035[2][12]; double g_mbHandT1035[2];
static uintptr_t (*orig_as1033)(void*);
static void mb_cross(const float* a, const float* b, float* o) { o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0]; }
static float mb_dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void mb_norm(float* v) { const float l = sqrtf(mb_dot(v, v)); if (l > 1e-6f) { v[0] /= l; v[1] /= l; v[2] /= l; } }
static void mb_turn(const float* a, float cs, float sn, float* v) { float x[3]; mb_cross(a, v, x); const float d = mb_dot(a, v) * (1.f - cs); for (int k = 0; k < 3; k++) v[k] = v[k] * cs + x[k] * sn + a[k] * d; }
/* DEV1041: the test cubes' points in this eye's space (x right, y up, z back) */
void maxbody_points1041(int s, const float* xr, float* b, float* c) {
    const float yc = cosf(-g_refYaw), ys = sinf(-g_refYaw); const float* cam = g_mbCam1041;
    const float d[3] = {xr[0] - g_refPos[0], xr[1] - g_refPos[1], xr[2] - g_refPos[2]}; const float q[3] = {(d[0] * yc + d[2] * ys + g_leanCorr[0]) * g_worldScale, (d[1] + g_leanCorr[1]) * g_worldScale, (-(-d[0] * ys + d[2] * yc) + g_leanCorr[2]) * g_worldScale};
    auto toEye = [&](const float* w, float* o) { const float v[3] = {w[0] - cam[9], w[1] - cam[10], w[2] - cam[11]}; const float sc = g_worldScale > 1e-4f ? 1.f / g_worldScale : 1.f; o[0] = (v[0] * cam[0] + v[1] * cam[1] + v[2] * cam[2]) * sc; o[1] = (v[0] * cam[3] + v[1] * cam[4] + v[2] * cam[5]) * sc; o[2] = -(v[0] * cam[6] + v[1] * cam[7] + v[2] * cam[8]) * sc; };
    float w[3]; for (int k = 0; k < 3; k++) w[k] = g_mbBase1037[k] + q[0] * g_mbR1035[k] + q[1] * g_mbR1035[3 + k] + q[2] * g_mbR1035[6 + k]; toEye(w, b);
    float u[3]; if (g_mbMoved1178) { const float* M = g_mbRoomM1178; const float* h = g_mbHandRoom1041[s]; const float d[3] = {h[0] - M[9], h[1] - M[10], h[2] - M[11]}; for (int k = 0; k < 3; k++) u[k] = d[0] * M[k * 3] + d[1] * M[k * 3 + 1] + d[2] * M[k * 3 + 2]; } else memcpy(u, g_mbHandRoom1041[s], 12); toEye(u, c);
}
static float fit1361(float hNow, float hMax, double tn, float* ref, double* tp) {   /* MPVR_MAXBODY_FIT_DEV1361: standing eye-to-floor reference: up fast, down slowly, a crouch (below 85 %) ignored */
    const float dt = *tp > 0.0 ? fminf(0.2f, (float)(tn - *tp)) : 0.f; *tp = tn; if (hMax < 0.5f || hNow < 0.3f || hNow > 3.f) return *ref > 0.f ? *ref / hMax : 1.f;
    if (*ref <= 0.f) *ref = hNow; else if (hNow > *ref) *ref += (hNow - *ref) * (1.f - expf(-dt / 0.7f)); else if (hNow > 0.85f * *ref) *ref += (hNow - *ref) * (1.f - expf(-dt / 15.f));
    return fminf(1.5f, fmaxf(0.6f, *ref / hMax)); }
/* MPVR_WALK_FORWARD_1359: n samples of 108 floats (9 bones x right, up, forward rows + the place under the neck); feet = bones 4 and 8 */
static bool walk_forward_rec1359(const float* S, int n, float* side, float* front, float* back) {
    *side = 0.f; *front = 1e9f; float carry = 0.f, all = 0.f;
    for (int f = 4; f <= 8; f += 4) { float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
        for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++) { const float v = S[(size_t)i * 108 + f * 12 + 9 + k]; if (!(fabsf(v) < 10.f)) return false; lo[k] = fminf(lo[k], v); hi[k] = fmaxf(hi[k], v); }
        *side = fmaxf(*side, hi[0] - lo[0]); *front = fminf(*front, hi[2] - lo[2]); }
    for (int i = 0; i + 1 < n; i++) { const float* a = S + (size_t)i * 108; const float* b = a + 108; const int f = a[4 * 12 + 10] < a[8 * 12 + 10] ? 4 : 8; const float d = b[f * 12 + 11] - a[f * 12 + 11]; carry += d; all += fabsf(d); }
    *back = all > 1e-4f ? -carry / all : 0.f;   /* 1 = the lower foot always goes backwards under him */
    return n > 4 && *front > 0.25f && *side < 0.5f * *front && *back > 0.4f; }
/* MPVR_MAXWALK_DEV1510: one walk cycle of Max's pelvis and legs out of the game's own animation, for the menu (mp_maxmenu1360.h) */
extern "C" { float g_hwDist1510 = 0.f; }
static void walkrec1510(float (*X)[12], const float* R, const float* U, const float* F, const float* pos, const float* rw, double tn) {
    static int state = -1; char path[600]; snprintf(path, sizeof path, "%s/mpvr_maxwalk1359.bin", g_root);
    if (state < 0) { FILE* f = fopen(path, "rb"); state = f ? 1 : 0; if (f) fclose(f); LOG("MPVR_MAXWALK_DEV1510: the walk for the menu %s", state ? "already recorded" : "not recorded yet: walk / run straight 4 m in a level (MAX BODY)"); }
    if (state == 1) return;
    static std::vector<float> S, D; static float lp[3], dist; static double lt = -1.0;
    const double dtd = tn - lt; if (lt > 0.0 && dtd < 0.005) return;
    if (lt < 0.0 || dtd > 0.1) { lt = tn; memcpy(lp, pos, 12); S.clear(); D.clear(); dist = 0.f; return; }
    const float ws1515 = g_worldScale > 1e-4f ? g_worldScale : 1.f; const float dx = (pos[0] - lp[0]) / ws1515, dz = (pos[2] - lp[2]) / ws1515, step = sqrtf(dx * dx + dz * dz), v = step / (float)dtd; lt = tn; memcpy(lp, pos, 12);
    const float fl = sqrtf(rw[6] * rw[6] + rw[8] * rw[8]); const float cf = step > 1e-5f && fl > 1e-5f ? (dx * rw[6] + dz * rw[8]) / (step * fl * g_worldScale / g_worldScale) : 0.f;
    (void)cf; static float ad1515[2]; float st1515 = 1.f; if (step > 1e-5f) { const float ux = dx / step, uz = dz / step; const float al = sqrtf(ad1515[0] * ad1515[0] + ad1515[1] * ad1515[1]); if (al > 1e-4f) st1515 = (ux * ad1515[0] + uz * ad1515[1]) / al; ad1515[0] = ad1515[0] * 0.9f + ux * 0.1f; ad1515[1] = ad1515[1] * 0.9f + uz * 0.1f; }
    { static double tl1515; if (tn - tl1515 > 2.0 && v > 0.2f) { tl1515 = tn; LOG("MPVR_MAXWALK_REC_DEV1515: the game: %.2f m/s, straight %.2f, %.1f m recorded so far (needs 0.9..4.5 m/s, straight > 0.8, 4 m)", v, st1515, dist); } }
    if (dodge_recent() || v < 0.9f || v > 4.5f || st1515 < 0.8f) {   /* MPVR_MAXWALK_CHECK_DEV1540: never a shootdodge */ if (!S.empty()) { S.clear(); D.clear(); dist = 0.f; } return; }
    static const int kB[9] = {0, 20, 21, 22, 23, 24, 25, 26, 27}; const float* N = X[2] + 9;
    for (int i = 0; i < 9; i++) { const float* m = X[kB[i]]; for (int r = 0; r < 3; r++) { const float* q = m + r * 3; S.push_back(q[0] * R[0] + q[1] * R[1] + q[2] * R[2]); S.push_back(q[0] * U[0] + q[1] * U[1] + q[2] * U[2]); S.push_back(q[0] * F[0] + q[1] * F[1] + q[2] * F[2]); }
        const float o[3] = {m[9] - N[0], m[10] - N[1], m[11] - N[2]}; S.push_back(o[0] * R[0] + o[1] * R[1] + o[2] * R[2]); S.push_back(o[0] * U[0] + o[1] * U[1] + o[2] * U[2]); S.push_back(o[0] * F[0] + o[1] * F[1] + o[2] * F[2]); }
    D.push_back(dist); dist += step;
    if (dist < 4.0f) return;
    const int n = (int)D.size(), st = 108; int best = -1; float be = 1e30f;
    for (int j = n / 4; j < n; j++) { if (D[j] < 0.6f) continue; float e = 0.f; for (int i = 1; i < 9; i++) for (int k = 9; k < 12; k++) { const float d = S[(size_t)j * st + i * 12 + k] - S[i * 12 + k]; e += d * d; } if (e < be) { be = e; best = j; } }
    if (best <= 4) { LOG("MPVR_MAXWALK_DEV1510: no loop found in %d samples, again", n); S.clear(); D.clear(); dist = 0.f; return; }
    { auto walk_ok1540 = [](const float* S, int n, float* hr, float* fh) { float lo = 1e9f, hi = -1e9f, ft = -1e9f; for (int i = 0; i < n; i++) { const float* q = S + (size_t)i * 108; lo = fminf(lo, q[10]); hi = fmaxf(hi, q[10]); ft = fmaxf(ft, fmaxf(q[4 * 12 + 10], q[8 * 12 + 10])); } *hr = hi - lo; *fh = ft; return n > 4 && hi - lo < 0.15f && hi < -0.45f && ft < -1.15f; }; float hr, fh; if (!walk_ok1540(S.data(), best, &hr, &fh)) { LOG("MPVR_MAXWALK_CHECK_DEV1540: game: not a walk (hips move %.2f, highest foot %.2f under the neck): again", hr, -fh); S.clear(); D.clear(); dist = 0.f; return; } }   /* MPVR_MAXWALK_CHECK_DEV1540 */
    { float sd, fr, bk; const bool ok = walk_forward_rec1359(S.data(), best, &sd, &fr, &bk) && be < 0.06f; LOG("MPVR_WALK_FORWARD_1359: game: the feet go %.2f m along his front, %.2f m to the side, backwards while they carry him %.2f, the loop's ends %.3f apart: %s", fr, sd, bk, be, ok ? "a walk forward, taken" : "NOT a walk forward, again"); if (!ok) { S.clear(); D.clear(); dist = 0.f; return; } }
    if (FILE* f = fopen(path, "wb")) { const float loop = D[best]; fwrite("MPVRWK10", 1, 8, f); fwrite(&best, 4, 1, f); fwrite(&loop, 4, 1, f); fwrite(D.data(), 4, (size_t)best, f); fwrite(S.data(), 4, (size_t)best * st, f); fclose(f);
        LOG("MPVR_MAXWALK_DEV1510: the game's walk recorded for the menu: %d samples, one loop %.2f m (pose error %.5f), %.1f m walked at the end", best, loop, be, dist); state = 1; }
    else { LOG("MPVR_MAXWALK_DEV1510: %s not writable", path); state = 1; } }
namespace fpsarms { bool maxrest1592(const float (**x)[12], const float** r, const float** u, const float** f); } using fpsarms::maxrest1592;   /* MPVR_ARM_STEADY_DEV1592 */
static bool prob_due1179(int type);
struct ShT1234 { double t; unsigned f; float eye[3], pl[3], ip[3], hip[3]; }; static ShT1234 g_shT1234[24]; static unsigned g_shN1234;   /* MPVR_BODY_SHAKE_TRACE_1234: the last 24 placements of Max's body */
static void shake_dump1234() {   /* MPVR_BODY_SHAKE_TRACE_1234: written when Max's own body shakes, at most once in 10 s */
    static double last; const double tn = now_s(); if (tn - last < 10.0 || g_shN1234 < 2) return; last = tn;
    const unsigned n = g_shN1234 < 24 ? g_shN1234 : 24; LOG("MPVR_BODY_SHAKE_TRACE_1234: the last %u placements (head = centre of the eyes in tracking space, game = Max's game position, ip = the skin's position, hip = the game's hip before our move):", n);
    for (unsigned i = g_shN1234 - n; i < g_shN1234; i++) { const ShT1234& q = g_shT1234[i % 24]; LOG("MPVR_BODY_SHAKE_TRACE_1234: %.4f s frame %u | head %.3f %.3f %.3f | game %.3f %.3f %.3f | ip %.3f %.3f %.3f | hip %.3f %.3f %.3f", q.t, q.f, q.eye[0], q.eye[1], q.eye[2], q.pl[0], q.pl[1], q.pl[2], q.ip[0], q.ip[1], q.ip[2], q.hip[0], q.hip[1], q.hip[2]); }
}
extern "C" const float* mbarm_get1279(int side);   /* MPVR_MBODY_ARMS_1279 */
static void maxbody_apply1035(void* s) {
    const double tn = now_s(); if (tn - g_mbPlaced1035 > 0.3) return;
    static auto getSkin = (void* (*)(const void*))dlsym(g_lib, "_ZNK3KF218KF_VertexAnimation7getSkinEv"); static auto getSkel = (void* (*)(const void*))dlsym(g_lib, "_ZNK3KF218KF_VertexAnimation11getSkeletonEv"); static auto cnt = (int (*)(const void*))dlsym(g_lib, "_ZNK3KF218KF_VertexAnimation18getBoneMatrixCountEv");
    const uint8_t* pl = player_now(); if (!getSkin || !getSkel || !cnt || !pl) return; const int n = cnt(s); if (n != 28) { static int said; if (!said++) LOG("MPVR_MAXBODY_DEV1035: %d bones, not Max's 28", n); return; }
    void* skin = getSkin(s); void* sk = getSkel(s); float* Ms = *(float**)((uint8_t*)s + 0x194); const float* Bs = *(const float* const*)((uint8_t*)s + 0x174); if (!skin || !sk || !Ms || !Bs) return;
    const uint8_t* mo = (const uint8_t*)((void* (*)(void*, int))(*(void***)skin)[0xd8 / 8])(skin, 0); if (!mo) return; auto bone = (const uint8_t* (*)(void*, int))(*(void***)sk)[0xd8 / 8];
    const float* inv = (const float*)(mo + 0xb8); const float* ip = (const float*)(mo + 0xdc); const float* r = (const float*)(pl + 0x34 + 0x58);
    HostStereoFrame sf{}; if (!host_stereo_frame(&sf)) return;
    float rs[9]; memcpy(rs, r, 36); if (g_mbMoved1178) for (int q = 0; q < 3; q++) for (int k = 0; k < 3; k++) rs[q * 3 + k] = r[q * 3] * g_mbRoomM1178[k] + r[q * 3 + 1] * g_mbRoomM1178[3 + k] + r[q * 3 + 2] * g_mbRoomM1178[6 + k];   /* MPVR_BODY_DOOR_1178 */
    const uint8_t* bn[28]; float X[28][12]; for (int i = 0; i < 28; i++) { bn[i] = bone(sk, i); if (!bn[i]) return; const float* w = (const float*)(bn[i] + 0x88); const float* wp = (const float*)(bn[i] + 0xac); for (int q = 0; q < 3; q++) for (int k = 0; k < 3; k++) X[i][q * 3 + k] = w[q * 3] * inv[k] + w[q * 3 + 1] * inv[3 + k] + w[q * 3 + 2] * inv[6 + k]; for (int k = 0; k < 3; k++) X[i][9 + k] = wp[0] * inv[k] + wp[1] * inv[3 + k] + wp[2] * inv[6 + k] + ip[k]; }
    { const float* pq = (const float*)(pl + 0x34 + 0x7c); ShT1234& q = g_shT1234[g_shN1234++ % 24]; q.t = tn; q.f = g_gmFrame; for (int k = 0; k < 3; k++) { q.eye[k] = 0.5f * (sf.eye[0].pos[k] + sf.eye[1].pos[k]); q.pl[k] = pq[k]; q.ip[k] = ip[k]; q.hip[k] = X[0][9 + k]; } }   /* MPVR_BODY_SHAKE_TRACE_1234 */
    /* Max's axes in the skin's frame, from his hips and neck, without the walk's swing; the neck without its bob */
    static const void* bk; static float Rb[3], Ub[3], NL[3], psi; static double tp; const bool first = bk != s || tn - tp > 0.5; const float dt = first ? 0.f : fminf(0.1f, (float)(tn - tp)); tp = tn; bk = s;
    float Rn[3], Un[3]; for (int k = 0; k < 3; k++) { Rn[k] = X[20][9 + k] - X[24][9 + k]; Un[k] = X[2][9 + k] - X[0][9 + k]; } mb_norm(Rn); mb_norm(Un);
    const float a1 = first ? 1.f : 1.f - expf(-dt / 0.5f), a2 = first ? 1.f : 1.f - expf(-dt / 0.2f); for (int k = 0; k < 3; k++) { Rb[k] += (Rn[k] - Rb[k]) * a1; Ub[k] += (Un[k] - Ub[k]) * a1; NL[k] = X[2][9 + k]; }
    mb_norm(Rb); { const float d = mb_dot(Ub, Rb); for (int k = 0; k < 3; k++) Ub[k] -= d * Rb[k]; } mb_norm(Ub); float Fb[3]; mb_cross(Rb, Ub, Fb); for (int k = 0; k < 3; k++) { Rb[k] = rs[0] * inv[k] + rs[1] * inv[3 + k] + rs[2] * inv[6 + k]; Ub[k] = rs[3] * inv[k] + rs[4] * inv[3 + k] + rs[5] * inv[6 + k]; Fb[k] = rs[6] * inv[k] + rs[7] * inv[3 + k] + rs[8] * inv[6 + k]; }   /* DEV1036: exact, the hips swing */
    /* from the headset's space to Max's right, up, forward, and on to the skin's frame */
    float C[3][3]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) C[i][j] = g_mbR1035[i * 3] * r[j * 3] + g_mbR1035[i * 3 + 1] * r[j * 3 + 1] + g_mbR1035[i * 3 + 2] * r[j * 3 + 2];
    const float yc = cosf(-g_refYaw), ys = sinf(-g_refYaw);
    auto vec = [&](const float* d, float* o) { const float q[3] = {d[0] * yc + d[2] * ys, d[1], -(-d[0] * ys + d[2] * yc)}; float ch[3]; for (int j = 0; j < 3; j++) ch[j] = q[0] * C[0][j] + q[1] * C[1][j] + q[2] * C[2][j]; for (int k = 0; k < 3; k++) o[k] = ch[0] * Rb[k] + ch[1] * Ub[k] + ch[2] * Fb[k]; };
    auto rigChar = [&](const float* p, float* ch) { const float d[3] = {p[0] - g_refPos[0], p[1] - g_refPos[1], p[2] - g_refPos[2]}; const float q[3] = {(d[0] * yc + d[2] * ys + g_leanCorr[0]) * g_worldScale, (d[1] + g_leanCorr[1]) * g_worldScale, (-(-d[0] * ys + d[2] * yc) + g_leanCorr[2]) * g_worldScale}; for (int j = 0; j < 3; j++) ch[j] = q[0] * C[0][j] + q[1] * C[1][j] + q[2] * C[2][j]; };
    const float mid[3] = {0.5f * (sf.eye[0].pos[0] + sf.eye[1].pos[0]), 0.5f * (sf.eye[0].pos[1] + sf.eye[1].pos[1]), 0.5f * (sf.eye[0].pos[2] + sf.eye[1].pos[2])}; float eyeCh[3]; rigChar(mid, eyeCh);
    walkrec1510(X, Rb, Ub, Fb, (const float*)(pl + 0x34 + 0x7c), r, tn);   /* MPVR_MAXWALK_DEV1510 */
    /* DEV1037: the camera's own formula */
    static float maxLast[3], maxBase[3]; static double placedSeen; const float* mpn = (const float*)(pl + 0x34 + 0x7c); if (placedSeen != g_mbPlaced1035) { placedSeen = g_mbPlaced1035; memcpy(maxBase, first ? mpn : maxLast, 12); } memcpy(maxLast, mpn, 12);
    auto skinOf = [&](const float* p, float* o) { const float d[3] = {p[0] - g_refPos[0], p[1] - g_refPos[1], p[2] - g_refPos[2]}; const float q[3] = {(d[0] * yc + d[2] * ys + g_leanCorr[0]) * g_worldScale, (d[1] + g_leanCorr[1]) * g_worldScale, (-(-d[0] * ys + d[2] * yc) + g_leanCorr[2]) * g_worldScale}; float w[3], u[3]; for (int k = 0; k < 3; k++) w[k] = g_mbBase1037[k] + q[0] * g_mbR1035[k] + q[1] * g_mbR1035[3 + k] + q[2] * g_mbR1035[6 + k]; if (g_mbMoved1178) apply_m43(g_mbRoomM1178, w, u); else memcpy(u, w, 12); for (int k = 0; k < 3; k++) o[k] = u[0] * inv[k] + u[1] * inv[3 + k] + u[2] * inv[6 + k] + ip[k]; };
    /* the heading: the head's, 25 degrees of slack */
    { static unsigned hf; const bool once = hf != g_gmFrame; hf = g_gmFrame; const float fr = mb_dot(g_mbF1035, r), fz = mb_dot(g_mbF1035, r + 6); if (once && fr * fr + fz * fz > 0.04f) { const float want = atan2f(fr, fz); float df = want - psi; while (df > 3.14159f) df -= 6.28318f; while (df < -3.14159f) df += 6.28318f; if (first) psi = want; else { const float sl = 0.436f; const float go = df > sl ? df - sl : df < -sl ? df + sl : 0.f; psi += go * (1.f - expf(-0.0139f / 0.12f)); } } }
    const float* c = g_mbCal; const float th = psi + c[3] * 0.0174533f, cs = cosf(th), sn = sinf(th), sz0 = c[4] * 0.01f, cp = cosf(psi), sp = sinf(psi);
    float Rt[3], Ft[3]; memcpy(Rt, Rb, 12); memcpy(Ft, Fb, 12); mb_turn(Ub, cp, sp, Rt); mb_turn(Ub, cp, sp, Ft);
    float Fh[3]; memcpy(Fh, Fb, 12); { const float fr = mb_dot(g_mbF1035, r), fz = mb_dot(g_mbF1035, r + 6); if (fr * fr + fz * fz > 0.04f) { const float a = atan2f(fr, fz); mb_turn(Ub, cosf(a), sinf(a), Fh); } else mb_turn(Ub, cp, sp, Fh); }   /* MPVR_MAXBODY_FIT_DEV1361: the head's own heading */
    float HU1537[3], HF1537[3]; { auto qrot1537 = [](const float* q, const float* v, float* o) { const float x = q[0], y = q[1], z = q[2], w = q[3]; const float t[3] = {2.f * (y * v[2] - z * v[1]), 2.f * (z * v[0] - x * v[2]), 2.f * (x * v[1] - y * v[0])}; o[0] = v[0] + w * t[0] + (y * t[2] - z * t[1]); o[1] = v[1] + w * t[1] + (z * t[0] - x * t[2]); o[2] = v[2] + w * t[2] + (x * t[1] - y * t[0]); }; const float u0[3] = {0.f, 1.f, 0.f}, f0[3] = {0.f, 0.f, -1.f}; float ut[3], ft[3]; qrot1537(sf.eye[0].quat, u0, ut); qrot1537(sf.eye[0].quat, f0, ft); vec(ut, HU1537); vec(ft, HF1537); mb_norm(HU1537); mb_norm(HF1537);
        static double tl1537; if (tn - tl1537 > 5.0) { tl1537 = tn; LOG("MPVR_HEAD_PIVOT_DEV1537: game: the neck under the head's pivot (head up %.2f %.2f %.2f, body up %.2f %.2f %.2f, look %.0f deg down)", HU1537[0], HU1537[1], HU1537[2], Ub[0], Ub[1], Ub[2], -asinf(fmaxf(-1.f, fminf(1.f, mb_dot(HF1537, Ub)))) * 57.3f); } }   /* MPVR_HEAD_PIVOT_DEV1537 */
    float P1541[3]; { const float hu = g_headUp + g_eyeTweak; for (int k = 0; k < 3; k++) P1541[k] = hu * HU1537[k] + g_headFwd * HF1537[k]; const float pu = mb_dot(P1541, Ub); const float hv1326 = hu + 0.10f * (mb_dot(HU1537, Ub) - 1.f) + 0.09f * mb_dot(HF1537, Ub); for (int k = 0; k < 3; k++) P1541[k] += (hv1326 - pu) * Ub[k];   /* MPVR_HEAD_DOWN_1326: the neck by the head's real pivot */ { static double tl1326; if (tn - tl1326 > 5.0) { tl1326 = tn; LOG("MPVR_HEAD_DOWN_1326: game: the eyes %.0f cm over the neck (upright %.0f): looking down the neck and the feet stay", hv1326 * 100.f, hu * 100.f); } } }   /* MPVR_HEAD_PIVOT_DEV1541: the head moves the neck sideways / forward only, the height as calibrated */
    float eyeS[3]; skinOf(mid, eyeS);
    { float e2 = 0.f; for (int k = 0; k < 3; k++) { const float e = eyeS[k] - NL[k]; e2 += e * e; } static double l1177; if (e2 > 2.25f * g_worldScale * g_worldScale && tn - l1177 > 1.0) { l1177 = tn; LOG("MPVR_BODY_DOOR_1177: WRONG PLACE: the head is %.1f m from Max's own neck (the camera in another room %d, the head in the neighbouring room %d)", sqrtf(e2) / g_worldScale, (int)g_mbInMax1177, (int)g_mbMoved1178); if (prob_due1179(2)) LOG("MPVR_PROBLEM_1179: body: Max's body is %.1f m from the head", sqrtf(e2) / g_worldScale); } } float off[3]; for (int k = 0; k < 3; k++) off[k] = eyeS[k] - P1541[k] - NL[k] + 0.01f * (c[0] * Rt[k] + c[1] * Ub[k] + (c[2] - 14.f) * Fh[k]);   /* MPVR_MAXBODY_ORIG_DEV1363: 14 cm behind as before, along the head: centred left/right */   /* MPVR_MAXBODY_FIT_DEV1361: the neck under the centre of the head (was 14 cm behind, along the body) */
    float sz = sz0;   /* MPVR_MAXBODY_ORIG_DEV1363: his size as before (BODY SIZE), no height fit */
    {   /* MPVR_STATURE_GAME_1313: Max's skeleton stands on the game floor: the camera above it = the game's own eye height; at a chosen height his body sized so his soles stay on the floor */
        {   /* MPVR_STRAIGHT_LEGS_1324: standing still = straight legs (before he is measured and sized) */
            const float ws4 = g_worldScale > 1e-4f ? g_worldScale : 1.f; static float pv4[3], w4, L0m4; static double pt4; static bool hv4; static unsigned fr4;
            float lb4 = 0.f; for (int i = 0; i < 28; i++) { const float d[3] = {X[i][9] - NL[0], X[i][10] - NL[1], X[i][11] - NL[2]}; const float u = mb_dot(d, Ub); if (u < lb4) lb4 = u; } const float L4 = -lb4 / ws4;
            if (fr4 != g_gmFrame) { fr4 = g_gmFrame; const float* mp4 = (const float*)(pl + 0x34 + 0x7c); const double dt = tn - pt4; float sp = 0.f;
                if (hv4 && dt > 1e-3 && dt < 0.5) { const float d[3] = {mp4[0] - pv4[0], mp4[1] - pv4[1], mp4[2] - pv4[2]}; sp = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / ws4 / (float)dt; }
                memcpy(pv4, mp4, 12); pt4 = tn; hv4 = true; if (L4 > L0m4) L0m4 = L4; else L0m4 -= (L0m4 - L4) * 0.002f;
                const float* q7 = sf.eye[0].quat; const float hy7 = 0.5f * (sf.eye[0].pos[1] + sf.eye[1].pos[1]); const float nk7 = hy7 - g_floorY1299 - (0.10f * (1.f - 2.f * (q7[0] * q7[0] + q7[2] * q7[2])) + 0.09f * (2.f * (q7[0] * q7[3] - q7[1] * q7[2]))) + 0.10f;
                const bool you7 = !(g_floorOk1299 && g_ph1300 > 50.f) || g_ph1300 * 0.01f - nk7 < 0.21f;   /* MPVR_SEAT_LEGS_1347 */   /* MPVR_FLOOR_POS_1327: straight only while you stand */
                const bool still = sp < 0.25f && L4 > 0.9f * L0m4 && you7; const float k = dt > 0.0 && dt < 0.5 ? 1.f - expf(-(float)dt / 0.15f) : 1.f; w4 += ((still ? 1.f : 0.f) - w4) * k; if (w4 < 0.f) w4 = 0.f; if (w4 > 1.f) w4 = 1.f;
                static double tl4; if (tn - tl4 > 5.0) { tl4 = tn; LOG("MPVR_STRAIGHT_LEGS_1324: game: Max %s (%.2f m/s): legs straight %.0f %%", still ? "stands" : "moves / his own crouch", sp, w4 * 100.f); } }
            g_w1328 = w4; }   /* MPVR_STRAIGHT_AFTER_1328: straightened only after he is measured */
        const float ws = g_worldScale > 1e-4f ? g_worldScale : 1.f; float lb = 0.f; for (int i = 0; i < 28; i++) { const float d[3] = {X[i][9] - NL[0], X[i][10] - NL[1], X[i][11] - NL[2]}; const float u = mb_dot(d, Ub); if (u < lb) lb = u; }
        const float R = g_maxLegR1313 > 1.f && g_maxLegR1313 < 1.6f ? g_maxLegR1313 : 1.08f, L0 = -lb * R / ws;
        static float L0s; if (L0 > 0.6f && L0 < 2.2f) L0s = L0s < 0.6f ? L0 : fmaxf(L0, L0s - 0.00002f);   /* MPVR_STATURE_LEG_1314: his standing leg (the longest seen), not the crouched one */
        if (g_stat1313 >= 150.f) for (int k = 0; k < 3; k++) off[k] -= 0.01f * c[1] * Ub[k];   /* at a chosen height BODY UP is not added */
        static float ofs1327; static int nOf1327; const float fm1327 = mb_dot((const float*)(pl + 0x34 + 0x7c), Ub), sk1327 = mb_dot(NL, Ub) - L0 * ws;   /* MPVR_FLOOR_POS_1327 */
        const float fW1327 = sk1327;   /* MPVR_STRAIGHT_AFTER_1328: his position is not his feet (13 m off): the skeleton floor */
        float nk[3]; for (int k = 0; k < 3; k++) nk[k] = NL[k] + off[k];
        const float de[3] = {eyeS[0] - nk[0], eyeS[1] - nk[1], eyeS[2] - nk[2]}; static float dnR = 0.14f; const float dn = mb_dot(de, Ub) / ws;
        const float hr = 0.5f * (sf.eye[0].pos[1] + sf.eye[1].pos[1]) - g_refPos[1], camUp = (mb_dot(eyeS, Ub) - fW1327) / ws, nat = camUp - hr;
        const float hy1322 = 0.5f * (sf.eye[0].pos[1] + sf.eye[1].pos[1]); const float* q1323 = sf.eye[0].quat; const float nk1323 = hy1322 - g_floorY1299 - (0.10f * (1.f - 2.f * (q1323[0] * q1323[0] + q1323[2] * q1323[2])) + 0.09f * (2.f * (q1323[0] * q1323[3] - q1323[1] * q1323[2]))) + 0.10f;   /* MPVR_CROUCH_GATE_1323: your neck as an eye height (head pitch does not move it) */
        const float dep1323 = g_floorOk1299 && g_ph1300 > 50.f ? g_ph1300 * 0.01f - nk1323 : 0.f; const bool you1322 = dep1323 < 0.06f;   /* MPVR_FEET_GAME_1322: the player stands (not crouched) */
        const bool ok = L0 > 0.6f && L0 < 2.2f && L0 > 0.97f * L0s && fabsf(mb_dot(HF1537, Ub)) < 0.35f && !g_mbMoved1178 && you1322;
        if (ok) { if (dn > 0.02f && dn < 0.4f) dnR += (dn - dnR) * 0.05f; if (nat > 0.9f && nat < 2.4f) g_natGame1313 = g_natGame1313 < 0.8f ? nat : g_natGame1313 + (nat - g_natGame1313) * 0.02f; }
        if (g_stat1313 >= 150.f && L0s > 0.6f) sz = sz0 * fmaxf(0.6f, fminf(1.6f, (g_stat1313 * 0.01f - 0.11f - dnR) / L0s));
        {   /* MPVR_FEET_GAME_1322: sized by where the camera really is: (camera above his floor - eyes above his neck) / his leg = soles on the floor */
            static float Hst, Lst; static int nst; static double tst;
            if (ok && camUp > 0.8f && camUp < 2.6f) { const float a = nst < 30 ? 0.25f : 0.05f; Hst = nst ? Hst + (camUp - Hst) * a : camUp; Lst = nst ? Lst + (L0 - Lst) * a : L0; if (nst < 1000000) nst++; tst = tn; }
            if (nst > 5 && Lst > 0.6f) { const float d1322 = dnR > 0.02f && dnR < 0.4f ? dnR : 0.14f; sz = fmaxf(0.6f, fminf(1.6f, (Hst - d1322 - g_feetUp1327 * 0.01f) / Lst));   /* MPVR_FEET_UP_1325: the soles 4 cm higher */ { static bool l1325; if (!l1325) { l1325 = true; LOG("MPVR_FEET_UP_1325: game: Max sized with his soles %+.0f cm higher (MAX BODY > MAX FEET IN THE GAME, MPVR_FEET_SET_1327)", g_feetUp1327); } }
                static double tl1322; if (tn - tl1322 > 5.0) { tl1322 = tn; LOG("MPVR_FEET_GAME_1322: game: the camera %.2f m above his floor when you stand, eyes %.2f m above his neck, his leg %.2f m: size %.3f = soles on the floor (now camera %.2f m, you %s)", Hst, d1322, Lst, sz, camUp, you1322 ? "standing" : "crouched: held"); } } }
        {   /* MPVR_LEG_IK_1316: his soles under the floor his skeleton stands on (a real crouch): he bends his knees */
            const float Lw = L0 * ws, floorW = fW1327, soleW = mb_dot(nk, Ub) - sz * Lw; static float lift; const float want = L0 > 0.6f && L0 < 2.2f && sz > 0.3f ? fmaxf(0.f, (floorW - soleW) / sz) : 0.f; const float gk1323 = fmaxf(0.f, fminf(1.f, (dep1323 - 0.02f) / 0.04f)); lift += (want * gk1323 - lift) * 0.5f;
            if (ok) { const float o = sk1327 - fm1327; ofs1327 = nOf1327 ? ofs1327 + (o - ofs1327) * 0.05f : o; if (nOf1327 < 1000000) nOf1327++; }   /* MPVR_FLOOR_POS_1327: learned standing */
            { static double tf; if (tn - tf > 5.0) { tf = tn; LOG("MPVR_FLOOR_POS_1327: game: the floor = his position %+.2f m (skeleton says %+.2f m, learned %d), the camera %.2f m above it", ofs1327 / ws, (sk1327 - fm1327) / ws, nOf1327, camUp); } }   /* MPVR_CROUCH_GATE_1323: knees only by your real crouch */
            { static double tg; if (tn - tg > 5.0) { tg = tn; LOG("MPVR_CROUCH_GATE_1323: game: your neck %.0f cm below your height: knees %.0f %% (needed %.0f cm)", dep1323 * 100.f, gk1323 * 100.f, want * sz / ws * 100.f); } }
            const bool stand1321 = L0s > 0.6f && L0 > 0.97f * L0s, own1321 = L0s > 0.6f && L0 < 0.9f * L0s; if (stand1321) legik1316(&X[0][0], nullptr, NL, Ub, Fb, Rb, 0.f, 1, true); { static bool l1321; if (!l1321 && stand1321) { l1321 = true; LOG("MPVR_LEG_CHAIN_1321: game: legs learned from his standing skeleton; his own crouch is not bent again"); } }   /* MPVR_LEG_CHAIN_1321: learned standing; his own crouch is not bent again */
            const float m47 = sz / ws, tr47 = !own1321 ? trunk_part1347(lift * m47) / fmaxf(1e-4f, m47) : 0.f, kn47 = lift - tr47; trunk1347(&X[0][0], Ms, NL, Ub, tr47);   /* MPVR_SEAT_LEGS_1347 */
            { static double t47; if (lift > 0.02f * ws && tn - t47 > 5.0) { t47 = tn; LOG("MPVR_SEAT_LEGS_1347: game: your head %.0f cm lower than your height: the trunk takes %.0f cm, the knees %.0f cm", dep1323 * 100.f, tr47 * m47 * 100.f, kn47 * m47 * 100.f); } }
            { const int sl = g_w1328 > 0.01f && !own1321 && L0s > 0.6f && L0 < 1.1f * L0s ? legstr1324(&X[0][0], Ms, Ub, Fb, g_w1328, 1) : 0; static double ts; if (tn - ts > 5.0) { ts = tn; LOG("MPVR_STRAIGHT_AFTER_1328: game: %d legs straightened after he was measured (leg %.2f m, standing %.2f m)", sl, L0, L0s); } }
            const int lg = kn47 > 0.005f * ws && !own1321 ? legik1316(&X[0][0], Ms, NL, Ub, Fb, Rb, kn47, 1, false) : 0; static double tk; if (lift > 0.02f * ws && tn - tk > 5.0) { tk = tn; LOG("MPVR_LEG_IK_1316: game: crouched: his feet up %.0f cm, %d legs bent (knees forward)", lift * sz / ws * 100.f, lg); } }
        static double tl; if (tn - tl > 5.0) { tl = tn; LOG("MPVR_STATURE_GAME_1313: game: Max %.2f m neck to sole (sole / bone %.3f), eyes %.2f m above his neck, the game's own eyes %.2f m (now %.2f, head %+.0f cm), height %.0f cm: size %.3f (standing leg %.2f m, MPVR_STATURE_LEG_1314)", L0, R, dnR, g_natGame1313, nat, hr * 100.f, g_stat1313, sz, L0s); } }
    { static double tl; if (tn - tl > 5.0) { tl = tn; LOG("MPVR_MAXBODY_ORIG_DEV1363: game: original body (size %.2f, 14 cm behind along the head %.2f %.2f %.2f), original arms, FPS palms on his wrists", sz, Fh[0], Fh[1], Fh[2]); } }
    auto place = [&](float* m) { for (int q = 0; q < 3; q++) { mb_turn(Ub, cs, sn, m + q * 3); for (int k = 0; k < 3; k++) m[q * 3 + k] *= sz; } float d[3] = {m[9] - NL[0], m[10] - NL[1], m[11] - NL[2]}; mb_turn(Ub, cs, sn, d); for (int k = 0; k < 3; k++) m[9 + k] = NL[k] + d[k] * sz + off[k]; };
    for (int i = 0; i < 28; i++) { place(Ms + i * 12); place(X[i]); }
    /* the head out of the camera's way */
    extern float g_mbShow; auto fold = [&](int b, const float* at) { float* m = Ms + b * 12; for (int k = 0; k < 9; k++) m[k] = (k % 4 == 0) ? 0.001f : 0.f; for (int k = 0; k < 3; k++) m[9 + k] = at[k]; }; float chest[3]; memcpy(chest, X[4] + 9, 12); fold(3, X[2] + 9); if (g_mbShow > 0.5f || (dodge_view::back1430 && (dodge_view::active || now_s() - dodge_view::lastActiveT < 0.4))) for (int b = 0; b < 28; b++) if (b < 13 || b >= 20) fold(b, chest);   /* MPVR_DODGE_ARMS_DEV1432: backward dodge = ARMS + HANDS */   /* DEV1036: into the chest */
    auto setM = [&](int i, const float* Q, const float* p) { const float* B = Bs + i * 12; float* m = Ms + i * 12; for (int q = 0; q < 3; q++) for (int k = 0; k < 3; k++) m[q * 3 + k] = B[q * 3] * Q[k] + B[q * 3 + 1] * Q[3 + k] + B[q * 3 + 2] * Q[6 + k]; for (int k = 0; k < 3; k++) m[9 + k] = B[9] * Q[k] + B[10] * Q[3 + k] + B[11] * Q[6 + k] + p[k]; };
    /* DEV1041: the hands once a frame, for both eyes */
    { static unsigned lf; static bool have; static float lastH[2][3]; if (lf != g_gmFrame) { lf = g_gmFrame; for (int q = 0; q < 2; q++) { memcpy(g_mbLatch1041[q], g_mbHand1035[q], 36); const float* h = sf.hand[q].pos; const float dx = h[0] - lastH[q][0], dy = h[1] - lastH[q][1], dz = h[2] - lastH[q][2]; if (have && dx * dx + dy * dy + dz * dz < 0.04f) { g_mbLatch1041[q][0] += dx; g_mbLatch1041[q][1] += dy; g_mbLatch1041[q][2] += dz; } memcpy(lastH[q], h, 12); } have = true; } }
    /* the arms */
    static double tl; const bool logNow = tn - tl > 5.0; if (logNow) tl = tn;
    float Xr[28][12]; const float (*XA)[12] = X; static float sh1592[2][3]; static double shT1592 = -1.0; static unsigned shF1592; const bool shNew = shF1592 != g_gmFrame, shFirst = tn - shT1592 > 0.5; const float shDt = shNew && !shFirst ? fminf(0.1f, (float)(tn - shT1592)) : 0.f; if (shNew || shFirst) { shF1592 = g_gmFrame; shT1592 = tn; }
    float Rm[3], Fm[3]; memcpy(Rm, Rb, 12); memcpy(Fm, Fb, 12); mb_turn(Ub, cs, sn, Rm); mb_turn(Ub, cs, sn, Fm); mb_norm(Rm); mb_norm(Fm);
    { const float (*x0)[12]; const float *r0, *u0, *f0; if (maxrest1592(&x0, &r0, &u0, &f0)) { XA = Xr; static const int kA[6] = {13, 14, 15, 17, 18, 19}; for (int b : kA) for (int q = 0; q < 4; q++) { float v[3]; for (int k = 0; k < 3; k++) v[k] = x0[b][q * 3 + k] - (q == 3 ? x0[2][9 + k] : 0.f); const float a = mb_dot(v, r0) * sz, bb = mb_dot(v, u0) * sz, cc = mb_dot(v, f0) * sz;
            for (int k = 0; k < 3; k++) Xr[b][q * 3 + k] = a * Rm[k] + bb * Ub[k] + cc * Fm[k] + (q == 3 ? X[2][9 + k] : 0.f); } } if (logNow) LOG("MPVR_ARM_STEADY_DEV1592: the sleeves from his %s pose, the shoulders eased", XA == X ? "LIVE" : "rest"); }   /* MPVR_ARM_STEADY_DEV1592 */
    auto steady1592 = [&](int side, const float* s0, float* o) { float v[3]; for (int k = 0; k < 3; k++) v[k] = s0[k] - X[2][9 + k]; const float w[3] = {mb_dot(v, Rm), mb_dot(v, Ub), mb_dot(v, Fm)}; const float e = shFirst ? 1.f : 1.f - expf(-shDt / 0.6f); float* c0 = sh1592[side]; for (int k = 0; k < 3; k++) c0[k] += (w[k] - c0[k]) * e;
        static double tl2[2]; if (tn - tl2[side] > 5.0) { tl2[side] = tn; LOG("MPVR_ARM_STEADY_DEV1592: shoulder %d: the game's pose %.1f %.1f %.1f cm, used %.1f %.1f %.1f cm", side, w[0] * 100.f, w[1] * 100.f, w[2] * 100.f, c0[0] * 100.f, c0[1] * 100.f, c0[2] * 100.f); }
        for (int k = 0; k < 3; k++) o[k] = X[2][9 + k] + c0[0] * Rm[k] + c0[1] * Ub[k] + c0[2] * Fm[k]; };
    for (int side = 0; side < 2; side++) {
        if (tn - g_mbHandT1035[side] > 0.3) continue; const float* rec = g_mbLatch1041[side]; const int ua = side ? 13 : 17, la = side ? 14 : 18, ha = side ? 15 : 19;
        float ch[3]; rigChar(rec, ch); float t[3], f[3], nn[3]; skinOf(rec, t); { const float o[3] = {t[0] - ip[0], t[1] - ip[1], t[2] - ip[2]}; for (int j = 0; j < 3; j++) g_mbHandRoom1041[side][j] = o[0] * inv[j * 3] + o[1] * inv[j * 3 + 1] + o[2] * inv[j * 3 + 2]; } vec(rec + 3, f); vec(rec + 6, nn); mb_norm(f); { const float bk = (side ? 0.045f : 0.015f) * sz; for (int k = 0; k < 3; k++) t[k] -= f[k] * bk; }   /* MPVR_MAXBODY_ELBOW_DEV1362: his cuff ends at our wrist */
        const float* lpL = (const float*)(bn[la] + 0x7c); const float* lpH = (const float*)(bn[ha] + 0x7c); const float L10 = sqrtf(mb_dot(lpL, lpL)) * sz, L20 = sqrtf(mb_dot(lpH, lpH)) * sz; if (L10 < 0.01f || L20 < 0.01f) continue;
        const float* S0r = XA[ua] + 9; float Sl[3], Sr[3]; if (!side) steady1592(0, X[17] + 9, Sl); const float* S = Sl; if (side) { extern float g_rhMove1590[3]; const float* N = X[2] + 9; float v[3]; for (int k = 0; k < 3; k++) v[k] = X[17][9 + k] - N[k]; const float a = mb_dot(v, Rm);   /* MPVR_RIGHT_SHOULDER_DEV1591 */
            for (int k = 0; k < 3; k++) Sr[k] = X[17][9 + k] - 2.f * a * Rm[k] + 0.01f * (g_rhMove1590[0] * Rt[k] + g_rhMove1590[1] * Ub[k] + g_rhMove1590[2] * Ft[k]); { const float t0[3] = {Sr[0], Sr[1], Sr[2]}; steady1592(1, t0, Sr); } S = Sr; if (logNow) LOG("MPVR_RIGHT_SHOULDER_DEV1591: game: his right shoulder %.1f %.1f %.1f cm -> the left's mirror + own move %.2f %.2f %.2f", 100.f * (Sr[0] - X[13][9]), 100.f * (Sr[1] - X[13][10]), 100.f * (Sr[2] - X[13][11]), g_rhMove1590[0], g_rhMove1590[1], g_rhMove1590[2]); }
        float Sa1279[3]; const float* A1279 = mbarm_get1279(side); for (int k = 0; k < 3; k++) { Sa1279[k] = S[k] + 0.01f * (A1279[1] * Rt[k] + A1279[0] * Ub[k] + A1279[2] * Ft[k]); t[k] += 0.01f * (A1279[7] * Rt[k] + A1279[6] * Ub[k]); } S = Sa1279;   /* MPVR_MBODY_ARMS_1279: his shoulder and cuff moved */
        if (logNow) LOG("MPVR_MBODY_ARMS_1279: game arm %d: shoulder %.0f %.0f %.0f elbow %.0f %.0f %.0f wrist %.0f %.0f cm, turn %.0f twist %.0f deg", side, A1279[0], A1279[1], A1279[2], A1279[3], A1279[4], A1279[5], A1279[6], A1279[7], A1279[8], A1279[9]);
        float d[3] = {t[0] - S[0], t[1] - S[1], t[2] - S[2]}; const float dl = sqrtf(mb_dot(d, d)); if (dl < 0.02f) continue; float dn[3] = {d[0] / dl, d[1] / dl, d[2] / dl};
        const float kk = dl > (L10 + L20) * 0.98f ? fminf(1.6f, dl / ((L10 + L20) * 0.98f)) : 1.f, L1 = L10 * kk, L2 = L20 * kk;
        const float so = side ? 0.7f : -0.7f; float pole[3]; for (int k = 0; k < 3; k++) pole[k] = Rt[k] * so - Ft[k] * 0.3f - Ub[k]; { const float pd = mb_dot(pole, dn); for (int k = 0; k < 3; k++) pole[k] -= pd * dn[k]; if (mb_dot(pole, pole) < 0.04f) { for (int k = 0; k < 3; k++) pole[k] = Rt[k] * so - Ft[k] * 0.5f; const float q = mb_dot(pole, dn); for (int k = 0; k < 3; k++) pole[k] -= q * dn[k]; } } mb_norm(pole); if (A1279[8] != 0.f) { const float an = A1279[8] * 0.0174533f * (side ? 1.f : -1.f), ca = cosf(an), sa = sinf(an); float cx[3]; mb_cross(dn, pole, cx); for (int k = 0; k < 3; k++) pole[k] = pole[k] * ca + cx[k] * sa; mb_norm(pole); }   /* MPVR_MBODY_ARMS_1279: arm turn */
        const float reach = fminf(dl, (L1 + L2) * 0.999f), aa = fminf(L1, fmaxf(-L1, (L1 * L1 + reach * reach - L2 * L2) / (2.f * reach))), he = sqrtf(fmaxf(0.f, L1 * L1 - aa * aa));
        float E[3], d1[3], d2[3], h[3]; for (int k = 0; k < 3; k++) { E[k] = S[k] + dn[k] * aa + pole[k] * he; d1[k] = E[k] - S[k]; d2[k] = t[k] - E[k]; } mb_norm(d1); mb_norm(d2); mb_cross(pole, dn, h); mb_norm(h);
        float k1_1279 = kk, k2_1279 = kk, kq1279 = kk; const float tw1279 = A1279[9] * 0.0174533f * (side ? 1.f : -1.f); if (A1279[3] != 0.f || A1279[4] != 0.f || A1279[5] != 0.f) { for (int k = 0; k < 3; k++) { E[k] += 0.01f * (A1279[4] * Rt[k] + A1279[3] * Ub[k] + A1279[5] * Ft[k]); d1[k] = E[k] - S[k]; d2[k] = t[k] - E[k]; } k1_1279 = sqrtf(mb_dot(d1, d1)) / L10; k2_1279 = sqrtf(mb_dot(d2, d2)) / L20; mb_norm(d1); mb_norm(d2); }   /* MPVR_MBODY_ARMS_1279: the elbow moved, each bone its own length */
        float hR[3]; { const float* Er = XA[la] + 9; const float* Wr = XA[ha] + 9; float dr[3], pr[3]; for (int k = 0; k < 3; k++) { dr[k] = Wr[k] - S0r[k]; pr[k] = Er[k] - S0r[k]; } mb_norm(dr); { const float q = mb_dot(pr, dr); for (int k = 0; k < 3; k++) pr[k] -= q * dr[k]; } if (mb_dot(pr, pr) < 1e-6f * sz * sz) for (int k = 0; k < 3; k++) pr[k] = Rt[k] * so - Ft[k] * 0.3f - Ub[k]; { const float q = mb_dot(pr, dr); for (int k = 0; k < 3; k++) pr[k] -= q * dr[k]; } mb_norm(pr); mb_cross(pr, dr, hR); mb_norm(hR); }
        auto remap = [&](int b, int c, const float* zn, float* Qo) { float zr[3], yr[3], hr[3], yn[3], hn[3]; for (int k = 0; k < 3; k++) zr[k] = XA[c][9 + k] - XA[b][9 + k]; mb_norm(zr); { const float q = mb_dot(hR, zr); for (int k = 0; k < 3; k++) hr[k] = hR[k] - q * zr[k]; } mb_norm(hr); mb_cross(zr, hr, yr);
            { const float q = mb_dot(h, zn); for (int k = 0; k < 3; k++) hn[k] = h[k] - q * zn[k]; } mb_norm(hn); mb_cross(zn, hn, yn); if (tw1279 != 0.f) { const float ca = cosf(tw1279), sa = sinf(tw1279); for (int k = 0; k < 3; k++) { const float a0 = hn[k], b0 = yn[k]; hn[k] = a0 * ca + b0 * sa; yn[k] = b0 * ca - a0 * sa; } }
            for (int r = 0; r < 3; r++) { const float* v = XA[b] + r * 3; const float a = mb_dot(v, hr), bb = mb_dot(v, yr), cc = mb_dot(v, zr); float o[3]; for (int k = 0; k < 3; k++) o[k] = a * hn[k] + bb * yn[k] + cc * zn[k]; const float st = (kq1279 - 1.f) * mb_dot(o, zn); for (int k = 0; k < 3; k++) Qo[r * 3 + k] = o[k] + st * zn[k]; } };   /* MPVR_MAX_ARM_DEV1365: from his own pose, the true segment */
        float Q[9]; kq1279 = k1_1279; remap(ua, la, d1, Q); setM(ua, Q, S); kq1279 = k2_1279; remap(la, ha, d2, Q); setM(la, Q, E);
        {   /* MPVR_HUD_PATCH_1165: the drawn forearm back into the tracking space (skinOf is one rotation, scale and shift) */
            const float z0[3] = {0.f, 0.f, 0.f}; float b0[3], A[3][3]; skinOf(z0, b0); for (int i = 0; i < 3; i++) { const float u[3] = {i == 0 ? 1.f : 0.f, i == 1 ? 1.f : 0.f, i == 2 ? 1.f : 0.f}; skinOf(u, A[i]); for (int k = 0; k < 3; k++) A[i][k] -= b0[k]; }
            const float s2 = mb_dot(A[0], A[0]); if (s2 > 1e-8f && mb_dot(rec, rec) > 1e-6f) {   /* MPVR_HUD_PLACE_1167: no hand recorded yet = 0 0 0 */ float* o = g_slv1165[1][side]; const float dE[3] = {E[0] - b0[0], E[1] - b0[1], E[2] - b0[2]}, dW[3] = {t[0] - b0[0], t[1] - b0[1], t[2] - b0[2]}; const float s1 = sqrtf(s2);
                for (int i = 0; i < 3; i++) { o[i] = mb_dot(dE, A[i]) / s2; o[3 + i] = mb_dot(dW, A[i]) / s2; o[6 + i] = mb_dot(h, A[i]) / s1; } o[9] = kk; g_slvT1165[1][side] = tn;
                static double tl1165[2]; if (tn - tl1165[side] > 10.0) { tl1165[side] = tn; LOG("MPVR_HUD_PATCH_1165: game sleeve %d: cuff %.3f %.3f %.3f (the hand record %.3f %.3f %.3f: 2-6 cm away = the spaces agree), elbow %.3f %.3f %.3f", side, o[3], o[4], o[5], rec[0], rec[1], rec[2], o[0], o[1], o[2]); } } }
        { static double tl1365[2]; if (tn - tl1365[side] > 5.0) { tl1365[side] = tn; LOG("MPVR_MAX_ARM_DEV1365: game arm %d: bones turned from his own pose (the elbow joined), stretch %.2f", side, kk); } }
        const float nd = mb_dot(nn, f); for (int k = 0; k < 3; k++) nn[k] -= nd * f[k]; mb_norm(nn); float y[3]; mb_cross(f, nn, y); for (int k = 0; k < 3; k++) { Q[k] = nn[k] * sz; Q[3 + k] = y[k] * sz; Q[6 + k] = f[k] * sz; } setM(ha, Q, t); fold(ha, t);   /* MPVR_MAXBODY_FPSHANDS_DEV1359: his hand (no finger bones) folded into the wrist: our hand is drawn there */
        if (g_mbShow > 1.5f) fold(ua, E); if (g_mbShow > 2.5f) { fold(ua, t); fold(la, t); }   /* DEV1039 */
        if (side) { const float* lr = (const float*)(bn[16] + 0x58); const float* lp = (const float*)(bn[16] + 0x7c); float G[9], gp[3]; for (int q = 0; q < 3; q++) for (int k = 0; k < 3; k++) G[q * 3 + k] = lr[q * 3] * Q[k] + lr[q * 3 + 1] * Q[3 + k] + lr[q * 3 + 2] * Q[6 + k]; for (int k = 0; k < 3; k++) gp[k] = lp[0] * Q[k] + lp[1] * Q[3 + k] + lp[2] * Q[6 + k] + t[k]; setM(16, G, gp); }
        if (logNow) LOG("MPVR_MAXBODY_DEV1035: arm %d shoulder %.3f %.3f %.3f elbow %.3f %.3f %.3f hand %.3f %.3f %.3f stretch %.2f lengths %.3f %.3f char hand %.3f %.3f %.3f", side, S[0], S[1], S[2], E[0], E[1], E[2], t[0], t[1], t[2], kk, L10, L20, ch[0], ch[1], ch[2]);
    }
    if (logNow) LOG("MPVR_MAXBODY_DEV1035: skin frame R %.2f %.2f %.2f U %.2f %.2f %.2f F %.2f %.2f %.2f neck %.3f %.3f %.3f hip %.3f %.3f %.3f eye char %.3f %.3f %.3f heading %.0f inv %.2f %.2f %.2f pos %.2f %.2f %.2f", Rb[0], Rb[1], Rb[2], Ub[0], Ub[1], Ub[2], Fb[0], Fb[1], Fb[2], NL[0], NL[1], NL[2], X[0][9], X[0][10], X[0][11], eyeCh[0], eyeCh[1], eyeCh[2], psi * 57.3f, inv[0], inv[1], inv[2], ip[0], ip[1], ip[2]);
}
/* DEV1038: before each eye */
static void* g_mbS1038; static float g_mbRaw1038[28 * 12]; static double g_mbRawT1038; static int g_mbCalls1038, g_mbEyes1038;
void maxbody_reapply1038() {
    g_mbEyes1038++; static double tl; const double tn = now_s(); static unsigned f0; if (tn - tl > 5.0) { LOG("MPVR_MAXBODY_DEV1038: in %.1f s: animateSkin %d, eyes %d, game frames %u", tn - tl, g_mbCalls1038, g_mbEyes1038, g_gmFrame - f0); tl = tn; g_mbCalls1038 = g_mbEyes1038 = 0; f0 = g_gmFrame; }
    { static int st1143 = -1; static double t1143; int why = 0; const uint8_t* pl3 = player_now(); void* me3 = pl3 ? *(void* const*)(pl3 + 0x768) : nullptr; static auto lod3 = (void* (*)(const void*, int))dlsym(g_lib, "_ZNK3KF222KF_VertexAnimationLODs12getLODObjectEi");   /* MPVR_ARMS_GONE_TRACE_1143 */
      if (g_handsModel < 1.5f || !g_isInGame || !*g_isInGame) why = -1; else if (!g_mbS1038) why = 1; else if (tn - g_mbRawT1038 > 0.2) why = 2; else if (!pl3) why = 3; else if (!me3 || !lod3) why = 4; else if (lod3(me3, 0) != g_mbS1038) why = 5;
      if (why != st1143) { static const char* const kW[7] = {"not in MAX BODY game", "the arms on the hands", "no body skin yet", "the game did not skin Max's body for 0.2 s", "no player", "no mesh", "the game draws another LOD of the body than the one moved"}; if (st1143 >= -1) LOG("MPVR_ARMS_GONE_TRACE_1143: %s -> %s (the last lasted %.2f s)", kW[st1143 + 1 < 0 ? 0 : st1143 + 1], kW[why + 1], st1143 == -1 && t1143 == 0.0 ? 0.0 : tn - t1143); st1143 = why; t1143 = tn; } }
    if (g_handsModel < 1.5f || !g_mbS1038 || tn - g_mbRawT1038 > 0.2) return; const uint8_t* pl = player_now(); if (!pl) return; void* mesh = *(void* const*)(pl + 0x768); static auto lod = (void* (*)(const void*, int))dlsym(g_lib, "_ZNK3KF222KF_VertexAnimationLODs12getLODObjectEi"); if (!mesh || !lod || lod(mesh, 0) != g_mbS1038) return;
    float* Ms = *(float**)((uint8_t*)g_mbS1038 + 0x194); if (!Ms) return; 
}
void rag1599_skin(void* s);   /* MPVR_RAGDOLL_DEV1599 */
void rag1607_pre(void* s); void rag1607_moved(const void* o);   /* MPVR_RAGDOLL_KEEP_DEV1607 */
static uintptr_t (*orig_ea1607)(void*); static uintptr_t hk_ea1607(void* s) { rag1607_pre(s); return orig_ea1607(s); }
static uintptr_t (*orig_sr1607)(void*); static uintptr_t hk_sr1607(void* o) { const uintptr_t r = orig_sr1607(o); rag1607_moved(o); return r; }
/* MPVR_PROBLEM_1179 */
static bool prob_due1179(int type) { static double l[8]; const double t = now_s(); if (t - l[type] < 3.0) return false; l[type] = t; return true; }
static void prob_shake1179(void* s) {   /* once a frame for each skinned body: a hip that turns back nearly every frame is shaking; walking, falling and hits never do that */
    struct Sh { void* s; unsigned f; double t, win; float p[2][3], v[2][3]; int rev; float amp; }; static Sh tb[48]; const double tn = now_s(); Sh* e = nullptr; Sh* old = &tb[0];
    for (Sh& q : tb) { if (q.s == s) { e = &q; break; } if (q.t < old->t) old = &q; }
    if (e && e->f == g_gmFrame) return;
    static auto getSkel = (void* (*)(const void*))dlsym(g_lib, "_ZNK3KF218KF_VertexAnimation11getSkeletonEv"); static auto cnt = (int (*)(const void*))dlsym(g_lib, "_ZNK3KF218KF_VertexAnimation18getBoneMatrixCountEv");
    if (!getSkel || !cnt) return; const int nb = cnt(s); if (nb < 20 || nb > 64) return; const float* Ms = *(float* const*)((const uint8_t*)s + 0x194); void* sk = getSkel(s); if (!Ms || !sk) return;
    const uint8_t* b0 = ((const uint8_t* (*)(void*, int))(*(void***)sk)[0xd8 / 8])(sk, 0); if (!b0) return; const float* now[2] = {(const float*)(b0 + 0xac), Ms + 9};
    const bool fresh = !e || tn - e->t > 0.2; if (!e) { e = old; e->s = s; }
    if (fresh) { e->win = tn; e->rev = 0; e->amp = 0.f; memset(e->v, 0, sizeof e->v); for (int i = 0; i < 2; i++) memcpy(e->p[i], now[i], 12); }
    else { bool r = false; for (int i = 0; i < 2; i++) { float v[3], d = 0.f, a2 = 0.f, b2 = 0.f; for (int k = 0; k < 3; k++) { v[k] = now[i][k] - e->p[i][k]; d += v[k] * e->v[i][k]; a2 += v[k] * v[k]; b2 += e->v[i][k] * e->v[i][k]; } if (a2 > 6.4e-5f && b2 > 6.4e-5f && a2 < 1.f && d < -0.5f * sqrtf(a2 * b2)) { r = true; e->amp = fmaxf(e->amp, sqrtf(a2)); } memcpy(e->v[i], v, 12); memcpy(e->p[i], now[i], 12); }
        if (r) e->rev++; if (tn - e->win > 1.0) { if (e->rev >= 12 && prob_due1179(1)) LOG("MPVR_PROBLEM_1179: shaking: %s went back and forth %d times in a second (up to %.1f cm a frame), hip at %.2f %.2f %.2f", is_player_part(s) ? "Max's own body" : "a character", e->rev, 100.f * e->amp, now[0][0], now[0][1], now[0][2]); if (e->rev >= 12 && is_player_part(s)) shake_dump1234(); e->win = tn; e->rev = 0; e->amp = 0.f; } }
    e->f = g_gmFrame; e->t = tn; }
static void prob_eyes1179(int e, const float* at, const HostStereoFrame& sf) {   /* after each eye: did both eyes see the same world */
    static int dr[2]; static float pos[2][3]; dr[e] = g_eyeDraws; memcpy(pos[e], at, 12); if (e == 0) return; static double since; const double tn = now_s();
    float d2 = 0.f, h2 = 0.f; for (int k = 0; k < 3; k++) { const float a = pos[1][k] - pos[0][k], b = sf.eye[1].pos[k] - sf.eye[0].pos[k]; d2 += a * a; h2 += b * b; } const float got = sqrtf(d2), want = sqrtf(h2) * g_worldScale;
    const int lo = dr[0] < dr[1] ? dr[0] : dr[1], hi = dr[0] < dr[1] ? dr[1] : dr[0]; const bool far1 = fabsf(got - want) > 0.02f * fmaxf(1.f, g_worldScale), less = hi > 60 && lo * 2 < hi;
    if (!far1 && !less) { since = 0.0; return; } if (since == 0.0) since = tn; if (tn - since > 0.3 && prob_due1179(0)) LOG("MPVR_PROBLEM_1179: stereo: %s for %.1f s: left eye %d objects, right eye %d, eyes %.1f cm apart (headset %.1f)", far1 ? "the eyes are in wrong places" : "one eye sees much less", tn - since, dr[0], dr[1], 100.f * got, 100.f * want); }
static uintptr_t as_inner1179(void* s); static uintptr_t hk_as1033(void* s) { const uintptr_t r = as_inner1179(s); if (g_overrideOn) prob_shake1179(s); return r; }
static uintptr_t as_inner1179(void* s) { rag1599_skin(s); if (g_handsModel > 1.5f && is_player_part(s)) { const uintptr_t r = orig_as1033(s); g_mbCalls1038++; { float* Ms = *(float**)((uint8_t*)s + 0x194); static auto cnt = (int (*)(const void*))dlsym(g_lib, "_ZNK3KF218KF_VertexAnimation18getBoneMatrixCountEv"); if (Ms && cnt && cnt(s) == 28) { memcpy(g_mbRaw1038, Ms, sizeof g_mbRaw1038); g_mbS1038 = s; g_mbRawT1038 = now_s(); } } { static double bad1359 = -10.0; const double t9 = now_s(); if (t9 - bad1359 > 0.7) { maxbody_apply1035(s);   /* MPVR_BODY_SOUND_1359 */
        float* M9 = *(float**)((uint8_t*)s + 0x194); if (M9 && g_mbS1038 == s) { int b9 = -1; for (int i = 0; i < 28 * 12 && b9 < 0; i++) if (!(fabsf(M9[i]) < 1e4f)) b9 = i;
            if (b9 >= 0) { bool raw = true; for (int i = 0; i < 28 * 12 && raw; i++) raw = fabsf(g_mbRaw1038[i]) < 1e4f; LOG("MPVR_BODY_SOUND_1359: bone %d of Max's body has a broken number (%g): the body would vanish; %s, placed afresh in 0.7 s", b9 / 12, M9[b9], raw ? "the game's own pose put back" : "the game's own pose is broken too"); if (raw) memcpy(M9, g_mbRaw1038, sizeof g_mbRaw1038); bad1359 = t9; } } } }
    return r; } return orig_as1033(s); }
static void* hk_get_prim(void* self, int i) {
    void* r = orig_get_prim(self, i);
    { int gun_live_bullets(); bool gun_near_live_bullet(const void*, float); void gun_note_bullet_mesh(const void*); if (r && i == 0 && gun_live_bullets() > 0 && gun_near_live_bullet(self, 0.15f)) gun_note_bullet_mesh(self); }   /* DEV911 / DEV912: 9.10 measurement off */
    newobj_diag(self, r);
    if (!g_overrideOn || g_hideBody < 0.5f || g_firstPerson < 0.5f || (g_cineRender && !g_cineHideBody)) return r;
    if(r && gun_hide_enemy_mesh(self)){
        uint8_t* f=(uint8_t*)r+0x81;
        if(*f&&g_nHidden<512){g_hiddenFlag[g_nHidden]=f;g_hiddenOld[g_nHidden++]=*f;*f=0;}
        return r; // existing restore_hidden_prims restores the exact flag after each eye
    }
    if (g_probeRec) { bool k = false; for (int q = 0; q < g_nProbeObjs; q++) if (g_probeObjs[q] == self) k = true; if (!k && g_nProbeObjs < 64) g_probeObjs[g_nProbeObjs++] = self; }
    bool hide = is_player_part(self) && (g_handsModel < 1.5f || ::g_mbShow > 2.5f);   /* MPVR_DODGE_ARMS_DEV1432: the backward dodge folds the body (above), the arms stay */   /* MPVR_DODGE_BODY_DEV1429 MPVR_DODGE_BACK_DEV1430 */
    { static double l1429; if (is_player_part(self) && g_handsModel > 1.5f && hide && now_s() - l1429 > 2.0) { l1429 = now_s(); LOG("MPVR_DODGE_BODY_DEV1429: shoot-dodge: MAX BODY hidden (the eye was inside it)"); } }   /* DEV1033: MAX BODY draws his own mesh */
    for (int k = 0; k < g_nPlayerWs; k++) {   // the main drawn part of each weapon object: the shallowest object the scene asks for under its root
        const void* wo = *(void* const*)((const uint8_t*)g_playerWs[k] + 0x2c8);
        if (!wo || self == wo) continue;
        int depth = 1;
        const void* a = *(void* const*)((const uint8_t*)self + 0x130);
        while (a && a != wo && depth < 12) { a = *(void* const*)((const uint8_t*)a + 0x130); depth++; }
        if (a == wo && (g_wsPartRoot[k] != wo || !g_wsPart[k] || depth < g_wsPartDepth[k])) { g_wsPart[k] = self; g_wsPartRoot[k] = wo; g_wsPartDepth[k] = depth; }
    }
    if (g_objLog && g_eyeShot) {
        const uint8_t* vb = *(const uint8_t* const*)((const uint8_t*)self + 0x164);
        const uint8_t* ve = *(const uint8_t* const*)((const uint8_t*)self + 0x16c);
        const float* wp = (const float*)((const uint8_t*)self + 0xac);
        const float* lp = (const float*)((const uint8_t*)self + 0x7c);
        auto cname = [](const void* o) -> const char* {
            const void* const* vt = *(const void* const* const*)o;
            if (!vt) return "?";
            const void* ti = vt[-1];
            const char* nm = ti ? *(const char* const*)((const char*)ti + 8) : nullptr;
            return nm ? nm : "?";
        };
        char chain[240] = {0};
        { int o = 0; const void* a = *(void* const*)((const uint8_t*)self + 0x130); for (int d = 0; a && d < 6 && o < 200; d++) { o += snprintf(chain + o, sizeof chain - o, " <- %p %s", a, cname(a)); a = *(void* const*)((const uint8_t*)a + 0x130); } }
        LOG("lookup%s: %s %p (%d inst) #%d enabled %d hide %d | world %.2f %.2f %.2f local %.2f %.2f %.2f |%s", g_probeHideAll ? "(probe)" : "", cname(self), self, vb ? (int)((ve - vb) / 0x84) : 0, i, r ? ((const uint8_t*)r)[0x81] : -1, (int)hide, wp[0], wp[1], wp[2], lp[0], lp[1], lp[2], chain);
    }
    if (g_objLog) {
        static void* seen[64];
        static int nseen;
        bool known = false;
        for (int k = 0; k < nseen; k++) if (seen[k] == self) known = true;
        if (!known && nseen < 64) { seen[nseen++] = self; LOG("scene object %p: %s", self, hide ? "player's body (hidden)" : "drawn"); }
    }
    if (hide && g_objLog) {
        const uint8_t* vb = *(const uint8_t* const*)((const uint8_t*)self + 0x164);
        const uint8_t* ve = *(const uint8_t* const*)((const uint8_t*)self + 0x16c);
        static int lastLog; if (lastLog++ % 40 == 0) LOG("player mesh %p: %d instances; #%d inst %p enabled %d material %p", self, vb ? (int)((ve - vb) / 0x84) : 0, i, r, r ? ((const uint8_t*)r)[0x81] : -1, r ? *(void* const*)((const uint8_t*)r + 0x18) : nullptr);
    }
    int keep = (int)g_keepPrim;
    if (hide && g_probeHideAll) keep = -1;
    else if (hide && g_keepPrim < -1.5f) keep = -1;   // the hand mesh is not drawn (moved off his body it comes out stretched and torn); the weapon object is its own object and stays
    if (hide) g_hideCalls++;
    if (hide && r && i != keep && !(!g_probeHideAll && (((int)g_keepMask >> i) & 1))) {  // the scene skips an instance whose enabled byte is clear; it is put back right after the eye render
        uint8_t* f = (uint8_t*)r + 0x81;
        if (*f && g_nHidden < 512) { g_hiddenFlag[g_nHidden] = f; g_hiddenOld[g_nHidden++] = *f; *f = 0; g_hideDone++; }
    }
    if (g_probeOnly && self == g_probeOnly && r) {
        uint8_t* f = (uint8_t*)r + 0x81;
        if (*f && g_nHidden < 512) { g_hiddenFlag[g_nHidden] = f; g_hiddenOld[g_nHidden++] = *f; *f = 0; }
    }
    return r;
}

// The 3D crosshair marker is cast from the camera ray (position a, direction b) by X_Character::update2DAiming; with controller aiming it is given the
// controller's ray instead. The character's own aim points (start, target: setAimStartPoint/setAimTargetPoint/setClampedAimTargetPoint) are left alone: the game
// turns Max to face them and walks relative to that facing, and moving them to the controller (which earlier rounds did, to steer the bullets) made him drift
// round while the grip was held. Bullets no longer need them (hk_ws_create gives them the controller's frame); what is left of the game's own aim is the marker, which
// can sit a few degrees above the controller's ray, and nothing in the headset shows it.
static uintptr_t (*orig_update2d)(void*, const float*, const float*, uintptr_t, uintptr_t, uintptr_t);
static uintptr_t hk_update2d(void* self, const float* a, const float* b, uintptr_t d, uintptr_t e, uintptr_t f) {
    if ((const uint8_t*)self == player_now() && g_aimOverride) {
        // keep the magnitude of the game's own direction vector, point it along the controller
        float bl = sqrtf(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
        float nb[3] = {g_aimDirP[0] * bl, g_aimDirP[1] * bl, g_aimDirP[2] * bl};
        float na[3] = {g_aimOriginW[0] - g_aimDirP[0] * 3.5f, g_aimOriginW[1] - g_aimDirP[1] * 3.5f, g_aimOriginW[2] - g_aimDirP[2] * 3.5f};
        return orig_update2d(self, na, nb, d, e, f);
    }
    return orig_update2d(self, a, b, d, e, f);
}

// The game's own aim dot is a small object in the world (X_Crosshair, cast along the game's aim and pulled onto enemies by its auto-aim). With controller aiming the
// shots follow the controller whatever the dot does, so it only misleads: it sits a few degrees off the aim line and jumps to enemies the shots do not go to. It is
// left out of the eye renders then (the aim line shows where shots go); the game still runs it. With AIM WITH = RIGHT STICK the game aims, auto-aim included, and the
// dot is drawn as usual. A null object is what the function returns when the dot is not shown.
static void* (*orig_xh_render)(void*, bool);
static void* hk_xh_render(void* self, bool b) {
    void* r = orig_xh_render(self, b);   // the game still places it; it just is not drawn
    if (r && g_overrideOn && g_aimActive) {
        if (g_objLog) { static unsigned n; if (n++ % 120 == 0) LOG("aim dot left out of the eye render (object %p)", r); }
        return nullptr;
    }
    if (r && g_objLog && g_overrideOn) { static unsigned n; if (n++ % 120 == 0) LOG("aim dot drawn in the eye render (object %p, controller aim %d)", r, (int)g_aimActive); }
    return r;
}

// The game's screen tint: MaxPayne_HUDFadeLayer::updateLayer (every HUD frame) mixes the active fades and flashes (red when Max is hit, to and from black)
// and, when the result is visible, switches on a full-screen sprite coloured with it: colour at +0x1bc (r, g, b, a as floats 0..255) of the object at layer+0x100;
// when nothing is active it switches the sprite off. In the stereo world the sprite stays off and the colour is drawn over both eyes (draw_tint).
static void (*orig_fade_layer_update)(void*, float);
static void hk_fade_layer_update(void* self, float f) {
    uint8_t* sprite = *(uint8_t* const*)((const uint8_t*)self + 0x100);
    float* col = sprite ? (float*)(sprite + 0x1bc) : nullptr;
    if (col) col[3] = -1.f;   // the layer writes the colour only while it shows the sprite; a leftover -1 says it did not
    orig_fade_layer_update(self, f);
    if (!col) return;
    bool visible = col[3] >= 0.f;
    if (visible && g_objLog) { static unsigned lg; if (g_gmFrame - lg > 20) { lg = g_gmFrame; LOG("screen tint: r %.0f g %.0f b %.0f a %.0f (stereo frame %d)", col[0], col[1], col[2], col[3], (int)g_stereoWorldFrame); } }
    if (!g_stereoOn || !(g_stereoWorldFrame || g_cineFrame)) return;   // anything else (cutscenes shown flat) keeps the game's own sprite
    if (visible) {
        for (int k = 0; k < 4; k++) g_tint[k] = fminf(fmaxf(col[k] / 255.f, 0.f), 1.f);
        g_tintFrame = g_gmFrame;
        void** vt = *(void***)sprite;
        ((void (*)(void*, int))vt[5])(sprite, 0);   // what the layer does itself when there is nothing to show
    } else {
        g_tint[3] = 0.f;
    }
}

// The camera's follow target (X_CameraTarget*, a sub-object of the character) is what the player camera really follows; remember it,
// together with the byte offset between it and Helper_GetPlayerCharacter()'s pointer when the two agree.
static uintptr_t (*orig_pc_update)(void*, void*, void*, uintptr_t, uintptr_t, uintptr_t);
static uintptr_t hk_pc_update(void* self, void* target, void* tu, uintptr_t d, uintptr_t e, uintptr_t f) {
    g_camTarget = target;
    g_pcFrame = g_gmFrame;
    return orig_pc_update(self, target, tu, d, e, f);
}

// MPVR_HUD_MODE_DEV24: HUD MODE (VR menu > WRIST HUD) decides which HUD is drawn. The game's own HUD switch is MaxPayne_HUDMode +0x128 (set only by
// its EnableHUD message); MaxPayne_HUDMode::update multiplies the alpha of the gauge sprites (health, painkillers, ammo, weapon inventory) by it, while
// the message texts (tips, objectives, pickups) use the separate game-mode visibility and stay. CLASSIC HUD: the game's value; WRIST HUD and OFF: 0,
// only while update runs, so saves and everything else keep reading the game's own value. Nothing is drawn over the screen.
static void (*orig_hud_update)(void*, float);
static void (*orig_hud_enable)(void*, const void*);
static int g_hudGameEnable = -1;   // the game's own switch, -1 = not seen yet
static void hk_hud_enable(void* self, const void* msg) { orig_hud_enable(self, msg); g_hudGameEnable = *((const uint8_t*)self + 0x128); }
static void hk_hud_update(void* self, float t) {
    uint8_t* f = (uint8_t*)self + 0x128;
    if (g_hudGameEnable < 0) g_hudGameEnable = *f;
    const bool classic = (g_wristHudMode > .5f && g_wristHudMode < 1.5f) || !g_stereoOn;   // without the VR view there is no wrist to show it on
    *f = classic ? (uint8_t)g_hudGameEnable : 0;
    orig_hud_update(self, t);
    *f = (uint8_t)g_hudGameEnable;   // an EnableHUD received during the update has already updated g_hudGameEnable
}
static void install_hud_mode() {
    static const char kUpdate[] = "_ZN16MaxPayne_HUDMode6updateEf", kEnable[] = "_ZN16MaxPayne_HUDMode7receiveEPK33MaxPayne_HUDModeMessage_EnableHUD";
    void* u = dlsym(g_lib, kUpdate);
    void* e = dlsym(g_lib, kEnable);
    if (!u || !e || hook_symbol_size(g_libName, kEnable) < 20 || hook_symbol_size(g_libName, kUpdate) < 20) { LOG("MPVR_HUD_MODE_DEV24: HUD functions not found, HUD MODE only switches the wrist HUD"); return; }
    const bool okE = hook_trampoline(e, (void*)hk_hud_enable, (void**)&orig_hud_enable);
    const bool okU = okE && hook_trampoline(u, (void*)hk_hud_update, (void**)&orig_hud_update);
    LOG("MPVR_HUD_MODE_DEV24: hooks EnableHUD %d update %d", (int)okE, (int)okU);
}

static void install_stereo() {
    char p[PROP_VALUE_MAX] = {0};
    __system_property_get(WARVR_PROP("stereo"), p);
    g_stereoOn = g_xr ? p[0] != '0' : p[0] == '1';
    p[0] = 0;
    __system_property_get(WARVR_PROP("scale"), p);
    if (p[0] && atof(p) > 0) g_worldScale = (float)atof(p);
    LOG("stereo world rendering: %s, world scale %.2f units per metre", g_stereoOn ? "on" : "off", g_worldScale);
    if (!g_stereoOn) return;

    fn_getCamera = (GetCameraFn)sym("_ZN20X_LevelRuntimeCamera9getCameraEv");
    fn_invalidate = (InvalidateFn)sym("_ZN12P_BaseObject18invalidateMatricesEv");
    fn_levelInit = (LevelInitFn)sym("_ZNK17MaxPayne_GameMode18isLevelInitializedEv");
    prop_float(WARVR_PROP("fullaspect"), &g_fullAspect);
    prop_float(WARVR_PROP("scale3d"), &g_scale3d);   // read now: the target is created during start-up, before the per-frame poll
    if (void* r = dlsym(g_lib, "_Z15SafeSetViewportiijj")) hook_trampoline(r, (void*)hk_safe_viewport, (void**)&orig_safe_viewport);
    if (void* r = dlsym(g_lib, "_Z18GenerateBackBufferii")) hook_trampoline(r, (void*)hk_gen_back_buffer, (void**)&orig_gen_back_buffer);
    bool all = fn_getCamera && fn_invalidate && fn_levelInit && vrhands_scene::install();
    if (void* r = dlsym(g_lib, "_ZN3KF218KF_VertexAnimation13executeAlwaysEv")) LOG("MPVR_RAGDOLL_KEEP_DEV1607: the picture test hook %d", (int)hook_trampoline(r, (void*)hk_ea1607, (void**)&orig_ea1607));
    if (void* r = dlsym(g_lib, "_ZN24X_LevelRuntimeObjectBase20updateSecondaryRoomsEv")) LOG("MPVR_RAGDOLL_KEEP_DEV1607: the rooms hook %d", (int)hook_trampoline(r, (void*)hk_sr1607, (void**)&orig_sr1607));
    if (void* r = dlsym(g_lib, "_ZN3KF218KF_VertexAnimation11animateSkinEv")) { const bool ok1033 = hook_trampoline(r, (void*)hk_as1033, (void**)&orig_as1033); LOG("MPVR_MAXBODY_DEV1035: animateSkin hook %d", (int)ok1033); }
    door1182_install();   /* MPVR_DOOR_BOTH_1182 */
    if (void* r = sym("_ZN17MaxPayne_GameMode10renderModeEv")) all &= hook_trampoline(r, (void*)hk_gm_render, (void**)&orig_gm_render);
    else all = false;
    if (void* r = dlsym(g_lib, "_ZN8P_Driver10swapScreenEv")) hook_trampoline(r, (void*)hk_swap_screen, (void**)&orig_swap_screen);
    if (void* r = dlsym(g_lib, "_ZN21MaxPayne_PlayerCamera6updateEPK14X_CameraTargetRK12X_TimeUpdate"))
        hook_trampoline(r, (void*)hk_pc_update, (void**)&orig_pc_update);
    if (void* r = dlsym(g_lib, "_ZN11X_Character14update2DAimingERK17M_Vector3TemplateIfES3_"))
        hook_trampoline(r, (void*)hk_update2d, (void**)&orig_update2d);
    if (void* r = dlsym(g_lib, "_ZN11X_Crosshair17getObjectToRenderEb"))
        LOG("hook X_Crosshair::getObjectToRender: %d", (int)hook_trampoline(r, (void*)hk_xh_render, (void**)&orig_xh_render));
    if (void* r = dlsym(g_lib, "_ZN21MaxPayne_HUDFadeLayer11updateLayerEf"))
        LOG("hook MaxPayne_HUDFadeLayer::updateLayer: %d", (int)hook_trampoline(r, (void*)hk_fade_layer_update, (void**)&orig_fade_layer_update));
    install_hud_mode();   // MPVR_HUD_MODE_DEV24
    gun_install();
    vr_scope::install();
    if (void* r = dlsym(g_lib, "_ZNK15P_VirtualObject20getPrimitiveInstanceEi")) LOG("hook P_VirtualObject::getPrimitiveInstance: %d", (int)hook_trampoline(r, (void*)hk_get_prim, (void**)&orig_get_prim));
    if (void* r = sym("_ZN8P_Camera7prepareEv")) all &= hook_trampoline(r, (void*)hk_cam_prepare, (void**)&orig_cam_prepare);
    else all = false;
    if (void* r = sym("_ZN8P_Camera8validateEv")) all &= hook_trampoline(r, (void*)hk_cam_validate, (void**)&orig_cam_validate);
    else all = false;
    if (!all) { LOG("stereo: hooks failed, staying flat"); g_stereoOn = false; return; }

    glGenFramebuffers(1, &g_eyeFbo);
    g_eyeFboMain = g_eyeFbo;
    LOG("MPVR_SCOPE_FBO_09555: eye framebuffer %u always redirected (optic render cannot reach the left eye)", g_eyeFbo);
    vignette_init();
    tint_init();
    if (!g_xr) {
        glGenTextures(2, g_hlEyeTex);
        for (int e = 0; e < 2; e++) {
            glBindTexture(GL_TEXTURE_2D, g_hlEyeTex[e]);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, g_w, g_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        }
    }
}

// ---- loading screens ------------------------------------------------------------------------------
// The game swaps buffers once per loading step (thousands of times). Waiting for the headset's next
// display frame on every one of those makes a load take minutes, so while X_ProgressBar::advance is
// running we only present about 20 times a second.

static int g_loading;
static bool g_ldForceNew;   // DEV293: the game is loading a saved game
static uintptr_t (*orig_sg_load_file)(void*, const void*, bool);
char g_loadSaveName[128];   // DEV771
static uintptr_t hk_sg_load_file(void* self, const void* name, bool b) { g_ldForceNew = true; { const char* n771 = name ? *(const char* const*)((const uint8_t*)name + 8) : nullptr; const char* b771 = n771 ? strrchr(n771, 47) : nullptr; snprintf(g_loadSaveName, sizeof g_loadSaveName, "%s", b771 ? b771 + 1 : n771 ? n771 : ""); } { void gun_items_load(const char*); gun_items_load(g_loadSaveName); }   /* DEV780 */ LOG("MPVR_LOADGAME_DEV293: a saved game is loaded (%s)", g_loadSaveName); return orig_sg_load_file(self, name, b); }
static int g_ldSteps; static double g_ldFirst, g_ldLast; static const void* g_ldPlayer0; static const void* g_framePlayer;   // DEV280: Max of the last game frame   // DEV278: the loading burst being counted
static uintptr_t (*orig_progress_advance)(void*, const char*, float);
static uintptr_t hk_progress_advance(void* self, const char* text, float progress) {
    // Log a one-line summary of each load (steps and duration) once it has been quiet for a second.
    const double t = now_s();
    if (!g_ldSteps) { g_ldFirst = t; g_ldPlayer0 = g_framePlayer; { void holster_snapshot(); void holster_level_reset(); void gun_level_reset(); holster_snapshot(); holster_level_reset(); gun_level_reset(); } }   // DEV284: reset at once (a new level must not see the old state)   // DEV280: never ask the game for Max while it loads   // DEV278: the end is judged in the game frame (load_end_check)
    g_ldSteps++;
    g_ldLast = t;
    g_loading++;
    uintptr_t r = orig_progress_advance(self, text, progress);
    g_loading--;
    return r;
}



static void load_end_check() {   // DEV278 / MPVR_LEVEL_RESET_0910: once a loading burst is over, a new level resets the holsters; a save does not
    if (!g_ldSteps) {   // DEV280: in the game frame only
        g_framePlayer = player_now();
        if (g_ldForceNew && g_framePlayer) { g_ldForceNew = false; { void holster_level_reset(); void gun_level_reset(); holster_level_reset(); gun_level_reset(); LOG("MPVR_LOAD_HANDS_DEV759: a load without a loading bar: hands and holsters reset"); { void gun_sound_rebind1203(const char*); gun_sound_rebind1203("a load without a loading bar"); } } void gun_enc_level_reset(); gun_enc_level_reset(); }   // DEV293: a load without a loading bar
        return;
    }
    const void* p = player_now(); const bool newLevel = !p || p != g_ldPlayer0 || g_ldSteps >= 20 || g_ldForceNew;   // DEV293: a loaded saved game is always new   // DEV289: a save is a step or two, a load many   // DEV284: the first game frame after the burst
    { void gun_sound_rebind1203(const char*); gun_sound_rebind1203("load finished"); }   /* MPVR_SOUND_REBIND_1203 */
    LOG("load finished: %d steps in %.1f s -> %s", g_ldSteps, g_ldLast - g_ldFirst, newLevel ? "new level: holsters reset" : "same level (a save): holsters put back");
    const bool wasLoad1437 = g_ldForceNew; g_ldSteps = 0; g_framePlayer = p; g_ldForceNew = false;
    if (!newLevel) { void holster_restore(); holster_restore(); }
    else { void gun_enc_level_reset(); gun_enc_level_reset(); if (wasLoad1437) { bool holster_apply_save1437(const char*); extern char g_loadSaveName[128]; holster_apply_save1437(g_loadSaveName); } }   // DEV289   /* MPVR_SAVE_HOLSTERS_DEV1437 */
}
// Starts a snap turn when the right stick is pushed sideways (and re-arms when it returns to the middle).
static void snap_poll() {
    if (g_cinePrev && !g_stereoWorldPrev && !g_cineMenuOn) {   // MPVR_CINE_TURN_DEV30C: a story scene in VR: the right stick turns the view with the TURNING settings of play
        if (cutscene_camera::original(g_cutsceneMode)) return; // original direction follows the film, not the stick
        static double lastC;
        static bool armedC = true;
        const double tc = now_s();
        const float dtc = lastC > 0 ? (float)fmin(0.1, tc - lastC) : 0.f;
        lastC = tc;
        HostInput ci;
        host_get_input(&ci);
        const float cx = g_snapDeg < -0.5f || g_panelOpen || g_ceStickBusy || g_lighterStickBusy ? 0.f : ci.axes[2];   /* MPVR_TURN_OFF_1204 */
        if (g_snapDeg <= 0.f) { if (fabsf(cx) > 0.2f) g_cineTurn += (cx > 0 ? 1.f : -1.f) * (fabsf(cx) - 0.2f) / 0.8f * g_turnSpeed * 0.0174533f * dtc; }
        else {
            if (armedC && fabsf(cx) > 0.7f) { armedC = false; g_cineTurn += (cx > 0 ? 1.f : -1.f) * g_snapDeg * 0.0174533f; g_blinkFrames = 3; }
            if (fabsf(cx) < 0.3f) armedC = true;
        }
        return;
    }
    if (!g_stereoWorldPrev) return;
    static double lastT;
    double t = now_s();
    float dt = lastT > 0 ? (float)(t - lastT) : 0.f;
    lastT = t;
    if (dt > 0.1f) dt = 0.1f;
    HostInput in;
    host_get_input(&in);
    float x = g_snapDeg < -0.5f || g_ceStickBusy || g_lighterStickBusy ? 0.f : in.axes[2];   /* MPVR_TURN_OFF_1204 */
    if (g_inject.active && fabsf(g_inject.axes[2]) > fabsf(x)) x = g_inject.axes[2];
    { extern bool gun_item_edit_active(); bool armory_calib_active(); bool am_grab_edit_active(); if (gun_item_edit_active() || armory_calib_active() || am_grab_edit_active()) x = 0.f; }   /* DEV512 */   // DEV325 / DEV388: the right stick moves the held item / calibrates
    if (g_snapDeg <= 0.f) {   // smooth turning: with controller aiming the right stick never reaches the game (it carries the aim), so it turns the body frame here
        if (g_aimActive && fabsf(x) > 0.2f) turn_about_head((x > 0 ? 1.f : -1.f) * (fabsf(x) - 0.2f) / 0.8f * g_turnSpeed * 0.0174533f * dt);
        return;
    }
    static bool armed = true;
    if (armed && fabsf(x) > 0.7f && g_aimActive) {  // controller aiming: the body heading turns at once, the game camera follows unseen
        armed = false;
        turn_about_head((x > 0 ? 1.f : -1.f) * g_snapDeg * 0.0174533f);
        g_blinkFrames = 3;
    }
    if (armed && fabsf(x) > 0.7f && !g_snapActive && !g_aimActive) {
        armed = false;
        g_snapActive = true;
        g_snapDir = x > 0 ? 1 : -1;
        g_snapTicks = 0;
        g_snapStartYaw = g_snapLastYaw;
    }
    if (fabsf(x) < 0.3f) armed = true;
}

// The options panel and the saved settings live in settings.cpp.

static void swap_buffers_impl() {
    static double t0 = now_s();
    g_frame++;
    poll_inject();
    snap_poll();
    load_end_check();   // DEV278
    panel_poll();
    if (!g_snapActive && g_blinkFrames > 0) g_blinkFrames--;
    if (g_frame % 120 == 0) {
        double t = now_s();
        LOG("frame %llu  (%.1f fps)", (unsigned long long)g_frame, 120.0 / (t - t0));
        t0 = t;
    }
    if (g_dev) { trace_poll(); trace_aspect_poll(); }
    {   // MPVR_PERF_09543: frame timing for tests on the headset, every 5 s in logcat ("MPVR_PERF_09543"; PULL_PERF_LOG.bat)
        static double last = 0, winT = 0, maxDt = 0, sumDt = 0;
        static int frames = 0, slow = 0;
        static unsigned wallTests0 = 0;
        const double t = now_s();
        if (last > 0) { const double dt = t - last; sumDt += dt; if (dt > maxDt) maxDt = dt; if (dt > 1.5 / 72.0) slow++; frames++; }
        last = t;
        if (winT == 0) winT = t;
        if (t - winT >= 5.0 && frames > 0) {
            LOG("MPVR_PERF_09543: %.1f fps, frame %.2f ms avg / %.2f ms max, %d frames over 20.8 ms, hands %.2f ms/frame, wall tests %.1f/frame, %s",
                frames / (t - winT), sumDt / frames * 1000.0, maxDt * 1000.0, slow, vrhands::g_perfHandsMs / frames, (eyewall::tests - wallTests0) / (double)frames,
                g_cineMenuOn ? "menu" : (g_stereoWorldPrev ? "play" : "flat/cutscene"));
            vrhands::g_perfHandsMs = 0; wallTests0 = eyewall::tests; winT = t; frames = 0; slow = 0; maxDt = 0; sumDt = 0;
        }
    }

    trace_frame_end();
    if (g_xr) {
        static double lastPresent;
        double t = now_s();
        if (g_loading > 0 && t - lastPresent < 0.05) return;  // loading: skip most presents instead of blocking
        lastPresent = t;
        cinemenu_frame();   // MPVR_CINEMENU_DEV31: the city behind this frame's menu
        subtitles_draw(g_fbo, g_w, g_h);
        { void mpe_pc_tick(); mpe_pc_tick(); }   // MPVR_PCLEVEL_DEV1050: the PC editor link, in the menu too
        { void calprof_tick1358(); calprof_tick1358(); }   /* MPVR_CALPROF_DEV1358: the weapon calibration per hands model */
        host_game_frame_end(g_color, (g_stereoWorldFrame || g_cineFrame || g_ownWorld) && !(g_snapBlink > 0.5f && (g_snapActive || g_blinkFrames > 0)));
        g_stereoWorldPrev = g_stereoWorldFrame;
        g_stereoWorldFrame = false;
        g_cinePrev = g_cineFrame;
        g_cineFrame = false;
        g_ownWorld = false;
        if (!host_game_frame_begin()) {
            g_exit = true;
            // The closed-source NVEventAppMain may keep looping after the native
            // host receives APP_CMD_DESTROY. Only when Android truly destroys the
            // Activity, terminate the orphaned process so Quest can relaunch.
            // Never do this on PAUSE/STOP/headset removal.
            // host_game_frame_begin() on MPVR host v0.2.3 returns false only
            // after Android requested Activity destruction (not on pause).
            { void chapvid_cancel929(const char*); chapvid_cancel929("app closed"); }   /* DEV929 */   // MPVR_CHAPVIDEO_DEV256: an unfinished firefight is not kept
            if (flashback_rec::s_active) flashback_rec::stop();   // MPVR_FLASHBACK_REC_DEV60: a recording in progress gets a playable file
            LOG("MPVR_CZ_EXIT_0924: Android DESTROY, leaving native game loop");
            fflush(nullptr);
            _exit(0);
        }
        HostInput in;
        host_get_input(&in);
        // Recenter: hold the left thumbstick click for 0.8 s (a plain click is easy to hit by accident), or use the Meta button's own
        // recenter. Both thumbsticks together open the options panel instead.
        static bool prevRecenter, longDone;
        static double pressT;
        in.recenter = in.recenter && !holster_discman_l3() && !holster_weapon_l3() && !(!(g_isInGame && *g_isInGame) && armory::s_held[0] >= 0);   /* MPVR_NO_L3_RECENTER_DEV1196: the house, a weapon in the left hand */   /* DEV921 */   // MPVR_MUSIC_DEV19: the stick click is play / pause while the Discman is held
        if (in.recenter && !prevRecenter) { pressT = now_s(); longDone = false; }
        if (in.recenter && !longDone && !(in.buttons & 0x20) && now_s() - pressT > 0.8) {
            longDone = true;
            g_recenterReq = true;
            host_recenter_screen();
            cinemenu_rig::r.panelPlaced = false;   // MPVR_CINEMENU_ENV_DEV52: recenter puts the menu panel in front again
            LOG("recenter");
        }
        prevRecenter = in.recenter;
        if (host_take_recenter_event()) { g_recenterReq = true; host_recenter_screen(); cinemenu_rig::r.panelPlaced = false; }
    } else {
        g_stereoWorldPrev = g_stereoWorldFrame;
        g_stereoWorldFrame = false;
        g_cinePrev = g_cineFrame;
        g_cineFrame = false;
    }
}

static void hk_swap_buffers() {
    swap_buffers_impl();
    if (g_clearDepthOnSwap) clear_depth_stencil();
}







static void (*real_glDrawElements)(GLenum, GLsizei, GLenum, const void*);
static void (*real_glDrawArrays)(GLenum, GLint, GLsizei);   /* MPVR_DRAW_ARRAYS_1251 */
static void (*real_glClear)(GLbitfield);
static void (*real_glBlendFunc)(GLenum, GLenum);
static void (*real_glBlendFuncSeparate)(GLenum, GLenum, GLenum, GLenum);
static void (*real_glDepthMask)(GLboolean);   // DEV319
static bool g_depthWrite = true;   // DEV319: the game's own glDepthMask
bool ragna_in_club();   // DEV319 (gun.cpp, ragna_dancer.h)
static GLenum g_blendSrc = GL_ONE, g_blendDst = GL_ZERO;   // the game's own glBlendFunc (the GL default until it sets one)

static void hk_glClear(GLbitfield m) {
    if (g_traceFrames > 0) LOG("clear mask=0x%x fbo=%u", m, g_boundFbo_fwd);
    MDLOG("  clear mask=%x fb=%u redirect=%u", m, g_boundFbo_fwd, g_redirectFbo);
    if ((((g_stereoWorldPrev || g_cinePrev) && (g_boundFbo_fwd == 0 || g_boundFbo_fwd == g_fbo || (g_eyeFbo && g_boundFbo_fwd == g_eyeFbo)))) && (m & GL_COLOR_BUFFER_BIT) && !g_redirectFbo) {
        // The 2D picture (HUD) is composited over the stereo world, so its background must be transparent: it holds premultiplied colour (see
        // hk_glDrawElements), so nothing but (0,0,0,0) is "nothing".
        GLfloat cc[4];
        glGetFloatv(GL_COLOR_CLEAR_VALUE, cc);
        glClearColor(0.f, 0.f, 0.f, 0.f);
        real_glClear(m);
        glClearColor(cc[0], cc[1], cc[2], cc[3]);
        return;
    }
    real_glClear(m);
}
static void real_glClear_fwd(GLbitfield m) { if (real_glClear) real_glClear(m); else glClear(m); }
static void hk_glBlendFunc(GLenum sfactor, GLenum dfactor) { g_blendSrc = sfactor; g_blendDst = dfactor; real_glBlendFunc(sfactor, dfactor); }
static void hk_glDepthMask(GLboolean f) { g_depthWrite = f; real_glDepthMask(f); }   // DEV319
#include "capture_stub.h"

bool gore1183_draw(unsigned mode, int count, unsigned type, const void* idx);   /* MPVR_GORE_1183 (gore_game1183.h) */
/* MPVR_DRAW_COUNT_1248 */
namespace dc1248 { static bool on; static double tl; static int draws, blended, ad, ab; static long long av, avB;   /* MPVR_DRAW_ARRAYS_1251 */ static long long tris, trisB; struct P { unsigned p; int d, b; long long t; }; static P ps[24]; static int np;
static void count(GLenum mode, GLsizei n) { if (!on) return; GLint pr = 0; glGetIntegerv(GL_CURRENT_PROGRAM, &pr); const bool bl = glIsEnabled(GL_BLEND); const long long t = mode == GL_TRIANGLES ? n / 3 : n > 2 ? n - 2 : 0;
    draws++; tris += t; if (bl) { blended++; trisB += t; } int k = -1; for (int i = 0; i < np; i++) if (ps[i].p == (unsigned)pr) { k = i; break; } if (k < 0 && np < 24) { k = np++; ps[k] = P{(unsigned)pr, 0, 0, 0}; } if (k >= 0) { ps[k].d++; ps[k].t += t; if (bl) ps[k].b++; } }
static void arrays(GLsizei n) { if (!on) return; ad++; av += n; if (glIsEnabled(GL_BLEND)) { ab++; avB += n; } }
static void begin() { const double t = now_s(); if (t - tl < 5.0) return; tl = t; on = true; draws = blended = 0; ad = ab = 0; av = avB = 0; tris = trisB = 0; np = 0; }
static void end() { if (!on) return; on = false; P s[24]; memcpy(s, ps, sizeof s); std::sort(s, s + np, [](const P& a, const P& b) { return a.t > b.t; }); char b[512]; int o = 0;
    for (int i = 0; i < np && i < 6; i++) o += snprintf(b + o, sizeof b - o, " | prog %u: %d draws (%d blended) %lld tris", s[i].p, s[i].d, s[i].b, s[i].t);
    LOG("MPVR_DRAW_COUNT_1248: one eye of the game: %d draws (%d blended), %lld triangles (%lld blended), %d programs%s", draws, blended, tris, trisB, np, b);
    LOG("MPVR_DRAW_ARRAYS_1251: one eye of the game, glDrawArrays: %d draws (%d blended), %lld vertices (%lld blended)", ad, ab, av, avB); } }
static void hk_glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* idx) {
    if (g_overrideOn) { g_eyeDraws++; dc1248::count(mode, count); }
    if (g_mdTrace > 0 && !g_overrideOn) { GLint vp[4]; glGetIntegerv(GL_VIEWPORT, vp); MDLOG("  draw n=%d fb=%u blend=%x/%x vp=%d,%d,%d,%d", (int)count, g_boundFbo_fwd, g_blendSrc, g_blendDst, vp[0], vp[1], vp[2], vp[3]); }
    if (g_inSwapScreen && g_stereoOn && g_isInGame && *g_isInGame && g_isInMenu && !*g_isInMenu) return;  // touch-control overlay (gameplay only), see hk_swap_screen
    if (g_traceFrames > 0) trace_draw(mode, count, type, idx);
    // The HUD of a stereo frame lands in a picture that is composited over the world by its alpha. The game's blend (SRC_ALPHA, ONE_MINUS_SRC_ALPHA) would also
    // square the alpha channel and make every soft edge too faint, so the alpha channel is blended as plain coverage (ONE, ONE_MINUS_SRC_ALPHA) instead: the
    // picture then holds premultiplied colour and a true coverage, which the host un-premultiplies when it copies the picture into the layer.
    bool hudDraw = (g_stereoWorldFrame || g_cineFrame) && real_glBlendFuncSeparate && !g_redirectFbo && (g_boundFbo_fwd == 0 || g_boundFbo_fwd == g_fbo || (g_eyeFbo && g_boundFbo_fwd == g_eyeFbo));
    if (hudDraw) real_glBlendFuncSeparate(g_blendSrc, g_blendDst, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    // DEV319: in the club the game's blended surfaces (light beams, glows) do not write depth in the eyes' world: they hid the dancer and the guns
    extern double g_muzT1268; const bool flash1268 = g_isInGame && *g_isInGame && now_s() - g_muzT1268 < 0.3;   /* MPVR_FLASH_NODEPTH_1268 */
    const bool noDepth = g_overrideOn && g_depthWrite && real_glDepthMask && glIsEnabled(GL_BLEND) && (flash1268 || ragna_in_club());
    if (noDepth && flash1268) { static unsigned n; static double t; n++; if (now_s() - t > 2.0) { t = now_s(); LOG("MPVR_FLASH_NODEPTH_1268: the muzzle flash: %u blended draws kept out of the depth (last blend %x/%x, %d indices): the enemies behind it stay visible", n, g_blendSrc, g_blendDst, (int)count); n = 0; } }
    if (noDepth) { static unsigned n; static double t; n++; if (now_s() - t > 10.0) { t = now_s(); LOG("MPVR_CLUB_BEAMS_DEV319: %u blended draws kept out of the depth (blend %x/%x)", n, g_blendSrc, g_blendDst); n = 0; } real_glDepthMask(GL_FALSE); }
    static GLuint q1359; static bool wait1359; static double t1359, seenT1359; static int last1359 = -1; bool on1359 = false;   /* MPVR_BODY_SEEN_1359: Max's torso (1905 suit / 2271 jacket indices), once a second */
    if (g_overrideOn && g_handsModel > 1.5f && (count == 1905 || count == 2271) && g_isInGame && *g_isInGame) { const double t9 = now_s();
        if (wait1359) { GLuint rd = 0; glGetQueryObjectuiv(q1359, GL_QUERY_RESULT_AVAILABLE, &rd); if (rd) { GLuint any = 0; glGetQueryObjectuiv(q1359, GL_QUERY_RESULT, &any); wait1359 = false; const int v = any ? 1 : 0;
            if (v != last1359 || t9 - seenT1359 > 20.0) { GLboolean cm[4] = {0, 0, 0, 0}; glGetBooleanv(GL_COLOR_WRITEMASK, cm); GLint df = 0, cf = 0, sc[4] = {0, 0, 0, 0}; glGetIntegerv(GL_DEPTH_FUNC, &df); glGetIntegerv(GL_CULL_FACE_MODE, &cf); glGetIntegerv(GL_SCISSOR_BOX, sc);
                LOG("MPVR_BODY_SEEN_1359: Max's torso is drawn and %s (looking %.0f deg down; blend %d, depth test %d func %x, cull %d %x, colour %d%d%d%d, scissor %d %d %d %d %d)", v ? "in the picture" : "NOTHING of it is in the picture", -asinf(fmaxf(-1.f, fminf(1.f, g_mbF1035[1]))) * 57.3f, (int)glIsEnabled(GL_BLEND), (int)glIsEnabled(GL_DEPTH_TEST), df, (int)glIsEnabled(GL_CULL_FACE), cf, cm[0], cm[1], cm[2], cm[3], (int)glIsEnabled(GL_SCISSOR_TEST), sc[0], sc[1], sc[2], sc[3]); last1359 = v; seenT1359 = t9; } } }
        if (!wait1359 && t9 - t1359 > 1.0) { GLint cur = 0; glGetQueryiv(GL_ANY_SAMPLES_PASSED, GL_CURRENT_QUERY, &cur); if (!cur) { if (!q1359) glGenQueries(1, &q1359); glBeginQuery(GL_ANY_SAMPLES_PASSED, q1359); on1359 = true; t1359 = t9; } } }
    { const double t1271 = cpu1271::ms(); bool sk1271 = g_overrideOn && gore1183_draw(mode, count, type, idx);   /* MPVR_GORE_1183 */
    if (!sk1271) sk1271 = g_isInGame && *g_isInGame && fpsarms::maxmenu1360::outfit_game1595(mode, count, type, idx);   /* MPVR_OUTFIT_GAME_DEV1595 */
    const double t2_1271 = cpu1271::ms(); cpu1271::add(5, t2_1271 - t1271);   /* MPVR_CPU_PARTS_1271 */
    if (!sk1271) { real_glDrawElements(mode, count, type, idx); if (g_overrideOn) { cpu1271::add(6, cpu1271::ms() - t2_1271); cpu1271::nd++; } } }
    if (on1359) { glEndQuery(GL_ANY_SAMPLES_PASSED); wait1359 = true; }   /* MPVR_BODY_SEEN_1359 */
    if (noDepth) real_glDepthMask(GL_TRUE);
    if (hudDraw) real_glBlendFunc(g_blendSrc, g_blendDst);   // the game's own state back
    if (g_traceFrames > 0) trace_after_draw();
}
static void hk_glDrawArrays(GLenum mode, GLint first, GLsizei n) { if (g_overrideOn) dc1248::arrays(n); real_glDrawArrays(mode, first, n); }   /* MPVR_DRAW_ARRAYS_1251 */


static void install_gl_tracking() {
#define PATCH_GL(name) real_##name = (decltype(real_##name))dlsym(RTLD_DEFAULT, #name); got_patch(SO_NAME, #name, (void*)hk_##name)
    // These two do real work (the transparent HUD background; dropping the touch overlay and counting an eye's draws for the black-eye check).
    PATCH_GL(glClear); PATCH_GL(glDrawElements); PATCH_GL(glDrawArrays);   /* MPVR_DRAW_ARRAYS_1251 */
    real_glBlendFuncSeparate = (decltype(real_glBlendFuncSeparate))dlsym(RTLD_DEFAULT, "glBlendFuncSeparate");
    PATCH_GL(glBlendFunc);   // (tracks the game's blend function; see the HUD draw in hk_glDrawElements)
    PATCH_GL(glDepthMask);   // DEV319: tracks the game's depth writes (the club's light beams)
    if (g_dev) trace_install_gl();
#undef PATCH_GL
}

// ---- entry ------------------------------------------------------------------------------------


// ---- finding the game --------------------------------------------------------------------------------------------------------
// The port ships without any of the game: the user's own libMaxPayne.so (from their copy of Max Payne Mobile 1.7) and data are put in
// <app files>/maxpayne by tools/setup.sh. The library must be loaded from the app's private folder, so it is copied there (read-only)
// and checked against the one build the hooks were written for.
static const char* kSupportedLibSha256 = "ae348a1c464dc36b20a9f697759fd7d67109f60f8bff0d7ec3213bff1de236d9";  // Max Payne Mobile 1.7, arm64-v8a
// What the shared first-run setup (core/setup.cpp) needs to know about Max Payne Mobile 1.7.
static const SetupConfig kSetupConfig = {
    kSupportedLibSha256, "lib/arm64-v8a/libMaxPayne.so", "libMaxPayne.so", "x_data.ras", ".mpvr_", "assets/",
    {"MaxPayneSoundsFrench", "MaxPayneSoundsGerman", "MaxPayneSoundsItalian", "MaxPayneSoundsJapanese", "MaxPayneSoundsRussian", "MaxPayneSoundsSpanish"},
    {"x_french.ras", "x_german.ras", "x_italian.ras", "x_japanese.ras", "x_russian.ras", "x_spanish.ras"}};

static bool read_whole_file(const char* path, std::vector<uint8_t>* out) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) { fclose(f); return false; }
    out->resize((size_t)n);
    size_t got = fread(out->data(), 1, (size_t)n, f);
    fclose(f);
    return got == (size_t)n;
}

// Tells the user what is missing, in the headset, and waits until the app is closed.
static void show_fatal(const char* title, const char* const* lines, int n, const std::vector<uint32_t>* custom = nullptr) {
    LOG("cannot start: %s", title);
    for (int i = 0; i < n; i++) LOG("  %s", lines[i]);
    if (!g_xr) return;
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    const uint8_t black[4] = {6, 6, 10, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, black);
    if (!custom) panel_show_message(title, lines, n);
    bool first = true;
    while (host_game_frame_begin()) {
        int w = 0, h = 0;
        bool changed = false;
        const uint32_t* px;
        if (custom) { w=missing_files_screen::W; h=missing_files_screen::H; px=custom->data(); changed=first; first=false; }
        else px=panel_pixels(&w, &h, &changed);
        host_panel(true, px, w, h, changed);
        host_game_frame_end(tex, false);
    }
}

// ---- first-run setup ---------------------------------------------------------------------------------------------------------
// Without tools/setup.sh: the user copies their Max Payne APK and OBB into the app's folder on the headset (USB, file explorer) and starts the app; it checks and
// unpacks them itself (setup.cpp).
static std::vector<std::string> wrap_text(const std::string& text, size_t width) {
    std::vector<std::string> out;
    std::string line;
    size_t p = 0;
    while (p < text.size()) {
        size_t q = text.find(' ', p);
        if (q == std::string::npos) q = text.size();
        std::string w = text.substr(p, q - p);
        while (w.size() > width) { if (!line.empty()) { out.push_back(line); line.clear(); } out.push_back(w.substr(0, width)); w = w.substr(width); }
        if (!line.empty() && line.size() + 1 + w.size() > width) { out.push_back(line); line.clear(); }
        line += (line.empty() ? "" : " ") + w;
        p = q + 1;
    }
    if (!line.empty()) out.push_back(line);
    return out;
}

static void show_lines(const char* title, const std::vector<std::string>& v) {
    std::vector<const char*> lines;
    for (auto& l : v) lines.push_back(l.c_str());
    show_fatal(title, lines.data(), (int)lines.size());
}

// True when the game files are in place afterwards. Shows its own messages when it cannot continue (and then only returns when the app is closing).
static bool run_first_time_setup(android_app* app) {
    std::string filesDir = app->activity->externalDataPath, obbDir = filesDir;
    size_t p = obbDir.find("/Android/data/");
    if (p != std::string::npos) {
        obbDir.replace(p, 14, "/Android/obb/");
        if (obbDir.size() > 6 && obbDir.compare(obbDir.size() - 6, 6, "/files") == 0) obbDir.erase(obbDir.size() - 6);
    }
    auto visible = [](const std::string& path) { size_t a = path.find("Android/"); return a != std::string::npos ? path.substr(a) : path; };   // the part the user sees in the file explorer
    std::string shown = visible(filesDir), shownObb = visible(obbDir);
    SetupSources src = setup_scan({filesDir, obbDir}, kSetupConfig);
    if (src.status != SETUP_FOUND) {
        std::vector<std::string> v;
        const char* title = "GAME FILES NOT FOUND";
        if (src.status == SETUP_NO_APK) { title = "MAX PAYNE APK NOT FOUND"; v = {"FOUND THE OBB FILE, BUT NOT THE 64-BIT 1.7 APK."}; }
        else if (src.status == SETUP_NO_OBB) { title = "OBB FILE NOT FOUND"; v = {"FOUND THE APK, BUT NOT ITS .OBB FILE", "(MAIN.<NUMBER>.COM.ROCKSTAR.MAXPAYNE.OBB)."}; }
        else if (src.status == SETUP_BAD_APK) {
            title = "UNSUPPORTED GAME VERSION";
            v = {"THAT APK IS NOT MAX PAYNE MOBILE 1.7 (64-BIT),", "OR IT CANNOT BE READ."};
            if (!src.badSha.empty()) { v.push_back("ITS LIBRARY HAS THE SHA-256:"); v.push_back(src.badSha.substr(0, 32)); v.push_back(src.badSha.substr(32)); }
        } else {
            v = {"MPVR NEEDS YOUR OWN COPY OF MAX PAYNE MOBILE 1.7.", "NOTHING OF THE GAME IS INCLUDED WITH THIS APP.", "", "COPY THE 64-BIT 1.7 APK AND ITS .OBB FILE TO THE", "HEADSET, WITH THE FILE MANAGER IN SIDEQUEST."};
        }
        v.push_back("");
        v.push_back("FOLDERS (EITHER ONE WORKS FOR BOTH FILES):");
        v.push_back("  " + shown);
        v.push_back("  " + shownObb);
        v.push_back("");
        v.push_back("THEN START THIS APP AGAIN.");
        std::string detail = src.status == SETUP_NO_OBB ? "Missing: main.<number>.com.rockstar.maxpayne.obb"
            : src.status == SETUP_NO_APK ? "Missing: supported Max Payne Mobile 1.7 APK (64-bit)"
            : src.status == SETUP_BAD_APK ? "Unsupported or unreadable APK / library SHA-256 mismatch"
            : "Required: original Max Payne Mobile 1.7 APK + OBB";
        auto pixels = missing_files_screen::render(filesDir, obbDir, detail);
        std::vector<const char*> lines; for (const auto& line : v) lines.push_back(line.c_str());
        show_fatal(title, lines.data(), int(lines.size()), &pixels);
        return false;
    }
    bool all = access((filesDir + "/ALL_LANGUAGES").c_str(), F_OK) == 0;
    SetupJob job(src, g_root, all, kSetupConfig);
    if (!g_xr) {
        job.run();
    } else {
        job.start();
        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        const uint8_t black[4] = {6, 6, 10, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, black);
        double lastDraw = 0;
        while (!job.finished()) {
            if (!host_game_frame_begin()) { g_exit = true; return false; }   // the app is closing: the job is waited for in its destructor
            double t = now_s();
            if (t - lastDraw > 0.25) {
                lastDraw = t;
                char pct[48];
                snprintf(pct, sizeof pct, "%d PERCENT DONE", job.percent());
                std::string st = job.status();
                const char* lines[] = {"UNPACKING YOUR COPY OF MAX PAYNE MOBILE.", "THIS HAPPENS ONLY ONCE AND TAKES ABOUT A MINUTE.", "", st.c_str(), pct, "", "KEEP THE HEADSET ON AND THE APP OPEN."};
                panel_show_message("SETTING UP THE GAME", lines, 7);
            }
            int w = 0, h = 0;
            bool changed = false;
            const uint32_t* px = panel_pixels(&w, &h, &changed);
            host_panel(true, px, w, h, changed);
            host_game_frame_end(tex, false);
        }
        if (job.ok()) {   // the unpacking takes about a second: end on a screen that can be read (the loop above last drew a partial percentage)
            const char* done[] = {"YOUR COPY OF MAX PAYNE MOBILE IS READY.", "", "100 PERCENT DONE", "", "STARTING THE GAME."};
            panel_show_message("SETTING UP THE GAME", done, 5);
            for (double until = now_s() + 1.5; now_s() < until;) {
                if (!host_game_frame_begin()) { g_exit = true; return false; }
                int w = 0, h = 0;
                bool changed = false;
                const uint32_t* px = panel_pixels(&w, &h, &changed);
                host_panel(true, px, w, h, changed);
                host_game_frame_end(tex, false);
            }
        }
    }
    if (!job.ok()) {
        std::vector<std::string> v = wrap_text(job.error(), 46);
        v.push_back("");
        v.push_back("CHECK THE FILES AND START THIS APP AGAIN.");
        show_lines("SETUP FAILED", v);
        return false;
    }
    LOG("first-run setup done");
    return true;
}

// MPVR_SPANISH_DEV31: GAME LANGUAGE in the VR menu. The game asks GetAndroidCurrentLanguage() once when it opens its archives (R_File::loadArchives)
// and takes index 2 as Spanish: x_spanish.ras instead of x_lang.ras and MaxPayneSoundsSpanishv2.msf for the voices. Both files travel in the APK
// (assets/lang/) and are copied next to the game's data once. Without both files the game stays English.
float g_gameLanguage = 0.f;   // the game's language index: 0 EN, 1 FR, 2 ES, 3 IT, 4 RU, 6 DE; takes effect at the next start
// MPVR_LOC_DEV31: every language the game itself supports. Its files (from the user's own Max Payne Mobile copy, or Spanish from this APK) are taken
// from the game data folder, or moved there from <game data>/localization/<code>/ when the language is chosen.
static const char* const kGameLangRas[7] = {nullptr, "x_french.ras", "x_spanish.ras", "x_italian.ras", "x_russian.ras", "x_japanese.ras", "x_german.ras"};
static const char* const kGameLangMsf[7] = {nullptr, "MaxPayneSoundsFrenchv2.msf", "MaxPayneSoundsSpanishv2.msf", "MaxPayneSoundsItalianv2.msf", "MaxPayneSoundsRussianv2.msf", "MaxPayneSoundsJapanesev3.msf", "MaxPayneSoundsGermanv2.msf"};
static const char* const kGameLangCode[10] = {"en-US", "fr-FR", "es-ES", "it-IT", "ru-RU", "ja-JP", "de-DE", "pt-PT", "pt-BR", "cs-CZ"};   // MPVR_CZ_INSTALLER_DEV1451: 9 Czech (English slot)
#include "language_pack_0911.h"
static bool game_lang_file(int lang, const char* name, bool fromPack) {
    char p[700];
    if (fromPack) snprintf(p, sizeof p, "%s/localization/%s/%s", g_root, kGameLangCode[lang], name);
    else snprintf(p, sizeof p, "%s/%s", g_root, name);
    struct stat st;
    return stat(p, &st) == 0 && st.st_size > 0;
}
static bool game_lang_pc_format1440(int lang) {   /* MPVR_LOCALIZATION_DEV1440: a PC archive (dub as WAV inside, ~400 MB) the mobile game cannot use */
    char p[700]; struct stat st;
    for (int pk = 0; pk < 1; pk++) { if (pk) snprintf(p, sizeof p, "%s/localization/%s/%s", g_root, kGameLangCode[lang], kGameLangRas[lang]); else snprintf(p, sizeof p, "%s/%s", g_root, kGameLangRas[lang]);
        if (stat(p, &st) == 0 && st.st_size > 300LL * 1024 * 1024) { static bool once[7]; if (!once[lang]) { once[lang] = true;
            LOG("MPVR_LOCALIZATION_DEV1440: %s is a PC archive (%lld bytes, dub as WAV): not used; convert it with tools_lokalizace/ru_pc_na_quest.py", p, (long long)st.st_size); } return true; } }
    return false; }
static void game_lang_files1440() {   /* MPVR_LOCALIZATION_DEV1440: every language file found, once */
    int n = 0; struct stat st; char p[700];
    for (int l = 1; l <= 6; l++) for (const char* nm : {kGameLangRas[l], kGameLangMsf[l]}) for (int pk = 0; pk < 2; pk++) {
        if (pk) snprintf(p, sizeof p, "%s/localization/%s/%s", g_root, kGameLangCode[l], nm); else snprintf(p, sizeof p, "%s/%s", g_root, nm);
        if (stat(p, &st) == 0) { LOG("MPVR_LOCALIZATION_DEV1440: found %s (%s): %lld bytes", pk ? "pack" : "data", p, (long long)st.st_size); n++; } }
    LOG("MPVR_LOCALIZATION_DEV1440: %d language files of the game's own languages found (put the Russian pair in %s/localization/ru-RU/)", n, g_root); }
bool mpvr_game_language_available(int lang) {
    if (lang == 0) return true;
    if (lang >= 1 && lang <= 6 && game_lang_pc_format1440(lang)) return false;
    if (lang == 7 || lang == 8 || lang == 9) return pt_pack::available(g_root, kGameLangCode[lang]);   /* DEV1451: + Czech */
    if (lang < 1 || lang > 6) return false;
    for (const char* n : {kGameLangRas[lang], kGameLangMsf[lang]}) if (!game_lang_file(lang, n, false) && !game_lang_file(lang, n, true)) return false;
    return true;
}
int mpvr_game_language() {
    static int lang = -1;
    if (lang < 0) {
        lang = 0;
        const int want = (int)(g_gameLanguage + 0.5f);
        game_lang_files1440();   /* MPVR_LOCALIZATION_DEV1440 */
        if (want == 7 || want == 8 || want == 9) {
            if (mpvr_game_language_available(want)) { pt_pack::active = kGameLangCode[want]; if (want == 9) LOG("MPVR_CZ_INSTALLER_DEV1451: Czech: texts, comics, HUD and fonts from localization/cs-CZ/x_english.ras, voices English"); }
            else LOG("MPVR_LOC_0911: %s pack missing or invalid; original English assets", kGameLangCode[want]);
        }
        if (want >= 1 && want <= 6 && !mpvr_game_language_available(want)) LOG("MPVR_LOCALIZATION_DEV1440: language %s chosen but not usable: English", kGameLangCode[want]);
        else if (want >= 1 && want <= 6) {
            for (const char* n : {kGameLangRas[want], kGameLangMsf[want]}) {
                if (!game_lang_file(want, n, true)) continue;
                { char pp[700]; snprintf(pp, sizeof pp, "%s/localization/%s/%s", g_root, kGameLangCode[want], n); if (pclang::is_pc_pack(pp)) { LOG("MPVR_PCLANG_DEV1441: %s is a PC pack (converted by the launcher), not moved", pp); continue; } }   /* DEV1440: a pack in localization/<code>/ always wins (a newer conversion replaces the moved one) */
                char from[700], to[700];   // a pack in localization/<code>/: moved (same storage, instant) next to the game's data
                snprintf(from, sizeof from, "%s/localization/%s/%s", g_root, kGameLangCode[want], n);
                snprintf(to, sizeof to, "%s/%s", g_root, n);
                LOG("MPVR_LOC_DEV31: %s moved from the language pack: %s", n, rename(from, to) == 0 ? "ok" : "FAILED");
            }
            if (game_lang_file(want, kGameLangRas[want], false) && game_lang_file(want, kGameLangMsf[want], false)) lang = want;
            else LOG("MPVR_SPANISH_DEV31: language %d chosen but its files are missing: English", want);
        }
        LOG("MPVR_SPANISH_DEV31: game language %d", lang);
        LOG("MPVR_LOCALIZATION_DEV1440: chosen %d, given to the game %d (%s): text archive %s, voices %s", want, lang, kGameLangCode[lang], lang >= 1 && lang <= 6 ? kGameLangRas[lang] : "x_english.ras",
            lang >= 1 && lang <= 6 ? kGameLangMsf[lang] : "MaxPayneSoundsv2.msf (English)");
    }
    return lang;
}
// Portuguese packs occupy the English text slot only; native enum remains 0.
// Original files are never renamed or overwritten. Changes take effect on restart.
bool mpvr_language_asset_path(const char* name, char* out, size_t size) {
    if (!name || strcmp(name, "x_english.ras")) return false;
    mpvr_game_language();
    if (!pt_pack::active) return false;
    int n=snprintf(out,size,"%s/localization/%s/x_english.ras",g_root,pt_pack::active);
    return n>0 && size_t(n)<size;
}
const char* mpvr_lang_slot1451() { mpvr_game_language(); return pt_pack::active; }   // MPVR_CZ_INSTALLER_DEV1451: the pack in the English slot (pt-PT / pt-BR / cs-CZ) or null
#include "pclang_game1441.h"   // MPVR_PCLANG_DEV1441
static void install_language_assets(android_app* app) {
    static const char* const kFiles[] = {"x_spanish.ras", "MaxPayneSoundsSpanishv2.msf"};
    AAssetManager* am = app && app->activity ? app->activity->assetManager : nullptr;
    if (!am) return;
    for (const char* name : kFiles) {
        char asset[128], dst[640], tmp[700];
        snprintf(asset, sizeof asset, "lang/%s", name);
        AAsset* a = AAssetManager_open(am, asset, AASSET_MODE_STREAMING);
        if (!a) { LOG("MPVR_SPANISH_DEV31: %s is not in the APK", asset); continue; }
        const off64_t len = AAsset_getLength64(a);
        snprintf(dst, sizeof dst, "%s/%s", g_root, name);
        struct stat st;
        if (stat(dst, &st) == 0 && st.st_size == len) { AAsset_close(a); continue; }   // already there
        snprintf(tmp, sizeof tmp, "%s.mpvr_part", dst);
        FILE* f = fopen(tmp, "wb");
        bool ok = f != nullptr;
        static char buf[1 << 20];
        off64_t done = 0;
        while (ok) {
            const int n = AAsset_read(a, buf, sizeof buf);
            if (n < 0) { ok = false; break; }
            if (n == 0) break;
            if (fwrite(buf, 1, (size_t)n, f) != (size_t)n) { ok = false; break; }
            done += n;
        }
        if (f && fclose(f) != 0) ok = false;
        AAsset_close(a);
        ok = ok && done == len && rename(tmp, dst) == 0;
        if (!ok) remove(tmp);
        LOG("MPVR_SPANISH_DEV31: %s copied from the APK: %s (%lld bytes)", name, ok ? "ok" : "FAILED", (long long)done);
    }
}
// ---- MPVR_FILECHECK_09541: the game-file check on every start ------------------------------------------------------------------------
// MPVR 0.2.3 checks the user's own Max Payne Mobile files with setup.cpp: setup_scan() finds the APK and the OBB in the app's folders and accepts an APK
// only when its lib/arm64-v8a/libMaxPayne.so has the supported SHA-256; the unpacked data is complete when x_data.ras exists and no
// ".mpvr_setup_incomplete" marker is left. 0.2.3 showed that screen only on the first start (while it unpacks); later starts only stat()ed the files and
// compared the library's SHA-256 without a screen. Here the same checks run on every start, on a worker thread while the headset shows them (the panel
// and wording of 0.2.3's setup screens), and the game only starts when they pass:
//   APK: the game library unpacked from it (libMaxPayne.so, SHA-256 of Max Payne Mobile 1.7) and, when the APK file is still in the folder, that file
//        (setup_scan: the library inside it, SHA-256).
//   OBB: the game data unpacked from it (x_data.ras present and readable, unpacking complete) and, when the .obb file is still in the folder, that file
//        (readable, a complete zip directory).
// An APK / OBB file that has been removed after the first start is not needed (0.2.3 runs from the unpacked copy); a file that is there but damaged or
// of another game version stops the start with the reason.
namespace filecheck {
struct State {
    std::atomic<bool> done{false};
    bool ok = false;
    std::vector<std::string> lines;
};
static std::string base_name(const std::string& p) { size_t s = p.rfind('/'); return s == std::string::npos ? p : p.substr(s + 1); }
static std::string upper(std::string s) { for (char& c : s) c = (char)toupper((unsigned char)c); return s; }
static std::string clip(const std::string& s, size_t n) { return s.size() <= n ? s : s.substr(0, n - 3) + "..."; }
// A zip (the OBB) whose end-of-central-directory record can be found and read.
static bool zip_readable(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    bool ok = false;
    if (fseeko(f, 0, SEEK_END) == 0) {
        const off_t size = ftello(f);
        const off_t tail = size < 65557 ? size : 65557;
        std::vector<uint8_t> b((size_t)tail);
        if (size > 22 && fseeko(f, size - tail, SEEK_SET) == 0 && fread(b.data(), 1, b.size(), f) == b.size())
            for (int i = (int)b.size() - 22; i >= 0 && !ok; i--) ok = b[i] == 0x50 && b[i + 1] == 0x4b && b[i + 2] == 0x05 && b[i + 3] == 0x06;
    }
    fclose(f);
    return ok;
}
static bool file_readable(const std::string& path, long long* size) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    uint8_t b[4096];
    const size_t n = fread(b, 1, sizeof b, f);
    fseeko(f, 0, SEEK_END);
    *size = (long long)ftello(f);
    fclose(f);
    return n > 0 && *size > 0;
}
static void run(State* st, std::string filesDir, std::string obbDir) {
    bool ok = true;
    auto& L = st->lines;
    // APK
    {
        std::vector<uint8_t> lib;
        char sha[65] = {0};
        const std::string libPath = std::string(g_root) + "/" + SO_NAME;
        const bool read = read_whole_file(libPath.c_str(), &lib);
        if (read) sha256_hex(lib.data(), lib.size(), sha);
        char anylib[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("anylib"), anylib);
        const bool libOk = read && (strcmp(sha, kSupportedLibSha256) == 0 || anylib[0] == '1');
        L.push_back("APK  - GAME LIBRARY LIBMAXPAYNE.SO");
        if (libOk) L.push_back("       OK: SHA-256 OF MAX PAYNE MOBILE 1.7 (64-BIT)");
        else if (!read) L.push_back("       MISSING OR UNREADABLE");
        else { L.push_back("       NOT VALID, SHA-256:"); L.push_back(std::string("       ") + std::string(sha).substr(0, 32)); L.push_back(std::string("       ") + std::string(sha).substr(32)); }
        ok = ok && libOk;
        LOG("MPVR_FILECHECK_09541: game library %s: %s (sha256 %s)", libPath.c_str(), libOk ? "OK" : "FAILED", sha);
    }
    SetupSources src = setup_scan({filesDir, obbDir, std::string(g_root)}, kSetupConfig);   /* MPVR_ORIG_KEEP_DEV1518: + the game folder */   // MPVR 0.2.3's own search and APK check
    if (!src.apk.empty()) { L.push_back("       APK FILE " + clip(upper(base_name(src.apk)), 30) + ": OK"); LOG("MPVR_FILECHECK_09541: APK file %s OK", src.apk.c_str()); }
    else if (src.status == SETUP_BAD_APK) {
        L.push_back("       APK FILE IN THE FOLDER: NOT VALID");
        L.push_back("       (NOT MAX PAYNE MOBILE 1.7 64-BIT, OR UNREADABLE)");
        ok = false;
        LOG("MPVR_FILECHECK_09541: APK file in the folder is not valid (%s)", src.badSha.c_str());
    } else L.push_back("       APK FILE: ALREADY UNPACKED, NOT NEEDED");
    L.push_back("");
    // OBB
    {
        const std::string data = std::string(g_root) + "/" + kSetupConfig.sentinelFile;
        long long size = 0;
        const bool readable = file_readable(data, &size);
        const bool complete = !setup_unfinished(kSetupConfig, g_root);
        L.push_back("OBB  - GAME DATA X_DATA.RAS");
        if (readable && complete) {
            char b[96];
            snprintf(b, sizeof b, "       OK: PRESENT AND READABLE (%lld MB)", size >> 20);
            L.push_back(b);
        } else L.push_back(!readable ? "       MISSING OR UNREADABLE" : "       UNPACKING DID NOT FINISH");
        ok = ok && readable && complete;
        LOG("MPVR_FILECHECK_09541: game data %s: %s (%lld bytes, unpacking %s)", data.c_str(), readable && complete ? "OK" : "FAILED", size, complete ? "complete" : "INCOMPLETE");
        if (!src.obb.empty()) {
            const bool zok = zip_readable(src.obb);
            L.push_back("       OBB FILE " + clip(upper(base_name(src.obb)), 30) + (zok ? ": OK" : ": NOT VALID"));
            ok = ok && zok;
            LOG("MPVR_FILECHECK_09541: OBB file %s %s", src.obb.c_str(), zok ? "OK" : "NOT VALID (no zip directory)");
        } else L.push_back("       OBB FILE: ALREADY UNPACKED, NOT NEEDED");
    }
    st->ok = ok;
    st->done = true;
}
}  // namespace filecheck

// True when the files are fine. Otherwise the reason stays on the screen until the app is closed, and false is returned.
static bool orig_keep1518(android_app* app, std::string* why);
static bool startup_file_check(android_app* app) {
    std::string filesDir = app->activity->externalDataPath, obbDir = filesDir;
    size_t p = obbDir.find("/Android/data/");
    if (p != std::string::npos) {
        obbDir.replace(p, 14, "/Android/obb/");
        if (obbDir.size() > 6 && obbDir.compare(obbDir.size() - 6, 6, "/files") == 0) obbDir.erase(obbDir.size() - 6);
    }
    filecheck::State st;
    if (!g_xr) {
        filecheck::run(&st, filesDir, obbDir);
        LOG("MPVR_FILECHECK_09541: %s", st.ok ? "all files OK" : "FAILED");
        return st.ok;
    }
    std::thread worker(filecheck::run, &st, filesDir, obbDir);
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    const uint8_t black[4] = {6, 6, 10, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, black);
    auto frame = [&]() {
        if (!host_game_frame_begin()) return false;
        int w = 0, h = 0;
        bool changed = false;
        const uint32_t* px = panel_pixels(&w, &h, &changed);
        host_panel(true, px, w, h, changed);
        host_game_frame_end(tex, false);
        return true;
    };
    {
        const char* lines[] = {"CHECKING YOUR COPY OF MAX PAYNE MOBILE:", "", "APK  - GAME LIBRARY (SHA-256)", "OBB  - GAME DATA", "", "KEEP THE HEADSET ON AND THE APP OPEN."};
        panel_show_message("CHECKING THE GAME FILES", lines, 6);
    }
    // The check screen stays up at least 0.8 s, so it can be seen even when the check is quick.
    const double t0 = now_s();
    bool alive = true;
    while (alive && (!st.done.load() || now_s() - t0 < 0.8)) alive = frame();
    worker.join();
    if (!alive) { g_exit = true; glDeleteTextures(1, &tex); return false; }
    std::vector<std::string> v = st.lines;
    v.push_back("");
    v.push_back(st.ok ? "ALL FILES OK. STARTING THE GAME." : "THE GAME CANNOT START. CHECK THE FILES IN");
    if (!st.ok) { v.push_back("  ANDROID/DATA/COM.MPQ.HAVELISKYWALKER/FILES/"); v.push_back("AND START THIS APP AGAIN."); }
    std::vector<const char*> lines;
    for (auto& l : v) lines.push_back(l.c_str());
    panel_show_message(st.ok ? "GAME FILES OK" : "GAME FILES NOT VALID", lines.data(), (int)lines.size());
    LOG("MPVR_FILECHECK_09541: %s", st.ok ? "all files OK, starting the game" : "FAILED, the game does not start");
    if (st.ok) {
        for (double until = now_s() + 1.5; now_s() < until;) if (!frame()) { g_exit = true; break; }
        if (!g_exit) {   /* MPVR_FIRST_START_1102: unpacking took 12 s without one picture (black, not responding) */
            const double tp = now_s(); std::atomic<bool> rdy{false}; std::thread pw([&]() { std::string why; if (!orig_keep1518(app, &why)) LOG("MPVR_FIRST_START_1102: the original files: %s", why.c_str()); settings_extract_bundle(); rdy = true; });
            bool said = false, live = true; int fr = 0; while (!rdy.load()) { if (!said && now_s() - tp > 0.5) { said = true; const char* pl[] = {"UNPACKING THE FILES OF THE APP (THE FIRST START ONLY).", "", "IT TAKES ABOUT HALF A MINUTE.", "", "KEEP THE HEADSET ON AND THE APP OPEN."}; panel_show_message("PREPARING THE GAME", pl, 5); }
                if (live) { live = frame(); fr++; } else usleep(20000); }
            pw.join(); if (!live) g_exit = true; LOG("MPVR_FIRST_START_1102: the app's files ready in %.1f s, %d pictures shown meanwhile", now_s() - tp, fr); }
        if (!g_exit) {   // MPVR_THANKS_09556: special thanks, until a new press of any button or trigger on either controller
#ifdef MPVR_DEV_PACKAGE
            char as1593[PROP_VALUE_MAX] = {0}; __system_property_get(WARVR_PROP("autostart"), as1593); const bool auto1593 = as1593[0] == '1'; if (auto1593) LOG("MPVR_PC_AUTOSTART_DEV1593: the thanks and the edition are passed from the PC (NIGHTMARE)");
#else
            const bool auto1593 = false;
#endif
            int an1593 = 0;
            { const double tw = now_s(); int good = 0; while (good < 30 && now_s() - tw < 3.0) { if (!frame()) { g_exit = true; break; } HostStereoFrame hf{}; good = host_stereo_frame(&hf) && hf.valid ? good + 1 : 0; }   /* the head's place is known before the city is put around it */
              LOG("MPVR_NO_INTRO_THANKS_1110: straight to the choice of the edition (%.1f s)", now_s() - tw); }
            if (!g_exit) {   /* DEV936: the mode */
                const char* mode[] = {"CHOOSE THE GAME", "", "LEFT TRIGGER", "MAX PAYNE  -  CLASSIC", "the original game in VR: classic menu, classic weapons and reloading", "", "RIGHT TRIGGER", "MAX PAYNE  -  NIGHTMARE", "the VR house, real ammo, new enemies and scenes"};
                (void)mode; std::vector<uint32_t> mpx[2], mshow;   /* DEV938: the pictures for the 3D panel ([0] CLASSIC lit, [1] NIGHTMARE lit) */
                { LOG("%s: the mode pictures are our own", kModePics1475); } { const unsigned char* zs[2] = {kModeZ0, kModeZ1}; const size_t zn[2] = {sizeof kModeZ0, sizeof kModeZ1};
                  for (int q = 0; q < 2; q++) { mpx[q].resize((size_t)kModeW * kModeH); uLongf n = kModeRaw; if (uncompress((Bytef*)mpx[q].data(), &n, zs[q], zn[q]) != Z_OK || n != kModeRaw) mpx[q].clear(); }
                  LOG("MPVR_MODE_DEV938: choice pictures %s", !mpx[0].empty() && !mpx[1].empty() ? "ready (3D panel 16:9)" : "did not unpack: text instead"); if (mpx[0].empty() || mpx[1].empty()) panel_show_message("MAX PAYNE VR", mode, 9); }
                const float env1003 = g_menuEnv; host_panel_big(true); LOG("MPVR_MODE_DEV939: the big choice panel");
                int hover = 1, shown = -1; float cu = -1.f, cv = -1.f, du = -2.f, dv = -2.f; double upT = 0.0;
                auto mframe = [&]() { if (mpx[0].empty() || mpx[1].empty()) return frame(); if (!host_game_frame_begin()) return false;
                    { static int hs = 0, hn = 0; ++hn; if (false) { hs = cinemenu_house::prepare(g_root, 0); if (hs != 0) LOG("MPVR_PRELOAD_DEV955: the house %s while the mode is chosen", hs > 0 ? "ready" : "missing"); } static bool pw = false; if (!pw && hn > 5) { pw = true; ::menu_audio_prewarm(g_root); } }   /* DEV955 */
                    const bool ch = shown != hover; (void)du; (void)dv; (void)upT;   /* DEV939: sent only when the lit card changes */
                    if (ch) shown = hover;
                    { static double t0 = 0.0, fl = -100.0, nextF = 0.0, thAt = 0.0; static bool ex = false; const double tn = now_s(); if (!ex) { ex = true; settings_extract_bundle(); settings_peek_body(); t0 = tn; nextF = tn + 6.0; } if (tn >= nextF) { fl = tn; thAt = tn + 0.9; nextF = tn + 14.0 + (rand() % 120) * 0.1; } const double d = tn - fl; float f = 0.f; if (d >= 0.0 && d < 2.0) { f = (float)exp(-d * 7.0); if (d > 0.22) f = fmaxf(f, 0.85f * (float)exp(-(d - 0.22) * 9.0)); if (d > 0.5) f = fmaxf(f, 0.5f * (float)exp(-(d - 0.5) * 5.0)); } static float dr = 0.1f; const float dT = hover == 1 ? 0.55f : 0.08f; dr += (dT - dr) * 0.03f; int th = 0; if (thAt > 0.0 && tn >= thAt) { thAt = 0.0; th = 2; } intro_audio(g_root, 0.14f, dr, th); g_menuEnv = 1.f; ::g_menuFlash = f; ie_tick(); HostStereoFrame sf1003{}; g_ipx[0] = mpx[0].data(); g_ipx[1] = mpx[1].data(); g_ipW = kModeW; g_ipH = kModeH; const bool w1003 = host_stereo_frame(&sf1003) && (ip_tick(sf1003), cinemenu_scene::render(sf1003, g_w, g_h, tn - t0, g_root, intro_actors)); (void)intro_bg; (void)ch; MENU_FINISH928(); host_panel(false, nullptr, 0, 0, false); host_game_frame_end(tex, w1003); }   /* DEV1003: in the real skyline */ return true; };
                auto anyT = []() { HostInput in{}; host_get_input(&in); return in.axes[4] > 0.5f || in.axes[5] > 0.5f; };
                bool armed2 = false; int pick = -1;
                g_choice1116 = true; gpu_guard_arm1116("choice");   /* MPVR_GPU_GUARD_1116 */
                an1593 = 0; while (pick < 0) { if (!mframe()) { g_exit = true; break; } if (auto1593 && ++an1593 > 90) { pick = 1; break; } if (g_ieOn) { armed2 = false; continue; } HostInput in{}; host_get_input(&in); const bool l = in.axes[4] > 0.5f, r = in.axes[5] > 0.5f;
                    const bool ph = host_panel_pointer_none1008(); hover = g_ipHover; (void)cu; (void)cv;
                    if (!armed2) { armed2 = !l && !r; continue; } if (r && g_ipHit[1]) pick = g_ipRaw[1][0] < 0.5f ? 0 : 1; else if (l && g_ipHit[0]) pick = g_ipRaw[0][0] < 0.5f ? 0 : 1; else if (ph) { if (l) pick = 0; else if (r) pick = 1; } }   /* DEV1008: the hand that points picks; no hands: the triggers */
                if (pick >= 0) hover = pick; intro_audio_stop(); if (pick == 1) intro_audio(g_root, 0.f, 0.f, 1);   /* DEV1002 */
                ::g_menuFlash = 0.f; g_menuEnv = env1003; g_ieOn = false; g_ieHint1009 = -1.0; ih_done(); cinemenu_rig::r.placed = false;   /* DEV1003, DEV1006: the menu has its own start place */
                if (pick == 1 && !g_exit) { host_panel_big(false); const double t1003 = now_s(); int r1003 = 0; do { if (!host_game_frame_begin()) { g_exit = true; break; } r1003 = cinemenu_house::prepare(g_root, 0); host_panel(false, nullptr, 0, 0, false); host_game_frame_end(tex, false); } while (r1003 == 0 && now_s() - t1003 < 10.0); LOG("MPVR_INTRO_DEV1003: the house %d after %.1f s in the dark", r1003, now_s() - t1003); }
                host_panel_big(false);   /* DEV939 */
                while (!g_exit && anyT()) if (!mframe()) g_exit = true;
                g_choice1116 = false; if (pick == 1 && !g_exit) gpu_guard_arm1116("house"); else gpu_guard_off1116();   /* MPVR_GPU_GUARD_1116 */
                if (pick >= 0) { g_classic936 = pick == 0; LOG("MPVR_MODE_DEV936: %s chosen", g_classic936 ? "MAX PAYNE CLASSIC" : "MAX PAYNE NIGHTMARE"); if (g_classic936) { void classic_pick1344(); classic_pick1344(); } }   /* MPVR_CLASSIC_CAL_1344 */
            }
        }
        glDeleteTextures(1, &tex);
        return !g_exit;
    }
    while (frame()) {}   // the reason stays up until the app is closed
    glDeleteTextures(1, &tex);
    return false;
}

/* MPVR_ORIG_KEEP_DEV1518: the player's original APK and OBB live in the game folder and are checked on every start */
static long long fsize1518(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 ? (long long)st.st_size : -1; }
static bool move1518(const std::string& from, const std::string& to, std::string* why) {
    if (from == to) return true; if (rename(from.c_str(), to.c_str()) == 0) { LOG("MPVR_ORIG_KEEP_DEV1518: moved %s -> %s", from.c_str(), to.c_str()); return true; }
    const long long n = fsize1518(from); if (n <= 0) { *why = "CANNOT READ " + from; return false; }
    if (setup_free_bytes(g_root) != 0 && (long long)setup_free_bytes(g_root) < n + (100ll << 20)) { *why = "NOT ENOUGH FREE SPACE TO MOVE THE ORIGINAL FILES"; return false; }
    FILE* a = fopen(from.c_str(), "rb"); FILE* b = a ? fopen((to + ".part").c_str(), "wb") : nullptr; if (!a || !b) { if (a) fclose(a); *why = "CANNOT COPY " + from; return false; }
    std::vector<char> buf(4 << 20); bool ok = true; size_t r; while ((r = fread(buf.data(), 1, buf.size(), a)) > 0) if (fwrite(buf.data(), 1, r, b) != r) { ok = false; break; }
    fclose(a); if (fclose(b) != 0) ok = false; if (!ok || fsize1518(to + ".part") != n) { unlink((to + ".part").c_str()); *why = "COPYING " + from + " FAILED"; return false; }
    if (rename((to + ".part").c_str(), to.c_str()) != 0) { *why = "CANNOT FINISH " + to; return false; } unlink(from.c_str());
    LOG("MPVR_ORIG_KEEP_DEV1518: copied %s -> %s (%lld bytes), the source removed", from.c_str(), to.c_str(), n); return true; }
static bool orig_keep1518(android_app* app, std::string* why) {
    std::string filesDir = app->activity->externalDataPath, obbDir = filesDir; { const size_t p = obbDir.find("/Android/data/"); if (p != std::string::npos) { obbDir.replace(p, 14, "/Android/obb/"); if (obbDir.size() > 6 && obbDir.compare(obbDir.size() - 6, 6, "/files") == 0) obbDir.erase(obbDir.size() - 6); } }
    const std::string root = g_root, A = root + "/original_game.apk", O = root + "/original_game.obb", idf = root + "/mpvr_orig_id.txt";
    if (fsize1518(A) <= 0 || fsize1518(O) <= 0) { SetupSources s = setup_scan({filesDir, obbDir}, kSetupConfig);
        if (fsize1518(A) <= 0) { if (s.apk.empty()) { *why = "THE ORIGINAL APK IS MISSING"; return false; } if (!move1518(s.apk, A, why)) return false; }
        if (fsize1518(O) <= 0) { if (s.obb.empty()) { *why = "THE ORIGINAL OBB IS MISSING"; return false; } if (!move1518(s.obb, O, why)) return false; }
        if (FILE* f = fopen(idf.c_str(), "w")) { fprintf(f, "%lld %lld\n", fsize1518(A), fsize1518(O)); fclose(f); } }
    SetupSources c = setup_scan({root}, kSetupConfig); if (c.apk != A) { *why = "THE ORIGINAL APK IS NOT THE SUPPORTED MAX PAYNE MOBILE 1.7"; return false; }
    long long ra = -1, ro = -1; if (FILE* f = fopen(idf.c_str(), "r")) { if (fscanf(f, "%lld %lld", &ra, &ro) != 2) ra = ro = -1; fclose(f); }
    if (ra < 0) { if (FILE* f = fopen(idf.c_str(), "w")) { fprintf(f, "%lld %lld\n", fsize1518(A), fsize1518(O)); fclose(f); } ra = fsize1518(A); ro = fsize1518(O); }
    if (fsize1518(A) != ra || fsize1518(O) != ro || ro < (100ll << 20)) { *why = "THE ORIGINAL OBB OR APK WAS CHANGED"; return false; }
    LOG("MPVR_ORIG_KEEP_DEV1518: the original APK (%lld) and OBB (%lld) are in the game folder: OK", ra, ro); return true; }
static void* load_game_library(android_app* app) {
    // Development builds can carry the library inside the APK.
    if (void* h = dlopen(SO_NAME, RTLD_NOW)) { LOG("loaded %s bundled with the APK (development build)", SO_NAME); return h; }

    char src[640], dst[640], datafile[640];
    snprintf(src, sizeof src, "%s/%s", g_root, SO_NAME);
    snprintf(dst, sizeof dst, "%s/%s", app->activity->internalDataPath, SO_NAME);
    snprintf(datafile, sizeof datafile, "%s/x_data.ras", g_root);
    struct stat st;
    if (stat(src, &st) != 0 || stat(datafile, &st) != 0 || setup_unfinished(kSetupConfig, g_root)) {   // no game files yet, or an unpacking that did not finish
        if (!run_first_time_setup(app)) return nullptr;
        LOG("MPVR_FIRST_START_1102: the setup is done: the check, the thanks and the mode choice follow");
        if (!startup_file_check(app)) return nullptr;
    } else if (!startup_file_check(app)) return nullptr;   // MPVR_FILECHECK_09541: the check screen on every later start
    { std::string why; if (!orig_keep1518(app, &why)) { LOG("MPVR_ORIG_KEEP_DEV1518: the game does not start: %s", why.c_str());
        const std::string w = why; const char* lines[] = {w.c_str(), "", "THE ORIGINAL MAX PAYNE MOBILE 1.7 APK AND OBB MUST STAY", "IN THE GAME FOLDER (ANDROID/DATA/<THIS APP>/FILES/MAXPAYNE).", "PICK THEM AGAIN IN THE LAUNCHER, THEN START THE GAME."};
        show_fatal("ORIGINAL GAME FILES REQUIRED", lines, 5); return nullptr; } }
    pclang_launcher();   // MPVR_PCLANG_DEV1441: a PC language pack in localization/ is converted here, once
    if (g_exit) return nullptr;
    install_language_assets(app);   // MPVR_SPANISH_DEV31
    std::vector<uint8_t> lib;
    if (!read_whole_file(src, &lib)) {
        const char* lines[] = {"THE GAME LIBRARY COULD NOT BE READ.", "RUN TOOLS/SETUP.SH AGAIN."};
        show_fatal("GAME LIBRARY UNREADABLE", lines, 2);
        return nullptr;
    }
    char sha[65];
    sha256_hex(lib.data(), lib.size(), sha);
    char override_[PROP_VALUE_MAX] = {0};
    __system_property_get(WARVR_PROP("anylib"), override_);
    if (strcmp(sha, kSupportedLibSha256) != 0 && override_[0] != '1') {
        char l1[80], l2[80];
        snprintf(l1, sizeof l1, "%.32s", sha);
        snprintf(l2, sizeof l2, "%s", sha + 32);
        const char* lines[] = {"THIS PORT ONLY WORKS WITH MAX PAYNE MOBILE 1.7",
                               "(THE 64-BIT BUILD). THE LIBRARY YOU PROVIDED HAS",
                               "A DIFFERENT SHA-256:", l1, l2, "", "GET THE RIGHT VERSION, THEN RUN SETUP.SH AGAIN."};
        show_fatal("UNSUPPORTED GAME VERSION", lines, 7);
        return nullptr;
    }
    // Copy it into the app's private folder unless an identical copy is already there.
    bool have = false;
    {
        std::vector<uint8_t> cur;
        char cs[65];
        if (read_whole_file(dst, &cur)) { sha256_hex(cur.data(), cur.size(), cs); have = strcmp(cs, sha) == 0; }
    }
    if (!have) {
        mkdir(app->activity->internalDataPath, 0700);
        chmod(dst, 0600);
        unlink(dst);
        FILE* f = fopen(dst, "wb");
        if (!f || fwrite(lib.data(), 1, lib.size(), f) != lib.size()) {
            if (f) fclose(f);
            const char* lines[] = {"COULD NOT COPY THE GAME LIBRARY INTO THE APP.", "IS THE HEADSET OUT OF STORAGE?"};
            show_fatal("COULD NOT PREPARE THE GAME", lines, 2);
            return nullptr;
        }
        fclose(f);
        LOG("copied the game library to %s", dst);
    }
    chmod(dst, 0400);  // read-only: Android 14 refuses to load writable code files
    void* h = dlopen(dst, RTLD_NOW);
    if (!h) {
        const char* err = dlerror();
        char l1[80];
        snprintf(l1, sizeof l1, "%.48s", err ? err : "unknown error");
        const char* lines[] = {"THE GAME LIBRARY WOULD NOT LOAD:", l1};
        show_fatal("COULD NOT LOAD THE GAME", lines, 2);
        return nullptr;
    }
    LOG("loaded the game library from %s (sha256 %s)", dst, sha);
    return h;
}

static bool perfSeen;   // DEV576: the player has chosen a PERFORMANCE MODE
float g_renderScale1479 = 0.f; static float s_rPct1481 = 100.f;   /* MPVR_RENDER_SLIDER_DEV1481 */   /* MPVR_RENDER_SCALE_DEV1479 */
float g_resolution = 4.f;   // SQUARE SHARP unless the settings file says otherwise (see game_render_size)
// The size of the game's picture and of the eye images, from the setting RENDER RESOLUTION (read from the settings file here, because the host creates its
// swapchains before the panel loads it) or from `debug.mpvr.res=<width>x<height>` in developer mode (any size, to try other aspect ratios).
void game_render_size(android_app* app, int* width, int* height) {
    static const int kSizes[3][2] = {{1920, 1080}, {2560, 1440}, {3200, 1800}};   // 16:9 sizes; index 3 is the headset's own eye size (see below)
    char path[700];
    snprintf(path, sizeof path, "%s/maxpayne/mpvr_settings.txt", app->activity->externalDataPath);
    if (FILE* f = fopen(path, "r")) {
        char line[160];
        bool perfOn1401 = false; while (fgets(line, sizeof line, f)) { if (!strncmp(line, "resolution=", 11)) g_resolution = (float)atof(line + 11); if (!strncmp(line, "renderscale=", 12)) g_renderScale1479 = (float)atof(line + 12); if (!strncmp(line, "renderpct=", 10)) s_rPct1481 = (float)atof(line + 10); if (!strncmp(line, "msaa=", 5)) g_msaa1483 = (int)(atof(line + 5) + 0.5); if (!strncmp(line, "housepct=", 9)) s_hPct1485 = (float)atof(line + 9); if (!strncmp(line, "perfmode=", 9)) { perfSeen = true; perfOn1401 = atof(line + 9) > 0.5; } }
        if (perfOn1401 && (int)(g_resolution + 0.5f) == 3) g_resolution = 5.f;   /* MPVR_Q2_RES_DEV1401: the Quest 2 preset renders at 80 % */
        fclose(f);
    }
    if (!perfSeen) { int qw = 0, qh = 0; host_recommended_eye_size(&qw, &qh); if (qw > 0 && qw < 1480) g_resolution = 3.f; }   // DEV576: a Quest 2 (1440 wide; Quest 3: 1512) starts smooth
    int idx = (int)(g_resolution + 0.5f);
    if (idx < 0 || idx > 5) idx = 4;
    int w = 1512, h = 1584;   // SQUARE: the eye images get the headset's recommended size and proportions, and the 3D target as much (see ensure_target)
    if (idx >= 3) {
        host_recommended_eye_size(&w, &h);
        if (idx == 4) { w = (int)((float)w * 1.38f + 4.f) & ~7; h = (int)((float)h * 1.38f + 4.f) & ~7; }
        if (idx == 5) { w = (int)((float)w * 0.8f) & ~7; h = (int)((float)h * 0.8f) & ~7; LOG("MPVR_Q2_RES_DEV1401: QUEST 2 (80 %%): eye images %dx%d (80 %% of the recommended size)", w, h); } LOG("MPVR_DEVICE_GFX_DEV1478: resolution choice %d, eye images %dx%d", idx, w, h);   // SHARP: about the panel's native density (Quest 3: 2088x2184 from 1512x1584)
        g_fullAspect = 1.f;
        g_scale3d = 1.f;
    } else {
        w = kSizes[idx][0];
        h = kSizes[idx][1];
        g_fullAspect = 0.f;   // the game's own 16:9 and its own 3D target size
        g_scale3d = 0.f;
    }
    { const int rs = (int)(g_renderScale1479 + 0.5f);   /* MPVR_RENDER_SCALE_DEV1479: 80..150 % of the headset's recommended eye size, house menu and game alike */
      if (rs >= 1) { const float pc = fminf(200.f, fmaxf(80.f, s_rPct1481));   /* MPVR_HEADSET_PRESET_DEV1482: up to 200 % */ int rw = 0, rh = 0; host_recommended_eye_size(&rw, &rh); if (rw > 0 && rh > 0) { const float k = pc / 100.f; w = (int)((float)rw * k + 4.f) & ~7; h = (int)((float)rh * k + 4.f) & ~7; g_fullAspect = 1.f; g_scale3d = 1.f; }
        LOG("MPVR_RENDER_SCALE_DEV1479 MPVR_RENDER_SLIDER_DEV1481: render scale %d %%: eye images %dx%d (recommended %dx%d)", (int)lroundf(pc), w, h, rw, rh); }
      else LOG("MPVR_RENDER_SCALE_DEV1479: render scale by RESOLUTION (choice %d): eye images %dx%d", idx, w, h); }
    char p[PROP_VALUE_MAX] = {0};
    __system_property_get(WARVR_PROP("res"), p);
    int pw = 0, ph = 0;
    if (p[0] && sscanf(p, "%dx%d", &pw, &ph) == 2 && pw >= 640 && ph >= 360 && pw <= 4096 && ph <= 4096) { w = pw; h = ph; }
    { int hw = w, hh = h; if (s_hPct1485 >= 50.f) { int rw = 0, rh = 0; host_recommended_eye_size(&rw, &rh); if (rw > 0 && rh > 0) { const float k = fminf(200.f, s_hPct1485) / 100.f; hw = (int)((float)rw * k + 4.f) & ~7; hh = (int)((float)rh * k + 4.f) & ~7; } }   /* MPVR_HOUSE_RES_DEV1485 */
      g_houseW1485 = hw; g_houseH1485 = hh; const int W = w > hw ? w : hw, H = h > hh ? h : hh;
      LOG("MPVR_HOUSE_RES_DEV1485: game %dx%d, house %dx%d (%.0f %%), eye images allocated %dx%d", w, h, hw, hh, s_hPct1485, W, H);
      g_w = w; g_h = h; *width = W; *height = H; }
}

void game_run(android_app* app, bool xr) {
    if (!mission_dev::storage_ok(app)) return; // DEV: before any storage writes
    g_app = app;
    g_xr = xr;
    g_libName = SO_NAME;
    redirect_stdio();
    snprintf(g_root, sizeof g_root, "%s/maxpayne", app->activity->externalDataPath);
    LOG("game data root: %s", g_root);
    { void rebind_load1355(const char*); char p1355[700]; snprintf(p1355, sizeof p1355, "%s/mpvr_controls1355.txt", g_root); rebind_load1355(p1355); }   /* MPVR_REBIND_1355 */
    {
        char dp[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("dev"), dp);
        g_dev = dp[0] == '1' || !xr;   // the headless test mode is always developer mode
        LOG("developer mode: %s", g_dev ? "on" : "off");
    }
    // The game refuses to save unless this folder already exists (same quirk as the Vita port).
    {
        char dir[600];
        mkdir(g_root, 0777);
        snprintf(dir, sizeof dir, "%s/savegames", g_root);
        if (mkdir(dir, 0777) != 0 && errno != EEXIST) LOG("mkdir %s failed: errno=%d", dir, errno);
    }

    // The bundled OpenAL Soft's Android backend needs Java (AudioTrack), so keep it from initialising at all;
    // audio_install() later hands the game a loopback device instead. Must be set before dlopen: the backend
    // list is chosen in a load-time constructor.
    setenv("ALSOFT_DRIVERS", "null", 1);
    setenv("ALSOFT_LOGLEVEL", "2", 1);
    g_lib = load_game_library(app);
    if (!g_lib) return;

    audio_install(g_lib, SO_NAME);
    pcl_shim::install(g_lib, SO_NAME);   // MPVR_PCLANG_DEV1441: converted voices (MPVRAD01) through the engine's mpg123 calls
    subtitles_init(g_root,g_lib);
    if (g_dev) trace_install_engine_hooks();   // logging-only hooks: each is a trampoline and an extra call, so normal play does without them

    if (void* adv = dlsym(g_lib, "_ZN13X_ProgressBar7advanceEPKcf")) {
        if (!hook_trampoline(adv, (void*)hk_progress_advance, (void**)&orig_progress_advance))
            LOG("could not hook X_ProgressBar::advance");
    }
    if (void* lf = dlsym(g_lib, "_ZN26MaxPayne_SaveGameInterface12loadFromFileERKSt2rsb"))   // DEV293
        LOG("MPVR_LOADGAME_DEV293: load hook %s", hook_trampoline(lf, (void*)hk_sg_load_file, (void**)&orig_sg_load_file) ? "ENABLED" : "FAILED");
    if (void* eg = dlsym(g_lib, "_ZN17MaxPayne_GameMode7receiveEPK46MaxPayne_GameModeMessage_SendEndOfGameMessages"))   // DEV305
        LOG("MPVR_ENDCREDITS_DEV305: end of game hook %s", hook_trampoline(eg, (void*)hk_end_of_game, (void**)&orig_end_of_game) ? "ENABLED" : "FAILED");
    else LOG("MPVR_ENDCREDITS_DEV305: end of game message not found, the journey credits are off");

    g_isInMenu = (uint8_t*)sym("isInMenu");
    g_isInGame = (uint8_t*)sym("isInGame");
    g_MovieCount = (int*)sym("MovieCount");
    g_waitingForMovie = (int*)sym("waitingForMovie");
    g_nextPlayingMovie = (int*)sym("nextPlayingMovie");




    war_platform_install({1, 19, 27, 2048});   // a plain phone with 2 GB, not a Tegra: the mobile-only bloom path stays off
    controls_install();

    hook("_Z21NVEventEGLSwapBuffersv", (void*)hk_swap_buffers);

    // The game draws to framebuffer 0; point that at our offscreen target.
    make_target();
    real_glBindFramebuffer = (void (*)(GLenum, GLuint))dlsym(RTLD_DEFAULT, "glBindFramebuffer");
    int n = got_patch(SO_NAME, "glBindFramebuffer", (void*)hk_glBindFramebuffer);
    LOG("patched %d glBindFramebuffer import(s)", n);
    install_gl_tracking();
    settings_init();
    roscoe_install(); roscoe_life_install();   /* DEV1020, DEV1026 */
#ifdef MPVR_DEV_PACKAGE
    level_geo_install1015();
#endif
    mission_dev::install(); // DEV: only installs a verified native mode-update hook
    if (void* bg = dlsym(g_lib, "_ZN16X_MenuBackground7displayEbb"))   // MPVR_CINEMENU_DEV31
        LOG("MPVR_CINEMENU_DEV31: menu background hook %d", (int)hook_trampoline(bg, (void*)hk_menu_bg_display, (void**)&orig_menu_bg_display));
    install_stereo();

    {
        char cp[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("nocleardepth"), cp);
        g_clearDepthOnSwap = cp[0] != '1';
        LOG("clear depth/stencil after swap: %s", g_clearDepthOnSwap ? "on" : "off");
    }
    trace_file_access();

    // Globals the Java layer would normally have set.
    char* storage = (char*)sym("StorageRootBuffer");
    if (storage) { strncpy(storage, g_root, 511); storage[511] = 0; }
    if (int* paused = (int*)sym("IsAndroidPaused")) *paused = 0;
    if (uint8_t* rgba8 = (uint8_t*)sym("UseRGBA8")) *rgba8 = 1;

    auto initGraphics = (void (*)())sym("_Z12initGraphicsv");
    auto showJoystick = (void (*)(bool))sym("_Z12ShowJoystickb");
    auto appMain = (int (*)(int, char**))sym("_Z14NVEventAppMainiPPc");
    if (!initGraphics || !showJoystick || !appMain) return;

    if (g_xr && !host_game_frame_begin()) return;
    LOG("initGraphics()");
    initGraphics();
    showJoystick(false);
    LOG("NVEventAppMain()");
    appMain(0, nullptr);
    LOG("NVEventAppMain returned");
}

int mpvr_book_hand(int h) { return h >= 0 && h < 2 ? menu_books::s_held[h] : -1; }   // DEV553
int mpvr_prop_hand(int h) { return h >= 0 && h < 2 ? painkillers::s_held[h] : -1; }

unsigned mpvr_frame() { return g_gmFrame; }   // DEV559
#include "classic1344.h"   /* MPVR_CLASSIC_CAL_1344 */
#include "mp_calprof1358.h"   /* MPVR_CALPROF_DEV1358 */
bool maxmenu_floor1361(const float* t, float* fy) { float sc[3]; cinemenu_rig::to_scene(t, sc); float g = sc[1] - 1.6f; if (!cinemenu_house::floor_at(sc[0], sc[2], &g)) return false; *fy = t[1] - (sc[1] - g); return true; }   /* MPVR_MAXBODY_FIT_DEV1361: the house floor under a tracking point, in tracking space */
