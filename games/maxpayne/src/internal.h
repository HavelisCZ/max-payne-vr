// Max Payne state shared between game.cpp and the files split out of it. It is declared here, defined in game.cpp.
// The game-neutral runtime state (g_root, g_dev, g_xr, g_w, ...) is core/runtime.h, the panel state core/options.h.
#pragma once
#include "options.h"
#include "runtime.h"

#define SO_NAME "libMaxPayne.so"

extern uint8_t *g_isInMenu, *g_isInGame;
extern int *g_MovieCount, *g_waitingForMovie, *g_nextPlayingMovie;

// Settings (edited in the options panel, saved by settings.cpp; floats so the panel can edit them in place).
extern float g_firstPerson, g_snapBlink, g_vignette, g_hudDist, g_hudWidth, g_hudFollow, g_eyeTweak, g_aimMode, g_moveHead, g_snapDeg;
extern float g_laser, g_gunAtHand, g_hideBody, g_worldScale;
extern float g_fullAspect;  // experiment: keep the game from letterboxing its 3D view to 16:9 on a screen of another aspect
extern float g_scale3d;     // the 3D target's size as a fraction of the screen (0 = the game's own choice, about 0.78)
extern float g_renderScale1479;   /* MPVR_RENDER_SCALE_DEV1479: 0 = by RESOLUTION, 1..8 = 80..150 % */
extern float g_resolution; // render resolution choice (applied at the next start): 0 = 1920x1080, 1 = 2560x1440, 2 = 3200x1800 (16:9, the game's own 3D target size), 3 = SQUARE: the headset's recommended eye size, 4 = SQUARE SHARP: 1.38 times that (about native; the default); both with the 3D target at the same size
extern float g_weaponHand;  // 0 = the gun is in the right hand, 1 = in the left hand (aim, grip, trigger); the sticks are not swapped
extern float g_btButton;    // which control is bullet time: 0 = Y, 1 = left grip, 2 = right grip (a grip that has another job at that moment falls back to Y)
extern float g_painkiller;  // 1 = a short press of the right stick click is the painkiller (the game's triangle), 0 = off
extern float g_turnSpeed;   // smooth turning with controller aiming: degrees per second at full stick
extern float g_jumpDodge;   // 1 = jump (A) with a stick direction is a shoot-dodge (the dodge modifier is answered with it), 0 = the plain roll
// Panel state shared with the controller code.
extern int g_startPressFrames;    // frames of a synthetic Start press (opens the game's pause menu when the panel opens in play)
extern bool g_recenterReq;        // the next stereo frame re-references the head


// Aiming and stereo state read by the controller code (controls.cpp).
extern bool g_stereoOn, g_stereoWorldPrev, g_aimActive;
extern bool g_objLog;
extern bool g_snapActive;
extern int g_snapDir;
extern float g_aimOutX, g_aimOutY, g_headYawWorld, g_camYawNow;
bool dual_wield_now();   // two guns are in Max's hands (Dual Berettas)

// Camera and body-frame state shared by game.cpp and gun.cpp.
extern float g_refPos[3], g_refYaw;   // the head pose the user's view is referenced to (world metres, yaw)
extern float g_leanCorr[3];           // metres, in the body frame: pulls the view point back inside Max's head when the user leans away
typedef void (*InvalidateFn)(void*);
extern InvalidateFn fn_invalidate;    // P_BaseObject::invalidateMatrices
const uint8_t* player_now();          // the player's character (Helper_GetPlayerCharacter), or null
