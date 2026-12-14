// The gun carried to the controller (see gun.cpp).
#pragma once
// MPVR_MANUAL_GRAB_DEV188: one-frame intent shared by items/ammo and thrown weapons.
void gun_world_grab_frame(bool leftTracked,bool rightTracked,bool active);
bool gun_world_grab_requested(int hand);
void gun_world_grab_consume(int hand);
#include <stdint.h>

#include "host.h"

struct CamSave { float rot[9]; float pos[3]; };   // the game camera's rotation rows and position before an eye render moved it

// One rigid move per gun in the player's hands (two for the Dual Berettas): p' = (p - from) * dr + to carries the game's weapon object, its effects and its bullets
// to the controller; eye is where a bullet's collision check starts (about the shoulder), ctrl the controller's frame (right, up, forward rows).
struct GunT { void* ws; bool valid, left; float dr[9], from[3], to[3], eye[3], ctrl[9]; };
extern GunT g_gun[2];
bool gun_hide_enemy_mesh(const void* object);
void gun_note_new_object(const void* object);
void game_hide_native_weapon(void* object);
bool gun_held_mesh_touch(int owner,int hand,int key);
// MPVR_CZ_V18_9_13_REAL_TWO_HAND_AIM_20261019
extern bool g_vrTwoHandAttached;
extern int g_vrTwoHandSupport;
extern int g_vrTwoHandMain;
extern float g_vrTwoHandTargetPos[3];
extern float g_gunOff[3];            // from the controller to the gun's grip, controller-local right/up/forward (m)
extern void* g_playerWs[16];         // every weapon set the game updates with the player as owner (it keeps one per weapon slot)
extern int g_nPlayerWs;
extern void* g_wsPart[16];           // for each of those sets: the main drawn part of its weapon object, as the scene last asked for it
extern const void* g_wsPartRoot[16];
extern int g_wsPartDepth[16];
extern bool g_dualLeft;              // two guns (Dual Berettas): the left one is in the left controller, which gets an aim line too

// The controller in the game world (Max's room), carried like the eyes: its right/up/forward axes and its position.
void hand_world(const HostHand& hand, const CamSave& base, float cax[3][3], float Pc[3]);
bool place_gun(const HostHand hands[2], const CamSave& base);   // carries each gun to a controller for this eye render; false when there is none to carry
void restore_gun();                                              // puts the weapon objects back as the game set them
void gun_install();                                              // the weapon-set hooks

// MPVR_MIXED_DUAL_0955: a second, different weapon in the arsenal's second weapon set (see gun.cpp). Holsters drive it.
bool second_weapon_available();                       // the engine functions were verified and hooked
bool second_weapon_on();
bool second_weapon_start(const void* player, int weaponId);   // false: nothing changed
void second_weapon_stop(const char* why);             // its clip goes back to its own pocket
void second_weapon_frame(const void* player, bool trigger, bool automatic);   // once per frame: its trigger, cadence and reload
bool second_weapon_is_set(const void* weaponSet);

// MPVR_BERETTA_SEMI_DEV8: Berettas fire once per trigger pull (see gun.cpp).
bool beretta_semi_active();   // the active weapon is the Beretta or the Dual Berettas and the gate is installed
float beretta_bt_axis(); float ingram_tap_axis();   /* DEV835 */      // DEV775: bullet time: 1 while a pressed hand waits for the game
float beretta_fire_axis();    // the game's fire input (0/1) for them: down only while a pressed hand waits for the game to take its shot

// MPVR_HANDLING_SOUND_0900: 0 = pickup_handgun, 1 = pickup_rifle (holster draw / put back), 2 = dry-fire click; native 3D sound at the active weapon set.
void gun_handling_sound(int kind);
bool gun_active_out_of_ammo();   // the active weapon's clip and pockets are empty

// Once per gameplay frame; held weapons keep their existing melee path.
void gun_unarmed_frame(const HostStereoFrame&, const CamSave&, bool enabled);
