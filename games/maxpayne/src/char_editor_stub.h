// Stand-in: this module is still in development and is not part of the public source. The entry points do nothing, so the rest builds and runs.
#include "mission_catalog.h"
bool g_ceLoadPending, g_ceHide, g_ceFresh; char g_ceStatus[96] = "NOT IN THE PUBLIC SOURCE", g_ceRows[12][96], g_ceDelLabel[48] = "DELETE NEARBY ENEMIES";
float g_ceActive, g_ceDX, g_ceDZ, g_ceDH, g_ceYaw, g_ceWeapon, g_ceHp, g_ceAi, g_ceAct, g_ceActR = 6.f, g_ceSnap = 1.f, g_ceHoff, g_ceSpawn, g_ceSpawnN = 1.f, g_ceDelay, g_ceMove, g_ceDelR = 5.f, g_ceAutoSave = 1.f, g_ceLook, g_cePal, g_ceLabelOn = 1.f, g_ceLinkOn = 1.f;
struct CeLabel { float t[3]; char l1[44], l2[44]; int col; }; CeLabel g_ceLabels[16]; int g_ceLabelN;
const char* g_cePalNames[24] = {"-"}; int g_cePalN = 1;
void gun_items_record(const char*); void ce_scene_record(const char* file) { gun_items_record(file); }
void gun_ce_story(bool) {}
void gun_ce_weapon_edited() {}
const void* gun_ce_char_of_set(const void*) { return nullptr; }
int gun_ce_id_of(const void*) { return -9; }
bool gun_ce_hit_wake(const void*) { return false; }
bool gun_ce_weapon_hidden(const void*) { return false; }
bool gun_ce_turn(float) { return false; }
int gun_ce_room_index(const void*) { return -1; }
const void* gun_ce_room_rt(int) { return nullptr; }
const char* gun_ce_level() { return ""; }
const char* classic_level1350() { return ""; }
bool gun_ce_mode() { return false; }
bool gun_ce_active() { return false; }
void gun_ce_triple() {}
void gun_ce_action(int) {}
void gun_ce_input(uint32_t, bool, bool) {}
const char* gun_ce_strip(char*, size_t, char*, size_t) { return nullptr; }
void gun_ce_delete_row(int) {}
const char* gun_ce_note() { return g_ceStatus; }
int gun_level_mission1057() { return -1; }
#include "pc_link_stub.h"
