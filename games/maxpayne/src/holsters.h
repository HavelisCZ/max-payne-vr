// MPVR_HOLSTERS_0954: physical holsters on a virtual body (see holsters.cpp).
// Five holster points (left/right hip, left/right chest, back over the right shoulder) on a torso estimated from the headset
// in the host's LOCAL tracking space. Grip near a holster draws its weapon from the game's own inventory (the game's native
// weapon switch, so ammo stays in the game's arsenal); releasing the grip at the weapon's holster puts it back.
#pragma once
#include "host.h"

enum { HOLSTER_LEFT_HIP, HOLSTER_RIGHT_HIP, HOLSTER_LEFT_CHEST, HOLSTER_RIGHT_CHEST, HOLSTER_BACK, HOLSTER_LEFT_BACK, HOLSTER_COUNT };
enum { HOLSTER_KEY_COUNT = 14, HOLSTER_CHOICE_MAX = 16 };

// Saved settings (edited by the options panel, settings.cpp).
extern float g_holsterOn;                         // WEAPON SELECTION: 1 = HOLSTERS (grip at the body), 0 = BUTTONS (right stick, as before)
extern float g_holsterSlot[HOLSTER_COUNT];        // weapon key per holster (0 = EMPTY, see holsters.cpp)
extern float g_holsterOff[HOLSTER_COUNT][3];
extern float g_holsterVisible;                    // WEAPON VISIBILITY: 1 = the holstered weapon is drawn on the body, 0 = hidden (holsters still work)      // calibration offsets in metres: x = right, y = up, z = forward (torso frame)

// The options panel's per-holster choice lists: only weapons the player owns (plus EMPTY and the holster's own saved choice),
// never a weapon that another holster already has. Rebuilt by holster_refresh_choices(); full lists before a level is loaded.
extern const char* g_holsterChoiceNames[HOLSTER_COUNT][HOLSTER_CHOICE_MAX];
extern float g_holsterChoiceValues[HOLSTER_COUNT][HOLSTER_CHOICE_MAX];
extern int g_holsterChoiceCount[HOLSTER_COUNT];
void holster_refresh_choices(bool fullLists);
void holster_migrate_positions(); // one-time old-default-only upgrade with original-file backup
void holster_reset_positions();                   // restore the exact saved Quest offsets (DEV13)

// Once per stereo game frame on the render thread, before the gun is placed.
void holster_update(const HostStereoFrame& sf, const uint8_t* player);

int holster_gun_hand();                // the hand that holds the single active gun after a holster draw, or -1 (WEAPON HAND rules)
bool holster_native_held(int weaponId, int hand); // native models exist only for weapons physically held
bool holster_fire_allowed(int hand); // physical ownership, including pending native switches
bool holster_stowed();                 // the active weapon is in its holster: no shots, it is drawn at the holster
bool holster_stowed_pose(HostHand* out);   // the controller-like pose (LOCAL) of the stowed weapon's holster

// MPVR_HOLSTER_MODELS_DEV11: material 5 = a stored weapon's real game model: uv = its texture coordinates, c = its atlas slot (u0, v0, size).
struct HolsterVert { float p[3], n[3], c[3], material; float uv[2]; };   // LOCAL space, drawn with the VR hands (vr_hands.h)
const HolsterVert* holster_mesh(int* count);
const HolsterVert* holster_glass_mesh(int* count);   // DEV235
const uint32_t* holster_atlas(int* size);   // MPVR_HOLSTER_MODELS_DEV11: RGB texture atlas of the weapon models (size x size)
struct DiscmanDraw { float c[3], ax[3], ay[3], az[3]; };   // MPVR_DISCMAN_DEV17: pose in LOCAL space (centre, model X/Y/Z axes)
const float* discman_geometry(int* vertexCount, const uint16_t** indices, int* indexCount);   // static: position, normal, uv per vertex (8 floats)
struct DmDisp { float c[3], ax[3], ay[3], az[3], yEdge, zTop; int sel, cur, count; bool play, on; float secs; }; bool holster_dm_display(DmDisp* out); extern float g_dmDispOn, g_dmDispSize, g_dmDispOff[3], g_dmDispTouch, g_dmDispTilt;   // DEV649
bool holster_discman_pose(DiscmanDraw* out);   // the Discman is drawn this frame (slot or hand)
const uint32_t* discman_texture(int* size);   // MPVR_DISCMAN_DEV16: RGB texture of the Sony Discman (material 6, size x size)
bool holster_draws_stowed();                // MPVR_HOLSTER_MODELS_DEV11: the stowed active weapon is drawn as a model in its holster
bool holster_blocks_weapon_buttons();   // HOLSTERS mode is running: the right stick's weapon flicks are off

// MPVR_MUSIC_DEV19: the Discman's MP3 / OGG player (music_impl.h, implemented in holsters.cpp) and its input capture.
extern float g_musicOn, g_musicVolume, g_musicTrack;   // menu rows MUSIC, MUSIC VOLUME 0..100, CURRENT TRACK (index into g_musicChoiceNames)
extern const char* g_musicChoiceNames[130];
extern int g_musicChoiceCount;
void music_refresh();                  // rescan <files>/music (start, VR menu open)
int music_track_count();
void music_select(int index);
void music_step(int dir);              // -1 previous, +1 next
void music_toggle();                   // play / pause
void music_on_settings();              // after the MUSIC toggle changed
void music_set_paused(bool paused);    // app / headset paused
uint32_t holster_discman_buttons();    // pad bits (X 0x4, Y 0x8) the game must not see while the Discman is held (and until they are let go)
bool holster_weapon_l3();   /* DEV921 */
bool holster_discman_l3();             // the left stick click belongs to the Discman: no recenter hold

// DEV51: menu-only torso/Discman path; does not touch gameplay weapon state.
void holster_menu_update(const HostStereoFrame& sf);
void holster_menu_end();
bool holster_menu_discman_pose(DiscmanDraw* out);
/* MPVR_BELT_1342: the middle belt holster: 0 Discman, 1 book, 2 TV remote (-1 no holster) */
int belt_sel1342(); void belt_set1342(int w); bool belt_pose1342(float* c, float* ax, float* neck); float belt_dist1342(const HostHand& h); bool belt_nearer1342(const float* p, int w); int belt_hand1342(); int belt_pending1342(int* h); void belt_pend_clear1342(); void belt_draw1342(const HostStereoEye& e, float a, float b, bool menu); extern bool g_beltPause1342; extern double g_beltPauseT1342;

// MPVR_HANDLING_SOUND_0900: MODS > HOLSTER SOUNDS (0 OFF, 1 ORIGINAL, 2 ENHANCED), DRY FIRE SOUND and UZI RELOAD SOUND (0 ORIGINAL, 1 ENHANCED).
extern float g_holsterSounds, g_dryFireSound, g_uziReloadSound;
void holster_uzi_reload_sound();   // the ENHANCED Uzi reload (gun.cpp, in place of the game's reload_ingram on the player's weapon)

// MPVR_PAINKILLER_0900: the physical painkiller bottle (holsters.cpp).
extern float g_pkOff[3], g_pkRot[3];   // HOLSTER POSITIONS: slot offset (m) and turn (degrees)
extern double g_pkPressUntil;          // controls.cpp: the game's painkiller button is held until then
bool holster_painkiller_pose(float m[16]);   // the bottle's model matrix (tracking space), false = not drawn

bool holster_hand_has_prop(int hand); // occupancy only; no handling change

bool holster_blocks_empty_fire(int hand); // preserve physical empty gun + existing dry-fire sound

int holster_held_empty_id(); // -1 unless a fully empty firearm is physically held

void holster_cancel_auto_change(int held); // keep physical selection; cancel native pickup queue

// MPVR_HAND_PICKUP_0910 (holsters.cpp)
bool holster_hand_free(int h);          // no weapon, Discman or bottle in this hand
bool holster_hand_behind_back(int h);   // the hand is behind the torso
float holster_hand_back_depth(int h);   // metres in front (+) / behind (-) the neck
bool holster_hand_at_body(int h);       // against the chest, belly or back
void holster_hand_where(int h, float out[3]);   // diagnostics: right / up / forward from the neck

// MPVR_GROUND_GUN_0910 (holsters.cpp)
int holster_ground_key(int weaponId);          // the holster model key of a weapon id, 0 = none
bool holster_take_ground(int h, int key, bool spare = false);   // the hand holds that weapon as after a draw (spare: a second one of its own)
bool holster_owns(int key);                    // the player has this weapon now
bool holster_can_take(int key);                // a weapon from the ground into the hand (false: held like ammo)
bool holster_spare_kind(int key);              // a weapon that can be had twice (not the Beretta / Ingram: the game has their pairs)
void holster_ground_begin();                   // before the ground weapons of one eye
void holster_ground_model(const float p[3], const float barrel[3], int key);   // tracking space

// MPVR_THROW_WORLD_0910 (holsters.cpp)
void holster_world_model(const float p[3], const float X[3], const float Y[3], const float Z[3], int key);

float holster_hand_reach(int h);   // MPVR_HAND_WALL_0910: metres in front of the controller (the barrel or the fingers)

bool holster_mesh_touch(int key,const float local[3]);
void holster_mark_extra(int h);   // MPVR_REAL_PICK_0910 (holsters.cpp)
