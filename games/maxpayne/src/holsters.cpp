bool g_fullStart1432 = false; static double s_fullUntil1432 = -1.0;   /* MPVR_FULL_START_DEV1432 */ static bool s_fullWait1452; static double s_fullWaitEnd1452; static bool s_houseLvl1454; static bool s_ready1455[64], s_readyDual1455[64];   /* > HOLSTER_KEY_COUNT (declared below) */   /* MPVR_FULL_WAIT_DEV1452 */
bool mpvr_hand_other_holds(int h, int except, const char* who);   /* DEV1108 (armory.h) */ bool armory_case_hides_key(int key); bool armory_case_game_put(int h, int key);   /* DEV1291 (armory.h) */
extern bool g_classic936;   /* MPVR_CLASSIC_CAL_1344 */ const char* mpvr_mode_sfx943();   /* DEV943: "_classic" in CLASSIC */
// MPVR_HOLSTERS_0954: physical holsters for Max Payne VR, adapted from Vice City VR (QuestWeaponVR.cpp: holster points on a
// body frame, BuildHolsterMatrix offsets, UpdateHolsterInput grip draw / return by distance).
//
// What is different from Vice City VR:
//  - The body frame does NOT copy the head yaw every frame. A torso heading is estimated from the head with a dead zone and
//    smoothing: looking left or right leaves the holsters where they are; a real turn of the body (the head staying turned
//    beyond the dead zone, or slowly over a few seconds) brings them along. Positions hang from a neck point (eye point moved
//    down and back in the head frame), so walking, ducking and sitting carry them with the body.
//  - Max Payne's engine has ONE active weapon (or one dual pair). A draw switches the game's active weapon with the same
//    native sequence as the weapon test menu (X_Character::setActiveWeapon + character properties), so ammo stays in the
//    game's own arsenal: nothing is duplicated and no inventory of our own exists. Two Berettas (or Ingrams), one per hand,
//    become the game's dual weapon; putting one back leaves the single one in the other hand.
//  - Weapons that are not active are drawn as simple stand-in models at their holsters; the active weapon, once put back,
//    is the game's own model carried to its holster (gun.cpp place_gun).
// Everything is computed in the host's LOCAL tracking space (the same space the VR hands are drawn in).

#include "holsters.h"
#include "menu_discman.h"
#include "holster_defaults.h"
#include <cstdio>

#include <dlfcn.h>
#include <math.h>
#include <string.h>

#include "controls.h"
#include "internal.h"
#include "quat.h"
#include "vr_weapon_test.h"
#include "gun.h"   // MPVR_MIXED_DUAL_0955: second_weapon_*, two-hand grip state
#include "holster_models.h"
#include "mesh_contact.h"   // MPVR_HOLSTER_MODELS_DEV11: the game's weapon models (generated from the original data)
#include "discman_model.h"    // MPVR_DISCMAN_DEV16: Sony Discman D-181 (generated from the user's archive)
#include "music_impl.h"       // MPVR_MUSIC_DEV19
#include "handling_audio.h"   // MPVR_HANDLING_SOUND_0900

static const char kMarker[] = "MPVR_HOLSTERS_0954";   // MPVR_HOLSTER_FIX_0956   // 0.9.5.5: + MPVR_HOLSTER_MODES_0955, invisible holsters, mixed pairs

float g_holsterOn = 1.f;
// Defaults (0.9.5.5): Beretta left hip, Desert Eagle right hip, sawed-off left chest, Ingram right chest,
// pump shotgun on the back. A weapon the player does not own leaves its holster empty.
float g_holsterSlot[HOLSTER_COUNT] = {1.f, 3.f, 4.f, 7.f, 5.f, 0.f};
float g_holsterOff[HOLSTER_COUNT][3]={{0,0,0},{0,0,0},{0,-.15f,-.05f},{0,-.15f,-.05f},{0,0,0},{0,0,0}}; // exact Quest defaults DEV13
float g_holsterVisible = 1.f;   // MPVR_HOLSTER_VIS_0957
const char* g_holsterChoiceNames[HOLSTER_COUNT][HOLSTER_CHOICE_MAX];
float g_holsterChoiceValues[HOLSTER_COUNT][HOLSTER_CHOICE_MAX];
int g_holsterChoiceCount[HOLSTER_COUNT];

// ---- weapon keys ---------------------------------------------------------------------------------------------------------
enum Key { K_EMPTY, K_BERETTA, K_BERETTA2, K_DEAGLE, K_SAWED, K_PUMP, K_JACK, K_INGRAM, K_INGRAM2, K_COLT, K_SNIPER, K_M79,
           K_BAT, K_PIPE, K_OTHER = 99 };
static_assert(K_PIPE + 1 == HOLSTER_KEY_COUNT, "key count");
static const char* const kKeyLabel[HOLSTER_KEY_COUNT] = {"EMPTY", "BERETTA", "BERETTA 2", "DESERT EAGLE", "SAWED-OFF", "PUMP SHOTGUN",
    "JACKHAMMER", "INGRAM", "INGRAM 2", "COLT COMMANDO", "SNIPER RIFLE", "M79", "BASEBALL BAT", "LEAD PIPE"};
static const char* const kKeyMissing[HOLSTER_KEY_COUNT] = {"EMPTY", "BERETTA (NOT OWNED)", "BERETTA 2 (NOT OWNED)",
    "D.EAGLE (NOT OWNED)", "SAWED-OFF (NOT OWNED)", "PUMP (NOT OWNED)", "JACKHAMMER (NOT OWNED)", "INGRAM (NOT OWNED)",
    "INGRAM 2 (NOT OWNED)", "COLT (NOT OWNED)", "SNIPER (NOT OWNED)", "M79 (NOT OWNED)", "BAT (NOT OWNED)", "PIPE (NOT OWNED)"};
static const char* const kKeyGameName[HOLSTER_KEY_COUNT] = {nullptr, "beretta", "beretta", "deserteagle", "sawedshotgun",
    "pumpshotgun", "jackhammer", "ingram", "ingram", "mp5", "sniper", "m79", "baseballbat", "leadpipe"};
static bool key_long(int k) { return k == K_SAWED || k == K_PUMP || k == K_JACK || k == K_COLT || k == K_SNIPER || k == K_M79; }
static bool key_back_only(int k) { return key_long(k) && k != K_SAWED; } // MPVR_SAWED_FRONT_DEV181
static bool key_melee(int k) { return k == K_BAT || k == K_PIPE; }
static int key_pickup_sound(int k) { return k == K_PUMP || k == K_JACK || k == K_COLT || k == K_SNIPER || k == K_M79 ? 1 : 0; }   // MPVR_HANDLING_SOUND_0900: the game's own pickup_rifle / pickup_handgun
static bool key_firearm(int k) { return k > 0 && k < HOLSTER_KEY_COUNT && !key_melee(k); }
static int base925(int k) { return k == K_BERETTA2 ? K_BERETTA : k == K_INGRAM2 ? K_INGRAM : k; }   /* DEV925: one weapon in one hand */
static bool g_pcReset925 = true;   /* DEV925 */
static bool key_automatic(int k) { return k == K_INGRAM || k == K_INGRAM2 || k == K_COLT || k == K_JACK; }   // held trigger keeps firing
static bool key_pair(int a, int b) { return (a == K_BERETTA && b == K_BERETTA2) || (a == K_BERETTA2 && b == K_BERETTA) ||
                                            (a == K_INGRAM && b == K_INGRAM2) || (a == K_INGRAM2 && b == K_INGRAM); }
float g_modFreeHolster = 1.f;   // MODS > REALISTIC > FREE HOLSTERS (MPVR_FREE_HOLSTER_0910)
static int g_slotOv[HOLSTER_COUNT] = {-1, -1, -1, -1, -1, -1};
static bool g_granted[HOLSTER_KEY_COUNT];   // DEV223: weapons the mod gave Max   // the weapon put into each holster by hand (-1 = the configured one)
// MPVR_FRONT_HANDGUNS_DEV180: all storage paths share this rule, including saved settings.
static bool back_slot(int s){return s==HOLSTER_BACK||s==HOLSTER_LEFT_BACK;}
static bool slot_accepts(int s, int k) {
    if (s < 0 || s >= HOLSTER_COUNT || k < 0 || k >= HOLSTER_KEY_COUNT) return false;
    const bool handgun = k == K_BERETTA || k == K_BERETTA2 || k == K_DEAGLE || k == K_INGRAM || k == K_INGRAM2;
    return (!handgun || !back_slot(s)) && (!key_back_only(k) || back_slot(s));
}
static int g_clSlot1348[HOLSTER_COUNT]; static bool g_clSlotOn1348; extern bool g_classic936;   /* MPVR_CLASSIC_EXP_1348 */
static int g_clNo1361 = -1;   /* MPVR_CLASSIC_HOLSTER_1361: the holsters the player set to EMPTY in CLASSIC (bits) */
static void cl_no_io1361(bool save) { char p[600]; snprintf(p, sizeof p, "%s/mpvr_classic_empty1361.txt", g_root); FILE* f = fopen(p, save ? "w" : "r"); if (!save) g_clNo1361 = 0; if (!f) return; if (save) fprintf(f, "%d\n", g_clNo1361); else if (fscanf(f, "%d", &g_clNo1361) != 1 || g_clNo1361 < 0) g_clNo1361 = 0; fclose(f); }
static bool cl_no1361(int s) { if (g_clNo1361 < 0) cl_no_io1361(false); return (g_clNo1361 >> s) & 1; }
static int slot_key(int s) {
    if (s < 0 || s >= HOLSTER_COUNT) return K_EMPTY;
    if (g_classic936 && g_clSlotOn1348 && g_isInGame && *g_isInGame) return g_clSlot1348[s];   /* CLASSIC: what Max owns has a holster */
    const int k = g_modFreeHolster > 0.5f && g_slotOv[s] >= 0 ? g_slotOv[s] : (int)(g_holsterSlot[s] + 0.5f);
    return slot_accepts(s, k) ? k : K_EMPTY;
}

// ---- the game's inventory (exported functions, resolved once; missing ones switch the system off) -----------------------
struct Game {
    void* (*arsenalOf)(const void*) = nullptr;          // X_Character::getWeaponArsenal
    int (*idByName)(const void*, const char*) = nullptr; // X_WeaponArsenal::getWeaponIDByName
    int (*activeId)(const void*) = nullptr;             // X_WeaponArsenal::getActiveWeaponID
    bool (*available)(const void*, int) = nullptr;      // X_Character::isWeaponAvailable
    bool (*canSwitch)(const void*, int) = nullptr;      // X_WeaponArsenal::canSwitchToGun
    bool resolved = false, ok = false;
    const void* player = nullptr;                      // the ids below belong to this player
    int id[HOLSTER_KEY_COUNT], berettaDual = -1, ingramDual = -1;
};
static Game G;
int holster_key_gid1259(int k) { return k > 0 && k < HOLSTER_KEY_COUNT && G.resolved ? G.id[k] : -1; }   /* DEV1259: the game id of a holster key */
static bool game_resolve() {
    if (G.resolved) return G.ok;
    if (!g_lib) return false;   // not loaded yet: try again later
    G.resolved = true;
    G.arsenalOf = (void* (*)(const void*))dlsym(g_lib, "_ZNK11X_Character16getWeaponArsenalEv");
    G.idByName = (int (*)(const void*, const char*))dlsym(g_lib, "_ZNK15X_WeaponArsenal17getWeaponIDByNameEPKc");
    G.activeId = (int (*)(const void*))dlsym(g_lib, "_ZNK15X_WeaponArsenal17getActiveWeaponIDEv");
    G.available = (bool (*)(const void*, int))dlsym(g_lib, "_ZNK11X_Character17isWeaponAvailableEi");
    G.canSwitch = (bool (*)(const void*, int))dlsym(g_lib, "_ZNK15X_WeaponArsenal14canSwitchToGunEi");
    vr_weapon_test::Api& a = vr_weapon_test::api();
    bool equipOk = a.charEquip && a.characterProps && a.propCurrent && a.propNext && a.propSelected && a.propChanged && a.refreshWeaponProperties;
    G.ok = G.arsenalOf && G.idByName && G.activeId && G.available && G.canSwitch && equipOk;
    LOG("%s: game inventory API %s", kMarker, G.ok ? "OK" : "MISSING - holsters off");
    return G.ok;
}
static void* arsenal_of(const void* player) { return player ? G.arsenalOf(player) : nullptr; }
static void game_ids(const void* player) {
    if (G.player == player) return;
    G.player = player;
    void* ar = arsenal_of(player);
    for (int k = 0; k < HOLSTER_KEY_COUNT; k++) G.id[k] = ar && kKeyGameName[k] ? G.idByName(ar, kKeyGameName[k]) : -1;
    G.berettaDual = ar ? G.idByName(ar, "berettadual") : -1;
    G.ingramDual = ar ? G.idByName(ar, "ingramdual") : -1;
    for (int k = 0; k < HOLSTER_KEY_COUNT; k++) if (G.id[k] > 128) G.id[k] = -1;
    if (G.berettaDual > 128) G.berettaDual = -1;
    if (G.ingramDual > 128) G.ingramDual = -1;
    LOG("%s: weapon ids beretta %d dual %d deagle %d sawed %d pump %d jack %d ingram %d dual %d colt %d sniper %d m79 %d bat %d pipe %d",
        kMarker, G.id[K_BERETTA], G.berettaDual, G.id[K_DEAGLE], G.id[K_SAWED], G.id[K_PUMP], G.id[K_JACK], G.id[K_INGRAM], G.ingramDual,
        G.id[K_COLT], G.id[K_SNIPER], G.id[K_M79], G.id[K_BAT], G.id[K_PIPE]);
}
static bool has_id(const void* player, int id) { return player && id >= 0 && G.available(player, id); }
static bool owned(const void* player, int k) {
    switch (k) {
    case K_EMPTY: return false;
    case K_BERETTA: return has_id(player, G.id[K_BERETTA]) || has_id(player, G.berettaDual);
    case K_BERETTA2: return has_id(player, G.berettaDual);
    case K_INGRAM: return has_id(player, G.id[K_INGRAM]) || has_id(player, G.ingramDual);
    case K_INGRAM2: return has_id(player, G.ingramDual);
    default: return k > 0 && k < HOLSTER_KEY_COUNT && has_id(player, G.id[k]);
    }
}

// ---- the menu's choice lists ------------------------------------------------------------------------------------------------
void holster_refresh_choices(bool fullLists) {
    const void* player = nullptr;
    if (!fullLists && game_resolve() && g_isInGame && *g_isInGame) {
        player = player_now();
        if (player) game_ids(player);
    }
    const bool cl1361 = g_classic936 && !fullLists;   /* MPVR_CLASSIC_HOLSTER_1361: the rows show what the holsters really hold; a weapon of another holster may be chosen (they change places) */
    if (cl1361 && player && g_clSlotOn1348) for (int s = 0; s < HOLSTER_COUNT; s++) { const int a = g_clSlot1348[s], c = (int)(g_holsterSlot[s] + 0.5f); if (a != K_EMPTY) g_holsterSlot[s] = (float)a; else if (c > K_EMPTY && c < HOLSTER_KEY_COUNT && owned(player, c)) g_holsterSlot[s] = 0.f; }
    for (int s = 0; s < HOLSTER_COUNT; s++) {
        const int mine = cl1361 ? (int)(g_holsterSlot[s] + 0.5f) : slot_key(s);
        int n = 0;
        for (int k = 0; k < HOLSTER_KEY_COUNT && n < HOLSTER_CHOICE_MAX; k++) {
            if (!slot_accepts(s, k)) continue; // MPVR_FRONT_HANDGUNS_DEV180: also filter full settings lists
            bool usedElsewhere = false;
            for (int o = 0; o < HOLSTER_COUNT; o++) if (!cl1361 && o != s && k != K_EMPTY && slot_key(o) == k) usedElsewhere = true;
            const bool have = !player || k == K_EMPTY || owned(player, k);
            if (k != mine && !fullLists && (usedElsewhere || !have)) continue;   // the full list (start-up) keeps every key for loading
            g_holsterChoiceNames[s][n] = have ? kKeyLabel[k] : kKeyMissing[k];
            g_holsterChoiceValues[s][n] = (float)k;
            n++;
        }
        g_holsterChoiceCount[s] = n;
    }
}
/* MPVR_CLASSIC_HOLSTER_1361: s = the row just changed; -1 = the menu opened (the arrangement now), -2 = the settings were reset. Going through the choices of one holster always starts from the
   arrangement before it, so the other holsters are not mixed up on the way. */
void holster_classic_pick1361(int s) {
    static int cur[HOLSTER_COUNT], base[HOLSTER_COUNT], baseNo, last = -1; static bool have; if (!g_classic936) return; cl_no1361(0);
    auto cfg = [](int i) { const int k = (int)(g_holsterSlot[i] + 0.5f); return slot_accepts(i, k) ? k : (int)K_EMPTY; };
    if (s == -2) { g_clNo1361 = 0; cl_no_io1361(true); }
    if (s < 0 || s >= HOLSTER_COUNT || !have) { have = true; last = -1; for (int i = 0; i < HOLSTER_COUNT; i++) cur[i] = cfg(i); if (s < 0 || s >= HOLSTER_COUNT) return; }
    if (s != last) { last = s; memcpy(base, cur, sizeof base); baseNo = g_clNo1361; }
    const int k = cfg(s), old = base[s]; memcpy(cur, base, sizeof cur); int no = baseNo, from = -1; if (k != K_EMPTY) for (int i = 0; i < HOLSTER_COUNT; i++) if (i != s && cur[i] == k) { from = i; cur[i] = K_EMPTY; }
    cur[s] = k; if (k == K_EMPTY) no |= 1 << s; else no &= ~(1 << s);
    int to = -1; if (old != K_EMPTY && old != k) { if (from >= 0 && slot_accepts(from, old)) to = from; for (int i = 0; i < HOLSTER_COUNT && to < 0; i++) if (i != s && cur[i] == K_EMPTY && !((no >> i) & 1) && slot_accepts(i, old)) to = i; if (to >= 0) cur[to] = old; }
    if (no != g_clNo1361) { g_clNo1361 = no; cl_no_io1361(true); }
    const bool play = g_clSlotOn1348 && g_isInGame && *g_isInGame && game_resolve(); const void* pl = play ? player_now() : nullptr; if (pl) game_ids(pl);
    for (int i = 0; i < HOLSTER_COUNT; i++) { g_holsterSlot[i] = (float)cur[i]; if (pl) g_clSlot1348[i] = cur[i] != K_EMPTY && owned(pl, cur[i]) ? cur[i] : (int)K_EMPTY; }
    LOG("MPVR_CLASSIC_HOLSTER_1361: holster %d: %s -> %s (the one before goes to %d, -1 = no holster); now %d %d %d %d %d %d, kept empty %x, in play %d", s, kKeyLabel[old], kKeyLabel[k], to, cur[0], cur[1], cur[2], cur[3], cur[4], cur[5], no, pl ? 1 : 0); }
void holster_reset_positions() { memcpy(g_holsterOff,holster_defaults::offsets,sizeof g_holsterOff); }
void holster_migrate_positions() {
    char path[600],backup[640];
    snprintf(path,sizeof path,"%s/mpvr_settings.txt",g_root);
    snprintf(backup,sizeof backup,"%s.holster-defaults-v1.bak",path);
    if(FILE* f=fopen(backup,"rb")){fclose(f);return;} // never repeat/overwrite backup
    FILE* f=fopen(path,"rb");if(!f)return;
    if(fseek(f,0,SEEK_END)){fclose(f);return;}const long size=ftell(f);
    if(size<=0 || size>65536 || fseek(f,0,SEEK_SET)){fclose(f);return;}
    std::string raw((size_t)size,'\0');const bool full=fread(&raw[0],1,raw.size(),f)==raw.size();fclose(f);
    std::string updated;if(!full || !holster_defaults::upgrade_legacy(raw,updated))return;
    if(!write_file_atomic(backup,raw.data(),raw.size())){LOG("MPVR_HOLSTER_DEFAULTS_DEV13: backup failed; existing calibration kept");return;}
    const bool saved=write_file_atomic(path,updated.data(),updated.size());
    LOG("MPVR_HOLSTER_DEFAULTS_DEV13: %s; original settings backup %s",saved?"old default positions migrated":"write failed, existing settings kept",backup);
}

// ---- small vector helpers -------------------------------------------------------------------------------------------------
struct V { float x, y, z; };
static V vadd(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static V vsub(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static V vmul(V a, float k) { return {a.x * k, a.y * k, a.z * k}; }
static float vdot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V vcross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static float vlen(V a) { return sqrtf(vdot(a, a)); }
static V vunit(V a) { float l = vlen(a); return l > 1e-6f ? vmul(a, 1.f / l) : V{0, 1, 0}; }
static V qv(const Quat& q, V v) { float a[3] = {v.x, v.y, v.z}, o[3]; qrot(q, a, o); return {o[0], o[1], o[2]}; }
static Quat quat_from_axes(V X, V Y, V Z) {   // columns of the rotation (local -> LOCAL space)
    float m00 = X.x, m01 = Y.x, m02 = Z.x, m10 = X.y, m11 = Y.y, m12 = Z.y, m20 = X.z, m21 = Y.z, m22 = Z.z;
    float tr = m00 + m11 + m22;
    Quat q;
    if (tr > 0.f) { float s = sqrtf(tr + 1.f) * 2.f; q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25f * s}; }
    else if (m00 > m11 && m00 > m22) { float s = sqrtf(1.f + m00 - m11 - m22) * 2.f; q = {0.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s}; }
    else if (m11 > m22) { float s = sqrtf(1.f + m11 - m00 - m22) * 2.f; q = {(m01 + m10) / s, 0.25f * s, (m12 + m21) / s, (m02 - m20) / s}; }
    else { float s = sqrtf(1.f + m22 - m00 - m11) * 2.f; q = {(m02 + m20) / s, (m12 + m21) / s, 0.25f * s, (m10 - m01) / s}; }
    float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (l > 1e-6f) { q.x /= l; q.y /= l; q.z /= l; q.w /= l; }
    return q;
}

// ---- the virtual torso ------------------------------------------------------------------------------------------------------
// Holster points relative to the neck point, torso frame (x right, y up, z forward), metres. Comparable to Vice City VR's
// lateral/vertical/depth tables (which hang from the eyes); the neck sits about 8 cm below and 9 cm behind the eyes.
static const float kHolsterPos[HOLSTER_COUNT][3] = {
    {-0.22f, -0.50f, 0.04f}, {0.22f, -0.50f, 0.04f}, {-0.13f, -0.24f, 0.13f}, {0.13f, -0.24f, 0.13f}, {0.12f, -0.08f, -0.17f}, {-0.12f, -0.08f, -0.17f}};
// Barrel direction of a holstered weapon (torso frame) and the direction its top faces.
static const float kHolsterDir[HOLSTER_COUNT][3] = {
    {0.f, -0.966f, 0.259f}, {0.f, -0.966f, 0.259f}, {0.f, -0.940f, 0.342f}, {0.f, -0.940f, 0.342f}, {-0.45f, -0.88f, -0.15f}, {0.45f, -0.88f, -0.15f}};
static const float kHolsterTop[HOLSTER_COUNT][3] = {
    {0.f, 0.f, 1.f}, {0.f, 0.f, 1.f}, {0.f, 0.f, 1.f}, {0.f, 0.f, 1.f}, {0.f, 0.f, -1.f}, {0.f, 0.f, -1.f}};
static const float kReach[HOLSTER_COUNT] = {0.20f, 0.20f, 0.18f, 0.18f, 0.26f, 0.26f};   // grip distance that draws (m); 0.9.5.6: larger, nearest wins
// Torso heading: a glance aside never turns it; the head staying turned (a real turn of the body) brings it along.
static constexpr float kDeadZone = 0.72f;      // MPVR_TORSO_FOLLOW_0910: rad (41 degrees; was 55): beyond this the torso follows at once
static constexpr float kCatchTau = 0.08f;      // s: how fast it follows the part of a turn beyond the dead zone
static constexpr float kGlance = 0.26f;        // rad (15 degrees): a head turn smaller than this is not a glance aside
static constexpr float kHoldTime = 0.45f;       // s: the head kept turned longer than this means the body turned too
static constexpr float kSettleTau = 0.25f;      // s: how fast the torso then comes round to the head
static constexpr float kDriftTau = 8.0f;       // s: the small rest within 15 degrees is taken out slowly

struct Torso { bool valid, settling; V neck, right, up, fwd; float fx, fz, offTime; double t; };
static Torso T;
struct Holster { V pos, X, Y, Z; Quat q; };    // Z = -barrel direction (controller convention: -z forward), Y = top
static Holster H[HOLSTER_COUNT];

static void update_torso(const HostStereoFrame& sf) {
    const HostStereoEye& e0 = sf.eye[0];
    const HostStereoEye& e1 = sf.eye[1];
    V head = {(e0.pos[0] + e1.pos[0]) * 0.5f, (e0.pos[1] + e1.pos[1]) * 0.5f, (e0.pos[2] + e1.pos[2]) * 0.5f};
    Quat q = {e0.quat[0], e0.quat[1], e0.quat[2], e0.quat[3]};
    V f = qv(q, {0, 0, -1}), u = qv(q, {0, 1, 0});
    // Heading of the face: looking down, the head's up vector points where the face points.
    float hx = f.x + (f.y < 0.f ? -f.y : 0.f) * u.x, hz = f.z + (f.y < 0.f ? -f.y : 0.f) * u.z;
    float hl = sqrtf(hx * hx + hz * hz);
    V neck = hl >= 0.2f ? V{head.x - 0.09f * hx / hl, head.y - 0.08f, head.z - 0.09f * hz / hl} : vadd(head, qv(q, {0.f, -0.08f, 0.09f}));   // MPVR_HOLSTER_STICK_0910
    double t = now_s();
    float dt = T.valid ? (float)(t - T.t) : 0.f;
    if (dt < 0.f || dt > 0.5f) T.valid = false;
    if (T.valid && vlen(vsub(neck, T.neck)) > 0.4f && vlen(vsub(neck, T.neck)) <= 1.0f) T.neck = neck;   // MPVR_JUMP_GUARD_0910
    if (T.valid && vlen(vsub(neck, T.neck)) > 1.0f) T.valid = false;   // recenter or a tracking jump: start again
    if (!T.valid) {
        if (hl < 0.2f) return;
        T.fx = hx / hl; T.fz = hz / hl; T.neck = neck; T.offTime = 0.f; T.settling = false; T.valid = true;
    } else {
        if (hl >= 0.2f) {
            hx /= hl; hz /= hl;
            float d = atan2f(T.fx * hz - T.fz * hx, T.fx * hx + T.fz * hz);   // signed angle torso -> head (about +y)
            float ad = fabsf(d);
            T.offTime = ad > kGlance ? T.offTime + dt : 0.f;
            { static double tl; if (ad > 0.45f && t - tl > 1.0) { tl = t; LOG("MPVR_TORSO_FOLLOW_0910: the head is %.0f deg from the torso (%s, off for %.2f s)", ad * 57.3f, T.settling ? "the torso is coming round" : "a glance", T.offTime); } }
            if (T.offTime > kHoldTime) T.settling = true;   // the body turned: come round fully, not just to the glance limit
            if (ad < 0.05f) T.settling = false;
            float turn = d * (1.f - expf(-dt / (T.settling ? kSettleTau : ad <= kGlance ? kDriftTau : 1e9f)));
            if (ad > kDeadZone) turn += (d > 0 ? 1.f : -1.f) * (ad - kDeadZone) * (1.f - expf(-dt / kCatchTau));
            float c = cosf(turn), s = sinf(turn);
            float nx = T.fx * c - T.fz * s, nz = T.fx * s + T.fz * c;
            float nl = sqrtf(nx * nx + nz * nz);
            T.fx = nx / nl; T.fz = nz / nl;
        }
        float k = 1.f - expf(-dt / 0.02f);   // MPVR_HOLSTER_STICK_0910 (was 0.04)
        (void)0; //   // light smoothing of tracking noise; walking and ducking are followed
        { static V pn; static bool hp; static double tl; if (hp && dt > 0.f && dt < 0.2f) { const float sp = sqrtf((neck.x - pn.x) * (neck.x - pn.x) + (neck.z - pn.z) * (neck.z - pn.z)) / dt; const double tn = now_s();
            if (sp > 0.3f && tn - tl > 0.5) { tl = tn; LOG("MPVR_HOLSTER_TRACK_0910: the head moves %.2f m/s; the neck point lags it by %.3f m (smoothed)", sp, sqrtf((neck.x - T.neck.x) * (neck.x - T.neck.x) + (neck.y - T.neck.y) * (neck.y - T.neck.y) + (neck.z - T.neck.z) * (neck.z - T.neck.z)));
                if (sp > 5.f) LOG("MPVR_HOLSTER_TRACK_0910: JUMP head %.2f %.2f %.2f -> %.2f %.2f %.2f | hand0 %d %.2f %.2f %.2f | hand1 %d %.2f %.2f %.2f", pn.x, pn.y, pn.z, neck.x, neck.y, neck.z,
                    (int)sf.hand[0].valid, sf.hand[0].pos[0], sf.hand[0].pos[1], sf.hand[0].pos[2], (int)sf.hand[1].valid, sf.hand[1].pos[0], sf.hand[1].pos[1], sf.hand[1].pos[2]); } } pn = neck; hp = true; }   // MPVR_HOLSTER_TRACK_0910
        T.neck = vadd(T.neck, vmul(vsub(neck, T.neck), k));
    }
    T.t = t;
    T.fwd = {T.fx, 0.f, T.fz};
    T.up = {0.f, 1.f, 0.f};
    T.right = {-T.fz, 0.f, T.fx};
    auto torso = [](const float v[3]) { return vadd(vadd(vmul(T.right, v[0]), vmul(T.up, v[1])), vmul(T.fwd, v[2])); };
    for (int i = 0; i < HOLSTER_COUNT; i++) {
        float p[3] = {kHolsterPos[i][0] + g_holsterOff[i][0], kHolsterPos[i][1] + g_holsterOff[i][1], kHolsterPos[i][2] + g_holsterOff[i][2]};
        H[i].pos = vadd(T.neck, torso(p));
        V dir = vunit(torso(kHolsterDir[i]));
        V top = torso(kHolsterTop[i]);
        top = vunit(vsub(top, vmul(dir, vdot(top, dir))));
        H[i].Z = vmul(dir, -1.f);
        H[i].Y = top;
        H[i].X = vcross(H[i].Y, H[i].Z);
        H[i].q = quat_from_axes(H[i].X, H[i].Y, H[i].Z);
    }
}

bool holster_menu_frames(const HostStereoFrame& sf, float pos[6][3], float ax[6][9]) {   // DEV357: the holsters in the house (tracking space)
    update_torso(sf); if (!T.valid) return false;
    for (int i = 0; i < HOLSTER_COUNT && i < 6; i++) { pos[i][0] = H[i].pos.x; pos[i][1] = H[i].pos.y; pos[i][2] = H[i].pos.z;
        const V a[3] = {H[i].X, H[i].Y, H[i].Z}; for (int k = 0; k < 3; k++) { ax[i][k * 3] = a[k].x; ax[i][k * 3 + 1] = a[k].y; ax[i][k * 3 + 2] = a[k].z; } }
    return true;
}
// ---- holding state ------------------------------------------------------------------------------------------------------------
// 0.9.5.6 (MPVR_HOLSTER_FIX_0956): a weapon is in a hand ONLY while that hand's grip is held, as in Vice City VR. Letting go anywhere
// puts it back into its own holster; it can always be drawn again from there. (0.9.5.4/0.9.5.5 kept a released weapon "in the hand"
// until the grip was let go exactly at its holster: in CONTROLLER (GRIP) aiming it then hung at the hip, the hand counted as full and
// every holster ignored it - the weapon looked lost.) The game's active weapon follows the hands every frame (sync), so a refused or
// late weapon switch is retried and a fast change of weapons cannot leave the hands and the game out of step.
static int g_hold[2];            // weapon key in each hand (0 = empty hand)
static bool g_stow;              // no hand holds the active weapon: it is shown in the holster of g_stowKey and does not fire
static int g_stowKey;
static bool g_dry[2], g_trigPrev[2];   // MPVR_HANDLING_SOUND_0900: this gripping hand's weapon just ran out of ammo; the trigger last frame
float g_holsterSounds = 2.f, g_dryFireSound = 1.f, g_uziReloadSound = 1.f;   // MODS: HOLSTER SOUNDS 0 OFF 1 ORIGINAL 2 ENHANCED; DRY FIRE / UZI RELOAD 0 ORIGINAL 1 ENHANCED
static HostHand g_lastFrameHands[2];   // MPVR_PAINKILLER_0900
static HostStereoFrame g_sndFrame; void holster_snd_frame(const HostStereoFrame& sf) { g_sndFrame = sf; }   /* DEV657: the house */   // the last frame's head and hands, for the ENHANCED sounds' left / right balance
static int g_pendingId = -1;     // a weapon switch we asked for and have not seen yet
static int g_pendingFrames;
static int g_lastActive = -2;    // the game's active weapon last frame (-2: not seen yet)
static bool g_gripPrev[2];
static double g_gripDownAt[2];   // when the grip was last pressed
static bool g_usedPress[2];      // this grip press already drew or took a weapon
static int g_releaseFrames[2];   // frames the holding hand's grip has been let go (2 = released; one-frame glitches are ignored)
static bool g_active;            // the system is running this frame
static int g_prim = 1;           // two different weapons: the hand with the game's active weapon (set 0); the other hand's is set 1
static const void* g_lastPlayer;

static int home_of(int k) { for (int s = 0; s < HOLSTER_COUNT; s++) if (k != K_EMPTY && slot_key(s) == k) return s; return -1; }
static int default_hand() { return g_weaponHand > 0.5f ? 0 : 1; }
static int single_id(int k) { return k == K_BERETTA2 ? G.id[K_BERETTA] : k == K_INGRAM2 ? G.id[K_INGRAM] : (k > 0 && k < HOLSTER_KEY_COUNT ? G.id[k] : -1); }
static int key_of_id(int id) {
    if (id < 0) return K_EMPTY;
    for (int k = 1; k < HOLSTER_KEY_COUNT; k++) if (k != K_BERETTA2 && k != K_INGRAM2 && G.id[k] == id) return k;
    return K_OTHER;
}
// The weapon the game must have active for what the hands hold now.
extern bool g_storyCine;
static int desired_id(int activeNow) {
    const int a = g_hold[0], b = g_hold[1];
    if (a && b) {
        if (key_pair(a, b)) return (a == K_BERETTA || a == K_BERETTA2) ? G.berettaDual : G.ingramDual;
        const int p = g_hold[g_prim];
        return p == K_OTHER ? activeNow : single_id(p);
    }
    const int k = a ? a : b;
    if (k == K_OTHER) return activeNow;
    if (k) return single_id(k);
    if (activeNow >= 0 && activeNow == G.berettaDual) return G.id[K_BERETTA];   // nothing in the hands: one gun goes into the holster
    if (activeNow >= 0 && activeNow == G.ingramDual) return G.id[K_INGRAM];
    return activeNow;
}
// The game changed the weapon itself (pickup, a level start, a cutscene, out of ammo): a hand that is gripping keeps it, otherwise it
// goes into its holster. A weapon without a holster of its own stays usable in the WEAPON HAND (as without holsters).
static void adopt(int activeId, const bool grip[2]) {
    int holder = g_hold[g_prim] && grip[g_prim] ? g_prim : g_hold[1 - g_prim] && grip[1 - g_prim] ? 1 - g_prim : -1;
    g_hold[0] = g_hold[1] = K_EMPTY;
    g_stow = false;
    if (activeId < 0) return;
    if (activeId == G.berettaDual || activeId == G.ingramDual) {
        const int k1 = activeId == G.berettaDual ? K_BERETTA : K_INGRAM, k2 = activeId == G.berettaDual ? K_BERETTA2 : K_INGRAM2;
        if (grip[0] && grip[1]) { g_hold[default_hand()] = k1; g_hold[1 - default_hand()] = k2; }
        else if (holder >= 0) { g_hold[holder] = k1; g_prim = holder; }
        else { g_stow = true; g_stowKey = home_of(k1) >= 0 ? k1 : k2; }
        return;
    }
    const int key = key_of_id(activeId);
    if (key != K_OTHER && home_of(key) >= 0) {
        if (holder >= 0) { g_hold[holder] = key; g_prim = holder; }
        else { g_stow = true; g_stowKey = key; }
    } else if (holder >= 0) {   // no holster of its own: held while gripped, otherwise in the WEAPON HAND as without holsters
        g_hold[holder] = key; g_prim = holder;
    } else if (key_firearm(key)) {   // MPVR_NO_FLOATER_0910
        g_stow = true; g_stowKey = key;
        LOG("MPVR_NO_FLOATER_0910: the game's active weapon %d has no holster: hidden until a grip takes it", activeId);
    }
}
static void request_equip(const void* player, int id) {
    if (id < 0) return;
    // Explicit draws own the switch before entering the native setters.
    g_pendingId = id;
    g_pendingFrames = 0;
    vr_weapon_test::equip(vr_weapon_test::api(), (void*)player, id);
    LOG("%s: equip weapon id %d (hands %d/%d, stowed %d)", kMarker, id, g_hold[0], g_hold[1], (int)g_stow);
}

// ---- stand-in models ----------------------------------------------------------------------------------------------------------
static constexpr bool kDrawStandIns = false;   // 0.9.5.6: no box stand-ins (user request: no helper polygons)
static HolsterVert g_mesh[48000];   /* MPVR_TWOSIDE_0910: two-sided models */   // MPVR_HOLSTER_MODELS_DEV11: five stored weapon models (at most ~6000 vertices)
static int g_meshN;
static bool s_noRep1275;   /* MPVR_HOLSTER_SHOW_1275: the house shows the game's own models */
struct Box { float c[3], h[3]; V col; float mat; };
static void emit_box(const Holster& f, const Box& b, float lift = 0.f) {
    static const int faces[6][4][3] = {   // each face: 4 corners (signs of x,y,z), outward normal = the axis with equal sign
        {{1, -1, -1}, {1, 1, -1}, {1, 1, 1}, {1, -1, 1}}, {{-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}, {-1, -1, -1}},
        {{-1, 1, -1}, {-1, 1, 1}, {1, 1, 1}, {1, 1, -1}}, {{-1, -1, 1}, {-1, -1, -1}, {1, -1, -1}, {1, -1, 1}},
        {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}}, {{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}}};
    static const float normals[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    if (g_meshN + 36 > (int)(sizeof g_mesh / sizeof *g_mesh)) return;
    auto world = [&](float x, float y, float z) { return vadd(f.pos, vadd(vadd(vmul(f.X, x), vmul(f.Y, y + lift)), vmul(f.Z, z))); };
    for (int fi = 0; fi < 6; fi++) {
        V n = vadd(vadd(vmul(f.X, normals[fi][0]), vmul(f.Y, normals[fi][1])), vmul(f.Z, normals[fi][2]));
        V p[4];
        for (int c = 0; c < 4; c++) p[c] = world(b.c[0] + faces[fi][c][0] * b.h[0], b.c[1] + faces[fi][c][1] * b.h[1], b.c[2] + faces[fi][c][2] * b.h[2]);
        const int ix[6] = {0, 1, 2, 0, 2, 3};
        for (int k : ix) g_mesh[g_meshN++] = {{p[k].x, p[k].y, p[k].z}, {n.x, n.y, n.z}, {b.col.x, b.col.y, b.col.z}, b.mat};
    }
}
static const V kMetal = {0.13f, 0.13f, 0.14f}, kDark = {0.07f, 0.07f, 0.075f}, kWood = {0.33f, 0.19f, 0.09f},
               kLeather = {0.16f, 0.09f, 0.05f}, kSteel = {0.42f, 0.43f, 0.45f};
// A stand-in for weapon key k in the holster frame f (origin at the grip, barrel towards -Z, top +Y).
static void emit_weapon(const Holster& f, int k, bool pouch) {
    auto box = [&](float cx, float cy, float cz, float hx, float hy, float hz, V col, float mat) { emit_box(f, Box{{cx, cy, cz}, {hx, hy, hz}, col, mat}); };
    switch (k) {
    case K_BERETTA: case K_BERETTA2:
        box(0, 0.032f, -0.06f, 0.012f, 0.015f, 0.095f, kMetal, 1); box(0, -0.035f, 0.025f, 0.013f, 0.045f, 0.02f, kDark, 2); break;
    case K_DEAGLE:
        box(0, 0.036f, -0.075f, 0.015f, 0.019f, 0.12f, kSteel, 1); box(0, -0.04f, 0.03f, 0.015f, 0.05f, 0.022f, kDark, 2); break;
    case K_INGRAM: case K_INGRAM2:
        box(0, 0.03f, -0.05f, 0.022f, 0.03f, 0.085f, kDark, 1); box(0, -0.035f, 0.0f, 0.012f, 0.06f, 0.015f, kMetal, 1);
        box(0, 0.03f, -0.16f, 0.008f, 0.008f, 0.03f, kMetal, 1); break;
    case K_SAWED:
        box(0, 0.025f, -0.17f, 0.024f, 0.013f, 0.17f, kMetal, 1); box(0, -0.01f, 0.05f, 0.017f, 0.035f, 0.07f, kWood, 2); break;
    case K_PUMP:
        box(0, 0.03f, -0.30f, 0.013f, 0.013f, 0.30f, kMetal, 1); box(0, 0.012f, -0.32f, 0.02f, 0.017f, 0.07f, kWood, 2);
        box(0, 0.02f, -0.02f, 0.02f, 0.03f, 0.07f, kDark, 1); box(0, -0.01f, 0.18f, 0.02f, 0.045f, 0.13f, kWood, 2); break;
    case K_JACK:
        box(0, 0.03f, -0.22f, 0.017f, 0.017f, 0.22f, kDark, 1); box(0, 0.0f, -0.05f, 0.04f, 0.045f, 0.06f, kMetal, 1);
        box(0, -0.01f, 0.14f, 0.022f, 0.045f, 0.12f, kDark, 2); break;
    case K_COLT:
        box(0, 0.03f, -0.25f, 0.017f, 0.02f, 0.2f, kDark, 1); box(0, 0.025f, 0.0f, 0.02f, 0.035f, 0.08f, kMetal, 1);
        box(0, -0.05f, -0.04f, 0.011f, 0.05f, 0.016f, kMetal, 1); box(0, 0.0f, 0.16f, 0.018f, 0.04f, 0.09f, kDark, 2); break;
    case K_SNIPER:
        box(0, 0.03f, -0.33f, 0.012f, 0.012f, 0.3f, kMetal, 1); box(0, 0.075f, -0.04f, 0.018f, 0.018f, 0.14f, kDark, 1);
        box(0, 0.015f, 0.0f, 0.024f, 0.035f, 0.1f, kWood, 2); box(0, -0.01f, 0.2f, 0.022f, 0.05f, 0.12f, kWood, 2); break;
    case K_M79:
        box(0, 0.03f, -0.18f, 0.027f, 0.027f, 0.17f, kMetal, 1); box(0, 0.0f, 0.12f, 0.02f, 0.045f, 0.13f, kWood, 2); break;
    case K_BAT:
        box(0, 0.0f, -0.25f, 0.03f, 0.03f, 0.25f, kWood, 2); box(0, 0.0f, 0.08f, 0.017f, 0.017f, 0.12f, kWood, 2); break;
    case K_PIPE:
        box(0, 0.0f, -0.18f, 0.014f, 0.014f, 0.28f, kSteel, 1); break;
    default: return;
    }
    // A leather holster around the barrel of handguns at the hips and chest.
    if (pouch && (k == K_BERETTA || k == K_BERETTA2 || k == K_DEAGLE || k == K_INGRAM || k == K_INGRAM2))   // not used since 0.9.5.5 (invisible holsters)
        box(0, 0.028f, -0.10f, 0.02f, 0.024f, 0.075f, kLeather, 2);
}

// ---- MPVR_HOLSTER_MODELS_DEV11: every stored weapon visible in its own holster ----------------------------------------------
// Cause of "only one weapon on the body": the game has a model only for the ACTIVE weapon (its two weapon sets); a weapon put back
// was the active weapon's own object moved to its holster, and every other stored weapon had no object at all (the box stand-ins were
// switched off in 0.9.5.6). Now each holster draws the game's own model of its weapon (weapons/<name>/<name>_lod0.kf2 + textures,
// converted into holster_models.h) with the VR hands' renderer. Only drawing: holster positions, grips, draws, ammo, weapon switching
// and the game's weapon objects are unchanged. HOLSTERS > WEAPON VISIBILITY switches all of them on/off.
static int g_groundBase;   // MPVR_GROUND_GUN_0910 (below)
struct Spare { int key = 0, hand = -1, slot = -1; };
static const int kNSp = 32;   // DEV277
static bool g_loadoutOn;   // DEV577: a menu loadout was given: its holsters stay until the player is back in the menu
static Spare g_sp[kNSp];   // DEV267: spare weapons (a third and a fourth pistol): WORLD (hand and slot -1), HELD (hand), HOLSTERED (slot)
static int sp_in_hand(int h) { for (int i = 0; i < kNSp; i++) if (g_sp[i].key && g_sp[i].hand == h) return i; return -1; }
int g_loadoutVar1257; static int g_locKey1257[8], g_locVar1257[8], g_wvStk1257[HOLSTER_KEY_COUNT][4], g_wvN1257[HOLSTER_KEY_COUNT];   /* MPVR_HOLSTER_VAR_DEV1257: the weapon (its variant: 1 Anton, 2 flintlock, 3 AKM, 4 revolver, 0 the base) in each holster (0-5) and hand (6, 7); thrown / dropped ones per key */
int armory_case_var1303(int k);   /* MPVR_DBL_CASE_VAR_DEV1303 */
/* MPVR_CLASSIC_EXP_1348: CLASSIC: every weapon is the game's own model (THE GAME ... variants, their own grips) */
extern bool g_classic936; bool classic_orig1348();
static int cl_var1348(int k) { static const int v[14] = {0, 9, 9, 10, 15, 14, 17, 11, 11, 12, 13, 16, 0, 0}; return k > 0 && k < 14 && classic_orig1348() ? v[k] : 0; }
int holster_hand_var1257(int h) { if (g_classic936) return h >= 0 && h < 2 ? cl_var1348(g_hold[h]) : 0; return h >= 0 && h < 2 && g_hold[h] > 0 && g_locKey1257[6 + h] == g_hold[h] ? g_locVar1257[6 + h] : 0; }
static int slot_key(int s); int holster_slot_var1257(int s) { if (g_classic936) return s >= 0 && s < 6 ? cl_var1348(slot_key(s)) : 0; return s >= 0 && s < 6 ? g_locVar1257[s] : 0; }
int holster_world_var1257(int k) { if (g_classic936) return cl_var1348(k); return k > 0 && k < HOLSTER_KEY_COUNT && g_wvN1257[k] > 0 ? g_wvStk1257[k][g_wvN1257[k] - 1] : 0; }
static void wv_push1257(int k, int v) { if (k <= 0 || k >= HOLSTER_KEY_COUNT) return; int& n = g_wvN1257[k]; if (n >= 4) { for (int i = 0; i < 3; i++) g_wvStk1257[k][i] = g_wvStk1257[k][i + 1]; n = 3; } g_wvStk1257[k][n++] = v; }
int g_casePendV1305[2] = {-1, -1}; static int g_caseTakeV1305[2] = {-1, -1}; static bool g_casePut1305[2];   /* MPVR_CASE_VAR_DEV1305: the case object's variant for the hand / the hand put it back */
static int g_catchVar1332[2] = {-1, -1}, g_catchKey1332[2]; static double g_catchT1332[2] = {-10.0, -10.0};   /* MPVR_OWN_VAR_1332 */
int holster_loc_var1332(int h, int k) { if (g_classic936) return cl_var1348(k); return h >= 0 && h < 2 && g_locKey1257[6 + h] == k ? g_locVar1257[6 + h] : -1; }
void holster_catch_var1332(int h, int k, int v) { if (h < 0 || h > 1) return; g_catchVar1332[h] = v; g_catchKey1332[h] = k; g_catchT1332[h] = now_s(); }
static int wv_pop1257(int k) { if (k <= 0 || k >= HOLSTER_KEY_COUNT || g_wvN1257[k] <= 0) return 0; return g_wvStk1257[k][--g_wvN1257[k]]; }
static void var_reset1257() { for (int i = 0; i < 8; i++) g_locKey1257[i] = g_locVar1257[i] = 0; for (int k = 0; k < HOLSTER_KEY_COUNT; k++) g_wvN1257[k] = 0; }
static int sp_in_slot(int s) { for (int i = 0; i < kNSp; i++) if (s >= 0 && g_sp[i].key && g_sp[i].slot == s) return i; return -1; }
static int sp_group_first(int k) { return (k == K_BERETTA || k == K_BERETTA2) ? K_BERETTA : (k == K_INGRAM || k == K_INGRAM2) ? K_INGRAM : 0; }   // DEV277: the game's pairs count as one kind
static int sp_cap(int key) { return sp_group_first(key) ? 4 : 5; }   // DEV277: six of a kind: the pair + 4, or the own one + 5
static int sp_kind_count(int key) { int n = 0; for (int i = 0; i < kNSp; i++) if (g_sp[i].key && (sp_group_first(g_sp[i].key) ? sp_group_first(g_sp[i].key) == sp_group_first(key) : g_sp[i].key == key)) n++; return n; }
static int sp_free_for(int key) { if (sp_kind_count(key) >= sp_cap(key)) return -1; for (int i = 0; i < kNSp; i++) if (!g_sp[i].key) return i; return -1; }
#define g_spareKey g_sp[0].key
#define g_spareHand g_sp[0].hand
#define g_spareSlot g_sp[0].slot   // MPVR_SPARE_0910: a second weapon of a kind the player has (in a hand, a holster or the world)
void holster_reset_slots() { for (int o = 0; o < HOLSTER_COUNT; o++) g_slotOv[o] = -1; LOG("MPVR_CHEAT_SLOTS_0910: the holsters are filled again as configured"); }   // vr_weapon_test.h
static double g_groundT[2]; static int g_groundKey[2];   /* MPVR_BODY_AMMO_0910: the weapon each hand took from the ground */ static int g_extraKey[2];   // MPVR_REAL_PICK_0910: this hand holds one more weapon of a kind Max has (his weapon of that kind for the game)
static bool g_modelStow;   // this frame the stowed active weapon is one of the models (its game object is hidden, gun.cpp)
bool g_remFrWorld1331[64], g_frWorld1331;   /* MPVR_GAME_REST_DRAW_1331: the frame is a weapon lying / flying in the world */
bool g_remFrBody1233[64], g_frBody1233;   /* MPVR_ANTON_BACK_1233: the frame is a holster on the body */
float g_remFr[64][13]; int g_remNFr, g_remFrBase = -1; bool g_remFrAnton[64]; int g_remFrVar[64]; int armory_variant_key(int); int g_frAntonCtx = -1;   /* DEV1189: g_frAntonCtx = the variant (-1 = by the key) */ bool armory_anton_game();   /* DEV1170: the frame is Anton's shotgun */   // DEV366 / DEV368: HD model frames this frame (tracking space) + the model
extern float g_repOn[10]; extern bool g_repReady[10]; int armory_rep_of(int key);
static bool emit_model(const Holster& f, int k) {
    if (const int rp = armory_rep_of(k); !s_noRep1275 && rp >= 0 && rp < 10 && g_repOn[rp] > 0.5f && g_repReady[rp]) {   // DEV366 / DEV368
        if (g_remNFr < 64) { float* d = g_remFr[g_remNFr++]; const V v[4] = {f.pos, f.X, f.Y, f.Z}; for (int i = 0; i < 4; i++) { d[i * 3] = v[i].x; d[i * 3 + 1] = v[i].y; d[i * 3 + 2] = v[i].z; } d[12] = (float)rp; { const int v1189 = g_classic936 ? cl_var1348(k) : g_frAntonCtx > 0 ? g_frAntonCtx : 0;   /* DEV1257: the weapon's own variant (its holster, hand or throw), never one per key */ g_remFrVar[g_remNFr - 1] = v1189; g_remFrAnton[g_remNFr - 1] = v1189 == 1; g_remFrBody1233[g_remNFr - 1] = g_frBody1233; g_remFrWorld1331[g_remNFr - 1] = g_frWorld1331; }   /* MPVR_ANTON_BACK_1233 */   /* MPVR_VARIANT_DEV1189 */ } return true; }
    if (k <= 0 || k >= (int)(sizeof holster_models::kModel / sizeof *holster_models::kModel)) return false;
    const holster_models::Model& m = holster_models::kModel[k];
    if (m.count <= 0 || g_meshN + 2 * m.count > (int)(sizeof g_mesh / sizeof *g_mesh)) return false;   // MPVR_TWOSIDE_0910: both sides
    for (int i = 0; i < m.count; i++) {
        const holster_models::Vert& s = holster_models::kVerts[m.first + i];
        const V p = vadd(f.pos, vadd(vadd(vmul(f.X, s.p[0]), vmul(f.Y, s.p[1])), vmul(f.Z, s.p[2])));
        const V n = vadd(vadd(vmul(f.X, s.n[0]), vmul(f.Y, s.n[1])), vmul(f.Z, s.n[2]));
        const float* slot = holster_models::kSlot[s.slot];
        g_mesh[g_meshN++] = {{p.x, p.y, p.z}, {n.x, n.y, n.z}, {slot[0], slot[1], slot[2]}, 5.f, {s.uv[0], s.uv[1]}};
    }
    const int b0 = g_meshN - m.count;   // MPVR_TWOSIDE_0910: the same triangles seen from behind (opposite winding and normal)
    for (int i = 0; i + 2 < m.count; i += 3) {
        HolsterVert t[3] = {g_mesh[b0 + i], g_mesh[b0 + i + 2], g_mesh[b0 + i + 1]};
        for (HolsterVert& q : t) for (float& x : q.n) x = -x;
        for (int j = 0; j < 3; j++) g_mesh[g_meshN + i + j] = t[j];
    }
    g_meshN += m.count;
    // MPVR_STRIP_CROSS_0910: flat horizontal strips of the model (the pump shotgun's magazine tube / fore-end: flat in Y, a band only from
    // above) also get a copy turned 90 degrees about the barrel line (both sides): seen from the side (a gun lying on its side, in a
    // holster) they are not edge-on any more
    for (int i = 0; i + 2 < m.count; i += 3) {
        const holster_models::Vert* t3[3] = {&holster_models::kVerts[m.first + i], &holster_models::kVerts[m.first + i + 1], &holster_models::kVerts[m.first + i + 2]};
        float y0 = t3[0]->p[1], y1 = y0, x0 = t3[0]->p[0], x1 = x0;
        for (auto* v : t3) { y0 = fminf(y0, v->p[1]); y1 = fmaxf(y1, v->p[1]); x0 = fminf(x0, v->p[0]); x1 = fmaxf(x1, v->p[0]); }
        if (y1 - y0 > 0.003f || x1 - x0 < 0.008f) continue;
        if (g_meshN + 6 > (int)(sizeof g_mesh / sizeof *g_mesh)) break;
        const float xc = 0.5f * (x0 + x1), yc = 0.5f * (y0 + y1);
        HolsterVert q[3];
        for (int j = 0; j < 3; j++) {
            const holster_models::Vert& s = *t3[j];
            const float lp[3] = {xc - (s.p[1] - yc), yc + (s.p[0] - xc), s.p[2]}, ln[3] = {-s.n[1], s.n[0], s.n[2]};   // turned 90 degrees about Z
            const V p = vadd(f.pos, vadd(vadd(vmul(f.X, lp[0]), vmul(f.Y, lp[1])), vmul(f.Z, lp[2])));
            const V n = vadd(vadd(vmul(f.X, ln[0]), vmul(f.Y, ln[1])), vmul(f.Z, ln[2]));
            const float* slot = holster_models::kSlot[s.slot];
            q[j] = {{p.x, p.y, p.z}, {n.x, n.y, n.z}, {slot[0], slot[1], slot[2]}, 5.f, {s.uv[0], s.uv[1]}};
        }
        g_mesh[g_meshN++] = q[0]; g_mesh[g_meshN++] = q[1]; g_mesh[g_meshN++] = q[2];
        for (int j : {0, 2, 1}) { HolsterVert r = q[j]; for (float& x : r.n) x = -x; g_mesh[g_meshN++] = r; }   // and its back
    }
    if (k == 5 && g_meshN + 600 <= (int)(sizeof g_mesh / sizeof *g_mesh)) {   // MPVR_PUMP_TUBES_0910: the pump shotgun's barrel and magazine tube as real tubes
        // (in its model they are long thin triangles that meet in a point at the receiver: a line from most sides; measured: barrel on top
        // at y 0.07, the magazine tube under it at y 0.034 inside the fore-end, receiver front at z -0.24, muzzle at z -0.70)
        static float uvb[2]; static int slotb = -1;
        if (slotb < 0) { slotb = 0; for (int i = 0; i < m.count; i++) { const holster_models::Vert& s = holster_models::kVerts[m.first + i]; if (s.p[2] < -0.68f) { uvb[0] = s.uv[0]; uvb[1] = s.uv[1]; slotb = s.slot; break; } } }
        const float* slot = holster_models::kSlot[slotb];
        auto put = [&](float x, float y, float z, float nx, float ny) {
            const V p = vadd(f.pos, vadd(vadd(vmul(f.X, x), vmul(f.Y, y)), vmul(f.Z, z)));
            const V n = vadd(vmul(f.X, nx), vmul(f.Y, ny));
            return HolsterVert{{p.x, p.y, p.z}, {n.x, n.y, n.z}, {slot[0], slot[1], slot[2]}, 5.f, {uvb[0], uvb[1]}};
        };
        auto tube = [&](float cy, float r, float z0, float z1) {
            for (int i = 0; i < 12; i++) {
                const float a0 = 6.2831853f * i / 12, a1 = 6.2831853f * (i + 1) / 12, c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
                const HolsterVert A = put(r * c0, cy + r * s0, z0, c0, s0), B = put(r * c1, cy + r * s1, z0, c1, s1), C = put(r * c1, cy + r * s1, z1, c1, s1), D = put(r * c0, cy + r * s0, z1, c0, s0);
                for (const HolsterVert& v : {A, B, C, A, C, D}) g_mesh[g_meshN++] = v;
                for (HolsterVert v : {A, C, B, A, D, C}) { for (float& x : v.n) x = -x; g_mesh[g_meshN++] = v; }   // both sides
            }
        };
        tube(0.072f, 0.011f, -0.24f, -0.70f);   // barrel
        tube(0.034f, 0.014f, -0.24f, -0.60f);   // magazine tube
    }
    return true;
}

// ---- MPVR_DISCMAN_DEV16: Sony Discman D-181 as a separate holdable object on the belt (front, centre) ---------------------------
// Not a weapon: no game state, ammo, weapon switch or shot is involved; the weapon holsters, their positions and controls are untouched.
// Its slot follows the virtual torso like the holsters (not the gaze). A grip pressed with an empty hand within reach of the slot takes it
// (a weapon holster that is closer to the hand still wins); while the grip is held it stays rigidly in that hand, so turning the wrist turns
// it; letting go anywhere puts it back into the slot. Drawing only: material 6 with its own texture (vr_hands.h).
static const float kDiscmanPos[3] = {0.f, -0.49f, 0.15f};       // from the neck, torso frame (x right, y up, z forward): belt, centre front
static const float kDiscmanReach = 0.11f;                        // simple collision: a sphere of 11 cm around the slot centre
static const float kDiscmanHold[3] = {0.f, 0.025f, -0.045f};    // held: body centre from the grip point, controller frame (x right, y up, z back)
int holster_lt_hand();   // DEV631
static int g_ltHand = -1;   // DEV609: the lighter in a hand
static int g_dmHand = -1;          // the hand that holds the Discman (grip held), -1 = in its slot
static int g_dmReleaseFrames;
static bool g_dmSlotOk; float g_dmBody1192 = 0.f;   /* MPVR_GAME_BELT_1353: off until the player turns it on */   /* MPVR_DISCMAN_BODY_1192: SETTINGS > AUDIO > DISCMAN ON THE BODY */
static V g_dmSlot, g_dmUp, g_dmFwd;
// MPVR_PAINKILLER_0900: a physical painkiller bottle in its own belt slot right of the Discman. Grip at the slot takes it; at the mouth the game's
// own painkiller button is pressed once (only with a painkiller in the inventory and below full health); letting go puts it back.
float g_pkOff[3] = {0.f, 0.f, 0.f}, g_pkRot[3] = {0.f, 0.f, 0.f};   // HOLSTER POSITIONS: slot offset (m, torso frame) and turn (degrees)
double g_pkPressUntil;   // controls.cpp: the game's painkiller button is held until then
static const float kPkPos[3] = {0.12f, -0.49f, 0.13f};   // from the neck, torso frame: belt, right of the Discman
static const float kPkReach = 0.09f;
static int g_pkHand = -1, g_pkReleaseFrames;
static bool g_pkSlotOk;
static V g_pkSlot, g_pkX, g_pkY, g_pkZ;   // the slot and the bottle's axes there
static double g_pkNext;   // no second dose before then
// MPVR_THROW_0900: a thrown weapon (its model only; the game holds it as stowed) and the hands' motion that throws it.
static struct { bool on; int key; V pos, vel, X, Y, Z, w; double t0; } g_fly;
bool holster_mouth(float* out) { const HostStereoFrame& sf = g_sndFrame; if (!sf.valid) return false; const HostStereoEye& e0 = sf.eye[0]; const HostStereoEye& e1 = sf.eye[1]; const Quat hq = {e0.quat[0], e0.quat[1], e0.quat[2], e0.quat[3]}; const V head = {(e0.pos[0] + e1.pos[0]) * 0.5f, (e0.pos[1] + e1.pos[1]) * 0.5f, (e0.pos[2] + e1.pos[2]) * 0.5f}; const V m = vadd(head, qv(hq, {0.f, -0.08f, -0.07f})); memcpy(out, &m, 12); return true; }   // DEV660
void holster_gren_snd(int boom, float gain, float pan) { const int c = hsnd::CASEOPEN - (boom ? 1 : 2);   /* DEV1266: the grenade stays the 2 clips before the case */ if (!hsnd::ready()) { hsnd::play(c, 0.f, 0.f); return; } hsnd::play_at(c, gain * sqrtf(1.f - pan * 0.8f), gain * sqrtf(1.f + pan * 0.8f), pan, 0.f); }   // DEV660
float g_modThrow = 1.f;   // MODS > REALISTIC > WEAPON THROWING (MPVR_MOD_TOGGLES_0910)
static V g_handPos[2], g_handVel[2], g_handW[2], g_handAx[2][3];
static V g_velPeak[2], g_relVel[2], g_relW[2]; static double g_peakT[2];   // MPVR_THROW_PEAK_0910
static double g_handT[2];
static bool g_handHave[2];
static float g_neckTop = -1e9f;   // the highest neck seen (standing): the floor is 1.45 m below it
static V pk_turn(V v, V k, float deg);
static int g_barrelHoldKey = K_EMPTY; // MPVR_FRONT_GRIP_DEV187: bind the captured hold to its weapon
bool gun_transfer_forehold(int from,int to,int weapon);
static int g_reequip756 = -1; static double g_reequipT756, g_cine757 = -10.0;   // DEV756
void holster_barrel_hold(int h, int key);   /* DEV658 (below) */ int g_barrelHoldHand = -1;   // MPVR_BARREL_HOLD_0910: the hand holding a long gun by its barrel (-1: none)
float g_modPutDown = 1.f;   // MODS > REALISTIC > PUT WEAPONS DOWN (MPVR_PUTDOWN_0910)
static V grip_point(const HostHand& h);
static void holster_sound(bool draw, int key, int hand);
static void throw_track_hands(const HostStereoFrame& sf, double now) {
    for (int h = 0; h < 2; h++) {
        if (!sf.hand[h].valid) { g_handHave[h] = false; continue; }
        const Quat q = {sf.hand[h].quat[0], sf.hand[h].quat[1], sf.hand[h].quat[2], sf.hand[h].quat[3]};
        const V p = grip_point(sf.hand[h]);
        const V ax[3] = {qv(q, {1.f, 0.f, 0.f}), qv(q, {0.f, 1.f, 0.f}), qv(q, {0.f, 0.f, 1.f})};
        const float dt = (float)(now - g_handT[h]);
        if (g_handHave[h] && dt > 0.003f && dt < 0.1f) {
            const V v = vmul(vsub(p, g_handPos[h]), 1.f / dt);
            V w = vmul(vadd(vadd(vcross(g_handAx[h][0], ax[0]), vcross(g_handAx[h][1], ax[1])), vcross(g_handAx[h][2], ax[2])), 0.5f / dt);   // small-angle spin
            g_handVel[h] = vadd(vmul(g_handVel[h], 0.4f), vmul(v, 0.6f));
            const float angularKeep=expf(-dt/.025f); // DEV190: fixed 25 ms smoothing, independent of refresh rate
            g_handW[h] = vadd(vmul(g_handW[h], angularKeep), vmul(w, 1.f-angularKeep));
            if (vlen(g_handVel[h]) > vlen(g_velPeak[h]) || now - g_peakT[h] > 0.12) { g_velPeak[h] = g_handVel[h]; g_peakT[h] = now; }   // MPVR_THROW_PEAK_0910
        }
        g_handPos[h] = p; for (int k = 0; k < 3; k++) g_handAx[h][k] = ax[k]; g_handT[h] = now; g_handHave[h] = true;
    }
}
static void throw_update(double now, int activeKey) { if (g_fly.on) { g_fly.on = false; holster_sound(false, g_fly.key, -1); } (void)now; (void)activeKey; }
// MPVR_THROW_WORLD_0910 (gun.cpp): thrown weapons in the game world
bool gun_throw(const HostHand& hand, int hi, int key, const float p[3], const float v[3], const float X[3], const float Y[3], const float Z[3], const float w[3], bool spare = false);
int gun_catch(const float gp[3], bool* spare, int hand); bool gun_forehold_at_handle(int from, int to);   // DEV659
extern float g_modThrowWorld;   // MODS > REALISTIC > THROWN WEAPONS STAY: one of two weapons can be thrown too
bool gun_thrown(int key);
static V pk_turn(V v, V k, float deg) {   // v turned about the unit axis k
    const float a = deg * 0.0174533f, c = cosf(a), s = sinf(a);
    return vadd(vadd(vmul(v, c), vmul(vcross(k, v), s)), vmul(k, vdot(k, v) * (1.f - c)));
}
// MPVR_DISCMAN_DEV17: the Discman is NOT put into the per-frame vertex list any more (DEV 0.16 copied and transformed its 37188 vertices
// every frame and uploaded them for each eye - that was the stutter). Its geometry is handed to the renderer once (discman_geometry) and
// kept in a static GPU buffer; each frame only this pose is passed (centre + where the model's X, Y, Z axes point, LOCAL space) and the
// vertex shader places it. Model frame: +Z = lid, +Y = hinge end, -Y = front edge (display).
static bool g_dmDraw;
static DiscmanDraw g_dmPose;
static bool g_dmMenuActive,g_dmMenuDraw;
static DiscmanDraw g_dmMenuPose;
static bool g_dmPlaced, g_dmPLoaded; static float g_dmPR[9], g_dmPP[3];   // DEV436: the house Discman put down somewhere (scene space, row-major R)
void books_track_to_scene(const float* Rt, const float* pt, float* Rs, float* ps); void books_scene_to_track(const float* Rs, const float* ps, float* Rt, float* pt);   // menu_books.h
static void dm_place_io(bool save) { char p[600]; snprintf(p, sizeof p, "%s/mpvr_discman.txt", g_root);
    if (save) { FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "%d", g_dmPlaced ? 1 : 0); for (float v : g_dmPR) fprintf(f, " %g", v); for (float v : g_dmPP) fprintf(f, " %g", v); fprintf(f, "\n"); fclose(f); return; }
    FILE* f = fopen(p, "r"); if (!f) return; int on = 0; float* r = g_dmPR; if (fscanf(f, "%d %f %f %f %f %f %f %f %f %f %f %f %f", &on, r, r + 1, r + 2, r + 3, r + 4, r + 5, r + 6, r + 7, r + 8, g_dmPP, g_dmPP + 1, g_dmPP + 2) == 13) g_dmPlaced = on != 0; fclose(f); }
void holster_menu_discman_reset() { g_dmPlaced = false; dm_place_io(true); LOG("MPVR_DISCMAN_DEV436: back on the belt"); }
void arms_cal_follow(HostHand* hh); static HostHand adj_hand982(const HostHand* hs, int h) { HostHand a[2] = {hs[0], hs[1]}; arms_cal_follow(a); return a[h]; }   /* DEV982: the hand as what it holds is drawn from it */
static menu_discman::State g_dmMenuState;
void itemgrip_xform(int type, int h, const float* O, const float* HX, const float* HY, const float* HZ, float scale, float* P, float (*A)[3]);   // armory.h (DEV555)
static void dm_grip(int hand, const HostHand& h, V hx, V hy, V hz, V& c, V& ax, V& ay, V& az) {   // DEV555: its place in the palm (item grip 33)
    float P[3] = {c.x, c.y, c.z}, A[3][3] = {{ax.x, ax.y, ax.z}, {ay.x, ay.y, ay.z}, {az.x, az.y, az.z}}; const float HX[3] = {hx.x, hx.y, hx.z}, HY[3] = {hy.x, hy.y, hy.z}, HZ[3] = {hz.x, hz.y, hz.z};
    itemgrip_xform(33, hand, h.pos, HX, HY, HZ, 1.f, P, A); c = {P[0], P[1], P[2]}; ax = {A[0][0], A[0][1], A[0][2]}; ay = {A[1][0], A[1][1], A[1][2]}; az = {A[2][0], A[2][1], A[2][2]};
}
static void set_discman_pose(V c, V ax, V ay, V az) {
    g_dmPose = {{c.x, c.y, c.z}, {ax.x, ax.y, ax.z}, {ay.x, ay.y, ay.z}, {az.x, az.y, az.z}};
    g_dmDraw = true;
}

// ---- per frame ------------------------------------------------------------------------------------------------------------------
static V grip_point(const HostHand& h) {   // the hand's grip, a little behind and below the aim pose
    Quat q = {h.quat[0], h.quat[1], h.quat[2], h.quat[3]};
    return vadd(V{h.pos[0], h.pos[1], h.pos[2]}, qv(q, {0.f, -0.015f, 0.06f}));
}
// The free hand is at the long gun held by `main` (the fore-end, along the barrel): it is the existing two-hand grip, never a draw.
static bool at_long_gun(const HostHand& main, V gp) {
    if (!main.valid) return false;
    Quat q = {main.quat[0], main.quat[1], main.quat[2], main.quat[3]};
    V a = {main.pos[0], main.pos[1], main.pos[2]}, d = qv(q, {0.f, 0.f, -1.f});
    float t = vdot(vsub(gp, a), d);
    t = t < 0.f ? 0.f : t > 0.65f ? 0.65f : t;
    return vlen(vsub(gp, vadd(a, vmul(d, t)))) < 0.14f;
}
// The holster the hand is at, by its real position: the nearest holster point within reach. The back holster is reached over the
// shoulder, where controller tracking is weakest: any grip behind the shoulders (behind the neck, above the chest) is the back.
int armory_case_back_slot1320();   /* MPVR_CASE_SLOT_DEV1320 (armory.h) */
bool sword1226_claims(int h);   /* MPVR_SWORD_CLAIM_1226 */
static int holster_at(V gp) {
    V rel = vsub(gp, T.neck);
    const float x = vdot(rel, T.right), y = vdot(rel, T.up), z = vdot(rel, T.fwd);
    // MPVR_SHOULDER_ZONE_DEV185: measured grip x=-.186/-.182, y=.138/.104, z=.042/.118.
    // Extend only the upper shoulder reach; keep the model pose and low front slots unchanged.
    const float backLimit = -0.02f + g_holsterOff[HOLSTER_BACK][2] * 0.5f;
    const bool behind = z < backLimit && y > -0.30f && y < 0.30f;
    const bool shoulder = z < backLimit + 0.18f && y > -0.05f && y < 0.30f;
    const int caseSl = armory_case_back_slot1320();
    if ((behind || shoulder) && fabsf(x) < 0.45f) { const int bs = x<0.f?HOLSTER_LEFT_BACK:HOLSTER_BACK; if (bs == caseSl) { static double lg; if (now_s() - lg > 2.0) { lg = now_s(); LOG("MPVR_CASE_SLOT_DEV1320: holster %d is under the case: no weapon there", bs); } return -1; } return bs; }
    int best = -1;
    float bestD = 1e9f;
    for (int s = 0; s < HOLSTER_COUNT; s++) {
        if(back_slot(s) && ((s==HOLSTER_LEFT_BACK)!=(x<0.f)))continue; // never draw through the opposite shoulder
        if (s == caseSl) continue;   /* MPVR_CASE_SLOT_DEV1320 */
        const float d = vlen(vsub(gp, H[s].pos));
        if (d <= kReach[s] && d < bestD) { bestD = d; best = s; }
    }
    return best;
}

// MPVR_MUSIC_DEV19: while a hand holds the Discman (in play, music on) X = previous, Y = next, left stick click = play / pause. One press = one action
// (a button already down when the Discman was taken is no press). Those buttons are hidden from the game meanwhile and until they are let go, so they never
// also do their normal jobs; the stick's movement and everything else is untouched. Runs once per frame from holster_update.
static uint32_t g_dmMask;
bool music_playing_now(); float music_seconds(); int music_current(); float g_dmDispOn = 1.f, g_dmDispSize = 100.f, g_dmDispOff[3] = {0.f, 0.f, 0.f}, g_dmDispTouch = 0.6f, g_dmDispTilt = 20.f; void gun_dm_put(const DiscmanDraw&); void gun_dm_clear(); bool gun_dm_pose(DiscmanDraw*); static bool g_dmPutOn;   // DEV649
static bool g_dmDisp; static int g_dmSel; extern bool g_lighterStickBusy;
static bool dm_display_input(const HostInput& in, int hand) {   // DEV649: true while the display takes over; hidden: nothing here touches the classic controls
    static bool restP[2], aP, xP; static double restT[2], stickT; static int stickDir; const double t = now_s(); if (hand < 0 || hand > 1) return false;
    const bool rest = host_thumbrest(hand); if (rest && !restP[hand]) restT[hand] = t; const bool brush = !rest && restP[hand] && g_dmDispOn > 0.5f && g_dmDispTouch > 0.01f && t - restT[hand] < g_dmDispTouch; restP[hand] = rest;
    if (brush) { g_dmDisp = !g_dmDisp; host_haptic(15); aP = xP = true; stickDir = 0; if (g_dmDisp) g_dmSel = music_current(); LOG("MPVR_DISCMAN_DISPLAY_DEV649: %s", g_dmDisp ? "shown" : "hidden"); }
    if (g_dmDispOn < 0.5f) g_dmDisp = false; if (!g_dmDisp) return false;
    const int n = music_track_count(); if (n > 0) { const float y = in.axes[hand * 2 + 1];   /* MPVR_DISCMAN_HAND_1267: the holding hand's stick */ const int dir = y < -0.6f ? -1 : y > 0.6f ? 1 : 0; if (dir != stickDir || (dir != 0 && t > stickT)) { if (dir != 0) { g_dmSel = ((g_dmSel + dir) % n + n) % n; host_haptic(8); stickT = t + (dir != stickDir ? 0.4 : 0.15); } stickDir = dir; } } if (g_dmSel >= n) g_dmSel = 0;
    const bool a = (in.buttons & (hand == 1 ? 1u : 4u)) != 0, x = false; if (((a && !aP) || (x && !xP)) && n > 0) { if (g_dmSel != music_current()) { const bool was = music_playing_now(); music_select(g_dmSel); if (!was) music_toggle(); } else music_toggle(); host_haptic(12); } aP = a; xP = x; return true;
}
static bool g_dmL3, g_dmCapPrev, g_dmPrevX, g_dmPrevY, g_dmPrevL;
static double g_dmInputStamp;
// MPVR_DISCMAN_HAND_1267: the hand that holds the Discman controls it: its stick left / right = volume, its buttons previous / next (left X / Y, right A / B),
// its stick click = play / pause. That stick does not walk (left) or turn (right) meanwhile.
static int g_dmStickH = -1; static bool g_dmStickY;
int holster_dm_stick1267(bool* y) { const bool on = now_s() - g_dmInputStamp < 0.25 && g_dmStickH >= 0; if (y) *y = on && g_dmStickY; return on ? g_dmStickH : -1; }
static void dm_volume1267(float sx, bool start) {
    void options_save_now(); static double t0; static bool moving; const double t = now_s(); const float dt = start || t0 <= 0.0 ? 0.f : (float)fmin(0.1, t - t0); t0 = t;
    const float a = fabsf(sx) < 0.3f ? 0.f : (sx - (sx > 0.f ? 0.3f : -0.3f)) / 0.7f;
    if (a != 0.f) { const float before = g_musicVolume; g_musicVolume = fminf(100.f, fmaxf(0.f, g_musicVolume + a * 60.f * dt)); if ((int)(before / 10.f) != (int)(g_musicVolume / 10.f)) host_haptic(8); moving = true; }
    else if (moving) { moving = false; options_save_now(); LOG("MPVR_DISCMAN_HAND_1267: volume %.0f %% (stick, saved)", g_musicVolume); }
}
extern bool gun_surface_active(); extern void gun_surface_nudge(int mm); extern void gun_surface_save();   // DEV215 (gun.cpp)
static bool g_sfPrev, g_sfPX, g_sfPY, g_sfPL; static double g_sfNext;
static bool g_amPrev; static double g_amNext; extern bool gun_ammo_edit_active(); extern void gun_ammo_button(int dir);   // DEV254
static bool g_enPrev, g_enPX, g_enPY, g_enPL; extern bool gun_enc_active(); extern void gun_enc_button(int which); extern bool gun_enc_mode(); extern void gun_enc_triple(int which);   // DEV251
extern bool gun_ce_active(); extern bool gun_ce_mode(); extern void gun_ce_triple(); extern void gun_ce_input(uint32_t buttons, bool l3, bool grip);   // DEV321
int mpvr_discman_hand(); static bool g_edPrev, g_edP[6]; static double g_edNext; extern bool gun_editor_active(); extern void gun_editor_button(int which);   // DEV235
static void ammo_stick916(const HostInput& in);   // DEV916 (below)
static void discman_input(bool menuControl=false) {
    HostInput in;
    host_get_input(&in);
    if (!menuControl && g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu) && !g_panelOpen) ammo_stick916(in);   /* DEV916 */
    const bool menu = (g_isInMenu && *g_isInMenu) || g_panelOpen || !(g_isInGame && *g_isInGame);
    const bool cap = (menuControl || g_musicOn > 0.5f) && (menuControl ? g_dmMenuActive && g_dmMenuState.hand>=0 && !g_panelOpen : g_dmHand>=0 && !menu);
    const bool x = (in.buttons & 4u) != 0, y = (in.buttons & 8u) != 0, l = in.recenter;
    const bool sf = !cap && !menu && gun_surface_active();   // DEV215
    extern bool gun_item_edit_active(); extern void gun_item_edit_stick(float x, float y, bool click); const bool ih = !cap && !menu && gun_item_edit_active();   // DEV325
#ifdef MPVR_DEV_PACKAGE
    const bool ed = !cap && !menu && gun_editor_active();   // DEV235
#else
    const bool ed = false;
#endif
#ifdef MPVR_DEV_PACKAGE
    extern bool g_ceStickBusy; bool gun_ce_turn(float); g_ceStickBusy = false;
    const bool ce = !cap && !menu && !ed && gun_ce_active();   // DEV321: CHARACTER EDITOR
    const bool en = !cap && !menu && !ed && !ce && gun_enc_active();   // DEV251
#else
    const bool ce = false;
    const bool en = false;
#endif
#ifdef MPVR_DEV_PACKAGE
    const bool am = !cap && !menu && !ed && !en && gun_ammo_edit_active();   // DEV254
#else
    const bool am = false;
#endif
#ifdef MPVR_DEV_PACKAGE
    {   // DEV262: three quick clicks of a stick while the encounter mode is on: left = radius (editor shown), right = hide / show the editor
        static bool pl, pr; static double tl, tr; static int nl, nr; const double tn = now_s(); const bool r3 = (in.buttons & 0x20u) != 0;
        if (!cap && !menu && (gun_enc_mode() || gun_ce_mode())) {   // DEV321: the CHARACTER EDITOR too
            (void)nl; (void)tl;   // DEV308: the left stick click is CLOSE SCENE now (the radius is set in the VR menu)
            if (r3 && !pr) { nr = (tn - tr < 0.8) ? nr + 1 : 1; tr = tn; if (nr >= 3) { nr = 0; if (gun_ce_mode()) gun_ce_triple(); else gun_enc_triple(1); } }
        }
        pl = l; pr = r3;
    }
#endif
#ifdef MPVR_DEV_PACKAGE
    if (!cap && g_panelOpen && g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu) && gun_ce_active()) {   // MPVR_EDIT_WITH_PANEL_DEV342
        gun_ce_input(in.buttons & 0xCu, false, grip_held(1));
        { static bool pl3; extern int g_clRow0Index; void gun_ce_delete_row(int k); int panel_selected_item(); const int it = panel_selected_item();   // DEV348: L3 deletes the highlighted enemy row
          if (l && !pl3 && g_clRow0Index > 0 && it >= g_clRow0Index && it < g_clRow0Index + 12) { gun_ce_delete_row(it - g_clRow0Index); host_haptic(40); } pl3 = l; }
        static double rt; if (now_s() - rt > 0.25) { rt = now_s(); int panel_selected_item(); void panel_select_item(int item); panel_select_item(panel_selected_item()); }
    }
#endif
    if (cap) {
        const int dh = (menuControl ? g_dmMenuState.hand : g_dmHand) == 1 ? 1 : 0;   /* MPVR_DISCMAN_HAND_1267 */
        const bool dmShown = dm_display_input(in, dh); g_lighterStickBusy = dh == 1;   // DEV649; 1267: the right hand's stick is the Discman's (no turning)
        g_dmStickH = dh; g_dmStickY = dmShown;
        const bool pv = (in.buttons & (dh == 1 ? 1u : 4u)) != 0, nx = (in.buttons & (dh == 1 ? 2u : 8u)) != 0, pp = dh == 1 ? (in.buttons & 0x20u) != 0 : l;
        if (!g_dmCapPrev) { g_dmPrevX = pv; g_dmPrevY = nx; g_dmPrevL = pp; }
        if (!dmShown && pv && !g_dmPrevX) { music_step(-1); host_haptic(12); LOG("MPVR_DISCMAN_HAND_1267: %s hand %s: previous song", dh ? "right" : "left", dh ? "A" : "X"); }
        if (!dmShown && nx && !g_dmPrevY) { music_step(1); host_haptic(12); LOG("MPVR_DISCMAN_HAND_1267: %s hand %s: next song", dh ? "right" : "left", dh ? "B" : "Y"); }
        if (pp && !g_dmPrevL) { music_toggle(); host_haptic(12); LOG("MPVR_DISCMAN_STICK_DEV654: %s, %s stick, music %s", menuControl ? "menu" : "game", dh ? "right" : "left", music_playing_now() ? "on" : "off"); }
        dm_volume1267(dmShown ? 0.f : in.axes[dh * 2], !g_dmCapPrev);
        g_dmPrevX = pv; g_dmPrevY = nx; g_dmPrevL = pp;
        g_dmMask = dh == 1 ? 0x23u : 0xCu; g_dmL3 = dh == 0;   /* DEV654, 1267: only the holding hand's buttons and stick click */
    } else if (ih) {   // DEV325: ITEM IN HAND EDIT: the right stick moves the held item, its click switches forward / up; the game gets neither
        static bool pr3; const bool r3 = (in.buttons & 0x20u) != 0;
        gun_item_edit_stick(in.axes[2], in.axes[3], r3 && !pr3); pr3 = r3; { extern bool gun_item_am_edit(); if (gun_item_am_edit()) in.buttons &= ~0xFu; }
        { extern bool gun_item_am_edit(); g_dmMask = gun_item_am_edit() ? 0x2Fu : 0x20u; }   // DEV602: A B X Y turn it
    } else if (ed) {   // DEV236: LEVEL EDITOR controls: X place the pattern, Y remove the last one, A higher, B lower (held: repeats), right stick click turn, left stick click save; the game gets none of them
        const double now = now_s();
        const bool bn[6] = {(in.buttons & 4u) != 0, (in.buttons & 8u) != 0, (in.buttons & 1u) != 0, (in.buttons & 2u) != 0, l, (in.buttons & 0x20u) != 0};
        if (!g_edPrev) { for (int k = 0; k < 6; k++) g_edP[k] = bn[k]; g_edNext = 0.0; }
        for (int k = 0; k < 6; k++) {
            if (bn[k] && !g_edP[k]) { gun_editor_button(k); g_edNext = now + 0.4; }
            else if (bn[k] && (k == 2 || k == 3) && now > g_edNext) { gun_editor_button(k); g_edNext = now + 0.08; }
            if (k == 0 && !bn[0] && g_edP[0]) gun_editor_button(6);   // DEV239: X let go: place (a short tap = the plain pattern)
            g_edP[k] = bn[k];
        }
        g_dmMask = 0x2Fu; g_dmL3 = true;
    } else if (ce) {   // DEV321: CHARACTER EDITOR: X select, A add, B duplicate, Y undo (held: redo), left stick click save, right grip move and turn; the game gets none of the buttons
        gun_ce_input(in.buttons, l, grip_held(1));
        g_ceStickBusy = gun_ce_turn(in.axes[2]);   // DEV583
        g_dmMask = 0x2Fu; g_dmL3 = true;
    } else if (en) {   // DEV251: ENCOUNTERS editor: X tags / untags the enemy the right hand points at, Y removes the last tag, left stick click saves; the game gets none of them
        if (!g_enPrev) { g_enPX = x; g_enPY = y; g_enPL = l; }
        if (x && !g_enPX) gun_enc_button(0);
        { static double yT; static bool yLong; if (y && !g_enPY) { yT = now_s(); yLong = false; } if (y && !yLong && now_s() - yT > 1.2) { yLong = true; gun_enc_button(5); } if (!y && g_enPY && !yLong) gun_enc_button(1); }   // DEV309: Y short = undo the last mark, held 1.2 s = delete the scene
        if (l && !g_enPL) gun_enc_button(2);
        { static bool pb, pa; const bool bb = (in.buttons & 2u) != 0, aa = (in.buttons & 1u) != 0; if (bb && !pb) gun_enc_button(3); if (aa && !pa) gun_enc_button(4); pb = bb; pa = aa; }   // DEV264: A = rescan all characters   // DEV263: B = start point here
        g_enPX = x; g_enPY = y; g_enPL = l;
        g_dmMask = 0x2Fu; g_dmL3 = true;   // DEV262 / DEV263 / DEV264 (A and B too): R3 stays with the editor (its triple click hides it)
    } else if (am) {   // DEV254: ammo radius editor: A bigger, B smaller (held: repeats) for the ammo type nearest to a hand; the game gets neither
        const double now = now_s(); const bool a = (in.buttons & 1u) != 0, b = (in.buttons & 2u) != 0;
        if (!g_amPrev) g_amNext = 0.0;
        if ((a || b) && now > g_amNext) { gun_ammo_button(a ? 1 : -1); g_amNext = now + 0.15; }
        if (!a && !b) g_amNext = 0.0;
        g_dmMask = 0x3u; g_dmL3 = true;
    } else if (sf) {   // DEV215: SURFACE MARKERS on and a weapon lies on a surface: X lowers, Y raises (1 mm, held: repeats), the left stick click saves; the game gets none of them
        const double now = now_s();
        if (!g_sfPrev) { g_sfPX = x; g_sfPY = y; g_sfPL = l; g_sfNext = 0.0; }
        if (x && (!g_sfPX || now > g_sfNext)) { gun_surface_nudge(-1); host_haptic(8); g_sfNext = now + (g_sfPX ? 0.1 : 0.5); }
        if (y && (!g_sfPY || now > g_sfNext)) { gun_surface_nudge(1); host_haptic(8); g_sfNext = now + (g_sfPY ? 0.1 : 0.5); }
        if (l && !g_sfPL) { gun_surface_save(); host_haptic(40); }
        { extern void gun_ground_autosave(); gun_ground_autosave(); }
        { extern void gun_surface_tilt(float); const float ry = fabsf(in.axes[3]) > 0.3f ? in.axes[3] : 0.f; if (ry != 0.f) gun_surface_tilt(-ry * 0.25f); }   // DEV552: the right stick: the front up / down
        g_sfPX = x; g_sfPY = y; g_sfPL = l;
        g_dmMask = 0xCu; g_dmL3 = true;
    } else {
        g_dmMask &= in.buttons & 0xCu;   // still held after the Discman went back: hidden until let go
        g_dmL3 = g_dmL3 && l;
    }
    if (!cap) { g_lighterStickBusy = false; g_dmStickH = -1; if (mpvr_discman_hand() < 0 && !(g_dmMenuActive ? g_dmPlaced : g_dmPutOn)) g_dmDisp = false; }   /* DEV649: the music goes on */ g_dmCapPrev = cap; g_sfPrev = sf; g_edPrev = ed; g_enPrev = en; g_amPrev = am;
    g_dmInputStamp = now_s();
}
uint32_t holster_discman_buttons() { return now_s() - g_dmInputStamp < 0.25 ? g_dmMask : 0u; }
bool holster_discman_r3() { return now_s() - g_dmInputStamp < 0.25 && (g_dmMask & 0x20u) != 0 && mpvr_discman_hand() == 1; }   // DEV654: the right stick click is the Discman's
bool holster_weapon_l3() { return g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu) && key_firearm(g_hold[0]) && g_dmHand != 0; }   /* DEV921: the left stick belongs to the weapon */
void holster_rounds_add(int key, int n);   /* DEV921 (below) */
bool holster_discman_l3() { return now_s() - g_dmInputStamp < 0.25 && g_dmL3; }

// DEV51: only hands/Discman in the menu. Does not query a player, arsenal, or switch any weapon.
void holster_menu_end() {
    g_musicHouse = false; if (g_musicOn < 0.5f) mus::g_play.store(false);   // DEV671
    if(!g_dmMenuActive)return;
    g_dmMenuActive=false;g_dmMenuDraw=false;g_dmMenuState={};g_lighterStickBusy=false;g_dmStickH=-1;   /* DEV649 */
    // A grip used in a menu must be released before it can draw a gameplay weapon.
    for(int h=0;h<2;h++){g_gripPrev[h]=grip_held(h);g_usedPress[h]=g_gripPrev[h];}
    g_dmCapPrev=false;
}
/* MPVR_HOLSTER_HAND_DEV1503: HOLSTERS BY HAND (settings board, CALIBRATION): grip at a holster, the painkiller / lighter slot or the grenade / Molotov
   slot and move it with the hand; let go = saved (the VR menu's own keys). Offsets in the torso frame like the menu numbers. */
static float g_dmOff1273[3]; static bool s_dmOffLd1273;   /* MPVR_HOLSTER_PLACE_1273: the Discman's belt slot offset (m, torso frame) */
static void dmoff_io1273(bool save) { char p[600]; snprintf(p, sizeof p, "%s/mpvr_dmoff1273.txt", g_root); s_dmOffLd1273 = true; if (save) { if (FILE* f = fopen(p, "w")) { fprintf(f, "%.4f %.4f %.4f\n", g_dmOff1273[0], g_dmOff1273[1], g_dmOff1273[2]); fclose(f); } return; } if (FILE* f = fopen(p, "r")) { float v[3]; if (fscanf(f, "%f %f %f", v, v + 1, v + 2) == 3) for (int k = 0; k < 3; k++) g_dmOff1273[k] = fminf(0.3f, fmaxf(-0.3f, v[k])); fclose(f); } }
static V dm_pos1273() { if (!s_dmOffLd1273) dmoff_io1273(false); return vadd(T.neck, vadd(vadd(vmul(T.right, kDiscmanPos[0] + g_dmOff1273[0]), vmul(T.up, kDiscmanPos[1] + g_dmOff1273[1])), vmul(T.fwd, kDiscmanPos[2] + g_dmOff1273[2]))); }
bool holster_ammo_pose(int kind, float* p, float* ax); void holster_ammo_reset1273();
extern float g_btButton; void holster_ammo_save(); float g_hsAdj1503 = 0.f; static int s_ha1503[2] = {-1, -1}; static V s_haG1503[2]; static float s_haO1503[2][3]; static bool s_haGp1503[2];
bool holster_adjusting1503() { return g_hsAdj1503 > 0.5f; }
static V nb_slot(); void options_save_now(); extern float g_nbOff[3];
static float* ha_off1503(int k) { return k < HOLSTER_COUNT ? g_holsterOff[k] : k == HOLSTER_COUNT ? g_pkOff : k == HOLSTER_COUNT + 1 ? g_nbOff : g_dmOff1273; }   /* MPVR_HOLSTER_PLACE_1273: + the Discman */
static V ha_pos1503(int k) {
    if (k < HOLSTER_COUNT) return vadd(T.neck, vadd(vadd(vmul(T.right, kHolsterPos[k][0] + g_holsterOff[k][0]), vmul(T.up, kHolsterPos[k][1] + g_holsterOff[k][1])), vmul(T.fwd, kHolsterPos[k][2] + g_holsterOff[k][2])));
    if (k == HOLSTER_COUNT) return vadd(T.neck, vadd(vadd(vmul(T.right, kPkPos[0] + g_pkOff[0]), vmul(T.up, kPkPos[1] + g_pkOff[1])), vmul(T.fwd, kPkPos[2] + g_pkOff[2])));
    if (k == HOLSTER_COUNT + 1) return nb_slot(); return dm_pos1273(); }
static const char* const kHaName1503[HOLSTER_COUNT + 3] = {"LEFT HIP", "RIGHT HIP", "LEFT CHEST", "RIGHT CHEST", "BACK", "LEFT BACK", "PAINKILLERS / LIGHTER", "GRENADE / MOLOTOV", "DISCMAN"};
void holster_adjust_reset1503() { holster_reset_positions(); for (int k = 0; k < 3; k++) { g_pkOff[k] = 0.f; g_nbOff[k] = 0.f; g_dmOff1273[k] = 0.f; } dmoff_io1273(true); holster_ammo_reset1273(); options_save_now(); LOG("MPVR_HOLSTER_HAND_DEV1503: RESET: every holster, the painkiller / lighter and the grenade / Molotov slot back on their places (saved)"); }
static void holster_adjust1503(const HostStereoFrame& sf) {
    if (g_hsAdj1503 < 0.5f || !T.valid) { s_ha1503[0] = s_ha1503[1] = -1; return; }
    for (int h = 0; h < 2; h++) { const bool g = sf.hand[h].valid && grip_held(h), ge = g && !s_haGp1503[h]; s_haGp1503[h] = g;
        if (s_ha1503[h] >= 0) { const int k = s_ha1503[h]; float* o = ha_off1503(k);
            if (!g) { s_ha1503[h] = -1; options_save_now(); if (k == HOLSTER_COUNT + 2) dmoff_io1273(true); host_haptic(60); LOG("MPVR_HOLSTER_HAND_DEV1503: hand %d let go: %s at %.3f %.3f %.3f%s (saved)", h, kHaName1503[k], o[0], o[1], o[2], k == HOLSTER_COUNT + 1 ? " cm" : " m"); continue; }
            const V d = vsub(grip_point(sf.hand[h]), s_haG1503[h]); const float l[3] = {vdot(d, T.right), vdot(d, T.up), vdot(d, T.fwd)};
            const float sc = k == HOLSTER_COUNT + 1 ? 100.f : 1.f, lim = k == HOLSTER_COUNT + 1 ? 40.f : 0.3f;
            for (int i = 0; i < 3; i++) o[i] = fminf(lim, fmaxf(-lim, s_haO1503[h][i] + l[i] * sc)); continue; }
        if (!ge) continue; const V gp = grip_point(sf.hand[h]); int best = -1; float bd = 0.15f, nd = 9.f;
        for (int k = 0; k < HOLSTER_COUNT + 3; k++) { if (k == s_ha1503[1 - h] || (k == HOLSTER_COUNT + 2 && belt_sel1342() < 0)) continue; const float d = vlen(vsub(gp, ha_pos1503(k))); nd = fminf(nd, d); if (d < bd) { bd = d; best = k; } }
        { float ap[3], aax[9]; for (int q = 1; q <= 2 && best >= 0; q++) if (holster_ammo_pose(q, ap, aax) && vlen(vsub(gp, V{ap[0], ap[1], ap[2]})) < bd) { LOG("MPVR_HOLSTER_PLACE_1273: hand %d: the ammo holster is nearer than %s: it moves the ammo holster", h, kHaName1503[best]); best = -1; nd = 9.f; } }
        if (best < 0) { if (nd < 0.5f) LOG("MPVR_HOLSTER_HAND_DEV1503: hand %d grip %.0f cm from the nearest holster / slot: not taken (15 cm)", h, nd * 100.f); continue; }
        s_ha1503[h] = best; s_haG1503[h] = gp; memcpy(s_haO1503[h], ha_off1503(best), 12); host_haptic(30);
        LOG("MPVR_HOLSTER_HAND_DEV1503: hand %d took %s (%.0f cm) to move it", h, kHaName1503[best], bd * 100.f); } }
int holster_adjust_points1273(float (*p)[3], int* ty, int maxN) { if (g_hsAdj1503 < 0.5f || !T.valid) return 0; int n = 0;   /* MPVR_HOLSTER_PLACE_1273: every slot to be seen */
    for (int k = 0; k < HOLSTER_COUNT + 3 && n < maxN; k++) { if (k == HOLSTER_COUNT + 2 && belt_sel1342() < 0) continue; const V v = ha_pos1503(k); p[n][0] = v.x; p[n][1] = v.y; p[n][2] = v.z; ty[n] = (k < HOLSTER_COUNT ? 0 : k == HOLSTER_COUNT + 2 ? 2 : 1) + (s_ha1503[0] == k || s_ha1503[1] == k ? 10 : 0); n++; }
    static double lg; if (now_s() - lg > 3.0) { lg = now_s(); LOG("MPVR_HOLSTER_PLACE_1273: HOLSTERS BY HAND on: %d slots shown (weapon holsters, belt items, Discman) + the ammo holster", n); } return n; }
float holster_adjust_near1273(const float* p) { float bd = 9.f; if (g_hsAdj1503 < 0.5f || !T.valid) return bd; for (int k = 0; k < HOLSTER_COUNT + 3; k++) { if (k == HOLSTER_COUNT + 2 && belt_sel1342() < 0) continue; bd = fminf(bd, vlen(vsub(V{p[0], p[1], p[2]}, ha_pos1503(k)))); } return bd; }
void holster_small_model(int kind, const float p[3], const float X[3], const float Y[3], const float Z[3]);   /* MPVR_HOLSTER_SHOW_1275 */
static bool s_musMuted1352;   /* MPVR_MENU_MUSIC_1352 */
/* MPVR_BELT_1342 */ float armory_holster_dist(const float* p); bool gun_item_in_hand(int h); void holster_menu_sound(int clip, int hand);
static int g_beltSel = 0, s_beltPend, s_beltPendH; static double s_beltPendT = -99.0, s_beltNearT[2] = {-9.0, -9.0}; bool g_beltPause1342 = false; double g_beltPauseT1342 = -9.0; static bool belt_nearer_v(V g, int w);
int belt_sel1342() { if (g_classic936) return -1;   /* MPVR_CLASSIC_CAL_1344: no house: no book, no TV remote */ { static int was = -1; const int on = g_dmBody1192 > 0.5f; if (on != was) { was = on; LOG("MPVR_GAME_BELT_1353: in a mission: the Discman on the body %s, never the book, never the TV remote", on ? "ON" : "OFF"); } } if (g_dmBody1192 < 0.5f && !g_dmMenuActive) return -1;   /* MPVR_BODY_ITEMS_1352: the house: always there, the things lie nowhere else */ if (!g_dmMenuActive) return g_musicOn < 0.5f ? -1 : 0; return g_beltSel; }   /* DISCMAN ON THE BODY: OFF = no middle holster; the music off in the game = no Discman in it */
void belt_set1342(int w) { g_beltSel = w; }
bool belt_pose1342(float* c, float* ax, float* neck) {   /* its face up and out, the lower edge to the body, as the Discman */
    if (!T.valid) return false; const float th = 1.0472f; const V p = dm_pos1273(), n = vadd(vmul(T.fwd, cosf(th)), vmul(T.up, sinf(th))), z = vsub(vmul(T.up, cosf(th)), vmul(T.fwd, sinf(th))), x = vcross(n, z), e = vadd(T.neck, vadd(vmul(T.up, 0.08f), vmul(T.fwd, 0.09f)));
    memcpy(c, &p, 12); memcpy(ax, &x, 12); memcpy(ax + 3, &n, 12); memcpy(ax + 6, &z, 12); memcpy(neck, &e, 12); return true; }
float belt_dist1342(const HostHand& h) { return T.valid && h.valid ? vlen(vsub(grip_point(h), dm_pos1273())) : 9.f; }
bool belt_nearer1342(const float* p, int w) { const V g = {p[0], p[1], p[2]}; if (w < 0) return T.valid && (!belt_nearer_v(g, 0) || !belt_nearer_v(g, 1)); return belt_nearer_v(g, w); }   /* w 0 grenade slot, 1 painkiller slot: the middle is nearer than it; -1: one of them is nearer than the middle */
int belt_hand1342() { const double n = now_s(); const int h = s_beltNearT[1] >= s_beltNearT[0] ? 1 : 0; return n - s_beltNearT[h] < 0.10 ? h : -1; }
int belt_pending1342(int* h) { if (s_beltPend && now_s() - s_beltPendT > 10.0) s_beltPend = 0; *h = s_beltPendH; return s_beltPend; }
void belt_pend_clear1342() { s_beltPend = 0; }
static void belt_touch(int h, const HostHand& hd, bool empty) {   /* an empty hand there: the hint; the thumb laid on the thumbrest: the next thing */
    static bool pb[2]; const bool b = host_thumbrest(h), edge = b && !pb[h]; pb[h] = b; if (!g_dmMenuActive || belt_sel1342() < 0 || !empty || !hd.valid || g_hsAdj1503 > 0.5f) return; const V g = grip_point(hd); if (belt_dist1342(hd) > 0.14f || belt_nearer1342(&g.x, -1)) return;
    s_beltNearT[h] = now_s(); if (!edge) return; g_beltSel = (belt_sel1342() + 1) % 3; if (belt_sel1342() != g_beltSel) g_beltSel = belt_sel1342(); host_haptic(25); holster_menu_sound(0, h); LOG("MPVR_BELT_1342: hand %d: the thumb: the middle holster shows the %s", h, g_beltSel == 0 ? "Discman" : g_beltSel == 1 ? "book" : "TV remote"); }
bool mpvr_hand_other_holds(int h, int except, const char* who); bool armory_hand_full1610(int h); int mpvr_book_hand(int h); bool tv_hand1338(int h); extern bool g_panelOpen;
void holster_menu_update(const HostStereoFrame& sf) {
    const bool entering=!g_dmMenuActive;
    g_dmMenuActive=true;g_dmMenuDraw=false;
    if(entering)g_dmCapPrev=false;
    const bool valid[2]={sf.hand[0].valid,sf.hand[1].valid};
    const bool grip[2]={grip_held(0),grip_held(1)};
    if(sf.valid)update_torso(sf);
    holster_adjust1503(sf);   /* MPVR_HOLSTER_HAND_DEV1503 */
    if (g_hsAdj1503 > 0.5f && T.valid) { g_meshN = 0; g_remNFr = 0; s_noRep1275 = true; int nm = 0;   /* MPVR_HOLSTER_SHOW_1275: what each slot is */
        for (int s = 0; s < HOLSTER_COUNT; s++) { int k = slot_key(s); if (k <= 0) k = s < 2 ? K_INGRAM : s < 4 ? K_BERETTA : K_PUMP; if (emit_model(H[s], k)) nm++; else emit_weapon(H[s], k, false); }
        s_noRep1275 = false; const V X = T.right, Y = T.up, Z = vmul(T.fwd, -1.f);
        { const V p = ha_pos1503(HOLSTER_COUNT); holster_small_model(1, &p.x, &X.x, &Y.x, &Z.x); }
        { const V p = ha_pos1503(HOLSTER_COUNT + 1); const V q = vadd(p, vmul(T.right, -0.07f)); holster_small_model(2, &p.x, &X.x, &Y.x, &Z.x); holster_small_model(3, &q.x, &X.x, &Y.x, &Z.x); }
        static double lg; if (now_s() - lg > 3.0) { lg = now_s(); LOG("MPVR_HOLSTER_SHOW_1275: HOLSTERS BY HAND: %d game weapon models + painkillers, grenade, Molotov shown at their slots (%d vertices)", nm, g_meshN); } }
    V slot{};bool near[2]={false,false};
    const bool tracked=sf.valid&&T.valid;
    if(tracked) {
        slot=dm_pos1273();   /* MPVR_HOLSTER_PLACE_1273 */
        float armory_holster_dist(const float* p);   // DEV432: a filled house holster nearer to the hand wins
        if(!g_dmPLoaded){g_dmPLoaded=true;dm_place_io(false);}
        {static bool back1343;if(entering)back1343=true;if(back1343){back1343=false;if(g_dmPlaced&&g_dmMenuState.hand<0){g_dmPlaced=false;dm_place_io(true);LOG("MPVR_BELT_SHOW_1343: the Discman lay in the house: back in the middle holster");}}}   /* MPVR_BELT_SHOW_1343 */
        V tgt=slot;if(g_dmPlaced){float Rt[9],pt[3];books_scene_to_track(g_dmPR,g_dmPP,Rt,pt);tgt={pt[0],pt[1],pt[2]};}   // DEV436: where it was put down
        for(int h=0;h<2;h++)if(valid[h]){const float dd=vlen(vsub(grip_point(sf.hand[h]),tgt));near[h]=dd<=kDiscmanReach&&(g_dmPlaced||(belt_sel1342()<=0&&dd<armory_holster_dist(sf.hand[h].pos)));}
    }
    if(tracked&&g_dmPlaced&&belt_sel1342()==0)for(int h=0;h<2;h++)if(valid[h]){const float d1343=vlen(vsub(grip_point(sf.hand[h]),slot));if(d1343<=kDiscmanReach&&d1343<armory_holster_dist(sf.hand[h].pos))near[h]=true;}   /* put down in the house: the holster gives it too */
    g_musicHouse=true;   /* DEV671: MUSIC OFF: the game only */ int change=g_dmMenuState.update(tracked,true,!g_panelOpen,valid,grip,near);
    if(change>0)g_beltSel=0; if(tracked&&!g_panelOpen)for(int h=0;h<2;h++)belt_touch(h,sf.hand[h],!grip[h]&&g_dmMenuState.hand!=h&&mpvr_book_hand(h)<0&&!tv_hand1338(h)&&!armory_hand_full1610(h));   /* MPVR_BELT_1342 */
    if(change<0&&tracked){const V c={g_dmMenuPose.c[0],g_dmMenuPose.c[1],g_dmMenuPose.c[2]};   // DEV436: let go away from the belt: it stays there
        if(g_classic936&&vlen(vsub(c,slot))>kDiscmanReach*1.6f){float Rt[9];for(int k=0;k<3;k++){Rt[k*3]=g_dmMenuPose.ax[k];Rt[k*3+1]=g_dmMenuPose.ay[k];Rt[k*3+2]=g_dmMenuPose.az[k];}books_track_to_scene(Rt,g_dmMenuPose.c,g_dmPR,g_dmPP);g_dmPlaced=true;}
        else {g_dmPlaced=false;if(!g_classic936){g_beltSel=0;LOG("MPVR_BODY_ITEMS_1352: the Discman let go: back in the middle holster");}} dm_place_io(true);}
    if(change){host_haptic(change>0?30:20);LOG("MPVR_MENU_HANDS_DEV51: Discman %s",change>0?"taken":"returned");}
    {   // DEV438: put down away from the belt it falls onto what is under it
        static bool fall; static float vy; static double ft; float house_rest_y(float x, float z, float bottom);
        if(change<0&&g_dmPlaced){fall=true;vy=0.f;ft=now_s();} if(change>0)fall=false;
        if(fall&&g_dmPlaced&&g_dmMenuState.hand<0){const double n=now_s();const float dt=fminf(.05f,(float)(n-ft));ft=n;vy-=9.81f*dt;float y=g_dmPP[1]+vy*dt;
            const float r=house_rest_y(g_dmPP[0],g_dmPP[2],g_dmPP[1]-.02f);if(r<-1e8f||y<=r+.02f){if(r>-1e8f)y=r+.02f;fall=false;g_dmPP[1]=y;dm_place_io(true);LOG("MPVR_DISCMAN_DEV438: lies at %.3f",y);}else g_dmPP[1]=y;}
    }
    discman_input(true);
    if(!tracked)return;
    V center,ax,ay,az;
    if(g_dmMenuState.hand>=0) {
        const HostHand h=adj_hand982(sf.hand,g_dmMenuState.hand);const Quat q={h.quat[0],h.quat[1],h.quat[2],h.quat[3]};
        const V hx=qv(q,{1,0,0}),hy=qv(q,{0,1,0}),hz=qv(q,{0,0,1});
        center=vadd(grip_point(h),vadd(vadd(vmul(hx,kDiscmanHold[0]),vmul(hy,kDiscmanHold[1])),vmul(hz,kDiscmanHold[2])));
        ay=vmul(hz,-1.f);az=hy;ax=vcross(ay,az);
        dm_grip(g_dmMenuState.hand,h,hx,hy,hz,center,ax,ay,az);   // DEV555
    } else if(g_dmPlaced) {   // DEV436: where it was put down
        float Rt[9],pt[3];books_scene_to_track(g_dmPR,g_dmPP,Rt,pt);center={pt[0],pt[1],pt[2]};ax={Rt[0],Rt[3],Rt[6]};ay={Rt[1],Rt[4],Rt[7]};az={Rt[2],Rt[5],Rt[8]};
    } else {
        if(belt_sel1342()>0||(g_classic936&&(g_holsterVisible<.5f||g_dmBody1192<.5f)))return;   /* MPVR_DISCMAN_BODY_1192 */
        const float th=1.0472f;
        center=slot;az=vadd(vmul(T.fwd,cosf(th)),vmul(T.up,sinf(th)));ay=vsub(vmul(T.fwd,sinf(th)),vmul(T.up,cosf(th)));ax=vcross(ay,az);
    }
    g_dmMenuPose={{center.x,center.y,center.z},{ax.x,ax.y,ax.z},{ay.x,ay.y,ay.z},{az.x,az.y,az.z}};
    g_dmMenuDraw=true;
    if(entering)LOG("MPVR_MENU_HANDS_DEV51: hands and centre-belt Discman active");
}
bool holster_menu_discman_pose(DiscmanDraw* out) {
    if(!g_dmMenuActive||!g_dmMenuDraw||!out)return false;*out=g_dmMenuPose;return true;
}

// MPVR_HANDLING_SOUND_0900: an ENHANCED clip, balanced left / right by where the hand (or the WEAPON HAND) is relative to the head, at the game's effects volume.
void holster_enhanced_sound(int clip, int hand);
bool armory_akm_hand(int h); void armory_akm_snd(int which, int h);   /* DEV1201 (armory.h) */
void holster_menu_sound(int clip, int hand) { if (clip == 2 && hand >= 0 && hand < 2 && armory_akm_hand(hand)) { armory_akm_snd(4, hand); return; } hsnd::prepare(); holster_enhanced_sound(clip, hand); }   // DEV353: the house (armory)
void holster_enhanced_sound(int clip, int hand) {
    static float* effects = (float*)dlsym(g_lib, "_ZN21X_AudioImplementation23sm_fGlobalEffectsVolumeE");
    float vol = effects ? *effects : 1.f;
    vol = vol < 0.f ? 0.f : vol > 1.f ? 1.f : vol;
    float pan = 0.f;
    if (hand < 0) hand = aim_hand();
    const HostStereoFrame& sf = g_sndFrame;
    if (sf.valid && sf.hand[hand].valid) {
        const HostStereoEye& e0 = sf.eye[0];
        const HostStereoEye& e1 = sf.eye[1];
        const V head = {(e0.pos[0] + e1.pos[0]) * 0.5f, (e0.pos[1] + e1.pos[1]) * 0.5f, (e0.pos[2] + e1.pos[2]) * 0.5f};
        const Quat q = {e0.quat[0], e0.quat[1], e0.quat[2], e0.quat[3]};
        const V right = qv(q, {1.f, 0.f, 0.f});
        const V rel = vsub({sf.hand[hand].pos[0], sf.hand[hand].pos[1], sf.hand[hand].pos[2]}, head);
        const float d = vlen(rel);
        pan = d > 0.01f ? vdot(rel, right) / (d > 0.15f ? d : 0.15f) : 0.f;
        pan = pan < -1.f ? -1.f : pan > 1.f ? 1.f : pan;
    }
    const float a = (pan + 1.f) * 0.785398f;   // equal-power balance
    hsnd::play(clip, vol * cosf(a) * 1.2f, vol * sinf(a) * 1.2f);
}
// DEV655: a shot: k = 0..9 as handling_audio.h's shots (4 = the pump's cock): the NEW bank's or the game's own clip, at the hand, by the weapon's own volume
namespace weapon_sounds { extern float requested; }
extern float g_shotVol[9], g_allSounds, g_shotNear, g_shotFar, g_shotNearD, g_shotFarD;   // DEV656
static void shot_play(int k, int hand) {
    static const int kVol[10] = {0, 1, 2, 3, 3, 4, 5, 6, 7, 8};
    static float* effects = (float*)dlsym(g_lib, "_ZN21X_AudioImplementation23sm_fGlobalEffectsVolumeE");
    float vol = effects ? *effects : 1.f; vol = vol < 0.f ? 0.f : vol > 1.f ? 1.f : vol; vol *= g_shotVol[kVol[k]] * 0.01f * 1.5f;   /* DEV1247: louder, as real shots (was 0.85; the knee keeps it clean) */
    float pan = 0.f, back = 0.f, dist = -1.f, nearK = 0.f, dg = 1.f; const HostStereoFrame& sf = g_sndFrame;
    if (hand >= 0 && hand < 2 && sf.valid && sf.hand[hand].valid) {
        const HostStereoEye& e0 = sf.eye[0]; const HostStereoEye& e1 = sf.eye[1];
        const V head = {(e0.pos[0] + e1.pos[0]) * 0.5f, (e0.pos[1] + e1.pos[1]) * 0.5f, (e0.pos[2] + e1.pos[2]) * 0.5f};
        const Quat q = {e0.quat[0], e0.quat[1], e0.quat[2], e0.quat[3]};
        const V rel = vsub({sf.hand[hand].pos[0], sf.hand[hand].pos[1], sf.hand[hand].pos[2]}, head); const float d = vlen(rel), dn = d > 0.15f ? d : 0.15f;
        pan = vdot(rel, qv(q, {1.f, 0.f, 0.f})) / dn; pan = pan < -1.f ? -1.f : pan > 1.f ? 1.f : pan;
        back = -vdot(rel, qv(q, {0.f, 0.f, -1.f})) / dn; back = back < 0.f ? 0.f : back > 1.f ? 1.f : back;
        const float n0 = g_shotNearD * 0.01f, n1 = fmaxf(n0 + 0.01f, g_shotFarD * 0.01f); float t = (d - n0) / (n1 - n0); t = t < 0.f ? 0.f : t > 1.f ? 1.f : t; t = t * t * (3.f - 2.f * t); dist = d; nearK = 1.f - t; dg = (g_shotNear + (g_shotFar - g_shotNear) * t) * 0.01f;   // DEV656: by the head loud, the arm out quieter
    }
    int clip = weapon_sounds::requested > 0.5f && hsnd::has(23 + k) ? 23 + k : 4 + k;
    { bool armory_rev_hand(int); if (k == 1 && hand >= 0 && hand < 2 && hsnd::has(hsnd::RVSHOT) && armory_rev_hand(hand)) { clip = hsnd::RVSHOT; static double l1246; if (now_s() - l1246 > 1.0) { l1246 = now_s(); LOG("MPVR_REVOLVER_DEV1246: hand %d: the .357 shot", hand); } } }   /* DEV1246 */
    { bool wacc_silenced(int); if ((k == 0 || k == 1) && hand >= 0 && hand < 2 && hsnd::has(hsnd::SILSHOT) && wacc_silenced(hand)) { clip = hsnd::SILSHOT; vol *= 0.6f; static double l1240; if (now_s() - l1240 > 1.0) { l1240 = now_s(); LOG("MPVR_SIL_SHOT_DEV1240: hand %d, the %s with a suppressor: its suppressed shot", hand, k ? "Deagle" : "Beretta"); } } }   /* DEV1240 */
    vol *= dg; const float w = 0.8f + 0.17f * nearK;   // DEV656: the nearer the head, the more on one ear
    { static double logT; if (now_s() - logT > 2.0) { logT = now_s(); LOG("MPVR_SHOT_DIST_DEV656: %.2f m, gain %.2f, pan %.2f, back %.2f", dist, dg, pan, back); } }
    hsnd::play_at(clip, vol * sqrtf(1.f - pan * w), vol * sqrtf(1.f + pan * w), pan, back);
}
void holster_menu_shot(int k, int hand) { hsnd::prepare(); shot_play(k, hand); }
void holster_case_snd(int close, int hand) { hsnd::prepare(); if (close < 0) return;   /* DEV1268: only load */ const int c = close ? hsnd::CASECLOSE : hsnd::CASEOPEN; if (!hsnd::ready() || !hsnd::has(c)) { LOG("MPVR_CASE_DEV1266: the lid sound %d NOT played (ready %d)", close, (int)hsnd::ready()); return; } holster_enhanced_sound(c, hand); }   /* MPVR_CASE_DEV1266 */
void holster_rev_spin(int hand) { hsnd::prepare(); const bool ok = hsnd::ready() && hsnd::has(hsnd::RVSPIN); if (ok) holster_enhanced_sound(hsnd::RVSPIN, hand); LOG("MPVR_REVOLVER_DEV1247: hand %d: the cylinder spins%s", hand, ok ? "" : " - NOT PLAYED"); }   /* DEV1247 */
void holster_pistol_snd(int which, int hand) {   /* DEV1240: 0 the magazine out, 1 the Beretta's slide, 2 the Deagle's slide */
    const int clip = which == 0 || which == 3 ? hsnd::MAGOUT : which == 1 ? hsnd::RACKB : hsnd::RACKD; hsnd::prepare(); const bool ok = hsnd::ready() && hsnd::has(clip); if (ok) holster_enhanced_sound(clip, hand);
    LOG("MPVR_PISTOL_SND_DEV1240: hand %d: %s%s", hand, which == 0 ? "the magazine out (disarming hammer)" : which == 3 ? "the laser switch (the magazine release click)" : which == 1 ? "the Beretta / Uzi slide racked (sfxfree slide rack)" : "the Deagle's slide racked (sfxfree slide rack)", ok ? "" : " - NOT PLAYED: the clip / stream is not ready"); }
bool holster_shot_sound(const char* name, int hand) {   // the game's shot of a gun in a hand; false: the game plays it itself (not known, the stream not open yet)
    static const char* const kName[10] = {"shoot_beretta", "shoot_deserteagle", "shoot_sawedshotgun", "shoot_pumpshotgun", "shoot_pumpshotgun_cock", "shoot_jackhammer", "shoot_ingram", "shoot_colt", "shoot_sniper", "shoot_m79"};
    if (!name || g_allSounds < 0.5f) return false;
    int k = -1; for (int i = 0; i < 10; i++) if (!strcasecmp(name, kName[i])) k = i;
    if (!strcasecmp(name, "shoot_ingramdual")) k = 6;
    if (k < 0) return false;
    { bool armory_anton_held(int); void armory_anton_snd(int); if ((k == 3 || k == 4) && hand >= 0 && hand < 2 && armory_anton_held(hand)) {   /* DEV1257: Anton in THIS hand */ if (k == 3) armory_anton_snd(hand); return true; } }   /* DEV1169: Anton's shotgun: its suppressed sound, no cock */
    if (k == 7 && hand >= 0 && hand < 2 && armory_akm_hand(hand)) { armory_akm_snd(0, hand); return true; }   /* MPVR_AKM_SND_DEV1201: the game's AKM shot */
    if (!hsnd::ready()) { hsnd::prepare(); return false; }
    if (!hsnd::has(4 + k)) return false;
    shot_play(k, hand);
    static unsigned seen; if (!(seen & (1u << k))) { seen |= 1u << k; LOG("MPVR_SHOT_EAR_DEV655: %s, hand %d, volume %.0f", kName[k], hand, g_shotVol[k > 4 ? k - 1 : k > 3 ? 3 : k]); }
    return true;
}
void holster_uzi_reload_sound() { holster_enhanced_sound(hsnd::UZIRELOAD, -1); }
static void holster_sound(bool draw, int key, int hand) {   // HOLSTER SOUNDS: OFF / ORIGINAL (the game's pickup sound) / ENHANCED
    const int mode = (int)(g_holsterSounds + 0.5f);
    if (mode == 1) gun_handling_sound(key_pickup_sound(key));
    else if (mode >= 2) holster_enhanced_sound(draw ? hsnd::DRAW : hsnd::HOLSTER, hand);
}
void holster_ammo_mesh(const float p[3], const float Zin[3], float below, int key);   // DEV231 (below)
static int g_ammoHold[2]; static double g_ammoHoldT[2];   // the ammo box (as a Beretta / Ingram key) each hand holds
void holster_ammo_hold(int h, int key) { if (h >= 0 && h < 2) { g_ammoHold[h] = key; g_ammoHoldT[h] = now_s(); } }
#ifdef MPVR_DEV_PACKAGE
// DEV237: LEVEL EDITOR PALETTE: a table with a picture of every object in front of the user (it follows the head softly, also while walking); the right controller's ray is the
// cursor, the right trigger selects the tile under it. Tracking space, drawn as flat boxes + the real model of each object turning in its tile.
extern int gun_editor_model_count(); extern const float* gun_editor_verts(int m, int* count); extern float gun_editor_model_extent(int m); extern void gun_editor_select(int m); extern int gun_editor_selected();
static void editor_palette(const HostStereoFrame& sf) {
    if (!sf.valid) return;
    static float sy = 0.f; static V sc = {0.f, 0.f, 0.f}; static bool have, trigPrev; static double last;
    const double now = now_s(); const float dt = (float)fmin(0.1, fmax(0.0, now - last)); last = now;
    const V mid = {0.5f * (sf.eye[0].pos[0] + sf.eye[1].pos[0]), 0.5f * (sf.eye[0].pos[1] + sf.eye[1].pos[1]), 0.5f * (sf.eye[0].pos[2] + sf.eye[1].pos[2])};
    const V f = qv(Quat{sf.eye[0].quat[0], sf.eye[0].quat[1], sf.eye[0].quat[2], sf.eye[0].quat[3]}, V{0.f, 0.f, -1.f});
    const float yaw = atan2f(-f.x, -f.z);
    if (!have || dt >= 0.1f) { sy = yaw; sc = mid; have = true; }
    float dy = yaw - sy; while (dy > 3.14159f) dy -= 6.28318f; while (dy < -3.14159f) dy += 6.28318f;
    const float k = 1.f - expf(-dt / 0.25f); sy += dy * k; sc = vadd(sc, vmul(vsub(mid, sc), k));
    const V fwd = {-sinf(sy), 0.f, -cosf(sy)}, R = {cosf(sy), 0.f, -sinf(sy)}, U = {0.f, 1.f, 0.f}, N = vmul(fwd, -1.f);
    const V C = vadd(vadd(sc, vmul(fwd, 0.9f)), V{0.f, -0.15f, 0.f});
    const int n = gun_editor_model_count(), sel = gun_editor_selected();
    int hover = -1; bool hit = false; V H = {0.f, 0.f, 0.f};
    if (sf.hand[1].valid) {
        const V O = {sf.hand[1].pos[0], sf.hand[1].pos[1], sf.hand[1].pos[2]};
        const V F = qv(Quat{sf.hand[1].quat[0], sf.hand[1].quat[1], sf.hand[1].quat[2], sf.hand[1].quat[3]}, V{0.f, 0.f, -1.f});
        const float den = vdot(F, N);
        if (fabsf(den) > 1e-4f) {
            const float t = vdot(vsub(C, O), N) / den;
            if (t > 0.05f && t < 3.f) {
                H = vadd(O, vmul(F, t)); const V d = vsub(H, C); const float u = vdot(d, R), v = vdot(d, U); hit = true;
                for (int i = 0; i < n; i++) { const float cx = (i - 0.5f * (n - 1)) * 0.19f; if (fabsf(u - cx) < 0.088f && fabsf(v) < 0.088f) hover = i; }
            }
        }
    }
    for (int i = 0; i < n; i++) {
        const V tc = vadd(C, vmul(R, (i - 0.5f * (n - 1)) * 0.19f));
        const Holster fr = {tc, R, U, N, {0.f, 0.f, 0.f, 1.f}};
        const V frame = i == sel ? V{0.20f, 0.90f, 0.30f} : i == hover ? V{0.95f, 0.80f, 0.20f} : V{0.25f, 0.25f, 0.28f};
        emit_box(fr, Box{{0.f, 0.f, -0.004f}, {0.090f, 0.090f, 0.002f}, frame, 2.f});
        emit_box(fr, Box{{0.f, 0.f, 0.f}, {0.082f, 0.082f, 0.002f}, V{0.06f, 0.07f, 0.09f}, 2.f});
        int cnt = 0; const float* kv = gun_editor_verts(i, &cnt);
        if (cnt <= 0 || g_meshN + 2 * cnt > (int)(sizeof g_mesh / sizeof *g_mesh)) continue;
        const float a = (float)now * 0.9f, ca = cosf(a), sa = sinf(a), sz = 0.10f / gun_editor_model_extent(i);
        const V X = vadd(vmul(R, ca), vmul(N, sa)), Z = vsub(vmul(N, ca), vmul(R, sa));
        const V org = vadd(vadd(tc, vmul(N, 0.014f)), V{0.f, -0.045f, 0.f});
        for (int j = 0; j < cnt; j++) {
            const float* v = kv + j * 6;
            const V p = vadd(org, vmul(vadd(vadd(vmul(X, v[0]), vmul(U, v[1])), vmul(Z, v[2])), sz));
            const V nn = vadd(vadd(vmul(X, v[3]), vmul(U, v[4])), vmul(Z, v[5]));
            g_mesh[g_meshN++] = {{p.x, p.y, p.z}, {nn.x, nn.y, nn.z}, {0.72f, 0.86f, 0.95f}, 2.f, {0.f, 0.f}};
        }
        const int b0 = g_meshN - cnt;   // both sides (the world is mirrored against tracking)
        for (int j = 0; j + 2 < cnt; j += 3) {
            HolsterVert t[3] = {g_mesh[b0 + j], g_mesh[b0 + j + 2], g_mesh[b0 + j + 1]};
            for (HolsterVert& q : t) for (float& c : q.n) c = -c;
            for (int m = 0; m < 3; m++) g_mesh[g_meshN + j + m] = t[m];
        }
        g_meshN += cnt;
    }
    if (hit) { const Holster fc = {H, R, U, N, {0.f, 0.f, 0.f, 1.f}}; emit_box(fc, Box{{0.f, 0.f, 0.006f}, {0.007f, 0.007f, 0.007f}, hover >= 0 ? V{1.f, 0.9f, 0.3f} : V{1.f, 1.f, 1.f}, 2.f}); }
    const bool trig = trigger_value(5) > 0.6f;
    if (trig && !trigPrev && hover >= 0) gun_editor_select(hover);
    trigPrev = trig;
}
#endif
// DEV243: while the Discman plays, the game's own music is silent (its global music volume is set to 0 and put back when the Discman stops or pauses)
/* MPVR_MENU_MUSIC_1352: X_AudioImplementation keeps the player's own volume, S_Listener the one that is heard: only the second one changes */
static void menu_music1352(bool muted) {
    static float *own, *heard; static void (*set)(float); static bool tried, low; static double tl; if (!tried && g_lib) { tried = true; own = (float*)dlsym(g_lib, "_ZN21X_AudioImplementation21sm_fGlobalMusicVolumeE"); heard = (float*)dlsym(g_lib, "_ZN10S_Listener21sm_fGlobalMusicVolumeE"); set = (void (*)(float))dlsym(g_lib, "_ZN10S_Listener20setGlobalMusicVolumeEf"); LOG("MPVR_MENU_MUSIC_1352: the game's music volume %s", own && heard && set ? "found" : "NOT found"); }
    if (!own || !heard || !set || muted) return; const double t = now_s(); if (t - tl < 0.2) return; tl = t; const bool menu = g_isInMenu && *g_isInMenu; const float v = *own; if (!(v >= 0.f && v <= 1.f)) return;
    { static bool said; if (!said) { said = true; LOG("MPVR_MUSIC_50_1354: the player's own music volume %.0f %%, in the menu %.0f %%", v * 100.f, fminf(v, .5f) * 100.f); } }   /* never over 50 % in the menu, never quieter than the player has it below that */
    if (menu) { if (fabsf(*heard - fminf(v, 0.5f)) > 0.004f) { set(fminf(v, 0.5f)); if (!low) LOG("MPVR_MENU_MUSIC_1352: a menu is open: the music at %.0f %% (the player's own volume %.0f %%)", fminf(v, 0.5f) * 100.f, v * 100.f); } low = true; }
    else if (low) { low = false; set(v); LOG("MPVR_MENU_MUSIC_1352: the menu closed: the music back at %.0f %%", v * 100.f); } }
void music_game_mute_tick() {   // game thread (every frame) and the audio callback
    static std::mutex mu; std::lock_guard<std::mutex> lk(mu);
    static float* vol; static bool& muted = s_musMuted1352; static float saved;
    if (!vol && g_lib) vol = (float*)dlsym(g_lib, "_ZN10S_Listener21sm_fGlobalMusicVolumeE");
    if (!vol) return;
    bool ragna_level1267();   // gun.cpp (ragna_dancer.h): MPVR_DISCMAN_RAGNA_1267: the game's background is silenced ONLY in the Ragna Rock level (user's wish)
    const bool want = (g_musicOn > 0.5f || g_musicHouse) && mus::count() > 0 && mus::g_play.load() && mus::g_started.load() && !mus::g_appPause.load() && ragna_level1267();
    if (want && !muted) { saved = *vol; *vol = 0.f; muted = true; LOG("MPVR_MUSIC_DEV243: Discman plays: the game music is off (was %.2f)", saved); }
    else if (want && *vol != 0.f) { saved = *vol; *vol = 0.f; }   // the game set it meanwhile
    else if (!want && muted) { *vol = saved; muted = false; LOG("MPVR_MUSIC_DEV243: Discman stopped: the game music is back (%.2f)", saved); }
}
bool discman_playing() {   // DEV315: the Discman is heard now (ragna_dancer.h silences the club song meanwhile)
    return (g_musicOn > 0.5f || g_musicHouse) && mus::count() > 0 && mus::g_play.load() && mus::g_started.load() && !mus::g_appPause.load();
}
// MPVR_RELEASE_SLOT_DEV571: as the menu: the nearest holster within 30 cm that can really take this weapon. A slot counts as free when nothing
// is physically in it: its weapon is not owned, is thrown, or is in the other hand (a spare of that kind in the other hand does not empty it).
static int holster_free_at(V gp, const void* player, int h, int k, bool spare) {
    const int near = holster_at(gp);
    if (g_modFreeHolster <= 0.5f || key_back_only(k) || back_slot(near)) return near;
    const int other = g_hold[1 - h];
    int best = -1; float bestD = 0.30f;
    for (int s = 0; s < HOLSTER_COUNT; s++) {
        if (back_slot(s) || !slot_accepts(s, k) || sp_in_slot(s) >= 0) continue;
        const int there = slot_key(s);
        const bool own = !spare && there == k;
        const bool free = !there || own || !owned(player, there) || gun_thrown(there) || (there == other && sp_in_hand(1 - h) < 0);
        const float d = vlen(vsub(gp, H[s].pos));
        if (free && d < bestD) { bestD = d; best = s; }
    }
    if (best < 0 && !spare) { bool nearAny = false; for (int s = 0; s < HOLSTER_COUNT; s++) if (!back_slot(s) && slot_accepts(s, k) && vlen(vsub(gp, H[s].pos)) < 0.30f) nearAny = true; const int hm = home_of(k); if (nearAny && hm >= 0 && hm < HOLSTER_COUNT && !back_slot(hm) && slot_accepts(hm, k) && sp_in_slot(hm) < 0 && (!slot_key(hm) || slot_key(hm) == k)) { LOG("MPVR_RELEASE_HOME_DEV1012: at an occupied holster: back into its own holster %d", hm); return hm; } }   /* DEV1012 */
    return best;
}
extern float g_pkSel; bool host_thumbrest(int h); void options_save_now();   // DEV665
bool holster_lighter_frame(float* d) {   // DEV609: gun.cpp: 3 axes + the place for the armory's item draw: on the belt, or the hand that holds it
    if ((g_ltHand < 0 && g_pkSel < 0.5f) || !T.valid) return false;
    const V ls = vadd(T.neck, vadd(vadd(vmul(T.right, kPkPos[0] + g_pkOff[0]), vmul(T.up, kPkPos[1] + g_pkOff[1])), vmul(T.fwd, kPkPos[2] + g_pkOff[2]))); const V a[4] = {ls, T.right, T.up, vmul(T.fwd, -1.f)};
    for (int i = 0; i < 4; i++) { d[i * 3] = a[i].x; d[i * 3 + 1] = a[i].y; d[i * 3 + 2] = a[i].z; } d[12] = 29.f; d[13] = g_ltHand >= 0 ? 1.f + (float)g_ltHand : 3.f; for (int k = 14; k < 20; k++) d[k] = 0.f; return true;
}
extern float g_nbSel, g_nbOff[3]; int gun_nb_type(int h); bool gun_nb_take(int h, int type); int gun_pocket_of(int id);   // DEV665: left of the Discman
static V nb_slot() { return vadd(T.neck, vadd(vadd(vmul(T.right, kDiscmanPos[0] - 0.12f + g_nbOff[0] * 0.01f), vmul(T.up, kDiscmanPos[1] + g_nbOff[1] * 0.01f)), vmul(T.fwd, kDiscmanPos[2] + g_nbOff[2] * 0.01f))); }
static bool belt_nearer_v(V g, int w) { if (!T.valid || belt_sel1342() < 0) return false; const V o = w == 0 ? nb_slot() : vadd(T.neck, vadd(vadd(vmul(T.right, kPkPos[0] + g_pkOff[0]), vmul(T.up, kPkPos[1] + g_pkOff[1])), vmul(T.fwd, kPkPos[2] + g_pkOff[2]))); return vlen(vsub(g, dm_pos1273())) < vlen(vsub(g, o)); }   /* MPVR_BELT_1342 */
bool holster_belt_pose(int w, float* p, float* ax) { if (!T.valid) return false; const V sl = w == 0 ? nb_slot() : vadd(T.neck, vadd(vadd(vmul(T.right, kPkPos[0] + g_pkOff[0]), vmul(T.up, kPkPos[1] + g_pkOff[1])), vmul(T.fwd, kPkPos[2] + g_pkOff[2]))); const V a[3] = {T.right, T.up, vmul(T.fwd, -1.f)}; memcpy(p, &sl, 12); for (int i = 0; i < 3; i++) memcpy(ax + i * 3, &a[i], 12); return true; }   // DEV667
static float g_icoOff[3][3] = {{0, 0, 0}, {-0.30f, -0.52f, 0.08f}, {-0.30f, -0.52f, 0.08f}}; static bool g_icoLoaded;   /* DEV1105: where the ammo icons hang: right / up / forward from the neck in the torso frame, per ammo kind (1 magazine, 2 shell) */
static bool ico_ok(const float* v) { const float d = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); return d < 1.2f && v[1] < -0.20f && fabsf(v[0]) < 0.60f && fabsf(v[2]) < 0.50f; }   /* MPVR_AMMO_ICON_SAFE_1272: at the body, never above the chest (face) */   /* DEV1136: anywhere the user puts it (within reach) */   /* DEV1107: a place the hand can reach at the belt, never in the chest / neck */
static void ico_io(bool save) { char p[600]; snprintf(p, sizeof p, "%s/mpvr_ammoicon.txt", g_root); if (!save) { g_icoLoaded = true; if (FILE* f = fopen(p, "r")) { int k; float v[3]; while (fscanf(f, "%d %f %f %f", &k, v, v + 1, v + 2) == 4) if (k >= 1 && k <= 2) { if (ico_ok(v)) memcpy(g_icoOff[k], v, 12); else LOG("MPVR_AMMO_ICON_DEV1107: the saved place of icon %d (%.2f %.2f %.2f) is inside the body: the default is used", k, v[0], v[1], v[2]); } fclose(f); } return; } if (FILE* f = fopen(p, "w")) { for (int k = 1; k <= 2; k++) fprintf(f, "%d %.4f %.4f %.4f\n", k, g_icoOff[k][0], g_icoOff[k][1], g_icoOff[k][2]); fclose(f); } }
bool holster_ammo_pose(int kind, float* p, float* ax) { if (!T.valid || kind < 1 || kind > 2) return false; if (!g_icoLoaded) ico_io(false); const float* o = g_icoOff[kind]; const V sl = vadd(T.neck, vadd(vadd(vmul(T.right, o[0]), vmul(T.up, o[1])), vmul(T.fwd, o[2]))); const V a[3] = {T.right, T.up, vmul(T.fwd, -1.f)}; memcpy(p, &sl, 12); for (int i = 0; i < 3; i++) memcpy(ax + i * 3, &a[i], 12); return true; }
void holster_ammo_set(int kind, const float* w) { if (!T.valid || kind < 1 || kind > 2) return; const V d = vsub(V{w[0], w[1], w[2]}, T.neck); const float n[3] = {vdot(d, T.right), vdot(d, T.up), vdot(d, T.fwd)}; if (ico_ok(n)) memcpy(g_icoOff[kind], n, 12); }   /* the icon follows the hand */
void holster_ammo_reset1273() { const float d[3] = {-0.30f, -0.52f, 0.08f}; for (int k = 1; k <= 2; k++) memcpy(g_icoOff[k], d, 12); ico_io(true); LOG("MPVR_HOLSTER_PLACE_1273: the ammo holster back at the belt (saved)"); }
void holster_ammo_get1272(int kind, float* n) { if (!g_icoLoaded) ico_io(false); if (kind >= 1 && kind <= 2) memcpy(n, g_icoOff[kind], 12); }   /* MPVR_AMMO_ICON_SAFE_1272 */
void holster_ammo_put1272(int kind, const float* n) { if (kind >= 1 && kind <= 2 && ico_ok(n)) memcpy(g_icoOff[kind], n, 12); }
void holster_ammo_save() { ico_io(true); LOG("MPVR_AMMO_ICON_DEV1107: saved: magazine %.2f %.2f %.2f, shell %.2f %.2f %.2f (right / up / forward from the neck)", g_icoOff[1][0], g_icoOff[1][1], g_icoOff[1][2], g_icoOff[2][0], g_icoOff[2][1], g_icoOff[2][2]); }   /* saved when the hand lets go */
bool holster_nb_frame(float* d) { if (!T.valid) return false; const int ty = g_nbSel > 0.5f ? 32 : 31; if (gun_pocket_of(ty == 31 ? 12 : 13) <= 0) return false; const V a[4] = {nb_slot(), T.right, T.up, vmul(T.fwd, -1.f)}; for (int i = 0; i < 4; i++) { d[i * 3] = a[i].x; d[i * 3 + 1] = a[i].y; d[i * 3 + 2] = a[i].z; } d[12] = (float)ty; d[13] = 3.f; for (int k = 14; k < 20; k++) d[k] = 0.f; d[20] = 1890.f; return true; }
bool holster_grant(int key); const char* gun_ce_level(); int gun_mag_pocket(int key, int delta); extern double g_resetT871;
/* MPVR_CLASSIC_EXP_1348: CLASSIC's holsters follow the game's inventory: the configured holster first, else any free one that takes the weapon; the weapon the game has just made active always
   gets one (it takes the place of another long gun); an empty hand at a holster + a touch of the thumb rest = the next weapon that has no holster. */
static void classic_holsters1348(const HostStereoFrame& sf, const void* player, int activeId, const bool* grip, bool menu) {
    if (!g_classic936 || !player) return; static int guest[HOLSTER_COUNT]; static const void* pl; static double lgT; const double tn = now_s();
    if (pl != player || !g_clSlotOn1348) { pl = player; g_clSlotOn1348 = true; for (int s = 0; s < HOLSTER_COUNT; s++) g_clSlot1348[s] = guest[s] = K_EMPTY; }
    {   /* a chapter chosen without its story save: the game leaves Max without a handgun: his Beretta (and the guns of that part) */
        static double doneT = -1.0; extern bool g_storyCine; const char* classic_level1350(); const char* lv = classic_level1350();   /* MPVR_CLASSIC_SEPARATE_1350: "Part I, Chapter Two" */
        if (lv && *lv && doneT != g_resetT871 && !menu && !g_storyCine && tn - g_resetT871 > 0.5) { doneT = g_resetT871;
            const int part = strstr(lv, "Part III") ? 3 : strstr(lv, "Part II") ? 2 : 1; const bool pro = strstr(lv, "Prologue") != nullptr, none = part > 1 && (pro || (part == 2 && strstr(lv, "Chapter One")));   /* the story itself disarms him there */
            const bool armed = owned(player, K_BERETTA) || owned(player, K_DEAGLE) || owned(player, K_INGRAM) || owned(player, K_PUMP) || owned(player, K_SAWED) || owned(player, K_COLT) || owned(player, K_JACK);
            int n = 0; if (!none && !armed) { const bool p1 = part == 1, late1 = p1 && (strstr(lv, "Five") || strstr(lv, "Six") || strstr(lv, "Seven") || strstr(lv, "Eight") || strstr(lv, "Nine"));
                auto give = [&](int k, int r) { if (holster_grant(k)) { gun_mag_pocket(k, r); n++; } }; give(K_BERETTA, 60); if (!p1 || late1) { give(K_PUMP, 16); give(K_INGRAM, 100); } if (part == 3) { give(K_DEAGLE, 28); give(K_COLT, 90); } }
            LOG("MPVR_CLASSIC_EXP_1348: level %s: Max %s, %d weapon(s) given", lv ? lv : "?", none ? "is disarmed by the story" : armed ? "has his weapons" : "came without a handgun", n); } }
    int before[HOLSTER_COUNT]; memcpy(before, g_clSlot1348, sizeof before); bool own[HOLSTER_KEY_COUNT]; for (int k = 0; k < HOLSTER_KEY_COUNT; k++) own[k] = k > K_EMPTY && owned(player, k);
    auto home = [&](int k) { for (int s = 0; s < HOLSTER_COUNT; s++) if (g_clSlot1348[s] == k) return s; return -1; };
    for (int s = 0; s < HOLSTER_COUNT; s++) { if (g_clSlot1348[s] && !own[g_clSlot1348[s]]) g_clSlot1348[s] = K_EMPTY; if (guest[s] != g_clSlot1348[s]) guest[s] = K_EMPTY; }
    for (int s = 0; s < HOLSTER_COUNT; s++) { const int k = (int)(g_holsterSlot[s] + 0.5f); if (k <= K_EMPTY || k >= HOLSTER_KEY_COUNT || !own[k] || guest[s] || !slot_accepts(s, k) || g_clSlot1348[s] == k) continue; const int h = home(k); if (h >= 0) continue; g_clSlot1348[s] = k; }
    static const int order[] = {K_BERETTA, K_DEAGLE, K_INGRAM, K_PUMP, K_COLT, K_JACK, K_SNIPER, K_M79, K_BERETTA2, K_SAWED, K_INGRAM2, K_BAT, K_PIPE};
    for (int k : order) if (own[k] && home(k) < 0) for (int s = 0; s < HOLSTER_COUNT; s++) if (!g_clSlot1348[s] && !cl_no1361(s) && slot_accepts(s, k)) { g_clSlot1348[s] = k; break; }
    const int ak = key_of_id(activeId); auto held = [&](int k) { return k > K_EMPTY && (g_hold[0] == k || g_hold[1] == k); };
    if (ak > K_EMPTY && ak < HOLSTER_KEY_COUNT && own[ak] && home(ak) < 0) { int at = -1; for (int s = HOLSTER_COUNT - 1; s >= 0; s--) if (slot_accepts(s, ak) && !cl_no1361(s) && !held(g_clSlot1348[s])) { if (at < 0) at = s; if (!guest[s] && (int)(g_holsterSlot[s] + 0.5f) != g_clSlot1348[s]) { at = s; break; } } for (int s = HOLSTER_COUNT - 1; s >= 0 && at < 0; s--) if (slot_accepts(s, ak) && !held(g_clSlot1348[s])) at = s; if (at >= 0) g_clSlot1348[at] = guest[at] = ak; }
    static bool tb[2]; for (int h = 0; h < 2; h++) { const bool b = host_thumbrest(h); if (b && !tb[h] && !menu && T.valid && sf.hand[h].valid && !grip[h] && g_hold[h] == K_EMPTY) { const int s = holster_at(grip_point(sf.hand[h]));
            if (s >= 0 && s < HOLSTER_COUNT && g_clSlot1348[s] && !held(g_clSlot1348[s])) { const int c = g_clSlot1348[s]; int nx = 0; for (int i = 1; i < HOLSTER_KEY_COUNT && !nx; i++) { const int k = 1 + (c - 1 + i) % (HOLSTER_KEY_COUNT - 1); if (own[k] && home(k) < 0 && slot_accepts(s, k)) nx = k; }
                if (nx) { g_clSlot1348[s] = guest[s] = nx; host_haptic(40); LOG("MPVR_CLASSIC_EXP_1348: the thumb at holster %d: %s -> %s", s, kKeyLabel[c], kKeyLabel[nx]); } } } tb[h] = b; }
    if (memcmp(before, g_clSlot1348, sizeof before) || tn - lgT > 20.0) { lgT = tn; int no = 0; for (int k = 1; k < HOLSTER_KEY_COUNT; k++) if (own[k] && home(k) < 0) no++;
        LOG("MPVR_CLASSIC_EXP_1348: holsters %d %d %d %d %d %d (weapon keys), active key %d, %d owned without a holster; original models %d", g_clSlot1348[0], g_clSlot1348[1], g_clSlot1348[2], g_clSlot1348[3], g_clSlot1348[4], g_clSlot1348[5], ak, no, (int)classic_orig1348()); } }
void holster_update(const HostStereoFrame& sf, const uint8_t* player) {
    { extern double g_storyCineT; if (g_storyCineT > g_cine757) g_cine757 = g_storyCineT; }   // DEV760
    music_game_mute_tick(); menu_music1352(*(const bool*)&s_musMuted1352);
    { hsnd::prepare(); static bool l1239; if (!l1239 && hsnd::ready()) { l1239 = true; LOG("MPVR_SND_EARLY_DEV1239: the shot / pump sound stream is open before the first shot"); } }   /* DEV1239 */
    if(g_dmMenuActive){
        if((g_isInMenu&&*g_isInMenu)||g_panelOpen)return;
        holster_menu_end();
    }
    if (g_hsAdj1503 > 0.5f && !g_classic936 && g_isInGame && *g_isInGame && !(g_isInMenu && *g_isInMenu)) {   /* MPVR_HOLSTER_ADJ_END_1340: placing the holsters belongs to the house: the game runs, it ends */
        for (int h = 0; h < 2; h++) s_ha1503[h] = -1; g_hsAdj1503 = 0.f; options_save_now(); dmoff_io1273(true); holster_ammo_save();
        LOG("MPVR_HOLSTER_ADJ_END_1340: HOLSTERS BY HAND was still ON: the game runs, it is OFF now, the places are kept"); }
    static bool logged;
    if (!logged) { logged = true; LOG("%s: holsters %s, slots %d %d %d %d %d (MPVR_HOLSTER_FIX_0956)", kMarker, g_holsterOn > 0.5f ? "ON" : "OFF",
                                      slot_key(0), slot_key(1), slot_key(2), slot_key(3), slot_key(4)); }
    g_meshN = 0; g_remNFr = 0; g_remFrBase = -1;   // DEV366
    g_groundBase = -1;   // MPVR_GROUND_GUN_0910
    g_dmDraw = false;   // MPVR_DISCMAN_DEV17
    discman_input();   // MPVR_MUSIC_DEV19
    g_sndFrame = sf;   // MPVR_HANDLING_SOUND_0900
    g_lastFrameHands[0] = sf.hand[0]; g_lastFrameHands[1] = sf.hand[1];   // MPVR_PAINKILLER_0900: for the bottle's pose when it is drawn
    if (g_holsterSounds > 1.5f || g_dryFireSound > 0.5f || g_uziReloadSound > 0.5f) hsnd::prepare();   // once: clips and stream on a worker thread
    g_modelStow = false;   // MPVR_HOLSTER_MODELS_DEV11
    { static bool once1155; if (!once1155) { once1155 = true; char mk[640]; snprintf(mk, sizeof mk, "%s/mpvr_hidebody1155.done", g_root); if (FILE* f = fopen(mk, "r")) fclose(f); else { if (g_hideBody < 0.5f) { g_hideBody = 1.f; options_save_now(); } if (FILE* w = fopen(mk, "w")) fclose(w); LOG("MPVR_HIDE_BODY_LOCK_1155: HIDE PLAYER BODY turned back ON once (the row stays and works)"); } } }
    { static float l1155 = -1.f; if (g_hideBody != l1155) { l1155 = g_hideBody; LOG("MPVR_HIDE_BODY_LOCK_1155: HIDE PLAYER BODY %s: the holsters, weapons and pick-ups work either way", g_hideBody > 0.5f ? "ON" : "OFF"); } }   /* MPVR_HIDE_BODY_LOCK_1155 */
    const bool canRun = g_holsterOn > 0.5f && sf.valid && player && g_firstPerson > 0.5f && g_gunAtHand > 0.5f &&
                        g_aimActive && g_stereoOn && game_resolve();
    if (!canRun && g_isInGame && *g_isInGame) { static double l1154; const double t1154 = now_s(); if (t1154 - l1154 > 2.0) { l1154 = t1154;   /* MPVR_HOLSTER_OFF_WHY_1154 */
        LOG("MPVR_HOLSTER_OFF_WHY_1154: holsters OFF: holsterOn %.0f frame %d player %d firstPerson %.0f hideBody %.0f gunAtHand %.0f aimActive %d stereo %d resolve %d", g_holsterOn, (int)sf.valid, player ? 1 : 0, g_firstPerson, g_hideBody, g_gunAtHand, (int)g_aimActive, (int)g_stereoOn, (int)game_resolve()); } }
    if (!canRun) {
        g_active = false; g_gripPrev[0] = g_gripPrev[1] = false; g_dmHand = -1;   // MPVR_DISCMAN_DEV16
        if (g_holsterOn < 0.5f && second_weapon_on()) second_weapon_stop("weapon selection: buttons");
        return;
    }
    game_ids(player);
    update_torso(sf);
    if (!T.valid) { static double l1154b; const double t1154 = now_s(); if (t1154 - l1154b > 2.0) { l1154b = t1154; LOG("MPVR_HOLSTER_OFF_WHY_1154: holsters OFF: no torso (T not valid)"); } g_active = false; g_dmHand = -1; return; }
    if (g_musicOn < 0.5f) { g_dmSlotOk = false; g_dmHand = -1; }   // MPVR_DISCMAN_OFF_DEV29: MUSIC (DISCMAN) OFF: no Discman on the body or in a hand
    else {   // MPVR_DISCMAN_DEV16: the belt slot follows the torso
        g_dmSlot = dm_pos1273();   /* MPVR_HOLSTER_PLACE_1273 */
        g_dmUp = T.up; g_dmFwd = T.fwd; g_dmSlotOk = g_dmBody1192 > 0.5f || g_dmHand >= 0;   /* MPVR_DISCMAN_BODY_1192 */
    }
    {   // MPVR_PAINKILLER_0900: the bottle's slot (upright on the belt, turned by the calibration: yaw about up, pitch about right, roll about forward)
        g_pkSlot = vadd(T.neck, vadd(vadd(vmul(T.right, kPkPos[0] + g_pkOff[0]), vmul(T.up, kPkPos[1] + g_pkOff[1])), vmul(T.fwd, kPkPos[2] + g_pkOff[2])));
        V x = T.right, y = T.up, z = T.fwd;
        x = pk_turn(x, T.up, g_pkRot[1]); z = pk_turn(z, T.up, g_pkRot[1]);
        y = pk_turn(y, x, g_pkRot[0]); z = pk_turn(z, x, g_pkRot[0]);
        x = pk_turn(x, z, g_pkRot[2]); y = pk_turn(y, z, g_pkRot[2]);
        g_pkX = x; g_pkY = y; g_pkZ = vmul(z, -1.f);   // the mesh's z points back (as the controller frame)
        g_pkSlotOk = true;
    }
    void* ar = arsenal_of(player);
    const int activeId = ar ? G.activeId(ar) : -1;
    const bool menu = (g_isInMenu && *g_isInMenu) || g_panelOpen || !(g_isInGame && *g_isInGame);
    const double now = now_s();
    // MPVR_CROUCH_STEADY_0910: a hand whose tracking drops for a moment (crouching, the controller low by the body) still holds what it holds
    static double validT[2];
    for (int h = 0; h < 2; h++) if (sf.hand[h].valid) validT[h] = now_s();
    extern bool g_itDel[2]; extern double g_itDelT[2]; const auto del970 = [&](int q) { if (menu || !g_itDel[q]) return false; if (g_itDelT[q] == 0.0) g_itDelT[q] = now_s(); else if (now_s() - g_itDelT[q] > 1.0) { g_itDel[q] = false; return false; } return true; };   /* DEV970: the delete row: out of the hand at once */
    const bool grip[2] = {grip_held(0) && now_s() - validT[0] < 0.5 && !del970(0), grip_held(1) && now_s() - validT[1] < 0.5 && !del970(1)};
    if (player != g_lastPlayer) { g_pcReset925 = true; g_lastPlayer = player; g_pendingId = -1; g_lastActive = -2; g_hold[0] = g_hold[1] = K_EMPTY; g_stow = false; g_dmHand = -1; g_dmPutOn = false; gun_dm_clear(); }

    classic_holsters1348(sf, player, activeId, grip, menu);   /* MPVR_CLASSIC_EXP_1348 */
    // The game's own weapon changes.
    if (g_pendingId >= 0) {
        if (activeId == g_pendingId) g_pendingId = -1;
        else if (++g_pendingFrames > 90) {
            LOG("%s: the game did not take weapon id %d (active %d): the hands follow the game", kMarker, g_pendingId, activeId);
            g_pendingId = -1;
            adopt(activeId, grip);
        }
    } else if (activeId != g_lastActive && activeId >= 0 && !((g_hold[0] || g_hold[1]) && activeId == desired_id(activeId))) {   // DEV570
        const int physicalPrimary=single_id(g_hold[g_prim]);
        const bool pickupAutoSwitch=!menu && g_active && ar &&
            !g_storyCine && (key_firearm(g_hold[0]) || key_firearm(g_hold[1])) &&   // DEV599: every auto-switch while a hand holds a gun
            desired_id(activeId)>=0 && desired_id(activeId)!=activeId &&
            G.canSwitch(ar,desired_id(activeId));
        
        bool took821 = false;   // DEV821: a scene's script made the gun in the hands unavailable (not empty): it stays
        if (!menu && ar && g_lastActive > 0 && activeId != g_lastActive && (key_firearm(g_hold[0]) || key_firearm(g_hold[1]))) { static auto accessInv = (void* (*)(void*, int))dlsym(g_lib, "_ZN15X_WeaponArsenal21accessWeaponInventoryEi"); static auto isGun = (bool (*)(const void*, int))dlsym(g_lib, "_ZNK17X_WeaponInventory14isGunAvailableEi"); static auto setGun = (void (*)(void*, int, bool))dlsym(g_lib, "_ZN17X_WeaponInventory15setGunAvailableEib");
            void* inv = accessInv && isGun && setGun ? accessInv(ar, g_lastActive) : nullptr; if (inv && !isGun(inv, g_lastActive)) { setGun(inv, g_lastActive, true); took821 = true; } }
        if (!menu && ar && now_s() - g_cine757 < 1.0 && (key_firearm(g_hold[0]) || key_firearm(g_hold[1])) && desired_id(activeId) >= 0 && desired_id(activeId) != activeId) {   // DEV756: after a scene: the hands keep it
            g_reequip756 = desired_id(activeId); g_reequipT756 = now_s(); LOG("MPVR_SCENE_KEEP_DEV756: the scene ended, active %d: the hands keep %d / %d, weapon %d comes back", activeId, g_hold[0], g_hold[1], g_reequip756);
        } else if (took821) {   // DEV821
            LOG("MPVR_SCENE_GUN_DEV821: a script took weapon %d from the hands (switched to %d): available again, the hands keep %d / %d", g_lastActive, activeId, g_hold[0], g_hold[1]);
            request_equip(player, g_lastActive);
        } else if(pickupAutoSwitch){
            LOG("MPVR_MIXED_HAND_DEV195: native auto-equip id %d belongs to other hand; restoring primary %d, preserving hands %d/%d",activeId,physicalPrimary,g_hold[0],g_hold[1]);
            request_equip(player,desired_id(activeId)); // existing verified game-thread equip and timeout handling
        } else {
        LOG("MPVR_SCENE_DIAG_DEV758: %.2f s after a scene, menu %d, active %d, hands %d / %d, wanted %d", now_s() - g_cine757, (int)menu, (int)g_active, g_hold[0], g_hold[1], desired_id(activeId)); if (g_lastActive != -2) LOG("%s: the game changed the weapon to id %d", kMarker, activeId);
        // MPVR_EMPTY_0900: the game left an empty weapon by itself: nothing else jumps into the gripping hand
        const bool first759 = g_lastActive == -2 && !g_hold[0] && !g_hold[1];   // DEV759: after a load or a new level: into its holster, a new press takes it
        if (first759) { for (int h = 0; h < 2; h++) if (grip[h]) g_usedPress[h] = true; LOG("MPVR_LOAD_HANDS_DEV759: weapon %d stays out of the hands (grips %d %d)", activeId, (int)grip[0], (int)grip[1]); }
        const bool emptied = g_lastActive >= 0 && ar && !G.canSwitch(ar, g_lastActive);
        const bool noGrip[2] = {false, false};
        if (emptied) for (int h = 0; h < 2; h++) g_dry[h] = grip[h] && g_hold[h] != K_EMPTY;   // MPVR_HANDLING_SOUND_0900
        if (emptied) LOG("MPVR_EMPTY_0900: weapon id %d is empty: id %d waits in its holster, the hand lets go", g_lastActive, activeId);
        adopt(activeId, emptied || first759 ? noGrip : grip);
        if ((emptied || first759) && !g_stow && !g_hold[0] && !g_hold[1]) {   // MPVR_EMPTY2_0900: no holster of its own: hidden instead of the WEAPON HAND
            g_stow = true; g_stowKey = key_of_id(activeId);
            LOG("MPVR_EMPTY2_0900: id %d has no holster: kept out of the hand until a grip away from the holsters takes it", activeId);
        }
        }
    }
    g_lastActive = activeId;
    if (g_storyCine) g_cine757 = now_s();   // DEV757
    if (g_reequip756 >= 0) {   // DEV756: as soon as the loadout is back
        if (activeId == g_reequip756 || !(g_hold[0] || g_hold[1])) g_reequip756 = -1;
        else if (ar && G.canSwitch(ar, g_reequip756)) { LOG("MPVR_SCENE_KEEP_DEV756: weapon %d equipped again", g_reequip756); request_equip(player, g_reequip756); g_reequip756 = -1; }
        else if (now_s() - g_reequipT756 > 1.0) { const bool ng756[2] = {false, false}; LOG("MPVR_SCENE_KEEP_DEV756: weapon %d did not come back: the hands let go", g_reequip756); g_reequip756 = -1; adopt(activeId, ng756); }
    }
    if (g_objLog) for (int h=0;h<2;h++) if (g_hold[h] && key_back_only(g_hold[h])) {
        static double tl[2]; if (now_s()-tl[h]>.25) { tl[h]=now_s();
            float w[3]; holster_hand_where(h,w);
            LOG("MPVR_BACK_PROBE_DEV184: hand %d key %d valid %d grip %d right %.3f up %.3f forward %.3f slot %d",h,g_hold[h],sf.hand[h].valid,grip[h],w[0],w[1],w[2],holster_at(grip_point(sf.hand[h])));
        }
    }
    throw_track_hands(sf, now_s());   // MPVR_THROW_0900
    if (T.valid && T.neck.y > g_neckTop) g_neckTop = T.neck.y;
    throw_update(now_s(), key_of_id(activeId));
    g_active = true;

    { const bool mo = g_nbSel > 0.5f; if (gun_pocket_of(mo ? 13 : 12) <= 0 && gun_pocket_of(mo ? 12 : 13) > 0) g_nbSel = mo ? 0.f : 1.f; }   // DEV672: it shows what is in it
    if (T.valid && !menu) {   // DEV665: an empty hand at a belt holster, the thumb on its thumbrest: the other item (grenade / Molotov; painkillers / lighter)
        for (int h = 0; h < 2; h++) belt_touch(h, sf.hand[h], !grip[h] && g_hold[h] == K_EMPTY && g_pkHand != h && g_ltHand != h && g_dmHand != h && !gun_nb_type(h) && !gun_item_in_hand(h));   /* MPVR_BELT_1342 */
        static bool pb[2]; const V ns = nb_slot(); for (int h = 0; h < 2; h++) { const bool b = host_thumbrest(h); if (b && !pb[h] && sf.hand[h].valid && g_hold[h] == K_EMPTY && g_pkHand != h && g_ltHand != h && !gun_nb_type(h)) { const V gh = grip_point(sf.hand[h]); float* sel = vlen(vsub(gh, ns)) < 0.12f ? &g_nbSel : g_pkSlotOk && vlen(vsub(gh, g_pkSlot)) < 0.12f ? &g_pkSel : nullptr; if (sel && belt_nearer1342(&gh.x, sel == &g_nbSel ? 0 : 1)) sel = nullptr; if (sel) { *sel = *sel > 0.5f ? 0.f : 1.f; host_haptic(25); options_save_now(); LOG("MPVR_BELT_NADE_DEV665: hand %d: %s", h, sel == &g_nbSel ? (g_nbSel > 0.5f ? "Molotov" : "grenade") : (g_pkSel > 0.5f ? "lighter" : "painkillers")); } } pb[h] = b; } }
    if (g_pkHand >= 0) {   // MPVR_PAINKILLER_0900: held while the grip is held; at the mouth one dose (the game's own painkiller button)
        g_pkReleaseFrames = grip[g_pkHand] ? 0 : g_pkReleaseFrames + 1;
        if (g_pkReleaseFrames >= 2 || !sf.hand[g_pkHand].valid) { LOG("MPVR_PAINKILLER_0900: bottle back in its slot"); g_pkHand = -1; host_haptic(20); { void armory_item_stow_snd(); armory_item_stow_snd(); }   /* DEV826: the painkiller put away */ }
        else if (!menu && now >= g_pkNext) {
            const HostStereoEye& e0 = sf.eye[0];
            const HostStereoEye& e1 = sf.eye[1];
            const Quat hq = {e0.quat[0], e0.quat[1], e0.quat[2], e0.quat[3]};
            const V head = {(e0.pos[0] + e1.pos[0]) * 0.5f, (e0.pos[1] + e1.pos[1]) * 0.5f, (e0.pos[2] + e1.pos[2]) * 0.5f};
            const V mouth = vadd(head, qv(hq, {0.f, -0.08f, -0.07f}));
            if (vlen(vsub(grip_point(sf.hand[g_pkHand]), mouth)) < 0.12f) {
                static auto count = (int (*)(const void*))dlsym(g_lib, "_ZNK11X_Character18getPainkillerCountEv");
                static auto health = (float (*)(const void*))dlsym(g_lib, "_ZNK11X_Character19getNormalizedHealthEv");
                const int n = count ? count(player) : 0;
                const float hp = health ? health(player) : 1.f;
                g_pkNext = now + 1.5;
                if (n > 0 && hp < 0.999f) { g_pkPressUntil = now + 0.15; host_haptic(60); LOG("MPVR_PAINKILLER_0900: bottle at the mouth: painkiller taken (had %d, health %.2f)", n, hp); }
                else { host_haptic(10); LOG("MPVR_PAINKILLER_0900: bottle at the mouth: nothing taken (painkillers %d, health %.2f)", n, hp); }
            }
        }
    }
    if (g_ltHand >= 0) {   // DEV609: held while the grip is held; the trigger opens and lights it
        extern bool g_lighterWant; HostInput li; host_get_input(&li); static bool ptr; const bool tr = li.axes[g_ltHand == 1 ? 5 : 4] > 0.6f; { extern void armory_lighter_input(const HostInput&, int, bool, const HostHand*); { const HostHand lh982 = adj_hand982(sf.hand, g_ltHand); armory_lighter_input(li, g_ltHand, tr && !ptr, &lh982); } } ptr = tr;   // DEV624: the right stick turns as ever
        if (!grip[g_ltHand] || !sf.hand[g_ltHand].valid) { extern bool g_lighterStickBusy, g_lighterLit; if (sf.hand[g_ltHand].valid) { void armory_item_stow_snd(); armory_item_stow_snd(); }   /* DEV826: the lighter put away */ g_ltHand = -1; g_lighterWant = false; g_lighterLit = false; g_lighterStickBusy = false; }
    }
    if (g_dmHand >= 0) {   // MPVR_DISCMAN_DEV16: the hand holds it only while the grip is held (also in menus)
        g_dmReleaseFrames = grip[g_dmHand] ? 0 : g_dmReleaseFrames + 1;
        if (g_dmReleaseFrames >= 2 || !sf.hand[g_dmHand].valid) {
            { const V pc = {g_dmPose.c[0], g_dmPose.c[1], g_dmPose.c[2]}; if (g_dmDraw && sf.hand[g_dmHand].valid && g_dmSlotOk && vlen(vsub(pc, g_dmSlot)) > kDiscmanReach * 1.6f) { gun_dm_put(g_dmPose); g_dmPutOn = true; } else { gun_dm_clear(); g_dmPutOn = false; } }   // DEV650: away from the belt it stays there
            LOG("%s: MPVR_DISCMAN_DEV16: hand %d put the Discman back into its slot", kMarker, g_dmHand);
            g_dmHand = -1;
            host_haptic(20);
        }
    }
    if (!menu) {
        for (int h = 0; h < 2; h++) {
            if (g_ammoHold[h]) {   // DEV227: the ammo box taken instead of a second Beretta / Ingram: collected at the body, or when let go (Max's own weapons stay as they are)
                void gun_handling_sound(int kind); bool holster_hand_at_body(int hh); bool holster_hand_behind_back(int hh);
                const bool late = now - g_ammoHoldT[h] > 0.4;
                if (!sf.hand[h].valid || (!grip[h] && now - g_ammoHoldT[h] > 0.15) || (late && (holster_hand_at_body(h) || holster_hand_behind_back(h)))) { g_ammoHold[h] = 0; gun_handling_sound(3); host_haptic(40); LOG("MPVR_AMMO_HOLD_DEV227: hand %d: the ammo box collected", h); }
            }
            if (grip[h] && !g_gripPrev[h]) { g_gripDownAt[h] = now; g_usedPress[h] = false; }
            if (g_dmHand == h) { g_usedPress[h] = true; continue; }   // MPVR_DISCMAN_DEV16: this hand holds the Discman; weapons are not touched
            if (g_pkHand == h) { g_usedPress[h] = true; continue; }   // MPVR_PAINKILLER_0900: this hand holds the bottle
            {   // MPVR_HANDLING_SOUND_0900: dry fire: each new trigger pull of a gripping hand with no ammo clicks once (the game plays no such sound)
                const bool pull = trigger_value(h ? 5 : 4) >= 0.2f;
                if (!grip[h]) g_dry[h] = false;
                bool gun_second_out_of_ammo(); bool second_weapon_on();   // DEV339: each hand its own weapon
                const bool gunHand = holster_gun_hand() == h || key_pair(g_hold[0], g_hold[1]);
                const bool emptyGun = g_hold[h] && !key_melee(g_hold[h]) && !g_stow && (gunHand ? gun_active_out_of_ammo() : second_weapon_on() && gun_second_out_of_ammo());
                if (pull && !g_trigPrev[h] && grip[h] && g_barrelHoldHand != h && (g_dry[h] || emptyGun)) { if (g_dryFireSound > 0.5f) holster_enhanced_sound(hsnd::DRYFIRE, h); else gun_handling_sound(2); }
                g_trigPrev[h] = pull;
            }
            const int k = g_hold[h];
            const int other = g_hold[1 - h];
            if (k) {
                g_releaseFrames[h] = grip[h] ? 0 : g_releaseFrames[h] + 1;
                if (g_releaseFrames[h] == 1) { g_relVel[h] = g_handVel[h];   /* DEV483: the hand as it let go (the house) */ g_relW[h] = g_handW[h]; /* DEV189: angular motion at release, independent of the older linear-speed peak */ }   // MPVR_THROW_PEAK_0910: the swing as the hand opened
                if (g_releaseFrames[h] < (key_long(k) && vlen(g_relVel[h]) <= 1.2f ? 8 : 2)) continue;   /* DEV1013 */   /* DEV483: at once (DEV489 undone) */   /* DEV483: at once (was 7) */   // MPVR_WALL_MOVE_0910: 0.1 s up (a flickering grip keeps the weapon)
                // Released. A long gun the other hand supports stays with that hand (hand-over); otherwise it goes back to its holster.
                extern double g_twoHandLastT; extern int g_twoHandLastSupport;   // MPVR_BARREL_HOLD_0910: a two-hand hold that just ended counts
                if (key_long(k) && !other && ((g_vrTwoHandAttached && g_vrTwoHandSupport == 1 - h) || (now_s() - g_twoHandLastT < 0.3 && g_twoHandLastSupport == 1 - h)) && grip[1 - h]) {
                    g_hold[1 - h] = k; g_hold[h] = K_EMPTY; g_prim = 1 - h; g_usedPress[1 - h] = true;
                    g_barrelHoldHand = 1 - h; g_barrelHoldKey = k; { void gun_rear_mark(int, int); gun_rear_mark(1 - h, h); } { void gun_front_seat(int, int, const HostHand*); gun_front_seat(1 - h, k, &sf.hand[1 - h]); } LOG("MPVR_BARREL_HOLD_0910: hand %d holds %s by the barrel", 1 - h, kKeyLabel[k]);
                    { const int si = sp_in_hand(h); if (si >= 0) g_sp[si].hand = 1 - h; }   // MPVR_SPARE_0910
                    LOG("%s: %s handed over to hand %d", kMarker, kKeyLabel[k], 1 - h);
                    continue;
                }
                if (armory_case_game_put(h, k)) { g_casePut1305[h] = true; g_hold[h] = K_EMPTY; if (h == g_prim && other) g_prim = 1 - h; g_releaseFrames[h] = 0; holster_sound(false, k, h); continue; }   /* MPVR_CASE_ARSENAL_DEV1291: back into the case */
                g_extraKey[h]=0;g_groundKey[h]=0; // DEV206: physical weapons never turn into ammo on body contact
                const int spi = sp_in_hand(h);
                if (spi >= 0 && k == g_sp[spi].key) {   // MPVR_SPARE_0910: the spare: into a holster without a weapon, else into the world
                    g_hold[h] = K_EMPTY; g_sp[spi].hand = -1;
                    if (!other) { g_stow = true; g_stowKey = k; } else if (h == g_prim) g_prim = 1 - h;
                    const int s = holster_free_at(grip_point(sf.hand[h]), player, h, k, true);   // DEV571
                    const bool fast = g_modThrow > 0.5f && vlen(g_relVel[h]) > 0.25f;   // DEV285: as the own weapons   /* DEV482: as the house (was 1.2) */
                    const V zero = {0.f, 0.f, 0.f};
                    host_haptic(20);
                    const int there = s >= 0 ? slot_key(s) : K_EMPTY;
                    const bool out = there && (there == other || gun_thrown(there));   // its weapon is out (the other hand, thrown): the holster is free
                    bool canPlace = slot_accepts(s, k) && sp_in_slot(s) < 0 && (!there || !owned(player, there) || out);
                    int freeSlot = -1;   // DEV233: every weapon stays itself: the weapon the spare would push out of the holster needs an empty holster of its own, else the spare is not put there (it was left without a holster and vanished)
                    if (canPlace && out) {
                        for (int o = 0; o < HOLSTER_COUNT; o++) if (o != s && slot_accepts(o, there) && sp_in_slot(o) < 0 && (!slot_key(o) || !owned(player, slot_key(o)))) { freeSlot = o; break; }
                        if (freeSlot < 0) LOG("MPVR_FREE_SLOT_DEV570: %s is out and has no free holster now; the spare takes holster %d", kKeyLabel[there], s);
                    }
                    if (canPlace) {
                        if (out) {   // that weapon moves to the empty holster
                            for (int o = 0; o < HOLSTER_COUNT; o++) g_slotOv[o] = slot_key(o);
                            g_slotOv[s] = K_EMPTY; if (freeSlot >= 0) g_slotOv[freeSlot] = there;
                            LOG("MPVR_SPARE_0910: %s moves to holster %d", kKeyLabel[there], home_of(there));
                        }
                        g_sp[spi].slot = s; holster_sound(false, k, h);
                        LOG("MPVR_SPARE_0910: the spare %s into holster %d", kKeyLabel[k], s);
                    } else if (gun_throw(sf.hand[h], h, k, &g_handPos[h].x, fast ? &g_relVel[h].x : &zero.x, &g_handAx[h][0].x, &g_handAx[h][1].x, &g_handAx[h][2].x, fast ? &g_relW[h].x : &zero.x, true)) {
                        LOG("MPVR_SPARE_0910: the spare %s %s", kKeyLabel[k], fast ? "thrown" : "dropped");
                    } else { g_hold[h]=k;g_sp[spi].hand=h;g_stow=false;g_releaseFrames[h]=0;g_usedPress[h]=true; } // failed placement retains the physical weapon instead of deleting it
                    continue;
                }
                if (g_modFreeHolster > 0.5f && k != K_OTHER) {   // MPVR_FREE_HOLSTER_0910: let go at another holster whose weapon is not in it
                    const int s = holster_free_at(grip_point(sf.hand[h]), player, h, k, false);   // DEV571
                    const int there = s >= 0 ? slot_key(s) : K_EMPTY;
                    if (slot_accepts(s, k) && sp_in_slot(s) < 0 && there != k && (!key_back_only(k) || back_slot(s)) && (!there || there == other || !owned(player, there) || gun_thrown(there))) {   // MPVR_NEAREST_SLOT_DEV183: nearest slot wins; no enlarged home radius over neighbouring front slots
                        const int old = home_of(k);
                        for (int o = 0; o < HOLSTER_COUNT; o++) g_slotOv[o] = slot_key(o);   // the current set, then the change
                        g_slotOv[s] = k;
                        if (old >= 0) g_slotOv[old] = there && slot_accepts(old, there) && owned(player, there) ? there : K_EMPTY;
                        LOG("MPVR_NEAREST_SLOT_DEV183: %s moved %d -> %d (nearest grip slot)", kKeyLabel[k], old, s);
                        LOG("MPVR_FREE_HOLSTER_0910: %s put into holster %d (its holster was %d)", kKeyLabel[k], s, old);
                    }
                }
                if (k != K_OTHER && home_of(k) < 0 && key_firearm(k)) {   // MPVR_NO_FLOATER_0910
                    g_hold[h] = K_EMPTY;
                    if (!other) { g_stow = true; g_stowKey = k; } else if (h == g_prim) g_prim = 1 - h;
                    const bool thrownNH = g_modThrow > 0.5f && (g_modThrowWorld > 0.5f || (!other && !second_weapon_on())) && !g_fly.on && vlen(g_relVel[h]) > 1.2f;
                    bool worldNH = false;
                    if (thrownNH) worldNH = gun_throw(sf.hand[h], h, k, &g_handPos[h].x, &g_relVel[h].x, &g_handAx[h][0].x, &g_handAx[h][1].x, &g_handAx[h][2].x, &g_relW[h].x);
                    else if (g_modPutDown > 0.5f || g_itDel[h]) { const V zeroNH = {0.f, 0.f, 0.f}; worldNH = gun_throw(sf.hand[h], h, k, &g_handPos[h].x, &zeroNH.x, &g_handAx[h][0].x, &g_handAx[h][1].x, &g_handAx[h][2].x, &zeroNH.x, false); }
                    if(!worldNH){g_hold[h]=k;g_stow=false;g_releaseFrames[h]=0;g_usedPress[h]=true;}
                    host_haptic(20);
                    LOG("MPVR_NO_FLOATER_0910: hand %d let go of %s (no holster): %s", h, kKeyLabel[k], worldNH ? (thrownNH ? "thrown into the world" : "put down in the world") : "hidden until a grip takes it");
                    continue;
                }
                if (k == K_OTHER || home_of(k) < 0) {   // no holster of its own: it stays the game's weapon in the WEAPON HAND, as without holsters
                    g_hold[h] = K_EMPTY;
                    if (!other) g_stow = false;
                    continue;
                }
                { float w[3]; holster_hand_where(h,w); LOG("MPVR_RELEASE_POSE_DEV184: key %d hand %d valid %d right %.3f up %.3f forward %.3f slot %d",k,h,sf.hand[h].valid,w[0],w[1],w[2],holster_at(grip_point(sf.hand[h]))); }
                const int releaseSlot = holster_free_at(grip_point(sf.hand[h]), player, h, k, false); if (releaseSlot < 0) LOG("MPVR_RELEASE_SLOT_DEV571: no free holster for %s here: it stays where it is let go", kKeyLabel[k]); // MPVR_NEAREST_SLOT_DEV183: same grip point as free-slot selection
                g_hold[h] = K_EMPTY;
                if (!other) { g_stow = true; g_stowKey = k; }
                const bool thrown = g_modThrow > 0.5f && (g_modThrowWorld > 0.5f || (!other && !second_weapon_on())) && !g_fly.on && vlen(g_relVel[h]) > 1.2f &&   // MPVR_THROW_0900
                                   (releaseSlot < 0 || !slot_accepts(releaseSlot, k) || (key_back_only(k) && !back_slot(releaseSlot))); // a release into a compatible slot is a stow, even during a fast move   // a quick release at its own holster still puts it away
                if (thrown) {
                    if (!gun_throw(sf.hand[h], h, k, &g_handPos[h].x, &g_relVel[h].x, &g_handAx[h][0].x, &g_handAx[h][1].x, &g_handAx[h][2].x, &g_relW[h].x))   // MPVR_THROW_WORLD_0910
                    g_fly = {true, k, g_handPos[h], g_handVel[h], g_handAx[h][0], g_handAx[h][1], g_handAx[h][2], g_handW[h], now};
                    LOG("MPVR_THROW_0900: hand %d threw %s at %.1f m/s (the hand %.1f m/s when it let go)", h, kKeyLabel[k], vlen(g_relVel[h]), vlen(g_handVel[h]));
                }
                else if (h == g_prim) g_prim = 1 - h;
                bool placed = false;
                if (!thrown && (g_itDel[h] || (g_modPutDown > 0.5f && (!slot_accepts(releaseSlot, k) || (key_back_only(k) && !back_slot(releaseSlot)))))) {   /* DEV970: deleted whatever is near */   // MPVR_HEAVY_BACK_0910: a heavy weapon let go at a front holster falls to the ground   // MPVR_PUTDOWN_0910: let go away from the holsters: it stays there
                    const V zero = {0.f, 0.f, 0.f};
                    placed = gun_throw(sf.hand[h], h, k, &g_handPos[h].x, &zero.x, &g_handAx[h][0].x, &g_handAx[h][1].x, &g_handAx[h][2].x, &zero.x, false);
                    if (placed) LOG("MPVR_PUTDOWN_0910: hand %d put %s down", h, kKeyLabel[k]);
                }
                host_haptic(20);
                LOG("%s: hand %d let go of %s: back in holster %d", kMarker, h, kKeyLabel[k], home_of(k));
                if (!thrown && !placed) { void gun_ammo_forget(int key); gun_ammo_forget(k); }   // MPVR_AMMO_LATER_0910: in the holster (on the body): its ammo
                if (!thrown && !placed) holster_sound(false, k, h);   // MPVR_HANDLING_SOUND_0900 (a thrown weapon sounds when it is back in its holster)
                continue;
            }
            g_releaseFrames[h] = 0;
            if (grip[h] && g_dmHand != h && g_pkHand != h) {   // MPVR_THROW_WORLD_0910: a thrown weapon in the world (flying or lying) within reach
                const V gw = grip_point(sf.hand[h]);
                bool sp = false;
                if (const int ck = gun_catch(&gw.x, &sp, h)) {   // into the hand as a draw (also as the second weapon)
                    LOG("MPVR_THROW_WORLD_0910: hand %d took %s%s", h, kKeyLabel[ck], sp ? " (the spare one)" : ""); { extern double g_thrownHandT[2]; g_thrownHandT[h] = -10.0; }   // DEV491: caught: in the hand at once
                    if (sp) { for (int si = 0; si < kNSp; si++) if (g_sp[si].key == ck && g_sp[si].hand < 0 && g_sp[si].slot < 0) { g_sp[si] = Spare(); break; } }   // MPVR_SPARE_0910: it becomes the spare again in the hand
                    holster_take_ground(h, ck, sp);
                    continue;
                }
            }
            if (g_fly.on && gun_world_grab_requested(h) && grip[h] && g_dmHand != h && g_pkHand != h && vlen(vsub(grip_point(sf.hand[h]), g_fly.pos)) < 0.2f) {   // MPVR_THROW_0900: caught
                gun_world_grab_consume(h);
                g_hold[h] = g_fly.key; g_prim = h; g_stow = false; g_fly.on = false; g_usedPress[h] = true;
                host_haptic(30);
                holster_sound(true, g_hold[h], h);
                LOG("MPVR_THROW_0900: hand %d caught %s", h, kKeyLabel[g_hold[h]]);
                continue;
            }
            // Empty hand: a grip pressed at a holster (within 0.4 s of the press) takes that holster's weapon.
            if (!grip[h] || g_usedPress[h] || now - g_gripDownAt[h] > 0.4) continue;
            if (mpvr_hand_other_holds(h, 2, "holster")) { g_usedPress[h] = true; continue; }   /* DEV1108: one thing per hand */
            V gp = grip_point(sf.hand[h]);
            if (other && sf.hand[h].valid && sf.hand[1 - h].valid && ((!key_long(other) && gun_held_mesh_touch(1-h,h,other)) || (g_barrelHoldHand==1-h && gun_forehold_at_handle(1-h,h)))) {   /* DEV659: only at its grip: the front hand stays */   // MPVR_BARREL_HOLD_0910: held by the barrel: the free hand takes it
                if (g_barrelHoldHand == 1 - h) {
                    if(!gun_transfer_forehold(1-h,h,single_id(other))){
                        g_usedPress[h]=true;LOG("MPVR_FOREHOLD_DEV196: transfer rejected; no matching captured weapon pose");continue;
                    }
                    g_barrelHoldHand=h;g_barrelHoldKey=other;
                }
                // Hand to hand: the free hand takes the other hand's handgun.
                g_hold[h] = other; g_hold[1 - h] = K_EMPTY; g_prim = h; g_usedPress[h] = true; g_releaseFrames[1 - h] = 0;
                { const int si = sp_in_hand(1 - h); if (si >= 0) g_sp[si].hand = h; }   // MPVR_SPARE_0910
                LOG("%s: %s taken over by hand %d", kMarker, kKeyLabel[other < HOLSTER_KEY_COUNT ? other : 0], h);
                continue;
            }
            if (g_barrelHoldHand == 1 - h) { static double rl; if (now - rl > 0.4) { rl = now; LOG("MPVR_REGRAB_DEV695: hand %d: the grip not taken: other %d, down %.2f s ago", h, other, now - g_gripDownAt[h]); } }
            if (now - g_gripDownAt[h] > 0.4) continue;   // DEV695
            // The existing two-hand grip comes first: at the long gun's fore-end (or already supporting it) the hand does not draw.
            if (key_long(other) && (at_long_gun(sf.hand[1 - h], gp) || (g_vrTwoHandAttached && g_vrTwoHandSupport == h))) { g_usedPress[h] = true; continue; } // support grip owns this whole press, never a holster draw
            if (::sword1226_claims(h)) { static double tc; if (now_s() - tc > 1.0) { tc = now_s(); LOG("MPVR_SWORD_CLAIM_1226: hand %d behind the head: NIGHTWALKER, not a holster", h); } g_usedPress[h] = true; continue; }
            int s = holster_at(gp); if (s >= 0 && s < 4) { const float dd1539 = vlen(vsub(gp, H[s].pos)); if (dd1539 > 0.10f) { static double tl; if (now_s() - tl > 1.0) { tl = now_s(); LOG("MPVR_HOLSTER_NEAR_DEV1539: game: hand %d %.0f cm from front holster %d: not drawn (10 cm)", h, dd1539 * 100.f, s); } s = -1; } }   /* MPVR_HOLSTER_NEAR_DEV1539 */
            if (g_pkHand < 0 && g_pkSlotOk && g_pkSel < 0.5f) {   // MPVR_PAINKILLER_0900: the bottle's slot; a weapon holster closer to the hand still wins
                const float dd = vlen(vsub(gp, g_pkSlot));
                if (dd <= kPkReach) {   // DEV675: before a weapon holster
                    g_pkHand = h; g_pkReleaseFrames = 0; g_usedPress[h] = true;
                    host_haptic(30);
                    LOG("MPVR_PAINKILLER_0900: hand %d took the painkiller bottle", h);
                    continue;
                }
            }
            if (!g_hold[h] && !gun_nb_type(h) && vlen(vsub(gp, nb_slot())) < 0.10f && gun_nb_take(h, g_nbSel > 0.5f ? 32 : 31)) { g_usedPress[h] = true; host_haptic(30); continue; }   // DEV665
            { if (g_pkSel > 0.5f && g_ltHand < 0 && !g_hold[h]) { const V ls = vadd(T.neck, vadd(vadd(vmul(T.right, kPkPos[0] + g_pkOff[0]), vmul(T.up, kPkPos[1] + g_pkOff[1])), vmul(T.fwd, kPkPos[2] + g_pkOff[2]))); const float ld = vlen(vsub(gp, ls));   // DEV609: the lighter on the belt
                if (ld <= kDiscmanReach) {   /* DEV675: before a weapon holster */ g_ltHand = h; g_usedPress[h] = true; host_haptic(30); LOG("MPVR_LIGHTER_DEV609: hand %d took it", h); continue; } } }
            if (const int bs = belt_sel1342(); bs > 0 && g_dmHand != h) { const float bd = vlen(vsub(gp, dm_pos1273()));   /* MPVR_BELT_1342: the book / the remote: the pause, the house opens with it in this hand */
                if (bd <= kDiscmanReach && (s < 0 || bd < vlen(vsub(gp, H[s].pos)))) { g_usedPress[h] = true; s_beltPend = bs; s_beltPendH = h; s_beltPendT = now; g_beltPause1342 = true; g_beltPauseT1342 = now; host_haptic(40); LOG("MPVR_BELT_1342: hand %d took the %s in the mission: the pause", h, bs == 1 ? "book" : "TV remote"); continue; } }
            if (g_dmHand < 0 && g_dmSlotOk) {   // MPVR_DISCMAN_DEV16: the belt slot; a weapon holster closer to the hand still wins
                DiscmanDraw dmPutD; const bool dmPutHere = g_dmPutOn && gun_dm_pose(&dmPutD); const V dmAt = dmPutHere ? V{dmPutD.c[0], dmPutD.c[1], dmPutD.c[2]} : g_dmSlot; const float dd = vlen(vsub(gp, dmAt));   // DEV650
                if (dd <= kDiscmanReach && (dmPutHere || belt_sel1342() <= 0) && (s < 0 || dd < vlen(vsub(gp, H[s].pos)))) { g_beltSel = 0;
                    gun_dm_clear(); g_dmPutOn = false; g_dmHand = h; g_dmReleaseFrames = 0; g_usedPress[h] = true;
                    host_haptic(30);
                    LOG("%s: MPVR_DISCMAN_DEV16: hand %d took the Discman", kMarker, h);
                    continue;
                }
            }
            if (s < 0) {
                continue;
            }
            if (const int si = sp_in_slot(s); si >= 0) {   // MPVR_SPARE_0910: the spare from its holster
                const int sk = g_sp[si].key; g_sp[si] = Spare();
                holster_take_ground(h, sk, true);
                continue;
            }
            const int key = slot_key(s);
            g_usedPress[h] = true;   // one press, one attempt: an empty holster does not pass the grip on to a farther one
            if (!key || (key == other && sp_in_hand(1 - h) < 0) || !owned(player, key) || gun_thrown(key) || armory_case_hides_key(key)) {   /* DEV1291: in the case */   /* MPVR_THROW_WORLD_0910: a thrown weapon is not in its holster */ LOG("%s: hand %d at holster %d: %s", kMarker, h, s, key ? "weapon not owned or in the other hand" : "empty"); continue; }
            const bool pairUp = other && key_pair(other, key);
            const bool mixed = other && !pairUp && ((key_firearm(other) && key_firearm(key)) || (other==K_PIPE && key_firearm(key)) || (key==K_PIPE && key_firearm(other))) && second_weapon_available();
            if (!pairUp && !mixed && !key_melee(key) && ar) {   // explicit physical draw: ownership was checked above; an empty weapon is still usable as an object
                const int target = single_id(key);
                if (target < 0) { LOG("%s: %s cannot be drawn (invalid weapon id)", kMarker, kKeyLabel[key]); continue; }
            }
            if (other && !pairUp && !mixed) { g_hold[1 - h] = K_EMPTY; LOG("%s: %s back to its holster (one weapon at a time here)", kMarker, kKeyLabel[other < HOLSTER_KEY_COUNT ? other : 0]); }
            g_hold[h] = key;
            if (!mixed || (other==K_PIPE && key_firearm(key))) g_prim = h; // firearm stays native primary; pipe uses set 1
            g_stow = false;
            g_releaseFrames[h] = 0;
            host_haptic(30);
            LOG("%s: hand %d drew %s from holster %d%s", kMarker, h, kKeyLabel[key], s, mixed ? " (second weapon)" : "");
            holster_sound(true, key, h);   // MPVR_HANDLING_SOUND_0900
        }
    }
    {   // MPVR_WALL_MOVE_0910: an empty hand gripping the wall pushes Max along it
        extern float g_modWallPush; extern float g_wallMove[2]; extern int g_wallGrabHand; bool vr_hand_at_wall(int h);
        static bool grab[2]; static V prev[2]; static double tPrev;
        const double tn = now_s(); const float dt = (float)fmax(1e-3, fmin(0.05, tn - tPrev)); tPrev = tn;
        float mx = 0.f, mz = 0.f; int n = 0;
        for (int h = 0; h < 2; h++) {
            const bool can = !menu && g_modWallPush > 0.5f && sf.hand[h].valid && holster_hand_free(h);
            if (!grip[h] || !can) { if (grab[h]) LOG("MPVR_WALL_MOVE_0910: hand %d lets go of the wall", h); grab[h] = false; continue; }
            const V p = grip_point(sf.hand[h]);
            if (!grab[h] && !g_gripPrev[h] && vr_hand_at_wall(h)) { grab[h] = true; prev[h] = p; g_usedPress[h] = true; host_haptic(20); g_wallGrabHand = h; LOG("MPVR_WALL_MOVE_0910: hand %d holds on to the wall", h); }
            if (!grab[h]) continue;
            const V v = vmul(vsub(p, prev[h]), 1.f / dt); prev[h] = p;   // the hand moves one way: Max the other
            mx -= v.x; mz -= v.z; n++;
        }
        (void)mx; (void)mz; (void)n;
        g_wallMove[0] = g_wallMove[1] = 0.f;   // MPVR_WALL_LEAN_0910: no walking from it any more: the hand stays on the wall, the body leans (game.cpp)
        if (g_wallGrabHand >= 0 && !grab[g_wallGrabHand]) g_wallGrabHand = grab[0] ? 0 : grab[1] ? 1 : -1;   // the newest hold leads; the other takes over when it lets go
    }
    // A second independent weapon is not a return to a two-handed grip on this gun.
    if (g_barrelHoldHand >= 0 && (g_hold[g_barrelHoldHand] != g_barrelHoldKey || !key_long(g_hold[g_barrelHoldHand]))) {
        LOG("MPVR_FRONT_GRIP_DEV187: released captured fore-end hold, hand %d weapon %d",g_barrelHoldHand,g_barrelHoldKey);
        g_barrelHoldHand = -1; g_barrelHoldKey = K_EMPTY;
    }
    g_gripPrev[0] = grip[0];
    g_gripPrev[1] = grip[1];

    {   /* MPVR_SLOWMO_HOLD_1340: a hand that loses its weapon while the slow motion starts / runs: what took it (log only) */
        extern float g_vrTimeMul; static int pk[2]; static bool ws; static double t0; const bool sl = g_vrTimeMul < 0.95f; if (sl && !ws) t0 = now; ws = sl;
        for (int h = 0; h < 2; h++) { if (pk[h] && !g_hold[h] && !menu && sl) LOG("MPVR_SLOWMO_HOLD_1340: slow motion for %.2f s: hand %d lost %s: grip %d, tracked %d, the other hand %d, active id %d, wanted %d, stowed %d, bullet time button %.0f", now - t0, h, kKeyLabel[pk[h] < HOLSTER_KEY_COUNT ? pk[h] : 0], (int)grip[h], (int)sf.hand[h].valid, g_hold[1 - h], activeId, desired_id(activeId), (int)g_stow, g_btButton); pk[h] = g_hold[h]; }
    }
    // Sync: the game's active weapon and the second weapon set follow the hands.
    if (!menu && g_pendingId < 0) {
        const bool mixedWanted = g_hold[0] && g_hold[1] && !key_pair(g_hold[0], g_hold[1]);
        if (!mixedWanted && second_weapon_on()) second_weapon_stop("one weapon again");
        const int want = desired_id(activeId);
        if (want >= 0 && want != activeId) {
            if (second_weapon_on()) second_weapon_stop("active weapon changes");
            request_equip(player, want);
        } else if (mixedWanted && !second_weapon_on()) {
            const int sh = 1 - g_prim;
            if (!second_weapon_start(player, single_id(g_hold[sh]))) {
                LOG("%s: %s cannot be the second weapon here: back to its holster", kMarker, kKeyLabel[g_hold[sh] < HOLSTER_KEY_COUNT ? g_hold[sh] : 0]);
                g_hold[sh] = K_EMPTY;
            }
        }
    }

    if (!g_hold[0] && !g_hold[1] && !g_stow) {
        g_stow = true; g_stowKey = key_of_id(activeId);
        LOG("MPVR_PHYSICAL_FIRE_DEV182: empty VR hands keep native weapon id %d stored", activeId);
    }
    { void colt0_frame1263(); if (!menu) colt0_frame1263(); }   /* DEV1263: the Colt as fast as the house */
    // The second weapon fires from its own hand's trigger (not in menus).
    if (second_weapon_on()) {
        const int sh = 1 - g_prim;
        second_weapon_frame(player, !menu && grip[sh] && fire_value(sh ? 5 : 4) >= 0.2f, key_automatic(g_hold[sh]));
    }

    // No helper geometry (0.9.5.6): the box stand-ins are gone. The active weapon in its holster is the game's own model (gun.cpp).
    if (kDrawStandIns) {
        for (int s = 0; s < HOLSTER_COUNT; s++) {
            const int key = slot_key(s);
            const bool inHand = key && (g_hold[0] == key || g_hold[1] == key);
            const bool stowedHere = g_stow && g_stowKey == key;
            if (key && !inHand && !stowedHere && owned(player, key) && !armory_case_hides_key(key)) emit_weapon(H[s], key, false);   /* DEV1291 */
        }
    }
    // MPVR_DISCMAN_DEV16: held in a hand it always shows; in its slot it follows HOLSTERS > WEAPON VISIBILITY like the stored weapons.
    if (g_dmHand >= 0 && sf.hand[g_dmHand].valid) {
        const HostHand hh = adj_hand982(sf.hand, g_dmHand);
        const Quat q = {hh.quat[0], hh.quat[1], hh.quat[2], hh.quat[3]};
        const V hx = qv(q, {1.f, 0.f, 0.f}), hy = qv(q, {0.f, 1.f, 0.f}), hz = qv(q, {0.f, 0.f, 1.f});
        const V c = vadd(grip_point(hh), vadd(vadd(vmul(hx, kDiscmanHold[0]), vmul(hy, kDiscmanHold[1])), vmul(hz, kDiscmanHold[2])));
        V ay = vmul(hz, -1.f), az = hy, ax = vcross(ay, az), cc = c;   // lid up, hinge end forward, the display edge towards the player
        dm_grip(g_dmHand, hh, hx, hy, hz, cc, ax, ay, az); set_discman_pose(cc, ax, ay, az);   // DEV555
    } else if (DiscmanDraw pd; g_dmPutOn && gun_dm_pose(&pd)) {   // DEV650: where it was put down in the game
        set_discman_pose({pd.c[0], pd.c[1], pd.c[2]}, {pd.ax[0], pd.ax[1], pd.ax[2]}, {pd.ay[0], pd.ay[1], pd.ay[2]}, {pd.az[0], pd.az[1], pd.az[2]});
    } else if (g_holsterVisible > 0.5f && g_dmSlotOk && belt_sel1342() <= 0) {
        const float th = 1.0472f;   // 60 degrees: the lid is tilted up and out so the wearer looking down at the belt reads it (display edge towards the body)
        const V az = vadd(vmul(g_dmFwd, cosf(th)), vmul(g_dmUp, sinf(th))), ay = vsub(vmul(g_dmFwd, sinf(th)), vmul(g_dmUp, cosf(th)));
        set_discman_pose(g_dmSlot, vcross(ay, az), ay, az);
    }
    { void holster_regrant(); holster_regrant(); }   // DEV223
#ifdef MPVR_DEV_PACKAGE
    if (gun_editor_active() && !g_panelOpen) editor_palette(sf);   // DEV237
#endif
    {   /* MPVR_HOLSTER_VAR_DEV1257: which weapon is where (6 holsters, 2 hands): a place that loses a key gives its weapon to the place that gains it */
        int cur[8];
        for (int s = 0; s < HOLSTER_COUNT && s < 6; s++) { int k = 0; const int si = sp_in_slot(s); if (si >= 0) k = g_sp[si].key; else { const int key = slot_key(s); if (key > 0 && !((g_hold[0] == key && sp_in_hand(0) < 0) || (g_hold[1] == key && sp_in_hand(1) < 0)) && owned(player, key) && !(g_fly.on && key == g_fly.key) && !gun_thrown(key)) k = key; } cur[s] = k; }
        for (int h = 0; h < 2; h++) cur[6 + h] = g_hold[h] > 0 && g_hold[h] < HOLSTER_KEY_COUNT && key_firearm(g_hold[h]) ? g_hold[h] : 0;
        int lk[8], lv[8], nl = 0, gl[8], ng = 0, lp1305[8] = {};
        for (int L = 0; L < 8; L++) if (cur[L] != g_locKey1257[L]) { if (g_locKey1257[L] > 0) { lk[nl] = g_locKey1257[L]; lp1305[nl] = L; lv[nl++] = g_locVar1257[L]; } if (cur[L] > 0) gl[ng++] = L; g_locKey1257[L] = cur[L]; g_locVar1257[L] = 0; }
        for (int m = 0; m < nl; m++) if (lp1305[m] >= 6 && g_casePut1305[lp1305[m] - 6]) { LOG("MPVR_CASE_VAR_DEV1305: hand %d put %s (variant %d) back into the case: its variant stays there", lp1305[m] - 6, kKeyLabel[lk[m]], lv[m]); lk[m] = 0; }
        g_casePut1305[0] = g_casePut1305[1] = false;
        for (int i = 0; i < ng; i++) { const int L = gl[i], k = cur[L]; int j = -1; for (int m = 0; m < nl; m++) if (lk[m] == k) { j = m; break; } if (j >= 0 && L >= 6 && (lp1305[j] < 6 || g_wvN1257[k] > 0) && now_s() - g_groundT[L - 6] < 1.0) { LOG("MPVR_GROUND_VAR_1331: hand %d took %s from the ground: the variant thrown there (%d), not the one of place %d (%d)", L - 6, kKeyLabel[k], g_wvN1257[k] > 0 ? g_wvStk1257[k][g_wvN1257[k] - 1] : 0, lp1305[j], lv[j]); LOG("MPVR_GROUND_OWN_1237: hand %d took %s from the ground: its own weapon, not the variant %d of holster %d", L - 6, kKeyLabel[k], lv[j], lp1305[j]); j = -1; } int v = 0; bool kn1573 = false; if (L >= 6 && g_catchVar1332[L - 6] >= 0 && g_catchKey1332[L - 6] == k && now_s() - g_catchT1332[L - 6] < 1.0) { v = g_catchVar1332[L - 6]; g_catchVar1332[L - 6] = -1; kn1573 = true; j = -1;   /* MPVR_OWN_VAR_1332: the weapon it caught, its own variant */
              { int* S = g_wvStk1257[k]; int& n = g_wvN1257[k]; for (int q = n - 1; q >= 0; q--) if (S[q] == v) { for (int r = q; r + 1 < n; r++) S[r] = S[r + 1]; n--; break; } }
              LOG("MPVR_OWN_VAR_1332: hand %d caught %s: its own variant %d", L - 6, kKeyLabel[k], v); }
            else if (j >= 0) { v = lv[j]; lk[j] = 0; kn1573 = true; } else { kn1573 = k > 0 && k < HOLSTER_KEY_COUNT && g_wvN1257[k] > 0; v = wv_pop1257(k); } { const int cv = ::armory_case_var1303(k);   /* MPVR_CATCH_VAR_DEV1573: a known variant (thrown, moved) stays its own */ if (cv > 0 && v != cv && !(L >= 6 && j < 0 && v == 0)) LOG("MPVR_OWN_VAR_DEV1462: place %d: %s keeps its own variant %d (the case holds %d under the same key)", L, kKeyLabel[k], v, cv); if (kn1573 && cv > 0 && v != cv && L >= 6 && j < 0 && v == 0) LOG("MPVR_CATCH_VAR_DEV1573: place %d: %s caught keeps its own variant %d (the case holds %d)", L, kKeyLabel[k], v, cv); if (!kn1573 && cv > 0 && v != cv && L >= 6 && j < 0 && v == 0 && now_s() - g_groundT[L - 6] < 1.0) LOG("MPVR_GROUND_OWN_1237: hand %d took %s from the ground: its own weapon (variant 0), not the case's variant %d", L - 6, kKeyLabel[k], cv); if (!kn1573 && cv > 0 && v != cv && L >= 6 && j < 0 && v == 0 && !(now_s() - g_groundT[L - 6] < 1.0)) { LOG("MPVR_DBL_CASE_VAR_DEV1303: place %d: %s from the case is variant %d (was %d)", L, kKeyLabel[k], cv, v); v = cv; } } if (L >= 6 && g_caseTakeV1305[L - 6] >= 0) { const int tv = g_caseTakeV1305[L - 6]; g_caseTakeV1305[L - 6] = -1; if (j >= 0) lk[j] = k; LOG("MPVR_CASE_VAR_DEV1305: hand %d: %s out of the case is variant %d (was %d)%s", L - 6, kKeyLabel[k], tv, v, j >= 0 ? ": the place it seemed to come from keeps its own" : ""); v = tv; } g_locVar1257[L] = v;
            LOG("MPVR_HOLSTER_VAR_DEV1257: %s %d got %s (variant %d, %s)", L >= 6 ? "hand" : "holster", L >= 6 ? L - 6 : L, kKeyLabel[k], v, j >= 0 ? "moved from another place" : "from the world / thrown"); }
        for (int m = 0; m < nl; m++) if (lk[m] > 0) { wv_push1257(lk[m], lv[m]); LOG("MPVR_HOLSTER_VAR_DEV1257: %s (variant %d) left the body (thrown / dropped / gone)", kKeyLabel[lk[m]], lv[m]); }
    }
    // MPVR_HOLSTER_MODELS_DEV11: every owned weapon that is not in a hand is shown in its own holster (WEAPON VISIBILITY ON).
    if (g_holsterVisible > 0.5f) {
        for (int s = 0; s < HOLSTER_COUNT; s++) {
            const int key = slot_key(s);
            if (!key || (g_hold[0] == key && sp_in_hand(0) < 0) || (g_hold[1] == key && sp_in_hand(1) < 0) || !owned(player, key) || armory_case_hides_key(key)) continue;   /* DEV1291 */   // MPVR_SPARE_0910: the spare in a hand leaves the own one in its holster
            if ((g_fly.on && key == g_fly.key) || gun_thrown(key)) continue;   // MPVR_THROW_0900: thrown, not in its holster
            g_frAntonCtx = g_locVar1257[s]; g_frBody1233 = true; const bool em1257 = emit_model(H[s], key); g_frBody1233 = false; g_frAntonCtx = -1; if (em1257 && g_stow && g_stowKey == key) g_modelStow = true;   /* DEV1257 */
        }
        if (g_stow && g_stowKey > 0) {   // DEV221/222 diagnostic: where the stowed weapon's model is (holster, hands, head: tracking space, metres)
            static double tl; const double tn = now_s();
            const int hs0 = home_of(g_stowKey);
            if (tn - tl > 2.0 && hs0 >= 0) { tl = tn; LOG("MPVR_STOWED_POS_DEV222: key %d slot %d drawn %d: holster %.2f %.2f %.2f, hand0 %.2f %.2f %.2f, hand1 %.2f %.2f %.2f, head %.2f %.2f %.2f", g_stowKey, hs0, (int)g_modelStow, H[hs0].pos.x, H[hs0].pos.y, H[hs0].pos.z, sf.hand[0].pos[0], sf.hand[0].pos[1], sf.hand[0].pos[2], sf.hand[1].pos[0], sf.hand[1].pos[1], sf.hand[1].pos[2], 0.5f * (sf.eye[0].pos[0] + sf.eye[1].pos[0]), 0.5f * (sf.eye[0].pos[1] + sf.eye[1].pos[1]), 0.5f * (sf.eye[0].pos[2] + sf.eye[1].pos[2])); }
        }
        if (g_stow && g_stowKey > 0 && !g_modelStow) {   // DEV221 diagnostic: the stowed weapon's model was not drawn in its holster
            static double tl; const double tn = now_s();
            if (tn - tl > 1.0) { tl = tn; const int hs = home_of(g_stowKey); LOG("MPVR_STOWED_DRAW_DEV221: key %d not drawn: home slot %d, owned %d, thrown %d, hands %d/%d, spare %d, mesh %d/%d", g_stowKey, hs, (int)owned(player, g_stowKey), (int)gun_thrown(g_stowKey), g_hold[0], g_hold[1], g_spareKey, g_meshN, (int)(sizeof g_mesh / sizeof *g_mesh)); }
        }
    }
    for (int h = 0; h < 2; h++) if (g_ammoHold[h] && sf.hand[h].valid) {   // DEV227: the ammo box in the hand (the game's own ammo model)
        const HostHand& hh = sf.hand[h]; const Quat q = {hh.quat[0], hh.quat[1], hh.quat[2], hh.quat[3]};
        const V gp = grip_point(hh); const V hz = qv(q, {0.f, 0.f, 1.f});
        holster_ammo_mesh(&gp.x, &hz.x, 0.12f, g_ammoHold[h]);
    }
    if (g_fly.on) {   // MPVR_THROW_0900: the thrown weapon's model where it is (with WEAPON VISIBILITY off too); the game's own object stays hidden
        const Holster f = {g_fly.pos, g_fly.X, g_fly.Y, g_fly.Z, {0.f, 0.f, 0.f, 1.f}};
        g_frAntonCtx = holster_world_var1257(g_fly.key); const bool em1257 = emit_model(f, g_fly.key); g_frAntonCtx = -1; if (em1257 && g_stowKey == g_fly.key) g_modelStow = true;   /* DEV1257 */
    }
    {   // MPVR_SPARE_0910: the spare in its holster; it ends with a new level or when the game changed the weapon in its hand
        static const void* spPlayer;
        if (player != spPlayer) { spPlayer = player; for (auto& s : g_sp) if (!g_loadoutOn || s.slot < 0) s = Spare(); }   // DEV577
        for (int si = 0; si < kNSp; si++) if (g_sp[si].hand >= 0 && g_hold[g_sp[si].hand] != g_sp[si].key) { LOG("MPVR_SPARE_0910: the spare left hand %d", g_sp[si].hand); g_sp[si] = Spare(); }
        for (int si = 0; si < kNSp; si++) if (g_sp[si].key && g_sp[si].slot >= 0 && g_holsterVisible > 0.5f) { g_frAntonCtx = g_locVar1257[g_sp[si].slot]; g_frBody1233 = true; emit_model(H[g_sp[si].slot], g_sp[si].key); g_frBody1233 = false; g_frAntonCtx = -1; }   /* DEV1257 */
    }
    if (g_stow && gun_thrown(g_stowKey)) g_modelStow = true;   // MPVR_THROW_WORLD_0910: the thrown weapon lies in the world: the game's own object is not drawn at the holster
}

int holster_gun_hand() {
    if (!g_active || g_stow) return -1;
    if (g_hold[0] && g_hold[1] && !key_pair(g_hold[0], g_hold[1])) return g_prim;   // two different weapons: the active one's hand aims and fires it
    if (g_hold[0] && !g_hold[1]) return 0;
    if (g_hold[1] && !g_hold[0]) return 1;
    return -1;
}
// MPVR_NATIVE_HOLSTER_DEV179: the native engine retains an active weapon even
// after release. Only the tracking-space holster mesh owns stored weapons.
// Do not depend on GunT being valid: it can be missing on a switch/tracking loss.
bool holster_native_held(int weaponId, int hand) {
    if (!g_active) return true; // buttons mode and cinematics keep native behaviour
    if (g_stow || hand < 0 || hand > 1) return false;
    const int key = g_hold[hand];
    if (!key) return false;
    if (key == K_OTHER) return true;
    if (single_id(key) == weaponId) return true;
    if (weaponId >= 0 && weaponId == G.berettaDual) return key == K_BERETTA || key == K_BERETTA2;
    if (weaponId >= 0 && weaponId == G.ingramDual) return key == K_INGRAM || key == K_INGRAM2;
    return false;
}
// MPVR_PHYSICAL_FIRE_DEV182: a queued native pistol is not a weapon in a VR hand.
bool holster_fire_allowed(int hand) {
    { static double l726; if (g_active && g_barrelHoldHand == hand && now_s() - l726 > 1.0 && hand >= 0 && hand < 2 && trigger_value(hand ? 5 : 4) > 0.6f) { l726 = now_s(); LOG("MPVR_FRONT_NO_FIRE_DEV726: hand %d holds by the front: no shot", hand); } }
    return !g_active || (!g_stow && hand >= 0 && hand < 2 && g_hold[hand] != K_EMPTY && g_barrelHoldHand != hand);   /* DEV726 */
}
bool holster_stowed() { return g_active && (g_stow || (!g_hold[0] && !g_hold[1])); }
bool holster_stowed_pose(HostHand* out) {
    if (!holster_stowed() || !out) return false;
    int s = home_of(g_stowKey);
    if (s < 0) return false;
    out->valid = true;
    out->pos[0] = H[s].pos.x; out->pos[1] = H[s].pos.y; out->pos[2] = H[s].pos.z;
    out->quat[0] = H[s].q.x; out->quat[1] = H[s].q.y; out->quat[2] = H[s].q.z; out->quat[3] = H[s].q.w;
    return true;
}
float g_wallMove[2];   // MPVR_WALL_MOVE_0910: the left stick from pushing along a wall (x right, y back), controls.cpp
int g_wallGrabHand = -1;   // MPVR_WALL_LEAN_0910: the hand holding on to a wall (-1: none)
int holster_wall_grab() { return g_wallGrabHand; }
const HolsterVert* holster_mesh(int* count) { *count = (g_active || g_hsAdj1503 > 0.5f) ? g_meshN : 0; return g_mesh; }   /* MPVR_HOLSTER_SHOW_1275: the house too while placing */
int holster_model_count() { holster_models::ensure(); return holster_models::kAmmoIngram.first + holster_models::kAmmoIngram.count; }   // DEV344: the armory
void holster_model_vertex(int i, float o[11]) { const auto& s = holster_models::kVerts[i]; memcpy(o, s.p, 12); memcpy(o + 3, s.n, 12); memcpy(o + 6, s.uv, 8); memcpy(o + 8, holster_models::kSlot[s.slot], 12); }
void holster_model_range(int t, int* f, int* c) { *f = *c = 0; if (t >= 1 && t <= 13) { *f = holster_models::kModel[t].first; *c = holster_models::kModel[t].count; }
    else if (t == 20) { *f = holster_models::kAmmoBeretta.first; *c = holster_models::kAmmoBeretta.count; } else if (t == 21) { *f = holster_models::kAmmoIngram.first; *c = holster_models::kAmmoIngram.count; } }
const uint32_t* holster_atlas(int* size) { holster_models::ensure(); *size = holster_models::kAtlas ? holster_models::kAtlasSize : 0; return holster_models::kAtlas; }   /* MPVR_HOLSTER_FROM_GAME_DEV1469 */   // MPVR_HOLSTER_MODELS_DEV11
const uint32_t* discman_texture(int* size) { *size = discman_model::kTexSize; return discman_model::kTex; }   // MPVR_DISCMAN_DEV16
// MPVR_DISCMAN_DEV17: static geometry, 8 floats per vertex (position, normal, uv), uint16 triangle indices; the pose of this frame.
const float* discman_geometry(int* vertexCount, const uint16_t** indices, int* indexCount) {
    *vertexCount = discman_model::kVertCount; *indices = discman_model::kIdx; *indexCount = discman_model::kIndexCount;
    return &discman_model::kVerts[0].p[0];
}
bool holster_dm_display(DmDisp* o) { const int h = mpvr_discman_hand(); if (h < 0 && !(g_dmMenuActive ? g_dmPlaced : g_dmPutOn)) return false; DiscmanDraw d; if (!(holster_menu_discman_pose(&d) || holster_discman_pose(&d))) return false; memcpy(o->c, d.c, 12); memcpy(o->ax, d.ax, 12); memcpy(o->ay, d.ay, 12); memcpy(o->az, d.az, 12);
    { static float ye, zt; if (ye == 0.f) for (const auto& v : discman_model::kVerts) { ye = fmaxf(ye, v.p[1]); zt = fmaxf(zt, v.p[2]); } o->yEdge = ye; o->zTop = zt; }   /* DEV650: its back edge, its lid */ o->sel = g_dmSel; o->cur = music_current(); o->count = music_track_count(); o->play = music_playing_now(); o->on = g_dmDisp; o->secs = music_seconds(); return true; }   // DEV649
bool holster_discman_pose(DiscmanDraw* out) { if (!g_active || !g_dmDraw || !out) return false; *out = g_dmPose; return true; }
// MPVR_PAINKILLER_0900: the bottle's model matrix (column-major, tracking space): in the hand upright along the fist (as the house prop), else in its slot.
int holster_barrel_key() { return g_barrelHoldKey; }   // DEV692
int holster_lt_hand() { return g_ltHand; }   // DEV631
int holster_pk_hand(HostHand* out) { if (g_pkHand < 0 || g_pkHand > 1) return -1; *out = adj_hand982(g_lastFrameHands, g_pkHand); return out->valid ? g_pkHand : -1; }   // DEV627
bool holster_active1606() { return g_active; }   /* MPVR_FREE_PASS_DEV1606 */
bool holster_painkiller_pose(float m[16]) {
    if (!g_active) return false;
    V X, Y, Z, P;
    if (g_pkHand >= 0) {
        const HostHand hh = adj_hand982(g_lastFrameHands, g_pkHand);
        if (!hh.valid) return false;
        const Quat q = {hh.quat[0], hh.quat[1], hh.quat[2], hh.quat[3]};
        X = qv(q, {1.f, 0.f, 0.f}); Y = qv(q, {0.f, 1.f, 0.f}); Z = qv(q, {0.f, 0.f, 1.f});
        P = vsub({hh.pos[0], hh.pos[1], hh.pos[2]}, vmul(Y, 0.045f));
    } else {
        if (!g_pkSlotOk || g_holsterVisible < 0.5f || (g_pkHand < 0 && g_pkSel > 0.5f)) return false;
        X = g_pkX; Y = g_pkY; Z = g_pkZ; P = vsub(g_pkSlot, vmul(Y, 0.045f));
    }
    const V c[4] = {X, Y, Z, P};
    for (int i = 0; i < 4; i++) { m[i * 4] = c[i].x; m[i * 4 + 1] = c[i].y; m[i * 4 + 2] = c[i].z; m[i * 4 + 3] = i == 3 ? 1.f : 0.f; }
    return true;
}
bool holster_draws_stowed() { return g_active && g_stow && (g_modelStow || home_of(g_stowKey) < 0); }   // MPVR_EMPTY2_0900: no holster: not drawn
bool holster_blocks_weapon_buttons() { return g_active; }   // WEAPON SELECTION = HOLSTERS in play: the right stick does not switch weapons

bool holster_hand_has_prop(int hand) { return g_dmHand==hand || g_pkHand==hand; }

// A deliberate draw of an owned empty firearm must not ask the flat-screen engine
// to fire and auto-select the pipe. Raw trigger edges still drive the existing dry click.
bool holster_blocks_empty_fire(int hand) {
    if (!g_active || g_stow || hand<0 || hand>1 || !key_firearm(g_hold[hand])) return false;
    if (hand!=g_prim && !key_pair(g_hold[0],g_hold[1])) return false; // mixed second gun has its own ammo
    const void* player=player_now();
    void* ar=player?arsenal_of(player):nullptr;
    const int id=ar?G.activeId(ar):-1;
    return id>=0 && gun_active_out_of_ammo();
}

// Only the player's held, fully empty firearm suppresses automatic input selection.
// Explicit holster equips still use their existing direct engine path.
void arms_cal_follow(HostHand* hh); 
int holster_hold_key(int h) { return h >= 0 && h < 2 ? (int)g_hold[h] : -1; }   /* DEV970 */
int holster_held_empty_id() {
    if (!g_active || g_stow || g_pendingId>=0 || !g_isInGame || !*g_isInGame ||
        (g_isInMenu && *g_isInMenu) || g_panelOpen || !key_firearm(g_hold[g_prim]) || !grip_held(g_prim)) return -1;
    extern bool g_storyCine;
    if (g_storyCine) return -1;
    const void* player=player_now();
    void* ar=player?arsenal_of(player):nullptr;
    const int id=ar?G.activeId(ar):-1;
    return id>=0 && desired_id(id)==id && gun_active_out_of_ammo() ? id : -1;
}

// Cancel queued native pickup/best-weapon selection without recreating the held model.
void holster_cancel_auto_change(int held) {
    const void* player=player_now();
    auto& api=vr_weapon_test::api();
    if (!player || held<0 || !api.characterProps || !api.propCurrent || !api.propNext || !api.propSelected || !api.propChanged) return;
    void* props=api.characterProps((void*)player);
    if (!props) return;
    api.propCurrent(props,held);
    api.propNext(props,held);
    api.propSelected(props,held);
    api.propChanged(props,false);
}

// MPVR_HAND_PICKUP_0910: is this hand empty (no weapon, Discman or bottle), and is it behind the back (behind the torso, not below the hips)?
bool gun_item_in_hand(int); int sword1210_key(int h);
bool mpvr_hand_busy1275(int h) { if (h < 0 || h > 1) return false; return g_dmHand == h || g_pkHand == h || g_ltHand == h || gun_nb_type(h) || gun_item_in_hand(h) || (g_isInGame && *g_isInGame && g_hold[h] != K_EMPTY) || sword1210_key(h) >= 0; }   /* MPVR_ONE_THING_1275 */
bool holster_hand_holds(int h) { return h >= 0 && h < 2 && (g_hold[h] != K_EMPTY || g_dmHand == h || g_pkHand == h || gun_nb_type(h)); }   /* DEV1108 */
bool mpvr_hand_other_holds(int h, int except, const char* who);
int holster_hold_key1146(int h) { return h >= 0 && h < 2 ? (int)g_hold[h] : -1; } int holster_dm_hand1146() { return g_dmHand; } int holster_pk_hand1146() { return g_pkHand; }   /* MPVR_PICKUP_WHY_1146 */
bool armory_hand_full1610(int h); extern "C" bool mpvr_grip_holds1160(int h) { return h >= 0 && h < 2 && armory_hand_full1610(h); }   /* MPVR_GRIP_TOGGLE_1160 */
bool holster_hand_free(int h) { return g_active && h >= 0 && h < 2 && g_hold[h] == K_EMPTY && g_dmHand != h && g_pkHand != h && !gun_nb_type(h); }
bool holster_hand_behind_back(int h) {
    if (!T.valid || h < 0 || h > 1 || !g_lastFrameHands[h].valid) return false;
    const V d = vsub(grip_point(g_lastFrameHands[h]), T.neck);
    return vdot(d, T.fwd) < -0.05f && fabsf(vdot(d, T.right)) < 0.35f && vdot(d, T.up) > -0.60f && vdot(d, T.up) < 0.20f;   // MPVR_BODY_ZONE_0910: behind the back, hips to shoulders
}
bool holster_hand_at_body(int h) {   // let go here and the item is collected: against the chest, belly or back
    if (!T.valid || h < 0 || h > 1 || !g_lastFrameHands[h].valid) return false;
    const V d = vsub(grip_point(g_lastFrameHands[h]), T.neck);
    return vdot(d, T.fwd) < 0.18f && fabsf(vdot(d, T.right)) < 0.24f && vdot(d, T.up) > -0.60f && vdot(d, T.up) < 0.10f;   // MPVR_BODY_ZONE_0910: the chest / belly; MPVR_BODY_ZONE_1309: against it, not 30 cm in front
}
void holster_hand_where(int h, float out[3]) {   // diagnostics: the hand from the neck, metres along the torso's right / up / forward
    out[0] = out[1] = out[2] = 99.f;
    if (!T.valid || h < 0 || h > 1 || !g_lastFrameHands[h].valid) return;
    const V d = vsub(grip_point(g_lastFrameHands[h]), T.neck);
    out[0] = vdot(d, T.right); out[1] = vdot(d, T.up); out[2] = vdot(d, T.fwd);
}
float holster_hand_back_depth(int h) {   // for the log: how far behind (-) / in front (+) of the neck the hand is, along the torso's forward
    if (!T.valid || h < 0 || h > 1 || !g_lastFrameHands[h].valid) return 99.f;
    return vdot(vsub(grip_point(g_lastFrameHands[h]), T.neck), T.fwd);
}

// MPVR_GROUND_GUN_0910: a weapon on the ground is its holster model; a grip at it takes it into the hand as a draw.
// g_groundBase: the mesh size before the ground weapons (they are added once per eye, again in place)
int holster_ground_key(int weaponId) {
    int k = key_of_id(weaponId);
    if (weaponId >= 0 && weaponId == G.berettaDual) k = K_BERETTA;   // a Beretta lying where Max already has one: the game's dual Beretta id
    if (weaponId >= 0 && weaponId == G.ingramDual) k = K_INGRAM;
    static bool told;
    if (!told) { told = true; LOG("MPVR_GROUND_GUN_0910: game weapon ids: beretta %d (dual %d) deagle %d sawed %d pump %d jack %d ingram %d (dual %d) colt %d sniper %d m79 %d bat %d pipe %d",
        G.id[K_BERETTA], G.berettaDual, G.id[K_DEAGLE], G.id[K_SAWED], G.id[K_PUMP], G.id[K_JACK], G.id[K_INGRAM], G.ingramDual, G.id[K_COLT], G.id[K_SNIPER], G.id[K_M79], G.id[K_BAT], G.id[K_PIPE]); }
    return k > 0 && k < HOLSTER_KEY_COUNT && holster_models::kModel[k].count > 0 ? k : 0;
}
bool holster_slot_has1436(int key) { if (key <= K_EMPTY) return false; for (int s = 0; s < HOLSTER_COUNT; s++) if (slot_key(s) == key || (sp_in_slot(s) >= 0 && g_sp[sp_in_slot(s)].key == key)) return true; return false; }   /* MPVR_CASE_HOLSTER_SHARE_DEV1436 */
bool holster_slot_busy1235(int s) {   /* MPVR_CASE_BACK_FREE_1235: a weapon of the player lives in this holster (house: one is set for it) */
    if (s < 0 || s >= HOLSTER_COUNT) return false; if (sp_in_slot(s) >= 0) return true; const int k = slot_key(s); if (k <= K_EMPTY) return false;
    const uint8_t* p = player_now(); if (!p) return true; return owned(p, k) && !gun_thrown(k) && !armory_case_hides_key(k); }
bool holster_owns(int key) { const uint8_t* p = player_now(); return p && owned(p, key); }
bool holster_grant(int key);
// DEV570: the menu's loadout: each weapon into the holster it was put in, or the next free one if the game has one weapon per holster.
void holster_loadout_end() { g_loadoutOn = false; }
bool holster_grant(int key);
#include <dirent.h>
#include <sys/stat.h>
const char* gun_ce_level();
static char g_topSave771[128];   // DEV771
static void hsave_write1437(const char* save); static void holster_state_write() {
    // DEV592: written when the game has just written a save file: this is what that save "holds"
    { static double checkT; static time_t newest; const double t = now_s(); if (t - checkT < 1.0) return; checkT = t;
      char dn[600]; snprintf(dn, sizeof dn, "%s/savegames", g_root); time_t top = 0; if (DIR* dir = opendir(dn)) { while (dirent* e = readdir(dir)) { const size_t ln = strlen(e->d_name); if (ln < 5 || strcmp(e->d_name + ln - 4, ".mps")) continue; char fn[900]; snprintf(fn, sizeof fn, "%s/%s", dn, e->d_name); struct stat st; if (stat(fn, &st) == 0 && st.st_mtime > top) { top = st.st_mtime; snprintf(g_topSave771, sizeof g_topSave771, "%s", e->d_name); } } closedir(dir); }
      const bool saved = newest != 0 && top > newest; if (top > newest) newest = top; if (!saved) return; LOG("MPVR_HOLSTERS_DEV592: a save was written: its holsters are kept"); hsave_write1437(g_topSave771); { void ce_scene_record(const char*); ce_scene_record(g_topSave771); } }
    int cur[7 + 2 * kNSp] = {}; for (int s = 0; s < HOLSTER_COUNT; s++) cur[s] = g_slotOv[s]; cur[6] = g_loadoutOn; int n = 7; for (const auto& sp : g_sp) if (sp.key) { cur[n++] = sp.key; cur[n++] = sp.slot; }
    { char p2[600]; snprintf(p2, sizeof p2, "%s/mpvr_holsters_var%s.txt", g_root, mpvr_mode_sfx943()); if (FILE* f = fopen(p2, "w")) { fprintf(f, "%s\n", gun_ce_level()); for (int i = 0; i < 8; i++) fprintf(f, "%d %d\n", g_locKey1257[i], g_locVar1257[i]); fclose(f); } }   /* DEV1257 */
    char p[600]; snprintf(p, sizeof p, "%s/mpvr_holsters_state%s.txt", g_root, mpvr_mode_sfx943()); if (FILE* f = fopen(p, "w")) { fprintf(f, "%s\n", gun_ce_level()); for (int i = 0; i < 7; i++) fprintf(f, "%d ", cur[i]); fprintf(f, "\n"); for (int i = 7; i < n; i += 2) fprintf(f, "%d %d\n", cur[i], cur[i + 1]); fclose(f); }
}
int armory_case_state1437(); void armory_case_set1437(int);
static struct { int key = 0, sp = -1, R = -1; } g_live1609[2];   /* MPVR_SAVE_ROUNDS_DEV1609: the rounds of the guns in the hands */
static int g_msMain1609[64][4], g_msSp1609[32][4], g_ldMsM1609[64][4], g_ldMsS1609[32][4], g_ldPock1609[64], g_ldX1609[12], g_ldXn1609;   /* chamber / slide / magazine of each gun ([3] = known), the pockets, the pump and the rounds not racked */
static bool g_fullKey1610[64];   /* MPVR_SAVE_UNTAKEN_DEV1610: never in a hand before the save: full when first taken */
static int g_ldMain1609[64], g_ldSp1609[32], g_ldState1609; static double g_ldT1609;   /* the loaded save's rounds; state 1 known, 2 a save without them */
static void rounds_write1609(FILE* f); static void hsave_path1437(char* p, size_t n, const char* save) { for (const char* q = save; *q; q++) if (*q == '/' || *q == 92) save = q + 1; snprintf(p, n, "%s/mpvr_hsave1437_%s%s.txt", g_root, save, mpvr_mode_sfx943()); }
static void hsave_write1437(const char* save) {   /* MPVR_SAVE_HOLSTERS_DEV1437: what this save holds */
    if (!save || !*save) return; char p[900]; hsave_path1437(p, sizeof p, save); FILE* f = fopen(p, "w"); if (!f) return;
    fprintf(f, "%s\n", gun_ce_level()); for (int s = 0; s < HOLSTER_COUNT; s++) fprintf(f, "%d ", g_slotOv[s]); fprintf(f, "%d\n", g_loadoutOn ? 1 : 0);
    int n = 0; for (const auto& sp : g_sp) if (sp.key) n++; fprintf(f, "%d\n", n); for (const auto& sp : g_sp) if (sp.key) fprintf(f, "%d %d\n", sp.key, sp.slot);
    for (int i = 0; i < 8; i++) fprintf(f, "%d %d\n", g_locKey1257[i], g_locVar1257[i]); fprintf(f, "%d\n", armory_case_state1437()); rounds_write1609(f); fclose(f);
    LOG("MPVR_SAVE_HOLSTERS_DEV1437: save %s (%s): holsters %d %d %d %d %d %d, %d spares, case %d kept", save, gun_ce_level(), g_slotOv[0], g_slotOv[1], g_slotOv[2], g_slotOv[3], g_slotOv[4], g_slotOv[5], n, armory_case_state1437()); }
bool holster_apply_save1437(const char* save) {   /* MPVR_SAVE_HOLSTERS_DEV1437: a save was loaded: its holsters and case back */
    g_ldState1609 = 2; g_ldT1609 = 0.0; for (int& q : g_ldMain1609) q = -1; for (int& q : g_ldSp1609) q = -1; memset(g_ldMsM1609, 0, sizeof g_ldMsM1609); memset(g_ldMsS1609, 0, sizeof g_ldMsS1609); for (int& q : g_ldPock1609) q = -1; g_ldXn1609 = 0;   /* MPVR_SAVE_ROUNDS_DEV1609 */
    if (!save || !*save) return false; char p[900]; hsave_path1437(p, sizeof p, save); FILE* f = fopen(p, "r"); if (!f) { LOG("MPVR_SAVE_HOLSTERS_DEV1437: save %s: no record of its holsters (made before 10.437)", save); return false; }
    char lv[128] = ""; int v[HOLSTER_COUNT + 1] = {}, n = 0; bool ok = fscanf(f, "%127s", lv) == 1; for (int i = 0; ok && i <= HOLSTER_COUNT; i++) ok = fscanf(f, "%d", &v[i]) == 1; ok = ok && fscanf(f, "%d", &n) == 1;
    if (!ok) { fclose(f); LOG("MPVR_SAVE_HOLSTERS_DEV1437: save %s: record unreadable", save); return false; }
    for (int s = 0; s < HOLSTER_COUNT; s++) g_slotOv[s] = v[s]; g_loadoutOn = v[HOLSTER_COUNT] != 0; for (auto& sp : g_sp) sp = Spare(); int i = 0, to1609[32]; for (int& q : to1609) q = -1;
    for (int q = 0; q < n; q++) { int k = 0, sl = -1; if (fscanf(f, "%d %d", &k, &sl) != 2) break; if (i < kNSp && k > 0 && sl >= 0) { if (q < 32) to1609[q] = i; g_sp[i].key = k; g_sp[i].hand = -1; g_sp[i].slot = sl; i++; } }
    var_reset1257(); for (int q = 0; q < 8; q++) if (fscanf(f, "%d %d", &g_locKey1257[q], &g_locVar1257[q]) != 2) { g_locKey1257[q] = 0; g_locVar1257[q] = 0; }
    int cs = 0; if (fscanf(f, "%d", &cs) == 1) armory_case_set1437(cs);
    { char ln[200], w[16]; int nr = 0; while (fgets(ln, sizeof ln, f)) { int a = 0, r = 0, x = 0, y = 0, z = 0; const int got = sscanf(ln, "%15s %d %d %d %d %d", w, &a, &r, &x, &y, &z); if (got < 3) continue;
        const int sp = a >= 0 && a < 32 ? to1609[a] : -1; if (!strcmp(w, "rounds")) g_ldState1609 = 1; else if (!strcmp(w, "main") && got == 6 && a > 0 && a < 64) { g_ldMain1609[a] = r; const int m[4] = {x, y, z, 1}; if (x >= 0) memcpy(g_ldMsM1609[a], m, 16); nr++; } else if (!strcmp(w, "spare") && got == 6 && sp >= 0 && sp < 32) { g_ldSp1609[sp] = r; const int m[4] = {x, y, z, 1}; if (x >= 0) memcpy(g_ldMsS1609[sp], m, 16); nr++; } else if (!strcmp(w, "pocket") && a > 0 && a < 64) g_ldPock1609[a] = r; else if (!strcmp(w, "state") && a >= 0 && a < 12) { g_ldX1609[a] = r; g_ldXn1609 = 1; } }
      LOG("MPVR_SAVE_ROUNDS_DEV1609: save %s: the rounds of %d guns in it%s", save, nr, g_ldState1609 == 1 ? "" : " (an older save: the guns come loaded)"); } fclose(f);
    LOG("MPVR_SAVE_HOLSTERS_DEV1437: save %s (%s) loaded: holsters %d %d %d %d %d %d, loadout %d, %d spares, case %d", save, lv, g_slotOv[0], g_slotOv[1], g_slotOv[2], g_slotOv[3], g_slotOv[4], g_slotOv[5], (int)g_loadoutOn, i, cs); return true; }
void holster_state_forget() { char p[600]; snprintf(p, sizeof p, "%s/mpvr_holsters_state%s.txt", g_root, mpvr_mode_sfx943()); remove(p); LOG("MPVR_HOLSTERS_DEV593: a new start: the holsters of the last save are forgotten"); }
static void holster_state_read() {   // a load right after the start of the game: nothing in memory
    char p[600], lv[128] = ""; snprintf(p, sizeof p, "%s/mpvr_holsters_state%s.txt", g_root, mpvr_mode_sfx943()); FILE* f = fopen(p, "r"); if (!f) return;
    int v[7]; bool ok = fscanf(f, "%127s", lv) == 1 && !strcmp(lv, gun_ce_level()); for (int i = 0; ok && i < 7; i++) ok = fscanf(f, "%d", &v[i]) == 1;
    if (ok) { for (int s = 0; s < HOLSTER_COUNT; s++) g_slotOv[s] = v[s]; g_loadoutOn = v[6] != 0; int k, sl, i = 0; for (auto& sp : g_sp) sp = Spare(); while (i < kNSp && fscanf(f, "%d %d", &k, &sl) == 2) {
            if (sl < 0) for (int o = 0; o < HOLSTER_COUNT && sl < 0; o++) if (slot_accepts(o, k) && (g_slotOv[o] <= K_EMPTY) && sp_in_slot(o) < 0) sl = o;   // it was in a hand
            if (sl >= 0) { g_sp[i].key = k; g_sp[i].hand = -1; g_sp[i].slot = sl; i++; } } LOG("MPVR_HOLSTERS_DEV591: holsters of %s back from the file, %d spares", lv, i);
        { char p2[600], l2[128] = ""; snprintf(p2, sizeof p2, "%s/mpvr_holsters_var%s.txt", g_root, mpvr_mode_sfx943()); var_reset1257(); if (FILE* f2 = fopen(p2, "r")) { if (fscanf(f2, "%127s", l2) == 1 && !strcmp(l2, lv)) { for (int i2 = 0; i2 < 8; i2++) if (fscanf(f2, "%d %d", &g_locKey1257[i2], &g_locVar1257[i2]) != 2) { g_locKey1257[i2] = g_locVar1257[i2] = 0; break; } LOG("MPVR_HOLSTER_VAR_DEV1257: the weapons of each holster back from the save"); } fclose(f2); } } }   /* DEV1257 */
    fclose(f);
}
static bool g_slotSeenOwned[HOLSTER_KEY_COUNT];   // DEV591: this holster weapon was Max's in this level
void holster_loadout_keep() {   // every frame in play: a holster's own weapon is never lost to the inventory of a save or a scene
    extern bool g_storyCine; holster_state_write();
    const uint8_t* player = player_now(); { extern double g_resetT871; static double tl; const double tn = now_s(); if (tn - g_resetT871 < 20.0 && tn - tl > 1.0) { tl = tn; char b[400]; int n = snprintf(b, sizeof b, "loadout %d player %p |", (int)g_loadoutOn, (const void*)player);
        for (int s = 0; s < HOLSTER_COUNT && n < 380; s++) { const int k = g_loadoutOn ? g_slotOv[s] : slot_key(s); n += snprintf(b + n, sizeof b - n, " h%d k%d ov%d own%d thr%d seen%d", s, k, g_slotOv[s], player && k > K_EMPTY && k < HOLSTER_KEY_COUNT ? (int)owned(player, k) : -1, k > K_EMPTY ? (int)gun_thrown(k) : -1, k > K_EMPTY && k < HOLSTER_KEY_COUNT ? (int)g_slotSeenOwned[k] : -1); }
        LOG("MPVR_LOADOUT_DIAG_DEV871: %.1f s after the reset: %s cine %d", tn - g_resetT871, b, (int)g_storyCine); } }
    if (!player || g_classic936) return;   /* CLASSIC: the game alone gives and takes */
    for (int s = 0; s < HOLSTER_COUNT; s++) { const int k = g_loadoutOn ? g_slotOv[s] : slot_key(s);
        if (k <= K_EMPTY || k >= HOLSTER_KEY_COUNT || !key_firearm(k)) continue;
        if (owned(player, k)) { g_slotSeenOwned[k] = true; continue; }
        if (gun_thrown(k)) continue;
        if (!g_loadoutOn && (!g_slotSeenOwned[k] || g_storyCine)) { g_slotSeenOwned[k] = false; continue; }   // never Max's here, or a story scene took it (without a menu loadout: as the game wants)
        if (holster_grant(k)) LOG("MPVR_LOADOUT_DEV578: %s of holster %d given back", kKeyLabel[k], s); else { static double tf; if (now_s() - tf > 1.0) { tf = now_s(); LOG("MPVR_LOADOUT_DIAG_DEV871: %s of holster %d: the grant failed", kKeyLabel[k], s); } } }
}
void holster_state_forget();
void holster_loadout_begin() {
    g_loadoutOn = true; holster_state_forget();
    for (int s = 0; s < HOLSTER_COUNT; s++) g_slotOv[s] = K_EMPTY;
    for (auto& s : g_sp) s = Spare();
    g_hold[0] = g_hold[1] = K_EMPTY; g_pendingId = -1; g_lastActive = -2; var_reset1257();   /* DEV1257 */
}
bool holster_loadout_put(int slot, int key, bool duplicate) {
    if (key <= K_EMPTY || key >= HOLSTER_KEY_COUNT) return false;
    const auto freeAt = [&](int s) { return slot_accepts(s, key) && g_slotOv[s] == K_EMPTY && sp_in_slot(s) < 0; };
    int s = slot;
    if (s < 0 || s >= HOLSTER_COUNT || !freeAt(s)) { s = -1; for (int o = 0; o < HOLSTER_COUNT && s < 0; o++) if (freeAt(o)) s = o; }
    if (s < 0) { LOG("MPVR_LOADOUT_DEV570: no free holster for %s", kKeyLabel[key]); return false; }
    holster_grant(key); g_granted[key] = true;
    if (duplicate) { const int si = sp_free_for(key); if (si < 0) return false; g_sp[si].key = key; g_sp[si].hand = -1; g_sp[si].slot = s; }
    else g_slotOv[s] = key;
    LOG("MPVR_LOADOUT_DEV570: %s%s into holster %d (menu holster %d)", kKeyLabel[key], duplicate ? " spare" : "", s, slot);
    if (s < 6) { g_locKey1257[s] = key; g_locVar1257[s] = g_loadoutVar1257; if (::armory_case_var1303(key) > 0 && ::armory_case_var1303(key) != g_loadoutVar1257) LOG("MPVR_OWN_VAR_DEV1462: holster %d: %s keeps its own variant %d (the case holds variant %d under the same key: not taken over)", s, kKeyLabel[key], g_loadoutVar1257, ::armory_case_var1303(key));   /* MPVR_OWN_VAR_DEV1462 (was DEV1303: the case variant over it) */ LOG("MPVR_HOLSTER_VAR_DEV1257: holster %d: %s variant %d (the loadout)", s, kKeyLabel[key], g_loadoutVar1257); }   /* DEV1257 */
    return true;
}
bool holster_grant_spare(int key) {   // DEV443: the house armory gave two of a kind: the second one into a free holster that takes it, as a spare
    const uint8_t* player = player_now(); if (!player || !holster_spare_kind(key) || !owned(player, key)) return false;
    const int spi = sp_free_for(key); if (spi < 0) return false;
    for (int s = 0; s < HOLSTER_COUNT; s++) { const int there = slot_key(s); if (slot_accepts(s, key) && sp_in_slot(s) < 0 && (!there || !owned(player, there))) {
        g_sp[spi].key = key; g_sp[spi].hand = -1; g_sp[spi].slot = s; LOG("MPVR_SPARE_DEV443: the second %s from the armory into holster %d", kKeyLabel[key], s); return true; } }
    LOG("MPVR_SPARE_DEV443: no free holster for the second %s", kKeyLabel[key]); return false;
}
bool holster_spare_kind(int key) { return key_firearm(key) && key != K_BERETTA && key != K_BERETTA2 && key != K_INGRAM && key != K_INGRAM2; }
bool holster_phys_missing(int key) {   // DEV234: owned in the game's inventory, but not on the body (no holster, not in a hand, not the spare)
    return holster_spare_kind(key) && holster_owns(key) && home_of(key) < 0 && !((g_hold[0] == key && sp_in_hand(0) < 0) || (g_hold[1] == key && sp_in_hand(1) < 0));   // DEV268: a spare in a hand is not the real one
}
bool holster_can_take(int key) {   // MPVR_EXTRA_GUN_0910: a grip at this weapon gives a weapon in the hand (else it is held like ammo)
    if (key <= 0) return false;
    if (!holster_owns(key)) return true;
    if (holster_phys_missing(key)) return true;   // DEV234
    if (key == K_BERETTA || key == K_INGRAM) return !holster_owns(key == K_BERETTA ? K_BERETTA2 : K_INGRAM2);   // the game's pair
    return holster_spare_kind(key) && sp_free_for(key) >= 0;   // a spare needs a free place of its kind
}
static int pair_count(int first) {   // DEV230: how many of the two guns (first, first + 1) Max physically has
    int n = 0;
    for (int k = first; k <= first + 1; k++) {
        bool has = (g_stow && g_stowKey == k) || g_hold[0] == k || g_hold[1] == k;
        for (int sl = 0; sl < HOLSTER_COUNT && !has; sl++) has = slot_key(sl) == k;
        if (has) n++;
    }
    return n;
}
int holster_pair_second(int key) {   // DEV229: Max has one Beretta / Ingram: a second one makes the pair (its key); none: 0
    const int first = (key == K_BERETTA || key == K_BERETTA2) ? K_BERETTA : (key == K_INGRAM || key == K_INGRAM2) ? K_INGRAM : 0;
    return first && holster_owns(first) && pair_count(first) < 2 ? first + 1 : 0;
}
static int beretta_spares() { return sp_kind_count(K_BERETTA); }   // DEV267 / DEV277
static int group_total(int first) { return pair_count(first) + sp_kind_count(first); }
static bool group_pair_full(int key) { const int f = sp_group_first(key); return f && holster_owns(f) && holster_owns(f + 1) && pair_count(f) >= 2; }
bool holster_beretta_spare_ok(int key) { return group_pair_full(key) && group_total(sp_group_first(key)) < 6 && sp_free_for(key) >= 0; }   // a 3rd..6th Beretta / Ingram: a real spare weapon
bool holster_beretta_full(int key) { if (sp_group_first(key)) return group_pair_full(key) && (group_total(sp_group_first(key)) >= 6 || sp_free_for(key) < 0); return holster_spare_kind(key) && holster_owns(key) && !holster_phys_missing(key) && sp_free_for(key) < 0; }   // DEV277: a seventh of any firearm stays in the world
bool holster_extra_spare_ok(int key) { return (key == K_BERETTA || key == K_BERETTA2 || key == K_INGRAM || key == K_INGRAM2) && holster_owns(key) && !holster_can_take(key) && sp_free_for(key) >= 0; }   // DEV228: a Beretta / Ingram beyond the pair is a spare (one at a time)
void holster_mark_ground(int h) { if (h >= 0 && h < 2) { g_groundKey[h] = g_hold[h]; g_groundT[h] = now_s(); } }   // MPVR_BODY_AMMO_0910: this hand took its weapon from the ground
void holster_mark_extra(int h) { if (h >= 0 && h < 2) { g_extraKey[h] = g_hold[h]; LOG("MPVR_REAL_PICK_0910: hand %d holds an extra %s", h, kKeyLabel[g_hold[h] < HOLSTER_KEY_COUNT ? g_hold[h] : 0]); } }
void holster_state_log() {   // MPVR_STATE_0910: what holds each hand, logged when it changes
    static int a = -9, b = -9, st = -9, sk = -9, sp = -9, act = -9, dm = -9, pk = -9; static double tl;
    const double now = now_s(); if (now - tl < 0.3) return;
    if (a == g_hold[0] && b == g_hold[1] && st == (int)g_stow && sk == g_stowKey && sp == g_spareKey && act == (int)g_active && dm == g_dmHand && pk == g_pkHand) return;
    tl = now; a = g_hold[0]; b = g_hold[1]; st = (int)g_stow; sk = g_stowKey; sp = g_spareKey; act = (int)g_active; dm = g_dmHand; pk = g_pkHand;
    LOG("MPVR_STATE_0910: hands hold %d / %d, stowed %d (key %d), spare %d, system active %d, Discman hand %d, painkiller hand %d", a, b, st, sk, sp, act, dm, pk);
}
static struct { bool on; int slotOv[HOLSTER_COUNT]; int hold[2]; bool stow; int stowKey, prim; Spare sp[kNSp]; } g_snap;   // DEV284: the holsters before a loading burst
static void sp_reslot(bool inHandToo) {   // DEV761: a spare in the world (or in a hand) back into a free holster
    if (!g_loadoutOn) return; for (auto& sp : g_sp) { if (!sp.key || sp.slot >= 0 || (sp.hand >= 0 && !inHandToo)) continue; int sl = -1; for (int o = 0; o < HOLSTER_COUNT && sl < 0; o++) if (slot_accepts(o, sp.key) && g_slotOv[o] <= K_EMPTY && sp_in_slot(o) < 0) sl = o;
        if (sl >= 0) { LOG("MPVR_SPARE_BACK_DEV761: the spare %s back in holster %d", kKeyLabel[sp.key < HOLSTER_KEY_COUNT ? sp.key : 0], sl); sp.hand = -1; sp.slot = sl; } else { LOG("MPVR_SPARE_BACK_DEV761: no free holster for the spare %d", sp.key); sp = Spare(); } }
}
void holster_snapshot() { g_snap.on = true; memcpy(g_snap.slotOv, g_slotOv, sizeof g_slotOv); memcpy(g_snap.hold, g_hold, sizeof g_hold); g_snap.stow = g_stow; g_snap.stowKey = g_stowKey; g_snap.prim = g_prim; for (int i = 0; i < kNSp; i++) g_snap.sp[i] = g_sp[i]; }
void holster_restore() {   // the burst was a save: the same level goes on as it was
    if (!g_snap.on) return; g_snap.on = false;
    memcpy(g_slotOv, g_snap.slotOv, sizeof g_slotOv); memcpy(g_hold, g_snap.hold, sizeof g_hold); g_stow = g_snap.stow; g_stowKey = g_snap.stowKey; g_prim = g_snap.prim; for (int i = 0; i < kNSp; i++) g_sp[i] = g_snap.sp[i];
    sp_reslot(false); holster_state_read(); LOG("MPVR_LEVEL_RESET_DEV284: a save, not a new level: holsters, hands and spares put back");
}
double g_resetT871 = -100.0;   // DEV871
void holster_level_reset() {   // MPVR_LEVEL_RESET_0910
    g_resetT871 = now_s();
    g_barrelHoldHand = -1; g_barrelHoldKey = K_EMPTY; // captured grip belongs to this level only
    if (!g_loadoutOn) for (int o = 0; o < HOLSTER_COUNT; o++) g_slotOv[o] = -1;   // DEV577
    g_hold[0] = g_hold[1] = K_EMPTY; g_stow = false; g_stowKey = 0; g_prim = 1;
    sp_reslot(true); for (auto& s : g_sp) if (!g_loadoutOn || s.slot < 0) s = Spare();   // DEV577 / DEV761
    g_groundKey[0] = g_groundKey[1] = 0; g_extraKey[0] = g_extraKey[1] = 0;
    g_pendingId = -1; g_lastActive = -2; g_dmHand = -1; memset(g_granted, 0, sizeof g_granted); memset(g_slotSeenOwned, 0, sizeof g_slotSeenOwned);   // DEV223
    LOG("MPVR_LEVEL_RESET_0910: holsters, hands and spare weapons cleared for the new level");
}
float holster_model_below(int key, const float ax[3][3]) {   // MPVR_REST_FLAT_0910: the lowest point of the weapon's model below its origin, metres (0: none)
    static float lo[HOLSTER_KEY_COUNT][3], hi[HOLSTER_KEY_COUNT][3]; static bool have[HOLSTER_KEY_COUNT];
    if (key <= 0 || key >= HOLSTER_KEY_COUNT || key >= (int)(sizeof holster_models::kModel / sizeof *holster_models::kModel)) return 0.f;
    const holster_models::Model& m = holster_models::kModel[key];
    if (m.count <= 0) return 0.f;
    if (!have[key]) {
        for (int j = 0; j < 3; j++) { lo[key][j] = 1e9f; hi[key][j] = -1e9f; }
        for (int i = 0; i < m.count; i++) { const holster_models::Vert& v = holster_models::kVerts[m.first + i]; for (int j = 0; j < 3; j++) { if (v.p[j] < lo[key][j]) lo[key][j] = v.p[j]; if (v.p[j] > hi[key][j]) hi[key][j] = v.p[j]; } }
        have[key] = true;
    }
    float best = 1e9f;
    for (int c = 0; c < 8; c++) { float y = 0.f; for (int j = 0; j < 3; j++) y += ax[j][1] * ((c >> j) & 1 ? hi[key][j] : lo[key][j]); if (y < best) best = y; }
    return best < 0.f ? -best : 0.f;
}
// DEV190: geometric COM/inertia proxy from the exact rendered weapon mesh.
bool holster_mesh_touch(int key,const float p[3]) {
    if(key<=0||key>=(int)(sizeof holster_models::kModel/sizeof *holster_models::kModel))return false;
    const auto& m=holster_models::kModel[key];
    for(int i=0;i+2<m.count;i+=3)if(mesh_contact::triangle(p,holster_models::kVerts[m.first+i].p,holster_models::kVerts[m.first+i+1].p,holster_models::kVerts[m.first+i+2].p,.060f))return true;
    return false;
}
float holster_model_lowest(int key, const float ax[3][3], float off[3]) {   // DEV217: the lowest corner of the model's box in the world pose: its offset (m) from the origin; returns its height below the origin (0: none)
    off[0] = off[1] = off[2] = 0.f;
    if (key <= 0 || key >= HOLSTER_KEY_COUNT || key >= (int)(sizeof holster_models::kModel / sizeof *holster_models::kModel)) return 0.f;
    const holster_models::Model& m = holster_models::kModel[key];
    if (m.count <= 0) return 0.f;
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (int i = 0; i < m.count; i++) { const holster_models::Vert& v = holster_models::kVerts[m.first + i]; for (int j = 0; j < 3; j++) { if (v.p[j] < lo[j]) lo[j] = v.p[j]; if (v.p[j] > hi[j]) hi[j] = v.p[j]; } }
    float best = 1e9f;
    for (int c = 0; c < 8; c++) {
        float o[3] = {0.f, 0.f, 0.f};
        for (int j = 0; j < 3; j++) { const float q = (c >> j) & 1 ? hi[j] : lo[j]; for (int k = 0; k < 3; k++) o[k] += ax[j][k] * q; }
        if (o[1] < best) { best = o[1]; memcpy(off, o, 12); }
    }
    return best < 0.f ? -best : 0.f;
}
bool holster_throw_bounds(int key,float lo[3],float hi[3]) {
    static float low[HOLSTER_KEY_COUNT][3],high[HOLSTER_KEY_COUNT][3];static bool have[HOLSTER_KEY_COUNT];
    if(key<=0||key>=HOLSTER_KEY_COUNT||key>=(int)(sizeof holster_models::kModel/sizeof *holster_models::kModel))return false;
    const auto& m=holster_models::kModel[key];if(m.count<=0)return false;
    if(!have[key]){
        for(int a=0;a<3;a++){low[key][a]=1.e9f;high[key][a]=-1.e9f;}
        for(int i=0;i<m.count;i++)for(int a=0;a<3;a++){const float p=holster_models::kVerts[m.first+i].p[a];if(p<low[key][a])low[key][a]=p;if(p>high[key][a])high[key][a]=p;}
        have[key]=true;
    }
    for(int a=0;a<3;a++){lo[a]=low[key][a];hi[a]=high[key][a];}return true;
}
bool holster_sniper_usable() { return !g_active || g_hold[0] == K_SNIPER || g_hold[1] == K_SNIPER; }   // MPVR_SCOPE_USE_0910 (vr_scope.h)
static int grant_id(int k) { return k == K_BERETTA2 ? G.berettaDual : k == K_INGRAM2 ? G.ingramDual : single_id(k); }   // DEV229
void holster_regrant() {   // DEV223: a weapon the mod gave Max (a caught enemy weapon) stays his: the game's own list of available weapons dropped it after the hand let go (the Uzi then had no holster model and could not be drawn)
    const uint8_t* player = player_now(); if (!player) return;
    static auto accessInv = (void* (*)(void*, int))dlsym(g_lib, "_ZN15X_WeaponArsenal21accessWeaponInventoryEi");
    static auto setGun = (void (*)(void*, int, bool))dlsym(g_lib, "_ZN17X_WeaponInventory15setGunAvailableEib");
    static double last[HOLSTER_KEY_COUNT];
    for (int k = 1; k < HOLSTER_KEY_COUNT; k++) {
        if (!g_granted[k] || owned(player, k)) continue;
        void* ar = G.arsenalOf ? G.arsenalOf(player) : nullptr; const int id = grant_id(k);
        void* inv = ar && accessInv && id >= 0 ? accessInv(ar, id) : nullptr;
        if (!inv || !setGun) continue;
        setGun(inv, id, true);   // DEV224
        const double now = now_s(); if (now - last[k] > 5.0) { last[k] = now; LOG("MPVR_REGRANT_DEV223: %s was no longer available to Max: made available again (weapon id %d, now %d)", kKeyLabel[k], id, (int)owned(player, k)); }
    }
}

// DEV916: an enemy's weapon keeps its rounds; the stick click of its hand puts them into Max's pocket
static int g_rounds916[HOLSTER_KEY_COUNT]; static struct { int key, p0, put; double t; } g_load916;
static void* inv916(int key) {
    static auto accessInv = (void* (*)(void*, int))dlsym(g_lib, "_ZN15X_WeaponArsenal21accessWeaponInventoryEi");
    const uint8_t* player = player_now(); void* ar = player && G.arsenalOf ? G.arsenalOf((void*)player) : nullptr; const int id = key > 0 && key < HOLSTER_KEY_COUNT ? grant_id(key) : -1;
    return ar && accessInv && id >= 0 ? accessInv(ar, id) : nullptr;
}
void holster_pocket_add(int key, int d);   // DEV918 (below)
int holster_pocket_get(int key) { static auto getAmmo = (int (*)(const void*))dlsym(g_lib, "_ZNK17X_WeaponInventory13getPocketAmmoEv"); void* inv = inv916(key); return inv && getAmmo ? getAmmo(inv) : -1; }
double g_gamePick1453 = -1e9; static struct { void* inv; int v; } s_pk1453[24]; static int s_pkN1453;   /* MPVR_NO_AUTO_AMMO_DEV1453: the pockets as we last set or saw them */
void pk_known1453(void* inv, int v) { if (!inv) return; for (int i = 0; i < s_pkN1453; i++) if (s_pk1453[i].inv == inv) { s_pk1453[i].v = v; return; } if (s_pkN1453 >= 24) s_pkN1453 = 0; s_pk1453[s_pkN1453++] = {inv, v}; }
static void pocket_set916(int key, int v) { static auto setAmmo = (void (*)(void*, int))dlsym(g_lib, "_ZN17X_WeaponInventory13setPocketAmmoEi"); if (void* inv = inv916(key)) { if (setAmmo) setAmmo(inv, v < 0 ? 0 : v); pk_known1453(inv, v < 0 ? 0 : v); } }
extern bool g_classic936;
void holster_rounds_take(int key, int p0) { if (g_classic936) return;   /* DEV936 */   // the take put rounds into the pocket: they go into the weapon, its clip is loaded from them
    if (key <= 0 || key >= HOLSTER_KEY_COUNT || p0 < 0) return; const int p1 = holster_pocket_get(key); if (p1 <= p0) { LOG("MPVR_WEAPON_ROUNDS_DEV916: %s taken: no rounds came with it", kKeyLabel[key]); return; }
    LOG("MPVR_WEAPON_ROUNDS_DEV920: %s taken: the %d rounds of the game's item are not the enemy's: dropped (pocket %d)", kKeyLabel[key], p1 - p0, p0);   /* DEV920: only the enemy's clip */
    pocket_set916(key, p0);   /* DEV917: no reload from the pocket: the clip is set to the enemy's own (gun.cpp) */
}
static struct { int key, p0; double t; } g_lvl919;   /* DEV919 */
void holster_rounds_take_later(int key, int p0) { if (g_classic936) return;   /* DEV936 */ key = base925(key); if (key <= 0 || key >= HOLSTER_KEY_COUNT || p0 < 0) return; g_lvl919.key = key; g_lvl919.p0 = p0; g_lvl919.t = now_s() + 1.0; }
/* DEV925: the rounds of every piece of a weapon */
struct Piece925 { int clip = -1, kept = 0; };
static Piece925 g_pcMain925[HOLSTER_KEY_COUNT], g_pcSp925[kNSp]; static int g_pcSeed1295[HOLSTER_KEY_COUNT];   /* DEV1295: the house clip of a case weapon + 1 (0: none) */
static int g_spKey925[kNSp];
static int hclip1333(int h, int k, int setTo) {   /* MPVR_PIECE_HAND_1333: two of a kind: each piece on its own hand's set */
    int gun_hand_clip1131(int, int); bool two = h >= 0 && h < 2 && key_firearm(g_hold[1 - h]) && base925(g_hold[1 - h]) == k; for (int i = 0; i < kNSp && !two; i++) if (g_sp[i].key && base925(g_sp[i].key) == k) two = true;
    if (two && h >= 0 && h < 2) { const int c = gun_hand_clip1131(h, -1); if (c >= 0) { if (setTo >= 0) gun_hand_clip1131(h, setTo); static double tl; if (setTo >= 0 || now_s() - tl > 5.0) { tl = now_s(); LOG("MPVR_PIECE_HAND_1333: hand %d: two %s: its own set's clip %d%s", h, kKeyLabel[k], c, setTo >= 0 ? " (set)" : ""); } return c; } }
    int gun_clip919(int, int); return gun_clip919(k, setTo); }
static struct { int key = 0, sp = -1, clip = -1, pk = 0; } g_inHand925[2];   /* DEV932: pk = the piece's own key (BERETTA 2 is not BERETTA) */
static void rounds_write1609(FILE* f) {   /* MPVR_SAVE_ROUNDS_DEV1609 */
    int gun_clip_size1457(int); fprintf(f, "rounds 1 0\n"); auto live = [](int k, int sp, int c) { for (auto& L : g_live1609) if (L.key == k && L.sp == sp && L.R >= 0) return L.R; return c; };
    for (int k = 1; k < HOLSTER_KEY_COUNT && k < 64; k++) { int c = live(k, -1, g_pcMain925[k].clip); const bool un1610 = c < 0 && key_firearm(k) && (s_houseLvl1454 || g_fullKey1610[k]); if (un1610) c = gun_clip_size1457(k); if (un1610 && c < 0) fprintf(f, "main %d -2 -1 0 0\n", k); if (c >= 0) { const int* m = g_msMain1609[k]; fprintf(f, "main %d %d %d %d %d\n", k, c, m[3] ? m[0] : -1, m[1], m[2]); LOG("MPVR_SAVE_ROUNDS_DEV1609: kept: %s: %d rounds in it, chamber %d, slide %s, magazine %s", kKeyLabel[k], c, m[3] ? m[0] : -1, m[1] ? "back" : "forward", m[2] ? "out" : "in"); } if (c >= 0 && key_firearm(k)) { const int p = holster_pocket_get(k); if (p >= 0) { fprintf(f, "pocket %d %d\n", k, p); if (c >= 0) LOG("MPVR_SAVE_ROUNDS_DEV1609: kept: %s: %d rounds in the pocket", kKeyLabel[k], p); } } }
    int o = 0; for (int i = 0; i < kNSp; i++) if (g_sp[i].key) { const int c = live(g_sp[i].key, i, g_pcSp925[i].clip); if (c >= 0) { const int* m = g_msSp1609[i]; fprintf(f, "spare %d %d %d %d %d\n", o, c, m[3] ? m[0] : -1, m[1], m[2]); } o++; }
    int magsys_state1609(int, int); for (int i = 0; i < 9; i++) fprintf(f, "state %d %d\n", i, magsys_state1609(i, -1)); }
static void rounds_back1609() {   /* the new player of a loaded save: each gun its rounds */
    for (int k = 0; k < 64; k++) g_fullKey1610[k] = g_ldState1609 == 1 && g_ldMain1609[k] == -2; if (!g_ldState1609) return; if (g_ldState1609 == 1 && g_ldXn1609) { int magsys_state1609(int, int); for (int i = 0; i < 9; i++) magsys_state1609(i, g_ldX1609[i]); } if (g_ldT1609 <= 0.0) g_ldT1609 = now_s();  int n = 0;
    if (g_ldState1609 == 2) { s_houseLvl1454 = true; LOG("MPVR_SAVE_ROUNDS_DEV1609: the loaded save has no rounds written: the guns come loaded"); return; }
    for (int k = 1; k < HOLSTER_KEY_COUNT && k < 64; k++) if (g_ldMain1609[k] >= 0) { g_pcMain925[k].clip = g_ldMain1609[k]; n++; } for (int i = 0; i < kNSp && i < 32; i++) if (g_ldSp1609[i] >= 0 && g_sp[i].key) { g_spKey925[i] = g_sp[i].key; g_pcSp925[i].clip = g_ldSp1609[i]; n++; }
    LOG("MPVR_SAVE_ROUNDS_DEV1609: the rounds of %d guns back from the save", n); }
static void pockets_back1609() {   /* the pockets as they were in the save: the loadout given back by the load puts its own rounds in */
    if (g_ldState1609 != 1 || g_ldT1609 <= 0.0 || g_storyCine) return; const double t = now_s() - g_ldT1609; if (t < 0.7) return; static double done; const bool first = done != g_ldT1609; done = g_ldT1609;
    for (int k = 1; k < HOLSTER_KEY_COUNT && k < 64; k++) if (g_ldPock1609[k] >= 0) { const int p = holster_pocket_get(k); if (p < 0) continue; if (first ? p != g_ldPock1609[k] : p > g_ldPock1609[k]) { pocket_set916(k, g_ldPock1609[k]); LOG("MPVR_SAVE_ROUNDS_DEV1609: %s: the pocket %d -> %d as in the save", kKeyLabel[k], p, g_ldPock1609[k]); } }
    if (t > 4.0) { g_ldState1609 = 0; } }
static double g_newKey926[HOLSTER_KEY_COUNT];   /* DEV926: a new piece of that kind is coming into a hand */
void holster_piece_new926(int key) { const int b = base925(key); if (b > 0 && b < HOLSTER_KEY_COUNT) { g_newKey926[b] = now_s(); LOG("MPVR_PIECE_ROUNDS_DEV926: a new %s (an enemy's / the level's): it keeps its own rounds", kKeyLabel[b]); } }
double g_pkGive1184 = -100.0;   /* MPVR_SCENE_POCKET_1184: the pocket was given back after a scene (gun.cpp) */
static void pieces925() {
    int gun_clip919(int key, int setTo); void gun_no_auto922(int id); void gun_auto_ok923(int id);
    if (g_pcReset925) { g_pcReset925 = false; for (auto& p : g_pcMain925) p = Piece925(); for (auto& p : g_pcSp925) p = Piece925(); for (auto& H : g_inHand925) { H.key = 0; H.sp = -1; H.clip = -1; H.pk = 0; } LOG("MPVR_PIECE_ROUNDS_DEV925: new player: the pieces start from the game's rounds"); for (int k = 0; k < HOLSTER_KEY_COUNT; k++) if (g_pcSeed1295[k] > 0) { g_pcMain925[k].clip = g_pcSeed1295[k] - 1; LOG("MPVR_CASE_POCKET_DEV1295: %s keeps its house clip %d", kKeyLabel[k], g_pcSeed1295[k] - 1); g_pcSeed1295[k] = 0; }
      s_houseLvl1454 = g_fullStart1432; for (int k = 0; k < HOLSTER_KEY_COUNT; k++) s_ready1455[k] = s_readyDual1455[k] = false; if (g_fullStart1432) { g_fullStart1432 = false; { void gun_fill_reset1573(); gun_fill_reset1573(); } s_fullUntil1432 = now_s() + 3.0; for (auto& p : g_pcMain925) p = Piece925(); for (auto& p : g_pcSp925) p = Piece925(); LOG("MPVR_FULL_START_DEV1432: a mission from the house: every weapon full and ready (3 s)"); s_fullWait1452 = true; s_fullWaitEnd1452 = now_s() + 240.0; g_ldState1609 = 0; } else rounds_back1609(); }   /* MPVR_SAVE_ROUNDS_DEV1609 */
    pockets_back1609();
    if (s_fullWait1452) { int gun_fill_all1432(); int gun_firearm_sets1452(); gun_fill_all1432(); const int ns = gun_firearm_sets1452();   /* MPVR_FULL_WAIT_DEV1452: until Max really has his guns */
        if (ns > 0 && !g_storyCine) { s_fullWait1452 = false; s_fullUntil1432 = now_s() + 3.0; LOG("MPVR_FULL_WAIT_DEV1452: the story scene is over and Max has %d firearm(s): full and ready now (3 s)", ns); }
        else if (now_s() > s_fullWaitEnd1452) { s_fullWait1452 = false; LOG("MPVR_FULL_WAIT_DEV1452: no firearm 240 s after the start: the fill stops waiting"); } }
    if (s_houseLvl1454) { int gun_fill_new1454(); gun_fill_new1454(); }   /* MPVR_HOUSE_GUNS_FULL_DEV1454 */
    if (now_s() < s_fullUntil1432) { int gun_fill_all1432(); void magsys_game_ready1432(); gun_fill_all1432(); magsys_game_ready1432(); for (auto& H : g_inHand925) if (H.key) { const int c = gun_clip919(H.key, -1); if (c > 0) H.clip = c; } }   /* MPVR_FULL_START_DEV1432 */
    for (int i = 0; i < kNSp; i++) if (g_sp[i].key != g_spKey925[i]) { g_spKey925[i] = g_sp[i].key; g_pcSp925[i] = Piece925(); }
    const bool dual = key_firearm(g_hold[0]) && key_firearm(g_hold[1]) && base925(g_hold[0]) == base925(g_hold[1]);
    if (dual && s_houseLvl1454) { const int b = base925(g_hold[0]); if (b > 0 && b < HOLSTER_KEY_COUNT && !s_readyDual1455[b]) { s_readyDual1455[b] = true; int gun_fill_new1454(); gun_fill_new1454(); void magsys_hand_ready1455(int); magsys_hand_ready1455(0); magsys_hand_ready1455(1); LOG("MPVR_HOUSE_GUNS_READY_DEV1455: the pair of %s from the house: both hands loaded and ready", kKeyLabel[b]); } }
    {   /* MPVR_DUAL_KEEP_DEV1457: the rounds stay in the guns when a pair forms or splits */
        static int s_dsp1333[2] = {-1, -1};   /* MPVR_PIECE_HAND_1333 */ static bool s_was; static int s_hk[2], s_hc[2] = {-1, -1}, s_dk[2], s_dc[2] = {-1, -1}, s_b, s_pkRef = -1, s_pkR[HOLSTER_KEY_COUNT] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, s_pend[2] = {-1, -1}; static double s_pendT, s_guardT;
        int gun_hand_clip1131(int, int); int gun_hand_id1457(int); int gun_clip_size1457(int); void magsys_hand_ready1455(int);
        const double tq = now_s(); const int b = dual ? base925(g_hold[0]) : 0;
        if (dual && !s_was && b > 0 && b < HOLSTER_KEY_COUNT) { s_b = b; s_pkRef = s_pkR[b];   /* MPVR_DUAL_POCKET_DEV1507 */
            for (int h = 0; h < 2; h++) { const int k = g_hold[h]; int r;
                if (s_hk[h] == k && s_hc[h] >= 0) r = s_hc[h];
                else { const Piece925& P = g_pcMain925[k > 0 && k < HOLSTER_KEY_COUNT ? k : b]; r = P.clip >= 0 ? P.clip : (s_houseLvl1454 ? gun_clip_size1457(b) : 0); if (r > 0) magsys_hand_ready1455(h); }
                s_pend[h] = -1; (void)r; }   /* DEV1458 does it */
            s_pendT = tq + 1.5; s_guardT = tq + 1.0;
            LOG("MPVR_DUAL_KEEP_DEV1457: a pair of %s formed: hand 0 gets %d, hand 1 gets %d (the rounds of the guns it holds), the pocket stays %d", kKeyLabel[b], s_pend[0], s_pend[1], s_pkRef); }
        if (!dual && s_was) { s_pkRef = s_b > 0 && s_b < HOLSTER_KEY_COUNT ? s_pkR[s_b] : -1;
            for (int h = 0; h < 2; h++) if (s_dk[h] > 0 && s_dk[h] < HOLSTER_KEY_COUNT && s_dc[h] >= 0) { Piece925& Q = s_dsp1333[h] >= 0 && s_dsp1333[h] < kNSp ? g_pcSp925[s_dsp1333[h]] : g_pcMain925[s_dk[h]]; Q.clip = s_dc[h]; Q.kept = 0; LOG("MPVR_PIECE_HAND_1333: the pair split: hand %d's %s%s keeps its %d rounds", h, kKeyLabel[s_dk[h]], s_dsp1333[h] >= 0 ? " (spare)" : "", s_dc[h]); }
            s_guardT = tq + 1.0; s_pend[0] = s_pend[1] = -1;
            LOG("MPVR_DUAL_KEEP_DEV1457: the pair of %s split: hand 0's gun keeps %d, hand 1's keeps %d, the pocket stays %d", kKeyLabel[s_b], s_dc[0], s_dc[1], s_pkRef); }
        if (dual && (s_pend[0] >= 0 || s_pend[1] >= 0)) {
            if (tq > s_pendT) { LOG("MPVR_DUAL_KEEP_DEV1457: the pair's sets did not come within 1.5 s: hand 0 %d, hand 1 %d not set", s_pend[0], s_pend[1]); s_pend[0] = s_pend[1] = -1; }
            else for (int h = 0; h < 2; h++) if (s_pend[h] >= 0) { const int id = gun_hand_id1457(h); if (id == 4 || id == 9) { const int was = gun_hand_clip1131(h, s_pend[h]); LOG("MPVR_DUAL_KEEP_DEV1457: hand %d (weapon %d): clip %d -> %d", h, id, was, s_pend[h]); s_pend[h] = -1; } } }
        if (g_pkGive1184 > 0.0) { if (tq - g_pkGive1184 < 1.0 && s_b > 0) { const int pg = holster_pocket_get(s_b); if (pg > s_pkRef) { LOG("MPVR_SCENE_POCKET_1184: the %s pocket given back after the scene stays: %d (the pair's guard had %d)", kKeyLabel[s_b], pg, s_pkRef); s_pkRef = pg; s_pkR[s_b] = pg; } } g_pkGive1184 = -100.0; }
        if (tq < s_guardT && s_pkRef >= 0 && s_b > 0) { const int p = holster_pocket_get(s_b); if (p >= 0 && p < s_pkRef) { s_pkRef = p; s_pkR[s_b] = p; } if (p > s_pkRef) { pocket_set916(s_b, s_pkRef); LOG("MPVR_DUAL_KEEP_DEV1457 MPVR_DUAL_POCKET_DEV1507: the game moved %d rounds of the %s into the pocket: back into the guns' count (%d -> %d)", p - s_pkRef, kKeyLabel[s_b], p, s_pkRef); } }
        else { for (int q = 0; q < HOLSTER_KEY_COUNT; q++) s_pkR[q] = -1; for (int h = 0; h < 2; h++) { const int k = base925(g_hold[h]); if (k > 0 && k < HOLSTER_KEY_COUNT) s_pkR[k] = holster_pocket_get(k); } }   /* MPVR_DUAL_POCKET_DEV1507: per key, only the held ones */
        if (dual) { for (int h = 0; h < 2; h++) { const int id = gun_hand_id1457(h); const int c = gun_hand_clip1131(h, -1); if (c >= 0 && (id == 4 || id == 9) && s_pend[h] < 0) s_dc[h] = c; s_dk[h] = g_hold[h]; s_dsp1333[h] = sp_in_hand(h); } }
        else for (int h = 0; h < 2; h++) { s_hk[h] = g_hold[h]; s_hc[h] = key_firearm(g_hold[h]) ? gun_clip919(base925(g_hold[h]), -1) : -1; }
        s_was = dual; }
    int nowK[2], nowSp[2], nowPK[2];
    for (int h = 0; h < 2; h++) { const int k = g_hold[h]; nowK[h] = key_firearm(k) && !dual ? base925(k) : 0; nowPK[h] = nowK[h] ? k : 0; nowSp[h] = -1; if (nowK[h]) { const int si = sp_in_hand(h); if (si >= 0 && g_sp[si].key == k) nowSp[h] = si; } }
    bool hand1298[HOLSTER_KEY_COUNT] = {};   /* MPVR_CASE_CHECK_DEV1298: handed to the other hand this frame */
    for (int h = 0; h < 2; h++) { auto& H = g_inHand925[h];   /* it left the hand: its rounds go with it */
        if (!H.key || (H.key == nowK[h] && H.sp == nowSp[h] && H.pk == nowPK[h])) continue;
        Piece925& P = H.sp >= 0 ? g_pcSp925[H.sp] : g_pcMain925[H.pk > 0 ? H.pk : H.key];   /* DEV932 */
        P.clip = H.clip < 0 ? (dual ? -1 : 0) : H.clip;   /* MPVR_PIECE_HAND_1333: H.clip is its own hand's */   /* two of a kind in the hands: the game counts them (dual) */ P.kept = g_rounds916[H.key]; g_rounds916[H.key] = 0;
        const bool otherHas = nowK[1 - h] == H.key || (dual && base925(g_hold[1 - h]) == H.key);
        if (!otherHas) { if (gun_clip919(H.key, -1) > 0) gun_clip919(H.key, 0); gun_no_auto922(grant_id(H.key)); } else if (H.key > 0 && H.key < HOLSTER_KEY_COUNT && !dual) hand1298[H.key] = true;
        LOG("MPVR_PIECE_ROUNDS_DEV925: hand %d let go of the %s%s: it keeps clip %d + %d", h, kKeyLabel[H.key], H.sp >= 0 ? " (spare)" : "", P.clip, P.kept);
        H.key = 0; H.sp = -1; H.clip = -1; H.pk = 0;
    }
    for (int h = 0; h < 2; h++) { auto& H = g_inHand925[h]; const int k = nowK[h];   /* it came into the hand: the game's clip is its own */
        if (!k || H.key) continue;
        int c = hclip1333(h, k, -1); if (c < 0) continue;   // no weapon set of it yet: next frame
        Piece925& P = nowSp[h] >= 0 ? g_pcSp925[nowSp[h]] : g_pcMain925[nowPK[h]];   /* DEV932: its own piece */
        bool fresh1453 = false; if (now_s() - g_newKey926[k] < 3.0) { g_newKey926[k] = -1e9; P = Piece925(); fresh1453 = true; }   /* DEV926: a new piece: not the stored one */
        if (P.clip >= 0) {
            const int p = holster_pocket_get(k); if (hand1298[k]) { if (c > 0) LOG("MPVR_CASE_CHECK_DEV1298: hand %d: the %s handed over: its clip %d stays, nothing into the pocket", h, kKeyLabel[k], P.clip); } else if (c > 0 && p >= 0) pocket_set916(k, p + c);
            hclip1333(h, k, P.clip); g_rounds916[k] = P.kept;
            if (P.clip == 0) gun_no_auto922(grant_id(k)); else gun_auto_ok923(grant_id(k));
            LOG("MPVR_PIECE_ROUNDS_DEV925: hand %d took the %s%s: clip %d + %d (the game had %d: back into the pocket %d -> %d)", h, kKeyLabel[k], nowSp[h] >= 0 ? " (spare)" : "", P.clip, P.kept, c, p, c > 0 && p >= 0 ? p + c : p);
        } else { gun_auto_ok923(grant_id(k)); if (fresh1453) { int gun_clip_full1453(int); const int f = gun_clip_full1453(k); if (f > c) { LOG("MPVR_ENEMY_FULL_DEV1453: hand %d: the %s of an enemy / the level: clip %d -> %d (always full)", h, kKeyLabel[k], c, f); c = f; } }
            LOG("MPVR_PIECE_ROUNDS_DEV925: hand %d took a new %s%s: the game's clip %d", h, kKeyLabel[k], nowSp[h] >= 0 ? " (spare)" : "", c);
            if (c == 0 && nowSp[h] < 0) { int armory_start_clip_take(int key); int gun_mag_clip1071(int key, int setTo, int autoOk); const int r = armory_start_clip_take(k); if (r > 0) { gun_mag_clip1071(k, r, 0); LOG("MPVR_HOUSE_ROUNDS_DEV1367: hand %d: the %s came empty: its %d rounds from the house go into its clip (ours: no auto reload)", h, kKeyLabel[k], r); P.clip = r; P.kept = 0; } } }
        if (s_houseLvl1454 && !s_ready1455[k]) { s_ready1455[k] = true; void magsys_hand_ready1455(int); magsys_hand_ready1455(h); if (c <= 0) { int gun_clip_full1453(int); const int f = gun_clip_full1453(k); if (f > 0) { c = f; P.clip = -1; } } LOG("MPVR_HOUSE_GUNS_READY_DEV1455: hand %d: the %s from the house the first time: clip %d, chamber in, slide forward, ready", h, kKeyLabel[k], c); }
        H.key = k; H.sp = nowSp[h]; H.pk = nowPK[h]; H.clip = P.clip >= 0 ? P.clip : c;
        if (nowPK[h] != k) LOG("MPVR_PIECE_ROUNDS_DEV932: hand %d: it is the %s (its own piece, the %s's clip and pocket)", h, kKeyLabel[nowPK[h]], kKeyLabel[k]);
    }
    for (int h = 0; h < 2; h++) { auto& H = g_inHand925[h]; if (H.key && !g_storyCine /* MPVR_ROUND_GUARD_DEV1619 */) { const int c = hclip1333(h, H.key, -1); if (c >= 0) H.clip = c; } }
}
int holster_piece_get1294(int key) {   /* MPVR_CASE_LOADED_DEV1294: the rounds in this weapon's own piece (in a hand: the game's clip) */
    int gun_clip919(int key, int setTo); if (key <= 0 || key >= HOLSTER_KEY_COUNT) return -1;
    for (auto& H : g_inHand925) if (H.key && H.pk == key) return gun_clip919(H.key, -1);
    const Piece925& P = g_pcMain925[key]; return P.clip >= 0 ? P.clip : gun_clip919(key, -1); }
void holster_piece_set1294(int key, int n) {   /* MPVR_CASE_LOADED_DEV1294: loaded in the case: into its own piece */
    int gun_clip919(int key, int setTo); void gun_auto_ok923(int id); if (key <= 0 || key >= HOLSTER_KEY_COUNT || n < 0) return;
    for (auto& H : g_inHand925) if (H.key && H.pk == key) { gun_clip919(H.key, n); H.clip = n; LOG("MPVR_CASE_LOADED_DEV1294: %s in a hand: clip %d", kKeyLabel[key], n); return; }
    g_pcMain925[key].clip = n; gun_clip919(key, 0); if (n > 0) { gun_auto_ok923(grant_id(key)); void gun_mag_own1296(int id); gun_mag_own1296(grant_id(key)); }   /* DEV1296 */   /* DEV1295: the piece keeps it (the game's set may not exist yet) */
    LOG("MPVR_CASE_LOADED_DEV1294: %s in the case: its own clip %d", kKeyLabel[key], n); }
void holster_piece_seed1295(int key, int n) { if (key <= 0 || key >= HOLSTER_KEY_COUNT || n < 0) return; g_pcSeed1295[key] = n + 1; g_pcMain925[key].clip = n; LOG("MPVR_CASE_POCKET_DEV1295: %s from the case: its house clip %d", kKeyLabel[key], n); }
int holster_grant_id1295(int key) { return key > 0 && key < HOLSTER_KEY_COUNT ? grant_id(key) : -1; }
void holster_piece_clip925(int key, int n) { const int b = base925(key); for (auto& H : g_inHand925) if (H.key == b) H.clip = n; }   /* gun.cpp: the enemy's clip set */
extern bool g_classic936;   /* DEV936 */
int holster_hold_key1459(int h) { return h >= 0 && h < 2 ? g_hold[h] : 0; }   /* MPVR_GUN_SET_DEV1459 */
struct MsSt1619 { int key = 0, sp = -1, R = -1, last = -1; uint8_t* ws = nullptr; double reT = -1.0; int ms[3] = {1, 0, 0}; };
static MsSt1619 g_ms1619[2]; static int g_msW1619; static const void* g_msPl1619;
void gun_guard1619() {   /* MPVR_ROUND_GUARD_DEV1619: several times a frame; a clip may fall only by a real shot or by our own write */
    uint8_t* gun_hand_ws1458(int, int, int); int gun_ws_clip1458(uint8_t*, int); int gun_ws_id1458(const uint8_t*); bool gun_our_w1458(const void*, int); double gun_shot_age1619(const void*); void gun_ws_raw1619(uint8_t*, int); float gun_trigger1619(int); bool gun_script_strip1604();
    static double trT[2] = {-10.0, -10.0}; static int nB[2]; static double tB[2]; const double tn = now_s(); for (int h = 0; h < 2; h++) if (gun_trigger1619(h) > 0.2f) trT[h] = tn;
    if (g_classic936 || g_storyCine || !(g_isInGame && *g_isInGame)) return; const void* pl = player_now(); if (!pl || pl != g_msPl1619) return; const bool strip = gun_script_strip1604();
    for (int h = 0; h < 2; h++) { MsSt1619& S = g_ms1619[h]; if (!S.key || S.key != g_hold[h] || S.last <= 0) continue;
        uint8_t* ws = gun_hand_ws1458(h, S.key, g_hold[1 - h]); if (!ws || ws != S.ws) continue; const int c = gun_ws_clip1458(ws, -1), d = S.last - c; if (c < 0 || d <= 0 || gun_our_w1458(ws, g_msW1619)) continue;
        const double age = gun_shot_age1619(ws), ta = tn - trT[h]; const bool shot = d <= 3 && !(strip && c == 0 && (d > 1 || age > 0.3)) && (age < 1.0 || (d == 1 && ta < 0.5)); if (shot) continue;
        gun_ws_raw1619(ws, S.last); if (tn - tB[h] > 1.0) { tB[h] = tn; LOG("MPVR_ROUND_GUARD_DEV1619: hand %d: %d round(s) of the %s taken without a shot (clip %d -> %d, the last shot %.2f s ago, trigger %.2f s ago, a script %d): put back, %d times so far", h, d, kKeyLabel[S.key], S.last, c, fmin(age, 999.0), fmin(ta, 999.0), (int)strip, nB[h] + 1); } nB[h]++; }
}
bool gun_own_live1619(int h) {   /* the gun in that hand shows its own rounds now (not during a scene, not before it got them back) */
    static double bad[2] = {-1.0, -1.0}; if (h < 0 || h > 1 || g_classic936 || !(g_isInGame && *g_isInGame)) return true; const double tn = now_s();
    if (g_storyCine) { bad[h] = -1.0; return false; } uint8_t* gun_hand_ws1458(int, int, int); if (g_ms1619[h].key && g_ms1619[h].key == g_hold[h] && player_now() == g_msPl1619 && gun_hand_ws1458(h, g_hold[h], g_hold[1 - h]) == g_ms1619[h].ws) { bad[h] = -1.0; return true; }
    if (bad[h] < 0.0) bad[h] = tn; return tn - bad[h] > 2.0; }
static void gun_master1458() {   /* MPVR_GUN_ROUNDS_DEV1458: each gun its own rounds and chamber; the game's set only shows them */
    uint8_t* gun_hand_ws1458(int, int, int); int gun_ws_clip1458(uint8_t*, int); int gun_ws_id1458(const uint8_t*); int gun_clip_size1457(int); void gun_slots_txt1458(char*, int, int, int);
    void magsys_hand_get1458(int, int*); void magsys_hand_set1458(int, const int*); extern int g_ourClipW1458; bool gun_our_w1458(const void*, int);
    using St = MsSt1619; St (&s)[2] = g_ms1619; const void*& s_pl = g_msPl1619; int& s_w = g_msW1619; gun_guard1619();   /* MPVR_ROUND_GUARD_DEV1619 */
    static int s_msMain[HOLSTER_KEY_COUNT][3], s_msSp[kNSp][3]; static bool s_hasMain[HOLSTER_KEY_COUNT], s_hasSp[kNSp]; static double s_tr;
    const void* pl = player_now(); const double tn = now_s();
    if (pl != s_pl) { s_pl = pl; for (auto& x : s) x = St(); memset(s_hasMain, 0, sizeof s_hasMain); memset(s_hasSp, 0, sizeof s_hasSp);
        if (g_ldState1609 == 1) { for (int k = 1; k < HOLSTER_KEY_COUNT; k++) if (g_ldMsM1609[k][3]) { memcpy(s_msMain[k], g_ldMsM1609[k], 12); s_hasMain[k] = true; } for (int i = 0; i < kNSp && i < 32; i++) if (g_ldMsS1609[i][3]) { memcpy(s_msSp[i], g_ldMsS1609[i], 12); s_hasSp[i] = true; } } }   /* MPVR_SAVE_ROUNDS_DEV1609 */
    auto piece = [&](int kk, int ss) -> Piece925& { return ss >= 0 ? g_pcSp925[ss] : g_pcMain925[kk]; };
    auto msOf = [&](int kk, int ss) -> int* { return ss >= 0 ? s_msSp[ss] : s_msMain[kk]; };
    auto hasOf = [&](int kk, int ss) -> bool& { return ss >= 0 ? s_hasSp[ss] : s_hasMain[kk]; };
    extern int g_secNew1609; extern const void* g_secNewWs1609; static int s_new1609; const bool inst1609 = s_new1609 != g_secNew1609; s_new1609 = g_secNew1609; bool gun_script_strip1604(); const bool strip1604 = pl && gun_script_strip1604();   /* MPVR_STRIP_CLIP_DEV1604 */
    for (int h = 0; h < 2; h++) { St& S = s[h]; const int k = g_hold[h];
        const bool fire = pl && key_firearm(k) && k > 0 && k < HOLSTER_KEY_COUNT && !g_storyCine; const int sp0 = fire ? sp_in_hand(h) : -1; const int spU = sp0 >= 0 && g_sp[sp0].key == k ? sp0 : -1;
        if (S.key && (!fire || S.key != k || S.sp != spU)) {   /* the gun left the hand: its rounds and chamber go with it */
            Piece925& P = piece(S.key, S.sp); P.clip = S.R < 0 ? 0 : S.R; P.kept = 0; int* ms = msOf(S.key, S.sp); magsys_hand_get1458(h, ms); hasOf(S.key, S.sp) = true;
            LOG("MPVR_GUN_ROUNDS_DEV1458: hand %d let go of the %s%s: it keeps its %d rounds, chamber %d, slide %s, magazine %s", h, kKeyLabel[S.key], S.sp >= 0 ? " (spare)" : "", P.clip, ms[0], ms[1] ? "back" : "forward", ms[2] ? "out" : "in");
            S = St(); }
        if (!fire) continue;
        uint8_t* ws = gun_hand_ws1458(h, k, g_hold[1 - h]); if (!ws) continue;
        const int c = gun_ws_clip1458(ws, -1);
        if (!S.key) {   /* a gun came into the hand: the game's set gets ITS rounds */
            S.key = k; S.sp = spU; const Piece925& P = piece(k, spU); int R = P.clip >= 0 ? P.clip : c;
            if (P.clip < 0 && (s_houseLvl1454 || g_fullKey1610[k])) { const int f = gun_clip_size1457(k); if (f > R) R = f; if (g_fullKey1610[k]) { g_fullKey1610[k] = false; LOG("MPVR_SAVE_UNTAKEN_DEV1610: the %s was never taken before the save: it comes loaded, %d rounds", kKeyLabel[k], R); } }
            S.R = R < 0 ? 0 : R; S.ws = ws; gun_ws_clip1458(ws, S.R); S.last = S.R;
            int* ms = msOf(k, spU); if (!hasOf(k, spU)) { ms[0] = S.R > 0; ms[1] = 0; ms[2] = 0; } memcpy(S.ms, ms, sizeof S.ms); magsys_hand_set1458(h, S.ms); S.reT = tn + 0.2;
            LOG("MPVR_GUN_ROUNDS_DEV1458: hand %d took the %s%s (game set of weapon %d): its own %d rounds (the set had %d), chamber %d, slide %s, magazine %s", h, kKeyLabel[k], spU >= 0 ? " (spare)" : "", gun_ws_id1458(ws), S.R, c, S.ms[0], S.ms[1] ? "back" : "forward", S.ms[2] ? "out" : "in");
            continue; }
        if (tn < S.reT) magsys_hand_set1458(h, S.ms);   /* its chamber state, also over the magazine system's own init after a change */
        if (ws != S.ws) { S.ws = ws; const int was = gun_ws_clip1458(ws, S.R); S.last = S.R; LOG("MPVR_GUN_ROUNDS_DEV1458: hand %d: the %s is in another game set now (weapon %d: a pair formed / split): it keeps its %d rounds (the set had %d)", h, kKeyLabel[k], gun_ws_id1458(ws), S.R, was); continue; }
        if (c == S.last) continue;
        if (inst1609 && ws == g_secNewWs1609) { gun_ws_clip1458(ws, S.R); LOG("MPVR_SCENE_ROUNDS_DEV1609: hand %d: the game put the %s into its set anew (clip %d -> %d, a scene): it keeps its own %d rounds", h, kKeyLabel[k], S.last, c, S.R); S.last = S.R; continue; }
        if (strip1604 && c == 0 && S.last > 0 && S.last <= 3) { gun_ws_clip1458(ws, S.R); LOG("MPVR_STRIP_CLIP_DEV1604: hand %d: a scene's script emptied the %s (%d -> 0), not a shot: back to its own %d", h, kKeyLabel[k], S.last, S.R); S.last = S.R; continue; }
        if (c < S.last && S.last - c <= 3) { S.R = c; S.last = c; continue; }   /* shots */
        if (gun_our_w1458(ws, s_w)) { S.R = c < 0 ? 0 : c; S.last = c; continue; }   /* our magazine / fill / loading */
        gun_ws_clip1458(ws, S.R); LOG("MPVR_GUN_ROUNDS_DEV1458: hand %d: the game changed the %s's clip %d -> %d by itself (not a shot, not a magazine): back to its own %d", h, kKeyLabel[k], S.last, c, S.R); S.last = S.R; }
    s_w = g_ourClipW1458; for (int h = 0; h < 2; h++) { g_live1609[h].key = s[h].key; g_live1609[h].sp = s[h].sp; g_live1609[h].R = s[h].R; }
    for (int k = 1; k < HOLSTER_KEY_COUNT; k++) { memcpy(g_msMain1609[k], s_msMain[k], 12); g_msMain1609[k][3] = s_hasMain[k]; } for (int i = 0; i < kNSp && i < 32; i++) { memcpy(g_msSp1609[i], s_msSp[i], 12); g_msSp1609[i][3] = s_hasSp[i]; }
    for (int h = 0; h < 2; h++) if (s[h].key) { int* o = s[h].sp >= 0 ? g_msSp1609[s[h].sp] : g_msMain1609[s[h].key]; magsys_hand_get1458(h, o); o[3] = 1; }   /* MPVR_SAVE_ROUNDS_DEV1609 */
    if (pl && (key_firearm(g_hold[0]) || key_firearm(g_hold[1])) && tn - s_tr > 1.0) { s_tr = tn; char t[240]; gun_slots_txt1458(t, sizeof t, g_hold[0], g_hold[1]); int m0[3], m1[3]; magsys_hand_get1458(0, m0); magsys_hand_get1458(1, m1);
        LOG("MPVR_GUN_TRACE_DEV1458: hand0 %s%s R %d ch %d sl %d | hand1 %s%s R %d ch %d sl %d | %s", s[0].key ? kKeyLabel[s[0].key] : "-", s[0].sp >= 0 ? "(sp)" : "", s[0].R, m0[0], m0[1], s[1].key ? kKeyLabel[s[1].key] : "-", s[1].sp >= 0 ? "(sp)" : "", s[1].R, m1[0], m1[1], t); }
}
static void ammo_stick916(const HostInput& in) {
    if (g_classic936) return;   /* DEV936: CLASSIC: no realistic ammo */
    const double tn = now_s();
    { static auto getAmmo = (int (*)(const void*))dlsym(g_lib, "_ZNK17X_WeaponInventory13getPocketAmmoEv");   /* MPVR_NO_AUTO_AMMO_DEV1453 */
      const bool win = tn - g_gamePick1453 < 3.0 && !g_lvl919.key && !g_load916.key && !g_storyCine;
      for (int k = 1; k < HOLSTER_KEY_COUNT && getAmmo; k++) { if (!key_firearm(k)) continue; void* inv = inv916(k); if (!inv) continue; const int p = getAmmo(inv);
        int kn = -1; for (int i = 0; i < s_pkN1453; i++) if (s_pk1453[i].inv == inv) kn = s_pk1453[i].v;
        if (win && kn >= 0 && p > kn) { LOG("MPVR_NO_AUTO_AMMO_DEV1453: the %s: the game put %d rounds of an enemy's weapon into the pocket by itself: taken back (%d -> %d), rounds only by magazine", kKeyLabel[k], p - kn, p, kn); pocket_set916(k, kn); }
        else pk_known1453(inv, p); } }
    pieces925();   /* DEV925 */
    gun_master1458();   /* MPVR_GUN_ROUNDS_DEV1458 */
    if (g_lvl919.key && tn >= g_lvl919.t) { const int k = g_lvl919.key; g_lvl919.key = 0; const int p2 = holster_pocket_get(k), p0 = g_lvl919.p0;   /* DEV919: what came with the level weapon stays in it */
        if (p2 > p0) { g_rounds916[k] += p2 - p0; pocket_set916(k, p0); } else if (p2 >= 0 && p2 < p0) { /* the game loaded from Max's own: real, kept */ }
        LOG("MPVR_WEAPON_ROUNDS_DEV919: the %s from the ground: %d rounds kept in it, pocket %d -> %d", kKeyLabel[k], p2 > p0 ? p2 - p0 : 0, p2, p2 > p0 ? p0 : p2); }
    if (g_load916.key && tn >= g_load916.t) { const int k = g_load916.key; g_load916.key = 0; const int p2 = holster_pocket_get(k); int loaded = g_load916.p0 + g_load916.put - p2; if (loaded < 0) loaded = 0; if (loaded > g_load916.put) loaded = g_load916.put;
        g_rounds916[k] = g_load916.put - loaded; pocket_set916(k, g_load916.p0); LOG("MPVR_WEAPON_ROUNDS_DEV916: %s loaded %d into its clip, %d more in the weapon, pocket %d", kKeyLabel[k], loaded, g_rounds916[k], g_load916.p0); }
    static bool down[2]; static double at[2];
    for (int h = 0; h < 2; h++) {
        const bool pr = h == 0 ? in.recenter : (in.buttons & 0x20u) != 0;
        static bool held921[2];
        if (pr && !down[h]) { at[h] = tn; held921[h] = false; }
        if (g_classic936 && !pr && down[h] && !held921[h] && tn - at[h] < 0.5 && key_firearm(g_hold[h]) && g_dmHand != h) {   /* DEV1164: only CLASSIC */   /* DEV921: a click loads it */
            static auto reload = (void (*)(void*))dlsym(g_lib, "_ZN15X_WeaponArsenal6reloadEv"); const uint8_t* player = player_now(); void* ar = player && G.arsenalOf ? G.arsenalOf((void*)player) : nullptr;
            int gun_clip919(int key, int setTo); const int k = base925(g_hold[h]), c0 = gun_clip919(k, -1), p0 = holster_pocket_get(k);   /* DEV925 */
            if (ar && reload) { void gun_auto_ok923(int); gun_auto_ok923(grant_id(k)); reload(ar); host_haptic(25); }   /* DEV923 */
            { const int c1 = gun_clip919(k, -1); static const int snd932[12] = {-1, 14, 14, 15, 16, 17, 18, 19, 19, 20, 21, 22};   /* DEV932: the reload sound of that weapon when rounds went in */
              if (c1 > c0 && k > 0 && k < 12 && snd932[k] >= 0) holster_enhanced_sound(snd932[k], h); }
            LOG("MPVR_WEAPON_ROUNDS_DEV921: hand %d click: %s loaded, clip %d -> %d, pocket %d -> %d", h, kKeyLabel[k], c0, gun_clip919(k, -1), p0, holster_pocket_get(k));
        }
        if (g_classic936 && pr && down[h] && !held921[h] && tn - at[h] >= 0.5) {   /* DEV1164: only CLASSIC */   /* DEV921: a hold takes its rounds out */
            held921[h] = true;
            const int k = base925(g_hold[h]);   /* DEV925 */
            if (k > 0 && k < HOLSTER_KEY_COUNT && g_dmHand != h && !(g_load916.key == k) && g_lvl919.key != k) {   /* DEV919: the clip too */
                int gun_clip919(int key, int setTo); const int c = gun_clip919(k, -1); const int n = g_rounds916[k] + (c > 0 ? c : 0);
                const int p = holster_pocket_get(k); if (p >= 0 && n > 0) { if (c > 0) gun_clip919(k, 0); { void gun_no_auto922(int); gun_no_auto922(grant_id(k)); } pocket_set916(k, p + n);   /* DEV922 */ LOG("MPVR_WEAPON_ROUNDS_DEV919: hand %d: %d rounds out of the %s (clip %d + kept %d) into the pocket (%d -> %d), the weapon is empty", h, n, kKeyLabel[k], c, g_rounds916[k], p, p + n); g_rounds916[k] = 0; host_haptic(40); }
            }
        }
        down[h] = pr;
    }
}
bool holster_grant(int key) {   // MPVR_DROP_CATCH_0910: Max gets a weapon he did not have (caught in the air), with a clip's worth of ammo
    const uint8_t* player = player_now();
    if (!player || key <= 0 || key >= HOLSTER_KEY_COUNT || owned(player, key)) return false;
    static auto accessInv = (void* (*)(void*, int))dlsym(g_lib, "_ZN15X_WeaponArsenal21accessWeaponInventoryEi");
    static auto setGun = (void (*)(void*, int, bool))dlsym(g_lib, "_ZN17X_WeaponInventory15setGunAvailableEib");
    static auto getAmmo = (int (*)(const void*))dlsym(g_lib, "_ZNK17X_WeaponInventory13getPocketAmmoEv");
    static auto setAmmo = (void (*)(void*, int))dlsym(g_lib, "_ZN17X_WeaponInventory13setPocketAmmoEi");
    void* ar = G.arsenalOf ? G.arsenalOf(player) : nullptr;
    const int id = grant_id(key);
    void* inv = ar && accessInv && id >= 0 ? accessInv(ar, id) : nullptr;
    if (!inv || !setGun) return false;
    setGun(inv, id, true);   // DEV224: the gun index is the weapon id (index 0 left the weapon unavailable once it was not in the hand)
    if (getAmmo && setAmmo) { setAmmo(inv, getAmmo(inv) + 12); pk_known1453(inv, getAmmo(inv)); }
    g_granted[key] = true;   // DEV223
    LOG("MPVR_DROP_CATCH_0910: %s given to Max (weapon id %d)", kKeyLabel[key], id);
    return true;
}
bool holster_revoke(int key) {   // DEV452: the game gave Max a weapon the loadout did not have (a story scene, the level start): taken away
    const uint8_t* player = player_now(); if (!player || key <= 0 || key >= HOLSTER_KEY_COUNT || key_melee(key) || !owned(player, key)) return false;
    static auto accessInv = (void* (*)(void*, int))dlsym(g_lib, "_ZN15X_WeaponArsenal21accessWeaponInventoryEi");
    static auto setGun = (void (*)(void*, int, bool))dlsym(g_lib, "_ZN17X_WeaponInventory15setGunAvailableEib");
    void* ar = G.arsenalOf ? G.arsenalOf((void*)player) : nullptr; if (!ar || !accessInv || !setGun) return false;
    const int ids[2] = {grant_id(key), key == K_BERETTA ? G.berettaDual : key == K_INGRAM ? G.ingramDual : -1};
    for (int id : ids) if (id >= 0) { void* inv = accessInv(ar, id); if (inv) setGun(inv, id, false); }
    g_granted[key] = false; LOG("MPVR_KEEP_LOADOUT_DEV452: %s taken away (not in the loadout)", kKeyLabel[key]); return true;
}
void holster_barrel_hold(int h, int key) { g_barrelHoldHand = h; g_barrelHoldKey = key; }   // DEV658
bool holster_take_ground(int h, int key, bool spare) {
    if (!holster_hand_free(h) || key <= 0 || key >= HOLSTER_KEY_COUNT) return false;
    const int other = g_hold[1 - h];
    if (other == key && (key == K_BERETTA || key == K_BERETTA2 || key == K_INGRAM || key == K_INGRAM2))   // the same weapon in the other hand: the pair
        key = key == K_BERETTA ? K_BERETTA2 : key == K_BERETTA2 ? K_BERETTA : key == K_INGRAM ? K_INGRAM2 : K_INGRAM;
    if (!spare && other == key && sp_in_hand(1 - h) < 0 && sp_free_for(key) >= 0) spare = true;   // DEV277: the same kind in the other hand: this one is a spare of its own (it was refused and lost)
    const int spi = spare ? sp_free_for(key) : -1; if (spare && spi < 0) spare = false;   // DEV267: a spare needs a free place (two: a third and a fourth pistol)
    if (spare) { g_sp[spi].key = key; g_sp[spi].hand = h; g_sp[spi].slot = -1; LOG("MPVR_SPARE_0910: hand %d has a second %s of its own", h, kKeyLabel[key]); if (key == K_BERETTA || key == K_BERETTA2) LOG("MPVR_BERETTA_DEV267: Berettas now: pair %d + spares %d (spare 0: key %d hand %d slot %d, spare 1: key %d hand %d slot %d)", pair_count(K_BERETTA), beretta_spares(), g_sp[0].key, g_sp[0].hand, g_sp[0].slot, g_sp[1].key, g_sp[1].hand, g_sp[1].slot); }
    else if (other == key && sp_in_hand(1 - h) < 0) {
        host_haptic(20); LOG("MPVR_GROUND_GUN_0910: %s is already in the other hand: its ammo only", kKeyLabel[other]); return false;
    }
    if (other == key && !second_weapon_available()) { if (spi >= 0) g_sp[spi] = Spare(); host_haptic(20); LOG("MPVR_SPARE_0910: no second weapon set here: its ammo only"); return false; }
    const bool pairUp = other && key_pair(other, key);   // as a draw from a holster: a pair, or two different weapons (the second weapon)
    const bool mixed = other && !pairUp && ((key_firearm(other) && key_firearm(key)) || (other == K_PIPE && key_firearm(key)) || (key == K_PIPE && key_firearm(other))) && second_weapon_available();
    if (other == key) LOG("MPVR_GROUND_GUN_0910: a second %s: in the second weapon set (its own clip, the same ammo)", kKeyLabel[key]);
    if (other && !pairUp && !mixed) { g_hold[1 - h] = K_EMPTY; LOG("MPVR_GROUND_GUN_0910: %s back to its holster (one weapon at a time here)", kKeyLabel[other < HOLSTER_KEY_COUNT ? other : 0]); }
    g_hold[h] = key;
    if (!mixed || (other == K_PIPE && key_firearm(key))) g_prim = h;
    g_stow = false; g_releaseFrames[h] = 0; g_usedPress[h] = true;
    host_haptic(30);
    holster_sound(true, key, h);
    LOG("MPVR_GROUND_GUN_0910: hand %d took %s from the ground", h, kKeyLabel[key]);
    return true;
}
static HolsterVert g_glass[80000]; static int g_glassN;   // DEV235: the level editor's see-through props (material 4), rebuilt every frame
bool holster_glass_vertex(const HolsterVert& v) { if (g_glassN >= (int)(sizeof g_glass / sizeof *g_glass)) return false; g_glass[g_glassN++] = v; return true; }
const HolsterVert* holster_glass_mesh(int* count) { *count = g_active ? g_glassN : 0; return g_glass; }
void holster_ground_begin() { g_glassN = 0; if (g_groundBase < 0) g_groundBase = g_meshN; else g_meshN = g_groundBase; if (g_remFrBase < 0) g_remFrBase = g_remNFr; else g_remNFr = g_remFrBase; }   // DEV366
void holster_ground_model(const float p[3], const float barrel[3], int key) {   // lying on its side, the barrel along `barrel` (horizontal)
    V b = {barrel[0], 0.f, barrel[2]};
    const float l = vlen(b);
    if (l < 1e-4f) return;
    b = vmul(b, 1.f / l);
    const V X = {0.f, 1.f, 0.f}, Z = vmul(b, -1.f), Y = vcross(Z, X);
    emit_model(Holster{{p[0], p[1] + 0.02f, p[2]}, X, Y, Z, {0.f, 0.f, 0.f, 1.f}}, key);
}

// DEV210: a weapon Max can only take as ammo (he already holds it and the second slot is used, or it cannot be a spare) is drawn as an ammo crate.
bool holster_pick_is_ammo(int key);
bool holster_extra_pair(int key) { return (key == K_BERETTA || key == K_BERETTA2 || key == K_INGRAM || key == K_INGRAM2) && holster_pick_is_ammo(key); }   // DEV225: a Beretta / Ingram beyond the pair Max already has
void holster_ammo_mesh(const float p[3], const float Zin[3], float below, int key) {   // DEV225: the game's own ammo box (ammo_beretta / ammo_ingram, AmmoBoxes.jpg), standing, heading from Z (tracking space)
    const holster_models::Model& m = (key == K_INGRAM || key == K_INGRAM2) ? holster_models::kAmmoIngram : holster_models::kAmmoBeretta;
    if (m.count <= 0 || g_meshN + 2 * m.count > (int)(sizeof g_mesh / sizeof *g_mesh)) return;
    V z = {Zin[0], 0.f, Zin[2]}; const float l = vlen(z);
    z = l < 1e-4f ? V{0.f, 0.f, 1.f} : vmul(z, 1.f / l);
    const V y = {0.f, 1.f, 0.f}, x = vcross(y, z);
    for (int i = 0; i < m.count; i++) {
        const holster_models::Vert& s = holster_models::kVerts[m.first + i];
        const V q = vadd(V{p[0], p[1] - below, p[2]}, vadd(vadd(vmul(x, s.p[0]), vmul(y, s.p[1])), vmul(z, s.p[2])));
        const V n = vadd(vadd(vmul(x, s.n[0]), vmul(y, s.n[1])), vmul(z, s.n[2]));
        const float* slot = holster_models::kSlot[s.slot];
        g_mesh[g_meshN++] = {{q.x, q.y, q.z}, {n.x, n.y, n.z}, {slot[0], slot[1], slot[2]}, 5.f, {s.uv[0], s.uv[1]}};
    }
    const int b0 = g_meshN - m.count;   // both sides, as the weapon models
    for (int i = 0; i + 2 < m.count; i += 3) {
        HolsterVert t[3] = {g_mesh[b0 + i], g_mesh[b0 + i + 2], g_mesh[b0 + i + 1]};
        for (HolsterVert& q : t) for (float& v : q.n) v = -v;
        for (int j = 0; j < 3; j++) g_mesh[g_meshN + i + j] = t[j];
    }
    g_meshN += m.count;
}
// DEV248: painkillers (1), a grenade (2) and a Molotov (3) as real 3D models (origin at the model centre, metres, axes X Y Z in tracking space), both sides, lit flat.
void holster_small_model(int kind, const float p[3], const float X[3], const float Y[3], const float Z[3]) {
    { static bool logged; if (!logged) { logged = true; LOG("MPVR_PK_SOLID_DEV327: painkiller models opaque and unlit"); } }
    auto T = [&](const float* l, float* o) { for (int k = 0; k < 3; k++) o[k] = p[k] + X[k] * l[0] + Y[k] * l[1] + Z[k] * l[2]; };
    auto tri = [&](const float* a, const float* b, const float* c, const float* col) {
        if (g_meshN + 6 > (int)(sizeof g_mesh / sizeof *g_mesh)) return;
        float n[3] = {(b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1]), (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]), (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])};
        const float l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) + 1e-12f; for (float& v : n) v /= l;
        const float* B = b; const float* C = c;
        if (n[0] * (a[0] + b[0] + c[0]) + n[1] * (a[1] + b[1] + c[1]) + n[2] * (a[2] + b[2] + c[2]) < 0.f) { for (float& v : n) v = -v; B = c; C = b; }   // outwards from the model centre
        float nt[3]; for (int k = 0; k < 3; k++) nt[k] = X[k] * n[0] + Y[k] * n[1] + Z[k] * n[2];
        const float* L[3] = {a, B, C}; float P3[3][3]; for (int i = 0; i < 3; i++) T(L[i], P3[i]);
        for (int s = 0; s < 2; s++) for (int i = 0; i < 3; i++) {
            const int j = s ? 2 - i : i; HolsterVert v;
            for (int k = 0; k < 3; k++) { v.p[k] = P3[j][k]; v.n[k] = s ? -nt[k] : nt[k]; v.c[k] = col[k]; }
            v.material = kind == 1 ? 0.f : 2.f; v.uv[0] = v.uv[1] = 0.f; g_mesh[g_meshN++] = v;   // DEV327: painkillers unlit
        }
    };
    auto ring = [&](int n, float r0, float y0, float r1, float y1, const float* col, float ph = 0.f) {
        for (int i = 0; i < n; i++) {
            const float a0 = 6.2831853f * i / n + ph, a1 = 6.2831853f * (i + 1) / n + ph;
            const float A[3] = {r0 * cosf(a0), y0, r0 * sinf(a0)}, B[3] = {r0 * cosf(a1), y0, r0 * sinf(a1)}, C[3] = {r1 * cosf(a1), y1, r1 * sinf(a1)}, D[3] = {r1 * cosf(a0), y1, r1 * sinf(a0)};
            tri(A, B, C, col); tri(A, C, D, col);
        }
    };
    auto disk = [&](int n, float r, float y, const float* col) {
        const float O[3] = {0.f, y, 0.f};
        for (int i = 0; i < n; i++) { const float a0 = 6.2831853f * i / n, a1 = 6.2831853f * (i + 1) / n; const float A[3] = {r * cosf(a0), y, r * sinf(a0)}, B[3] = {r * cosf(a1), y, r * sinf(a1)}; tri(O, A, B, col); }
    };
    auto box = [&](float x0, float x1, float y0, float y1, float z0, float z1, const float* col) {
        const float P[8][3] = {{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}};
        static const int F[6][4] = {{0,3,2,1},{4,5,6,7},{0,1,5,4},{3,7,6,2},{0,4,7,3},{1,2,6,5}};
        for (auto& f : F) { tri(P[f[0]], P[f[1]], P[f[2]], col); tri(P[f[0]], P[f[2]], P[f[3]], col); }
    };
    if (kind == 1) {   // painkillers: amber bottle, cream label with a red stripe, white cap (9 cm)
        static const float amber[3] = {0.55f, 0.24f, 0.05f}, label[3] = {0.82f, 0.78f, 0.66f}, stripe[3] = {0.60f, 0.06f, 0.04f}, cap[3] = {0.86f, 0.86f, 0.82f};
        disk(14, 0.021f, -0.045f, amber); ring(14, 0.021f, -0.045f, 0.021f, -0.029f, amber); ring(14, 0.0213f, -0.029f, 0.0213f, -0.015f, label);
        ring(14, 0.0213f, -0.015f, 0.0213f, -0.007f, stripe); ring(14, 0.0213f, -0.007f, 0.0213f, 0.013f, label);
        ring(14, 0.021f, 0.013f, 0.021f, 0.023f, amber); ring(14, 0.023f, 0.023f, 0.023f, 0.045f, cap); disk(14, 0.023f, 0.045f, cap);
    } else if (kind == 2) {   // grenade: olive body in segmented bands, neck, fuse head, spoon and pin (10 cm)
        static const float olA[3] = {0.22f, 0.26f, 0.11f}, olB[3] = {0.17f, 0.20f, 0.08f}, steel[3] = {0.45f, 0.45f, 0.43f}, dark[3] = {0.10f, 0.10f, 0.09f};
        static const float ys[7] = {-0.040f, -0.030f, -0.015f, 0.0f, 0.015f, 0.030f, 0.040f}, rs[7] = {0.018f, 0.028f, 0.034f, 0.036f, 0.034f, 0.028f, 0.020f};
        disk(12, rs[0], ys[0], dark);
        for (int i = 0; i < 6; i++) ring(12, rs[i], ys[i], rs[i + 1], ys[i + 1], (i & 1) ? olB : olA, (i & 1) ? 0.26f : 0.f);
        ring(12, 0.020f, 0.040f, 0.012f, 0.050f, steel); ring(12, 0.012f, 0.050f, 0.012f, 0.058f, dark); disk(12, 0.012f, 0.058f, dark);
        box(0.030f, 0.035f, -0.040f, 0.055f, -0.007f, 0.007f, steel);   // the spoon, along the body
        box(0.0f, 0.030f, 0.050f, 0.056f, -0.003f, 0.003f, steel);      // its hook over the fuse head
        box(-0.004f, 0.004f, 0.046f, 0.062f, 0.014f, 0.018f, steel);    // the pin
    } else if (kind == 3) {   // Molotov: dark green bottle, a rag in the neck (28 cm)
        static const float glass[3] = {0.10f, 0.26f, 0.12f}, rag[3] = {0.80f, 0.76f, 0.62f}, tip[3] = {0.45f, 0.30f, 0.12f};
        disk(14, 0.034f, -0.14f, glass); ring(14, 0.034f, -0.14f, 0.034f, -0.02f, glass); ring(14, 0.034f, -0.02f, 0.013f, 0.04f, glass);
        ring(10, 0.013f, 0.04f, 0.013f, 0.095f, glass); ring(10, 0.016f, 0.095f, 0.016f, 0.102f, glass);
        ring(8, 0.010f, 0.080f, 0.010f, 0.135f, rag); ring(8, 0.010f, 0.135f, 0.006f, 0.148f, tip); disk(8, 0.006f, 0.148f, tip);
    }
}
void holster_marker(const float p[3], bool red) {   // DEV213: a small cross (tracking space)
    const Holster f{{p[0], p[1], p[2]}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, {0.f, 0.f, 0.f, 1.f}};
    static const V kR = {0.9f, 0.1f, 0.1f}, kG = {0.1f, 0.9f, 0.2f}; const V c = red ? kR : kG;
    emit_box(f, Box{{0.f, 0.f, 0.f}, {0.05f, 0.002f, 0.05f}, c, 2.f}); emit_box(f, Box{{0.f, 0.f, 0.f}, {0.002f, 0.04f, 0.002f}, c, 2.f});
}
bool holster_pick_is_ammo(int key) {
    const uint8_t* player = player_now();
    if (key <= 0 || key >= HOLSTER_KEY_COUNT || !player || !owned(player, key)) return false;
    if (key == K_BERETTA || key == K_BERETTA2) return false;   // DEV267: a third and a fourth Beretta are real spare pistols, a fifth stays in the world: a pistol is never ammo
    if (key == K_INGRAM || key == K_INGRAM2) return false;   // DEV277: a third..sixth Ingram is a real spare, a seventh stays in the world
    if (!(holster_spare_kind(key) && holster_can_take(key))) return true;
    return false;   // DEV268: the real weapon that lies in the world while its spare is in a hand is taken as a weapon, never made ammo
}
void holster_ammo_model(const float p[3], const float X[3], const float Y[3], const float Z[3], float below) {
    const float det = X[0] * (Y[1] * Z[2] - Y[2] * Z[1]) - X[1] * (Y[0] * Z[2] - Y[2] * Z[0]) + X[2] * (Y[0] * Z[1] - Y[1] * Z[0]);
    const float sx = det < 0.f ? -1.f : 1.f;
    const Holster f{{p[0], p[1], p[2]}, {sx * X[0], sx * X[1], sx * X[2]}, {Y[0], Y[1], Y[2]}, {Z[0], Z[1], Z[2]}, {0.f, 0.f, 0.f, 1.f}};
    static const V kOlive = {0.20f, 0.24f, 0.10f}, kBrass = {0.62f, 0.46f, 0.12f}, kLabel = {0.85f, 0.80f, 0.55f};
    const float y = -below;   // the crate stands where the weapon's lowest point was
    emit_box(f, Box{{0.f, y + 0.030f, 0.f}, {0.060f, 0.030f, 0.040f}, kOlive, 2.f});
    emit_box(f, Box{{0.f, y + 0.062f, 0.f}, {0.062f, 0.004f, 0.042f}, kBrass, 2.f});
    emit_box(f, Box{{0.f, y + 0.030f, 0.0405f}, {0.036f, 0.016f, 0.002f}, kLabel, 2.f});
    emit_box(f, Box{{0.f, y + 0.030f, -0.0405f}, {0.036f, 0.016f, 0.002f}, kLabel, 2.f});
    emit_box(f, Box{{-0.0605f, y + 0.030f, 0.f}, {0.002f, 0.020f, 0.030f}, kBrass, 2.f});
    emit_box(f, Box{{0.0605f, y + 0.030f, 0.f}, {0.002f, 0.020f, 0.030f}, kBrass, 2.f});
}
// MPVR_THROW_WORLD_0910: a thrown weapon's model where it is (tracking space, full axes)
void holster_world_model(const float p[3], const float X[3], const float Y[3], const float Z[3], int key) {
    // a pose from the game world can come mirrored (the world is mirrored against tracking): its triangles would face inwards and the
    // renderer would drop their outsides; X turned the other way keeps the faces outwards (a gun is almost the same seen from either side)
    const float det = X[0] * (Y[1] * Z[2] - Y[2] * Z[1]) - X[1] * (Y[0] * Z[2] - Y[2] * Z[0]) + X[2] * (Y[0] * Z[1] - Y[1] * Z[0]);
    const float sx = det < 0.f ? -1.f : 1.f;
    emit_model(Holster{{p[0], p[1], p[2]}, {sx * X[0], sx * X[1], sx * X[2]}, {Y[0], Y[1], Y[2]}, {Z[0], Z[1], Z[2]}, {0.f, 0.f, 0.f, 1.f}}, key);
}

// MPVR_HAND_WALL_0910: how far in front of the controller the hand reaches: the barrel of the weapon in it (its model), else the fingers
float holster_hand_reach(int h) {
    const int k = h >= 0 && h < 2 ? g_hold[h] : K_EMPTY;
    if (k <= 0 || k >= HOLSTER_KEY_COUNT || holster_models::kModel[k].count <= 0) return 0.05f;   // the fingers
    static float reach[HOLSTER_KEY_COUNT];
    if (reach[k] <= 0.f) {   // the model's barrel end: its lowest Z (holster frame: barrel towards -Z, origin at the grip)
        float mz = 0.f; const holster_models::Model& m = holster_models::kModel[k];
        for (int i = 0; i < m.count; i++) mz = fminf(mz, holster_models::kVerts[m.first + i].p[2]);
        reach[k] = fminf(0.8f, fmaxf(0.08f, -mz));
        LOG("MPVR_HAND_WALL_0910: %s reaches %.2f m in front of the hand", kKeyLabel[k], reach[k]);
    }
    return reach[k] * 0.75f;   // the grip sits a little in front of the controller: the muzzle comes right up to the wall
}

int mpvr_discman_hand() { return g_dmHand >= 0 ? g_dmHand : g_dmMenuActive ? g_dmMenuState.hand : -1; }   // DEV553: the hand holding the Discman (-1 none)

void holster_pocket_add(int key, int d) { if (g_classic936) return;   /* DEV936 */ const int p = holster_pocket_get(key); if (p >= 0) { pocket_set916(key, p + d); LOG("MPVR_WEAPON_ROUNDS_DEV918: %s pocket %d -> %d (the made-up 12 taken back)", kKeyLabel[key], p, p + d < 0 ? 0 : p + d); } }   // DEV918

void holster_rounds_add(int key, int n) { if (key > 0 && key < HOLSTER_KEY_COUNT && n > 0) { g_rounds916[key] += n; LOG("MPVR_WEAPON_ROUNDS_DEV921: %s: %d rounds kept in the weapon (now %d), Max's clip stays", kKeyLabel[key], n, g_rounds916[key]); } }   /* DEV921 */
void holster_pocket_back925(int key, int n) { const int p = holster_pocket_get(key); if (p >= 0 && n > 0) { pocket_set916(key, p + n); LOG("MPVR_PIECE_ROUNDS_DEV925: %s: the %d in the game's clip back into the pocket (%d -> %d), the enemy's clip goes in", kKeyLabel[key], n, p, p + n); } }   /* DEV925 */
static bool case_own1307(const uint8_t* player, int key) {   /* MPVR_CASE_OWN_DEV1307: a weapon in the case is Max's (a story scene may have taken it) */
    if (!player || key <= 0 || key >= HOLSTER_KEY_COUNT) return false; if (owned(player, key)) return true; bool holster_grant(int key); int gun_mag_pocket(int key, int delta);
    if (holster_grant(key)) { const int n = gun_mag_pocket(key, -12); LOG("MPVR_CASE_OWN_DEV1307: %s lies in the case but the game took it: given back to Max (the grant's rounds taken off: %d)", kKeyLabel[key], n); }
    return owned(player, key); }
bool g_caseTook1269[2];   /* MPVR_CASE_TAKE_1269: the take really happened (armory.h) */
bool holster_case_take(int h, int key) {   /* MPVR_CASE_ARSENAL_DEV1291: a weapon out of the El Mariachi case into the hand (as a caught one) */
    const int pv = h >= 0 && h < 2 ? g_casePendV1305[h] : -1; if (h >= 0 && h < 2) g_casePendV1305[h] = -1;   /* MPVR_CASE_VAR_DEV1305 */
    const uint8_t* player = player_now(); if (h >= 0 && h < 2) g_caseTook1269[h] = false;
    if (!player || h < 0 || h > 1 || g_hold[h] || key <= 0 || key >= HOLSTER_KEY_COUNT || !case_own1307(player, key)) { LOG("MPVR_CASE_TAKE_1269: why: hand %d key %d: %s", h, key, !player ? "no player" : h < 0 || h > 1 ? "bad hand" : g_hold[h] ? "the hand holds a weapon" : key <= 0 || key >= HOLSTER_KEY_COUNT ? "bad key" : "the game does not give Max this weapon"); return false; }   /* DEV1307 */
    g_caseTook1269[h] = true;
    g_caseTakeV1305[h] = pv; g_hold[h] = key; g_prim = h; g_stow = false; g_usedPress[h] = true; g_releaseFrames[h] = 0; holster_sound(true, key, h); LOG("%s: hand %d took %s out of the case", kMarker, h, kKeyLabel[key]); return true; }
void holster_case_hold(int h, int key) {   /* MPVR_CASE_GAMEFIRE_DEV1292: the hand holding the El Mariachi case holds its front weapon for the game (0: lets it go quietly) */
    if (h < 0 || h > 1) return; static int mine[2]; const uint8_t* player = player_now();
    const int pv = g_casePendV1305[h]; g_casePendV1305[h] = -1;   /* MPVR_CASE_VAR_DEV1305 */
    if (!key) { if (mine[h] && g_hold[h] == mine[h]) { g_casePut1305[h] = true; g_hold[h] = K_EMPTY; if (h == g_prim && g_hold[1 - h]) g_prim = 1 - h; g_releaseFrames[h] = 0; } mine[h] = 0; return; }
    if (!player || key <= 0 || key >= HOLSTER_KEY_COUNT || !case_own1307(player, key)) { static double t1305;   /* DEV1307 */ if (now_s() - t1305 > 2.0) { t1305 = now_s(); LOG("MPVR_CASE_KEEP_DEV1305: hand %d: %s is not Max's: the case cannot fire it", h, key > 0 && key < HOLSTER_KEY_COUNT ? kKeyLabel[key] : "?"); } return; } if (g_hold[h] == key) { mine[h] = key; return; } if (g_hold[h]) { static double t2; if (now_s() - t2 > 2.0) { t2 = now_s(); LOG("MPVR_CASE_KEEP_DEV1305: hand %d holds %s: the case cannot give it %s", h, kKeyLabel[g_hold[h]], kKeyLabel[key]); } return; }
    { void gun_mag_own1296(int id); gun_mag_own1296(grant_id(key)); }   /* MPVR_CASE_TRIGGER_DEV1296 */
    g_caseTakeV1305[h] = pv; g_hold[h] = key; mine[h] = key; g_prim = h; g_stow = false; g_usedPress[h] = true; g_releaseFrames[h] = 0; LOG("%s: hand %d holds %s in the case (it fires from the case)", kMarker, h, kKeyLabel[key]); }

void hsnd_slomo1509(int ev) {   /* MPVR_SLOMO_MENU_DEV1509: 0 down, 1 held, 2 let go (armory.h am_house_slow, the house only) */
    using namespace hsnd; static int hv = -1; const float g = 0.85f;
    if (ev == 0) { const int a = play_fix(SLOSTART, g); hv = play_fix(SLOHEART, g); LOG("MPVR_SLOMO_MENU_DEV1509: start sound %s, heartbeat %s", a >= 0 ? "playing" : has(SLOSTART) ? "no voice" : "NOT MADE", hv >= 0 ? "playing" : has(SLOHEART) ? "no voice" : "NOT MADE"); }
    else if (ev == 1) { if (has(SLOHEART) && (hv < 0 || g_voice[hv].state.load() == 0 || g_voice[hv].data != g_pcm[SLOHEART].data())) hv = play_fix(SLOHEART, g); }
    else { if (hv >= 0 && has(SLOHEART) && g_voice[hv].data == g_pcm[SLOHEART].data()) g_voice[hv].pos = g_voice[hv].len; hv = -1; play_fix(SLOEND, g); } }

extern "C" void mpvr_step1510(int side) {   /* MPVR_MAXWALK_DEV1510: the game's footstep in the menu */
    using namespace hsnd; const int c = side ? STEPR : STEPL; if (has(c)) play(c, 0.45f, 0.45f); else { static int said; if (said++ < 3) LOG("MPVR_MAXWALK_DEV1510: footstep %d not made from the game yet", side); } }

extern float g_sndNew1521;
bool armory_msb_hand(int h);
bool pump_snd1197(int ev, int hand, int msb) {   /* MPVR_PUMP_SND_1197: 0 back, 1 forward, 2 a whole cycle; msb -1 = ask the hand; false = the old sound has to play */
    if (g_sndNew1521 < 0.5f || hand < 0 || hand > 1 || ev < 0 || ev > 2) return false; hsnd::prepare(); static int k[2]; const bool m = msb >= 0 ? msb != 0 : armory_msb_hand(hand);
    if (ev != 1) k[hand] = (k[hand] + 1 + ((int)(now_s() * 1000.0) & 1)) % 3;   /* never the same twice in a row; the forward stroke belongs to its back stroke */
    const int c = ev == 2 ? hsnd::PMC1197 + k[hand] : (ev ? hsnd::PMF1197 : hsnd::PMB1197) + (m ? 3 : 0) + k[hand]; const bool ok = hsnd::ready() && hsnd::has(c); if (ok) holster_enhanced_sound(c, hand);
    static double t[3]; if (now_s() - t[ev] > 1.0) { t[ev] = now_s(); LOG("MPVR_PUMP_SND_1197: hand %d, the %s: %s, take %d, time x%.2f: %s", hand, m ? "Mossberg" : "Remington", ev == 0 ? "forend back" : ev == 1 ? "forend forward" : "racked by itself", k[hand] + 1, g_vrTimeMul, ok ? "played" : "NOT READY: the old one"); } return ok; }
bool holster_new1521(int ev, int hand) {   /* MPVR_NEW_SOUNDS_DEV1521: 0 shell, 1 last shell, 2 pistol mag out, 3 pistol mag in, 4 pistol slide, 5 Uzi out, 6 Uzi in, 7 Uzi rack, 8 revolver shut, 9 revolver cock */
    if (ev == 13) { if (g_sndNew1521 < 0.5f) return false; hsnd::prepare(); static int L = -1; int i = (int)(now_s() * 1000.0) % 8; if (i == L) i = (i + 1) % 8; const bool ok = hsnd::ready() && hsnd::has(hsnd::HGF1567 + i); if (ok) { L = i; holster_enhanced_sound(hsnd::HGF1567 + i, hand); }   /* MPVR_HANDGUN_SND_DEV1567: 13 the pistol slide forward */
        static double t; if (now_s() - t > 1.0) { t = now_s(); LOG("MPVR_HANDGUN_SND_DEV1567: hand %d: slide forward %d of 8%s", hand, i + 1, ok ? "" : ": NOT READY"); } return ok; }
    if (ev < 0 || ev > 12 || g_sndNew1521 < 0.5f) return false; static const int kC[13] = {hsnd::NSHELL, hsnd::NSHLAST, hsnd::NPOUT, hsnd::NPIN, hsnd::NPSLIDE, hsnd::NUOUT, hsnd::NUIN, hsnd::NURACK, hsnd::NRCLOSE, hsnd::NRCOCK, hsnd::NROPEN, hsnd::NSOPEN, hsnd::NSCLOSE};   /* MPVR_NEW_SOUNDS_DEV1522: 10 revolver open, 11 break-action open, 12 shut */
    static const char* const kN[13] = {"shell in", "the last shell in", "pistol magazine out", "pistol magazine in", "pistol slide", "Uzi magazine out", "Uzi magazine in", "Uzi charging handle", "revolver cylinder shut", "revolver hammer cocked", "revolver cylinder opened", "sawed-off / double-barrel broken open", "sawed-off / double-barrel shut"};
    if (ev == 2 || ev == 3 || ev == 4) { hsnd::prepare(); const int b = ev == 2 ? hsnd::HGO1567 : ev == 3 ? hsnd::HGI1567 : hsnd::HGB1567, n = ev == 2 ? 2 : ev == 3 ? 3 : 5; static int last[3] = {-1, -1, -1}; int& L = last[ev - 2];
        int i = (int)(now_s() * 1000.0) % n; if (n > 1 && i == L) i = (i + 1) % n; if (hsnd::ready() && hsnd::has(b + i)) { L = i; holster_enhanced_sound(b + i, hand); static double t1567[3]; if (now_s() - t1567[ev - 2] > 1.0) { t1567[ev - 2] = now_s(); LOG("MPVR_HANDGUN_SND_DEV1567: hand %d: %s %d of %d (Handgun Pistol Slide Manipulation)", hand, ev == 2 ? "magazine out" : ev == 3 ? "magazine in" : "slide back", i + 1, n); } return true; } }
    hsnd::prepare(); const bool ok = hsnd::ready() && hsnd::has(kC[ev]); if (ok) holster_enhanced_sound(kC[ev], hand);
    static double tl[13]; const double t = now_s(); if (t - tl[ev] > 3.0) { tl[ev] = t; LOG("MPVR_NEW_SOUNDS_DEV1521: hand %d: %s: %s", hand, kN[ev], ok ? "the NEW sound" : "NOT READY: the old one"); } return ok; }

/* MPVR_SWORD_1210: NIGHTWALKER's spikes: a spring snap out, a metal ring back in, from the hand */
void sword1210_sound(bool out, int hand) { const int c = out ? hsnd::SWO1210 : hsnd::SWI1210; if (hsnd::ready() && hsnd::has(c)) holster_enhanced_sound(c, hand); else LOG("MPVR_SWORD_SPIKES_1210: no sound %d yet", c); }
