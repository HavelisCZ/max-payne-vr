// Max Payne's option list: which settings the panel shows, how a change acts on the game, and the pause menu that comes up behind the panel.
// The panel's engine (settings file, chord, input) is core/options.cpp.

#include <dirent.h>   // DEV778
#include "settings.h"
#include "subtitles.h"   // MPVR_LOC_DEV31
#include <string>
#include "menu_i18n.h"
#include "menu_extensions.h"
#include "mission_dev.h"

float g_czechSubtitles = 0.f;
float g_handVisibility = 1.f;   // MPVR_HAND_VISIBILITY_DEV9: COMFORT > HAND VISIBILITY, saved as "handvisibility" (missing key = ON)
#include "hd_textures.h"
#include "comic_textures.h"
#include "weapon_sounds.h"  // MPVR_WEAPON_SOUNDS_093
#include "mod_bundle.h"     // MPVR_MOD_BUNDLE_DEV386

#include "host.h"
#include "runtime.h"   // now_s (MPVR_DEVMENU_0900)
extern float g_crouchExtra;
extern bool g_devMenuVisible;   // menu_extensions.cpp
#include "internal.h"
#include "options.h"
#include "shot_calibration.h"
#include "vr_weapon_test.h" // MPVR_CZ_V18_9_14_WEAPON_TEST_MENU
#include "holsters.h"       // MPVR_HOLSTERS_0954

// ---- settings and the options panel ----------------------------------------------------------------------------
// Values live in the globals in game.cpp, are saved by options.cpp on every change, and `debug.mpvr.*` properties still override at start.

static const char* kViewNames[] = {"THIRD PERSON", "FIRST PERSON"};
static const char* kAimNames[] = {"RIGHT STICK", "CONTROLLER", "CONTROLLER (GRIP)"};
static const char* kMoveNames[] = {"CAMERA", "HEAD"};
static const char* kSnapNames[] = {"OFF", "SMOOTH", "15 DEGREES", "30 DEGREES", "45 DEGREES", "60 DEGREES", "90 DEGREES"};
static float kSnapValues[] = {-1, 0, 15, 30, 45, 60, 90};   /* MPVR_TURN_OFF_1204: -1 = no turning */
static const char* kVigNames[] = {"OFF", "LOW", "MEDIUM", "HIGH"};
static float kVigValues[] = {0, 0.35f, 0.6f, 0.85f};
static const char* kHandNames[] = {"RIGHT", "LEFT"};
static const char* kBulletBtnNames[] = {"B", "LEFT GRIP", "RIGHT GRIP"};
static const char* kPainkillerNames[] = {"OFF", "RIGHT STICK CLICK"}; static const char* kPain1361[] = {"OFF", "R3 CLICK (HOLD: CROUCH)", "R3 HOLD (CLICK: CROUCH)"}; extern float g_clPain1361; void holster_classic_pick1361(int);   /* MPVR_CLASSIC_PAIN_1361 */
float g_housePct1485 = 0.f;   /* MPVR_HOUSE_RES_DEV1485: 0 = as the game */
float g_msaaSet1483 = 0.f, g_refreshSet1483 = 0.f, g_sharpSet1483 = 0.f, g_perfHud1483 = 0.f;   /* MPVR_GFX_EXTRA_DEV1483 */
static const char* kMsaaNames1483[] = {"OFF", "2X", "4X"}; static const char* kRefreshNames1483[] = {"72 HZ", "80 HZ", "90 HZ", "120 HZ"}; static const char* kSharpNames1483[] = {"OFF", "SHARPEN", "SHARPEN+", "SMOOTH"}; static const char* kHudNames1483[] = {"OFF", "ON"};
extern int g_refreshGame1483, g_hostSharpen1483;
static void gfx_host_apply1483() { static const int hz[4] = {72, 80, 90, 120}; const int r = (int)(g_refreshSet1483 + 0.5f); g_refreshGame1483 = hz[r < 0 ? 0 : r > 3 ? 3 : r]; g_hostSharpen1483 = (int)(g_sharpSet1483 + 0.5f); }
static const char* kRenderScaleNames1479[] = {"AUTO", "CUSTOM"};   /* MPVR_RENDER_SLIDER_DEV1481: CUSTOM = RENDER SCALE % */
float g_tvKillcam1352 = 1.f;   /* MPVR_TV_IDLE_1352: the videos on the television by themselves */
float g_dynRes1189 = 0.f; static const char* const kDynNames1189[4] = {"OFF", "MIN 80 %", "MIN 70 %", "MIN 60 %"};   /* MPVR_DYNRES_1189 */
float g_renderPct1481 = 100.f;   /* MPVR_RENDER_SCALE_DEV1479 */
static const char* kResolutionNames[] = {"1080P", "1440P", "1800P", "SQUARE", "SQUARE SHARP", "QUEST 2"};   /* MPVR_HEADSET_PRESET_DEV1482 */   /* MPVR_Q2_RES_DEV1401: + 5 = 80 % */
static const char* kWeaponSoundNames[] = {"ORIGINAL", "NEW"};
static const char* kStableNames[] = {"OFF", "ON", "STILL"}; static float kStableValues1204[] = {0, 1, 3};   /* MPVR_STILL_VIEW_1204 */   // MPVR_HANDLING_SOUND_0900 build: MAX removed (a saved MAX reads as ON)
static const char* kHolsterSoundNames[] = {"OFF", "ORIGINAL", "ENHANCED"};   // MPVR_HANDLING_SOUND_0900
static const char* kEnhancedNames[] = {"ORIGINAL", "ENHANCED"};
static const char* kWeaponSelectNames[] = {"HOLSTERS", "BUTTONS"};   // MPVR_HOLSTER_MODES_0955: saved as "holsters" = 1 / 0 (the 0.9.5.4 toggle)
static float kWeaponSelectValues[] = {1.f, 0.f};   // saved 0/1/2; the earlier ON/OFF toggle saved 0/1

// MPVR_MENU_CATEGORIES_096: the rows grouped into category pages. Page 0 lists the categories; every category page ends with a
// BACK row (B also returns to page 0). Rows are drawn in enum order within their page. Saved keys are the same strings as before,
// assigned next to each row in settings_init, so moving a row never changes which setting it edits.
enum { S_CAL_ENTRY, S_BODY_ENTRY, S_CAT_GRAPHIC, S_CAL_WCAL, S_CAL_REM, S_CAL_BODY, S_CAL_AMMO, S_CAL_HOLS, S_CAL_HEIGHT, S_CAL_ARMORY, S_CAL_BACK, S_CAT_MODS, S_CAT_COMFORT, S_CAT_CONTROLS, S_CAT_LANGUAGE, S_CAT_HOLSTERS, S_CAT_WRIST, S_RESET, S_CLOSE,
       // page 1: GRAPHIC
       S_RESOLUTION, S_VIEW, S_BODY, S_HUDDIST, S_HUDSIZE, S_HUDFOLLOW, S_CUTSCENE, S_MENUSTYLE, S_MENUENV, S_REM_ENTRY, S_REM_MODEL, S_REM_DEAGLE, S_REM_BERETTA, S_REM_SAWED, S_REM_JACK, S_REM_UZI, S_REM_M79, S_REM_COLT, S_REM_SNIPER, S_AM_GFX0, S_AM_GFX1, S_AM_GFX2, S_AM_GFX3, S_AM_GFX4, S_AM_GFX5, S_AM_GFX6, S_AM_GFX7, S_AM_GFX8, S_REM_FL0, S_REM_FL1, S_REM_FL2, S_REM_FL3, S_REM_FL4, S_REM_FL5, S_REM_FL6, S_REM_FL7, S_REM_FL8, S_REM_FLSZ, S_REM_FIN0, S_REM_FIN1, S_REM_FIN2, S_REM_FIN3, S_REM_FIN4, S_REM_FIN5, S_REM_FIN6, S_REM_FIN7, S_REM_FIN8, S_CAM_ENTRY, S_CAM_TYPE, S_CAM_SPAWN, S_CAM_MODEL, S_CAM_ASSIGN, S_CAM_SC, S_CAM_PX, S_CAM_PY, S_CAM_PZ, S_CAM_RX, S_CAM_RY, S_CAM_RZ, S_CAM_RAD, S_CAM_SHOWR, S_CAM_BTNR, S_CAM_RESETT, S_CAM_RESTORE, S_CAM_RESTALL, S_CAM_DESPAWN, S_CAM_OLD, S_CAM_SAVE, S_REM_TEX, S_REM_SEL, S_REM_X, S_REM_Y, S_REM_Z, S_REM_P, S_REM_W, S_REM_R, S_REM_RESET, S_REM_BACK, S_BACK_GRAPHIC,
       // page 2: MODS
       S_HD, S_ALLSOUNDS, S_SV_ENTRY, S_SPIN_HAPTIC, S_WSOUNDS, S_HSND_HOLSTER, S_HSND_DRY, S_HSND_UZI, S_REAL_MENU, S_MOD_REALISTIC, S_MOD_THROW, S_MOD_PICKUP, S_MOD_CROUCH, S_MOD_GROUNDGUN, S_MOD_THROWWORLD, S_MOD_FREEHOLSTER, S_MOD_PUTDOWN, S_MOD_MANUALREL, S_MOD_AUTOAMMO, S_MOD_WALLPUSH, S_MOD_EYEWALL, S_REAL_BACK, S_TEST_MENU, S_MUSIC_ON, S_MUSIC_VOL, S_MUSIC_TRACK, S_BACK_MODS,
       // page 3: COMFORT
       S_STABLEVIEW, S_VIGNETTE, S_SNAP, S_TURNSPEED, S_BLINK, S_MOVE, S_SCALE, S_EYE, S_HANDVIS, S_BACK_COMFORT,
       // page 4: CONTROLS
       S_AIM, S_HAND, S_LASER, S_INF_BT, S_CROUCH_SPD, S_GUN, S_BULLETBTN, S_PAINKILLER, S_JUMPDODGE, S_BACK_CONTROLS,
       // page 5: LANGUAGE
       S_CZSUBTITLES, S_SUBLANG, S_COMICCZ, S_GAMELANG, S_BACK_LANGUAGE,
       // page 6: TEST ZBRANI (opened from MODS)
       S_TEST_ALL, S_TEST_BERETTA, S_TEST_DUAL_BERETTA, S_TEST_DESERT_EAGLE, S_TEST_SAWED_OFF, S_TEST_PUMP_SHOTGUN, S_TEST_JACKHAMMER, S_TEST_INGRAM, S_TEST_DUAL_INGRAM, S_TEST_COLT, S_TEST_SNIPER, S_TEST_M79, S_TEST_GRENADE, S_TEST_MOLOTOV, S_TEST_BACK,
       // page 7: HOLSTERS (MPVR_HOLSTERS_0954)
       S_HS_ON, S_HS_VIS, S_HS_CFG, S_HS_CAL, S_HS_BACK,
       // page 9: CONFIGURE HOLSTERS (MPVR_HOLSTER_MODES_0955)
       S_HS_SLOT0, S_HS_SLOT_LAST = S_HS_SLOT0 + HOLSTER_COUNT - 1, S_HS_CFGBACK,
       // page 8: HOLSTER POSITIONS (X right, Y up, Z forward per holster)
       S_HS_OFF0, S_HS_OFF_LAST = S_HS_OFF0 + HOLSTER_COUNT * 3 - 1, S_PK_CAL0, S_PK_CAL_LAST = S_PK_CAL0 + 5, S_SF_MM, S_SF_DBG, S_SF_SAVE, S_SF_UNDO, S_SF_RESET, S_ED_ENTRY, S_ED_ON, S_ED_MODEL, S_ED_AMOUNT, S_ED_PATTERN, S_ED_GAP, S_ED_ROWS, S_ED_LIQUID, S_ED_FILL, S_ED_SCALE, S_ED_HEIGHT, S_ED_SNAP, S_ED_SAVE, S_ED_UNDO, S_ED_BACK, S_EN_ENTRY, S_EN_ON, S_EN_SEL, S_EN_BOOK, S_CE_LOOK, S_SAVES_DEL, S_TEX4K, S_HOME_ENTRY, S_HOME_PX, S_HOME_PY, S_HOME_PZ, S_KN_ON1, S_KN_A1, S_KN_Y1, S_KN_O1, S_KN_S1, S_KN_ON0, S_KN_A0, S_KN_Y0, S_KN_O0, S_KN_S0, S_KN_R, S_KN_H0, S_KN_H1, S_KN_H2, S_KN_H3, S_KN_H4, S_KN_H5, S_HOME_BACK, S_AR_CABINET, S_AR_BENCHTREE, S_AR_GUNRACK, S_AR_ADDDBL1304, S_AR_ADDREV1304, S_AR_ADDFLINT1304, S_AR_ADDSTK1311, S_AR_ADDWD1324, S_AR_ADDMN1346, S_AR_ADDGB1371, S_AR_ADDGD1372, S_AR_ADDGI1373, S_AR_ADDGC1373, S_AR_ADDGS1373, S_AR_ADDGQ1374, S_AR_ADDGZ1374, S_AR_ADDGY1374, S_AR_ADDGJ1374, S_AR_ADDMB1472, S_AR_ADDTBL1376, S_AR_WWIN1381, S_AR_RACK1383, S_AR_ARRANGE, S_AR_RACKLOCK, S_IT_ENTRY, S_IT_GROUND, S_IT_ON, S_IT_SEL, S_IT_ADD, S_IT_DEL, S_IT_BACK, S_EN_RAD, S_EN_FPS, S_EN_ZOOM, S_EN_FREEZE, S_EN_ZONE, S_EN_TEST, S_EN_STOP, S_EN_CLEAR, S_EN_DEL, S_EN_SAVE, S_EN_SIMEND, S_EN_BACK, S_PH_CAL0, S_PH_CAL_LAST = S_PH_CAL0 + 5, S_IH_EDIT, S_FLOOR_GAP, S_WALL_GAP, S_GROUND_MM, S_AM_ENTRY, S_AM_ON, S_AM_RAD0, S_AM_RAD_LAST = S_AM_RAD0 + 13, S_AM_BACK, S_BK_ENTRY, S_BK_PLACE, S_BK_NUM0, S_BK_NUM_LAST = S_BK_NUM0 + 20, S_BK_SAVE, S_BK_UNDO, S_BK_RESET, S_BK_BACK, S_HS_RESETPOS, S_HS_CALBACK,
       S_AR_ENTRY, S_AR_STATUS, S_AR_ON, S_AR_TYPE, S_AR_ADD, S_AR_NEXT, S_AR_X, S_AR_Y, S_AR_Z, S_AR_YAW, S_AR_PITCH, S_AR_ROLL, S_AR_SCALE, S_AR_SNAP, S_AR_DUP, S_AR_DEL, S_AR_SAVE, S_AR_RELOAD, S_AR_RESET, S_AR_PLACE, S_AR_COLOR, S_AR_HX, S_AR_HY, S_AR_HZ, S_AR_HP, S_AR_FREEZE, S_AR_PHYS, S_AR_RSEL, S_AR_ALLN, S_AR_SAVELAY, S_AR_GRABR, S_AR_BTNPOS, S_AR_RESETW, S_AR_BACK, S_WC_ENTRY, S_WC_STATUS, S_WC_MODE, S_WC_WEAPON, S_WC_HAND, S_WC_FINE, S_WC_SAVE, S_WC_CANCEL, S_WC_RESET, S_WS_0, S_WS_1, S_WS_2, S_WS_3, S_WS_4, S_WS_5, S_WS_6, S_WS_7, S_WS_8, S_WW_0, S_WW_1, S_WW_2, S_WW_3, S_WW_4, S_WW_5, S_WW_6, S_WW_7, S_WW_8, S_HC_MODEL, S_HC_W, S_HC_SC, S_HC_0, S_HC_1, S_HC_2, S_HC_3, S_HC_4, S_HC_5, S_WC_BACK, S_HOUSE_TEX, S_BODY_HANDS, S_BODY_SHOW, S_BODY_X, S_BODY_Y, S_BODY_Z, S_BODY_P, S_BODY_W, S_BODY_R, S_BODY_SW, S_BODY_SH, S_BODY_SB, S_BODY_CURL, S_FED_AUTO, S_FED_ON, S_FED_HAND, S_FED_GRIP, S_MAG_CAP, S_ICO_CAL, S_THUMB_NB, S_FED_UNDO, S_FED_RF, S_FED_RW, S_FED_COPY, S_FED_WRAP, S_FED_WRAPALL, S_FED_RTH, S_FED_RALL, S_BODY_COAT, S_BODY_CBT, S_BODY_CBK, S_BODY_CUP, S_BODY_CSW, S_BODY_CTH, S_BODY_CTT, S_BODY_SLX, S_BODY_SLY, S_BODY_SWX, S_BODY_SWY, S_BODY_WFP, S_BODY_WX, S_BODY_WY, S_BODY_WZ, S_BODY_RTH, S_BODY_RLN, S_BODY_FTH, S_BODY_FLN, S_BODY_ANG, S_BODY_ANF, S_BODY_FCW, S_BODY_F0, S_BODY_F1, S_BODY_F2, S_BODY_F3, S_BODY_F4, S_BODY_F5, S_BODY_F6, S_BODY_F7, S_BODY_F8, S_BODY_F9, S_BODY_RESET, S_BODY_BACK, S_CE_ENTRY, S_CE_STATUS, S_CE_ON, S_CE_ADD, S_CE_DUP, S_CE_DX, S_CE_DZ, S_CE_DH, S_CE_ROT, S_CE_WEAPON, S_CE_HP, S_CE_AI, S_CE_ACT, S_CE_ACTR, S_CE_TRIG, S_CE_DEL, S_CE_UNDO, S_CE_REDO, S_CE_SAVE, S_CE_TEST, S_CE_RESTART, S_CE_RESET, S_CE_EXPORT, S_CE_BACK, S_CE_LBL, S_CE_LNK,   // DEV321: CHARACTER EDITOR
       S_CE_SNAP, S_CE_HOFF, S_CE_HOME, S_CE_SPAWN, S_CE_SPN, S_CE_DELAY, S_CE_LINK, S_CE_NOW, S_CE_MOVE, S_CE_WPADD, S_CE_WPDEL, S_CE_BACK2, S_CL_ROW0, S_CL_ROW1, S_CL_ROW2, S_CL_ROW3, S_CL_ROW4, S_CL_ROW5, S_CL_ROW6, S_CL_ROW7, S_CL_ROW8, S_CL_ROW9, S_CL_ROW10, S_CL_ROW11, S_CL_PAL, S_CL_DELNEAR, S_CL_DELR, S_CL_AUTO, S_CL_ADD, S_CL_BACK,   // DEV322
       S_RD_ENTRY, S_RD_STATUS, S_RD_DANCER, S_RD_MUSIC, S_RD_ANIM, S_RD_CLIP, S_RD_SPEED, S_RD_LOOP, S_RD_BEARD, S_RD_MOUST, S_RD_HAIRCOL, S_RD_PLACE, S_RD_X, S_RD_Y, S_RD_Z, S_RD_ROT, S_RD_SCALE, S_RD_VOL, S_RD_DIST, S_RD_BPM, S_RD_BEAT, S_RD_BRIGHT, S_RD_SAVE, S_RD_RESET, S_RD_BACK, S_HB_ENTRY, S_LK_HAIR, S_LK_HMODEL, S_LK_HCOL, S_LK_BEARD, S_LK_BDENS, S_LK_MOUST, S_LK_MDENS, S_LK_BCOL, S_LK_EYE, S_LK_EXPR, S_LK_LAYERS, S_LK_SAVE, S_HB_BEARD, S_HB_BLEN, S_HB_MLEN, S_HB_SIDE, S_HB_NECK, S_HB_DENS, S_HB_BCOL, S_HB_HAIR, S_HB_TOP, S_HB_SIDES, S_HB_BRAID, S_HB_WRAP, S_HB_HCOL, S_HB_PTLEN, S_HB_PTY, S_HB_PTX, S_HB_PTANG, S_HB_PTDROOP, S_HB_PTTHICK, S_HB_PTBRAID, S_HB_BBLEN, S_HB_BBY, S_HB_BBZ, S_HB_BBTHICK, S_HB_IMPX, S_HB_IMPY, S_HB_IMPZ, S_HB_IMPSC, S_HB_IMPTILT, S_HB_IMPFLIP, S_HB_TVPRESET, S_HB_BASSET, S_HB_MASSET, S_HB_MSCALE, S_HB_MY, S_HB_MZ, S_HB_HSCALE, S_HB_HY, S_HB_HZ, S_HB_EYESZ, S_HB_EYEZ, S_HB_PRESET, S_HB_SAVE, S_HB_BACK,   // DEV310: RAGNA ROCK - TECHNO DANCER
       S_DEV_ENTRY, S_DEV_WARNING, S_DEV_MAP, S_DEV_START, S_DEV_CANCEL, S_DEV_RETURN, S_DEV_BACK,
       S_WH_MODE, S_WH_HAND, S_WH_VIS, S_WH_SL0L1138, S_WH_SL0A1138, S_WH_SL1L1138, S_WH_SL1A1138, S_WH_PLACE1140, S_WH_BACK,   // MPVR_WRIST_HUD_DEV23: page WRIST HUD
#ifdef MPVR_DEV_PACKAGE
       S_EXTRAS_FIRST, S_EXTRAS_LAST=S_EXTRAS_FIRST+106,   /* MPVR_CUTSCENE_TEST_DEV64: +8 rows (DEV package only) */
#else
       S_EXTRAS_FIRST, S_EXTRAS_LAST=S_EXTRAS_FIRST+96,
#endif
         /* MPVR_PHOTO_0900: +10 rows */   /* MPVR_PROPS_DEV56: +30 rows */   // MPVR_SCOPE_CAL_09550: +7 rows
       S_HEIGHT_OFFSET, S_CROUCH_EXTRA, S_HEIGHT_BACK,
       S_SHOT_ENTRY, S_SHOT_WEAPON, S_SHOT_HAND, S_SHOT_PITCH, S_SHOT_YAW, S_SHOT_SAVE, S_SHOT_RESET, S_SHOT_LINE, S_SHOT_BACK, S_PERF_MODE, S_HOUSE_FIXED, S_DM_DISP, S_MENU_SLOW, S_FLAME_VOL, S_FLAME_HEAT, S_HEAT_W, S_HEAT_H, S_HEAT_X, S_HEAT_Y, S_HEAT_Z, S_MOLV1_LOAD, S_MOLV1_SAVE, S_RAG_MOTION, S_FOVEATION, S_ROSCOE_ON, S_ROSCOE_X, S_ROSCOE_Y, S_ROSCOE_Z, S_ROSCOE_YAW, S_ROSCOE_MIR, S_SECRET_OPEN, S_CHAPTERS_OPEN, S_EW_ENTRY, S_EW_WEAPON, S_EW_X, S_EW_Y, S_EW_Z, S_EW_PITCH, S_EW_YAW, S_EW_ROLL, S_EW_RESET, S_EW_BACK, S_MOLOTOV_HD, S_TWO_RAD, S_GREN_HD, S_GR_SIZE, S_GR_TX, S_GR_TY, S_GR_TZ, S_NB_SEL, S_PK_SEL, S_NB_X, S_NB_Y, S_NB_Z, S_PAIN_HD, S_GND_X, S_GND_Y, S_GND_Z, S_GND_RX, S_GND_RY, S_GND_RZ, S_BODY_ITEM, S_MOLOTOV_LABEL, S_LT_ADD, S_LT_VFX, S_LT_VFXSIZE, S_MOL_VFX, S_MOL_SIZE, S_MOL_BURN, S_MOL_IGNITE, S_MOL_FX, S_MOL_FY, S_MOL_FZ, S_MOL_PREVIEW, S_LT_LIDTIME, S_LT_RESTTIME, S_MOL_SND, S_MOL_LIT, S_MOL_HAP, S_MOL_SHK, S_MOL_SHT, S_LT_SND, S_GR_FUSE, S_GR_REACH, S_GR_PULL, S_GR_MOUTH, S_PK_TIME, S_PK_TWIST, S_PK_ANGLE, S_PK_GLASS, S_PK_SPIN, S_PK_REST, S_PK_THUMB, S_DM_SIZE, S_DM_X, S_DM_Y, S_DM_Z, S_DM_TILT, S_DM_TOUCH, S_MOL_SMALL, S_LT_SMALL, S_MOL_EXT, S_MOL_BAL, S_MOL_SWIDTH, S_PK_BAL, S_PK_WIDTH, S_PK_TOL, S_PK_HAPTIC, S_PK_SETNEAR, S_PK_NEARD, S_PK_PILLS, S_PK_SETFAR, S_PK_FARD, S_PK_FARVOL, S_PK_SND, S_PK_OPENSND, S_PK_CLOSESND, S_LT_WIDTH, S_MOL_WIDTH, S_FL_FPS, S_FL_BEND, S_LT_FLICK, S_LT_FLICKDIR, S_LT_BELT, S_LT_LID, S_LT_PART, S_LT_FX, S_LT_FY, S_LT_FZ,
       S_SV_MOL, S_SV_SHK, S_SV_PAIN, S_SV_GREN, S_SV_W0, S_SV_W1, S_SV_W2, S_SV_W3, S_SV_W4, S_SV_W5, S_SV_W6, S_SV_W7, S_SV_W8, S_SV_NEAR, S_SV_FAR, S_SV_NEARD, S_SV_FARD, S_SV_BACK, S_SV_LT, S_SV_BASS, S_SV_TEST, S_SV_INTRO, S_FH_CAL, S_FH_FORGET, S_WIZ, S_SHOT_SHOW, S_SHOT_X, S_SHOT_Y,
       S_N_ITEM_MOL, S_N_ITEM_GR, S_N_ITEM_PK, S_N_ITEM_LT, S_N_ITEM_DM, S_N_ITEM_AM, S_NB_ITEMS, S_NB_MOL, S_NB_GR, S_NB_PK, S_NB_LT, S_NB_DM, S_NB_CAMMO, S_NB_CWM, S_NB_CAL, S_N_B_ARMS, S_N_B_FING, S_N_B_COAT, S_NB_BODY, S_NB_ARMS, S_NB_FING, S_NB_COAT, S_N_G_PERF, S_N_G_VIEW, S_N_G_MENU, S_N_G_FX, S_NB_GRAPHIC, S_NB_PERF, S_NB_VIEW, S_NB_MENU, S_NB_FX, S_N_C_BTN, S_NB_CONTROLS, S_NB_BTN, S_N_M_SND, S_NB_MODS, S_NB_SND, S_N_DEV, S_NB_DEV, S_BOARD_ON, S_BOARD_X, S_BOARD_Y, S_BOARD_Z, S_WEAPON_STAY, S_APPLY_ALL, S_N_B_MAX, S_NB_MAX, S_MB_Z, S_MB_X, S_MB_Y, S_MB_YAW, S_MB_SIZE, S_MB_SHOW, S_MB_CUBES, S_MPE_ENTRY, S_MPE_STATUS, S_MPE_WIN, S_MPE_ENEMIES, S_MPE_ZONES, S_MPE_PROPS, S_MPE_ITEMS, S_MPE_UNDO, S_MPE_REDO, S_MPE_SAVE, S_MPE_RESTART, S_MPE_MISSION, S_MPE_BACK,   // DEV1042
       S_Q2L_LYING, S_Q2L_H0, S_Q2L_H1, S_Q2L_H2, S_Q2L_H3, S_Q2L_H4, S_Q2L_H5,   /* MPVR_Q2_LITE_SET_DEV1403 */
       S_RENDER_SCALE1479, S_RENDER_PCT1481, S_MSAA1483, S_REFRESH1483, S_SHARPEN1483, S_PERFHUD1483, S_HOUSE_PCT1485, S_NEWSND1521, S_GMUZ_ENTRY, S_GMUZ_STATUS, S_GMUZ_HAND, S_GMUZ_X, S_GMUZ_Y, S_GMUZ_Z, S_GMUZ_SHOW, S_GMUZ_RECOIL1592, S_PHYS1312, S_TVKC1352, S_STAT1313, S_FEET1327, S_GORE1183, /* MPVR_GORE_1183 */ S_MELEE1202, /* MPVR_MELEE_1202 */ S_DYNRES1189, /* MPVR_DYNRES_1189 */ S_DMBODY1192, /* MPVR_DISCMAN_BODY_1192 */ S_REDDOT1204, /* MPVR_RED_DOT_1204 */ S_KILLCAM1594, S_OUTFIT1594, S_GMUZ_RESET, S_GMUZ_BACK, S_GLOVES1546, S_RH_ENTRY, S_RH_X, S_RH_Y, S_RH_Z, S_RH_WX, S_RH_WY, S_RH_WZ, S_RH_RESET, S_RH_BACK, S_EN_PROF1000, S_LOCO1120, S_WHB1141, S_WHP1141, S_SPIN1146, S_GRIP1160, S_PULL1161, S_RAGDOLL1599, S_RG_ENTRY, S_RG_FORCE, S_RG_MUSCLE, S_RG_STIFF, S_RG_FRIC, S_RG_GRAV, S_RG_HEIGHT, S_RG_REPLAY, S_RG_RESET, S_RG_BACK, S_CALRESTORE1220, S_RB_ENTRY, S_RB_0, S_RB_12 = S_RB_0 + 12, S_RB_STICKS, S_RB_RESET, S_RB_BACK, /* MPVR_REBIND_1355 */ S_SWAP1249, S_FIREMENU1296, S_PH1300, S_PHADJ1301, S_C44_ARMS, S_C44_CALH, S_C44_MBR, S_C44_HSBH, S_C44_HSR, S_C44_WHUD, S_C44_PS1, S_C44_PL1, S_C44_PS2, S_C44_PL2, S_C44_PS3, S_C44_PL3, S_C44_ARM0, S_C44_ARML = S_C44_ARM0 + 25, S_C44_RL, S_C44_RR, S_C44_ABACK, S_COUNT };   // DEV673
static_assert(S_COUNT <= 2048, "the options table holds 2048 rows");   /* 1161 */   // DEV388   // DEV330   // DEV306
enum { P_MAIN, P_GRAPHIC, P_MODS, P_COMFORT, P_CONTROLS, P_LANGUAGE, P_TEST, P_HOLSTERS, P_HOLSTER_CAL, P_HOLSTER_CFG, P_MISSION_DEV, P_SOUNDS };
static constexpr int P_WRIST = 12;   // MPVR_WRIST_HUD_DEV23 (pages 20+ belong to menu_extensions)
extern float g_wristHudMode, g_wristHudHand, g_wristHudVis;   // vr_hands.h / wrist_hud.h
float g_physJolt1312 = 0.f;   /* MPVR_PHYS_SWITCH_1312: 0 the original physics (default), 1 Jolt */
float g_weaponPull1161 = 0.f;   /* MPVR_WEAPON_PULL_1161: metres farther than the realistic reach */
float g_gripToggle1160 = 0.f; extern "C" float mpvr_grip_toggle1160() { return g_gripToggle1160; }   /* MPVR_GRIP_TOGGLE_1160: 1 = press on / off */
float g_gunSpin1146 = 1.f;   /* MPVR_GUN_SPIN_OFF_1146: 0 = no gun spins on the finger */
static const char* kWristModeNames[] = {"WRIST HUD", "CLASSIC HUD", "OFF"};
static const char* kWristHandNames[] = {"LEFT HAND", "RIGHT HAND"};
static const char* kWristVisNames[] = {"ALWAYS VISIBLE", "WRIST GLANCE"};
// MPVR_LOC_DEV31: the game's own languages (text, comics, voices); a language without its files is marked (NENI)
static const char* const kGameLangBase[] = {"ENGLISH", "FRANCAIS", "ESPANOL", "ITALIANO", "RUSSKIY", "DEUTSCH", "Português (Portugal)", "Português (Brasil)", "CESTINA"};   /* MPVR_CZ_INSTALLER_DEV1451: + Czech */
static float kGameLangValues[] = {0, 1, 2, 3, 4, 6, 7, 8, 9};
static const char* kGameLangNames[9] = {"ENGLISH", "FRANCAIS", "ESPANOL", "ITALIANO", "RUSSKIY", "DEUTSCH", "Português (Portugal)", "Português (Brasil)", "CESTINA"};
bool mpvr_game_language_available(int lang);   // game.cpp
static void game_language_names() {
    static std::string names[9];
    for (int i = 0; i < 9; i++) { names[i] = kGameLangBase[i]; if (!mpvr_game_language_available((int)kGameLangValues[i])) names[i] += " (NENI)"; kGameLangNames[i] = names[i].c_str(); }
}
static const char* kCutsceneNames[] = {"IMMERSIVE VR", "CINEMA SCREEN", "ORIGINAL CAMERA VR"};   // MPVR_CUTSCENE_MODE_DEV31
extern float g_cutsceneMode;   // game.cpp
static const char* kMenuStyleNames[] = {"CLASSIC", "VR CITY"};   // MPVR_CINEMENU_DEV31 (DEV only)
extern float g_mainMenuStyle;   // mission_dev.cpp
static const char* kMenuEnvNames[] = {"MAX'S HOUSE", "NIGHT CITY"};   // MPVR_CINEMENU_ENV_DEV52 (DEV only)
extern float g_menuEnv;         // game.cpp
extern float g_gameLanguage;   // game.cpp
float g_sndNew1521 = 1.f; static const char* kOldNew1521[] = {"OLD", "NEW"};   /* MPVR_NEW_SOUNDS_DEV1521 */
static PanelItem g_panelItems[S_COUNT];
static const char* kSettingKeys[S_COUNT];   // file key per row (null = not saved), filled in settings_init
extern float g_stableView;                  // game.cpp: STABLE VIEW (MPVR_STABLE_VIEW_096)
extern float g_modThrow, g_modHandPickup, g_modCrouch; extern float g_modManualReload, g_modAutoAmmo;   /* MPVR_REALISM_BOARD_DEV1555 (gun.cpp) */   // MPVR_MOD_TOGGLES_0910 (holsters.cpp, gun.cpp, controls.cpp)
extern float g_modGroundGun, g_modThrowWorld, g_modFreeHolster, g_modPutDown, g_modWallPush, g_modEyeWall, g_modRealistic;   // (gun.cpp, holsters.cpp)
static constexpr int P_REAL = 13;   // MODS > REALISTIC
static constexpr int P_EDITOR = 14;   // DEV235: LEVEL EDITOR
static constexpr int P_ENC = 15;   // DEV251: ENCOUNTERS
extern float g_simEnd;   // DEV306: endcredits.h
float g_recZoom = 100.f;   // DEV459
extern float g_enBook; static const char* kEnBookNames[4] = {"AUTO", "1", "2", "3"}; static float kEnBookVals[4] = {0.f, 1.f, 2.f, 3.f};   // DEV766
extern float g_enActive, g_enSel, g_enRadius, g_recFps, g_enFreeze; void gun_enc_action(int what);   // gun.cpp
extern float g_pkHandOff[3], g_pkHandRot[3];   // DEV253
extern float g_itemEdit; void gun_item_cal_save();   // DEV325 (gun.cpp)
extern float g_handFloorGap, g_handWallGap, g_groundMm;   // DEV332 (game.cpp)
extern float g_ammoRadCm[32], g_ammoEdit; void gun_ammo_save();   // DEV254
static constexpr int P_AMMO = 16;
static constexpr int P_BOOKS = 17;   // DEV266: BOOK PLACEMENT EDITOR
static constexpr int P_DANCER = 18;   // DEV310: RAGNA ROCK - TECHNO DANCER
static constexpr int P_CHAR = 19;   // DEV321: CHARACTER EDITOR
static constexpr int P_HAIR = 30;   // DEV328: TECHNO VIKING > HAIR & BEARD EDITOR
extern float g_hbPtLen, g_hbPtY, g_hbPtX, g_hbPtAng, g_hbPtDroop, g_hbPtThick, g_hbPtBraid, g_hbBbLen, g_hbBbY, g_hbBbZ, g_hbBbThick, g_hbImpX, g_hbImpY, g_hbImpZ, g_hbImpScale, g_hbImpTilt, g_hbImpFlip; void ragna_hair_tv_preset();   // DEV329
extern float g_hbBAsset, g_hbMAsset, g_hbMDens, g_hbMScale, g_hbMY, g_hbEye, g_hbEyeSize, g_hbEyeDepth, g_hbExpr, g_hbLayers, g_lkHair, g_lkBeard, g_lkMoust; void ragna_hair_look(int which);   // DEV330
extern float g_hbMZ, g_hbHModel, g_hbHScale, g_hbHY, g_hbHZ;   // DEV331
static const char* const kHbHairModelNames[15] = {"NONE", "MODEL 1", "MODEL 2", "MODEL 3", "MODEL 4", "MODEL 5", "MODEL 6", "MODEL 7", "MODEL 8", "MODEL 9", "MODEL 10", "MODEL 11", "MODEL 12", "MODEL 13", "MODEL 14"};
static const char* const kLkHairNames[4] = {"0 BALD (SHAVED HEAD)", "1 VERY SHORT", "2 SHORT ROUGH", "3 TECHNO VIKING"};
static const char* const kLkBeardNames[8] = {"0 NONE", "1 FINE STUBBLE", "2 HEAVY STUBBLE", "3 SHORT BEARD", "4 FULL BEARD", "5 TECHNO VIKING BEARD", "6 LONG CARD BEARD", "7 FAUN BEARD"};
static const char* const kLkMoustNames[4] = {"0 NONE", "1 FINE", "2 MEDIUM", "3 STRONG (VIKING)"};
static const char* const kLkEyeNames[6] = {"MODEL (AS IT IS)", "BLUE", "GREEN", "BROWN", "GREY", "DARK"};
static const char* const kLkExprNames[5] = {"0 NEUTRAL", "1 SLIGHTLY ANGRY", "2 ANGRY", "3 AGGRESSIVE", "4 TECHNO VIKING RAGE"};
static const char* const kHbAssetNames[6] = {"NONE", "LONG CARD BEARD (BEARD-1)", "VIKING BEARD", "SIGMUND", "SCRUFFY", "FAUN"};
extern float g_hbBeard, g_hbBeardLen, g_hbMoustLen, g_hbSide, g_hbNeck, g_hbDens, g_hbBeardCol, g_hbHair, g_hbTop, g_hbSides, g_hbBraid, g_hbWrap, g_hbHairCol; void ragna_hair_preset();   // DEV328 (ragna_dancer.h)
static const char* const kHbBeardNames[7] = {"NONE (MODEL BEARD)", "FULL BEARD", "VIKING (RAGNAR)", "GOATEE", "CHIN STRAP", "SIDEBURNS ONLY", "IMPORTED (BEARD-1)"};
static const char* const kHbHairNames[8] = {"NONE (MODEL)", "SHAVED", "SHORT", "RAGNAR UNDERCUT + BRAID", "MOHAWK", "LONG", "SHAVED + BRAID", "TECHNO VIKING (SLICKED)"};
static const char* const kHbColNames[12] = {"RAGNAR ASH BLOND", "RAGNAR BEARD (GINGER BROWN)", "DIRTY BLOND", "GOLDEN BLOND", "PLATINUM", "LIGHT BROWN", "DARK BROWN", "BLACK", "GINGER", "AUBURN", "GREY", "WHITE"};
static constexpr int P_ARMORY = 31;   // DEV344: ARMORY & SAFEHOUSE EDITOR
extern float g_arArrange, g_arRackLock; extern float g_arOn, g_arType, g_arPos[3], g_arRot[3], g_arScale; extern char g_arStatus[96]; extern const char* const kArTypeNames[24]; extern float g_arColor, g_arHand[4], g_arFreeze, g_arPhys, g_arGrabR; extern const char* const kArPhysNames[3]; extern const char* const kArColorNames[7]; void armory_action(int what);   // game.cpp (armory.h)
static constexpr int P_WCAL = 33;   // DEV388: DEV > WEAPON CALIBRATION
extern float g_wcMode, g_wcWeapon, g_wcHand, g_wcFine; extern char g_wcStatus[96]; extern const char* const kWcModeNames[4]; extern const char* const kWcWeaponNames[9]; extern const char* const kWcHandNames[2]; extern const char* const kWcFineNames[2]; void wcal_action(int what);
float g_houseTex = 1.f; static const char* const kHouseTexNames[4] = {"LOW (512)", "MEDIUM (1024)", "HIGH (2048)", "ULTRA (4096)"};   // DEV391
float g_armShow; static const char* const kArmShowNames[3] = {"FULL ARMS", "FOREARMS + HANDS", "HANDS ONLY"};   // DEV401
extern float g_repScale[10], g_repWidth[9];   // DEV414 / DEV424 (armory.h)
float g_hcWeapon = 1.f, g_hcScope, g_hcEdit[6]; static const char* const kHcScopeNames[3] = {"BOTH HANDS", "LEFT HAND", "RIGHT HAND"};   // DEV406
float g_coatBody = 100.f, g_coatBack, g_coatUp, g_coatShW = 100.f;   // DEV407: + back / up   // DEV405
float g_fedAuto = 1.f;   // DEV423
extern float g_infBT;   // DEV493: game.cpp
extern float g_crouchSpeed;   // DEV496: controls.cpp
namespace fpsarms { extern float g_thumbNoBase; }   // DEV526 (vr_fpsarms.h)
float g_magCapF;   /* DEV1083 */ float g_icoCal;   /* DEV1136 */ float g_fedOn, g_fedHand, g_fedGrip; int g_fedReq; double g_fedT; static const char* const kFedHandNames[3] = {"AUTO (WEAPON HAND)", "LEFT", "RIGHT"}; static const char* const kFedGripNames[4] = {"PRIMARY GRIP", "FOREGRIP (LOCK SUPPORT HAND)", "SPIN (THUMBREST TOUCH)", "SLIDE RACK (Y: GRASP 1 / 2)"};   // DEV411
float g_watchFps = 1.f, g_watchOff[3]; static const char* const kWatchFpsNames[3] = {"HIDDEN", "LEFT WRIST", "RIGHT WRIST"};   // DEV433
float g_sleeveOff[2], g_sleeveOffW[2];   // DEV430 / DEV431
float g_foreThick = 100.f, g_foreLen = 100.f;   // DEV408
float g_coatTop = 100.f;   // DEV454
float g_coatThick = 140.f, g_fingThick = 100.f, g_fingLen = 100.f;   // DEV404
float g_bodyCoat = 1.f, g_fanimGrip = 1.f, g_fanimFore = 1.f, g_fcWeapon = 1.f, g_fcEdit[10] = {100, 100, 100, 100, 100, 100, 100, 100, 100, 100}; static const char* const kBodyOnOff[2] = {"OFF", "ON"}; static const char* const kFcWeaponNames[14] = {"OTHER", "BERETTA", "BERETTA (2ND)", "DESERT EAGLE", "SAWED-OFF", "PUMP SHOTGUN", "JACKHAMMER / M1014", "INGRAM", "INGRAM (2ND)", "COLT COMMANDO", "SNIPER RIFLE", "M79 GRENADE LAUNCHER", "BASEBALL BAT", "LEAD PIPE"};   // DEV403
float g_gloves1546 = 0.f; static const char* const kGloves1546[5] = {"ORIGINAL (TACTICAL, FINGERLESS)", "NONE (BARE HANDS)", "BLACK LEATHER", "BROWN LEATHER", "BLACK LEATHER, FINGERLESS"};   /* MPVR_GLOVES_DEV1546 */
float g_handsModel, g_armCal[6], g_armShoulder[3] = {36.f, 20.f, 4.f}, g_armCurl = 100.f; static const char* const kHandsModelNames[3] = {"FPS ARMS", "FPS ARMS", "MAX BODY"};   /* MPVR_NO_LOWPOLY_HANDS_DEV1471 */ static constexpr int P_BODY = 34;   // DEV399: VR BODY
static constexpr int P_REM = 32;
static constexpr int P_SHOT = 41;
extern float g_knobOn[2], g_knob[2][4], g_knobR, g_knobHand[6];   // DEV807 (armory.h)
extern "C" { float g_ph1300 = 0.f, g_phAdj1301 = 0.f; int g_phCalReq1300 = 0; }
extern "C" { float g_stat1313 = 0.f, g_natEye1313 = 0.f, g_natGame1313 = 0.f, g_maxLegR1313 = 0.f; }   /* MPVR_STATURE_1313: the height in the game (cm, 0 = Max's own), the house / game own eye height (m), Max's sole / lowest bone */   /* MPVR_HEIGHT_1301: + the shift */   /* MPVR_HEIGHT_1300: the player's eyes above the floor (cm), one for the house and the game */
extern "C" { float g_feetUp1327 = 4.f; }   /* MPVR_FEET_SET_1327: Max's soles above the game floor (cm) */
float g_mbCubes; float g_mbShow; static const char* const kMbShow[4] = {"FULL BODY", "ARMS + HANDS", "FOREARMS + HANDS", "HANDS ONLY"}; static constexpr int P_B_MAX = 79; float g_mbCal[5] = {0.f, 0.f, 0.f, 0.f, 100.f}; static bool g_settingsUp1034;   /* DEV1034: MAX BODY: side, up, forward, turn, size */
static constexpr int P_HOMECAL = 78; float g_homePlant[3];   // DEV792
extern float g_tex4k;   // DEV794 (hd_textures.cpp)
static constexpr int P_ITEMED = 77;   // DEV780
float g_amGroundMm;   // DEV784
static const char* const kAmPickNames[13] = {"ORIGINAL", "12X70 BOX", "22 LR BOX", "308 WIN BOX", "338 LM BOX", "357 MAG BOX", "40 S&W BOX", "45 ACP BOX", "5.56X45 BOX", "7.62 NATO BOX", "7.62X39 BOX", "9MM BOX", "40MM BOX"}; static float kAmPickVals[13] = {0.f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 10.f, 11.f, 17.f};   // DEV788
extern float g_itEdit; static float g_itSel; const char* gun_it_action(int what, int sel); static const char* const kItNames[18] = {"BERETTA", "DESERT EAGLE", "SAWED-OFF", "PUMP SHOTGUN", "JACKHAMMER", "INGRAM", "COLT COMMANDO", "SNIPER", "M79", "AMMO BERETTA", "AMMO INGRAM", "AMMO DESERT EAGLE", "AMMO PUMP SHOTGUN", "AMMO SAWED-OFF", "AMMO COLT COMMANDO", "AMMO JACKHAMMER", "AMMO SNIPER", "AMMO M79"};
static constexpr int P_ENEMYW = 42;   // DEV587
static constexpr int P_CALIB = 40;   // DEV545: CALIBRATION
static constexpr int P_CAMMO = 35;   // DEV494: WEAPON MODELS > AMMO MODELS (CUSTOM)
extern float g_amSel, g_amModelSel, g_amEdit[7], g_amRadEdit, g_amShowR, g_btnRad; extern const char* const kAmTypeNames[12]; extern const char* const kAmModelNames[18]; const char* armory_am(int what);   // DEV365: GRAPHIC > PUMP SHOTGUN MODEL
extern float g_repOn[10], g_remTexQ, g_remCal[6], g_repSel; void rep_cal_rows(int what);   // armory.h (DEV368)
static const char* const kRepSelNames[9] = {"PUMP SHOTGUN", "DESERT EAGLE", "BERETTA", "SAWED-OFF", "M1014 (JACKHAMMER)", "MICRO UZI", "M79", "COLT COMMANDO (M4)", "SNIPER"};
extern float g_repFlash[9], g_flashSize; static const char* const kFlashNames[13] = {"ORIGINAL", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12"};   // DEV455
static const char* const kUziNames[3] = {"ORIGINAL", "MICRO UZI HD", "UZI HD"};   // DEV503
static const char* const kRemModelNames[2] = {"ORIGINAL", "MOSSBERG 590A1 HD"};   /* DEV449 */ static const char* const kHdNames[2] = {"ORIGINAL", "HD MODEL"};
static const char* const kRemTexNames[4] = {"LOW 512", "MEDIUM 1024", "HIGH 2048", "ULTRA 4096"};
static constexpr int P_CHARLIST = 11;
float g_gunRecoil1592 = 100.f; float g_killcam1594 = 1.f, g_outfit1594 = 2.f; static const char* const kOutfit1594[3] = {"SUIT", "LEATHER JACKET", "AS IN THE STORY"}; static constexpr int P_RHAND = 90; float g_rhMove1590[3], g_rhWeap1590[3];   /* MPVR_RIGHT_HAND_DEV1590 */ static constexpr int P_GMUZ = 89; extern float g_gmuzHand1545, g_gmuzEd1545[3], g_gmuzShow1545; extern char g_gmuzStatus1545[96]; extern const char* const kGmuzHand1545[2]; extern const char* const kGmuzShow1545[2]; void gmuz_frame1545();   /* MPVR_GAME_MUZ_DEV1545 */
extern float g_mpeWin; static constexpr int P_MPE = 88; char g_mpeStatus[96] = "MAX PAYNE EDITOR: CHOOSE A TAB";   // MPVR_MPEDITOR_DEV1042
int g_clRow0Index;   // DEV348: S_CL_ROW0 for holsters.cpp   // DEV322: CHARACTER EDITOR > ENEMY LIST (page 11 was free)
extern float g_ceLabelOn, g_ceLinkOn;   /* DEV663 */ extern float g_ceDelR, g_ceAutoSave; extern char g_ceDelLabel[48];   // DEV345
extern float g_ceLook;   // DEV772
extern float g_cePal; extern const char* g_cePalNames[24]; extern int g_cePalN;   // DEV333
extern float g_ceSnap, g_ceHoff, g_ceSpawn, g_ceSpawnN, g_ceDelay, g_ceMove; extern char g_ceRows[12][96]; void gun_ce_action(int what);   // gun.cpp (char_editor.h)
static const char* const kCeSpawnNames[5] = {"IMMEDIATELY", "AFTER STORY SCENE", "ON TRIGGER ZONE", "AFTER ENEMY DEATH", "MANUAL (DEV TRIGGER)"};
static const char* const kCeMoveNames[4] = {"NONE (AI ONLY)", "FOLLOW WAYPOINTS", "PATROL WAYPOINTS", "RUN TO THE PLAYER"};
static void ce_list_rows() { gun_ce_action(18); for (int k = 0; k < 12; k++) g_panelItems[S_CL_ROW0 + k].page = g_ceRows[k][0] ? P_CHARLIST : -1; }   // DEV322
extern float g_ceActive, g_ceDX, g_ceDZ, g_ceDH, g_ceYaw, g_ceWeapon, g_ceHp, g_ceAi, g_ceAct, g_ceActR; extern char g_ceStatus[96]; void gun_ce_action(int what); const char* gun_ce_note();   // gun.cpp (char_editor.h)
static const char* const kCeWeaponNames[16] = {"AS ORIGINAL", "BERETTA", "DUAL BERETTAS", "DESERT EAGLE", "PUMP SHOTGUN", "SAWED-OFF", "JACKHAMMER", "INGRAM", "DUAL INGRAMS", "MP5", "SNIPER", "M79", "GRENADES", "MOLOTOVS", "BASEBALL BAT", "LEAD PIPE"};
static const char* const kCeHpNames[5] = {"AS ORIGINAL", "25 %", "50 %", "75 %", "100 %"};
static const char* const kCeAiNames[11] = {"AS ORIGINAL", "MOBSTER COMBAT", "MERC COMBAT", "STAND AND SHOOT", "CROUCH AND SHOOT", "STAND, SHOOT, STAY", "CROUCH, SHOOT, STAY", "RUN, WALK AND SHOOT", "IDLE UNTIL IT SEES MAX", "MELEE", "MOBSTER DEFENSIVE"};
static const char* const kCeActNames[4] = {"IMMEDIATELY", "AREA TRIGGER", "WITH ITS ORIGINAL", "WHEN IT SEES ME"};   // DEV868
extern float g_rdDancer, g_rdMusic, g_rdAnim, g_rdOff[3], g_rdRot, g_rdScale, g_rdVol, g_rdDist, g_rdBpm, g_rdBeat, g_rdBright; extern float g_rdClip, g_rdSpeed, g_rdLoop;   // DEV313
extern float g_rdBeard, g_rdMoust, g_rdHairCol; extern const char* g_rdBeardNames[12]; extern const char* g_rdMoustNames[12]; extern int g_rdBeardN, g_rdMoustN;   // DEV320
static const char* const kRdHairColNames[8] = {"DARK BLOND", "BLOND", "LIGHT BROWN", "DARK BROWN", "BLACK", "GINGER", "GREY", "WHITE"};
 static const char* const kRdClipNames[3] = {"DANCE (1.2X)", "DANCE FASTER (1.7X)", "VIKING POINT"};   // DEV312
extern char g_rdStatus[96]; void ragna_dancer_action(int what);   // gun.cpp (ragna_dancer.h)
extern float g_bookPlace, g_bookPose[3][7]; void books_action(int what);   // game.cpp (menu_books.h)   // DEV254: AMMO GRAB RADIUS
static const char* const kEnNames[6] = {"1", "2", "3", "4", "5", "6"};
static float kEnVals[6] = {1.f, 2.f, 3.f, 4.f, 5.f, 6.f};
static const char* const kRecFpsNames[3] = {"24", "30", "60"};
static float kRecFpsVals[3] = {24.f, 30.f, 60.f};
extern float g_encProf1000; static const char* const kEncProfNames1000[2] = {"AUTHOR", "MINE"}; static float kEncProfVals1000[2] = {0.f, 1.f};   /* MPVR_ENC_PROFILE_1000 */   // DEV263
extern float g_edActive, g_edModel, g_edScale, g_edHeightMm, g_edSnap, g_edAmount, g_edPattern, g_edGap, g_edRows, g_edLiquid, g_edFill; void gun_editor_save(); void gun_editor_undo();   // gun.cpp
static const char* const kEdNames[2] = {"SHOT GLASS", "TUMBLER"};
static const char* const kEdAmountNames[13] = {"1", "2", "3", "5", "10", "15", "20", "25", "50", "100", "200", "500", "1000"};
static float kEdAmountVals[13] = {1.f, 2.f, 3.f, 5.f, 10.f, 15.f, 20.f, 25.f, 50.f, 100.f, 200.f, 500.f, 1000.f};
static const char* const kEdLiqNames[6] = {"EMPTY", "WHISKEY", "VODKA", "RUM", "RED WINE", "MIXED"};
static const char* const kEdFillNames[5] = {"30 %", "50 %", "60 %", "80 %", "95 %"};
static float kEdFillVals[5] = {30.f, 50.f, 60.f, 80.f, 95.f};
static const char* const kEdPatNames[5] = {"SINGLE", "LINE", "GRID", "PYRAMID", "CIRCLE"};
extern float g_holsterSounds, g_dryFireSound, g_uziReloadSound;   // holsters.cpp: MPVR_HANDLING_SOUND_0900

static void apply_settings() { host_set_hud(g_hudDist, g_hudWidth, g_hudFollow > 0.5f); }

static_assert(S_COUNT <= 2048, "OptionsConfig capacity exceeded");   /* 1161 */   // DEV388   // DEV330   // core/options.cpp holds 128 rows (MPVR_HOLSTERS_0954)
static_assert(sizeof(g_panelItems) / sizeof(g_panelItems[0]) == S_COUNT, "Panel count mismatch");
static float saved_hd, saved_ws, saved_cz, saved_comic, saved_menu_language;
static void hd_title() {
    if (hd_textures::unavailable() && hd_textures::requested > 0.5f)
        panel_set_title("HD NEDOSTUPNE - PUVODNI TEXTURY");
    else if (hd_textures::pending())
        panel_set_title(hd_textures::requested > 0.5f ? "HD ZAPNOUT - RESTARTUJ HRU" : "HD VYPNOUT - RESTARTUJ HRU");
    else if (weapon_sounds::pending())
        panel_set_title(weapon_sounds::requested > 0.5f ? "ZVUKY NEW - RESTARTUJ HRU" : "ZVUKY ORIGINAL - RESTARTUJ HRU");
    else if (weapon_sounds::unavailable() && weapon_sounds::requested > 0.5f)
        panel_set_title("NOVE ZVUKY NEDOSTUPNE - PUVODNI");
    else if (comic_textures::pending()) panel_set_title("COMIC CHANGE - RESTART GAME");
    else if (comic_textures::unavailable() && comic_textures::requested > .5f) panel_set_title("COMIC CZ PACK MISSING OR INVALID");
    else panel_set_title("MAX PAYNE VR  OPTIONS");
}
static void settings_on_saved(int i, bool success) {
    if (success) { saved_hd = hd_textures::requested; saved_ws = weapon_sounds::requested; saved_cz = g_czechSubtitles; saved_comic = comic_textures::requested; saved_menu_language=menu_i18n::requested; }
    else {
        hd_textures::requested = saved_hd;
        weapon_sounds::requested = saved_ws;
        g_czechSubtitles = saved_cz;
        comic_textures::requested = saved_comic;
        menu_i18n::requested=saved_menu_language;
        panel_set_title("CHYBA ULOZENI NASTAVENI");
        return;
    }
    if (i == S_HD || i == S_WSOUNDS || i == S_COMICCZ || i == S_RESET) hd_title();
}

// MPVR_HOLSTERS_0954: each holster lists EMPTY, the weapons the player owns now, and its own saved weapon; never one another holster has.
static void holster_lists(bool full) {
    holster_refresh_choices(full);
    for (int s = 0; s < HOLSTER_COUNT; s++) g_panelItems[S_HS_SLOT0 + s].nnames = g_holsterChoiceCount[s];
}

static void music_menu_sync() {   // MPVR_MUSIC_DEV19: the track list of the music folder into the CURRENT TRACK row
    music_refresh();
    g_panelItems[S_MUSIC_TRACK].names = g_musicChoiceNames;
    g_panelItems[S_MUSIC_TRACK].nnames = g_musicChoiceCount;
}

extern float g_surfMm, g_surfDbg; void gun_surface_apply(); void gun_surface_save(); void gun_surface_undo(); void gun_surface_reset();   // DEV213 (gun.cpp)
static void holster_cfg_visibility() {   // DEV279: REALISTIC MOD hides the weapon-per-holster presets
    extern bool g_classic936; const bool real = g_modRealistic > 0.5f && !g_classic936;   /* MPVR_CLASSIC_HOLSTER_1361 */
    g_panelItems[S_HS_CFG].page = real ? -1 : P_HOLSTERS;
    for (int i = S_HS_SLOT0; i <= S_HS_CFGBACK; i++) g_panelItems[i].page = real ? -1 : P_HOLSTER_CFG;
    const int sel = panel_selected_item(); if (real && sel >= S_HS_SLOT0 && sel <= S_HS_CFGBACK) panel_show_page(P_HOLSTERS);
}
float g_chaptersOpen = 0.f;   // DEV581
float g_secretOpen = 0.f;   /* DEV1008 */
float g_roscoeP[4] = {-5.65f, -4.40f, -31.37f, 0.f}, g_roscoeMir = 1.f;   /* DEV1022: measured */
#ifdef MPVR_DEV_PACKAGE
float g_roscoeOn = 1.f;
#else
float g_roscoeOn = 0.f;
#endif   /* DEV1019 */
extern float g_amRestEdit[6]; void armory_am_rest(int);   // DEV604
float g_molotovLabel = 0.f; extern bool g_molLabelDirty;   // DEV606
#define MPVR_VFX_NAMES
#include "vfx_list.h"
#undef MPVR_VFX_NAMES
float g_lighterLidTime = 0.1f;   // DEV615
float g_lighterRestTime = 0.6f;   // DEV616
float g_shotVol[9] = {100.f, 100.f, 100.f, 100.f, 100.f, 100.f, 100.f, 100.f, 100.f}, g_grenadeVol = 100.f;   /* DEV655 */ float g_spinHaptic = 100.f;   /* DEV657 */ float g_shotNear = 150.f, g_shotFar = 70.f, g_shotNearD = 20.f, g_shotFarD = 65.f;   /* DEV656 */ float g_molLitOnly = 1.f;   /* DEV664 */ float g_molHaptic = 100.f;   /* DEV662 */ float g_molSloshVol = 100.f, g_molSloshTol = 4.f;   /* DEV653 */ float g_molSndVol = 100.f;   // DEV618
float g_painGlass = 45.f;   // DEV628
float g_molExtReach = 15.f;   // DEV639
float g_molSndBal = 0.f, g_molSndWidth = 100.f, g_painSndBal = 0.f, g_painSndWidth = 100.f;   // DEV638
float g_painShakeTol = 3.f;   // DEV633
float g_painHaptic = 100.f;   // DEV651
float g_painPillsVol = 35.f;   // DEV635
float g_painFarVol = 10.f, g_painNearD = 25.f, g_painFarD = 65.f; float armory_pain_dist_cm();   // DEV636
float g_painSndVol = 100.f, g_painCapOpenSnd = 2.f, g_painCapCloseSnd = 3.f; void armory_pain_cap_preview(float);   // DEV632
float g_lighterSndVol = 100.f;   // DEV624
float g_boardOn = 1.f, g_boardOff[3] = {0.f, 0.f, 0.f}, g_weaponStay = 1.f;   // DEV681
float g_pkSel = 0.f, g_nbSel = 0.f, g_nbOff[3] = {0.f, 0.f, 0.f}; static const char* const kNbNames[2] = {"GRENADE", "MOLOTOV"}; static const char* const kPkSelNames[2] = {"PAINKILLERS", "LIGHTER"};   // DEV665
float g_grenHd = 1.f, g_grenFuse = 4.f, g_grenReach = 10.f, g_grenPull = 6.f, g_grenMouth = 13.f; static const char* const kGrenNames[2] = {"ORIGINAL", "GRENADE HD"}; void armory_gren_model(); float* armory_gren_cal(int k); void armory_gren_cal_saved();   // DEV660
float g_painHd = 1.f, g_painCapTime = 0.15f, g_painCapAngle = 120.f, g_painTwist = 0.f, g_painSpin = 0.f, g_painRestTime = 0.6f, g_painThumbFlick = 100.f; static const char* const kPainNames[2] = {"ORIGINAL", "PAINKILLERS HD"}; void armory_pain_model();   // DEV625
float g_lightVol = 100.f, g_bassVol = 100.f, g_introLen = 2.8f; bool g_lightTest = false;   /* DEV956 */
float g_fhCal = 0.f; const char* armory_fh_forget();   /* DEV975 */
float g_shotLineShow = 0.f;   /* DEV996 */ static float g_shotX997, g_shotY997; void armory_shot_offset(int id, float* x, float* y, bool set);   /* DEV997 */
void settings_extract_bundle() { mod_bundle::extract(g_root); }   /* DEV1002 */
float g_allSounds = 1.f;   // DEV619: 0 the game's own, 1 everything enhanced
float g_lighterFlameW = 100.f, g_molFlameW = 100.f, g_flameFps = 18.f, g_flameBend = 100.f;   // DEV617
float g_lighterVfx = 0.f, g_lighterFlameSize = 100.f;   // DEV612
float g_molVfx = 10.f, g_molFlameSize = 300.f, g_molBurn = 60.f, g_molIgnite = 6.f, g_molFlame[3] = {-0.006f, 0.127f, 0.f}, g_molPreview = 0.f; static const char* const kMolPreview[2] = {"OFF", "ON"};   // DEV614: the effect is FIRE 01
extern float g_lighterLid, g_lighterPart, g_lighterFlame[3]; float g_lighterBelt = 1.f, g_lighterFlick = 1.4f, g_lighterFlickDir = 0.f; static const char* const kLtDir[2] = {"NORMAL", "REVERSED"}; void armory_lighter_add();   // DEV609
float g_molotovHd = 1.f; static const char* const kMolotovNames[2] = {"ORIGINAL", "MOLOTOV HD"}; void armory_molotov_model(); extern float g_amPick[9]; void armory_am_pick(int k);   // DEV787   // DEV603
// DEV587: ENEMY WEAPON CALIBRATION: the HD model in an enemy's hand (cm, degrees), one per model, saved at every change
float g_enemyCal[10][6];   /* DEV647: + the Molotov */
static float g_ewSel, g_ewV[6];
static const char* const kEwNames[10] = {"PUMP SHOTGUN", "DESERT EAGLE", "BERETTA", "SAWED-OFF", "M1014", "MICRO UZI", "M79", "MOLOTOV", "COLT COMMANDO M4", "SNIPER"};
static void ew_path(char* p, size_t n) { snprintf(p, n, "%s/mpvr_enemy_weapon.txt", g_root); }
static void ew_load() { char p[600]; ew_path(p, sizeof p); if (FILE* f = fopen(p, "r")) { int k; float v[6]; while (fscanf(f, "%d %f %f %f %f %f %f", &k, v, v + 1, v + 2, v + 3, v + 4, v + 5) == 7) if (k >= 0 && k < 10) memcpy(g_enemyCal[k], v, sizeof v); fclose(f); } }
static void ew_save() { char p[600]; ew_path(p, sizeof p); if (FILE* f = fopen(p, "w")) { for (int k = 0; k < 10; k++) { const float* v = g_enemyCal[k]; fprintf(f, "%d %.2f %.2f %.2f %.1f %.1f %.1f\n", k, v[0], v[1], v[2], v[3], v[4], v[5]); } fclose(f); } }
static int ew_sel() { const int k = (int)(g_ewSel + 0.5f); return k >= 0 && k < 10 ? k : 0; }
// DEV576: the smooth set: the 3D resolution (at restart), the lightest house and weapon textures, foveation.
extern int g_hostFoveation; extern float g_remTexQ, g_resolution, g_houseTex;
static float g_perfMode, g_foveation;
static float g_q2lLying1403, g_q2lHeld1403[6];   /* MPVR_Q2_LITE_SET_DEV1403: light copies not in hand / in hand per weapon */
static const char* const kOffOn1403[2] = {"OFF", "ON"};
static const int kQ2lNv1403[6] = {589320, 71316, 480435, 100140, 496818, 360000};   /* Wildey, flintlock, double barrel, drum shotgun, pump, Anton (q2lite_<nv>.bin) */
bool settings_q2lite1403(int nv, bool lying) { if (lying) return g_q2lLying1403 > 0.5f; for (int k = 0; k < 6; k++) if (kQ2lNv1403[k] == nv) return g_q2lHeld1403[k] > 0.5f; return false; }
static void q2l_preset1403(bool q2) { g_q2lLying1403 = 1.f;   /* MPVR_Q3_LITE_DEV1404: not in hand light on Quest 3 too */ (void)q2; for (int k = 0; k < 6; k++) g_q2lHeld1403[k] = 1.f; }   /* MPVR_LITE_HELD_DEV1486: in hand light on both headsets */
bool settings_q2perf1397() { return g_perfMode > 0.5f; }   /* MPVR_Q2_LITE_DEV1397 */
static const char* const kPerfNames[2] = {"QUEST 3", "QUEST 2"};   /* MPVR_HEADSET_PRESET_DEV1482 */
static const char* const kFovNames[4] = {"OFF", "LOW", "MEDIUM", "HIGH"};
static void perf_preset() { g_recFps = 30.f;   /* MPVR_KILLCAM_SET_DEV1594: both presets record at 30 fps */ g_renderScale1479 = 1.f; g_renderPct1481 = g_perfMode > 0.5f ? 80.f : 138.f; g_housePct1485 = g_renderPct1481;   /* MPVR_GAME_RES_SLIDER_DEV1484: QUEST 2 80 %, QUEST 3 138 % */   /* MPVR_RENDER_SCALE_DEV1479: the preset decides the resolution */
    q2l_preset1403(g_perfMode > 0.5f);   /* MPVR_Q2_LITE_SET_DEV1403 */
    if (g_perfMode > 0.5f) { g_resolution = 5.f; g_houseTex = 0.f; g_remTexQ = 0.f; g_foveation = 2.f; }
    else { g_resolution = 4.f; g_houseTex = 1.f; g_foveation = 0.f; }
    if (g_perfMode > 0.5f) { g_msaaSet1483 = 0.f; g_refreshSet1483 = 0.f; } gfx_host_apply1483();   /* MPVR_GFX_EXTRA_DEV1483: Quest 2 = no MSAA, 72 Hz */
    g_hostFoveation = (int)(g_foveation + 0.5f);
}
void gun_ce_open_menu() { options_open(); panel_show_page(P_CHAR); }   // DEV596
float g_molRagOn = 1.f;   // DEV640
float g_twoGrabR = 10.f, g_manualPumpGrabR = 10.f;   // DEV641
float g_flameVolume = 1.f;   // DEV645
float g_flameHeat = 100.f;   // DEV646
float g_menuSlow = 30.f;   // DEV648
float g_heatOff[3] = {0.f, 0.f, 0.f}, g_heatW = 100.f, g_heatH = 100.f;   // DEV647
float g_molSmallFlame = 0.f, g_lighterSmallFlame = 0.f;   // DEV643
const char* armory_mol_preset(int what);   // DEV644
float g_arFixed = 0.f; void armory_fix_places(); void painkillers_reset_visit();   // DEV634
extern bool g_classic936;   /* DEV940 */
static float g_clHd940 = 0.f, g_clFlash940[9];
bool classic_orig1348() { return g_classic936 && g_clHd940 < 0.5f; }   /* MPVR_CLASSIC_EXP_1348: the original weapon models (our drawing stays on: it holds them with their own grips) */
static void classic940_hd() { g_repOn[9] = 1.f; for (int k = 0; k < 9; k++) { g_repOn[k] = 1.f; g_repFlash[k] = g_clHd940 > 0.5f ? g_clFlash940[k] : 0.f; } g_grenHd = g_painHd = g_molotovHd = g_clHd940 > 0.5f ? 1.f : 0.f; armory_gren_model();   /* DEV941: grenade, painkillers, molotov too */ LOG("MPVR_CLASSIC_MENU_DEV940: HD WEAPONS %s", g_clHd940 > 0.5f ? "ON (their muzzle flashes)" : "OFF (original weapons and flashes)"); }
static void classic940_force() {
    { extern float g_ragdoll1599, g_gore1183, g_gunSpin1146, g_weaponPull1161; g_ragdoll1599 = g_gore1183 = g_gunSpin1146 = g_weaponPull1161 = 0.f; LOG("MPVR_CLASSIC_SEPARATE_1350: CLASSIC: ragdoll, gore, holding enemies, fists, NIGHTWALKER, encounters, gun spin and pull, the house loadout: all OFF"); }
    g_modManualReload = 0.f; g_modAutoAmmo = 1.f; g_outfit1594 = 2.f;   /* MPVR_CLASSIC_EXP_1348: automatic reload, ammo by walking over it, the outfit of the level */
    g_modRealistic = 0.f; for (float* v : {&g_modThrow, &g_modHandPickup, &g_modCrouch, &g_modGroundGun, &g_modThrowWorld, &g_modFreeHolster, &g_modPutDown}) *v = 0.f;
    g_allSounds = 0.f; weapon_sounds::requested = 0.f; g_holsterSounds = 1.f; g_dryFireSound = 0.f; g_uziReloadSound = 0.f; g_musicOn = 0.f; g_rdDancer = 0.f; g_rdMusic = 0.f;
    LOG("MPVR_CLASSIC_MENU_DEV940: CLASSIC: realistic mod off, original sounds, no music, no Techno Viking");
}
const char* mbarm_set1279(int r, int k, int* page); static void mbarm_file1279(const char* nm, bool save); static void mbarm_load1279(); const char* mbody_set1364(int r, int k); const char* cal_row1503(int r, int k); extern float g_mbArm1279[2][13], g_hsAdj1503; extern float g_whPlace1140;   /* MPVR_CLASSIC_MENU_1344 */
static constexpr int P_C44_ARMS = 92;
int rebind_ver1355(); int rebind_cap1355(); int rebind_lab1355(int f); const char* rebind_name1355(int l); const char* rebind_func1355(int f); void rebind_start1355(int f); void rebind_reset1355(int f); bool rebind_swap1355(int set);   /* MPVR_REBIND_1355 (core/rebind1355.h) */
static char s_rbLab1355[13][112]; static float g_rbSwap1355;
void rebind_rows1355() { static int ver = -1; if (ver == rebind_ver1355() || !g_settingsUp1034) return; ver = rebind_ver1355(); g_rbSwap1355 = rebind_swap1355(-1) ? 1.f : 0.f; const int c = rebind_cap1355();
    for (int f = 0; f < 13; f++) snprintf(s_rbLab1355[f], sizeof s_rbLab1355[f], "%s   =   %s", rebind_func1355(f), rebind_name1355(rebind_lab1355(f)));
    static bool was; if (c >= 0 || was) panel_set_title(c >= 0 ? "PRESS THE NEW BUTTON (8 S)" : "THE BUTTON IS SAVED"); was = c >= 0; }
const char* rebind_board1355(int r, int k, int* page) {   /* the board's page 8: rows 0-12: the value / CHANGE, DEFAULT; row 13: NORMAL, SWAPPED, RESET ALL, BACK */
    static char b[160]; b[0] = 0;
    if (r >= 0 && r < 13) { if (k == 2) { rebind_reset1355(r); snprintf(b, sizeof b, "%s: %s", rebind_func1355(r), rebind_name1355(rebind_lab1355(r))); } else { rebind_start1355(r); snprintf(b, sizeof b, "%s: PRESS THE NEW BUTTON", rebind_func1355(r)); } }
    else if (r == 13) { if (k == 0 || k == 1) { rebind_swap1355(k); snprintf(b, sizeof b, "STICKS: %s", k ? "SWAPPED" : "NORMAL"); } else if (k == 2) { rebind_reset1355(-1); snprintf(b, sizeof b, "ALL CONTROLS: DEFAULT"); } else if (k == 3) { *page = 2; snprintf(b, sizeof b, "SETTINGS: PLAYER / BODY"); } }
    return b; }
static void settings_on_change(int i) {
    if (i >= S_RB_0 && i <= S_RB_12) { rebind_start1355(i - S_RB_0); return; } if (i == S_RB_STICKS) { rebind_swap1355(g_rbSwap1355 > 0.5f ? 1 : 0); return; } if (i == S_RB_RESET) { rebind_reset1355(-1); panel_set_title("ALL CONTROLS: DEFAULT"); return; }   /* MPVR_REBIND_1355 */
    if (i >= S_C44_ARMS && i <= S_C44_ABACK) { int pg = 0; const char* s = nullptr;   /* MPVR_CLASSIC_MENU_1344: the settings board's calibration as rows of the VR menu */
        if (i >= S_C44_ARM0 && i <= S_C44_ARML) { mbarm_file1279("mpvr_mbarm1279.txt", true); return; }
        if (i == S_C44_CALH) s = mbody_set1364(9, 0); else if (i == S_C44_MBR) s = mbody_set1364(6, 0); else if (i == S_C44_HSBH) s = cal_row1503(3, g_hsAdj1503 > 0.5f ? 1 : 0); else if (i == S_C44_HSR) s = cal_row1503(3, 2);
        else if (i >= S_C44_PS1 && i <= S_C44_PL3) s = cal_row1503(2, i - S_C44_PS1); else if (i == S_C44_RL || i == S_C44_RR) s = mbarm_set1279(13, i - S_C44_RL, &pg);
        if (s) { static char c44[160]; snprintf(c44, sizeof c44, "%s", s); panel_set_title(c44); LOG("MPVR_CLASSIC_MENU_1344: %s", c44); } return; }
    if (i == S_CALRESTORE1220) { static double armT = -10.0; const double t = now_s();   /* MPVR_CAL_RESTORE_1220 */
        if (t - armT > 6.0) { armT = t; g_panelItems[i].label = "PRESS AGAIN: ALL CALIBRATION BACK TO DEFAULT"; LOG("MPVR_CAL_RESTORE_1220: armed (press again within 6 s)"); return; }
        int bundle_calrestore1220(const char*); const int w = bundle_calrestore1220(g_root); if (w <= 0) { g_panelItems[i].label = "RESTORE FAILED (NOTHING CHANGED)"; return; }
        LOG("MPVR_CAL_RESTORE_1220: done, the game closes: start it again"); _exit(0); }
    if (i == S_WIZ) { void armory_wiz_start(); armory_wiz_start(); options_close(); return; }   /* DEV987 */
    if (i == S_SHOT_X || i == S_SHOT_Y) { armory_shot_offset(shot_cal::ids[std::max(0, std::min(shot_cal::count - 1, (int)(g_shotWeapon + 0.5f)))], &g_shotX997, &g_shotY997, true); return; }   /* DEV997 */
    if (i == S_FH_FORGET) { panel_set_title(armory_fh_forget()); return; }   /* DEV975 */
    if (i == S_SV_TEST) { g_lightTest = true; panel_set_title("LIGHTNING TEST"); return; }   /* DEV956 */
    if (g_classic936 && i == S_REM_MODEL) { classic940_hd(); return; }   /* DEV940 */
    if (i == S_PK_SETNEAR || i == S_PK_SETFAR) { const float d = armory_pain_dist_cm(); (i == S_PK_SETNEAR ? g_painNearD : g_painFarD) = d; static char tl[64]; snprintf(tl, sizeof tl, "%s DISTANCE %.0f CM", i == S_PK_SETNEAR ? "NEAR" : "FAR", d); panel_set_title(tl); return; }   // DEV636
    if (i == S_MOLV1_LOAD) { const char* m = armory_mol_preset(1); if (m) panel_set_title(m); return; }
    if (i == S_MOLV1_SAVE) { static double t0; const double tn = now_s(); if (tn - t0 > 4.0) { t0 = tn; panel_set_title("PRESS AGAIN TO OVERWRITE MOLOTOV V1"); return; } t0 = 0.0; const char* m = armory_mol_preset(2); if (m) panel_set_title(m); return; }   // DEV644
    if (i == S_HOUSE_FIXED) { if (g_arFixed > 0.5f) { armory_fix_places(); panel_set_title("HOUSE ITEMS FIXED HERE (RESET RETURNS HERE)"); } return; }   // DEV634
    if (i == S_PK_OPENSND) { armory_pain_cap_preview(g_painCapOpenSnd); return; } if (i == S_PK_CLOSESND) { armory_pain_cap_preview(g_painCapCloseSnd); return; }   // DEV632
    if (i == S_ALLSOUNDS) { const bool en = g_allSounds > 0.5f; weapon_sounds::requested = en ? 1.f : 0.f; g_holsterSounds = en ? 2.f : 1.f; g_dryFireSound = en ? 1.f : 0.f; g_uziReloadSound = en ? 1.f : 0.f; hd_title(); return; }   // DEV619: the weapons at the next start, the rest at once
    if (i >= S_EW_ENTRY && i <= S_EW_BACK) {   // DEV587
        if (i == S_EW_RESET) memset(g_enemyCal[ew_sel()], 0, sizeof g_enemyCal[0]);
        if (i >= S_EW_X && i <= S_EW_ROLL) { memcpy(g_enemyCal[ew_sel()], g_ewV, sizeof g_ewV); ew_save(); }
        else { if (i == S_EW_RESET) ew_save(); memcpy(g_ewV, g_enemyCal[ew_sel()], sizeof g_ewV); }
        return;
    }
    if (i >= S_GND_X && i <= S_GND_RZ) { armory_am_rest(1); return; }   // DEV604
    if (i == S_MOLOTOV_LABEL) { g_molLabelDirty = true; return; }   // DEV606
    if (i == S_LT_ADD) { armory_lighter_add(); return; }   // DEV609
    if (i >= S_GR_SIZE && i <= S_GR_TZ) { armory_gren_cal_saved(); return; }   // DEV661
    if (i == S_APPLY_ALL) { void armory_apply_all(); armory_apply_all(); panel_set_title("ALL SENT TO THE GAME AND SAVED"); return; }   // DEV699
    if (i == S_GREN_HD) { armory_gren_model(); return; }   // DEV660
    if (i == S_PAIN_HD) { armory_pain_model(); return; }   // DEV625
    if (i >= S_AM_GFX0 && i <= S_AM_GFX8) { armory_am_pick(i - S_AM_GFX0); return; }   // DEV787
    if (i == S_MOLOTOV_HD) { armory_molotov_model(); return; }   // DEV603
    if (i == S_PERF_MODE) { perf_preset(); panel_set_title("RESOLUTION CHANGES AFTER A RESTART"); return; }
    if (i == S_RENDER_PCT1481) { g_renderScale1479 = 1.f; panel_set_title("RESOLUTION CHANGES AFTER A RESTART"); LOG("MPVR_RENDER_SLIDER_DEV1481: render scale %d %% (after a restart)", (int)lroundf(g_renderPct1481)); }
    if (i == S_RENDER_SCALE1479) { panel_set_title("RESOLUTION CHANGES AFTER A RESTART"); LOG("MPVR_RENDER_SCALE_BOARD_DEV1480: render scale choice %d (after a restart)", (int)(g_renderScale1479 + 0.5f)); }   /* MPVR_RENDER_SCALE_DEV1479 */
    if (i == S_RESOLUTION) { const int r = (int)(g_resolution + 0.5f); g_renderPct1481 = r == 5 ? 80.f : r == 3 ? 100.f : 138.f; g_renderScale1479 = 1.f; LOG("MPVR_GAME_RES_SLIDER_DEV1484: the resolution sign -> %d %%", (int)g_renderPct1481); }
    if (i == S_REFRESH1483 || i == S_SHARPEN1483) { gfx_host_apply1483(); LOG("MPVR_GFX_EXTRA_DEV1483: refresh rate %d Hz, sharpening %d", g_refreshGame1483, g_hostSharpen1483); return; }   /* MPVR_GFX_EXTRA_DEV1483 */
    if (i == S_HOUSE_PCT1485) { panel_set_title("RESOLUTION CHANGES AFTER A RESTART"); LOG("MPVR_HOUSE_RES_DEV1485: house resolution %d %% (after a restart)", (int)lroundf(g_housePct1485)); return; }
    if (i == S_MSAA1483) { panel_set_title("ANTIALIASING CHANGES AFTER A RESTART"); LOG("MPVR_GFX_EXTRA_DEV1483: MSAA choice %d (after a restart)", (int)(g_msaaSet1483 + 0.5f)); return; }
    if (i == S_PERFHUD1483) { LOG("MPVR_PERF_HUD_DEV1483: performance readout %s", g_perfHud1483 > 0.5f ? "ON" : "off"); return; }
    if (i == S_FOVEATION) { g_hostFoveation = (int)(g_foveation + 0.5f); return; }
    if (i >= S_SHOT_ENTRY && i <= S_SHOT_BACK) {
        const int action = i == S_SHOT_SAVE ? 2 : i == S_SHOT_RESET ? 3 : (i == S_SHOT_PITCH || i == S_SHOT_YAW) ? 1 : 0;
        panel_set_title(shot_calibration_action(action)); armory_shot_offset(shot_cal::ids[std::max(0, std::min(shot_cal::count - 1, (int)(g_shotWeapon + 0.5f)))], &g_shotX997, &g_shotY997, false); return;   /* DEV997: the rows follow the chosen weapon */
    }

    if (i == S_MPE_WIN) { panel_set_title(g_mpeWin > 0.5f ? "CLOSE THE MENU: THE WINDOW IS IN FRONT OF YOU" : "EDITOR WINDOW CLOSED"); return; }   // DEV1043
    if (i == S_MPE_STATUS) { gun_ce_action(12); ce_list_rows(); snprintf(g_mpeStatus, sizeof g_mpeStatus, "%s", gun_ce_note()); panel_set_title(gun_ce_note()); return; }   // MPVR_MPEDITOR_DEV1042
    if (i >= S_MPE_UNDO && i <= S_MPE_RESTART) { static const int kMpe[] = {3, 4, 5, 7}; gun_ce_action(kMpe[i - S_MPE_UNDO]); ce_list_rows(); panel_set_title(gun_ce_note()); return; }   // the CHARACTER EDITOR codes: UNDO, REDO, SAVE, RESTART
    if(menu_extensions::handle(i))return;
    if (i == S_CL_PAL) return;
    if (i == S_CE_WEAPON) { extern void gun_ce_weapon_edited(); gun_ce_weapon_edited(); }   // DEV333
    g_clRow0Index = S_CL_ROW0;
    if (i == S_AR_WWIN1381) { void armory_ww_open1381(); void panel_set_open(bool); armory_ww_open1381(); panel_set_open(false); return; }   /* MPVR_WEAPON_WINDOW_DEV1381: the menu closes, the window opens in front */
    if (i == S_AR_ADDTBL1376) { const char* armory_add_table1376(); panel_set_title(armory_add_table1376()); return; }   /* MPVR_TABLE_DEV1376 */
    if (i == S_AR_BENCHTREE) { const char* armory_add_bench_tree(); panel_set_title(armory_add_bench_tree()); return; }
    if (i == S_AR_ADDDBL1304 || i == S_AR_ADDREV1304 || i == S_AR_ADDFLINT1304 || i == S_AR_ADDSTK1311 || i == S_AR_ADDWD1324 || i == S_AR_ADDMN1346 || i == S_AR_ADDGB1371 || i == S_AR_ADDGD1372 || i == S_AR_ADDGI1373 || i == S_AR_ADDGC1373 || i == S_AR_ADDGS1373 || i == S_AR_ADDGQ1374 || i == S_AR_ADDGZ1374 || i == S_AR_ADDGY1374 || i == S_AR_ADDGJ1374 || i == S_AR_ADDMB1472) { const char* armory_add_own1304(int); panel_set_title(armory_add_own1304(i == S_AR_ADDDBL1304 ? 0 : i == S_AR_ADDREV1304 ? 1 : i == S_AR_ADDSTK1311 ? 3 : i == S_AR_ADDWD1324 ? 4 : i == S_AR_ADDMN1346 ? 5 : i == S_AR_ADDGB1371 ? 6 : i == S_AR_ADDGD1372 ? 7 : i == S_AR_ADDGI1373 ? 8 : i == S_AR_ADDGC1373 ? 9 : i == S_AR_ADDGS1373 ? 10 : i == S_AR_ADDGQ1374 ? 11 : i == S_AR_ADDGZ1374 ? 12 : i == S_AR_ADDGY1374 ? 13 : i == S_AR_ADDGJ1374 ? 14 : i == S_AR_ADDMB1472 ? 15 : 2)); return; }   /* MPVR_ADD_WEAPON_DEV1304 */
    if (i == S_AR_RACK1383) { const char* armory_add_rack1383(); panel_set_title(armory_add_rack1383()); return; }   /* MPVR_RACK5_DEV1383 */
    if (i == S_AR_GUNRACK) { const char* armory_add_gun_rack(); panel_set_title(armory_add_gun_rack()); return; }   /* DEV1175 */   // DEV1032
    if (i == S_AR_CABINET) { const char* armory_add_cabinet(); panel_set_title(armory_add_cabinet()); return; }   // DEV789
    if (i == S_IT_ADD || i == S_IT_DEL) { panel_set_title(gun_it_action(i == S_IT_ADD ? 0 : 1, (int)(g_itSel + 0.5f))); return; }   // DEV780
    if (i == S_SAVES_DEL) { static double t0; const double tn = now_s(); if (tn - t0 > 4.0) { t0 = tn; panel_set_title("PRESS AGAIN TO DELETE ALL SAVES"); return; } t0 = 0.0; int n = 0, bad = 0; char dn[600]; snprintf(dn, sizeof dn, "%s/savegames", g_root); if (DIR* dir = opendir(dn)) { while (dirent* e = readdir(dir)) { const size_t ln = strlen(e->d_name); if (ln < 5 || strcmp(e->d_name + ln - 4, ".mps")) continue; char fn[900]; snprintf(fn, sizeof fn, "%s/%s", dn, e->d_name); if (remove(fn) == 0) n++; else bad++; } closedir(dir); } for (const char* rec : {"mpvr_scene_saves.txt", "mpvr_scene_progress.txt", "mpvr_holsters_state.txt", "mpvr_chapters.txt", "mpvr_item_saves.txt"}) { char rp[700]; snprintf(rp, sizeof rp, "%s/%s", g_root, rec); remove(rp); } /* DEV779: + the chapters: the books read this file every 3 s */ { void gun_items_fresh(); gun_items_fresh(); } char b[64]; if (bad) snprintf(b, sizeof b, "SAVES DELETED: %d, FAILED: %d", n, bad); else snprintf(b, sizeof b, "SAVES DELETED: %d", n); panel_set_title(b); LOG("MPVR_SAVES_DEL_DEV778: %d saves deleted, %d failed", n, bad); return; }   // DEV778
    if (i == S_CE_LOOK) { gun_ce_action(20); panel_set_title(gun_ce_note()); return; }   // DEV772
    if (i == S_CL_DELNEAR) { gun_ce_action(19); panel_set_title(gun_ce_note()); return; }   // DEV345
    if (i == S_CL_DELR || i == S_CL_AUTO) return;
    if (i >= S_CE_SNAP && i <= S_CL_ADD) {   // DEV322: the detail rows, the ENEMY LIST
        static const int kAct2[] = {11, 11, 14, 11, 11, 11, 17, 13, 11, 15, 16, -1};
        int a = i >= S_CL_ROW0 && i <= S_CL_ROW11 ? 100 + (i - S_CL_ROW0) : i == S_CL_ADD ? 0 : kAct2[i - S_CE_SNAP];
        if (a >= 0) gun_ce_action(a);
        ce_list_rows();
        if (a >= 100 || i == S_CL_ADD) panel_show_page(P_CHAR);
        if (a != 11 && a != -1) panel_set_title(gun_ce_note());
        return;
    }
    if (i >= S_CE_STATUS && i <= S_CE_EXPORT) {   // DEV321: CHARACTER EDITOR (its own file; no saved keys)
        static const int kAct[] = {12, -1, 0, 1, 11, 11, 11, 11, 11, 11, 11, 11, 11, 10, 2, 3, 4, 5, 6, 7, 8, 9};
        static_assert(sizeof kAct / sizeof kAct[0] == S_CE_EXPORT - S_CE_STATUS + 1, "one action per row");
        const int a = kAct[i - S_CE_STATUS]; if (a >= 0) gun_ce_action(a);
        ce_list_rows();   // DEV322
        if (a != 11 && a != -1) panel_set_title(gun_ce_note());
        return;
    }
    if (i >= S_LK_HAIR && i <= S_LK_SAVE) {   // DEV330: the LOOK presets set the detailed rows; SAVE LOOK writes them with the dancer
        if (i == S_LK_HAIR) ragna_hair_look(0); else if (i == S_LK_BEARD) ragna_hair_look(1); else if (i == S_LK_MOUST) ragna_hair_look(2);
        else if (i == S_LK_SAVE) { ragna_dancer_action(1); panel_set_title(g_rdStatus); }
        return;
    }
    if (i >= S_HB_BEARD && i <= S_HB_SAVE) {   // DEV328: values work at once (the geometry is rebuilt); SAVE writes them with the dancer
        if (i == S_HB_TVPRESET) { ragna_hair_tv_preset(); panel_set_title("TECHNO VIKING LOOK SET - SAVE TO KEEP"); }   // DEV329
        if (i == S_HB_PRESET) { ragna_hair_preset(); panel_set_title("RAGNAR LOOK SET - SAVE TO KEEP"); }
        else if (i == S_HB_SAVE) { ragna_dancer_action(1); panel_set_title(g_rdStatus); }
        return;
    }
    if (i >= S_CAM_TYPE && i <= S_CAM_SAVE) { const int w = i == S_CAM_SPAWN ? 1 : (i >= S_CAM_SC && i <= S_CAM_RZ) ? 2 : i == S_CAM_ASSIGN ? 3 : i == S_CAM_RESETT ? 4 : i == S_CAM_RESTORE ? 5 : i == S_CAM_RESTALL ? 6 : i == S_CAM_DESPAWN ? 7 : i == S_CAM_OLD ? 9 : i == S_CAM_SAVE ? 8 : 0;   // DEV494
        const char* m = armory_am(w); if (m) panel_set_title(m); }
    if (i == S_GMUZ_RESET) { g_gmuzEd1545[0] = g_gmuzEd1545[1] = g_gmuzEd1545[2] = 0.f; panel_set_title("MUZZLE FLASH IN THE GAME: RESET"); }   /* MPVR_GAME_MUZ_DEV1545 */
    if (i >= S_GMUZ_STATUS && i <= S_GMUZ_RESET) gmuz_frame1545();
    if (i == S_RG_REPLAY) { int rag1601_replay(); const int n = rag1601_replay(); panel_set_title(n > 0 ? "CLOSE THE MENU: THE BODY FALLS AGAIN" : "NO RAGDOLL HERE YET: SHOOT SOMEBODY FIRST"); return; }   /* MPVR_RAGDOLL_TUNE_DEV1601 */
    if (i == S_RG_RESET) { extern float g_ragTune1601[6]; for (int k = 0; k < 5; k++) g_ragTune1601[k] = 100.f; g_ragTune1601[5] = 0.f; panel_set_title("RAGDOLL TUNING: RESET"); }
    if (i == S_RH_RESET) { for (int k = 0; k < 3; k++) g_rhMove1590[k] = g_rhWeap1590[k] = 0.f; panel_set_title("RIGHT ARM: RESET"); }   /* MPVR_RIGHT_HAND_DEV1590 */
    if (i == S_REM_RESET) { for (float& c : g_remCal) c = 0.f; rep_cal_rows(2); panel_set_title("CALIBRATION RESET"); }   // DEV365 / DEV368
    if (i >= S_REM_X && i <= S_REM_R) rep_cal_rows(0); if (i == S_REM_SEL) rep_cal_rows(1);   // DEV368: per model
    if (i == S_FED_WRAPALL) { g_fedReq = 6; panel_set_title("WRAPPING ..."); return; }   /* DEV1195: the result comes from the editor */
    if (i == S_FED_RTH || i == S_FED_RALL) { g_fedReq = i == S_FED_RTH ? 7 : 8; panel_set_title("RESETTING ..."); return; }   /* DEV1193 */
    if (i >= S_FED_UNDO && i <= S_FED_WRAP) { g_fedReq = 1 + (i - S_FED_UNDO); panel_set_title(i == S_FED_WRAP ? "THUMB WRAPPED (EXPERIMENTAL)" : i == S_FED_UNDO ? "FINGERS: UNDONE" : i == S_FED_RF ? "FINGER RESET" : i == S_FED_RW ? "WEAPON FINGERS RESET" : "COPIED TO THE OTHER HAND"); }   // DEV411
    if (i == S_BODY_RESET) { for (float& c : g_armCal) c = 0.f; g_armShoulder[0] = 36.f; g_armShoulder[1] = 20.f; g_armShoulder[2] = 4.f; g_armCurl = 100.f; panel_set_title("VR BODY CALIBRATION RESET"); }   // DEV399
    if (i >= S_WC_STATUS && i <= S_WC_RESET) { wcal_action(i - S_WC_STATUS); panel_set_title(g_wcStatus); return; }   // DEV388
    if (i == S_AR_RESETW || i == S_BK_RESET) { void holster_menu_discman_reset(); holster_menu_discman_reset(); }   // DEV436: the Discman back on the belt too
    if (i >= S_AR_STATUS && i <= S_AR_RESETW) { armory_action(i - S_AR_STATUS); panel_set_title(g_arStatus); return; }   // DEV344
    if (i >= S_RD_STATUS && i <= S_RD_RESET) {   // DEV310: values work at once; only SAVE CONFIGURATION writes them (mpvr_ragnarock_dancer.txt)
        if (i == S_RD_PLACE) ragna_dancer_action(0); else if (i == S_RD_SAVE) ragna_dancer_action(1); else if (i == S_RD_RESET) ragna_dancer_action(2); else if (i == S_RD_STATUS) ragna_dancer_action(3);
        else if (i == S_RD_DANCER || i == S_RD_MUSIC || i == S_RD_ANIM || i == S_RD_CLIP) ragna_dancer_action(4);
        if (i == S_RD_PLACE || i == S_RD_SAVE || i == S_RD_RESET || i == S_RD_STATUS) panel_set_title(g_rdStatus);
        return;
    }
    if (i == S_ED_SAVE) { gun_editor_save(); panel_set_title("LEVEL SAVED"); return; }
    if (i == S_ED_UNDO) { gun_editor_undo(); panel_set_title("LAST PROP REMOVED"); return; }
    if (i >= S_AM_RAD0 && i <= S_AM_RAD_LAST) { gun_ammo_save(); return; }   // DEV254
    if (i == S_AM_ON) return;
    if (i == S_BK_PLACE || (i >= S_BK_NUM0 && i <= S_BK_NUM_LAST)) return;   // DEV266
    if (i == S_BK_SAVE) { books_action(0); panel_set_title("BOOK POSITIONS SAVED"); return; }
    if (i == S_BK_UNDO) { books_action(1); panel_set_title("BOOK UNDO"); return; }
    if (i == S_BK_RESET) { books_action(2); panel_set_title("BOOKS RESET (SAVE TO KEEP)"); return; }
    if (i == S_EN_BOOK) { gun_enc_action(6); panel_set_title(g_enBook > 0.5f ? "BOOK PLACE SET" : "BOOK PLACE: AUTO"); return; }   // DEV766
    if (i == S_EN_SEL) gun_enc_action(7);
    if (i == S_EN_ZONE) { gun_enc_action(0); panel_set_title("ZONE SET HERE"); return; }
    if (i == S_EN_TEST) { gun_enc_action(1); panel_set_title("TEST STARTED"); return; }
    if (i == S_EN_STOP) { gun_enc_action(2); panel_set_title("TEST STOPPED"); return; }
    if (i == S_EN_CLEAR) { gun_enc_action(3); panel_set_title("TAGS CLEARED"); return; }
    if (i == S_EN_DEL) { gun_enc_action(4); panel_set_title("ENCOUNTER DELETED"); return; }
    if (i == S_EN_SAVE) { gun_enc_action(5); panel_set_title("ENCOUNTERS SAVED"); return; }
    if (i >= S_EN_ON && i <= S_EN_FREEZE) return;
    if (i >= S_ED_ON && i <= S_ED_SNAP) return;
    if (i == S_SF_MM) { gun_surface_apply(); return; }
    if (i == S_SF_SAVE) { gun_surface_save(); panel_set_title("SURFACE SAVED"); return; }
    if (i == S_SF_UNDO) { gun_surface_undo(); panel_set_title("SURFACE UNDO"); return; }
    if (i == S_SF_RESET) { gun_surface_reset(); panel_set_title("SURFACE RESET"); return; }
    if (i == S_SF_DBG) return;
    if (i == S_IH_EDIT) return;   // DEV325
    if (i >= S_PH_CAL0 && i <= S_PH_CAL_LAST) gun_item_cal_save();   // DEV325: the file keeps the painkiller offset too
    if (i == S_MOD_REALISTIC) {   // MPVR_REALISTIC_ALL_0910: every realistic toggle follows (EYES STOP AT WALLS stays as it is)
        for (float* v : {&g_modThrow, &g_modHandPickup, &g_modCrouch, &g_modGroundGun, &g_modThrowWorld, &g_modFreeHolster, &g_modPutDown, &g_modManualReload}) *v = g_modRealistic; g_modAutoAmmo = g_modRealistic > 0.5f ? 0.f : 1.f;   /* MPVR_REALISM_BOARD_DEV1555 */
        holster_cfg_visibility();   // DEV279
        panel_set_title(g_modRealistic > 0.5f ? "REALISTIC MOD ON" : "REALISTIC MOD OFF"); return;
    }
    if (i == S_GAMELANG) { panel_set_title("JAZYK HRY - RESTARTUJ HRU"); return; }
    if (i == S_SUBLANG) { subtitles_apply_language(); return; }   // MPVR_LOC_DEV31: at once
    if (i == S_MENUSTYLE) { if (!g_classic936) panel_set_title("HLAVNI MENU: RESTARTUJ HRU"); return; }   // MPVR_CINEMENU_DEV31: applied at the next start
    if (i == S_CUTSCENE) { panel_set_title("REZIM CUTSCEN ZMENEN (R3 V CUTSCENE)"); return; }   // MPVR_CUTSCENE_MODE_DEV31   // MPVR_SPANISH_DEV31: read once at start
    if (i == S_MUSIC_TRACK) { music_select((int)(g_musicTrack + 0.5f)); return; }   // MPVR_MUSIC_DEV19
    if (i == S_MUSIC_ON) { music_on_settings(); return; }
    if (i == S_MUSIC_VOL) return;
    if (i == S_DEV_START) { mission_dev::request_start(); return; }
    if (i == S_DEV_CANCEL) { mission_dev::cancel(); return; }
    if (i == S_DEV_RETURN) { mission_dev::request_menu(); return; }
    if (i == S_DEV_WARNING || i == S_DEV_MAP) return;
    if (i == S_HS_RESETPOS) holster_reset_positions();
    if (i >= S_HS_SLOT0 && i <= S_HS_SLOT_LAST) holster_classic_pick1361(i - S_HS_SLOT0); else if (i == S_RESET) holster_classic_pick1361(-2);   /* MPVR_CLASSIC_HOLSTER_1361 */
    if ((i >= S_HS_SLOT0 && i <= S_HS_SLOT_LAST) || i == S_HS_RESETPOS || i == S_RESET) holster_lists(false);
    if (i >= S_TEST_ALL && i <= S_TEST_MOLOTOV) {
        vr_weapon_test::request(i - S_TEST_ALL);
        panel_set_title("ZBRAN VYBRANA - VRAT SE DO HRY");
        return;
    }
    if (i == S_RESET) { music_on_settings(); music_select((int)(g_musicTrack + 0.5f)); }   // MPVR_MUSIC_DEV19
    if (i == S_RESET || i == S_VIEW) g_recenterReq = true;
    apply_settings();
}

// In play, bring up the game's own pause menu so the world is not running while the panel is open.
static void settings_on_open() {
    shot_calibration_action(0); armory_am_rest(0);
    g_clRow0Index = S_CL_ROW0;   // DEV348
    menu_extensions::refresh();
    music_menu_sync();   // MPVR_MUSIC_DEV19: new songs copied in meanwhile
    ragna_dancer_action(3);   // DEV310: the dancer page status (files, club)
    ce_list_rows();   // DEV322: the ENEMY LIST of the level
    g_panelItems[S_CL_PAL].nnames = g_cePalN;   // DEV333
    g_panelItems[S_RD_BEARD].nnames = g_rdBeardN > 1 ? g_rdBeardN : 12; g_panelItems[S_RD_MOUST].nnames = g_rdMoustN > 1 ? g_rdMoustN : 12;   // DEV320: the model's parts once read
    subtitles_refresh_languages(); g_panelItems[S_SUBLANG].names = g_subLanguageNames;   // MPVR_LOC_DEV31: packs added meanwhile
    game_language_names(); g_panelItems[S_GAMELANG].names = kGameLangNames;
    hd_title();
    holster_lists(false);   // the inventory may have changed since the panel was last open
    holster_classic_pick1361(-1);   /* MPVR_CLASSIC_HOLSTER_1361 */
    holster_cfg_visibility();   // DEV279
    // MPVR_PANEL_IN_PLACE_0910: the VR options open where Max is (no Start press: the game's pause menu would take the player to the menu house);
    // the panel owns the controllers meanwhile, the game is not paused
}

// DEV192: visibility only; never change the saved values when unlocking DEV.
void settings_dev_rows(bool visible){
    const int selected=panel_selected_item();
    g_panelItems[S_REAL_MENU].page=visible?P_MODS:-1;
    for(int i=S_MOD_THROW;i<=S_MOD_EYEWALL;i++)g_panelItems[i].page=visible?P_REAL:-1;
    g_panelItems[S_MOD_WALLPUSH].page=-1; g_panelItems[S_MOD_EYEWALL].page=-1; g_modWallPush=1.f; g_modEyeWall=1.f;   /* MPVR_REALISM_BOARD_DEV1555: hands and eyes always stop at walls */
    g_panelItems[S_REAL_BACK].page=visible?P_REAL:-1;
    g_panelItems[S_ED_ENTRY].page=visible?P_MODS:-1;   // DEV235
#ifdef MPVR_DEV_PACKAGE
    g_panelItems[S_EN_ENTRY].page=P_MAIN;g_panelItems[S_EN_ENTRY].leading=true;   // DEV308: the first row of the VR menu (DEV package)
    g_panelItems[S_CE_ENTRY].page=P_MAIN;g_panelItems[S_CE_ENTRY].leading=true;   // DEV321: the second row of the VR menu
    g_panelItems[S_AR_ENTRY].page=P_MAIN;g_panelItems[S_AR_ENTRY].leading=true;   // DEV344: the third row
    g_panelItems[S_WC_ENTRY].page=P_MAIN;g_panelItems[S_WC_ENTRY].leading=true;   // DEV388
    g_panelItems[S_RD_ENTRY].page=P_MAIN;g_panelItems[S_RD_ENTRY].leading=true;   // DEV310
    g_panelItems[S_MPE_ENTRY].page=P_MAIN;g_panelItems[S_MPE_ENTRY].leading=true;   // DEV1042
#else
    g_panelItems[S_CE_ENTRY].page=-1;   // DEV321: DEV package only (the added enemies themselves load everywhere)
    g_panelItems[S_AR_ENTRY].page=-1;   // DEV344
    g_panelItems[S_WC_ENTRY].page=-1;   // DEV388
    g_panelItems[S_RD_ENTRY].page=-1;   // DEV310: DEV package only
    g_panelItems[S_MPE_ENTRY].page=-1;   // DEV1042: DEV package only
    g_panelItems[S_EN_ENTRY].page=visible?P_MODS:-1;   // DEV251
#endif
    g_panelItems[S_AM_ENTRY].page=visible?P_MODS:-1;   // DEV254
    g_panelItems[S_BK_ENTRY].page=visible?P_MODS:-1;   // DEV266
    if(!visible&&((selected>=S_MOD_THROW&&selected<=S_MOD_EYEWALL)||selected==S_REAL_BACK))panel_show_page(P_MODS);
    { void menu_tree_dev_call(); menu_tree_dev_call(); }
}

static constexpr int P_DEV = 60, P_ITEMS = 61, P_I_MOL = 62, P_I_GR = 63, P_I_PK = 64, P_I_LT = 65, P_I_DM = 66, P_B_ARMS = 67, P_B_FING = 68, P_B_COAT = 69, P_G_PERF = 70, P_G_VIEW = 71, P_G_MENU = 72, P_G_FX = 73, P_C_WM = 74, P_C_BTN = 75, P_M_SND = 76;   // DEV673
static void menu_tree_dev();
void menu_tree_dev_call();
static void menu_main1503(); static void menu_tree_dev0(); static void menu_tree_dev() { menu_tree_dev0(); menu_main1503(); }   /* MPVR_MENU_SLIM_DEV1503 */
static void menu_tree_dev0() {   // DEV673: the developer's entries in their own folder, it shows when it has any
    bool any = false; for (int i = 0; i < S_COUNT; i++) { PanelItem& it = g_panelItems[i]; if (i == S_N_DEV || i == S_NB_DEV) continue; if (it.kind == PANEL_SUBMENU && it.page == P_MAIN && it.target != P_CALIB && it.target != P_GRAPHIC && it.target != P_CONTROLS && it.target != P_MODS && it.target != P_LANGUAGE && it.target != P_WCAL) it.page = P_DEV; if (it.kind == PANEL_SUBMENU && it.page == P_MODS && (it.target == P_EDITOR || it.target == P_ENC || it.target == P_AMMO || it.target == P_BOOKS)) it.page = P_DEV; if (it.page == P_DEV) any = true;
        if (it.kind == PANEL_SUBMENU && it.page >= 0 && it.page != P_DEV && it.target == P_MAIN && it.page != P_MAIN && it.page != P_CALIB && it.page != P_GRAPHIC && it.page != P_CONTROLS && it.page != P_MODS && it.label && strncmp(it.label, "BACK", 4) == 0) { const int pg = it.page; it.target = pg == P_COMFORT || pg == P_WRIST || pg == P_HOLSTERS ? P_CONTROLS : pg == P_WCAL || pg == P_SHOT || pg == P_ENEMYW || pg == P_HOLSTER_CAL ? P_CALIB : pg == P_LANGUAGE ? P_MAIN : P_DEV; } }
    for (int i = 0; i < S_COUNT; i++) if (g_panelItems[i].kind == PANEL_SUBMENU && g_panelItems[i].page == P_SOUNDS && g_panelItems[i].target == P_MODS) g_panelItems[i].target = P_M_SND;
    g_panelItems[S_WC_ENTRY].page = -1; g_panelItems[S_N_DEV].page = any ? P_MAIN : -1; g_panelItems[S_HS_CALBACK].target = P_CALIB; for (int i = 0; i < S_COUNT; i++) if (g_panelItems[i].page == P_HOLSTERS && g_panelItems[i].target == P_HOLSTER_CAL) g_panelItems[i].page = -1;
}
void menu_tree_dev_call() { menu_tree_dev(); }
bool game_finished1000() { char q[700]; snprintf(q, sizeof q, "%s/mpvr_game_finished.txt", g_root); if (FILE* f = fopen(q, "r")) { fclose(f); return true; } return false; }
static void menu_empty1345() { for (int i = S_C44_ARMS; i <= S_C44_ABACK; i++) if (!g_panelItems[i].label) { g_panelItems[i].label = ""; g_panelItems[i].page = -1; g_panelItems[i].kind = PANEL_ACTION; } }   /* MPVR_MENU_ROWS_1345 */
static void menu_release1000() {   /* MPVR_REL_MENU_1000 */
#ifdef MPVR_RELEASE
    const int hide[] = {S_CE_ENTRY, S_AR_ENTRY, S_WC_ENTRY, S_RD_ENTRY, S_MPE_ENTRY, S_IT_ENTRY, S_EW_ENTRY, S_ED_ENTRY, S_AM_ENTRY, S_BK_ENTRY, S_REAL_MENU}; for (int i : hide) g_panelItems[i].page = -1;
    const bool fin = game_finished1000(); g_panelItems[S_EN_ENTRY].page = fin ? P_MAIN : -1; g_panelItems[S_EN_ENTRY].leading = true; g_panelItems[S_EN_ENTRY].label = "ENCOUNTERS: RECORD YOUR OWN";
    g_panelItems[S_EN_PROF1000].page = fin ? P_ENC : -1; if (!fin) g_encProf1000 = 0.f;
    int nm = 0; for (int i = 0; i < S_COUNT; i++) if (g_panelItems[i].page == P_MAIN) nm++;
    LOG("MPVR_REL_MENU_1000: release VR menu: %d rows, game finished: %s, encounters %s", nm, fin ? "yes" : "no", fin ? "unlocked" : "locked (after the game)");
    for (int i = 0; i < S_COUNT; i++) if (g_panelItems[i].page == P_MAIN) LOG("MPVR_REL_MENU_1000: row %s", g_panelItems[i].label ? g_panelItems[i].label : "?");
#else
    g_panelItems[S_EN_PROF1000].page = -1;   /* DEV: the developer edits mpvr_encounters.txt as before */
#endif
}
static void menu_main1503() {   /* MPVR_MENU_SLIM_DEV1503: the VR menu: the enemy and encounter editors first, the settings on the board in the house */
    g_panelItems[S_RAGDOLL1599].page = !g_classic936 && strstr(g_root, ".dev/") ? P_MAIN : -1; g_panelItems[S_RG_ENTRY].page = g_panelItems[S_RAGDOLL1599].page; g_panelItems[S_GORE1183].page = g_panelItems[S_RAGDOLL1599].page; g_panelItems[S_MELEE1202].page = g_panelItems[S_RAGDOLL1599].page; g_panelItems[S_RG_BACK].target = P_MAIN;   /* MPVR_RAGDOLL_DEV1599: never in the release app */
    const int hide[] = {S_CAT_GRAPHIC, S_CAL_ENTRY, S_CAT_MODS, S_CAT_CONTROLS, S_CAT_LANGUAGE, S_N_DEV}; for (int i : hide) g_panelItems[i].page = -1;
    g_panelItems[S_CE_ENTRY].page = P_MAIN; g_panelItems[S_CE_ENTRY].leading = true; g_panelItems[S_CE_ENTRY].label = "ENEMIES: ADD / EDIT (CHARACTER EDITOR)";
    g_panelItems[S_EN_ENTRY].page = P_MAIN; g_panelItems[S_EN_ENTRY].leading = true; g_panelItems[S_EN_ENTRY].label = "ENCOUNTERS: RECORDING";
    int nb = 0; for (int i = 0; i < S_COUNT; i++) { PanelItem& it = g_panelItems[i]; if (it.kind == PANEL_SUBMENU && (it.page == P_ENC || it.page == P_CHARLIST) && it.target == P_DEV && it.label && !strncmp(it.label, "BACK", 4)) { it.target = P_MAIN; nb++; } }
    g_panelItems[S_RH_ENTRY].page = P_MAIN; g_panelItems[S_RH_BACK].target = P_MAIN;   /* MPVR_RIGHT_HAND_DEV1590 */ g_panelItems[S_GMUZ_ENTRY].page = P_MAIN; g_panelItems[S_GMUZ_BACK].target = P_MAIN;   /* MPVR_GAME_MUZ_DEV1545 */
    if (!g_classic936 && strstr(g_root, ".dev/")) {   /* MPVR_DEV_MODE_DEV1596: all of it in the DEV MODE folder; never in the release app */
        g_panelItems[S_N_DEV].page = P_MAIN; g_panelItems[S_N_DEV].leading = true; g_panelItems[S_N_DEV].label = "DEV MODE"; for (int i : {(int)S_CAL_ENTRY, (int)S_CAT_GRAPHIC, (int)S_CAT_MODS, (int)S_CAT_CONTROLS, (int)S_CAT_LANGUAGE}) g_panelItems[i].page = P_DEV;
        int nd = 0; for (int i = 0; i < S_COUNT; i++) { PanelItem& it = g_panelItems[i]; if (it.kind == PANEL_SUBMENU && it.target == P_MAIN && (it.page == P_CALIB || it.page == P_GRAPHIC || it.page == P_MODS || it.page == P_CONTROLS || it.page == P_LANGUAGE)) it.target = P_DEV; if (it.page == P_DEV) nd++; }
        static bool ld; if (!ld) { ld = true; char b[900]; int o = snprintf(b, sizeof b, "MPVR_DEV_MODE_DEV1596: DEV MODE: %d rows:", nd); for (int i = 0; i < S_COUNT; i++) if (g_panelItems[i].page == P_DEV && g_panelItems[i].label && o < 820) o += snprintf(b + o, sizeof b - o, " [%.24s]", g_panelItems[i].label); LOG("%s", b); } }
    int nm = 0; for (int i = 0; i < S_COUNT; i++) if (g_panelItems[i].page == P_MAIN) nm++;
    menu_release1000();
    static bool lg; if (!lg) { lg = true; LOG("MPVR_MENU_SLIM_DEV1503: VR menu: %d rows; GRAPHICS / CALIBRATION / MODS / CONTROLS / LANGUAGE / DEV TOOLS hidden, ENEMIES + ENCOUNTERS first (%d BACK rows to the VR menu)", nm, nb); } }
static void menu_tree() {
    g_panelItems[S_PERF_MODE].page = P_G_PERF;
    g_panelItems[S_HOUSE_FIXED].page = P_G_MENU;
    g_panelItems[S_DM_DISP].page = P_G_FX;
    g_panelItems[S_MENU_SLOW].page = P_G_MENU;
    g_panelItems[S_FLAME_VOL].page = P_G_FX;
    g_panelItems[S_FLAME_HEAT].page = P_G_FX;
    g_panelItems[S_HEAT_W].page = P_G_FX;
    g_panelItems[S_HEAT_H].page = P_G_FX;
    g_panelItems[S_HEAT_X].page = P_G_FX;
    g_panelItems[S_HEAT_Y].page = P_G_FX;
    g_panelItems[S_HEAT_Z].page = P_G_FX;
    g_panelItems[S_MOLV1_LOAD].page = P_G_FX;
    g_panelItems[S_MOLV1_SAVE].page = P_G_FX;
    g_panelItems[S_RAG_MOTION].page = P_G_FX;
    g_panelItems[S_FOVEATION].page = P_G_PERF;
    g_panelItems[S_CHAPTERS_OPEN].page = P_G_MENU; g_panelItems[S_SECRET_OPEN].page = -1; for (int i = S_ROSCOE_ON; i <= S_ROSCOE_MIR; i++) g_panelItems[i].page = -1;   /* MPVR_NO_ROSCOE_DEV1505 */ { static bool l; if (!l) { l = true; LOG("MPVR_NO_ROSCOE_DEV1505: no secret map in this app"); } }
    g_panelItems[S_TWO_RAD].page = P_C_WM;
    g_panelItems[S_GR_SIZE].page = P_I_GR;
    g_panelItems[S_GR_TX].page = P_I_GR;
    g_panelItems[S_GR_TY].page = P_I_GR;
    g_panelItems[S_GR_TZ].page = P_I_GR;
    g_panelItems[S_PK_SEL].page = P_HOLSTER_CAL;
    g_panelItems[S_BODY_ITEM].page = -1;
    g_panelItems[S_MOLOTOV_LABEL].page = P_I_MOL;
    g_panelItems[S_LT_ADD].page = P_I_LT;
    g_panelItems[S_LT_BELT].page = P_I_LT;
    g_panelItems[S_LT_VFX].page = P_I_LT;
    g_panelItems[S_LT_VFXSIZE].page = P_I_LT;
    g_panelItems[S_MOL_VFX].page = P_I_MOL;
    g_panelItems[S_MOL_SIZE].page = P_I_MOL;
    g_panelItems[S_MOL_BURN].page = P_I_MOL;
    g_panelItems[S_MOL_IGNITE].page = P_I_MOL;
    g_panelItems[S_MOL_FX].page = P_I_MOL;
    g_panelItems[S_MOL_FY].page = P_I_MOL;
    g_panelItems[S_MOL_FZ].page = P_I_MOL;
    g_panelItems[S_MOL_PREVIEW].page = P_I_MOL;
    g_panelItems[S_LT_LIDTIME].page = P_I_LT;
    g_panelItems[S_LT_RESTTIME].page = P_I_LT;
    g_panelItems[S_MOL_SND].page = P_I_MOL;
    g_panelItems[S_MOL_LIT].page = P_I_MOL;
    g_panelItems[S_MOL_HAP].page = P_I_MOL;
    g_panelItems[S_MOL_SHK].page = P_I_MOL;
    g_panelItems[S_MOL_SHT].page = P_I_MOL;
    g_panelItems[S_LT_SND].page = P_I_LT;
    g_panelItems[S_GR_FUSE].page = P_I_GR;
    g_panelItems[S_GR_REACH].page = P_I_GR;
    g_panelItems[S_GR_PULL].page = P_I_GR;
    g_panelItems[S_GR_MOUTH].page = P_I_GR;
    g_panelItems[S_PK_TIME].page = P_I_PK;
    g_panelItems[S_PK_TWIST].page = P_I_PK;
    g_panelItems[S_PK_ANGLE].page = P_I_PK;
    g_panelItems[S_PK_GLASS].page = P_I_PK;
    g_panelItems[S_PK_SPIN].page = P_I_PK;
    g_panelItems[S_PK_REST].page = P_I_PK;
    g_panelItems[S_PK_THUMB].page = P_I_PK;
    g_panelItems[S_DM_SIZE].page = P_I_DM;
    g_panelItems[S_DM_X].page = P_I_DM;
    g_panelItems[S_DM_Y].page = P_I_DM;
    g_panelItems[S_DM_Z].page = P_I_DM;
    g_panelItems[S_DM_TILT].page = P_I_DM;
    g_panelItems[S_DM_TOUCH].page = P_I_DM;
    g_panelItems[S_MOL_SMALL].page = P_I_MOL;
    g_panelItems[S_LT_SMALL].page = P_I_LT;
    g_panelItems[S_MOL_EXT].page = P_I_MOL;
    g_panelItems[S_MOL_BAL].page = P_I_MOL;
    g_panelItems[S_MOL_SWIDTH].page = P_I_MOL;
    g_panelItems[S_PK_BAL].page = P_I_PK;
    g_panelItems[S_PK_WIDTH].page = P_I_PK;
    g_panelItems[S_PK_TOL].page = P_I_PK;
    g_panelItems[S_PK_HAPTIC].page = P_I_PK;
    g_panelItems[S_PK_SETNEAR].page = P_I_PK;
    g_panelItems[S_PK_NEARD].page = P_I_PK;
    g_panelItems[S_PK_SETFAR].page = P_I_PK;
    g_panelItems[S_PK_FARD].page = P_I_PK;
    g_panelItems[S_PK_FARVOL].page = P_I_PK;
    g_panelItems[S_PK_PILLS].page = P_I_PK;
    g_panelItems[S_PK_SND].page = P_I_PK;
    g_panelItems[S_PK_OPENSND].page = P_I_PK;
    g_panelItems[S_PK_CLOSESND].page = P_I_PK;
    g_panelItems[S_LT_WIDTH].page = P_I_LT;
    g_panelItems[S_MOL_WIDTH].page = P_I_MOL;
    g_panelItems[S_FL_FPS].page = P_G_FX;
    g_panelItems[S_FL_BEND].page = P_G_FX;
    g_panelItems[S_LT_FLICK].page = P_I_LT;
    g_panelItems[S_LT_FLICKDIR].page = P_I_LT;
    g_panelItems[S_LT_LID].page = P_I_LT;
    g_panelItems[S_LT_PART].page = P_I_LT;
    g_panelItems[S_LT_FX].page = P_I_LT;
    g_panelItems[S_LT_FY].page = P_I_LT;
    g_panelItems[S_LT_FZ].page = P_I_LT;
    g_panelItems[S_RESOLUTION].page = 9999; g_panelItems[S_RENDER_SCALE1479].page = 9999;   /* MPVR_GAME_RES_SLIDER_DEV1484: the slider is the resolution */ g_panelItems[S_RENDER_PCT1481].page = P_G_PERF; g_panelItems[S_MSAA1483].page = P_G_PERF; g_panelItems[S_HOUSE_PCT1485].page = P_G_PERF; g_panelItems[S_REFRESH1483].page = P_G_PERF; g_panelItems[S_SHARPEN1483].page = P_G_PERF; g_panelItems[S_PERFHUD1483].page = P_G_PERF; g_panelItems[S_DYNRES1189].page = P_G_PERF;   /* MPVR_RENDER_SCALE_DEV1479 */
    g_panelItems[S_VIEW].page = P_G_VIEW;
    g_panelItems[S_BODY].page = P_G_VIEW;
    g_panelItems[S_HUDDIST].page = P_G_VIEW;
    g_panelItems[S_HUDSIZE].page = P_G_VIEW;
    g_panelItems[S_HUDFOLLOW].page = P_G_VIEW;
    g_panelItems[S_CUTSCENE].page = P_G_VIEW;
    g_panelItems[S_MENUSTYLE].page = P_G_MENU;
    g_panelItems[S_MENUENV].page = P_G_MENU;
    g_panelItems[S_BODY_HANDS].page = P_B_ARMS;
    g_panelItems[S_TWO_RAD].page = P_B_ARMS;   /* DEV981 */
    g_panelItems[S_BODY_SHOW].page = P_B_ARMS;
    g_panelItems[S_BODY_X].page = P_B_ARMS;
    g_panelItems[S_BODY_Y].page = P_B_ARMS;
    g_panelItems[S_BODY_Z].page = P_B_ARMS;
    g_panelItems[S_BODY_P].page = P_B_ARMS;
    g_panelItems[S_BODY_W].page = P_B_ARMS;
    g_panelItems[S_BODY_R].page = P_B_ARMS;
    g_panelItems[S_BODY_SW].page = P_B_ARMS;
    g_panelItems[S_BODY_SH].page = P_B_ARMS;
    g_panelItems[S_BODY_SB].page = P_B_ARMS;
    g_panelItems[S_BODY_CURL].page = P_B_FING;
    g_panelItems[S_FED_AUTO].page = P_B_FING;
    g_panelItems[S_FED_ON].page = P_B_FING;
    g_panelItems[S_FED_HAND].page = P_B_FING;
    g_panelItems[S_FED_GRIP].page = P_B_FING;
    g_panelItems[S_MAG_CAP].page = P_B_FING;   /* MPVR_MAGCAP_DEV1084 */
    g_panelItems[S_ICO_CAL].page = P_B_FING;   /* DEV1136 */
    g_panelItems[S_THUMB_NB].page = P_B_FING;
    g_panelItems[S_FED_UNDO].page = P_B_FING;
    g_panelItems[S_FED_RF].page = P_B_FING;
    g_panelItems[S_FED_RW].page = P_B_FING;
    g_panelItems[S_FED_COPY].page = P_B_FING;
    g_panelItems[S_FED_WRAP].page = P_B_FING;
    g_panelItems[S_FED_WRAPALL].page = P_B_FING;
    g_panelItems[S_FED_RTH].page = P_B_FING;
    g_panelItems[S_FED_RALL].page = P_B_FING;
    g_panelItems[S_BODY_COAT].page = P_B_COAT;
    g_panelItems[S_BODY_CBT].page = P_B_COAT;
    g_panelItems[S_BODY_CBK].page = P_B_COAT;
    g_panelItems[S_BODY_CUP].page = P_B_COAT;
    g_panelItems[S_BODY_CSW].page = P_B_COAT;
    g_panelItems[S_BODY_CTH].page = P_B_COAT;
    g_panelItems[S_BODY_CTT].page = P_B_COAT;
    g_panelItems[S_BODY_SLX].page = P_B_COAT;
    g_panelItems[S_BODY_SLY].page = P_B_COAT;
    g_panelItems[S_BODY_SWX].page = P_B_COAT;
    g_panelItems[S_BODY_SWY].page = P_B_COAT;
    g_panelItems[S_BODY_WFP].page = P_B_ARMS;
    g_panelItems[S_BODY_WX].page = P_B_ARMS;
    g_panelItems[S_BODY_WY].page = P_B_ARMS;
    g_panelItems[S_BODY_WZ].page = P_B_ARMS;
    g_panelItems[S_BODY_RTH].page = P_B_ARMS;
    g_panelItems[S_BODY_RLN].page = P_B_ARMS;
    g_panelItems[S_BODY_FTH].page = P_B_FING;
    g_panelItems[S_BODY_FLN].page = P_B_FING;
    g_panelItems[S_BODY_ANG].page = P_B_FING;
    g_panelItems[S_BODY_ANF].page = P_B_FING;
    g_panelItems[S_BODY_FCW].page = P_B_FING;
    g_panelItems[S_BODY_F0].page = P_B_FING;
    g_panelItems[S_BODY_F1].page = P_B_FING;
    g_panelItems[S_BODY_F2].page = P_B_FING;
    g_panelItems[S_BODY_F3].page = P_B_FING;
    g_panelItems[S_BODY_F4].page = P_B_FING;
    g_panelItems[S_BODY_F5].page = P_B_FING;
    g_panelItems[S_BODY_F6].page = P_B_FING;
    g_panelItems[S_BODY_F7].page = P_B_FING;
    g_panelItems[S_BODY_F8].page = P_B_FING;
    g_panelItems[S_BODY_F9].page = P_B_FING;
    g_panelItems[S_BODY_BACK].page = -1;
    g_panelItems[S_HOUSE_TEX].page = P_G_MENU;
    g_panelItems[S_CAM_ENTRY].page = -1;
    g_panelItems[S_REM_SEL].page = P_C_WM;
    g_panelItems[S_REM_X].page = P_C_WM;
    g_panelItems[S_REM_Y].page = P_C_WM;
    g_panelItems[S_REM_Z].page = P_C_WM;
    g_panelItems[S_REM_P].page = P_C_WM;
    g_panelItems[S_REM_W].page = P_C_WM;
    g_panelItems[S_REM_R].page = P_C_WM;
    g_panelItems[S_REM_RESET].page = P_C_WM;
    g_panelItems[S_BACK_GRAPHIC].page = -1;
    g_panelItems[S_ALLSOUNDS].page = P_M_SND;
    g_panelItems[S_SV_ENTRY].page = P_M_SND;
    g_panelItems[S_WSOUNDS].page = P_M_SND;
    g_panelItems[S_HSND_HOLSTER].page = P_M_SND;
    g_panelItems[S_HSND_DRY].page = P_M_SND;
    g_panelItems[S_HSND_UZI].page = P_M_SND;
    g_panelItems[S_MUSIC_ON].page = P_M_SND; g_panelItems[S_DMBODY1192].page = P_M_SND;
    g_panelItems[S_MUSIC_VOL].page = P_M_SND;
    g_panelItems[S_MUSIC_TRACK].page = P_M_SND;
    g_panelItems[S_BACK_MODS].page = -1;
    g_panelItems[S_AIM].page = P_C_BTN;
    g_panelItems[S_HAND].page = P_C_BTN;
    g_panelItems[S_INF_BT].page = P_C_BTN;
    g_panelItems[S_CROUCH_SPD].page = P_C_BTN;
    g_panelItems[S_LASER].page = P_C_BTN;
    g_panelItems[S_GUN].page = P_C_BTN;
    g_panelItems[S_BULLETBTN].page = P_C_BTN;
    g_panelItems[S_PAINKILLER].page = P_C_BTN;
    g_panelItems[S_JUMPDODGE].page = P_C_BTN; g_panelItems[S_SWAP1249].page = P_C_BTN;   /* MPVR_SWAP_L3R3_1249 */
    g_panelItems[S_BACK_CONTROLS].page = -1;
    { PanelItem it = {"MOLOTOV", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMS, P_I_MOL}; g_panelItems[S_N_ITEM_MOL] = it; kSettingKeys[S_N_ITEM_MOL] = nullptr; }
    { PanelItem it = {"GRENADE", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMS, P_I_GR}; g_panelItems[S_N_ITEM_GR] = it; kSettingKeys[S_N_ITEM_GR] = nullptr; }
    { PanelItem it = {"PAINKILLERS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMS, P_I_PK}; g_panelItems[S_N_ITEM_PK] = it; kSettingKeys[S_N_ITEM_PK] = nullptr; }
    { PanelItem it = {"LIGHTER", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMS, P_I_LT}; g_panelItems[S_N_ITEM_LT] = it; kSettingKeys[S_N_ITEM_LT] = nullptr; }
    { PanelItem it = {"DISCMAN", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMS, P_I_DM}; g_panelItems[S_N_ITEM_DM] = it; kSettingKeys[S_N_ITEM_DM] = nullptr; }
    { PanelItem it = {"AMMO BOXES: POSITION, GRAB RADIUS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMS, P_CAMMO}; g_panelItems[S_N_ITEM_AM] = it; kSettingKeys[S_N_ITEM_AM] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMS, P_CALIB}; g_panelItems[S_NB_ITEMS] = it; kSettingKeys[S_NB_ITEMS] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_I_MOL, P_ITEMS}; g_panelItems[S_NB_MOL] = it; kSettingKeys[S_NB_MOL] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_I_GR, P_ITEMS}; g_panelItems[S_NB_GR] = it; kSettingKeys[S_NB_GR] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_I_PK, P_ITEMS}; g_panelItems[S_NB_PK] = it; kSettingKeys[S_NB_PK] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_I_LT, P_ITEMS}; g_panelItems[S_NB_LT] = it; kSettingKeys[S_NB_LT] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_I_DM, P_ITEMS}; g_panelItems[S_NB_DM] = it; kSettingKeys[S_NB_DM] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO, P_ITEMS}; g_panelItems[S_NB_CAMMO] = it; kSettingKeys[S_NB_CAMMO] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_C_WM, P_CALIB}; g_panelItems[S_NB_CWM] = it; kSettingKeys[S_NB_CWM] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_MAIN}; g_panelItems[S_NB_CAL] = it; kSettingKeys[S_NB_CAL] = nullptr; }
    { PanelItem it = {"HANDS & ARMS: POSITION, SIZE, WATCH", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY, P_B_ARMS}; g_panelItems[S_N_B_ARMS] = it; kSettingKeys[S_N_B_ARMS] = nullptr; }
    { PanelItem it = {"FINGERS: EDITOR, GRIP, ANIMATION", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY, P_B_FING}; g_panelItems[S_N_B_FING] = it; kSettingKeys[S_N_B_FING] = nullptr; }
    { PanelItem it = {"COAT & SLEEVES", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY, P_B_COAT}; g_panelItems[S_N_B_COAT] = it; kSettingKeys[S_N_B_COAT] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY, P_CALIB}; g_panelItems[S_NB_BODY] = it; kSettingKeys[S_NB_BODY] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_B_ARMS, P_BODY}; g_panelItems[S_NB_ARMS] = it; kSettingKeys[S_NB_ARMS] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_B_FING, P_BODY}; g_panelItems[S_NB_FING] = it; kSettingKeys[S_NB_FING] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_B_COAT, P_BODY}; g_panelItems[S_NB_COAT] = it; kSettingKeys[S_NB_COAT] = nullptr; }
    { PanelItem it = {"HEADSET & RESOLUTION", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC, P_G_PERF}; g_panelItems[S_N_G_PERF] = it; kSettingKeys[S_N_G_PERF] = nullptr; }
    { PanelItem it = {"VIEW, BODY & HUD", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC, P_G_VIEW}; g_panelItems[S_N_G_VIEW] = it; kSettingKeys[S_N_G_VIEW] = nullptr; }
    { PanelItem it = {"MAIN MENU & HOUSE", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC, P_G_MENU}; g_panelItems[S_N_G_MENU] = it; kSettingKeys[S_N_G_MENU] = nullptr; }
    { PanelItem it = {"FIRE & EFFECTS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC, P_G_FX}; g_panelItems[S_N_G_FX] = it; kSettingKeys[S_N_G_FX] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC, P_MAIN}; g_panelItems[S_NB_GRAPHIC] = it; kSettingKeys[S_NB_GRAPHIC] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_G_PERF, P_GRAPHIC}; g_panelItems[S_NB_PERF] = it; kSettingKeys[S_NB_PERF] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_G_VIEW, P_GRAPHIC}; g_panelItems[S_NB_VIEW] = it; kSettingKeys[S_NB_VIEW] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_G_MENU, P_GRAPHIC}; g_panelItems[S_NB_MENU] = it; kSettingKeys[S_NB_MENU] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_G_FX, P_GRAPHIC}; g_panelItems[S_NB_FX] = it; kSettingKeys[S_NB_FX] = nullptr; }
    { PanelItem it = {"BUTTONS & AIMING", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CONTROLS, P_C_BTN}; g_panelItems[S_N_C_BTN] = it; kSettingKeys[S_N_C_BTN] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CONTROLS, P_MAIN}; g_panelItems[S_NB_CONTROLS] = it; kSettingKeys[S_NB_CONTROLS] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_C_BTN, P_CONTROLS}; g_panelItems[S_NB_BTN] = it; kSettingKeys[S_NB_BTN] = nullptr; }
    { PanelItem it = {"SOUND & MUSIC", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MODS, P_M_SND}; g_panelItems[S_N_M_SND] = it; kSettingKeys[S_N_M_SND] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MODS, P_MAIN}; g_panelItems[S_NB_MODS] = it; kSettingKeys[S_NB_MODS] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_M_SND, P_MODS}; g_panelItems[S_NB_SND] = it; kSettingKeys[S_NB_SND] = nullptr; }
    { PanelItem it = {"DEV TOOLS: EDITORS, TESTS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_DEV}; g_panelItems[S_N_DEV] = it; kSettingKeys[S_N_DEV] = nullptr; }
    { PanelItem it = {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_DEV, P_MAIN}; g_panelItems[S_NB_DEV] = it; kSettingKeys[S_NB_DEV] = nullptr; }
    g_panelItems[S_CAL_AMMO].label = "ITEMS: MOLOTOV, GRENADE, PAINKILLERS, LIGHTER, DISCMAN, AMMO"; g_panelItems[S_CAL_AMMO].target = P_ITEMS;
    g_panelItems[S_CAL_REM].label = "WEAPON MODELS: POSITION IN THE HAND"; g_panelItems[S_CAL_REM].target = P_C_WM;
    g_panelItems[S_CAL_BODY].label = "HANDS, ARMS & FINGERS"; g_panelItems[S_CAL_BODY].target = P_BODY;
    g_panelItems[S_CAL_HOLS].label = "HOLSTERS & SURFACES"; g_panelItems[S_CAL_HOLS].target = P_HOLSTER_CAL;
    g_panelItems[S_CAT_GRAPHIC].label = "GRAPHICS";
    g_panelItems[S_EW_ENTRY].page = P_CALIB; g_panelItems[S_EW_ENTRY].label = "ENEMY WEAPONS: POSITION";
    for (int i : {(int)S_BODY_ENTRY, (int)S_CAL_ARMORY, (int)S_CAL_BACK}) g_panelItems[i].page = -1;
    for (int i : {(int)S_CAT_COMFORT, (int)S_CAT_HOLSTERS, (int)S_CAT_WRIST}) g_panelItems[i].page = P_CONTROLS;
    for (int i = 0; i < S_COUNT; i++) { if (g_panelItems[i].page == P_I_LT) g_panelItems[i].page = P_I_PK; else if (g_panelItems[i].page == P_I_MOL) g_panelItems[i].page = P_I_GR; }   // DEV674: one folder each
    for (int i : {(int)S_N_ITEM_LT, (int)S_N_ITEM_MOL}) g_panelItems[i].page = -1; g_panelItems[S_N_ITEM_GR].label = "GRENADE & MOLOTOV"; g_panelItems[S_N_ITEM_PK].label = "PAINKILLERS & LIGHTER"; g_panelItems[S_CAL_AMMO].label = "ITEMS: GRENADE & MOLOTOV, PAINKILLERS & LIGHTER, DISCMAN, AMMO";
    menu_tree_dev();
}
static void mirova_weapon_import() {   /* MPVR_MIROVA_IMPORT_DEV1088: once: the Mirova calibration of the Beretta 92X, its magazine and the manual pump into the files the game reads */
    char p[640], d[640]; snprintf(p, sizeof p, "%s/mpvr_mirova_import.txt", g_root); snprintf(d, sizeof d, "%s/mpvr_mirova_import.done", g_root);
    if (FILE* t = fopen(d, "r")) { fclose(t); return; } FILE* in = fopen(p, "r"); if (!in) return;
    std::vector<std::string> sec; std::string file; int ntok = 1; char sep = ' '; char line[4096]; int nUp = 0;
    auto strip = [](std::string s) { while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); return s; };
    auto key = [&](const std::string& s) { if (sep == '=') return s.substr(0, s.find('=')); std::string k; int n = 0; size_t i = 0; while (i < s.size() && n < ntok) { while (i < s.size() && s[i] == ' ') i++; size_t j = i; while (j < s.size() && s[j] != ' ') j++; k += s.substr(i, j - i) + " "; i = j; n++; } return k; };
    auto flush = [&]() {
        if (file.empty() || sec.empty()) { sec.clear(); return; } char fp[700]; snprintf(fp, sizeof fp, "%s/%s", g_root, file.c_str()); std::vector<std::string> L;
        if (FILE* f = fopen(fp, "r")) { char b[8192]; while (fgets(b, sizeof b, f)) L.push_back(strip(b)); fclose(f); }
        for (const std::string& s : sec) { const std::string k = key(s); bool done = false; for (std::string& o : L) if (key(o) == k) { o = s; done = true; break; } if (!done) L.push_back(s); nUp++; }
        if (FILE* f = fopen(fp, "w")) { for (const std::string& s : L) fprintf(f, "%s\n", s.c_str()); fclose(f); } sec.clear(); };
    while (fgets(line, sizeof line, in)) { const std::string s = strip(line); if (s.empty()) continue;
        if (s[0] == '@') { flush(); char fn[256] = ""; char sp[8] = " "; ntok = 1; sscanf(s.c_str() + 1, "%255s %d %7s", fn, &ntok, sp); file = fn; sep = sp[0] == '=' ? '=' : ' '; }
        else sec.push_back(s); }
    flush(); fclose(in); if (FILE* t = fopen(d, "w")) { fputs("1\n", t); fclose(t); } LOG("MPVR_MIROVA_IMPORT_DEV1088: %d lines of the Mirova weapon calibration imported", nUp); }
static void mirova_weapon_fix1090() {   /* MPVR_MIROVA_FIX_DEV1090: once: the magazine (type 20) has no ITEM GRIP in Mirova (10.80 left a 240 degree turn here: the hand was twisted); old 10.82 grasp lines out */
    char d[640]; snprintf(d, sizeof d, "%s/mpvr_mirova_fix1090.done", g_root); if (FILE* t = fopen(d, "r")) { fclose(t); return; } int n = 0;
    auto filt = [&](const char* name, bool (*drop)(const char*)) { char fp[640]; snprintf(fp, sizeof fp, "%s/%s", g_root, name); std::vector<std::string> L; FILE* f = fopen(fp, "r"); if (!f) return; char b[4096]; while (fgets(b, sizeof b, f)) { if (drop(b)) { n++; continue; } L.push_back(b); } fclose(f);
        if (FILE* o = fopen(fp, "w")) { for (const std::string& s : L) fputs(s.c_str(), o); fclose(o); } };
    filt("mpvr_itemgrip.txt", [](const char* l) { int t; return sscanf(l, "%d", &t) == 1 && t == 20; });
    filt("mpvr_magpalm.txt", [](const char* l) { int nt = 0; bool in = false; for (const char* c = l; *c; c++) { const bool sp = *c == ' ' || *c == '\t' || *c == '\r' || *c == '\n'; if (!sp && !in) nt++; in = !sp; } return nt != 17; });
    if (FILE* t = fopen(d, "w")) { fputs("1\n", t); fclose(t); } LOG("MPVR_MIROVA_FIX_DEV1090: %d old lines removed (item grip 20, old grasp)", n); }
void settings_init() {
    mod_bundle::extract(g_root); { static bool l; if (!l) { l = true; LOG("MPVR_AUDIT_DEV1504: no Mirova calibration import in this app"); } } if (false) { mirova_weapon_import(); mirova_weapon_fix1090(); }   /* DEV1088 */   // MPVR_MOD_BUNDLE_DEV386: the mod's files from the APK into the game folder (before anything reads them, mpvr_settings.txt too)
    auto row = [](int i, const PanelItem& item, const char* key) { g_panelItems[i] = item; kSettingKeys[i] = key; };
    // page 0: categories
    row(S_CAL_ENTRY, {"CALIBRATION", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_CALIB}, nullptr);   // DEV545
    row(S_SHOT_ENTRY, {"SHOT & MUZZLE: BULLETS AND FLASH TOGETHER", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_SHOT}, nullptr);
    row(S_SHOT_WEAPON, {"WEAPON", PANEL_CHOICE, &g_shotWeapon, 0, 0, 0, kShotWeaponNames, shot_cal::count, nullptr, P_SHOT}, nullptr);
    row(S_SHOT_HAND, {"HAND", PANEL_CHOICE, &g_shotHand, 0, 0, 0, kShotHandNames, 2, nullptr, -1}, nullptr);
    row(S_SHOT_PITCH, {"SHOT PITCH (DEG, + UP)", PANEL_NUMBER, &g_shotPitch, -45.f, 45.f, .25f, nullptr, 0, nullptr, P_SHOT}, nullptr);
    row(S_SHOT_YAW, {"SHOT YAW (DEG, + RIGHT)", PANEL_NUMBER, &g_shotYaw, -45.f, 45.f, .25f, nullptr, 0, nullptr, P_SHOT}, nullptr);
    row(S_SHOT_SAVE, {"SAVE SHOT CALIBRATION", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_SHOT}, nullptr);
    row(S_SHOT_RESET, {"RESET SELECTED WEAPON", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_SHOT}, nullptr);
    row(S_SHOT_LINE, {"BULLET TRAIL STARTS AHEAD OF THE GUN (CM)", PANEL_NUMBER, &g_shotLineStart, 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_SHOT}, "shotlinestart");
    row(S_SHOT_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_SHOT, P_CALIB}, nullptr);
    g_panelItems[S_SHOT_ENTRY].leading=true;
    row(S_CAL_WCAL, {"WEAPONS IN THE HAND", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_WCAL}, nullptr);
    row(S_CAL_REM, {"WEAPON MODELS & MUZZLE FLASH", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_REM}, nullptr);
    row(S_CAL_BODY, {"HANDS & FINGERS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_BODY}, nullptr);
    row(S_CAL_AMMO, {"AMMO MODELS & GRAB RADIUS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_CAMMO}, nullptr);
    row(S_CAL_HOLS, {"HOLSTERS, SURFACES & HAND GAPS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_HOLSTER_CAL}, nullptr);
    row(S_CAL_HEIGHT, {"HEIGHT OFFSET (M, + UP)", PANEL_NUMBER, &g_eyeTweak, -0.3f, 0.3f, 0.01f, nullptr, 0, nullptr, P_CALIB}, nullptr);   // DEV547   // DEV546: as COMFORT > HEIGHT CALIBRATION
    row(S_CAL_ARMORY, {"ARMORY & SAFEHOUSE", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_ARMORY}, nullptr);
    row(S_CAL_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_MAIN}, nullptr);
    row(S_CAT_GRAPHIC, {"GRAPHIC", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_GRAPHIC}, nullptr);
    row(S_CAT_MODS, {"MODS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_MODS}, nullptr);
    row(S_CAT_COMFORT, {"COMFORT", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_COMFORT}, nullptr);
    row(S_CAT_CONTROLS, {"CONTROLS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_CONTROLS}, nullptr);
    row(S_CAT_LANGUAGE, {"LANGUAGE", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_LANGUAGE}, nullptr);
    row(S_CAT_HOLSTERS, {"HOLSTERS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_HOLSTERS}, nullptr);
    row(S_CAT_WRIST, {"WRIST HUD", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_WRIST}, nullptr);   // MPVR_WRIST_HUD_DEV23
    row(S_WH_MODE, {"HUD MODE", PANEL_CHOICE, &g_wristHudMode, 0, 0, 0, kWristModeNames, 3, nullptr, P_WRIST}, "wristhudmode");
    row(S_WH_HAND, {"HUD HAND", PANEL_CHOICE, &g_wristHudHand, 0, 0, 0, kWristHandNames, 2, nullptr, P_WRIST}, "wristhudhand");
    row(S_WH_VIS, {"HUD VISIBILITY", PANEL_CHOICE, &g_wristHudVis, 0, 0, 0, kWristVisNames, 2, nullptr, P_WRIST}, "wristhudvisibility");
    { extern float g_whLift1138[2], g_whAlong1138[2]; static const char* const kCm1138[17] = {"0 CM", "0.5 CM", "1 CM", "1.5 CM", "2 CM", "2.5 CM", "3 CM", "3.5 CM", "4 CM", "4.5 CM", "5 CM", "5.5 CM", "6 CM", "6.5 CM", "7 CM", "7.5 CM", "8 CM"};   /* MPVR_WRIST_SLEEVE_1138 */
      row(S_WH_SL0L1138, {"SLEEVE: SUIT - HEIGHT", PANEL_CHOICE, &g_whLift1138[0], 0, 0, 0, kCm1138, 17, nullptr, P_WRIST}, "whlift0_1139");
      row(S_WH_SL0A1138, {"SLEEVE: SUIT - ALONG THE ARM", PANEL_CHOICE, &g_whAlong1138[0], 0, 0, 0, kCm1138, 17, nullptr, P_WRIST}, "whalong0_1139");
      row(S_WH_SL1L1138, {"SLEEVE: LEATHER JACKET - HEIGHT", PANEL_CHOICE, &g_whLift1138[1], 0, 0, 0, kCm1138, 17, nullptr, P_WRIST}, "whlift1_1139");
      row(S_WH_SL1A1138, {"SLEEVE: LEATHER JACKET - ALONG THE ARM", PANEL_CHOICE, &g_whAlong1138[1], 0, 0, 0, kCm1138, 17, nullptr, P_WRIST}, "whalong1_1139"); }
    { extern float g_whPlace1140; static const char* const kOnOff1140[2] = {"OFF", "ON"}; row(S_WH_PLACE1140, {"PLACE THE HUD WITH THE OTHER HAND (GRIP)", PANEL_CHOICE, &g_whPlace1140, 0, 0, 0, kOnOff1140, 2, nullptr, P_WRIST}, nullptr); }   /* MPVR_WRIST_ANCHOR_1140: not saved: off after a restart */
    row(S_WH_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_WRIST, P_MAIN}, nullptr);
    row(S_RESET, {"RESET TO DEFAULTS", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);   // DEV415: hidden (it wiped every setting)
    row(S_CLOSE, {"CLOSE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, nullptr);
    // GRAPHIC
    row(S_PERF_MODE, {"HEADSET PRESET", PANEL_CHOICE, &g_perfMode, 0, 0, 0, kPerfNames, 2, nullptr, P_GRAPHIC}, "perfmode"); g_panelItems[S_PERF_MODE].leading = true;
    row(S_HOUSE_FIXED, {"HOUSE ITEMS FIXED (RESET / RESTART RETURN THEM)", PANEL_TOGGLE, &g_arFixed, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "housefixed"); g_panelItems[S_HOUSE_FIXED].leading = true;
    row(S_DM_DISP, {"DISCMAN DISPLAY (THUMBREST SHOWS IT)", PANEL_TOGGLE, &g_dmDispOn, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "dmdisp"); g_panelItems[S_DM_DISP].leading = true;
    row(S_MENU_SLOW, {"MENU SLOW MOTION SPEED (%, 100 OFF)", PANEL_NUMBER, &g_menuSlow, 5.f, 100.f, 5.f, nullptr, 0, nullptr, P_GRAPHIC}, "menuslow"); g_panelItems[S_MENU_SLOW].leading = true;
    row(S_FLAME_VOL, {"FLAME VOLUME (OFF: CROSSED SHEETS)", PANEL_TOGGLE, &g_flameVolume, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "flamevolume"); g_panelItems[S_FLAME_VOL].leading = true;
    row(S_FLAME_HEAT, {"FLAME HEAT HAZE (%, 0 OFF)", PANEL_NUMBER, &g_flameHeat, 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_GRAPHIC}, "flameheat"); g_panelItems[S_FLAME_HEAT].leading = true;
    row(S_HEAT_W, {"HEAT HAZE WIDTH (%)", PANEL_NUMBER, &g_heatW, 10.f, 300.f, 10.f, nullptr, 0, nullptr, P_GRAPHIC}, "heatw"); g_panelItems[S_HEAT_W].leading = true;
    row(S_HEAT_H, {"HEAT HAZE HEIGHT (%)", PANEL_NUMBER, &g_heatH, 10.f, 300.f, 10.f, nullptr, 0, nullptr, P_GRAPHIC}, "heath"); g_panelItems[S_HEAT_H].leading = true;
    row(S_HEAT_X, {"HEAT HAZE MOVE X (CM)", PANEL_NUMBER, &g_heatOff[0], -50.f, 50.f, 1.f, nullptr, 0, nullptr, P_GRAPHIC}, "heatx"); g_panelItems[S_HEAT_X].leading = true;
    row(S_HEAT_Y, {"HEAT HAZE MOVE UP (CM)", PANEL_NUMBER, &g_heatOff[1], -50.f, 50.f, 1.f, nullptr, 0, nullptr, P_GRAPHIC}, "heaty"); g_panelItems[S_HEAT_Y].leading = true;
    row(S_HEAT_Z, {"HEAT HAZE MOVE Z (CM)", PANEL_NUMBER, &g_heatOff[2], -50.f, 50.f, 1.f, nullptr, 0, nullptr, P_GRAPHIC}, "heatz"); g_panelItems[S_HEAT_Z].leading = true;
    row(S_MOLV1_LOAD, {"MOLOTOV V1: LOAD", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, nullptr); g_panelItems[S_MOLV1_LOAD].leading = true;
    row(S_MOLV1_SAVE, {"MOLOTOV V1: SAVE CURRENT (PRESS TWICE)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, nullptr); g_panelItems[S_MOLV1_SAVE].leading = true;
    row(S_RAG_MOTION, {"MOLOTOV RAG MOTION", PANEL_TOGGLE, &g_molRagOn, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "molragmotion"); g_panelItems[S_RAG_MOTION].leading = true;
    row(S_FOVEATION, {"FOVEATION (EDGES OF THE VIEW)", PANEL_CHOICE, &g_foveation, 0, 0, 0, kFovNames, 4, nullptr, P_GRAPHIC}, "foveation"); g_panelItems[S_FOVEATION].leading = true;
    row(S_Q2L_LYING, {"LIGHT WEAPONS NOT IN HAND", PANEL_CHOICE, &g_q2lLying1403, 0, 0, 0, kOffOn1403, 2, nullptr, P_G_PERF}, "q2litelying"); g_panelItems[S_Q2L_LYING].leading = true;   /* MPVR_Q2_LITE_SET_DEV1403 */
    { static const char* const nm[6] = {"LIGHT IN HAND: WILDEY", "LIGHT IN HAND: FLINTLOCK", "LIGHT IN HAND: DOUBLE BARREL", "LIGHT IN HAND: DRUM SHOTGUN", "LIGHT IN HAND: PUMP", "LIGHT IN HAND: ANTON"};
      static const char* const ky[6] = {"q2lhwildey", "q2lhflint", "q2lhdbl", "q2lhdrum", "q2lhpump", "q2lhanton"};
      for (int k = 0; k < 6; k++) row(S_Q2L_H0 + k, {nm[k], PANEL_CHOICE, &g_q2lHeld1403[k], 0, 0, 0, kOffOn1403, 2, nullptr, P_G_PERF}, ky[k]); }
    row(S_CHAPTERS_OPEN, {"ALL CHAPTERS OPEN", PANEL_TOGGLE, &g_chaptersOpen, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "chaptersopen");
    row(S_ROSCOE_ON, {"ROSCOE IN THE GAME (CHAPTER 2)", PANEL_TOGGLE, &g_roscoeOn, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "roscoeon");
    row(S_ROSCOE_X, {"ROSCOE X (M)", PANEL_NUMBER, &g_roscoeP[0], -150.f, 150.f, 0.25f, nullptr, 0, nullptr, P_GRAPHIC}, "roscoex2");
    row(S_ROSCOE_Y, {"ROSCOE HEIGHT (M)", PANEL_NUMBER, &g_roscoeP[1], -30.f, 30.f, 0.05f, nullptr, 0, nullptr, P_GRAPHIC}, "roscoey2");
    row(S_ROSCOE_Z, {"ROSCOE Z (M)", PANEL_NUMBER, &g_roscoeP[2], -150.f, 150.f, 0.25f, nullptr, 0, nullptr, P_GRAPHIC}, "roscoez2");
    row(S_ROSCOE_YAW, {"ROSCOE TURN (DEG)", PANEL_NUMBER, &g_roscoeP[3], -180.f, 180.f, 1.f, nullptr, 0, nullptr, P_GRAPHIC}, "roscoeyaw2");
    row(S_ROSCOE_MIR, {"ROSCOE MIRROR", PANEL_TOGGLE, &g_roscoeMir, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "roscoemir2");
    row(S_SECRET_OPEN, {"SECRET MAPS OPEN (WITHOUT FINISHING THE GAME)", PANEL_TOGGLE, &g_secretOpen, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "secretopen");   /* DEV1008 */
    row(S_EW_ENTRY, {"ENEMY WEAPON CALIBRATION", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_ENEMYW}, nullptr); g_panelItems[S_EW_ENTRY].leading = true;
    row(S_EW_WEAPON, {"WEAPON", PANEL_CHOICE, &g_ewSel, 0, 0, 0, kEwNames, 10, nullptr, P_ENEMYW}, nullptr);
    row(S_EW_X, {"X (CM)", PANEL_NUMBER, &g_ewV[0], -40.f, 40.f, 0.25f, nullptr, 0, nullptr, P_ENEMYW}, nullptr);
    row(S_EW_Y, {"Y (CM)", PANEL_NUMBER, &g_ewV[1], -40.f, 40.f, 0.25f, nullptr, 0, nullptr, P_ENEMYW}, nullptr);
    row(S_EW_Z, {"Z (CM)", PANEL_NUMBER, &g_ewV[2], -40.f, 40.f, 0.25f, nullptr, 0, nullptr, P_ENEMYW}, nullptr);
    row(S_EW_PITCH, {"PITCH (DEG)", PANEL_NUMBER, &g_ewV[3], -180.f, 180.f, 1.f, nullptr, 0, nullptr, P_ENEMYW}, nullptr);
    row(S_EW_YAW, {"YAW (DEG)", PANEL_NUMBER, &g_ewV[4], -180.f, 180.f, 1.f, nullptr, 0, nullptr, P_ENEMYW}, nullptr);
    row(S_EW_ROLL, {"ROLL (DEG)", PANEL_NUMBER, &g_ewV[5], -180.f, 180.f, 1.f, nullptr, 0, nullptr, P_ENEMYW}, nullptr);
    row(S_EW_RESET, {"RESET THIS WEAPON", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ENEMYW}, nullptr);
    row(S_EW_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ENEMYW, P_MAIN}, nullptr);
    ew_load(); memcpy(g_ewV, g_enemyCal[0], sizeof g_ewV);
    row(S_TWO_RAD, {"FRONT GRIP RADIUS (CM ROUND THE SET GRIP)", PANEL_NUMBER, &g_twoGrabR, 2.f, 80.f, 1.f, nullptr, 0, nullptr, P_REM}, "twograbr"); g_panelItems[S_TWO_RAD].leading = true;
    row(S_GREN_HD, {"GRENADE MODEL", PANEL_CHOICE, &g_grenHd, 0, 0, 0, kGrenNames, 2, nullptr, P_REM}, "grenadehd"); g_panelItems[S_GREN_HD].leading = true;   // DEV660
    row(S_GR_SIZE, {"GRENADE SIZE (%)", PANEL_NUMBER, armory_gren_cal(0), 10.f, 1000.f, 5.f, nullptr, 0, nullptr, P_REM}, nullptr); g_panelItems[S_GR_SIZE].leading = true;   // DEV661
    row(S_GR_TX, {"GRENADE TILT FORWARD (DEG)", PANEL_NUMBER, armory_gren_cal(4), -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_REM}, nullptr); g_panelItems[S_GR_TX].leading = true;
    row(S_GR_TY, {"GRENADE TURN (DEG)", PANEL_NUMBER, armory_gren_cal(5), -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_REM}, nullptr); g_panelItems[S_GR_TY].leading = true;
    row(S_GR_TZ, {"GRENADE TILT SIDEWAYS (DEG)", PANEL_NUMBER, armory_gren_cal(6), -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_REM}, nullptr); g_panelItems[S_GR_TZ].leading = true;
    row(S_NB_SEL, {"GRENADE HOLSTER HOLDS", PANEL_CHOICE, &g_nbSel, 0, 0, 0, kNbNames, 2, nullptr, P_REM}, "nbsel"); g_panelItems[S_NB_SEL].leading = true;   // DEV665
    row(S_PK_SEL, {"PAINKILLER HOLSTER HOLDS", PANEL_CHOICE, &g_pkSel, 0, 0, 0, kPkSelNames, 2, nullptr, P_REM}, "pksel"); g_panelItems[S_PK_SEL].leading = true;
    row(S_NB_X, {"GRENADE HOLSTER X (CM, + RIGHT)", PANEL_NUMBER, &g_nbOff[0], -40.f, 40.f, 1.f, nullptr, 0, nullptr, P_REM}, "nbx"); g_panelItems[S_NB_X].leading = true;
    row(S_NB_Y, {"GRENADE HOLSTER Y (CM, + UP)", PANEL_NUMBER, &g_nbOff[1], -40.f, 40.f, 1.f, nullptr, 0, nullptr, P_REM}, "nby"); g_panelItems[S_NB_Y].leading = true;
    row(S_NB_Z, {"GRENADE HOLSTER Z (CM, + FORWARD)", PANEL_NUMBER, &g_nbOff[2], -40.f, 40.f, 1.f, nullptr, 0, nullptr, P_REM}, "nbz"); g_panelItems[S_NB_Z].leading = true;
    row(S_PAIN_HD, {"PAINKILLERS MODEL", PANEL_CHOICE, &g_painHd, 0, 0, 0, kPainNames, 2, nullptr, P_REM}, "painhd"); g_panelItems[S_PAIN_HD].leading = true;
    row(S_MOLOTOV_HD, {"MOLOTOV MODEL", PANEL_CHOICE, &g_molotovHd, 0, 0, 0, kMolotovNames, 2, nullptr, P_REM}, "molotovhd"); g_panelItems[S_MOLOTOV_HD].leading = true;
    row(S_GND_X, {"ON THE GROUND: POSITION X (CM)", PANEL_NUMBER, &g_amRestEdit[0], -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_GND_Y, {"ON THE GROUND: POSITION Y (CM)", PANEL_NUMBER, &g_amRestEdit[1], -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_GND_Z, {"ON THE GROUND: POSITION Z (CM)", PANEL_NUMBER, &g_amRestEdit[2], -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_GND_RX, {"ON THE GROUND: ROTATION X (DEG)", PANEL_NUMBER, &g_amRestEdit[3], -180.f, 180.f, 5.0f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_GND_RY, {"ON THE GROUND: ROTATION Y (DEG)", PANEL_NUMBER, &g_amRestEdit[4], -180.f, 180.f, 5.0f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_GND_RZ, {"ON THE GROUND: ROTATION Z (DEG)", PANEL_NUMBER, &g_amRestEdit[5], -180.f, 180.f, 5.0f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_BODY_ITEM, {"ITEM IN THE HAND: POSITION & TILT", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY, P_CAMMO}, nullptr); g_panelItems[S_BODY_ITEM].leading = true;
    row(S_MOLOTOV_LABEL, {"MOLOTOV LABEL TURN (DEG)", PANEL_NUMBER, &g_molotovLabel, -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "molotovlabel"); g_panelItems[S_MOLOTOV_LABEL].leading = true;
    row(S_LT_ADD, {"ADD THE LIGHTER (TO THE RIGHT HAND)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_REM}, nullptr); g_panelItems[S_LT_ADD].leading = true;
    row(S_LT_BELT, {"LIGHTER ON THE BELT IN PLAY", PANEL_TOGGLE, &g_lighterBelt, 0, 0, 0, nullptr, 0, nullptr, P_REM}, "lighterbelt"); g_panelItems[S_LT_BELT].leading = true;
    row(S_LT_VFX, {"LIGHTER FLAME EFFECT", PANEL_CHOICE, &g_lighterVfx, 0, 0, 0, kVfxNames, kVfxCount, nullptr, P_CAMMO}, "lightervfx"); g_panelItems[S_LT_VFX].leading = true;
    row(S_LT_VFXSIZE, {"LIGHTER FLAME SIZE (%)", PANEL_NUMBER, &g_lighterFlameSize, 10.f, 500.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "lighterflamesize"); g_panelItems[S_LT_VFXSIZE].leading = true;
    row(S_MOL_VFX, {"MOLOTOV FLAME EFFECT", PANEL_CHOICE, &g_molVfx, 0, 0, 0, kVfxNames, kVfxCount, nullptr, P_CAMMO}, "molvfx"); g_panelItems[S_MOL_VFX].leading = true;
    row(S_MOL_SIZE, {"MOLOTOV FLAME SIZE (%)", PANEL_NUMBER, &g_molFlameSize, 10.f, 2000.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "molflamesize"); g_panelItems[S_MOL_SIZE].leading = true;
    row(S_MOL_BURN, {"MOLOTOV BURN TIME (S, 0 ENDLESS)", PANEL_NUMBER, &g_molBurn, 0.f, 600.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "molburn"); g_panelItems[S_MOL_BURN].leading = true;
    row(S_MOL_IGNITE, {"MOLOTOV IGNITE DISTANCE (CM)", PANEL_NUMBER, &g_molIgnite, 1.f, 30.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "molignite"); g_panelItems[S_MOL_IGNITE].leading = true;
    row(S_MOL_FX, {"MOLOTOV FLAME X (M)", PANEL_NUMBER, &g_molFlame[0], -0.2f, 0.2f, 0.002f, nullptr, 0, nullptr, P_CAMMO}, "molbasex"); g_panelItems[S_MOL_FX].leading = true;
    row(S_MOL_FY, {"MOLOTOV FLAME Y (M)", PANEL_NUMBER, &g_molFlame[1], -0.2f, 0.2f, 0.002f, nullptr, 0, nullptr, P_CAMMO}, "molbasey"); g_panelItems[S_MOL_FY].leading = true;
    row(S_MOL_FZ, {"MOLOTOV FLAME Z (M)", PANEL_NUMBER, &g_molFlame[2], -0.2f, 0.2f, 0.002f, nullptr, 0, nullptr, P_CAMMO}, "molbasez"); g_panelItems[S_MOL_FZ].leading = true;
    row(S_MOL_PREVIEW, {"MOLOTOV FLAME PREVIEW", PANEL_CHOICE, &g_molPreview, 0, 0, 0, kMolPreview, 2, nullptr, P_CAMMO}, "molpreview"); g_panelItems[S_MOL_PREVIEW].leading = true;
    row(S_LT_LIDTIME, {"LIGHTER LID TIME (S)", PANEL_NUMBER, &g_lighterLidTime, 0.02f, 1.f, 0.01f, nullptr, 0, nullptr, P_CAMMO}, "lighterlidtime"); g_panelItems[S_LT_LIDTIME].leading = true;
    row(S_LT_RESTTIME, {"LIGHTER THUMBREST TIME (S, 0 OFF)", PANEL_NUMBER, &g_lighterRestTime, 0.f, 2.f, 0.1f, nullptr, 0, nullptr, P_CAMMO}, "lighterresttime"); g_panelItems[S_LT_RESTTIME].leading = true;
    row(S_MOL_SND, {"MOLOTOV SOUND VOLUME (%)", PANEL_NUMBER, &g_molSndVol, 0.f, 200.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "molsndvol"); g_panelItems[S_MOL_SND].leading = true; row(S_MOL_LIT, {"MOLOTOV BURNS ONLY WHEN LIT", PANEL_TOGGLE, &g_molLitOnly, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, "mollitonly2"); g_panelItems[S_MOL_LIT].leading = true; row(S_MOL_HAP, {"MOLOTOV SHAKE HAPTIC (%)", PANEL_NUMBER, &g_molHaptic, 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "molhaptic"); g_panelItems[S_MOL_HAP].leading = true; row(S_MOL_SHK, {"MOLOTOV SHAKE VOLUME (%)", PANEL_NUMBER, &g_molSloshVol, 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "molshakevol"); g_panelItems[S_MOL_SHK].leading = true; row(S_MOL_SHT, {"MOLOTOV SHAKE TOLERANCE (M/S2)", PANEL_NUMBER, &g_molSloshTol, 0.5f, 30.f, 0.5f, nullptr, 0, nullptr, P_CAMMO}, "molshaketol"); g_panelItems[S_MOL_SHT].leading = true;
    row(S_LT_SND, {"LIGHTER SOUND VOLUME (%)", PANEL_NUMBER, &g_lighterSndVol, 0.f, 200.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "lightersndvol"); g_panelItems[S_LT_SND].leading = true;
    row(S_NEWSND1521, {"WEAPON HANDLING SOUNDS", PANEL_CHOICE, &g_sndNew1521, 0, 0, 0, kOldNew1521, 2, nullptr, P_M_SND}, "sndnew1521");   /* MPVR_NEW_SOUNDS_DEV1521 */
    row(S_GR_FUSE, {"GRENADE FUSE (S)", PANEL_NUMBER, &g_grenFuse, 1.f, 10.f, 0.5f, nullptr, 0, nullptr, P_CAMMO}, "grenfuse"); g_panelItems[S_GR_FUSE].leading = true;   // DEV660
    row(S_GR_REACH, {"GRENADE PIN REACH OF THE FINGER (CM)", PANEL_NUMBER, &g_grenReach, 3.f, 30.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "grenreach"); g_panelItems[S_GR_REACH].leading = true;
    row(S_GR_PULL, {"GRENADE PIN PULL LENGTH (CM)", PANEL_NUMBER, &g_grenPull, 2.f, 25.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "grenpull"); g_panelItems[S_GR_PULL].leading = true;
    row(S_GR_MOUTH, {"GRENADE PIN REACH OF THE MOUTH (CM)", PANEL_NUMBER, &g_grenMouth, 3.f, 40.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "grenmouth"); g_panelItems[S_GR_MOUTH].leading = true;
    row(S_PK_TIME, {"PAINKILLER CAP TIME (S)", PANEL_NUMBER, &g_painCapTime, 0.05f, 3.f, 0.05f, nullptr, 0, nullptr, P_CAMMO}, "paincaptime2"); g_panelItems[S_PK_TIME].leading = true;
    row(S_PK_TWIST, {"PAINKILLER CAP TWIST (DEG)", PANEL_NUMBER, &g_painTwist, 0.f, 720.f, 30.f, nullptr, 0, nullptr, P_CAMMO}, "paintwist2"); g_panelItems[S_PK_TWIST].leading = true;
    row(S_PK_ANGLE, {"PAINKILLER CAP OPEN ANGLE (DEG)", PANEL_NUMBER, &g_painCapAngle, 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "paincapangle"); g_panelItems[S_PK_ANGLE].leading = true;
    row(S_PK_GLASS, {"PAINKILLER GLASS (%, 100 SOLID)", PANEL_NUMBER, &g_painGlass, 5.f, 100.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "painglass"); g_panelItems[S_PK_GLASS].leading = true;
    row(S_PK_SPIN, {"PAINKILLER AXIS TURN (DEG)", PANEL_NUMBER, &g_painSpin, -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "painspin"); g_panelItems[S_PK_SPIN].leading = true;
    row(S_PK_REST, {"PAINKILLER THUMBREST TIME (S, 0 OFF)", PANEL_NUMBER, &g_painRestTime, 0.f, 2.f, 0.1f, nullptr, 0, nullptr, P_CAMMO}, "painresttime"); g_panelItems[S_PK_REST].leading = true;
    row(S_PK_THUMB, {"PAINKILLER THUMB FLICK (%, - REVERSED)", PANEL_NUMBER, &g_painThumbFlick, -300.f, 300.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "painthumb"); g_panelItems[S_PK_THUMB].leading = true;
    row(S_DM_SIZE, {"DISCMAN DISPLAY SIZE (%)", PANEL_NUMBER, &g_dmDispSize, 30.f, 300.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "dmdispsize"); g_panelItems[S_DM_SIZE].leading = true;
    row(S_DM_X, {"DISCMAN DISPLAY MOVE SIDE (CM)", PANEL_NUMBER, &g_dmDispOff[0], -40.f, 40.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "dmdispx"); g_panelItems[S_DM_X].leading = true;
    row(S_DM_Y, {"DISCMAN DISPLAY MOVE UP (CM)", PANEL_NUMBER, &g_dmDispOff[1], -40.f, 40.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "dmdispy2"); g_panelItems[S_DM_Y].leading = true;
    row(S_DM_Z, {"DISCMAN DISPLAY MOVE OUT (CM)", PANEL_NUMBER, &g_dmDispOff[2], -40.f, 40.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "dmdispz"); g_panelItems[S_DM_Z].leading = true;
    row(S_DM_TILT, {"DISCMAN DISPLAY TILT (DEG)", PANEL_NUMBER, &g_dmDispTilt, -90.f, 90.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "dmdisptilt"); g_panelItems[S_DM_TILT].leading = true;
    row(S_DM_TOUCH, {"DISCMAN DISPLAY TOUCH TIME (S)", PANEL_NUMBER, &g_dmDispTouch, 0.1f, 2.f, 0.1f, nullptr, 0, nullptr, P_CAMMO}, "dmdisptouch"); g_panelItems[S_DM_TOUCH].leading = true;
    row(S_MOL_SMALL, {"MOLOTOV USE SMALL FLAME", PANEL_TOGGLE, &g_molSmallFlame, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, "molsmallflame"); g_panelItems[S_MOL_SMALL].leading = true;
    row(S_LT_SMALL, {"LIGHTER USE SMALL FLAME", PANEL_TOGGLE, &g_lighterSmallFlame, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, "lightersmallflame"); g_panelItems[S_LT_SMALL].leading = true;
    row(S_MOL_EXT, {"MOLOTOV EXTINGUISH REACH (CM)", PANEL_NUMBER, &g_molExtReach, 3.f, 60.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "molextreach"); g_panelItems[S_MOL_EXT].leading = true;
    row(S_MOL_BAL, {"MOLOTOV SOUND BALANCE (- LEFT, + RIGHT)", PANEL_NUMBER, &g_molSndBal, -100.f, 100.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "molsndbal"); g_panelItems[S_MOL_BAL].leading = true;
    row(S_MOL_SWIDTH, {"MOLOTOV SOUND WIDTH (%)", PANEL_NUMBER, &g_molSndWidth, 0.f, 200.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "molsndwidth"); g_panelItems[S_MOL_SWIDTH].leading = true;
    row(S_PK_BAL, {"PAINKILLER SOUND BALANCE (- LEFT, + RIGHT)", PANEL_NUMBER, &g_painSndBal, -100.f, 100.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "painsndbal"); g_panelItems[S_PK_BAL].leading = true;
    row(S_PK_WIDTH, {"PAINKILLER SOUND WIDTH (%)", PANEL_NUMBER, &g_painSndWidth, 0.f, 200.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "painsndwidth"); g_panelItems[S_PK_WIDTH].leading = true;
    row(S_PK_TOL, {"PAINKILLER SHAKE TOLERANCE (M/S2)", PANEL_NUMBER, &g_painShakeTol, 0.f, 30.f, 0.5f, nullptr, 0, nullptr, P_CAMMO}, "painshaketol"); g_panelItems[S_PK_TOL].leading = true;
    row(S_PK_HAPTIC, {"PAINKILLER SHAKE HAPTIC (%, 0 OFF)", PANEL_NUMBER, &g_painHaptic, 0.f, 200.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "painhaptic"); g_panelItems[S_PK_HAPTIC].leading = true;
    row(S_PK_SETNEAR, {"1. BOTTLE NEAR THE HEAD: SET THE NEAR POINT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr); g_panelItems[S_PK_SETNEAR].leading = true;
    row(S_PK_NEARD, {"PAINKILLER NEAR DISTANCE (CM)", PANEL_NUMBER, &g_painNearD, 5.f, 150.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "painneard"); g_panelItems[S_PK_NEARD].leading = true;
    row(S_PK_SETFAR, {"2. ARM STRETCHED: SET THE FAR POINT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr); g_panelItems[S_PK_SETFAR].leading = true;
    row(S_PK_FARD, {"PAINKILLER FAR DISTANCE (CM)", PANEL_NUMBER, &g_painFarD, 5.f, 300.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "painfard"); g_panelItems[S_PK_FARD].leading = true;
    row(S_PK_FARVOL, {"PAINKILLER VOLUME FAR (%)", PANEL_NUMBER, &g_painFarVol, 0.f, 200.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "painfarvol"); g_panelItems[S_PK_FARVOL].leading = true;
    row(S_PK_PILLS, {"PAINKILLER VOLUME NEAR (%)", PANEL_NUMBER, &g_painPillsVol, 0.f, 200.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "painpillsvol"); g_panelItems[S_PK_PILLS].leading = true;
    row(S_PK_SND, {"PAINKILLER SOUND VOLUME (%)", PANEL_NUMBER, &g_painSndVol, 0.f, 200.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "painsndvol"); g_panelItems[S_PK_SND].leading = true;
    row(S_PK_OPENSND, {"PAINKILLER CAP OPEN SOUND (1-5)", PANEL_NUMBER, &g_painCapOpenSnd, 1.f, 5.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "paincapopensnd"); g_panelItems[S_PK_OPENSND].leading = true;
    row(S_PK_CLOSESND, {"PAINKILLER CAP CLOSE SOUND (1-5)", PANEL_NUMBER, &g_painCapCloseSnd, 1.f, 5.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "paincapclosesnd"); g_panelItems[S_PK_CLOSESND].leading = true;
    row(S_LT_WIDTH, {"LIGHTER FLAME WIDTH (%)", PANEL_NUMBER, &g_lighterFlameW, 10.f, 500.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "lighterflamew"); g_panelItems[S_LT_WIDTH].leading = true;
    row(S_MOL_WIDTH, {"MOLOTOV FLAME WIDTH (%)", PANEL_NUMBER, &g_molFlameW, 10.f, 500.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "molflamew"); g_panelItems[S_MOL_WIDTH].leading = true;
    row(S_FL_FPS, {"FLAME ANIMATION (FRAMES/S)", PANEL_NUMBER, &g_flameFps, 1.f, 60.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "flamefps"); g_panelItems[S_FL_FPS].leading = true;
    row(S_FL_BEND, {"FLAME BEND (%)", PANEL_NUMBER, &g_flameBend, 10.f, 400.f, 10.f, nullptr, 0, nullptr, P_CAMMO}, "flamebend"); g_panelItems[S_FL_BEND].leading = true;
    row(S_LT_FLICK, {"LIGHTER FLICK SPEED (M/S, 0 OFF)", PANEL_NUMBER, &g_lighterFlick, 0.f, 4.f, 0.1f, nullptr, 0, nullptr, P_CAMMO}, "lighterflick"); g_panelItems[S_LT_FLICK].leading = true;
    row(S_LT_FLICKDIR, {"LIGHTER FLICK DIRECTION", PANEL_CHOICE, &g_lighterFlickDir, 0, 0, 0, kLtDir, 2, nullptr, P_CAMMO}, "lighterflickdir"); g_panelItems[S_LT_FLICKDIR].leading = true;
    row(S_LT_LID, {"LIGHTER LID ANGLE (DEG)", PANEL_NUMBER, &g_lighterLid, -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "lighterlid"); g_panelItems[S_LT_LID].leading = true;
    row(S_LT_PART, {"LIGHTER CAM ANGLE (DEG)", PANEL_NUMBER, &g_lighterPart, -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, "lighterpart"); g_panelItems[S_LT_PART].leading = true;
    row(S_LT_FX, {"LIGHTER FLAME X (M)", PANEL_NUMBER, &g_lighterFlame[0], -0.05f, 0.05f, 0.001f, nullptr, 0, nullptr, P_CAMMO}, "lighterfx"); g_panelItems[S_LT_FX].leading = true;
    row(S_LT_FY, {"LIGHTER FLAME Y (M)", PANEL_NUMBER, &g_lighterFlame[1], -0.05f, 0.08f, 0.001f, nullptr, 0, nullptr, P_CAMMO}, "lighterfy"); g_panelItems[S_LT_FY].leading = true;
    row(S_LT_FZ, {"LIGHTER FLAME Z (M)", PANEL_NUMBER, &g_lighterFlame[2], -0.05f, 0.05f, 0.001f, nullptr, 0, nullptr, P_CAMMO}, "lighterfz"); g_panelItems[S_LT_FZ].leading = true;
    row(S_RESOLUTION, {"RESOLUTION (AT RESTART)", PANEL_CHOICE, &g_resolution, 0, 0, 0, kResolutionNames, 6, nullptr, P_GRAPHIC}, "resolution");
    row(S_RENDER_SCALE1479, {"RENDER SCALE (AT RESTART)", PANEL_CHOICE, &g_renderScale1479, 0, 0, 0, kRenderScaleNames1479, 2, nullptr, P_GRAPHIC}, "renderscale");
    row(S_RENDER_PCT1481, {"GAME RESOLUTION % (AT RESTART, 150+ EXPERIMENTAL)", PANEL_NUMBER, &g_renderPct1481, 80.f, 200.f, 1.f, nullptr, 0, nullptr, P_GRAPHIC}, "renderpct");   /* MPVR_RENDER_SLIDER_DEV1481 */   /* MPVR_RENDER_SCALE_DEV1479 */
    row(S_HOUSE_PCT1485, {"HOUSE RESOLUTION % (AT RESTART)", PANEL_NUMBER, &g_housePct1485, 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_GRAPHIC}, "housepct");   /* MPVR_HOUSE_RES_DEV1485 */
    row(S_MSAA1483, {"ANTIALIASING MSAA (AT RESTART)", PANEL_CHOICE, &g_msaaSet1483, 0, 0, 0, kMsaaNames1483, 3, nullptr, P_GRAPHIC}, "msaa");   /* MPVR_GFX_EXTRA_DEV1483 */
    row(S_REFRESH1483, {"GAME REFRESH RATE (HOUSE 72 HZ)", PANEL_CHOICE, &g_refreshSet1483, 0, 0, 0, kRefreshNames1483, 4, nullptr, P_GRAPHIC}, "refreshrate");
    row(S_SHARPEN1483, {"SHARPENING (HEADSET FILTER)", PANEL_CHOICE, &g_sharpSet1483, 0, 0, 0, kSharpNames1483, 4, nullptr, P_GRAPHIC}, "sharpen");
    row(S_PERFHUD1483, {"PERFORMANCE READOUT (FPS + GPU MS)", PANEL_CHOICE, &g_perfHud1483, 0, 0, 0, kHudNames1483, 2, nullptr, P_GRAPHIC}, "perfhud");
    row(S_DYNRES1189, {"DYNAMIC RESOLUTION (GAME)", PANEL_CHOICE, &g_dynRes1189, 0, 0, 0, kDynNames1189, 4, nullptr, P_GRAPHIC}, "dynres1189");   /* MPVR_DYNRES_1189 */
    row(S_VIEW, {"VIEW", PANEL_CHOICE, &g_firstPerson, 0, 0, 0, kViewNames, 2, nullptr, P_GRAPHIC}, "view");
    row(S_BODY, {"HIDE PLAYER BODY", PANEL_TOGGLE, &g_hideBody, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "hidebody");
    row(S_HUDDIST, {"HUD DISTANCE", PANEL_NUMBER, &g_hudDist, 0.75f, 3.f, 0.25f, nullptr, 0, nullptr, P_GRAPHIC}, "huddist");
    row(S_HUDSIZE, {"HUD SIZE", PANEL_NUMBER, &g_hudWidth, 0.6f, 2.4f, 0.2f, nullptr, 0, nullptr, P_GRAPHIC}, "hudwidth");
    row(S_HUDFOLLOW, {"HUD FOLLOWS HEAD", PANEL_TOGGLE, &g_hudFollow, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "hudfollow");
    row(S_CUTSCENE, {"CUTSCENE MODE", PANEL_CHOICE, &g_cutsceneMode, 0, 0, 0, kCutsceneNames, 3, nullptr, P_GRAPHIC}, "cutscenemode");
    row(S_MENUSTYLE, {"MAIN MENU STYLE", PANEL_CHOICE, &g_mainMenuStyle, 0, 0, 0, kMenuStyleNames, 2, nullptr, P_GRAPHIC}, "mainmenustyle");
    row(S_MENUENV, {"MENU ENVIRONMENT", PANEL_CHOICE, &g_menuEnv, 0, 0, 0, kMenuEnvNames, 2, nullptr, P_GRAPHIC}, "menuenvironment");   // MPVR_CINEMENU_ENV_DEV52: main + pause menu, changes at once
    row(S_BODY_ENTRY, {"VR BODY", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_BODY}, nullptr);   // DEV417: first in the VR menu   // DEV399
    row(S_N_B_MAX, {"MAX BODY: CALIBRATION", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY, P_B_MAX}, nullptr);   /* DEV1034 */
    row(S_MB_SHOW, {"SHOW", PANEL_CHOICE, &g_mbShow, 0, 0, 0, kMbShow, 4, nullptr, P_B_MAX}, "mbshow");   /* DEV1039 */
    row(S_MB_CUBES, {"STEREO TEST CUBES", PANEL_TOGGLE, &g_mbCubes, 0, 0, 0, nullptr, 0, nullptr, P_B_MAX}, nullptr);   /* DEV1041 */
    row(S_MB_Z, {"BODY FORWARD / BACK (CM, - BACK)", PANEL_NUMBER, &g_mbCal[2], -100.f, 100.f, 1.f, nullptr, 0, nullptr, P_B_MAX}, "mbz");
    row(S_MB_X, {"BODY SIDE (CM, + RIGHT)", PANEL_NUMBER, &g_mbCal[0], -60.f, 60.f, 1.f, nullptr, 0, nullptr, P_B_MAX}, "mbx");
    row(S_MB_Y, {"BODY UP / DOWN (CM, + UP)", PANEL_NUMBER, &g_mbCal[1], -60.f, 60.f, 1.f, nullptr, 0, nullptr, P_B_MAX}, "mby");
    row(S_MB_YAW, {"BODY TURN (DEG)", PANEL_NUMBER, &g_mbCal[3], -180.f, 180.f, 1.f, nullptr, 0, nullptr, P_B_MAX}, "mbyaw");
    row(S_MB_SIZE, {"BODY SIZE (%)", PANEL_NUMBER, &g_mbCal[4], 50.f, 150.f, 1.f, nullptr, 0, nullptr, P_B_MAX}, "mbsize");
    row(S_PH1300, {"MY HEIGHT (CM, EYES ABOVE THE FLOOR, CALIBRATED)", PANEL_NUMBER, &g_ph1300, 0.f, 220.f, 1.f, nullptr, 0, nullptr, P_B_MAX}, "playerheight1300");   /* MPVR_HEIGHT_1300 */
    row(S_PHADJ1301, {"PLAYER HEIGHT SHIFT (CM, + = YOU STAND LOWER)", PANEL_NUMBER, &g_phAdj1301, -60.f, 60.f, 1.f, nullptr, 0, nullptr, P_B_MAX}, "playerheightadj1301");   /* MPVR_HEIGHT_1301 */
    row(S_STAT1313, {"PLAYER HEIGHT IN THE GAME (CM, 165-200, 0 = MAX'S OWN)", PANEL_NUMBER, &g_stat1313, 0.f, 200.f, 1.f, nullptr, 0, nullptr, P_B_MAX}, "playerstature1313");   /* MPVR_STATURE_1313 */
    row(S_FEET1327, {"MAX FEET IN THE GAME (CM, + = HIGHER)", PANEL_NUMBER, &g_feetUp1327, -20.f, 40.f, 1.f, nullptr, 0, nullptr, P_B_MAX}, "maxfeet1327");   /* MPVR_FEET_SET_1327 */
    row(S_NB_MAX, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_B_MAX, P_BODY}, nullptr);
    row(S_BODY_HANDS, {"HANDS MODEL", PANEL_CHOICE, &g_handsModel, 0, 0, 0, kHandsModelNames, 3, nullptr, P_BODY}, "bodyhands");
    row(S_BODY_SHOW, {"ARMS SHOWN", PANEL_CHOICE, &g_armShow, 0, 0, 0, kArmShowNames, 3, nullptr, P_BODY}, "armshow");   // DEV401
    row(S_BODY_X, {"WRIST X (CM, + OUT)", PANEL_NUMBER, &g_armCal[0], -15.f, 15.f, 0.1f, nullptr, 0, nullptr, P_BODY}, "armx");
    row(S_BODY_Y, {"WRIST Y (CM, + UP)", PANEL_NUMBER, &g_armCal[1], -15.f, 15.f, 0.1f, nullptr, 0, nullptr, P_BODY}, "army");
    row(S_BODY_Z, {"WRIST Z (CM, + FORWARD)", PANEL_NUMBER, &g_armCal[2], -15.f, 15.f, 0.1f, nullptr, 0, nullptr, P_BODY}, "armz");
    row(S_BODY_P, {"HAND PITCH (DEG)", PANEL_NUMBER, &g_armCal[3], -90.f, 90.f, 0.5f, nullptr, 0, nullptr, P_BODY}, "armpitch");
    row(S_BODY_W, {"HAND YAW (DEG)", PANEL_NUMBER, &g_armCal[4], -90.f, 90.f, 0.5f, nullptr, 0, nullptr, P_BODY}, "armyaw");
    row(S_BODY_R, {"HAND ROLL (DEG)", PANEL_NUMBER, &g_armCal[5], -90.f, 90.f, 0.5f, nullptr, 0, nullptr, P_BODY}, "armroll");
    row(S_BODY_SW, {"SHOULDER WIDTH (CM)", PANEL_NUMBER, &g_armShoulder[0], 20.f, 60.f, 1.f, nullptr, 0, nullptr, P_BODY}, "armshw");
    row(S_BODY_SH, {"SHOULDERS BELOW THE EYES (CM)", PANEL_NUMBER, &g_armShoulder[1], 5.f, 40.f, 1.f, nullptr, 0, nullptr, P_BODY}, "armshh");
    row(S_BODY_SB, {"SHOULDERS BEHIND THE EYES (CM)", PANEL_NUMBER, &g_armShoulder[2], -15.f, 25.f, 1.f, nullptr, 0, nullptr, P_BODY}, "armshb");
    row(S_BODY_CURL, {"FINGER CURL (%)", PANEL_NUMBER, &g_armCurl, 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, "armcurl");
    row(S_FED_AUTO, {"AUTOMATIC FINGER GRIP (HD WEAPONS)", PANEL_CHOICE, &g_fedAuto, 0, 0, 0, kBodyOnOff, 2, nullptr, P_BODY}, "fedauto");   // DEV423
    row(S_FED_ON, {"FINGER EDITOR (IN THE WORLD)", PANEL_CHOICE, &g_fedOn, 0, 0, 0, kBodyOnOff, 2, nullptr, P_BODY}, nullptr);   // DEV411
    row(S_FED_HAND, {"FINGER EDITOR HAND", PANEL_CHOICE, &g_fedHand, 0, 0, 0, kFedHandNames, 3, nullptr, P_BODY}, nullptr);
    row(S_FED_GRIP, {"FINGER EDITOR GRIP", PANEL_CHOICE, &g_fedGrip, 0, 0, 0, kFedGripNames, 4, nullptr, P_BODY}, nullptr);
    row(S_MAG_CAP, {"MAGAZINE GRIP SET: TRIGGER + GRIP + A (X) AT A LYING MAGAZINE", PANEL_CHOICE, &g_magCapF, 0, 0, 0, kBodyOnOff, 2, nullptr, P_BODY}, nullptr);   /* MPVR_MAGCAP_DEV1083 */
    row(S_ICO_CAL, {"AMMO ICONS: PLACE THEM (GRIP DRAGS, LET GO SAVES)", PANEL_CHOICE, &g_icoCal, 0, 0, 0, kBodyOnOff, 2, nullptr, P_BODY}, nullptr);   /* DEV1136 */
    row(S_THUMB_NB, {"THUMB TURNS WITHOUT ITS BASE", PANEL_CHOICE, &fpsarms::g_thumbNoBase, 0, 0, 0, kBodyOnOff, 2, nullptr, P_BODY}, "thumbnobase");   // DEV526
    row(S_FED_UNDO, {"FINGERS: UNDO LAST CHANGE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_FED_RF, {"FINGERS: RESET CURRENT FINGER", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_FED_RW, {"FINGERS: RESET CURRENT WEAPON", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_FED_COPY, {"FINGERS: COPY TO THE OTHER HAND", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_FED_RTH, {"FINGERS: RESET THUMB (ALL JOINTS)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY}, nullptr);   /* DEV1195 */
    row(S_FED_RALL, {"FINGERS: RESET ALL FINGERS (ALL JOINTS)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY}, nullptr);   /* DEV1195 */
    row(S_FED_WRAPALL, {"FINGERS: WRAP ON THE WEAPON (ALL FINGERS)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY}, nullptr);   /* DEV1193 */
    row(S_FED_WRAP, {"THUMB AUTO WRAP (EXPERIMENTAL)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY}, nullptr);   // DEV532
    row(S_BODY_COAT, {"COAT (BLACK LEATHER)", PANEL_CHOICE, &g_bodyCoat, 0, 0, 0, kBodyOnOff, 2, nullptr, P_BODY}, "bodycoat");   // DEV403
    row(S_BODY_CBT, {"COAT BODY THICKNESS (%)", PANEL_NUMBER, &g_coatBody, 50.f, 150.f, 5.f, nullptr, 0, nullptr, P_BODY}, "coatbody");   // DEV405
    row(S_BODY_CBK, {"COAT BODY BACK (CM)", PANEL_NUMBER, &g_coatBack, -20.f, 30.f, 1.f, nullptr, 0, nullptr, P_BODY}, "coatback");   // DEV407
    row(S_BODY_CUP, {"COAT BODY UP (CM)", PANEL_NUMBER, &g_coatUp, -20.f, 20.f, 1.f, nullptr, 0, nullptr, P_BODY}, "coatup");
    row(S_BODY_CSW, {"COAT SHOULDERS WIDTH (%)", PANEL_NUMBER, &g_coatShW, 70.f, 160.f, 2.f, nullptr, 0, nullptr, P_BODY}, "coatshw");
    row(S_BODY_CTH, {"SLEEVE THICKNESS (%)", PANEL_NUMBER, &g_coatThick, 80.f, 250.f, 5.f, nullptr, 0, nullptr, P_BODY}, "coatthick");   // DEV404
    row(S_BODY_CTT, {"SLEEVE TOP WIDTH (%)", PANEL_NUMBER, &g_coatTop, 30.f, 150.f, 5.f, nullptr, 0, nullptr, P_BODY}, "coattop");   // DEV454: the sleeve end at the shoulder
    row(S_BODY_SLX, {"SLEEVE X (CM, + OUT)", PANEL_NUMBER, &g_sleeveOff[0], -10.f, 10.f, 0.5f, nullptr, 0, nullptr, P_BODY}, "sleevex");   // DEV430
    row(S_BODY_SLY, {"SLEEVE Y (CM, + UP)", PANEL_NUMBER, &g_sleeveOff[1], -10.f, 10.f, 0.5f, nullptr, 0, nullptr, P_BODY}, "sleevey");
    row(S_BODY_SWX, {"SLEEVE X WITH WEAPON (CM)", PANEL_NUMBER, &g_sleeveOffW[0], -10.f, 10.f, 0.5f, nullptr, 0, nullptr, P_BODY}, "sleevewx");   // DEV431
    row(S_BODY_SWY, {"SLEEVE Y WITH WEAPON (CM)", PANEL_NUMBER, &g_sleeveOffW[1], -10.f, 10.f, 0.5f, nullptr, 0, nullptr, P_BODY}, "sleevewy");
    row(S_BODY_WFP, {"WATCH (FPS ARMS)", PANEL_CHOICE, &g_watchFps, 0, 0, 0, kWatchFpsNames, 3, nullptr, P_BODY}, "watchfps");   // DEV433
    row(S_BODY_WX, {"WATCH X (CM)", PANEL_NUMBER, &g_watchOff[0], -10.f, 10.f, 0.25f, nullptr, 0, nullptr, P_BODY}, "watchx");
    row(S_BODY_WY, {"WATCH Y (CM)", PANEL_NUMBER, &g_watchOff[1], -10.f, 10.f, 0.25f, nullptr, 0, nullptr, P_BODY}, "watchy");
    row(S_BODY_WZ, {"WATCH Z (CM)", PANEL_NUMBER, &g_watchOff[2], -10.f, 10.f, 0.25f, nullptr, 0, nullptr, P_BODY}, "watchz");
    row(S_BODY_RTH, {"FOREARM THICKNESS (%)", PANEL_NUMBER, &g_foreThick, 40.f, 150.f, 5.f, nullptr, 0, nullptr, P_BODY}, "forethick");   // DEV408
    row(S_BODY_RLN, {"FOREARM LENGTH (%)", PANEL_NUMBER, &g_foreLen, 40.f, 120.f, 5.f, nullptr, 0, nullptr, P_BODY}, "forelen");
    row(S_BODY_FTH, {"FINGER THICKNESS (%)", PANEL_NUMBER, &g_fingThick, 50.f, 160.f, 5.f, nullptr, 0, nullptr, P_BODY}, "fingthick");
    row(S_BODY_FLN, {"FINGER LENGTH (%)", PANEL_NUMBER, &g_fingLen, 60.f, 130.f, 2.f, nullptr, 0, nullptr, P_BODY}, "finglen");
    row(S_BODY_ANG, {"GRIP FINGER ANIMATION", PANEL_CHOICE, &g_fanimGrip, 0, 0, 0, kBodyOnOff, 2, nullptr, P_BODY}, "fanimg");
    row(S_BODY_ANF, {"FOREGRIP FINGER ANIMATION", PANEL_CHOICE, &g_fanimFore, 0, 0, 0, kBodyOnOff, 2, nullptr, P_BODY}, "fanimf");
    row(S_BODY_FCW, {"FINGERS FOR (HELD WEAPON)", PANEL_CHOICE, &g_fcWeapon, 0, 0, 0, kFcWeaponNames, 14, nullptr, P_BODY}, nullptr);
    row(S_BODY_F0, {"GRIP THUMB (%)", PANEL_NUMBER, &g_fcEdit[0], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_F1, {"GRIP INDEX (%)", PANEL_NUMBER, &g_fcEdit[1], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_F2, {"GRIP MIDDLE (%)", PANEL_NUMBER, &g_fcEdit[2], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_F3, {"GRIP RING (%)", PANEL_NUMBER, &g_fcEdit[3], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_F4, {"GRIP PINKY (%)", PANEL_NUMBER, &g_fcEdit[4], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_F5, {"FOREGRIP THUMB (%)", PANEL_NUMBER, &g_fcEdit[5], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_F6, {"FOREGRIP INDEX (%)", PANEL_NUMBER, &g_fcEdit[6], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_F7, {"FOREGRIP MIDDLE (%)", PANEL_NUMBER, &g_fcEdit[7], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_F8, {"FOREGRIP RING (%)", PANEL_NUMBER, &g_fcEdit[8], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_F9, {"FOREGRIP PINKY (%)", PANEL_NUMBER, &g_fcEdit[9], 0.f, 200.f, 5.f, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_RESET, {"RESET BODY CALIBRATION", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY}, nullptr);
    row(S_BODY_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BODY, P_MAIN}, nullptr);
    row(S_HOUSE_TEX, {"HOUSE TEXTURES (MAIN MENU)", PANEL_CHOICE, &g_houseTex, 0, 0, 0, kHouseTexNames, 4, nullptr, P_GRAPHIC}, "housetex");   // DEV391
    row(S_REM_ENTRY, {"WEAPON MODELS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC, P_REM}, nullptr);   // DEV365
    row(S_REM_MODEL, {"PUMP SHOTGUN MODEL", PANEL_CHOICE, &g_repOn[0], 0, 0, 0, kRemModelNames, 2, nullptr, P_REM}, "remmodel");
    row(S_REM_DEAGLE, {"DESERT EAGLE MODEL", PANEL_CHOICE, &g_repOn[1], 0, 0, 0, kHdNames, 2, nullptr, P_REM}, "repdeagle");   // DEV368
    row(S_REM_BERETTA, {"BERETTA MODEL", PANEL_CHOICE, &g_repOn[2], 0, 0, 0, kHdNames, 2, nullptr, P_REM}, "repberetta");
    row(S_REM_SAWED, {"SAWED-OFF MODEL", PANEL_CHOICE, &g_repOn[3], 0, 0, 0, kHdNames, 2, nullptr, P_REM}, "repsawed");   // DEV396
    row(S_REM_JACK, {"JACKHAMMER -> M1014 MODEL", PANEL_CHOICE, &g_repOn[4], 0, 0, 0, kHdNames, 2, nullptr, P_REM}, "repjack");
    row(S_REM_UZI, {"INGRAM MODEL", PANEL_CHOICE, &g_repOn[5], 0, 0, 0, kUziNames, 3, nullptr, P_REM}, "repuzi");   // DEV503: + UZI
    row(S_AM_GFX0, {"AMMO BERETTA MODEL", PANEL_CHOICE, &g_amPick[0], 0, 0, 0, kAmPickNames, 13, kAmPickVals, P_REM}, nullptr);   // DEV787
    row(S_AM_GFX1, {"AMMO INGRAM MODEL", PANEL_CHOICE, &g_amPick[1], 0, 0, 0, kAmPickNames, 13, kAmPickVals, P_REM}, nullptr);   // DEV787
    row(S_AM_GFX2, {"AMMO DESERT EAGLE MODEL", PANEL_CHOICE, &g_amPick[2], 0, 0, 0, kAmPickNames, 13, kAmPickVals, P_REM}, nullptr);   // DEV787
    row(S_AM_GFX3, {"AMMO PUMP SHOTGUN MODEL", PANEL_CHOICE, &g_amPick[3], 0, 0, 0, kAmPickNames, 13, kAmPickVals, P_REM}, nullptr);   // DEV787
    row(S_AM_GFX4, {"AMMO SAWED-OFF MODEL", PANEL_CHOICE, &g_amPick[4], 0, 0, 0, kAmPickNames, 13, kAmPickVals, P_REM}, nullptr);   // DEV787
    row(S_AM_GFX5, {"AMMO COLT COMMANDO MODEL", PANEL_CHOICE, &g_amPick[5], 0, 0, 0, kAmPickNames, 13, kAmPickVals, P_REM}, nullptr);   // DEV787
    row(S_AM_GFX6, {"AMMO JACKHAMMER MODEL", PANEL_CHOICE, &g_amPick[6], 0, 0, 0, kAmPickNames, 13, kAmPickVals, P_REM}, nullptr);   // DEV787
    row(S_AM_GFX7, {"AMMO SNIPER MODEL", PANEL_CHOICE, &g_amPick[7], 0, 0, 0, kAmPickNames, 13, kAmPickVals, P_REM}, nullptr);   // DEV787
    row(S_AM_GFX8, {"AMMO M79 MODEL", PANEL_CHOICE, &g_amPick[8], 0, 0, 0, kAmPickNames, 13, kAmPickVals, P_REM}, nullptr);   // DEV787
    row(S_REM_SNIPER, {"SNIPER MODEL", PANEL_CHOICE, &g_repOn[8], 0, 0, 0, kHdNames, 2, nullptr, P_REM}, "repsniper");   // DEV803
    row(S_REM_COLT, {"COLT COMMANDO -> M4 MODEL", PANEL_CHOICE, &g_repOn[7], 0, 0, 0, kHdNames, 2, nullptr, P_REM}, "repcolt");   // DEV788
    row(S_REM_M79, {"M79 MODEL", PANEL_CHOICE, &g_repOn[6], 0, 0, 0, kHdNames, 2, nullptr, P_REM}, "repm79");   // DEV503   // DEV449
    row(S_REM_FL0, {"PUMP SHOTGUN MUZZLE FLASH", PANEL_CHOICE, &g_repFlash[0], 0, 0, 0, kFlashNames, 13, nullptr, P_REM}, "repflash0");   // DEV455
    row(S_REM_FL1, {"DESERT EAGLE MUZZLE FLASH", PANEL_CHOICE, &g_repFlash[1], 0, 0, 0, kFlashNames, 13, nullptr, P_REM}, "repflash1");   // DEV455
    row(S_REM_FL2, {"BERETTA MUZZLE FLASH", PANEL_CHOICE, &g_repFlash[2], 0, 0, 0, kFlashNames, 13, nullptr, P_REM}, "repflash2");   // DEV455
    row(S_REM_FL3, {"SAWED-OFF MUZZLE FLASH", PANEL_CHOICE, &g_repFlash[3], 0, 0, 0, kFlashNames, 13, nullptr, P_REM}, "repflash3");   // DEV455
    row(S_REM_FL4, {"M1014 MUZZLE FLASH", PANEL_CHOICE, &g_repFlash[4], 0, 0, 0, kFlashNames, 13, nullptr, P_REM}, "repflash4");   // DEV455
    row(S_REM_FL5, {"MICRO UZI MUZZLE FLASH", PANEL_CHOICE, &g_repFlash[5], 0, 0, 0, kFlashNames, 13, nullptr, P_REM}, "repflash5");   // DEV455
    row(S_REM_FL8, {"SNIPER MUZZLE FLASH", PANEL_CHOICE, &g_repFlash[8], 0, 0, 0, kFlashNames, 13, nullptr, P_REM}, "repflash8");   // DEV803
    row(S_REM_FL7, {"COLT COMMANDO M4 MUZZLE FLASH", PANEL_CHOICE, &g_repFlash[7], 0, 0, 0, kFlashNames, 13, nullptr, P_REM}, "repflash7");   // DEV788
    row(S_REM_FL6, {"M79 MUZZLE FLASH", PANEL_CHOICE, &g_repFlash[6], 0, 0, 0, kFlashNames, 13, nullptr, P_REM}, "repflash6");   // DEV503
    row(S_CAM_ENTRY, {"AMMO MODELS (CUSTOM)", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_REM, P_CAMMO}, nullptr);   // DEV494
    row(S_CAM_TYPE, {"ORIGINAL AMMO", PANEL_CHOICE, &g_amSel, 0, 0, 0, kAmTypeNames, 12, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_SPAWN, {"SPAWN ORIGINAL AMMO", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_MODEL, {"CUSTOM MODEL", PANEL_CHOICE, &g_amModelSel, 0, 0, 0, kAmModelNames, 13, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_ASSIGN, {"ASSIGN MODEL TO HELD AMMO", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_SC, {"SCALE (%)", PANEL_NUMBER, &g_amEdit[0], 10.f, 400.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_PX, {"IN THE HAND: POSITION X (CM)", PANEL_NUMBER, &g_amEdit[1], -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_PY, {"IN THE HAND: POSITION Y (CM)", PANEL_NUMBER, &g_amEdit[2], -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_PZ, {"IN THE HAND: POSITION Z (CM)", PANEL_NUMBER, &g_amEdit[3], -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_RX, {"IN THE HAND: ROTATION X (DEG)", PANEL_NUMBER, &g_amEdit[4], -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_RY, {"IN THE HAND: ROTATION Y (DEG)", PANEL_NUMBER, &g_amEdit[5], -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_RZ, {"IN THE HAND: ROTATION Z (DEG)", PANEL_NUMBER, &g_amEdit[6], -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_RAD, {"GRAB RADIUS (CM)", PANEL_NUMBER, &g_amRadEdit, 2.f, 40.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, nullptr);   // DEV505
    row(S_CAM_SHOWR, {"SHOW GRAB RADIUS", PANEL_TOGGLE, &g_amShowR, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, "amshowr");
    row(S_CAM_BTNR, {"RESET BUTTON RADIUS (CM)", PANEL_NUMBER, &g_btnRad, 2.f, 20.f, 1.f, nullptr, 0, nullptr, P_CAMMO}, "btnrad");   // DEV510
    row(S_CAM_RESETT, {"RESET TRANSFORM", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_RESTORE, {"RESTORE ORIGINAL", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_RESTALL, {"RESTORE ALL ORIGINAL (PRESS TWICE)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_OLD, {"CLEAR OLD SPAWNED AMMO (PRESS TWICE)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr);   // DEV501
    row(S_CAM_DESPAWN, {"CLEAR TEST OBJECTS", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    row(S_CAM_SAVE, {"SAVE (MODELS + AMMO PLACES)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CAMMO}, nullptr);
    { static const char* const kFinNames[8] = {"MATTE (ORIGINAL)", "METAL (ORIGINAL)", "BLACK METAL", "GUNMETAL", "SILVER", "CHROME", "BLUED STEEL", "GOLD"}; extern float g_repFinish[9];   // DEV845
      static const char* const kFinLabel[9] = {"PUMP SHOTGUN FINISH", "DESERT EAGLE FINISH", "BERETTA FINISH", "SAWED-OFF FINISH", "M1014 FINISH", "MICRO UZI FINISH", "M79 FINISH", "COLT COMMANDO M4 FINISH", "SNIPER FINISH"}; static const char* const kFinKey[9] = {"repfinish0", "repfinish1", "repfinish2", "repfinish3", "repfinish4", "repfinish5", "repfinish6", "repfinish7", "repfinish8"};
      for (int k = 0; k < 9; k++) row(S_REM_FIN0 + k, {kFinLabel[k], PANEL_CHOICE, &g_repFinish[k], 0, 0, 0, kFinNames, 8, nullptr, P_REM}, kFinKey[k]); }
    row(S_REM_FLSZ, {"MUZZLE FLASH SIZE (%)", PANEL_NUMBER, &g_flashSize, 30.f, 250.f, 5.f, nullptr, 0, nullptr, P_REM}, "flashsize");   // DEV455
    row(S_REM_TEX, {"HD WEAPON TEXTURES (ALL MODELS)", PANEL_CHOICE, &g_remTexQ, 0, 0, 0, kRemTexNames, 4, nullptr, P_REM}, "remtex");
    row(S_REM_SEL, {"CALIBRATE WHICH", PANEL_CHOICE, &g_repSel, 0, 0, 0, kRepSelNames, 9, nullptr, P_REM}, nullptr);   // DEV368 / DEV396
    row(S_REM_X, {"CALIBRATE X (CM, + RIGHT)", PANEL_NUMBER, &g_remCal[0], -20.f, 20.f, 0.25f, nullptr, 0, nullptr, P_REM}, nullptr);   /* DEV793: from the armory file, as the chosen model */
    row(S_REM_Y, {"CALIBRATE Y (CM, + UP)", PANEL_NUMBER, &g_remCal[1], -20.f, 20.f, 0.25f, nullptr, 0, nullptr, P_REM}, nullptr);   /* DEV793: from the armory file, as the chosen model */
    row(S_REM_Z, {"CALIBRATE Z (CM, + BACK)", PANEL_NUMBER, &g_remCal[2], -40.f, 40.f, 0.25f, nullptr, 0, nullptr, P_REM}, nullptr);   /* DEV793: from the armory file, as the chosen model */
    row(S_REM_P, {"CALIBRATE PITCH (DEG)", PANEL_NUMBER, &g_remCal[3], -180.f, 180.f, 1.f, nullptr, 0, nullptr, P_REM}, nullptr);   /* DEV793: from the armory file, as the chosen model */
    row(S_REM_W, {"CALIBRATE YAW (DEG)", PANEL_NUMBER, &g_remCal[4], -180.f, 180.f, 1.f, nullptr, 0, nullptr, P_REM}, nullptr);   /* DEV793: from the armory file, as the chosen model */
    row(S_REM_R, {"CALIBRATE ROLL (DEG)", PANEL_NUMBER, &g_remCal[5], -180.f, 180.f, 1.f, nullptr, 0, nullptr, P_REM}, nullptr);   /* DEV793: from the armory file, as the chosen model */
    row(S_REM_RESET, {"RESET TO DEFAULT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_REM}, nullptr);
    row(S_REM_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_REM, P_GRAPHIC}, nullptr);
    row(S_BACK_GRAPHIC, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC, P_MAIN}, nullptr);
    // MODS
    row(S_HD, {"HD TEXTURE (PO RESTARTU)", PANEL_TOGGLE, &hd_textures::requested, 0, 0, 0, nullptr, 0, nullptr, P_MODS}, "hdtexture");
    row(S_ALLSOUNDS, {"ALL SOUNDS", PANEL_CHOICE, &g_allSounds, 0, 0, 0, kEnhancedNames, 2, nullptr, P_MODS}, "allsounds");   // DEV619
    row(S_SPIN_HAPTIC, {"GUN SPIN VIBRATION (%, 0 OFF)", PANEL_NUMBER, &g_spinHaptic, 0.f, 200.f, 10.f, nullptr, 0, nullptr, P_MODS}, "spinhaptic");   // DEV657
    row(S_SV_ENTRY, {"SOUND VOLUMES", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MODS, P_SOUNDS}, nullptr);   // DEV655: the Molotov's and the painkillers' are saved by their own rows
    row(S_SV_MOL, {"MOLOTOV (%)", PANEL_NUMBER, &g_molSndVol, 0.f, 200.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, nullptr);
    row(S_SV_SHK, {"MOLOTOV SHAKE (%)", PANEL_NUMBER, &g_molSloshVol, 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, nullptr);
    row(S_SV_PAIN, {"PAINKILLERS (%)", PANEL_NUMBER, &g_painSndVol, 0.f, 200.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, nullptr);
    row(S_SV_GREN, {"GRENADE + EXPLOSIONS (%)", PANEL_NUMBER, &g_grenadeVol, 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "grenadevol");
    row(S_SV_W0, {"SHOT BERETTA (%)", PANEL_NUMBER, &g_shotVol[0], 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotvol0");
    row(S_SV_W1, {"SHOT DESERT EAGLE (%)", PANEL_NUMBER, &g_shotVol[1], 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotvol1");
    row(S_SV_W2, {"SHOT SAWED-OFF (%)", PANEL_NUMBER, &g_shotVol[2], 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotvol2");
    row(S_SV_W3, {"SHOT PUMP SHOTGUN (%)", PANEL_NUMBER, &g_shotVol[3], 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotvol3");
    row(S_SV_W4, {"SHOT JACKHAMMER (%)", PANEL_NUMBER, &g_shotVol[4], 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotvol4");
    row(S_SV_W5, {"SHOT INGRAM (%)", PANEL_NUMBER, &g_shotVol[5], 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotvol5");
    row(S_SV_W6, {"SHOT COLT COMMANDO (%)", PANEL_NUMBER, &g_shotVol[6], 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotvol6");
    row(S_SV_W7, {"SHOT SNIPER (%)", PANEL_NUMBER, &g_shotVol[7], 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotvol7");
    row(S_SV_W8, {"SHOT M79 (%)", PANEL_NUMBER, &g_shotVol[8], 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotvol8");
    row(S_SV_NEAR, {"SHOT BY THE HEAD (%)", PANEL_NUMBER, &g_shotNear, 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotnear");   // DEV656
    row(S_SV_FAR, {"SHOT ARM OUT (%)", PANEL_NUMBER, &g_shotFar, 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "shotfar");
    row(S_SV_NEARD, {"BY THE HEAD UP TO (CM)", PANEL_NUMBER, &g_shotNearD, 5.f, 100.f, 5.f, nullptr, 0, nullptr, P_SOUNDS}, "shotneard");
    row(S_SV_FARD, {"ARM OUT FROM (CM)", PANEL_NUMBER, &g_shotFarD, 10.f, 150.f, 5.f, nullptr, 0, nullptr, P_SOUNDS}, "shotfard");
    row(S_SV_LT, {"LIGHTNING THUNDER (%)", PANEL_NUMBER, &g_lightVol, 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "lightvol");   /* DEV956 */
    row(S_SV_BASS, {"LIGHTNING BASS (%)", PANEL_NUMBER, &g_bassVol, 0.f, 300.f, 10.f, nullptr, 0, nullptr, P_SOUNDS}, "bassvol");
    row(S_SV_TEST, {"TEST LIGHTNING (SOUND + FLASH)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_SOUNDS}, nullptr);
    row(S_SV_INTRO, {"INTRO THUNDER LENGTH (SECONDS)", PANEL_NUMBER, &g_introLen, 0.5f, 17.f, 0.5f, nullptr, 0, nullptr, P_SOUNDS}, "introlen");
    row(S_FH_CAL, {"HAND ON THE WEAPON: STRAIGHTEN (HOLD BY THE FRONT, STICKS)", PANEL_TOGGLE, &g_fhCal, 0, 0, 0, nullptr, 0, nullptr, P_B_ARMS}, nullptr);   /* DEV975 */
    row(S_FH_FORGET, {"FORGET THE FRONT HOLD OF THE WEAPON IN HAND", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
    row(S_CALRESTORE1220, {"RESTORE CALIBRATION TO DEFAULT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB}, nullptr);   /* MPVR_CAL_RESTORE_1220 */
    row(S_WIZ, {"CALIBRATE THE WEAPON WITH THE HANDS", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB}, nullptr); g_panelItems[S_WIZ].leading = true;   /* DEV987 */
    row(S_SHOT_SHOW, {"SHOW THE SHOT LINE (RED, THE WEAPON IN THE HAND)", PANEL_TOGGLE, &g_shotLineShow, 0, 0, 0, nullptr, 0, nullptr, P_SHOT}, nullptr);   /* DEV996 */
    row(S_SHOT_X, {"SHOT START LEFT / RIGHT (CM, + RIGHT)", PANEL_NUMBER, &g_shotX997, -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_SHOT}, nullptr);   /* DEV997 */
    row(S_SHOT_Y, {"SHOT START DOWN / UP (CM, + UP)", PANEL_NUMBER, &g_shotY997, -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_SHOT}, nullptr);
    row(S_SV_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_SOUNDS, P_MODS}, nullptr);
    row(S_WSOUNDS, {"WEAPON SOUNDS (PO RESTARTU)", PANEL_CHOICE, &weapon_sounds::requested, 0, 0, 0, kWeaponSoundNames, 2, nullptr, P_MODS}, "weaponsounds");
    row(S_HSND_HOLSTER, {"HOLSTER SOUNDS", PANEL_CHOICE, &g_holsterSounds, 0, 0, 0, kHolsterSoundNames, 3, nullptr, P_MODS}, "holstersounds");   // MPVR_HANDLING_SOUND_0900
    row(S_HSND_DRY, {"DRY FIRE SOUND", PANEL_CHOICE, &g_dryFireSound, 0, 0, 0, kEnhancedNames, 2, nullptr, P_MODS}, "dryfiresound");
    row(S_HSND_UZI, {"UZI RELOAD SOUND", PANEL_CHOICE, &g_uziReloadSound, 0, 0, 0, kEnhancedNames, 2, nullptr, P_MODS}, "uzireloadsound");
    row(S_REAL_MENU, {"REALISTIC", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_REAL}, nullptr);   // DEV192: detailed realistic controls require the existing developer unlock
    row(S_MOD_THROW, {"WEAPON THROWING", PANEL_TOGGLE, &g_modThrow, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, "modthrow");
    row(S_MOD_PICKUP, {"PICK UP ITEMS BY HAND", PANEL_TOGGLE, &g_modHandPickup, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, "modhandpickup");
    row(S_MOD_CROUCH, {"R3 CROUCH", PANEL_TOGGLE, &g_modCrouch, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, "modcrouch");
    row(S_MOD_GROUNDGUN, {"REAL WEAPONS ON THE GROUND", PANEL_TOGGLE, &g_modGroundGun, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, "modgroundgun");
    row(S_MOD_THROWWORLD, {"THROWN WEAPONS STAY", PANEL_TOGGLE, &g_modThrowWorld, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, "modthrowworld");
    row(S_MOD_FREEHOLSTER, {"FREE HOLSTERS", PANEL_TOGGLE, &g_modFreeHolster, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, "modfreeholster");
    row(S_MOD_PUTDOWN, {"PUT WEAPONS DOWN", PANEL_TOGGLE, &g_modPutDown, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, "modputdown");   // MPVR_PUTDOWN_0910
    row(S_MOD_WALLPUSH, {"HANDS STOP AT WALLS", PANEL_TOGGLE, &g_modWallPush, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, nullptr);   /* MPVR_REALISM_BOARD_DEV1555: always on, not saved */
    row(S_MOD_MANUALREL, {"MANUAL RELOAD", PANEL_TOGGLE, &g_modManualReload, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, "modmanualreload");   /* MPVR_REALISM_BOARD_DEV1555 */
    row(S_MOD_AUTOAMMO, {"AUTO AMMO PICKUP", PANEL_TOGGLE, &g_modAutoAmmo, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, "modautoammo");   // MPVR_HAND_WALL_0910
    row(S_MOD_EYEWALL, {"EYES STOP AT WALLS", PANEL_TOGGLE, &g_modEyeWall, 0, 0, 0, nullptr, 0, nullptr, P_REAL}, nullptr);   /* MPVR_REALISM_BOARD_DEV1555: always on, not saved */   // MPVR_EYE_SIDES_0910
    row(S_MOD_REALISTIC, {"REALISTIC MOD", PANEL_TOGGLE, &g_modRealistic, 0, 0, 0, nullptr, 0, nullptr, P_MODS}, "modrealistic");   // MPVR_REALISTIC_ALL_0910
    row(S_REAL_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_REAL, P_MODS}, nullptr);
    row(S_TEST_MENU, {"TEST ZBRANI", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MODS, P_TEST}, nullptr);
    row(S_MUSIC_ON, {"MUSIC (DISCMAN)", PANEL_TOGGLE, &g_musicOn, 0, 0, 0, nullptr, 0, nullptr, P_MODS}, "musicon");   // MPVR_MUSIC_DEV19
    { extern float g_dmBody1192; row(S_DMBODY1192, {"DISCMAN ON THE BODY", PANEL_TOGGLE, &g_dmBody1192, 0, 0, 0, nullptr, 0, nullptr, P_MODS}, "discmanbody1353"); }   /* MPVR_BELT_SHOW_1343: a new key: the old OFF meant the Discman alone */   /* MPVR_DISCMAN_BODY_1192 */
    row(S_MUSIC_VOL, {"MUSIC VOLUME", PANEL_NUMBER, &g_musicVolume, 0.f, 100.f, 10.f, nullptr, 0, nullptr, P_MODS}, "musicvolume");
    row(S_MUSIC_TRACK, {"CURRENT TRACK", PANEL_CHOICE, &g_musicTrack, 0, 0, 0, g_musicChoiceNames, 1, nullptr, P_MODS}, "musictrack");
    row(S_BACK_MODS, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MODS, P_MAIN}, nullptr);
    // COMFORT
    row(S_STABLEVIEW, {"STABLE VIEW", PANEL_CHOICE, &g_stableView, 0, 0, 0, kStableNames, 3, kStableValues1204, P_COMFORT}, "stableview");
    row(S_VIGNETTE, {"COMFORT VIGNETTE", PANEL_CHOICE, &g_vignette, 0, 0, 0, kVigNames, 4, kVigValues, P_COMFORT}, "vignette");
    row(S_SNAP, {"TURNING", PANEL_CHOICE, &g_snapDeg, 0, 0, 0, kSnapNames, 7, kSnapValues, P_COMFORT}, "snap");
    row(S_TURNSPEED, {"SMOOTH TURN DEG PER SEC", PANEL_NUMBER, &g_turnSpeed, 50.f, 400.f, 25.f, nullptr, 0, nullptr, P_COMFORT}, "turnspeed");
    row(S_BLINK, {"BLINK WHILE TURNING", PANEL_TOGGLE, &g_snapBlink, 0, 0, 0, nullptr, 0, nullptr, P_COMFORT}, "snapblink");
    row(S_MOVE, {"WALK RELATIVE TO", PANEL_CHOICE, &g_moveHead, 0, 0, 0, kMoveNames, 2, nullptr, P_COMFORT}, "move");
    row(S_SCALE, {"WORLD SCALE", PANEL_NUMBER, &g_worldScale, 0.5f, 2.f, 0.1f, nullptr, 0, nullptr, P_COMFORT}, "scale");
    row(S_EYE, {"HEIGHT OFFSET (M, + UP)", PANEL_NUMBER, &g_eyeTweak, -0.3f, 0.3f, 0.01f, nullptr, 0, nullptr, P_COMFORT}, "eyetweak");   // DEV547
    row(S_HANDVIS, {"HAND VISIBILITY", PANEL_TOGGLE, &g_handVisibility, 0, 0, 0, nullptr, 0, nullptr, P_COMFORT}, "handvisibility");   // MPVR_HAND_VISIBILITY_DEV9
    row(S_BACK_COMFORT, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_COMFORT, P_MAIN}, nullptr);
    // CONTROLS
    row(S_AIM, {"AIM WITH", PANEL_CHOICE, &g_aimMode, 0, 0, 0, kAimNames, 3, nullptr, P_CONTROLS}, "aim");
    row(S_HAND, {"WEAPON HAND", PANEL_CHOICE, &g_weaponHand, 0, 0, 0, kHandNames, 2, nullptr, P_CONTROLS}, "weaponhand");
    row(S_INF_BT, {"INFINITE BULLET TIME", PANEL_TOGGLE, &g_infBT, 0, 0, 0, nullptr, 0, nullptr, P_CONTROLS}, "infbt");   // DEV493: testing
    row(S_CROUCH_SPD, {"CROUCH WALK SPEED (%)", PANEL_NUMBER, &g_crouchSpeed, 20.f, 100.f, 5.f, nullptr, 0, nullptr, P_CONTROLS}, "crouchspeed");   // DEV496
    row(S_LASER, {"AIM LINE WITH GRIP", PANEL_TOGGLE, &g_laser, 0, 0, 0, nullptr, 0, nullptr, P_CONTROLS}, "laser");
    row(S_GUN, {"GUN IN CONTROLLER HAND", PANEL_TOGGLE, &g_gunAtHand, 0, 0, 0, nullptr, 0, nullptr, P_CONTROLS}, "gunhand");
    row(S_BULLETBTN, {"BULLET TIME BUTTON", PANEL_CHOICE, &g_btButton, 0, 0, 0, kBulletBtnNames, 3, nullptr, P_CONTROLS}, "bullettime");
    if (g_classic936) row(S_PAINKILLER, {"PAINKILLER", PANEL_CHOICE, &g_clPain1361, 0, 0, 0, kPain1361, 3, nullptr, P_CONTROLS}, "classicpain1361"); else   /* MPVR_CLASSIC_PAIN_1361 */
    row(S_PAINKILLER, {"PAINKILLER", PANEL_CHOICE, &g_painkiller, 0, 0, 0, kPainkillerNames, 2, nullptr, P_CONTROLS}, "painkiller");
    row(S_JUMPDODGE, {"JUMP + STICK = SHOOT-DODGE", PANEL_TOGGLE, &g_jumpDodge, 0, 0, 0, nullptr, 0, nullptr, P_CONTROLS}, "jumpdodge");
    { extern float g_fireMenuOn1296; row(S_FIREMENU1296, {"FIREPLACE MENU", PANEL_TOGGLE, &g_fireMenuOn1296, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, "firemenu1353"); }   /* MPVR_FIRE_MENU_SET_1296 */
    {   /* MPVR_REBIND_1355 */
        static constexpr int P_REB1355 = 93; row(S_RB_ENTRY, {"CHANGE THE BUTTONS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_C_BTN, P_REB1355}, nullptr); g_panelItems[S_RB_ENTRY].leading = true;
        for (int f = 0; f < 13; f++) { snprintf(s_rbLab1355[f], sizeof s_rbLab1355[f], "%s   =   %s", rebind_func1355(f), rebind_name1355(rebind_lab1355(f))); row(S_RB_0 + f, {s_rbLab1355[f], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_REB1355}, nullptr); }
        row(S_RB_STICKS, {"STICKS SWAPPED (LEFT <-> RIGHT)", PANEL_TOGGLE, &g_rbSwap1355, 0, 0, 0, nullptr, 0, nullptr, P_REB1355}, nullptr); row(S_RB_RESET, {"RESET ALL (OR BOTH STICKS IN + BOTH TRIGGERS FOR 3 S)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_REB1355}, nullptr);
        row(S_RB_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_REB1355, P_C_BTN}, nullptr); }
    { extern float g_swapL3R3_1249; row(S_SWAP1249, {"SWAP L3 / R3 (JUMP <-> CROUCH)", PANEL_TOGGLE, &g_swapL3R3_1249, 0, 0, 0, nullptr, 0, nullptr, P_C_BTN}, "swapl3r31249"); }   /* MPVR_SWAP_L3R3_1249 */
    row(S_BACK_CONTROLS, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CONTROLS, P_MAIN}, nullptr);
    // LANGUAGE
    row(S_CZSUBTITLES, {"SUBTITLES", PANEL_TOGGLE, &g_czechSubtitles, 0, 0, 0, nullptr, 0, nullptr, P_LANGUAGE}, "czechsubtitles");
    row(S_SUBLANG, {"SUBTITLE LANGUAGE", PANEL_CHOICE, &g_subLanguage, 0, 0, 0, g_subLanguageNames, g_subLanguageCount, nullptr, P_LANGUAGE}, "subtitlelanguage");
    row(S_COMICCZ, {"COMIC CZECH", PANEL_TOGGLE, &comic_textures::requested, 0, 0, 0, nullptr, 0, nullptr, P_LANGUAGE}, "comicczechsubtitles");
    row(S_GAMELANG, {"GAME LANGUAGE", PANEL_CHOICE, &g_gameLanguage, 0, 0, 0, kGameLangNames, 9, kGameLangValues, P_LANGUAGE}, "gamelanguage");
    row(S_BACK_LANGUAGE, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_LANGUAGE, P_MAIN}, nullptr);
    // TEST ZBRANI (test-only inventory spawner, opened from MODS)
    row(S_TEST_ALL, {"ALL WEAPONS + AMMO", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_BERETTA, {"BERETTA", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_DUAL_BERETTA, {"DUAL BERETTAS", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_DESERT_EAGLE, {"DESERT EAGLE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_SAWED_OFF, {"SAWED-OFF SHOTGUN", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_PUMP_SHOTGUN, {"PUMP SHOTGUN", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_JACKHAMMER, {"JACKHAMMER", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_INGRAM, {"INGRAM", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_DUAL_INGRAM, {"DUAL INGRAMS", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_COLT, {"COLT COMMANDO", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_SNIPER, {"SNIPER RIFLE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_M79, {"M79", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_GRENADE, {"GRENADES", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_MOLOTOV, {"MOLOTOVS", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST}, nullptr);
    row(S_TEST_BACK, {"BACK TO MODS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_TEST, P_MODS}, nullptr);
    // HOLSTERS (MPVR_HOLSTERS_0954). Full choice lists while the saved values are loaded; filtered by the inventory when the panel opens.
    {
        static const char* const kHolsterLabel[HOLSTER_COUNT] = {"LEFT HIP", "RIGHT HIP", "LEFT CHEST", "RIGHT CHEST", "BACK", "LEFT BACK"};
        static const char* const kHolsterKey[HOLSTER_COUNT] = {"holsterlefthip", "holsterrighthip", "holsterleftchest", "holsterrightchest", "holsterback", "holsterleftback"};
        static const char* const kOffLabel[HOLSTER_COUNT * 3] = {
            "LEFT HIP X (RIGHT)", "LEFT HIP Y (UP)", "LEFT HIP Z (FORWARD)", "RIGHT HIP X (RIGHT)", "RIGHT HIP Y (UP)", "RIGHT HIP Z (FORWARD)",
            "LEFT CHEST X (RIGHT)", "LEFT CHEST Y (UP)", "LEFT CHEST Z (FWD)", "RIGHT CHEST X (RIGHT)", "RIGHT CHEST Y (UP)", "RIGHT CHEST Z (FWD)",
            "BACK X (RIGHT)", "BACK Y (UP)", "BACK Z (FORWARD)", "LEFT BACK X (RIGHT)", "LEFT BACK Y (UP)", "LEFT BACK Z (FORWARD)"};
        static const char* const kOffKey[HOLSTER_COUNT * 3] = {
            "holsterlefthipx", "holsterlefthipy", "holsterlefthipz", "holsterrighthipx", "holsterrighthipy", "holsterrighthipz",
            "holsterleftchestx", "holsterleftchesty", "holsterleftchestz", "holsterrightchestx", "holsterrightchesty", "holsterrightchestz",
            "holsterbackx", "holsterbacky", "holsterbackz", "holsterleftbackx", "holsterleftbacky", "holsterleftbackz"};
        holster_refresh_choices(true);
        row(S_HS_ON, {"WEAPON SELECTION", PANEL_CHOICE, &g_holsterOn, 0, 0, 0, kWeaponSelectNames, 2, kWeaponSelectValues, P_HOLSTERS}, "holsters");
        row(S_HS_VIS, {"WEAPON VISIBILITY", PANEL_TOGGLE, &g_holsterVisible, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTERS}, "holstervisible");
        row(S_HS_CFG, {"CONFIGURE HOLSTERS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTERS, P_HOLSTER_CFG}, nullptr);
        row(S_HS_CAL, {"HOLSTER POSITIONS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTERS, P_HOLSTER_CAL}, nullptr);
        row(S_HS_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTERS, P_MAIN}, nullptr);
        for (int s = 0; s < HOLSTER_COUNT; s++)
            row(S_HS_SLOT0 + s, {kHolsterLabel[s], PANEL_CHOICE, &g_holsterSlot[s], 0, 0, 0, g_holsterChoiceNames[s], g_holsterChoiceCount[s],
                                 g_holsterChoiceValues[s], P_HOLSTER_CFG}, kHolsterKey[s]);
        row(S_HS_CFGBACK, {"BACK TO HOLSTERS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTER_CFG, P_HOLSTERS}, nullptr);
        for (int k = 0; k < HOLSTER_COUNT * 3; k++)
            row(S_HS_OFF0 + k, {kOffLabel[k], PANEL_NUMBER, &g_holsterOff[k / 3][k % 3], -0.3f, 0.3f, 0.01f, nullptr, 0, nullptr, P_HOLSTER_CAL}, kOffKey[k]);
        {   // MPVR_PAINKILLER_0900: the painkiller bottle's slot (saved like the holster offsets)
            static const char* const kPkLabel[6] = {"PAINKILLER X (M, + RIGHT)", "PAINKILLER Y (M, + UP)", "PAINKILLER Z (M, + FORWARD)",
                                                    "PAINKILLER PITCH (DEG)", "PAINKILLER YAW (DEG)", "PAINKILLER ROLL (DEG)"};
            static const char* const kPkKey[6] = {"pkholsterx", "pkholstery", "pkholsterz", "pkholsterpitch", "pkholsteryaw", "pkholsterroll"};
            for (int k = 0; k < 6; k++)
                row(S_PK_CAL0 + k, {kPkLabel[k], PANEL_NUMBER, k < 3 ? &g_pkOff[k] : &g_pkRot[k - 3], k < 3 ? -0.3f : -180.f, k < 3 ? 0.3f : 180.f,
                                    k < 3 ? 0.01f : 5.f, nullptr, 0, nullptr, P_HOLSTER_CAL}, kPkKey[k]);
        }
#ifdef MPVR_DEV_PACKAGE   // DEV213: surface calibration (put a weapon down on the surface, then adjust)
        row(S_SF_MM, {"SURFACE HEIGHT (MM)", PANEL_NUMBER, &g_surfMm, -80.f, 80.f, 1.f, nullptr, 0, nullptr, P_HOLSTER_CAL}, nullptr);
        row(S_SF_DBG, {"SURFACE MARKERS", PANEL_TOGGLE, &g_surfDbg, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTER_CAL}, nullptr);
        row(S_SF_SAVE, {"SURFACE SAVE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTER_CAL}, nullptr);
        row(S_SF_UNDO, {"SURFACE UNDO", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTER_CAL}, nullptr);
        row(S_SF_RESET, {"SURFACE RESET", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTER_CAL}, nullptr);
#endif
        row(S_HS_RESETPOS, {"RESET POSITIONS TO DEFAULT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTER_CAL}, nullptr);
        row(S_HS_CALBACK, {"BACK TO HOLSTERS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTER_CAL, P_HOLSTERS}, nullptr);
    }
    // Development-only prototype; appended IDs and null saved keys preserve every existing setting.
    row(S_ED_ENTRY, {"LEVEL EDITOR (DEV)", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_EDITOR}, nullptr);
    row(S_ED_ON, {"EDITOR ACTIVE", PANEL_TOGGLE, &g_edActive, 0, 0, 0, nullptr, 0, nullptr, P_EDITOR}, nullptr);
    row(S_ED_MODEL, {"OBJECT", PANEL_CHOICE, &g_edModel, 0, 0, 0, kEdNames, 2, nullptr, P_EDITOR}, nullptr);
    row(S_ED_AMOUNT, {"AMOUNT", PANEL_CHOICE, &g_edAmount, 0, 0, 0, kEdAmountNames, 13, kEdAmountVals, P_EDITOR}, nullptr);
    row(S_ED_PATTERN, {"PATTERN", PANEL_CHOICE, &g_edPattern, 0, 0, 0, kEdPatNames, 5, nullptr, P_EDITOR}, nullptr);
    row(S_ED_GAP, {"GAP BETWEEN (MM)", PANEL_NUMBER, &g_edGap, 0.f, 100.f, 1.f, nullptr, 0, nullptr, P_EDITOR}, nullptr);
    row(S_ED_ROWS, {"GRID ROWS", PANEL_NUMBER, &g_edRows, 1.f, 10.f, 1.f, nullptr, 0, nullptr, P_EDITOR}, nullptr);
    row(S_ED_LIQUID, {"DRINK", PANEL_CHOICE, &g_edLiquid, 0, 0, 0, kEdLiqNames, 6, nullptr, P_EDITOR}, nullptr);
    row(S_ED_FILL, {"FILL", PANEL_CHOICE, &g_edFill, 0, 0, 0, kEdFillNames, 5, kEdFillVals, P_EDITOR}, nullptr);
    row(S_ED_SCALE, {"SCALE", PANEL_NUMBER, &g_edScale, 0.5f, 2.f, 0.05f, nullptr, 0, nullptr, P_EDITOR}, nullptr);
    row(S_ED_HEIGHT, {"HEIGHT OFFSET (MM)", PANEL_NUMBER, &g_edHeightMm, -300.f, 300.f, 1.f, nullptr, 0, nullptr, P_EDITOR}, nullptr);
    row(S_ED_SNAP, {"SURFACE SNAP", PANEL_TOGGLE, &g_edSnap, 0, 0, 0, nullptr, 0, nullptr, P_EDITOR}, nullptr);
    row(S_ED_SAVE, {"SAVE LEVEL", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_EDITOR}, nullptr);
    row(S_ED_UNDO, {"UNDO LAST", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_EDITOR}, nullptr);
    row(S_ED_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_EDITOR, P_MAIN}, nullptr);
    row(S_EN_ENTRY, {"ENCOUNTERS (DEV)", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_ENC}, nullptr);   // DEV251
    row(S_EN_PROF1000, {"ENCOUNTER PROFILE", PANEL_CHOICE, &g_encProf1000, 0, 0, 0, kEncProfNames1000, 2, kEncProfVals1000, P_ENC}, "encprof1000");   /* MPVR_ENC_PROFILE_1000 */
    row(S_EN_ON, {"ENCOUNTER EDITOR ACTIVE", PANEL_TOGGLE, &g_enActive, 0, 0, 0, nullptr, 0, nullptr, P_ENC}, nullptr);
    row(S_EN_SEL, {"ENCOUNTER NUMBER", PANEL_CHOICE, &g_enSel, 0, 0, 0, kEnNames, 3, kEnVals, P_ENC}, nullptr);
    row(S_EN_BOOK, {"PLACE IN THE BOOK", PANEL_CHOICE, &g_enBook, 0, 0, 0, kEnBookNames, 4, kEnBookVals, P_ENC}, nullptr);   // DEV766
    row(S_EN_RAD, {"ZONE RADIUS (M)", PANEL_NUMBER, &g_enRadius, 2.f, 40.f, 1.f, nullptr, 0, nullptr, P_ENC}, nullptr);
    row(S_EN_FPS, {"RECORDING FPS", PANEL_CHOICE, &g_recFps, 0, 0, 0, kRecFpsNames, 3, kRecFpsVals, P_ENC}, "recfps");   // DEV263
    row(S_EN_ZOOM, {"RECORDING ZOOM (%)", PANEL_NUMBER, &g_recZoom, 100.f, 400.f, 10.f, nullptr, 0, nullptr, P_ENC}, "reczoom1114");   // DEV459
    row(S_EN_FREEZE, {"FREEZE ENEMIES (EDITOR)", PANEL_TOGGLE, &g_enFreeze, 0, 0, 0, nullptr, 0, nullptr, P_ENC}, "enfreeze");   // DEV264
    row(S_EN_ZONE, {"ZONE HERE (START OF RECORDING)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ENC}, nullptr);
    row(S_EN_TEST, {"TEST START", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ENC}, nullptr);
    row(S_EN_STOP, {"TEST STOP", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ENC}, nullptr);
    row(S_EN_CLEAR, {"CLEAR TAGGED ENEMIES", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ENC}, nullptr);
    row(S_EN_DEL, {"DELETE ENCOUNTER", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ENC}, nullptr);
    row(S_EN_SAVE, {"SAVE ENCOUNTERS", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ENC}, nullptr);
    row(S_EN_SIMEND, {"SIMULATE GAME END (CLOSE MENU)", PANEL_TOGGLE, &g_simEnd, 0, 0, 0, nullptr, 0, nullptr, P_ENC}, nullptr);   // DEV306
    {   // DEV253: the painkillers in the hand (take them, then adjust here: it is the same for every pick-up)
        static const char* const lab[6] = {"PAINKILLER IN HAND X (M, + RIGHT)", "PAINKILLER IN HAND Y (M, + UP)", "PAINKILLER IN HAND Z (M, + FORWARD)", "PAINKILLER IN HAND PITCH (DEG)", "PAINKILLER IN HAND YAW (DEG)", "PAINKILLER IN HAND ROLL (DEG)"};
        static const char* const key[6] = {"pkhandx", "pkhandy", "pkhandz", "pkhandpitch", "pkhandyaw", "pkhandroll"};
        for (int k = 0; k < 6; k++) row(S_PH_CAL0 + k, {lab[k], PANEL_NUMBER, k < 3 ? &g_pkHandOff[k] : &g_pkHandRot[k - 3], k < 3 ? -0.3f : -180.f, k < 3 ? 0.3f : 180.f, k < 3 ? 0.005f : 5.f, nullptr, 0, nullptr, P_HOLSTER_CAL}, key[k]);
        row(S_IH_EDIT, {"ITEM IN HAND EDIT (RIGHT STICK, CLICK: UP/DOWN)", PANEL_TOGGLE, &g_itemEdit, 0, 0, 0, nullptr, 0, nullptr, P_HOLSTER_CAL}, nullptr);   // DEV325
        row(S_FLOOR_GAP, {"HAND FLOOR GAP (CM)", PANEL_NUMBER, &g_handFloorGap, 0.f, 4.f, 0.25f, nullptr, 0, nullptr, P_HOLSTER_CAL}, "handfloorgap");
        row(S_WALL_GAP, {"HAND WALL GAP (CM)", PANEL_NUMBER, &g_handWallGap, 0.f, 4.f, 0.25f, nullptr, 0, nullptr, P_HOLSTER_CAL}, "handwallgap");   // DEV522
        row(S_GROUND_MM, {"GROUND OFFSET (MM)", PANEL_NUMBER, &g_groundMm, -80.f, 40.f, 1.f, nullptr, 0, nullptr, P_HOLSTER_CAL}, "groundmm");   // DEV523   // DEV332
    }
    {   // DEV254: a grab radius for every ammo type (0 = the old rule); with RADIUS EDIT on, the radii are drawn round the ammo in the game and A / B change the one nearest to a hand
        static const int ids[14] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
        static const char* const lab[14] = {"AMMO BERETTA (CM)", "AMMO BERETTA 2 (CM)", "AMMO DESERT EAGLE (CM)", "AMMO SAWED-OFF (CM)", "AMMO PUMP SHOTGUN (CM)", "AMMO INGRAM (CM)", "AMMO INGRAM 2 (CM)",
                                           "AMMO COLT COMMANDO (CM)", "AMMO JACKHAMMER (CM)", "GRENADE (CM)", "MOLOTOV (CM)", "AMMO M79 (CM)", "AMMO SNIPER (CM)", "PAINKILLERS (CM)"};
        row(S_AM_ENTRY, {"AMMO GRAB RADIUS (DEV)", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_AMMO}, nullptr);
        row(S_AM_ON, {"RADIUS EDIT (SHOW, A / B ADJUST)", PANEL_TOGGLE, &g_ammoEdit, 0, 0, 0, nullptr, 0, nullptr, P_AMMO}, nullptr);
        for (int k = 0; k < 14; k++) row(S_AM_RAD0 + k, {lab[k], PANEL_NUMBER, &g_ammoRadCm[ids[k]], 0.f, 30.f, 0.5f, nullptr, 0, nullptr, P_AMMO}, nullptr);
        {   // DEV266: BOOK PLACEMENT EDITOR: the places of BOOK_1..3 in the house (x y z in metres, yaw pitch roll in degrees); a book let go in the placement mode keeps where it was let go
            static const char* const lab[21] = {"BOOK 1 X (M)", "BOOK 1 Y (M)", "BOOK 1 Z (M)", "BOOK 1 YAW (DEG)", "BOOK 1 PITCH (DEG)", "BOOK 1 ROLL (DEG)", "BOOK 1 SCALE",
                "BOOK 2 X (M)", "BOOK 2 Y (M)", "BOOK 2 Z (M)", "BOOK 2 YAW (DEG)", "BOOK 2 PITCH (DEG)", "BOOK 2 ROLL (DEG)", "BOOK 2 SCALE",
                "BOOK 3 X (M)", "BOOK 3 Y (M)", "BOOK 3 Z (M)", "BOOK 3 YAW (DEG)", "BOOK 3 PITCH (DEG)", "BOOK 3 ROLL (DEG)", "BOOK 3 SCALE"};
            row(S_BK_ENTRY, {"BOOK PLACEMENT EDITOR (DEV)", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_BOOKS}, nullptr);
            row(S_BK_PLACE, {"PLACEMENT MODE (GRAB = MOVE)", PANEL_TOGGLE, &g_bookPlace, 0, 0, 0, nullptr, 0, nullptr, P_BOOKS}, nullptr);
            for (int k = 0; k < 21; k++) { const int c = k % 7; row(S_BK_NUM0 + k, {lab[k], PANEL_NUMBER, &g_bookPose[k / 7][c], c < 3 ? -10.f : c < 6 ? -180.f : 0.5f, c < 3 ? 10.f : c < 6 ? 180.f : 2.f, c < 3 ? 0.01f : c < 6 ? 2.5f : 0.05f, nullptr, 0, nullptr, P_BOOKS}, nullptr); }
            row(S_BK_SAVE, {"SAVE POSITION (ALL BOOKS)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BOOKS}, nullptr);
            row(S_BK_UNDO, {"UNDO", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BOOKS}, nullptr);
            row(S_BK_RESET, {"RESET (DEFAULT PLACES)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BOOKS}, nullptr);
            row(S_BK_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_BOOKS, P_MAIN}, nullptr);
        }
        row(S_AM_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_AMMO, P_MAIN}, nullptr);
    }
    row(S_EN_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ENC, P_MAIN}, nullptr);
    {   // DEV321: CHARACTER EDITOR (no saved keys: SAVE writes mpvr_characters.txt)
        row(S_AR_ENTRY, {"ARMORY & SAFEHOUSE EDITOR", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_ARMORY}, nullptr);   // DEV344
        row(S_AR_STATUS, {g_arStatus, PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_ON, {"EDIT MODE (GRIP MOVES OBJECTS)", PANEL_TOGGLE, &g_arOn, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_TYPE, {"OBJECT TO ADD", PANEL_CHOICE, &g_arType, 0, 0, 0, kArTypeNames, 24, nullptr, P_ARMORY}, nullptr);
        row(S_AR_ADD, {"ADD (NEXT TO THE SELECTED / ON THE BENCH)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_NEXT, {"SELECT NEXT OBJECT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_X, {"POSITION X (CM)", PANEL_NUMBER, &g_arPos[0], -2000.f, 2000.f, 1.f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_Y, {"POSITION Y (CM, UP)", PANEL_NUMBER, &g_arPos[1], -2000.f, 2000.f, 0.5f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_Z, {"POSITION Z (CM)", PANEL_NUMBER, &g_arPos[2], -2000.f, 2000.f, 1.f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_YAW, {"YAW (DEG)", PANEL_NUMBER, &g_arRot[1], -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_PITCH, {"PITCH (DEG)", PANEL_NUMBER, &g_arRot[0], -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_ROLL, {"ROLL (DEG)", PANEL_NUMBER, &g_arRot[2], -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_SCALE, {"SIZE (%)", PANEL_NUMBER, &g_arScale, 5.f, 400.f, 5.f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_SNAP, {"PUT ON THE WORKBENCH", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_DUP, {"DUPLICATE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_DEL, {"DELETE OBJECT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_SAVE, {"SAVE ARMORY", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_RELOAD, {"RELOAD ARMORY", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_RESET, {"REFILL (TEST: AS AFTER A MISSION)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_PLACE, {"PLACE WITH THE LASER (SELECTED)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   // DEV346
        row(S_AR_COLOR, {"BENCH COLOUR", PANEL_CHOICE, &g_arColor, 0, 0, 0, kArColorNames, 7, nullptr, P_ARMORY}, nullptr);
        row(S_AR_HX, {"WEAPON IN HAND X (CM, + RIGHT; OBJECT TO ADD)", PANEL_NUMBER, &g_arHand[0], -15.f, 15.f, 0.5f, nullptr, 0, nullptr, P_ARMORY}, nullptr);   // DEV353
        row(S_AR_HY, {"WEAPON IN HAND Y (CM, + UP)", PANEL_NUMBER, &g_arHand[1], -15.f, 15.f, 0.5f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_HZ, {"WEAPON IN HAND Z (CM, + FORWARD)", PANEL_NUMBER, &g_arHand[2], -15.f, 15.f, 0.5f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_HP, {"WEAPON IN HAND PITCH (DEG)", PANEL_NUMBER, &g_arHand[3], -90.f, 90.f, 5.f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_FREEZE, {"FREEZE PUT-DOWN (OFF = FALL / THROW)", PANEL_TOGGLE, &g_arFreeze, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   // DEV363
        row(S_AR_PHYS, {"PHYSICS OF THE SELECTED", PANEL_CHOICE, &g_arPhys, 0, 0, 0, kArPhysNames, 3, nullptr, P_ARMORY}, nullptr);   // DEV369
        row(S_AR_RSEL, {"RESET THE SELECTED (NORMAL, ON THE SURFACE)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_ALLN, {"ALL TO NORMAL (ONTO THEIR SURFACES)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_SAVELAY, {"SAVE WEAPON POSITIONS (LOCK AS THEY LIE NOW)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   // DEV373
        row(S_AR_GRABR, {"AMMO GRAB RADIUS (CM, FROM ITS MIDDLE)", PANEL_NUMBER, &g_arGrabR, 2.f, 40.f, 1.f, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_BTNPOS, {"POSITION RESET BUTTON (LASER, AS THE BENCH)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   // DEV376
        row(S_AR_RESETW, {"RESET WEAPONS (ALL BACK TO THEIR PLACES)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
        row(S_AR_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY, P_MAIN}, nullptr);
        row(S_WC_ENTRY, {"WEAPON CALIBRATION", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_WCAL}, nullptr);   // DEV388
        row(S_WC_STATUS, {g_wcStatus, PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_WC_MODE, {"CALIBRATE", PANEL_CHOICE, &g_wcMode, 0, 0, 0, kWcModeNames, 4, nullptr, P_WCAL}, nullptr);
        row(S_WC_WEAPON, {"MODEL", PANEL_CHOICE, &g_wcWeapon, 0, 0, 0, kWcWeaponNames, 9, nullptr, P_WCAL}, nullptr);
        row(S_WC_HAND, {"HAND", PANEL_CHOICE, &g_wcHand, 0, 0, 0, kWcHandNames, 2, nullptr, P_WCAL}, nullptr);
        row(S_WC_FINE, {"SENSITIVITY", PANEL_CHOICE, &g_wcFine, 0, 0, 0, kWcFineNames, 2, nullptr, P_WCAL}, nullptr);
        row(S_WC_SAVE, {"SAVE CALIBRATION", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_WC_CANCEL, {"CANCEL (BACK TO THE SAVED ONE)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_WC_RESET, {"RESET TO DEFAULT (THIS MODEL / HAND / MODE)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_WS_0, {"SCALE: PUMP SHOTGUN HD (%)", PANEL_NUMBER, &g_repScale[0], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repscale0");
        row(S_WS_1, {"SCALE: DESERT EAGLE HD (%)", PANEL_NUMBER, &g_repScale[1], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repscale1");
        row(S_WS_2, {"SCALE: BERETTA HD (%)", PANEL_NUMBER, &g_repScale[2], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repscale2");
        row(S_WS_3, {"SCALE: SAWED-OFF HD (%)", PANEL_NUMBER, &g_repScale[3], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repscale3");
        row(S_WS_4, {"SCALE: M1014 (JACKHAMMER) HD (%)", PANEL_NUMBER, &g_repScale[4], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repscale4");
        row(S_WW_0, {"WIDTH: PUMP SHOTGUN HD (%)", PANEL_NUMBER, &g_repWidth[0], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repwidth0");
        row(S_WW_1, {"WIDTH: DESERT EAGLE HD (%)", PANEL_NUMBER, &g_repWidth[1], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repwidth1");
        row(S_WW_2, {"WIDTH: BERETTA HD (%)", PANEL_NUMBER, &g_repWidth[2], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repwidth2");
        row(S_WW_3, {"WIDTH: SAWED-OFF HD (%)", PANEL_NUMBER, &g_repWidth[3], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repwidth3");
        row(S_WS_5, {"SCALE: MICRO UZI HD (%)", PANEL_NUMBER, &g_repScale[5], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repscale5");   // DEV788
        row(S_WW_5, {"WIDTH: MICRO UZI HD (%)", PANEL_NUMBER, &g_repWidth[5], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repwidth5");
        row(S_WS_6, {"SCALE: M79 HD (%)", PANEL_NUMBER, &g_repScale[6], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repscale6");   // DEV788
        row(S_WW_6, {"WIDTH: M79 HD (%)", PANEL_NUMBER, &g_repWidth[6], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repwidth6");
        row(S_WS_8, {"SCALE: SNIPER HD (%)", PANEL_NUMBER, &g_repScale[8], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repscale8");   // DEV803
        row(S_WW_8, {"WIDTH: SNIPER HD (%)", PANEL_NUMBER, &g_repWidth[8], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repwidth8");
        row(S_WS_7, {"SCALE: COLT COMMANDO M4 HD (%)", PANEL_NUMBER, &g_repScale[7], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repscale7");   // DEV788
        row(S_WW_7, {"WIDTH: COLT COMMANDO M4 HD (%)", PANEL_NUMBER, &g_repWidth[7], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repwidth7");
        row(S_WW_4, {"WIDTH: M1014 (JACKHAMMER) HD (%)", PANEL_NUMBER, &g_repWidth[4], 50.f, 200.f, 1.f, nullptr, 0, nullptr, P_WCAL}, "repwidth4");
        row(S_HC_MODEL, {"HANDS: MODEL (EDITED)", PANEL_CHOICE, &g_handsModel, 0, 0, 0, kHandsModelNames, 3, nullptr, P_WCAL}, nullptr);   // DEV406
        row(S_HC_W, {"HANDS: WEAPON (HELD)", PANEL_CHOICE, &g_hcWeapon, 0, 0, 0, kFcWeaponNames, 14, nullptr, P_WCAL}, nullptr);
        row(S_HC_SC, {"HANDS: FOR", PANEL_CHOICE, &g_hcScope, 0, 0, 0, kHcScopeNames, 3, nullptr, P_WCAL}, nullptr);
        row(S_HC_0, {"HAND X (CM, + OUT)", PANEL_NUMBER, &g_hcEdit[0], -15.f, 15.f, 0.5f, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_HC_1, {"HAND Y (CM, + UP)", PANEL_NUMBER, &g_hcEdit[1], -15.f, 15.f, 0.5f, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_HC_2, {"HAND Z (CM, + FORWARD)", PANEL_NUMBER, &g_hcEdit[2], -15.f, 15.f, 0.5f, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_HC_3, {"HAND PITCH (DEG)", PANEL_NUMBER, &g_hcEdit[3], -90.f, 90.f, 2.f, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_HC_4, {"HAND YAW (DEG)", PANEL_NUMBER, &g_hcEdit[4], -90.f, 90.f, 2.f, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_HC_5, {"HAND ROLL (DEG)", PANEL_NUMBER, &g_hcEdit[5], -90.f, 90.f, 2.f, nullptr, 0, nullptr, P_WCAL}, nullptr);
        row(S_WC_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_WCAL, P_MAIN}, nullptr);
        row(S_CE_ENTRY, {"CHARACTER EDITOR", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_CHARLIST}, nullptr);
        row(S_CE_STATUS, {g_ceStatus, PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHARLIST}, nullptr);
        row(S_CE_ON, {"EDITOR ACTIVE (ENEMIES WAIT)", PANEL_TOGGLE, &g_ceActive, 0, 0, 0, nullptr, 0, nullptr, P_CHARLIST}, nullptr);
        row(S_CE_LBL, {"SHOW LABELS OVER ENEMIES", PANEL_TOGGLE, &g_ceLabelOn, 0, 0, 0, nullptr, 0, nullptr, P_CHARLIST}, "celabels");   // DEV663
        row(S_CE_LNK, {"SHOW LINKS OF ALL ENEMIES", PANEL_TOGGLE, &g_ceLinkOn, 0, 0, 0, nullptr, 0, nullptr, P_CHARLIST}, "celinks");
        row(S_CE_ADD, {"ADD ENEMY (COPY OF SELECTED)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_DUP, {"DUPLICATE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_DX, {"MOVE X (M)", PANEL_NUMBER, &g_ceDX, -10.f, 10.f, 0.1f, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_DZ, {"MOVE Z (M)", PANEL_NUMBER, &g_ceDZ, -10.f, 10.f, 0.1f, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_DH, {"HEIGHT Y (M, FLOOR SNAP)", PANEL_NUMBER, &g_ceDH, -5.f, 5.f, 0.1f, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_ROT, {"ROTATE (DEG)", PANEL_NUMBER, &g_ceYaw, 0.f, 355.f, 5.f, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_WEAPON, {"WEAPON", PANEL_CHOICE, &g_ceWeapon, 0, 0, 0, kCeWeaponNames, 16, nullptr, P_CHAR}, nullptr);
        row(S_CE_HP, {"HEALTH", PANEL_CHOICE, &g_ceHp, 0, 0, 0, kCeHpNames, 5, nullptr, P_CHAR}, nullptr);
        row(S_CE_AI, {"AI BEHAVIOR", PANEL_CHOICE, &g_ceAi, 0, 0, 0, kCeAiNames, 11, nullptr, P_CHAR}, nullptr);
        row(S_CE_ACT, {"ACTIVATION", PANEL_CHOICE, &g_ceAct, 0, 0, 0, kCeActNames, 4, nullptr, P_CHAR}, nullptr);
        row(S_CE_ACTR, {"TRIGGER RADIUS (M)", PANEL_NUMBER, &g_ceActR, 2.f, 60.f, 1.f,   /* DEV932: up to 60 m (WHEN IT SEES ME too) */ nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_TRIG, {"TRIGGER AREA HERE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_DEL, {"DELETE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_UNDO, {"UNDO", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_REDO, {"REDO", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_SAVE, {"SAVE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_TEST, {"TEST ENCOUNTER (SAVE, HIDE EDITOR, FIGHT)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_RESTART, {"RESTART MISSION (SPAWN NEW ENEMIES)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_RESET, {"RESET THIS LEVEL (UNDO POSSIBLE)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_EXPORT, {"EXPORT ALL CHANGES (FOR THE NEXT APK)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_MAIN}, nullptr);   // DEV322: BACK TO ENEMY LIST below
        row(S_CE_SNAP, {"SNAP TO GROUND (FEET ON THE FLOOR)", PANEL_TOGGLE, &g_ceSnap, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_HOFF, {"HEIGHT OFFSET (M)", PANEL_NUMBER, &g_ceHoff, -1.f, 1.f, 0.02f, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_HOME, {"RESET POSITION", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_LOOK, {"CHARACTER (LOOK)", PANEL_CHOICE, &g_ceLook, 0, 0, 0, g_cePalNames, 24, nullptr, P_CHAR}, nullptr);   // DEV772
        row(S_CE_SPAWN, {"SPAWN", PANEL_CHOICE, &g_ceSpawn, 0, 0, 0, kCeSpawnNames, 5, nullptr, P_CHAR}, nullptr);
        row(S_CE_SPN, {"SPAWN AFTER STORY SCENE NO.", PANEL_NUMBER, &g_ceSpawnN, 1.f, 20.f, 1.f, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_DELAY, {"SPAWN DELAY (S)", PANEL_NUMBER, &g_ceDelay, 0.f, 30.f, 0.5f, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_LINK, {"AFTER ENEMY DEATH: POINT AT IT + X", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_NOW, {"TEST ENEMY (TRIGGER NOW)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_MOVE, {"MOVEMENT", PANEL_CHOICE, &g_ceMove, 0, 0, 0, kCeMoveNames, 4, nullptr, P_CHAR}, nullptr);
        row(S_CE_WPADD, {"ADD WAYPOINT (RIGHT HAND AIM)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_WPDEL, {"DELETE LAST WAYPOINT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR}, nullptr);
        row(S_CE_BACK2, {"BACK TO ENEMY LIST", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHAR, P_CHARLIST}, nullptr);
        row(S_CL_ROW0, {g_ceRows[0], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW1, {g_ceRows[1], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW2, {g_ceRows[2], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW3, {g_ceRows[3], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW4, {g_ceRows[4], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW5, {g_ceRows[5], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW6, {g_ceRows[6], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW7, {g_ceRows[7], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW8, {g_ceRows[8], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW9, {g_ceRows[9], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW10, {g_ceRows[10], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_ROW11, {g_ceRows[11], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1}, nullptr);
        row(S_CL_PAL, {"ENEMY TYPE (FOR + ADD)", PANEL_CHOICE, &g_cePal, 0, 0, 0, g_cePalNames, 24, nullptr, P_CHARLIST}, nullptr);   // DEV333
        row(S_CL_DELNEAR, {g_ceDelLabel, PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHARLIST}, nullptr);   // DEV345
        row(S_CL_DELR, {"DELETE RADIUS (M)", PANEL_NUMBER, &g_ceDelR, 1.f, 30.f, 1.f, nullptr, 0, nullptr, P_CHARLIST}, nullptr);
        row(S_CL_AUTO, {"AUTO SAVE", PANEL_TOGGLE, &g_ceAutoSave, 0, 0, 0, nullptr, 0, nullptr, P_CHARLIST}, nullptr);
        row(S_CL_ADD, {"+ ADD ENEMY", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHARLIST}, nullptr);
        row(S_CL_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CHARLIST, P_MAIN}, nullptr);
    }
    {   // DEV310: RAGNA ROCK - TECHNO DANCER (no saved keys: SAVE CONFIGURATION writes its own file for this scene)
        row(S_RD_ENTRY, {"TECHNO VIKING", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_DANCER}, nullptr);
        row(S_RD_STATUS, {g_rdStatus, PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_DANCER, {"SPAWN / REMOVE DANCER", PANEL_TOGGLE, &g_rdDancer, 0, 0, 0, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_MUSIC, {"MUSIC (ENABLE / DISABLE)", PANEL_TOGGLE, &g_rdMusic, 0, 0, 0, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_ANIM, {"START / STOP DANCE", PANEL_TOGGLE, &g_rdAnim, 0, 0, 0, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_CLIP, {"SELECT ANIMATION", PANEL_CHOICE, &g_rdClip, 0, 0, 0, kRdClipNames, 3, nullptr, P_DANCER}, nullptr);   // DEV312
        row(S_RD_SPEED, {"ANIMATION SPEED", PANEL_NUMBER, &g_rdSpeed, 0.25f, 2.f, 0.05f, nullptr, 0, nullptr, P_DANCER}, nullptr);   // DEV313
        row(S_RD_LOOP, {"LOOP ANIMATION", PANEL_TOGGLE, &g_rdLoop, 0, 0, 0, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_BEARD, {"BEARD", PANEL_CHOICE, &g_rdBeard, 0, 0, 0, g_rdBeardNames, 12, nullptr, P_DANCER}, nullptr);   // DEV320 (counts set when the menu opens)
        row(S_RD_MOUST, {"MOUSTACHE", PANEL_CHOICE, &g_rdMoust, 0, 0, 0, g_rdMoustNames, 12, nullptr, P_DANCER}, nullptr);
        row(S_RD_HAIRCOL, {"BEARD COLOUR", PANEL_CHOICE, &g_rdHairCol, 0, 0, 0, kRdHairColNames, 8, nullptr, P_DANCER}, nullptr);
        row(S_RD_PLACE, {"PLACE HERE (FACES RIGHT HAND AIM)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_X, {"POSITION X (M, + RIGHT)", PANEL_NUMBER, &g_rdOff[0], -6.f, 6.f, 0.05f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_Y, {"POSITION Y (M, + UP, FLOOR SNAP)", PANEL_NUMBER, &g_rdOff[1], -2.f, 2.f, 0.005f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_Z, {"POSITION Z (M, + FORWARD)", PANEL_NUMBER, &g_rdOff[2], -6.f, 6.f, 0.05f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_ROT, {"ROTATION (DEG)", PANEL_NUMBER, &g_rdRot, -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_SCALE, {"SCALE", PANEL_NUMBER, &g_rdScale, 0.5f, 2.f, 0.05f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_VOL, {"MUSIC VOLUME", PANEL_NUMBER, &g_rdVol, 0.f, 100.f, 5.f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_DIST, {"AUDIO DISTANCE (M)", PANEL_NUMBER, &g_rdDist, 5.f, 80.f, 5.f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_BPM, {"MUSIC BPM (0 = AS THE MODEL)", PANEL_NUMBER, &g_rdBpm, 0.f, 200.f, 0.5f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_BEAT, {"BEAT OFFSET (S)", PANEL_NUMBER, &g_rdBeat, -2.f, 2.f, 0.02f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_BRIGHT, {"BRIGHTNESS", PANEL_NUMBER, &g_rdBright, 0.2f, 1.5f, 0.05f, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_SAVE, {"SAVE PLACEMENT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_RD_RESET, {"RESET PLACEMENT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_DANCER}, nullptr);
        row(S_HB_ENTRY, {"HAIR & BEARD EDITOR", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_DANCER, P_HAIR}, nullptr);   // DEV328
        row(S_LK_HAIR, {"HAIR PRESET", PANEL_CHOICE, &g_lkHair, 0, 0, 0, kLkHairNames, 4, nullptr, P_HAIR}, nullptr);
        row(S_LK_HMODEL, {"HAIR MODEL", PANEL_CHOICE, &g_hbHModel, 0, 0, 0, kHbHairModelNames, 15, nullptr, P_HAIR}, nullptr);
        row(S_LK_HCOL, {"HAIR COLOUR", PANEL_CHOICE, &g_hbHairCol, 0, 0, 0, kHbColNames, 12, nullptr, P_HAIR}, nullptr);
        row(S_LK_BEARD, {"BEARD PRESET", PANEL_CHOICE, &g_lkBeard, 0, 0, 0, kLkBeardNames, 8, nullptr, P_HAIR}, nullptr);
        row(S_LK_BDENS, {"BEARD DENSITY (%)", PANEL_NUMBER, &g_hbDens, 20.f, 100.f, 5.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_LK_MOUST, {"MOUSTACHE PRESET", PANEL_CHOICE, &g_lkMoust, 0, 0, 0, kLkMoustNames, 4, nullptr, P_HAIR}, nullptr);
        row(S_LK_MDENS, {"MOUSTACHE DENSITY (%)", PANEL_NUMBER, &g_hbMDens, 20.f, 100.f, 5.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_LK_BCOL, {"BEARD COLOUR", PANEL_CHOICE, &g_hbBeardCol, 0, 0, 0, kHbColNames, 12, nullptr, P_HAIR}, nullptr);
        row(S_LK_EYE, {"EYE COLOUR", PANEL_CHOICE, &g_hbEye, 0, 0, 0, kLkEyeNames, 6, nullptr, P_HAIR}, nullptr);
        row(S_LK_EXPR, {"EXPRESSION", PANEL_CHOICE, &g_hbExpr, 0, 0, 0, kLkExprNames, 5, nullptr, P_HAIR}, nullptr);
        row(S_LK_LAYERS, {"THICK BEARD (2 LAYERS)", PANEL_TOGGLE, &g_hbLayers, 0, 0, 0, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_LK_SAVE, {"SAVE LOOK", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_BEARD, {"BEARD STYLE", PANEL_CHOICE, &g_hbBeard, 0, 0, 0, kHbBeardNames, 7, nullptr, P_HAIR}, nullptr);
        row(S_HB_BLEN, {"BEARD LENGTH (CM)", PANEL_NUMBER, &g_hbBeardLen, 0.1f, 40.f, 0.1f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_MLEN, {"MOUSTACHE LENGTH (CM, 0 = NONE)", PANEL_NUMBER, &g_hbMoustLen, 0.f, 8.f, 0.1f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_SIDE, {"SIDEBURNS HEIGHT (CM)", PANEL_NUMBER, &g_hbSide, 0.f, 5.f, 0.25f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_NECK, {"UNDER THE JAW (CM, 0 = CLEAN NECK)", PANEL_NUMBER, &g_hbNeck, 0.f, 4.f, 0.25f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_DENS, {"DENSITY (%)", PANEL_NUMBER, &g_hbDens, 20.f, 100.f, 5.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_BCOL, {"BEARD COLOUR", PANEL_CHOICE, &g_hbBeardCol, 0, 0, 0, kHbColNames, 12, nullptr, P_HAIR}, nullptr);
        row(S_HB_HAIR, {"HAIR STYLE", PANEL_CHOICE, &g_hbHair, 0, 0, 0, kHbHairNames, 8, nullptr, P_HAIR}, nullptr);
        row(S_HB_TOP, {"TOP LENGTH (CM)", PANEL_NUMBER, &g_hbTop, 0.2f, 45.f, 0.5f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_SIDES, {"SIDES AND BACK (MM)", PANEL_NUMBER, &g_hbSides, 0.f, 40.f, 1.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_BRAID, {"BRAID LENGTH (CM, 0 = NONE)", PANEL_NUMBER, &g_hbBraid, 0.f, 70.f, 1.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_WRAP, {"BRAID LEATHER WRAP", PANEL_TOGGLE, &g_hbWrap, 0, 0, 0, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_HCOL, {"HAIR COLOUR", PANEL_CHOICE, &g_hbHairCol, 0, 0, 0, kHbColNames, 12, nullptr, P_HAIR}, nullptr);
        row(S_HB_PTLEN, {"PONYTAIL LENGTH (CM, 0 = NONE)", PANEL_NUMBER, &g_hbPtLen, 0.f, 60.f, 1.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_PTY, {"PONYTAIL HEIGHT (CM)", PANEL_NUMBER, &g_hbPtY, -8.f, 8.f, 0.5f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_PTX, {"PONYTAIL LEFT / RIGHT (CM)", PANEL_NUMBER, &g_hbPtX, -5.f, 5.f, 0.5f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_PTANG, {"PONYTAIL ANGLE (DEG, + UP)", PANEL_NUMBER, &g_hbPtAng, -80.f, 80.f, 5.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_PTDROOP, {"PONYTAIL DROOP (%)", PANEL_NUMBER, &g_hbPtDroop, 0.f, 100.f, 5.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_PTTHICK, {"PONYTAIL THICKNESS (CM)", PANEL_NUMBER, &g_hbPtThick, 0.5f, 6.f, 0.1f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_PTBRAID, {"PONYTAIL BRAIDED", PANEL_TOGGLE, &g_hbPtBraid, 0, 0, 0, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_BBLEN, {"BEARD BRAID LENGTH (CM, 0 = NONE)", PANEL_NUMBER, &g_hbBbLen, 0.f, 40.f, 0.5f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_BBY, {"BEARD BRAID UP / DOWN (CM)", PANEL_NUMBER, &g_hbBbY, -6.f, 6.f, 0.25f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_BBZ, {"BEARD BRAID FORWARD / BACK (CM)", PANEL_NUMBER, &g_hbBbZ, -5.f, 5.f, 0.25f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_BBTHICK, {"BEARD BRAID THICKNESS (CM)", PANEL_NUMBER, &g_hbBbThick, 0.5f, 5.f, 0.1f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_IMPX, {"IMPORTED BEARD LEFT / RIGHT (CM)", PANEL_NUMBER, &g_hbImpX, -5.f, 5.f, 0.25f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_IMPY, {"IMPORTED BEARD UP / DOWN (CM)", PANEL_NUMBER, &g_hbImpY, -10.f, 10.f, 0.25f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_IMPZ, {"IMPORTED BEARD FORWARD / BACK (CM)", PANEL_NUMBER, &g_hbImpZ, -8.f, 8.f, 0.25f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_IMPSC, {"IMPORTED BEARD SIZE (%)", PANEL_NUMBER, &g_hbImpScale, 20.f, 300.f, 5.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_IMPTILT, {"IMPORTED BEARD TILT (DEG, + FORWARD)", PANEL_NUMBER, &g_hbImpTilt, -60.f, 60.f, 2.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_IMPFLIP, {"IMPORTED BEARD TURN 180", PANEL_TOGGLE, &g_hbImpFlip, 0, 0, 0, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_TVPRESET, {"TECHNO VIKING LOOK (PRESET)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_BASSET, {"BEARD MODEL", PANEL_CHOICE, &g_hbBAsset, 0, 0, 0, kHbAssetNames, 6, nullptr, P_HAIR}, nullptr);
        row(S_HB_MASSET, {"MOUSTACHE MODEL (VIKING)", PANEL_TOGGLE, &g_hbMAsset, 0, 0, 0, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_MSCALE, {"MOUSTACHE MODEL SIZE (%)", PANEL_NUMBER, &g_hbMScale, 50.f, 200.f, 5.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_MY, {"MOUSTACHE MODEL UP / DOWN (CM)", PANEL_NUMBER, &g_hbMY, -3.f, 3.f, 0.1f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_MZ, {"MOUSTACHE MODEL FORWARD / BACK (CM)", PANEL_NUMBER, &g_hbMZ, -8.f, 3.f, 0.1f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_HSCALE, {"HAIR MODEL SIZE (%)", PANEL_NUMBER, &g_hbHScale, 60.f, 160.f, 2.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_HY, {"HAIR MODEL UP / DOWN (CM)", PANEL_NUMBER, &g_hbHY, -10.f, 10.f, 0.25f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_HZ, {"HAIR MODEL FORWARD / BACK (CM)", PANEL_NUMBER, &g_hbHZ, -10.f, 10.f, 0.25f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_EYESZ, {"EYE SIZE (%)", PANEL_NUMBER, &g_hbEyeSize, 60.f, 150.f, 5.f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_EYEZ, {"EYE DEPTH (MM, + FORWARD)", PANEL_NUMBER, &g_hbEyeDepth, -30.f, 10.f, 0.5f, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_PRESET, {"RAGNAR LOOK (PRESET)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_SAVE, {"SAVE (WITH THE DANCER)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HAIR}, nullptr);
        row(S_HB_BACK, {"BACK TO TECHNO VIKING", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HAIR, P_DANCER}, nullptr);
        row(S_RD_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_DANCER, P_MAIN}, nullptr);
    }
    row(S_DEV_ENTRY, {"MISSION TEST (DEV ONLY)", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_MISSION_DEV}, nullptr);
    row(S_DEV_WARNING, {"UNSAVED TEST PROGRESS WILL BE LOST", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MISSION_DEV}, nullptr);
    row(S_DEV_MAP, {"PART I / CHAPTER ONE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MISSION_DEV}, nullptr);
    row(S_DEV_START, {"START MISSION: PART1_LEVEL1", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MISSION_DEV}, nullptr);
    row(S_DEV_CANCEL, {"CANCEL PENDING REQUEST", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MISSION_DEV}, nullptr);
    row(S_DEV_RETURN, {"RETURN TO GAME MENU", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MISSION_DEV}, nullptr);
    row(S_DEV_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MISSION_DEV, P_MAIN}, nullptr);
    menu_extensions::add_rows(g_panelItems,kSettingKeys,S_EXTRAS_FIRST,S_EXTRAS_LAST-S_EXTRAS_FIRST+1);
    // Appended IDs and the original eyetweak key preserve existing settings.
    row(S_HEIGHT_OFFSET,{"HEIGHT OFFSET (M, + UP)",PANEL_NUMBER,&g_eyeTweak,-.3f,.3f,.01f,nullptr,0,nullptr,-1},nullptr);
    row(S_CROUCH_EXTRA,{"EXTRA CROUCH DEPTH (M)",PANEL_NUMBER,&g_crouchExtra,0.f,.35f,.01f,nullptr,0,nullptr,P_COMFORT},"crouchextra");   // DEV547
    row(S_HEIGHT_BACK,{"BACK",PANEL_SUBMENU,nullptr,0,0,0,nullptr,0,nullptr,-1,P_COMFORT},nullptr);
    settings_dev_rows(false);
    row(S_BOARD_ON, {"LOADOUT BOARD OVER THE WORKBENCH", PANEL_TOGGLE, &g_boardOn, 0, 0, 0, nullptr, 0, nullptr, P_G_MENU}, "boardon");   // DEV681
    row(S_BOARD_X, {"LOADOUT BOARD X (CM)", PANEL_NUMBER, &g_boardOff[0], -200.f, 200.f, 5.f, nullptr, 0, nullptr, P_G_MENU}, "boardx");
    row(S_BOARD_Y, {"LOADOUT BOARD HEIGHT (CM)", PANEL_NUMBER, &g_boardOff[1], -100.f, 200.f, 5.f, nullptr, 0, nullptr, P_G_MENU}, "boardy");
    row(S_BOARD_Z, {"LOADOUT BOARD Z (CM)", PANEL_NUMBER, &g_boardOff[2], -200.f, 200.f, 5.f, nullptr, 0, nullptr, P_G_MENU}, "boardz");
    row(S_WEAPON_STAY, {"PLACE WEAPONS IN THE LEVEL (LET GO SLOWLY)", PANEL_TOGGLE, &g_weaponStay, 0, 0, 0, nullptr, 0, nullptr, P_CHARLIST}, "weaponstay");
    row(S_TEX4K, {"4K TEXTURES (NEXUS) (FROM THE NEXT LEVEL LOAD)", PANEL_TOGGLE, &g_tex4k, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "tex4k"); g_panelItems[S_TEX4K].leading = true; g_panelItems[S_HD].page = -1;   // DEV794
    row(S_HOME_ENTRY, {"HOME ENVIRONMENT CALIBRATION", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_HOMECAL}, nullptr);   // DEV792
    row(S_HOME_PX, {"PLANT X (CM)", PANEL_NUMBER, &g_homePlant[0], -200.f, 200.f, 1.f, nullptr, 0, nullptr, P_HOMECAL}, "homeplantx");
    row(S_HOME_PY, {"PLANT Y (CM, + UP)", PANEL_NUMBER, &g_homePlant[1], -200.f, 200.f, 1.f, nullptr, 0, nullptr, P_HOMECAL}, "homeplanty");
    row(S_HOME_PZ, {"PLANT Z (CM)", PANEL_NUMBER, &g_homePlant[2], -200.f, 200.f, 1.f, nullptr, 0, nullptr, P_HOMECAL}, "homeplantz");
    row(S_KN_ON1, {"UPPER DOOR KNOB", PANEL_TOGGLE, &g_knobOn[1], 0, 0, 0, nullptr, 0, nullptr, P_HOMECAL}, "knobon1"); g_panelItems[S_KN_ON1].leading = true;   // DEV807
    row(S_KN_A1, {"UPPER KNOB FROM THE HINGE (CM)", PANEL_NUMBER, &g_knob[1][0], 0.f, 50.f, 0.5f, nullptr, 0, nullptr, P_HOMECAL}, "knoba1");
    row(S_KN_Y1, {"UPPER KNOB HEIGHT (CM)", PANEL_NUMBER, &g_knob[1][1], 80.f, 194.f, 0.5f, nullptr, 0, nullptr, P_HOMECAL}, "knoby1");
    row(S_KN_O1, {"UPPER KNOB OUT OF THE DOOR (CM)", PANEL_NUMBER, &g_knob[1][2], -3.f, 5.f, 0.1f, nullptr, 0, nullptr, P_HOMECAL}, "knobo1");
    row(S_KN_S1, {"UPPER KNOB SIZE (%)", PANEL_NUMBER, &g_knob[1][3], 30.f, 300.f, 5.f, nullptr, 0, nullptr, P_HOMECAL}, "knobs1");
    row(S_KN_ON0, {"LOWER DOOR KNOB", PANEL_TOGGLE, &g_knobOn[0], 0, 0, 0, nullptr, 0, nullptr, P_HOMECAL}, "knobon0"); g_panelItems[S_KN_ON0].leading = true;   // DEV807
    row(S_KN_A0, {"LOWER KNOB FROM THE HINGE (CM)", PANEL_NUMBER, &g_knob[0][0], 0.f, 50.f, 0.5f, nullptr, 0, nullptr, P_HOMECAL}, "knoba0");
    row(S_KN_Y0, {"LOWER KNOB HEIGHT (CM)", PANEL_NUMBER, &g_knob[0][1], 12.f, 73.f, 0.5f, nullptr, 0, nullptr, P_HOMECAL}, "knoby0");
    row(S_KN_O0, {"LOWER KNOB OUT OF THE DOOR (CM)", PANEL_NUMBER, &g_knob[0][2], -3.f, 5.f, 0.1f, nullptr, 0, nullptr, P_HOMECAL}, "knobo0");
    row(S_KN_S0, {"LOWER KNOB SIZE (%)", PANEL_NUMBER, &g_knob[0][3], 30.f, 300.f, 5.f, nullptr, 0, nullptr, P_HOMECAL}, "knobs0");
    row(S_KN_R, {"KNOB GRAB RADIUS (CM)", PANEL_NUMBER, &g_knobR, 3.f, 30.f, 1.f, nullptr, 0, nullptr, P_HOMECAL}, "knobr"); g_panelItems[S_KN_R].leading = true;
    row(S_KN_H0, {"HAND ON THE KNOB X (CM)", PANEL_NUMBER, &g_knobHand[0], -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_HOMECAL}, "knobh0");
    row(S_KN_H1, {"HAND ON THE KNOB Y (CM)", PANEL_NUMBER, &g_knobHand[1], -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_HOMECAL}, "knobh1");
    row(S_KN_H2, {"HAND ON THE KNOB Z (CM, + TO YOU)", PANEL_NUMBER, &g_knobHand[2], -30.f, 30.f, 0.5f, nullptr, 0, nullptr, P_HOMECAL}, "knobh2");
    row(S_KN_H3, {"HAND ON THE KNOB PITCH (DEG)", PANEL_NUMBER, &g_knobHand[3], -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_HOMECAL}, "knobh3");
    row(S_KN_H4, {"HAND ON THE KNOB YAW (DEG)", PANEL_NUMBER, &g_knobHand[4], -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_HOMECAL}, "knobh4");
    row(S_KN_H5, {"HAND ON THE KNOB ROLL (DEG)", PANEL_NUMBER, &g_knobHand[5], -180.f, 180.f, 5.f, nullptr, 0, nullptr, P_HOMECAL}, "knobh5");
    row(S_HOME_BACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_HOMECAL, P_CALIB}, nullptr);
    row(S_AR_WWIN1381, {"ADD WEAPON (WINDOW WITH PICTURES)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_WEAPON_WINDOW_DEV1381 */
    row(S_AR_CABINET, {"ADD GUN CABINET", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   // DEV789
    row(S_AR_BENCHTREE, {"ADD BENCH WITH TREE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
    row(S_AR_ADDTBL1376, {"ADD TABLE WITH CHAIRS", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_TABLE_DEV1376 */
    row(S_AR_RACK1383, {"ADD WOODEN GUN RACK (5 GUNS)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_RACK5_DEV1383 */
    row(S_AR_GUNRACK, {"ADD GUN RACK", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
    row(S_AR_ADDDBL1304, {"ADD DOUBLE-BARREL", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_ADD_WEAPON_DEV1304 */
    row(S_AR_ADDREV1304, {"ADD REVOLVER", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);
    row(S_AR_ADDSTK1311, {"ADD DRUM SHOTGUN", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_STRIKER_DEV1311 */
    row(S_AR_ADDWD1324, {"ADD WILDEY MAGNUM", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_WILDEY_DEV1324 */
    row(S_AR_ADDMN1346, {"ADD MOSIN NAGANT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_MOSIN_DEV1346 */
    row(S_AR_ADDGB1371, {"ADD GAME BERETTA", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_GAME_BERETTA_DEV1371 */
    row(S_AR_ADDGD1372, {"ADD GAME DEAGLE", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_GAME_DEAGLE_DEV1372 */
    row(S_AR_ADDGI1373, {"ADD GAME INGRAM", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_GAME_INGRAM_DEV1373 */
    row(S_AR_ADDGC1373, {"ADD GAME COLT", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_GAME_INGRAM_DEV1373 */
    row(S_AR_ADDGS1373, {"ADD GAME SNIPER", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_GAME_INGRAM_DEV1373 */
    row(S_AR_ADDGQ1374, {"ADD GAME PUMP SHOTGUN", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_GAME_PUMP_DEV1374 */
    row(S_AR_ADDGZ1374, {"ADD GAME SAWED-OFF", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_GAME_PUMP_DEV1374 */
    row(S_AR_ADDGY1374, {"ADD GAME M79", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_GAME_PUMP_DEV1374 */
    row(S_AR_ADDGJ1374, {"ADD GAME JACKHAMMER", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_GAME_PUMP_DEV1374 */
    row(S_AR_ADDMB1472, {"ADD MOSSBERG 590A1", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* MPVR_MOSSBERG_DEV1472 */
    row(S_AR_ADDFLINT1304, {"ADD BALL PISTOL", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, nullptr);   /* DEV1175 */
    row(S_AR_ARRANGE, {"ARRANGE WEAPONS (FREEZE WHERE LET GO)", PANEL_TOGGLE, &g_arArrange, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, "ararrange");   /* DEV1182 */
    row(S_AR_RACKLOCK, {"LOCK GUN RACK (OFF = SET THE PLACES)", PANEL_TOGGLE, &g_arRackLock, 0, 0, 0, nullptr, 0, nullptr, P_ARMORY}, "arracklock");   /* DEV1188 */   // DEV1032
    row(S_IT_ENTRY, {"ITEM EDITOR: WEAPONS & AMMO IN THE LEVEL", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_ITEMED}, nullptr);   // DEV780
    row(S_IT_ON, {"EDITING (LET GO = STAYS THERE, SAVED)", PANEL_TOGGLE, &g_itEdit, 0, 0, 0, nullptr, 0, nullptr, P_ITEMED}, nullptr);
    row(S_IT_GROUND, {"AMMO ON THE GROUND: HEIGHT (MM, - DOWN)", PANEL_NUMBER, &g_amGroundMm, -80.f, 40.f, 1.f, nullptr, 0, nullptr, P_ITEMED}, "amgroundmm");   // DEV784
    row(S_IT_SEL, {"ITEM", PANEL_CHOICE, &g_itSel, 0, 0, 0, kItNames, 18, nullptr, P_ITEMED}, nullptr);
    row(S_IT_ADD, {"ADD AT THE RIGHT HAND", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMED}, nullptr);
    row(S_IT_DEL, {"DELETE WHAT THE HAND HOLDS", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMED}, nullptr);
    row(S_IT_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_ITEMED, P_MAIN}, nullptr);
    // MPVR_MPEDITOR_DEV1042: MAX PAYNE EDITOR hub
    row(S_MPE_ENTRY, {"MAX PAYNE EDITOR", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, -1, P_MPE}, nullptr);
    row(S_MPE_STATUS, {g_mpeStatus, PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE}, nullptr);
    row(S_MPE_WIN, {"OPEN EDITOR WINDOW (IN THE GAME)", PANEL_TOGGLE, &g_mpeWin, 0, 0, 0, nullptr, 0, nullptr, P_MPE}, nullptr);   // DEV1043
    row(S_MPE_ENEMIES, {"ENEMIES: ADD / DELETE / WEAPON / AI / WAYPOINTS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE, P_CHARLIST}, nullptr);
    row(S_MPE_ZONES, {"ZONES & KILL RECORDINGS (ENCOUNTERS)", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE, P_ENC}, nullptr);
    row(S_MPE_PROPS, {"PROPS (LEVEL EDITOR)", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE, P_EDITOR}, nullptr);
    row(S_MPE_ITEMS, {"WEAPONS & AMMO IN THE LEVEL", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE, P_ITEMED}, nullptr);
    row(S_MPE_UNDO, {"UNDO (ENEMIES)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE}, nullptr);
    row(S_MPE_REDO, {"REDO (ENEMIES)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE}, nullptr);
    row(S_MPE_SAVE, {"SAVE ENEMIES NOW", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE}, nullptr);
    row(S_MPE_RESTART, {"TEST: RESTART MISSION WITH THE CHANGES", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE}, nullptr);
    row(S_MPE_MISSION, {"MISSION SELECT", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE, P_MISSION_DEV}, nullptr);
    row(S_MPE_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MPE, P_MAIN}, nullptr);
#ifdef MPVR_DEV_PACKAGE
    g_panelItems[S_MPE_ENTRY].page = P_MAIN; g_panelItems[S_MPE_ENTRY].leading = true;   // MPVR_MPEROW_DEV1044: after its row (settings_dev_rows ran before it)
#endif

    for (int hide : {(int)S_CAM_MODEL, (int)S_CAM_ASSIGN, (int)S_CAM_RESTORE, (int)S_CAM_ENTRY}) g_panelItems[hide].page = -1;   // DEV787: the models are chosen in GRAPHIC, the calibration only calibrates
    row(S_SAVES_DEL, {"DELETE ALL SAVES (PRESS TWICE)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, nullptr); g_panelItems[S_SAVES_DEL].leading = true;   // DEV778
    row(S_APPLY_ALL, {"SEND ALL HANDS, FINGERS & CALIBRATION TO THE GAME (SAVE)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, nullptr); g_panelItems[S_APPLY_ALL].leading = true;   // DEV699
    row(S_GLOVES1546, {"HANDS: GLOVES", PANEL_CHOICE, &g_gloves1546, 0, 0, 0, kGloves1546, 5, nullptr, P_MAIN}, "gloves1546"); g_panelItems[S_GLOVES1546].leading = true;   /* MPVR_GLOVES_DEV1546 */
    row(S_RH_ENTRY, {"RIGHT ARM: SHOULDER", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_RHAND}, nullptr); g_panelItems[S_RH_ENTRY].leading = true;   /* MPVR_RIGHT_HAND_DEV1590 */
    row(S_RH_X, {"RIGHT SHOULDER X (CM, + RIGHT, - LEFT)", PANEL_NUMBER, &g_rhMove1590[0], -20.f, 20.f, 0.5f, nullptr, 0, nullptr, P_RHAND}, "rshouldx");
    row(S_RH_Y, {"RIGHT SHOULDER Y (CM, + UP)", PANEL_NUMBER, &g_rhMove1590[1], -20.f, 20.f, 0.5f, nullptr, 0, nullptr, P_RHAND}, "rshouldy");
    row(S_RH_Z, {"RIGHT SHOULDER Z (CM, + FORWARD)", PANEL_NUMBER, &g_rhMove1590[2], -20.f, 20.f, 0.5f, nullptr, 0, nullptr, P_RHAND}, "rshouldz");
    row(S_RH_WX, {"WEAPON IN THE RIGHT HAND X (CM, + RIGHT)", PANEL_NUMBER, &g_rhWeap1590[0], -10.f, 10.f, 0.25f, nullptr, 0, nullptr, P_RHAND}, "rhandwx");
    row(S_RH_WY, {"WEAPON IN THE RIGHT HAND Y (CM, + UP)", PANEL_NUMBER, &g_rhWeap1590[1], -10.f, 10.f, 0.25f, nullptr, 0, nullptr, P_RHAND}, "rhandwy");
    row(S_RH_WZ, {"WEAPON IN THE RIGHT HAND Z (CM, + FORWARD)", PANEL_NUMBER, &g_rhWeap1590[2], -10.f, 10.f, 0.25f, nullptr, 0, nullptr, P_RHAND}, "rhandwz");
    row(S_RH_RESET, {"RESET (EXACT MIRROR OF THE LEFT ARM)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_RHAND}, nullptr);
    row(S_RH_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_RHAND, P_MAIN}, nullptr);
    row(S_GMUZ_ENTRY, {"MUZZLE FLASH IN THE GAME: CALIBRATION", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_GMUZ}, nullptr); g_panelItems[S_GMUZ_ENTRY].leading = true;   /* MPVR_GAME_MUZ_DEV1545 */
    row(S_GMUZ_STATUS, {g_gmuzStatus1545, PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GMUZ}, nullptr);
    row(S_GMUZ_HAND, {"HAND", PANEL_CHOICE, &g_gmuzHand1545, 0, 0, 0, kGmuzHand1545, 2, nullptr, P_GMUZ}, nullptr);
    row(S_GMUZ_X, {"X (CM, + RIGHT)", PANEL_NUMBER, &g_gmuzEd1545[0], -30.f, 30.f, 0.25f, nullptr, 0, nullptr, P_GMUZ}, nullptr);
    row(S_GMUZ_Y, {"Y (CM, + UP)", PANEL_NUMBER, &g_gmuzEd1545[1], -30.f, 30.f, 0.25f, nullptr, 0, nullptr, P_GMUZ}, nullptr);
    row(S_GMUZ_Z, {"Z (CM, + FORWARD ALONG THE BARREL)", PANEL_NUMBER, &g_gmuzEd1545[2], -40.f, 40.f, 0.25f, nullptr, 0, nullptr, P_GMUZ}, nullptr);
    row(S_GMUZ_SHOW, {"SHOW THE POINT (A STILL FLASH)", PANEL_CHOICE, &g_gmuzShow1545, 0, 0, 0, kGmuzShow1545, 2, nullptr, P_GMUZ}, nullptr);
    { extern float g_redDot1204; row(S_REDDOT1204, {"RED DOT (AIM)", PANEL_TOGGLE, &g_redDot1204, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, "reddot1204"); g_panelItems[S_REDDOT1204].page = -1; }   /* MPVR_RED_DOT_1204: only on the settings board */
    { extern float g_loco1120; row(S_LOCO1120, {"LOCOMOTION (STICK)", PANEL_TOGGLE, &g_loco1120, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, "loco1120"); g_panelItems[S_LOCO1120].page = -1; }   /* MPVR_LOCO_OFF_1120: only on the settings board */
    row(S_WHB1141, {"WRIST HUD", PANEL_CHOICE, &g_wristHudMode, 0, 0, 0, kWristModeNames, 3, nullptr, P_MAIN}, nullptr); g_panelItems[S_WHB1141].page = -1;   /* MPVR_WRIST_BOARD_1141: the same value as VR menu HUD MODE (saved there) */
    { extern float g_whPlace1140; static const char* const kOf1141[2] = {"OFF", "ON"}; row(S_WHP1141, {"PLACE WRIST HUD", PANEL_CHOICE, &g_whPlace1140, 0, 0, 0, kOf1141, 2, nullptr, P_MAIN}, nullptr); g_panelItems[S_WHP1141].page = -1; }
    { extern float g_gunSpin1146; row(S_SPIN1146, {"GUN SPIN", PANEL_TOGGLE, &g_gunSpin1146, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, "gunspin1146"); g_panelItems[S_SPIN1146].page = -1; }   /* MPVR_GUN_SPIN_OFF_1146 */
    { extern float g_gripToggle1160; row(S_GRIP1160, {"WEAPON GRIP", PANEL_TOGGLE, &g_gripToggle1160, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, "griptoggle1160"); g_panelItems[S_GRIP1160].page = -1; }   /* MPVR_GRIP_TOGGLE_1160 */
    { extern float g_weaponPull1161; static const char* kPullN[4] = {"OFF", "20 CM", "40 CM", "60 CM"}; static float kPullV[4] = {0.f, 0.2f, 0.4f, 0.6f}; row(S_PULL1161, {"WEAPON PULL (GRIP)", PANEL_CHOICE, &g_weaponPull1161, 0, 0, 0, kPullN, 4, kPullV, P_MAIN}, "weaponpull1161"); g_panelItems[S_PULL1161].page = -1; }   /* MPVR_WEAPON_PULL_1161 */
    { extern float g_ragdoll1599; row(S_RAGDOLL1599, {"ENEMY RAGDOLL", PANEL_TOGGLE, &g_ragdoll1599, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, "ragdoll1599"); }
    { static const char* kPhN[2] = {"HAVELISPHYSIC", "JOLT"}; static float kPhV[2] = {0.f, 1.f}; row(S_PHYS1312, {"ITEM PHYSICS (MAGAZINES, WEAPONS, ITEMS)", PANEL_CHOICE, &g_physJolt1312, 0, 0, 0, kPhN, 2, kPhV, P_MAIN}, "physjolt1312"); }   /* MPVR_PHYS_SWITCH_1312 */
    { extern float g_gore1183; row(S_GORE1183, {"GORE: BLOOD, TORN LIMBS (WITH THE RAGDOLL)", PANEL_TOGGLE, &g_gore1183, 0, 0, 0, nullptr, 0, nullptr, P_MAIN}, "gore1183"); }   /* MPVR_GORE_1183 */
    { extern float g_melee1202; static const char* kMelN[3] = {"OFF", "ON", "ON + FALLS"}; static float kMelV[3] = {0.f, 1.f, 2.f}; row(S_MELEE1202, {"MELEE: FISTS, BUTT, BAT (WITH THE RAGDOLL)", PANEL_CHOICE, &g_melee1202, 0, 0, 0, kMelN, 3, kMelV, P_MAIN}, "melee1202"); }   /* MPVR_MELEE_1202 */   /* MPVR_RAGDOLL_DEV1599 */
    { extern float g_ragTune1601[6]; static constexpr int P_RAG1601 = 91; auto num = [&](int id, const char* n, int i, float lo, float hi, float st, const char* key) { row(id, {n, PANEL_NUMBER, &g_ragTune1601[i], lo, hi, st, nullptr, 0, nullptr, P_RAG1601}, key); };   /* MPVR_RAGDOLL_TUNE_DEV1601 */
        row(S_RG_ENTRY, {"ENEMY RAGDOLL: TUNING", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_MAIN, P_RAG1601}, nullptr);
        num(S_RG_FORCE, "HIT FORCE (%)", 0, 0.f, 300.f, 10.f, "ragforce"); num(S_RG_MUSCLE, "MUSCLES AFTER DEATH (%, 0 = LIMP AT ONCE)", 1, 0.f, 300.f, 10.f, "ragmuscle"); num(S_RG_STIFF, "JOINT STIFFNESS (%)", 2, 0.f, 400.f, 10.f, "ragstiff");
        num(S_RG_FRIC, "FRICTION ON THE FLOOR (%)", 3, 0.f, 200.f, 10.f, "ragfric"); num(S_RG_GRAV, "FALL SPEED (%)", 4, 50.f, 200.f, 5.f, "raggrav"); num(S_RG_HEIGHT, "BODY HEIGHT OVER THE FLOOR (CM)", 5, -15.f, 15.f, 0.5f, "ragheight");
        row(S_RG_REPLAY, {"LAST DEATH ONCE MORE (WITH THESE VALUES)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_RAG1601}, nullptr); row(S_RG_RESET, {"RESET THE TUNING", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_RAG1601}, nullptr);
        row(S_RG_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_RAG1601, P_MAIN}, nullptr); }
    row(S_TVKC1352, {"KILLCAM ON THE TV (HOUSE)", PANEL_TOGGLE, &g_tvKillcam1352, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "tvkillcam1352");   /* MPVR_TV_IDLE_1352 */
    row(S_KILLCAM1594, {"KILLCAM RECORDING", PANEL_TOGGLE, &g_killcam1594, 0, 0, 0, nullptr, 0, nullptr, P_GRAPHIC}, "killcamrec"); row(S_OUTFIT1594, {"MAX'S OUTFIT (THE HOUSE AND THE GAME)", PANEL_CHOICE, &g_outfit1594, 0, 0, 0, kOutfit1594, 3, nullptr, P_BODY}, "outfit1594");   /* MPVR_OUTFITS_DEV1594 */
    row(S_GMUZ_RECOIL1592, {"GUN RECOIL IN THE GAME: ALL WEAPONS (%, 0 = OFF)", PANEL_NUMBER, &g_gunRecoil1592, 0.f, 150.f, 10.f, nullptr, 0, nullptr, P_GMUZ}, "gunrecoil1592");
    row(S_GMUZ_RESET, {"RESET (THIS WEAPON, THIS HAND)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GMUZ}, nullptr);
    row(S_GMUZ_BACK, {"BACK TO VR MENU", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_GMUZ, P_MAIN}, nullptr);
    menu_empty1345();
    menu_tree();   // DEV673
    for (int i : {(int)S_REM_FL0, (int)S_REM_FL1, (int)S_REM_FL2, (int)S_REM_FL3, (int)S_REM_FL4, (int)S_REM_FL5, (int)S_REM_FL6, (int)S_REM_FL7, (int)S_REM_FL8}) g_panelItems[i].page = -1;   /* MPVR_GAME_FLASH_DEV1499: no flat flash styles */
    for (int pg : {(int)P_MAIN, (int)P_CALIB}) { char b[640]; int n = 0, o = snprintf(b, sizeof b, ""); for (int i = 0; i < S_COUNT; i++) if (g_panelItems[i].page == pg && g_panelItems[i].label && o < 560) { n++; o += snprintf(b + o, sizeof b - o, " [%.24s]", g_panelItems[i].label); } LOG("MPVR_MENU_DEV700: page %d: %d rows:%s", pg, n, b); }
    if (g_classic936) {   /* DEV940: CLASSIC: its own file; hidden folders and rows */
        char a[600], b[600]; snprintf(a, sizeof a, "%s/mpvr_settings.txt", g_root); snprintf(b, sizeof b, "%s/mpvr_settings_classic.txt", g_root);
        if (FILE* t940 = fopen(b, "rb")) fclose(t940); else if (FILE* fi = fopen(a, "rb")) { if (FILE* fo = fopen(b, "wb")) { char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof buf, fi)) > 0) fwrite(buf, 1, n, fo); fclose(fo); LOG("MPVR_CLASSIC_MENU_DEV940: classic settings start as a copy of the nightmare ones"); } fclose(fi); }
        for (int i : {(int)S_CAT_MODS, (int)S_N_DEV, (int)S_SAVES_DEL, (int)S_N_G_MENU, (int)S_N_G_FX, (int)S_REM_DEAGLE, (int)S_REM_BERETTA, (int)S_REM_SAWED, (int)S_REM_JACK, (int)S_REM_UZI, (int)S_REM_SNIPER, (int)S_REM_COLT, (int)S_REM_M79,
                      (int)S_REM_FL0, (int)S_REM_FL1, (int)S_REM_FL2, (int)S_REM_FL3, (int)S_REM_FL4, (int)S_REM_FL5, (int)S_REM_FL6, (int)S_REM_FL7, (int)S_REM_FL8, (int)S_CAM_ENTRY,
                      (int)S_AM_GFX0, (int)S_AM_GFX1, (int)S_AM_GFX2, (int)S_AM_GFX3, (int)S_AM_GFX4, (int)S_AM_GFX5, (int)S_AM_GFX6, (int)S_AM_GFX7, (int)S_AM_GFX8}) g_panelItems[i].page = -1;
        for (int i : {(int)S_GREN_HD, (int)S_PAIN_HD, (int)S_MOLOTOV_HD}) g_panelItems[i].page = -1;   /* DEV941 */
        for (int i : {(int)S_N_ITEM_DM, (int)S_N_ITEM_AM, (int)S_HOME_ENTRY, (int)S_IT_ENTRY, (int)S_CAL_ARMORY}) g_panelItems[i].page = -1;   /* DEV943: Nightmare-only rows */
        g_panelItems[S_REM_MODEL].page = P_GRAPHIC; mbarm_load1279();
        for (int i : {(int)S_CAL_ENTRY, (int)S_CAT_GRAPHIC, (int)S_CAT_CONTROLS, (int)S_CAT_LANGUAGE}) g_panelItems[i].page = P_MAIN; g_panelItems[S_CAL_ENTRY].leading = true; g_panelItems[S_CAL_ENTRY].label = "CALIBRATION: MAX BODY, HANDS, FINGERS, WEAPONS";   /* MPVR_CLASSIC_MENU_1344 */
        g_panelItems[S_CE_ENTRY].page = g_panelItems[S_EN_ENTRY].page = -1;
        { static float hv[2] = {1.f, 2.f}; static const char* const hn4[2] = {"FPS ARMS", "MAX BODY"}; PanelItem& h = g_panelItems[S_BODY_HANDS]; h.label = "HANDS MODEL"; h.names = hn4; h.nnames = 2; h.choiceValues = hv; h.page = P_CALIB; h.leading = true; }
        for (int i : {(int)S_RAGDOLL1599, (int)S_GORE1183, (int)S_SPIN1146, (int)S_PULL1161, (int)S_KILLCAM1594, (int)S_TVKC1352, (int)S_OUTFIT1594, (int)S_FIREMENU1296, (int)S_PHYS1312, (int)S_APPLY_ALL, (int)S_MOD_MANUALREL, (int)S_MOD_AUTOAMMO}) g_panelItems[i].page = -1;   /* MPVR_CLASSIC_EXP_1348: the house's and NIGHTMARE's rows */ g_panelItems[S_GLOVES1546].page = P_CALIB; g_panelItems[S_N_B_MAX].page = P_CALIB; g_panelItems[S_N_B_MAX].leading = true; g_panelItems[S_NB_MAX].target = P_CALIB;
        g_panelItems[S_FED_ON].page = g_panelItems[S_FED_GRIP].page = g_panelItems[S_FED_HAND].page = P_CALIB; g_panelItems[S_FED_ON].leading = g_panelItems[S_FED_GRIP].leading = g_panelItems[S_FED_HAND].leading = true; g_panelItems[S_FED_ON].label = "FINGER CALIBRATION (HOLD THE WEAPON OR ITEM)"; g_panelItems[S_FED_HAND].label = "FINGER CALIBRATION: HAND"; g_panelItems[S_FED_GRIP].label = "FINGER CALIBRATION: GRIP";
        g_panelItems[S_RH_ENTRY].page = P_CALIB; g_panelItems[S_RH_BACK].target = P_CALIB; g_panelItems[S_GMUZ_ENTRY].page = P_CALIB; g_panelItems[S_GMUZ_BACK].target = P_CALIB;
        { auto r4 = [](int i, const PanelItem& it) { g_panelItems[i] = it; kSettingKeys[i] = nullptr; };
          r4(S_C44_ARMS, {"ARM CALIBRATION: SHOULDERS, ELBOWS, WRISTS, PALMS", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB, P_C44_ARMS}); g_panelItems[S_C44_ARMS].leading = true;
          r4(S_C44_CALH, {"MEASURE MY HEIGHT (STAND STRAIGHT FOR 3 S)", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_B_MAX}); r4(S_C44_MBR, {"RESET MAX BODY CALIBRATION", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_B_MAX});
          r4(S_C44_HSBH, {"HOLSTERS BY HAND (GRIP ONE, MOVE IT; THEN TURN THIS OFF)", PANEL_TOGGLE, &g_hsAdj1503, 0, 0, 0, nullptr, 0, nullptr, P_CALIB}); r4(S_C44_HSR, {"HOLSTERS: RESET THE PLACES", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB});
          r4(S_C44_WHUD, {"PLACE WRIST HUD (OTHER HAND'S GRIP; THEN TURN THIS OFF)", PANEL_TOGGLE, &g_whPlace1140, 0, 0, 0, nullptr, 0, nullptr, P_CALIB});
          static const char* const pn[6] = {"PROFILE 1: SAVE ALL CALIBRATION", "PROFILE 1: LOAD", "PROFILE 2: SAVE ALL CALIBRATION", "PROFILE 2: LOAD", "PROFILE 3: SAVE ALL CALIBRATION", "PROFILE 3: LOAD"}; for (int k = 0; k < 6; k++) r4(S_C44_PS1 + k, {pn[k], PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_CALIB});
          static const char* const an[13] = {"SHOULDER UP / DOWN", "SHOULDER LEFT / RIGHT", "SHOULDER FORWARD / BACK", "ELBOW UP / DOWN", "ELBOW LEFT / RIGHT", "ELBOW FORWARD / BACK", "WRIST UP / DOWN", "WRIST LEFT / RIGHT", "ARM TURN", "ARM TWIST", "PALM UP / DOWN", "PALM LEFT / RIGHT", "PALM TURN", }; static char al[26][64]; for (int k = 0; k < 26; k++) { const int s = k & 1, r = k >> 1; const bool dg = r == 8 || r == 9 || r == 12; snprintf(al[k], 64, "%s ARM: %s (%s)", s ? "RIGHT" : "LEFT", an[r], dg ? "DEG" : "CM"); r4(S_C44_ARM0 + k, {al[k], PANEL_NUMBER, &g_mbArm1279[s][r], dg ? -90.f : -30.f, dg ? 90.f : 30.f, dg ? 2.f : 1.f, nullptr, 0, nullptr, P_C44_ARMS}); }
          r4(S_C44_RL, {"LEFT ARM: RESET", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_C44_ARMS}); r4(S_C44_RR, {"RIGHT ARM: RESET", PANEL_ACTION, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_C44_ARMS}); r4(S_C44_ABACK, {"BACK", PANEL_SUBMENU, nullptr, 0, 0, 0, nullptr, 0, nullptr, P_C44_ARMS, P_CALIB}); }
        g_panelItems[S_MENUSTYLE].page = P_GRAPHIC; g_mainMenuStyle = 0.f; kSettingKeys[S_MENUSTYLE] = "classicmenustyle";   /* DEV1006: the classic menu or the city, at once, its own setting */
        { PanelItem& it = g_panelItems[S_REM_MODEL]; it.label = "HD MODELS (ALL: WEAPONS, GRENADE, PAINKILLERS, MOLOTOV)"; it.kind = PANEL_TOGGLE; it.value = &g_clHd940; it.names = nullptr; it.nnames = 0; kSettingKeys[S_REM_MODEL] = "classichd"; }
    }
    g_panelItems[S_TEST_MENU].page = -1;   /* DEV940: WEAPON TEST removed */
    { int e45 = 0; for (int i = 0; i < S_COUNT; i++) if (!g_panelItems[i].label) { g_panelItems[i].label = ""; g_panelItems[i].page = -1; g_panelItems[i].kind = PANEL_ACTION; g_panelItems[i].value = nullptr; kSettingKeys[i] = nullptr; e45++; } LOG("MPVR_MENU_ROWS_1345: %d unused rows hidden", e45); }
    OptionsConfig cfg = {"MAX PAYNE VR  OPTIONS", g_panelItems, kSettingKeys, S_COUNT, S_RESET, S_CLOSE, settings_on_change, settings_on_open, g_classic936 ? "mpvr_settings_classic.txt" : "mpvr_settings.txt", settings_on_saved};
    holster_migrate_positions(); // preserve custom positions; backup before old-default-only upgrade
    bool perfChosen = false;   // DEV576: read before the options write the file
    { char pp[600]; snprintf(pp, sizeof pp, "%s/mpvr_settings.txt", g_root); if (FILE* pf = fopen(pp, "r")) { char pl[256]; while (fgets(pl, sizeof pl, pf)) if (!strncmp(pl, "perfmode=", 9)) perfChosen = true; fclose(pf); } }
    bool q2lChosen1403 = false; { char pp[600]; snprintf(pp, sizeof pp, "%s/mpvr_settings.txt", g_root); if (FILE* pf = fopen(pp, "r")) { char pl[256]; while (fgets(pl, sizeof pl, pf)) if (!strncmp(pl, "q2litelying=", 12)) q2lChosen1403 = true; fclose(pf); } }   /* MPVR_Q2_LITE_SET_DEV1403 */
    if (g_classic936) for (int k = 0; k < 9; k++) g_clFlash940[k] = 0.f;
    { extern bool g_panelStyle1349; g_panelStyle1349 = g_classic936; LOG("MPVR_CLASSIC_MENU_1349: the VR menu style: %s", g_classic936 ? "night city (CLASSIC)" : "standard"); }
    options_start(cfg); g_settingsUp1034 = true;   /* DEV1034 */
    if (g_classic936) { for (int k = 0; k < 9; k++) g_clFlash940[k] = g_repFlash[k]; { char m48[640]; snprintf(m48, sizeof m48, "%s/mpvr_classic1344/exp1348.done", g_root); if (FILE* f48 = fopen(m48, "r")) fclose(f48); else { g_clHd940 = 0.f; if (FILE* w48 = fopen(m48, "w")) { fputs("1", w48); fclose(w48); } LOG("MPVR_CLASSIC_EXP_1348: once: the original weapon models"); } } { char m50[640]; snprintf(m50, sizeof m50, "%s/mpvr_classic1344/sep1350.done", g_root); if (FILE* f50 = fopen(m50, "r")) fclose(f50); else { g_infBT = 0.f; if (FILE* w50 = fopen(m50, "w")) { fputs("1", w50); fclose(w50); } LOG("MPVR_CLASSIC_SEPARATE_1350: once: INFINITE BULLET TIME (copied from NIGHTMARE) off"); } } classic940_force(); classic940_hd(); options_save_now(); char b44[900]; int n44 = 0, o44 = 0; for (int i = 0; i < S_COUNT; i++) if (g_panelItems[i].page == P_CALIB && g_panelItems[i].label) { n44++; if (o44 < 800) o44 += snprintf(b44 + o44, sizeof b44 - o44, " [%.20s]", g_panelItems[i].label); } LOG("MPVR_CLASSIC_MENU_1344: hands model %.0f, outfit %.0f, gloves %.0f, HD models %.0f; CALIBRATION: %d rows:%s", g_handsModel, g_outfit1594, g_gloves1546, g_clHd940, n44, b44); }   /* DEV940: the HD flashes are the saved ones */
    if (!perfChosen) { int qw = 0, qh = 0; host_recommended_eye_size(&qw, &qh); if (qw > 0 && qw < 1480) { g_perfMode = 1.f; perf_preset(); options_save_now(); LOG("MPVR_PERF_DEV576: a Quest 2 (%d wide): the smooth preset", qw); } }
    if (!q2lChosen1403) { q2l_preset1403(g_perfMode > 0.5f); options_save_now(); }
    { char mk[600]; snprintf(mk, sizeof mk, "%s/mpvr_q3lite1404.done", g_root); FILE* mf = fopen(mk, "r"); if (mf) fclose(mf); else { if (g_q2lLying1403 < 0.5f) { g_q2lLying1403 = 1.f; options_save_now(); LOG("MPVR_Q3_LITE_DEV1404: LIGHT WEAPONS NOT IN HAND turned ON once (the new default, Quest 3 too)"); } if (FILE* w = fopen(mk, "w")) { fputs("1", w); fclose(w); } } }   /* MPVR_Q3_LITE_DEV1404 */   /* MPVR_Q2_LITE_SET_DEV1403: first start with these rows: from the PERFORMANCE MODE */
    { char mk[600]; snprintf(mk, sizeof mk, "%s/mpvr_lite_held1486.done", g_root); FILE* mf = fopen(mk, "r"); if (mf) fclose(mf); else { g_q2lLying1403 = 1.f; for (int k = 0; k < 6; k++) g_q2lHeld1403[k] = 1.f; options_save_now(); mf = fopen(mk, "w"); if (mf) { fputs("1", mf); fclose(mf); } LOG("MPVR_LITE_HELD_DEV1486: the light weapons IN HAND and in the holster turned ON once (the new default, both headsets)"); } }
    { char mk[600]; snprintf(mk, sizeof mk, "%s/mpvr_molflame1486.done", g_root); FILE* mf = fopen(mk, "r"); if (mf) fclose(mf); else { g_molFlame[0] = -0.006f; g_molFlame[1] = 0.127f; g_molFlame[2] = 0.f; options_save_now(); mf = fopen(mk, "w"); if (mf) { fputs("1", mf); fclose(mf); } LOG("MPVR_AM_GLB_DEV1486: the Molotov flame point moved once onto the new model's rag (-0.006 0.127 0)"); } }
    LOG("MPVR_Q2_LITE_SET_DEV1403: light weapons not in hand %s; in hand: Wildey %s, flintlock %s, double barrel %s, drum shotgun %s, pump %s, Anton %s%s", g_q2lLying1403 > 0.5f ? "ON" : "off", g_q2lHeld1403[0] > 0.5f ? "ON" : "off", g_q2lHeld1403[1] > 0.5f ? "ON" : "off", g_q2lHeld1403[2] > 0.5f ? "ON" : "off", g_q2lHeld1403[3] > 0.5f ? "ON" : "off", g_q2lHeld1403[4] > 0.5f ? "ON" : "off", g_q2lHeld1403[5] > 0.5f ? "ON" : "off", q2lChosen1403 ? "" : " (first start: from the PERFORMANCE MODE)");
    if (g_perfMode > 0.5f && (int)(g_resolution + 0.5f) == 3) { g_resolution = 5.f; options_save_now(); LOG("MPVR_Q2_RES_DEV1401: the Quest 2 preset moves from SQUARE to QUEST 2 SMOOTH (80 %%), saved"); }
    if (g_renderScale1479 < 0.5f) { const int r = (int)(g_resolution + 0.5f); g_renderPct1481 = r == 5 ? 80.f : r == 3 ? 100.f : 138.f; g_renderScale1479 = 1.f; options_save_now(); LOG("MPVR_GAME_RES_SLIDER_DEV1484: the old resolution %d moved to the slider: %d %%", r, (int)g_renderPct1481); }
    if (g_housePct1485 < 50.f) { g_housePct1485 = g_renderPct1481; options_save_now(); LOG("MPVR_HOUSE_RES_DEV1485: house resolution starts as the game: %d %%", (int)g_housePct1485); }
    gfx_host_apply1483(); LOG("MPVR_GFX_EXTRA_DEV1483: loaded: MSAA %d, refresh %d Hz, sharpening %d, readout %d", (int)(g_msaaSet1483 + 0.5f), g_refreshGame1483, g_hostSharpen1483, (int)(g_perfHud1483 + 0.5f));
    g_hostFoveation = (int)(g_foveation + 0.5f);
    menu_extensions::scope_defaults();   // MPVR_SCOPE_DEFAULT_09556
    subtitles_apply_language();   // MPVR_LOC_DEV31: the saved SUBTITLE LANGUAGE (subtitles_init loaded the default)
    holster_lists(false);   // no level yet: every weapon not taken by another holster
    music_menu_sync();   // MPVR_MUSIC_DEV19: the saved track index is clamped to the list; nothing plays until L3 is pressed
    saved_hd = hd_textures::requested;
    saved_ws = weapon_sounds::requested;
    saved_cz = g_czechSubtitles;
    saved_comic = comic_textures::requested;
    saved_menu_language=menu_i18n::requested;
    comic_textures::start();
    hd_textures::start();
    // DEV575: mod_bundle::extract moved to the start of settings_init
    { void mpvr_pclang_apply_auto(); mpvr_pclang_apply_auto(); }   // MPVR_PCLANG_DEV1441: a pack converted at this start = GAME LANGUAGE
    weapon_sounds::start();   // before the game initialises its audio; NEW points the weapon entries at our bank
    if (!g_classic936) { char mk[700]; snprintf(mk, sizeof mk, "%s/mpvr_gore_on1231.done", g_root);   /* MPVR_GORE_ON_1231: once: ragdoll and gore ON */
        if (FILE* t = fopen(mk, "r")) fclose(t); else { extern float g_ragdoll1599, g_gore1183; const float r0 = g_ragdoll1599, g0 = g_gore1183; g_ragdoll1599 = 1.f; g_gore1183 = 1.f; void options_save_now(); options_save_now();
            if (FILE* t2 = fopen(mk, "w")) { fputs("1\n", t2); fclose(t2); } LOG("MPVR_GORE_ON_1231: ragdoll %g -> 1, gore %g -> 1 (once, saved)", (double)r0, (double)g0); } }
    apply_settings();
    LOG("settings: view=%g snap=%g vignette=%g hud=%g/%g follow=%g scale=%g", (double)g_firstPerson, (double)g_snapDeg,
        (double)g_vignette, (double)g_hudDist, (double)g_hudWidth, (double)g_hudFollow, (double)g_worldScale);
}

void panel_poll() {
    {   // MPVR_DEVMENU_0900: 10 separate R3 presses within 8 s while VR OPTIONS is open show / hide the developer rows
        static bool prev = true;
        static int count;
        static double t0;
        HostInput in; host_get_input(&in);
        const bool r3 = (in.buttons & 0x20) != 0;
        if (!g_panelOpen) count = 0;   // closing the menu drops an unfinished sequence
        else if (r3 && !prev) {
            const double t = now_s();
            if (count == 0 || t - t0 > 8.0) { count = 0; t0 = t; }
            if (++count >= 10) { count = 0; menu_extensions::set_dev_visible(!g_devMenuVisible); }
        }
        prev = r3;
    }
    options_poll();
    menu_extensions::poll();
    if (g_startPressFrames > 0) g_startPressFrames--;
}
/* DEV1034: the arm rows keep one set for MAX BODY and one for the other hands */
void settings_armsets_tick() {
    static bool ready; if (!g_settingsUp1034) return; float* const v[] = {&g_armCal[0], &g_armCal[1], &g_armCal[2], &g_armCal[3], &g_armCal[4], &g_armCal[5], &g_armShoulder[0], &g_armShoulder[1], &g_armShoulder[2], &g_armCurl, &g_armShow}; constexpr int N = 11;
    static float set[2][N]; static bool have[2]; static int mode, wait; const int m = g_handsModel > 1.5f ? 1 : 0; char p[600]; snprintf(p, sizeof p, "%s/%s", g_root, "mpvr_armsets.txt"   /* MPVR_CLASSIC_CAL_1344: its own folder in CLASSIC */);
    auto take = [&](int k) { for (int i = 0; i < N; i++) set[k][i] = *v[i]; have[k] = true; }; auto put = [&](int k) { for (int i = 0; i < N; i++) *v[i] = set[k][i]; };
    if (!ready) { ready = true; mode = m; if (FILE* f = fopen(p, "r")) { int k; float t[N]; while (fscanf(f, "%d", &k) == 1) { int i = 0; for (; i < N; i++) if (fscanf(f, "%f", &t[i]) != 1) break; if (i < N) break; if (k >= 0 && k < 2) { memcpy(set[k], t, sizeof t); have[k] = true; } } fclose(f); } if (have[m]) put(m); else take(m); if (!have[1 - m]) { memcpy(set[1 - m], set[m], sizeof set[m]); have[1 - m] = true; } wait = 1; LOG("MPVR_MAXBODY_DEV1034: arm sets ready, set %d", m); }
    else if (m != mode) { take(mode); put(m); mode = m; wait = 1; LOG("MPVR_MAXBODY_DEV1034: arm set %d", m); }
    else { for (int i = 0; i < N; i++) if (set[m][i] != *v[i]) { take(m); wait = 60; break; } }
    if (wait > 0 && --wait == 0) if (FILE* f = fopen(p, "w")) { for (int k = 0; k < 2; k++) { fprintf(f, "%d", k); for (int i = 0; i < N; i++) fprintf(f, " %g", set[k][i]); fprintf(f, "\n"); } fclose(f); }
}
/* DEV1007: the VR BODY values for the choice, which runs before settings_init */
void settings_peek_body() { static const struct { const char* k; float* v; } t[] = {{"bodyhands", &g_handsModel}, {"armshow", &g_armShow}, {"armx", &g_armCal[0]}, {"army", &g_armCal[1]}, {"armz", &g_armCal[2]}, {"armpitch", &g_armCal[3]}, {"armyaw", &g_armCal[4]}, {"armroll", &g_armCal[5]}, {"armshw", &g_armShoulder[0]}, {"armshh", &g_armShoulder[1]}, {"armshb", &g_armShoulder[2]}, {"armcurl", &g_armCurl}, {"fedauto", &g_fedAuto}, {"bodycoat", &g_bodyCoat}, {"coatbody", &g_coatBody}, {"coatback", &g_coatBack}, {"coatup", &g_coatUp}, {"coatshw", &g_coatShW}, {"coatthick", &g_coatThick}, {"coattop", &g_coatTop}, {"sleevex", &g_sleeveOff[0]}, {"sleevey", &g_sleeveOff[1]}, {"sleevewx", &g_sleeveOffW[0]}, {"sleevewy", &g_sleeveOffW[1]}, {"watchfps", &g_watchFps}, {"watchx", &g_watchOff[0]}, {"watchy", &g_watchOff[1]}, {"watchz", &g_watchOff[2]}, {"forethick", &g_foreThick}, {"forelen", &g_foreLen}, {"fingthick", &g_fingThick}, {"finglen", &g_fingLen}, {"fanimg", &g_fanimGrip}, {"fanimf", &g_fanimFore}, {"handvisibility", &g_handVisibility}, {"remtex", &g_remTexQ}}; char p[640], l[256]; snprintf(p, sizeof p, "%s/mpvr_settings.txt", g_root); FILE* f = fopen(p, "r"); if (!f) return; int n = 0; while (fgets(l, sizeof l, f)) { char* e = strchr(l, '='); if (!e) continue; *e = 0; for (const auto& r : t) if (!strcmp(r.k, l)) { *r.v = (float)atof(e + 1); n++; break; } } fclose(f); LOG("MPVR_CITY_DEV1007: %d body values read for the choice", n); }

/* MPVR_GFX_PANEL_DEV1353: the house's GRAPHICS sign (armory.h type 48): a row's value and one press (the VR menu's own change + save) */
void options_save_now();
static const int kGpItem1353[11] = {S_PERF_MODE, S_RESOLUTION, S_REM_TEX, S_HD, S_FOVEATION, S_HOUSE_TEX, S_RENDER_SCALE1479, S_MSAA1483, S_REFRESH1483, S_SHARPEN1483, S_PERFHUD1483}, kGpN1353[11] = {2, 6, 4, 2, 4, 4, 2, 3, 4, 4, 2};   /* MPVR_RENDER_SCALE_BOARD_DEV1480: + row 7 */
static int kc_val1594() { return g_killcam1594 < 0.5f ? 0 : g_recFps > 45.f ? 3 : g_recFps > 27.f ? 2 : 1; }
static const char* kc_set1594(int v) { static const float f[4] = {0.f, 24.f, 30.f, 60.f}; static char b[96]; if (v < 0 || v > 3) return ""; if (v == kc_val1594()) return "ALREADY SET"; g_killcam1594 = v ? 1.f : 0.f; if (v) g_recFps = f[v]; options_save_now(); snprintf(b, sizeof b, v ? "KILLCAM RECORDING: %.0f FPS" : "KILLCAM RECORDING: OFF", f[v]); LOG("MPVR_KILLCAM_SET_DEV1594: %s (saved)", b); return b; }
void outfit_wear1594(int k) { g_outfit1594 = k ? 1.f : 0.f; if (g_handsModel < 1.5f) { g_handsModel = 2.f; settings_on_change(S_BODY_HANDS); LOG("MPVR_OUTFITS_DEV1594: HANDS MODEL -> MAX BODY, to see the outfit"); } options_save_now(); }
static const char* dyn_set1189(int v) { static char b[96]; if (v < 0 || v > 3) return ""; if (v == (int)(g_dynRes1189 + 0.5f)) return "ALREADY SET"; g_dynRes1189 = (float)v; options_save_now(); snprintf(b, sizeof b, "DYNAMIC RESOLUTION: %s", kDynNames1189[v]); LOG("MPVR_DYNRES_1189: the settings board: %s (saved)", kDynNames1189[v]); return b; }   /* MPVR_DYNRES_1189 */
static const char* tvkc_set1352(int v) { if (v < 0 || v > 1) return ""; if (v == (g_tvKillcam1352 > 0.5f)) return "ALREADY SET"; g_tvKillcam1352 = (float)v; options_save_now(); LOG("MPVR_TV_IDLE_1352: the settings board: KILLCAM ON THE TV: %s (saved)", v ? "ON" : "OFF"); return v ? "KILLCAM ON THE TV: ON" : "KILLCAM ON THE TV: OFF"; }
int gfx_panel_val1353(int r) { if (r == 13) return g_tvKillcam1352 > 0.5f ? 1 : 0; if (r == 12) return (int)(g_dynRes1189 + 0.5f); if (r == 11) return kc_val1594(); if (r < 0 || r > 10) return 0; const float* p = g_panelItems[kGpItem1353[r]].value; const int v = p ? (int)(*p + 0.5f) : 0; return v < 0 ? 0 : v >= kGpN1353[r] ? kGpN1353[r] - 1 : v; }
const char* gfx_panel_press1353(int r) { if (r == 13) return tvkc_set1352(g_tvKillcam1352 > 0.5f ? 0 : 1); if (r == 12) return dyn_set1189(((int)(g_dynRes1189 + 0.5f) + 1) % 4); if (r == 11) return kc_set1594((kc_val1594() + 1) % 4); if (r < 0 || r > 10) return ""; float* p = g_panelItems[kGpItem1353[r]].value; if (!p) return "";
    *p = (float)((gfx_panel_val1353(r) + 1) % kGpN1353[r]); settings_on_change(kGpItem1353[r]); options_save_now();
    static const char* const nm[11] = {"HEADSET PRESET", "GAME RESOLUTION", "WEAPON / MODEL TEXTURES", "4K GAME TEXTURES (NEXUS)", "FOVEATION", "MAIN MENU HOUSE TEXTURES", "RENDER SCALE", "ANTIALIASING MSAA", "GAME REFRESH RATE", "SHARPENING", "PERFORMANCE READOUT"};
    static const char* const op[11][9] = {{"QUEST 3", "QUEST 2"}, {"1080P", "1440P", "1800P", "SQUARE", "SQUARE SHARP"}, {"LOW", "MEDIUM", "HIGH", "ULTRA"}, {"OFF", "ON"}, {"OFF", "LOW", "MEDIUM", "HIGH"}, {"LOW", "MEDIUM", "HIGH", "ULTRA"}, {"AUTO", "CUSTOM"}, {"OFF", "2X", "4X"}, {"72 HZ", "80 HZ", "90 HZ", "120 HZ"}, {"OFF", "SHARPEN", "SHARPEN+", "SMOOTH"}, {"OFF", "ON"}};
    static char b[128]; snprintf(b, sizeof b, "%s: %s%s", nm[r], op[r][gfx_panel_val1353(r)], r == 1 || r == 3 || r == 6 || r == 7 ? " (AFTER A RESTART)" : r == 0 ? " (RESOLUTION AFTER A RESTART)" : ""); return b; }

const char* gfx_panel_set1354(int r, int v) { if (r == 13) return tvkc_set1352(v); if (r == 12) return dyn_set1189(v); if (r == 11) return kc_set1594(v); if (r < 0 || r > 10 || v < 0 || v >= kGpN1353[r]) return ""; if (gfx_panel_val1353(r) == v) { static char b0[96]; snprintf(b0, sizeof b0, "ALREADY SET"); return b0; }   /* MPVR_PANEL_RAY_DEV1354: one option picked straight */
    float* p = g_panelItems[kGpItem1353[r]].value; if (!p) return ""; *p = (float)((v + kGpN1353[r] - 1) % kGpN1353[r]); return gfx_panel_press1353(r); }
/* MPVR_SET_PANELS_DEV1355: the rows of the four signs (patch_dev1355/make_panels.py) */
struct SpRow1355 { int item; int n; float v[10]; const char* lab[10]; const char* name; };   /* MPVR_LANG_BOARD_DEV1503: 9 options */   /* DEV1451: 8 options */
static const char* const kSpTitle1355[4] = {"PLAYER / BODY", "COMFORT", "REALISM", "AUDIO"};
static const int kSpRows1355s[4] = {10, 14, 14, 9};   /* MPVR_PHYS_SWITCH_1312: + ITEM PHYSICS */   /* MPVR_FIRE_MENU_SET_1296: + FIREPLACE MENU */   /* MPVR_SWAP_ROW_1287: + SWAP L3 / R3 */   /* MPVR_GLOVES_BOARD_DEV1547: + GLOVES */   /* DEV1440: + GAME LANGUAGE */
static const SpRow1355 kSp1355[4][14] = {
  {
    {S_BODY_HANDS, 3, {0.0f, 1.0f, 2.0f}, {"ORIGINAL", "FPS ARMS", "MAX BODY"}, "HANDS MODEL"},
    {S_BODY_SHOW, 3, {0.0f, 1.0f, 2.0f}, {"FULL", "FOREARMS", "HANDS"}, "ARMS SHOWN"},
    {S_BODY, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "HIDE PLAYER BODY"},
    {S_HANDVIS, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "HAND VISIBILITY"},
    {S_EYE, 5, {-0.1f, -0.05f, 0.0f, 0.05f, 0.1f}, {"-10", "-5", "0", "+5", "+10"}, "HEIGHT OFFSET (CM)"},
    {S_FED_AUTO, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "AUTOMATIC FINGER GRIP"},
    {S_GLOVES1546, 5, {0.0f, 1.0f, 2.0f, 3.0f, 4.0f}, {"TACTICAL", "NONE (BARE HANDS)", "BLACK LEATHER", "BROWN LEATHER", "BLACK LEATHER, NO FINGERS"}, "GLOVES"},
    {S_OUTFIT1594, 3, {2.0f, 0.0f, 1.0f}, {"AS IN THE STORY", "SUIT", "LEATHER JACKET"}, "MAX'S OUTFIT"},   /* MPVR_GLOVES_BOARD_DEV1549: the settings board PLAYER page too */   /* MPVR_GLOVES_BOARD_DEV1547 */
    {S_FIREMENU1296, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "FIREPLACE MENU"},   /* MPVR_FIRE_MENU_SET_1296 */
    {S_MELEE1202, 3, {0.0f, 1.0f, 2.0f}, {"OFF", "ON", "ON + FALLS"}, "MELEE: FISTS, BUTT, BAT"},   /* MPVR_MELEE_1202 */
  },
  {
    {S_SNAP, 7, {-1.0f, 0.0f, 15.0f, 30.0f, 45.0f, 60.0f, 90.0f}, {"OFF", "SMOOTH", "15", "30", "45", "60", "90"}, "TURNING (DEGREES)"},   /* MPVR_TURN_OFF_1204 */
    {S_TURNSPEED, 4, {100.0f, 150.0f, 200.0f, 300.0f}, {"100", "150", "200", "300"}, "SMOOTH TURN SPEED (DEG / S)"},
    {S_VIGNETTE, 4, {0.0f, 0.35f, 0.6f, 0.85f}, {"OFF", "LOW", "MEDIUM", "HIGH"}, "COMFORT VIGNETTE"},
    {S_BLINK, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "BLINK WHILE TURNING"},
    {S_MOVE, 2, {0.0f, 1.0f}, {"CAMERA", "HEAD"}, "WALK RELATIVE TO"},
    {S_CUTSCENE, 3, {0.0f, 1.0f, 2.0f}, {"IMMERSIVE", "CINEMA", "ORIGINAL"}, "CUTSCENE MODE"},
    {S_LOCO1120, 2, {1.0f, 0.0f}, {"ON", "OFF"}, "LOCOMOTION (STICK)"},   /* MPVR_LOCO_OFF_1120 */
    {S_WHB1141, 3, {0.0f, 1.0f, 2.0f}, {"ON", "CLASSIC HUD", "OFF"}, "WRIST HUD"},   /* MPVR_WRIST_BOARD_1141 */
    {S_WHP1141, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "PLACE WRIST HUD (OTHER HAND GRIP)"},
    {S_SPIN1146, 2, {1.0f, 0.0f}, {"ON", "OFF"}, "GUN SPIN"},   /* MPVR_GUN_SPIN_OFF_1146 */
    {S_GRIP1160, 2, {0.0f, 1.0f}, {"HOLD GRIP", "PRESS ON / OFF"}, "WEAPON GRIP"},   /* MPVR_GRIP_TOGGLE_1160 */
    {S_PULL1161, 4, {0.0f, 0.2f, 0.4f, 0.6f}, {"OFF", "20 CM", "40 CM", "60 CM"}, "WEAPON PULL (GRIP)"},   /* MPVR_WEAPON_PULL_1161 */
    {S_STABLEVIEW, 3, {0.0f, 1.0f, 3.0f}, {"OFF", "ON", "STILL"}, "STABLE VIEW"},   /* MPVR_STILL_VIEW_1204 */
    {S_LASER, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "AIM LINE (LASER)"},   /* MPVR_AIM_LINE_BOARD_1207: the CLASSIC aim line (AIM LINE WITH GRIP) on the board */
  },
  {
    {S_MOD_REALISTIC, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "REALISTIC MOD (ALL)"},
    {S_MOD_MANUALREL, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "MANUAL RELOAD"},
    {S_MOD_AUTOAMMO, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "AUTO AMMO PICKUP"},
    {S_MOD_PICKUP, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "PICK UP ITEMS BY HAND"},
    {S_MOD_THROW, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "WEAPON THROWING"},
    {S_MOD_GROUNDGUN, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "REAL WEAPONS ON THE GROUND"},
    {S_MOD_THROWWORLD, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "THROWN WEAPONS STAY"},
    {S_MOD_FREEHOLSTER, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "FREE HOLSTERS"},
    {S_MOD_PUTDOWN, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "PUT WEAPONS DOWN"},
    {S_MOD_CROUCH, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "R3 CROUCH"},
    {S_RAGDOLL1599, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "ENEMY RAGDOLL"},   /* MPVR_RAGDOLL_BOARD_1118 */
    {S_GORE1183, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "GORE: BLOOD, TORN LIMBS"},   /* MPVR_GORE_1183 */
    {S_SWAP1249, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "SWAP L3 / R3 (JUMP / CROUCH)"},
    {S_PHYS1312, 2, {0.0f, 1.0f}, {"HAVELISPHYSIC", "JOLT"}, "ITEM PHYSICS"},   /* MPVR_PHYS_SWITCH_1312 */   /* MPVR_SWAP_BOARD_1250 */
  },
  {
    {S_MUSIC_ON, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "MUSIC (DISCMAN)"},
    {S_MUSIC_VOL, 5, {0.0f, 25.0f, 50.0f, 75.0f, 100.0f}, {"0", "25", "50", "75", "100"}, "MUSIC VOLUME (%)"},
    {S_ALLSOUNDS, 2, {0.0f, 1.0f}, {"ORIGINAL", "ENHANCED"}, "ALL SOUNDS"},
    {S_WSOUNDS, 2, {0.0f, 1.0f}, {"ORIGINAL", "NEW"}, "WEAPON SOUNDS (AT RESTART)"},
    {S_HSND_HOLSTER, 3, {0.0f, 1.0f, 2.0f}, {"OFF", "ORIGINAL", "ENHANCED"}, "HOLSTER SOUNDS"},
    {S_HSND_DRY, 2, {0.0f, 1.0f}, {"ORIGINAL", "ENHANCED"}, "DRY FIRE SOUND"},
    {S_SPIN_HAPTIC, 5, {0.0f, 50.0f, 100.0f, 150.0f, 200.0f}, {"0", "50", "100", "150", "200"}, "GUN SPIN VIBRATION (%)"},
    {S_GAMELANG, 9, {0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 8.0f, 9.0f}, {"ENGLISH", "FRANCAIS", "ESPANOL", "ITALIANO", "RUSSKIY", "JAPANESE", "DEUTSCH", "PORTUGUES", "CESTINA"}, "GAME LANGUAGE"},   /* MPVR_LANG_BOARD_DEV1503 */   /* MPVR_CZ_INSTALLER_DEV1451 */   /* DEV1441 */   /* MPVR_LOCALIZATION_DEV1440: the board's AUDIO row 8 */
    {S_DMBODY1192, 2, {0.0f, 1.0f}, {"OFF", "ON"}, "DISCMAN ON THE BODY"},   /* MPVR_DISCMAN_BODY_1192 */
  },
};

int sp_panel_rows1355(int p) { return p < 0 || p > 3 ? 0 : kSpRows1355s[p]; }
int sp_panel_n1355(int p, int r) { return r < 0 || r >= sp_panel_rows1355(p) ? 0 : kSp1355[p][r].n; }
int sp_panel_val1355(int p, int r) { if (r < 0 || r >= sp_panel_rows1355(p)) return 0; const SpRow1355& w = kSp1355[p][r]; const float* v = g_panelItems[w.item].value; if (!v) return 0;   /* the nearest option */
    int b = 0; float bd = 1e30f; for (int k = 0; k < w.n; k++) { const float d = fabsf(*v - w.v[k]); if (d < bd) { bd = d; b = k; } } return b; }
/* MPVR_MBODY_BOARD_DEV1364: the MAX BODY page of the settings board: rows 0 up, 1 forward, 2 side, 3 turn, 4 size (steps), 5 SHOW, 6 RESET */
static const int kMbItem1364[5] = {S_MB_Y, S_MB_Z, S_MB_X, S_MB_YAW, S_MB_SIZE}; static const int kMbIdx1364[5] = {1, 2, 0, 3, 4};
static const float kMbLo1364[5] = {-60.f, -100.f, -60.f, -180.f, 50.f}, kMbHi1364[5] = {60.f, 100.f, 60.f, 180.f, 150.f};
int mbody_val1364(int r) { if (r == 5) return g_mbShow > 2.5f ? 3 : g_mbShow > 1.5f ? 2 : g_mbShow > 0.5f ? 1 : 0; return -1; }
float mbody_num1364(int r) { return r >= 0 && r < 5 ? g_mbCal[kMbIdx1364[r]] : 0.f; }
const char* mbody_set1364(int r, int k) {   /* k < 0: the row's name (SHOW: the next option) */
    static char b[128]; static const char* const nm[5] = {"BODY UP / DOWN", "BODY FORWARD / BACK", "BODY SIDE", "BODY TURN", "BODY SIZE"}; static const char* const un[5] = {" CM", " CM", " CM", " DEG", " %"};
    if (r >= 0 && r < 5) { float& v = g_mbCal[kMbIdx1364[r]]; if (k >= 0 && k < 4) { static const float st[4] = {-5.f, -1.f, 1.f, 5.f}; v = fminf(kMbHi1364[r], fmaxf(kMbLo1364[r], v + st[k])); settings_on_change(kMbItem1364[r]); options_save_now(); }
        snprintf(b, sizeof b, "MAX %s: %+.0f%s", nm[r], v, un[r]); }
    else if (r == 5) { g_mbShow = (float)(k < 0 ? (mbody_val1364(5) + 1) % 4 : k); settings_on_change(S_MB_SHOW); options_save_now(); snprintf(b, sizeof b, "MAX BODY SHOW: %s", kMbShow[mbody_val1364(5)]); }
    else if (r == 6) { g_mbCal[0] = g_mbCal[1] = g_mbCal[2] = g_mbCal[3] = 0.f; g_mbCal[4] = 100.f; g_mbShow = 0.f; int nd = 0;   /* MPVR_MBODY_RESET_DEV1431: the player's delivered values */
        { char dp[600]; snprintf(dp, sizeof dp, "%s/mpvr_mbody_def1431.txt", g_root); if (FILE* f = fopen(dp, "r")) { char l[96]; while (fgets(l, sizeof l, f)) { static const char* const ks[6] = {"mbx=", "mby=", "mbz=", "mbyaw=", "mbsize=", "mbshow="}; for (int i = 0; i < 6; i++) if (!strncmp(l, ks[i], strlen(ks[i]))) { const float v = (float)atof(l + strlen(ks[i])); if (i < 5) g_mbCal[i] = v; else g_mbShow = v; nd++; } } fclose(f); } }
        LOG("MPVR_MBODY_RESET_DEV1431: %d values from mpvr_mbody_def1431.txt (the delivered ones)", nd); for (int i = 0; i < 5; i++) settings_on_change(kMbItem1364[i]); settings_on_change(S_MB_SHOW); options_save_now(); snprintf(b, sizeof b, "MAX BODY CALIBRATION RESET"); }
    else if (r == 8) { if (k >= 0 && k < 4) { static const float st[4] = {-5.f, -1.f, 1.f, 5.f}; float v = g_stat1313 >= 150.f ? g_stat1313 : (g_natEye1313 > 1.f ? roundf((g_natEye1313 + 0.11f) * 100.f) : 183.f);   /* MPVR_STATURE_1313 */
            g_stat1313 = fminf(200.f, fmaxf(165.f, roundf(v + st[k]))); settings_on_change(S_STAT1313); options_save_now(); }
        if (g_stat1313 >= 150.f) snprintf(b, sizeof b, "PLAYER HEIGHT: %.0f CM  (MAX SIZED TO IT, FEET ON THE FLOOR; YOUR EYES %.0f CM)", g_stat1313, g_ph1300); else snprintf(b, sizeof b, "PLAYER HEIGHT: MAX'S OWN  (YOUR EYES %.0f CM)", g_ph1300); }
    else if (r == 10) { if (k >= 0 && k < 4) { static const float st[4] = {-5.f, -1.f, 1.f, 5.f}; g_feetUp1327 = fminf(40.f, fmaxf(-20.f, roundf(g_feetUp1327 + st[k]))); settings_on_change(S_FEET1327); options_save_now(); }   /* MPVR_FEET_SET_1327 */
        snprintf(b, sizeof b, "MAX FEET IN THE GAME: %+.0f CM (+ = HIS SOLES HIGHER)", g_feetUp1327); }
    else if (r == 9) { g_phCalReq1300 = 1; snprintf(b, sizeof b, "STAND STRAIGHT FOR 3 S: YOUR HEIGHT IS MEASURED"); }   /* MPVR_HEIGHT_CAL_1313 */   /* MPVR_HEIGHT_1300 */
    else return "";
    LOG("MPVR_MBODY_BOARD_DEV1364: row %d option %d: %s (cal side %.0f up %.0f fwd %.0f turn %.0f size %.0f show %.0f, saved)", r, k, b, g_mbCal[0], g_mbCal[1], g_mbCal[2], g_mbCal[3], g_mbCal[4], g_mbShow); return b; }
/* MPVR_MBODY_ARMS_1279: MAX BODY > ARM CALIBRATION (ADVANCED): each arm's shoulder, elbow, wrist (cm: + up, + right, + forward), turn, twist (deg); MPVR_PALM_1280: the empty palm up, right (cm), turn (deg); both arms on one page */
float g_mbArm1279[2][13]; static bool s_mbArmLd1279;
static void mbarm_file1279(const char* nm, bool save) { char p[600]; snprintf(p, sizeof p, "%s/%s", g_root, nm);
    if (save) { if (FILE* f = fopen(p, "w")) { for (int s = 0; s < 2; s++) { for (int i = 0; i < 13; i++) fprintf(f, "%s%.1f", i ? " " : "", g_mbArm1279[s][i]); fputc(10, f); } fclose(f); } return; }
    for (int s = 0; s < 2; s++) for (int i = 0; i < 13; i++) g_mbArm1279[s][i] = 0.f;
    if (FILE* f = fopen(p, "r")) { char l[400]; for (int s = 0; s < 2 && fgets(l, sizeof l, f); s++) { char* c = l; for (int i = 0; i < 13; i++) { char* e = nullptr; const float v = strtof(c, &e); if (e == c) break; c = e; if (v > -91.f && v < 91.f) g_mbArm1279[s][i] = v; } } fclose(f); } }
void mbarm_again1344() { s_mbArmLd1279 = false; }
static void mbarm_load1279() { if (s_mbArmLd1279 || !g_root[0]) return; s_mbArmLd1279 = true; mbarm_file1279("mpvr_mbarm1279.txt", false);
    for (int s = 0; s < 2; s++) LOG("MPVR_MBODY_ARMS_1279: loaded arm %d: shoulder %.0f %.0f %.0f elbow %.0f %.0f %.0f wrist %.0f %.0f turn %.0f twist %.0f palm %.0f %.0f turn %.0f", s, g_mbArm1279[s][0], g_mbArm1279[s][1], g_mbArm1279[s][2], g_mbArm1279[s][3], g_mbArm1279[s][4], g_mbArm1279[s][5], g_mbArm1279[s][6], g_mbArm1279[s][7], g_mbArm1279[s][8], g_mbArm1279[s][9], g_mbArm1279[s][10], g_mbArm1279[s][11], g_mbArm1279[s][12]); }
extern "C" const float* mbarm_get1279(int side) { mbarm_load1279(); return g_mbArm1279[side ? 1 : 0]; }
int mbarm_val1279(int r) { return -1; }
float mbarm_num1279(int side, int r) { mbarm_load1279(); return r >= 0 && r < 13 ? g_mbArm1279[side ? 1 : 0][r] : 0.f; }
const char* mbarm_set1279(int r, int k, int* page) {   /* rows 0-12: options 0 1 left -/+, 3 4 right -/+ (2, 5 its value); row 13: reset left, reset right, back */
    static char b[160]; mbarm_load1279();
    static const char* const nm[13] = {"SHOULDER UP / DOWN", "SHOULDER LEFT / RIGHT", "SHOULDER FORWARD / BACK", "ELBOW UP / DOWN", "ELBOW LEFT / RIGHT", "ELBOW FORWARD / BACK", "WRIST UP / DOWN", "WRIST LEFT / RIGHT", "ARM TURN", "ARM TWIST", "PALM UP / DOWN", "PALM LEFT / RIGHT", "PALM TURN"};
    if (r >= 0 && r < 13) { const bool dg = r == 8 || r == 9 || r == 12; const char* u = dg ? " DEG" : " CM";
        if (k == 0 || k == 1 || k == 3 || k == 4) { const int sd = k >= 3 ? 1 : 0; float& v = g_mbArm1279[sd][r]; const float lim = dg ? 90.f : 30.f; v = fminf(lim, fmaxf(-lim, v + (k % 3 ? 1.f : -1.f) * (dg ? 2.f : 1.f))); mbarm_file1279("mpvr_mbarm1279.txt", true);
            snprintf(b, sizeof b, "%s ARM %s: %+.0f%s", sd ? "RIGHT" : "LEFT", nm[r], v, u); }
        else snprintf(b, sizeof b, "%s: LEFT %+.0f%s  RIGHT %+.0f%s", nm[r], g_mbArm1279[0][r], u, g_mbArm1279[1][r], u); }
    else if (r == 13 && (k == 0 || k == 1)) { float keep[13]; memcpy(keep, g_mbArm1279[1 - k], sizeof keep); mbarm_file1279("mpvr_mbarm_def1279.txt", false); memcpy(g_mbArm1279[1 - k], keep, sizeof keep); mbarm_file1279("mpvr_mbarm1279.txt", true);
        snprintf(b, sizeof b, "%s ARM: RESET TO THE DEFAULT", k ? "RIGHT" : "LEFT"); }
    else if (r == 13) { *page = 6; snprintf(b, sizeof b, "SETTINGS: MAX BODY"); }
    else return "";
    LOG("MPVR_MBODY_ARMS_1279: board row %d option %d: %s (saved)", r, k, b); return b; }
const char* sp_panel_set1355(int p, int r, int k) {   /* MPVR_SET_PANELS_DEV1355: k < 0 = the next option; the VR menu's own change + save */
    if (r < 0 || r >= sp_panel_rows1355(p)) return ""; const SpRow1355& w = kSp1355[p][r]; float* v = g_panelItems[w.item].value; if (!v) return ""; static char b[128];
    if (k < 0) k = (sp_panel_val1355(p, r) + 1) % w.n; if (k >= w.n) return ""; if (sp_panel_val1355(p, r) == k && fabsf(*v - w.v[k]) < 1e-4f) { snprintf(b, sizeof b, "%s: %s (ALREADY SET)", w.name, w.lab[k]); return b; }
    if (w.item == S_GAMELANG && w.v[k] > 0.5f && w.v[k] < 8.5f && !mpvr_game_language_available((int)(w.v[k] + 0.5f))) {   /* MPVR_LOCALIZATION_DEV1440: only with the player's files */
        LOG("MPVR_LOCALIZATION_DEV1440: board GAME LANGUAGE %s refused: files missing (localization/ru-RU: x_russian.ras + MaxPayneSoundsRussianv2.msf, mobile format)", w.lab[k]);
        if (w.v[k] > 8.5f) { LOG("MPVR_CZ_INSTALLER_DEV1451: board CESTINA refused: localization/cs-CZ/x_english.ras missing (put max-payne-cz-full.zip in Download and run SETUP, or the MaxPayneCZ-*.exe files in maxpayne/localization)"); snprintf(b, sizeof b, "CESTINA: NO CZECH YET (SETUP: MAX-PAYNE-CZ-FULL.ZIP)"); return b; }
        snprintf(b, sizeof b, "%s: NO LANGUAGE PACK (PUT IT IN MAXPAYNE/LOCALIZATION)", w.lab[k]); return b; }
    *v = w.v[k]; settings_on_change(w.item); options_save_now(); if (w.item == S_RAGDOLL1599) LOG("MPVR_RAGDOLL_BOARD_1118: the settings board: enemy ragdoll %s (saved)", w.lab[k]); if (w.item == S_FIREMENU1296) LOG("MPVR_FIRE_MENU_SET_1296: the settings board: the fireplace menu %s (saved)", w.lab[k]); if (w.item == S_DMBODY1192) LOG("MPVR_DISCMAN_BODY_1192: the settings board: the Discman on the body %s (saved)", w.lab[k]); if (w.item == S_LASER) LOG("MPVR_AIM_LINE_BOARD_1207: the settings board: aim line %s (saved)", w.lab[k]); if (w.item == S_SNAP) LOG("MPVR_TURN_OFF_1204: the settings board: turning %s (saved)", w.lab[k]); if (w.item == S_STABLEVIEW) LOG("MPVR_STILL_VIEW_1204: the settings board: stable view %s (saved)", w.lab[k]); if (w.item == S_MELEE1202) LOG("MPVR_MELEE_1202: the settings board: melee %s (saved)", w.lab[k]); if (w.item == S_GORE1183) LOG("MPVR_GORE_1183: the settings board: gore %s (saved)", w.lab[k]); if (w.item == S_PULL1161) LOG("MPVR_WEAPON_PULL_1161: the settings board: weapon pull %s (saved)", w.lab[k]); if (w.item == S_GRIP1160) LOG("MPVR_GRIP_TOGGLE_1160: the settings board: weapon grip %s (saved)", w.lab[k]); if (w.item == S_SPIN1146) LOG("MPVR_GUN_SPIN_OFF_1146: the settings board: gun spin %s (saved)", w.lab[k]); if (w.item == S_WHB1141 || w.item == S_WHP1141) LOG("MPVR_WRIST_BOARD_1141: the settings board: %s %s", w.item == S_WHB1141 ? "wrist HUD" : "place the HUD", w.lab[k]); if (w.item == S_LOCO1120) LOG("MPVR_LOCO_OFF_1120: the settings board: locomotion (stick) %s (saved)", w.lab[k]); if (w.item == S_GLOVES1546) LOG("MPVR_GLOVES_BOARD_DEV1547: the PLAYER / BODY sign: gloves %s (saved)", w.lab[k]); snprintf(b, sizeof b, "%s: %s%s", w.name, w.lab[k], w.item == S_WSOUNDS || w.item == S_GAMELANG ? " (AFTER A RESTART)" : "");
    if (w.item == S_GAMELANG) { subtitles_apply_language(); if (*v > 8.5f && !mpvr_game_language_available(9)) snprintf(b, sizeof b, "CESTINA: TITULKY ZAPNUTY (KOMIKS: CESTINA FULL V SETUP)"); }   /* MPVR_CZECH_1117 */
    if (w.item == S_GAMELANG) LOG("MPVR_LOCALIZATION_DEV1440: board GAME LANGUAGE -> %s (gamelanguage %.0f, saved; applies at the next start)", w.lab[k], *v);
    return b; }
int render_pct_get1481() { return g_renderScale1479 > 0.5f ? (int)lroundf(g_renderPct1481) : 0; }   /* MPVR_RENDER_SLIDER_DEV1481: 0 = AUTO */
const char* render_pct_set1481(int v) { static char b[96]; const int cur = render_pct_get1481();
    if (v != cur) { if (v <= 0) g_renderScale1479 = 0.f; else { g_renderScale1479 = 1.f; g_renderPct1481 = (float)(v < 80 ? 80 : v > 200 ? 200 : v); } options_save_now(); LOG("MPVR_RENDER_SLIDER_DEV1481 MPVR_HEADSET_PRESET_DEV1482: render scale %d %% (0 = AUTO, 80..200, above 150 experimental), after a restart", render_pct_get1481()); }
    const int n = render_pct_get1481(); if (n > 0) snprintf(b, sizeof b, "GAME RESOLUTION: %d %%%s (AFTER A RESTART)", n, n > 150 ? " EXPERIMENTAL" : ""); else snprintf(b, sizeof b, "GAME RESOLUTION: 138 %% (AFTER A RESTART)"); return b; }
int house_pct_get1485() { const int v = (int)lroundf(g_housePct1485); return v >= 50 ? v : (int)lroundf(g_renderPct1481); }   /* MPVR_HOUSE_RES_DEV1485 */
const char* house_pct_set1485(int v) { static char b[96]; v = v < 50 ? 50 : v > 200 ? 200 : v; if (v != house_pct_get1485()) { g_housePct1485 = (float)v; options_save_now(); LOG("MPVR_HOUSE_RES_DEV1485: house resolution %d %% (after a restart)", v); }
    snprintf(b, sizeof b, "HOUSE RESOLUTION: %d %%%s (AFTER A RESTART)", v, v > 150 ? " EXPERIMENTAL" : ""); return b; }
