// DEV251 (phase C of the chapter books): FIREFIGHT ENCOUNTERS. Included in the middle of gun.cpp (uses ground_item_point, surf_room_id, vr_max_room, player_now, g_handWorld).
// An encounter belongs to a chapter (the mission list index) and has a recording START ZONE (a circle in a room) and a group of TAGGED ENEMIES. A tagged enemy is identified by where
// its character was first seen in the level (the spawn: room + position in metres, within 1 m): the same level always spawns it there. While playing:
//   the player enters the zone -> START; the tagged enemies (the ones seen so far) are all dead -> STOP; nothing else ends it (no other enemy counts); a level change (checkpoint,
//   death, new mission) -> CANCEL; a time limit (g_enMaxSec) -> STOP. The recording itself (phase D) hangs on these events (enc_event); here they are logged.
// Editor (DEV package, panel page ENCOUNTERS): X tags / untags the enemy the right hand points at, Y removes the last tag, left stick click saves; ZONE HERE puts the zone at
// the player; TEST START / TEST STOP run the same events by hand. Saved in <root>/mpvr_encounters.txt (versioned, atomic write + backup).
#include <vector>
#include "encounters_default.h"   // DEV274
#include <dirent.h>
#include <sys/stat.h>
void mission_reload_slot(int);   /* MPVR_DEATH_LOAD_DEV1506 */
extern bool g_fresh1357;   /* MPVR_FRESH_ALIVE_1357 */
bool chapvid_has(int chapter, int idx);   // game.cpp (chapvid.h)
void chapvid_event(int kind, int chapter, int idx);   // game.cpp (chapvid.h, DEV256): 0 start, 1 stop, 2 cancel
int gun_level_mission1057();   /* DEV1057: char_editor.h */
namespace mission_dev { int current_index(); }   // mission_dev.cpp: the mission started from the menu / a book (-1 none)
float g_enBook;   // DEV766
float g_encProf1000;   /* MPVR_ENC_PROFILE_1000: 0 AUTHOR (built in), 1 MINE (the player's) */ void options_save_now(); void menu_tree_dev_call();
float g_enActive, g_enSel = 1.f, g_enRadius = 8.f, g_enMaxSec = 120.f; bool g_enHide; float g_enFreeze = 1.f; float g_recFps = 30.f;   // DEV263: recording fps
namespace enc {
struct Tag { unsigned room; float p[3]; int id = -1; };   // DEV869: id = the added enemy (char editor), -1 by position
struct Enc { int chapter; int idx; bool zone; unsigned room; float z[3]; float radius; std::vector<Tag> tags; bool line = false; float ld[2] = {0.f, 0.f}, lw = 4.f; int book = 0; };   // DEV309: start line (forward ld, half width lw)
static std::vector<Enc> g_e; static bool g_loaded;
struct Ch { const void* p; unsigned room; float spawn[3]; bool dead; double deadT, still; float lp[3]; double posT; };   // DEV260: when it died, last position, since when it lies still   // spawn: metres in its own room
static Ch g_ch[160]; static int g_chN; static const void* g_lvPlayer;
static float g_side[64]; static bool g_sideOk[64]; static double g_noteT; static char g_note[80];   // DEV309: the side of each start line, the strip note
static int g_rec = -1; static double g_recT; static bool g_manual; static bool g_done[64]; static bool g_warn[64]; static bool g_firstKill;
#ifdef MPVR_RELEASE
static void path(char* b, size_t n, const char* sfx) { snprintf(b, n, "%s/mpvr_encounters_mine.txt%s", g_root, sfx); }   /* MPVR_ENC_PROFILE_1000: the player's own file only */
#else
static void path(char* b, size_t n, const char* sfx) { snprintf(b, n, "%s/mpvr_encounters.txt%s", g_root, sfx); }
#endif
static void load() {
    g_loaded = true; g_e.clear();
    char p[600]; path(p, sizeof p, ""); FILE* f = nullptr;
#ifdef MPVR_RELEASE
    if (g_encProf1000 > 0.5f) f = fopen(p, "r");   /* MPVR_ENC_PROFILE_1000: AUTHOR never reads a file: always the set of this APK */
    LOG("MPVR_ENC_PROFILE_1000: profile %s", g_encProf1000 > 0.5f ? (f ? "MINE (mpvr_encounters_mine.txt)" : "MINE (no file yet: the author's set)") : "AUTHOR (built in)");
    if (!f && g_encProf1000 > 0.5f) { path(p, sizeof p, ".bak"); f = fopen(p, "r"); }
    if (!f) { f = fmemopen((void*)kEncDefault, sizeof kEncDefault - 1, "r"); if (!f) return; }
#else
    f = fopen(p, "r");
#endif
    if (!f) { path(p, sizeof p, ".bak"); f = fopen(p, "r"); if (!f) { f = fmemopen((void*)kEncDefault, sizeof kEncDefault - 1, "r"); if (!f) return; LOG("MPVR_ENCOUNTER_DEV274: no saved encounters: the built-in set is used"); } }
    char line[256]; int ver = 0; if (fgets(line, sizeof line, f)) sscanf(line, "MPVR_ENCOUNTERS %d", &ver);
    if (ver != 1) { fclose(f); LOG("MPVR_ENCOUNTER_DEV251: unknown file version %d", ver); return; }
    while (fgets(line, sizeof line, f)) {
        int ch, idx; unsigned room; float a, b, c, r;
        if (sscanf(line, "E %d %d %u %f %f %f %f", &ch, &idx, &room, &a, &b, &c, &r) == 7) { Enc e; e.chapter = ch; e.idx = idx; e.zone = true; e.room = room; e.z[0] = a; e.z[1] = b; e.z[2] = c; e.radius = r; g_e.push_back(e); }
        else if (sscanf(line, "L %d %d %f %f %f", &ch, &idx, &a, &b, &c) == 5) { for (auto& e : g_e) if (e.chapter == ch && e.idx == idx) { e.line = true; e.ld[0] = a; e.ld[1] = b; e.lw = c; break; } }   // DEV309
        else if (int tid = -1, nt = sscanf(line, "T %d %d %u %f %f %f %d", &ch, &idx, &room, &a, &b, &c, &tid); nt >= 6) { for (auto& e : g_e) if (e.chapter == ch && e.idx == idx) { Tag t; t.id = nt == 7 ? tid : -1; t.room = room; t.p[0] = a; t.p[1] = b; t.p[2] = c; e.tags.push_back(t); break; } }
        else { int pl; if (sscanf(line, "B %d %d %d", &ch, &idx, &pl) == 3) for (auto& e : g_e) if (e.chapter == ch && e.idx == idx) { e.book = pl; break; } }   // DEV766
    }
    fclose(f); LOG("MPVR_ENCOUNTER_DEV251: %zu encounters loaded", g_e.size());
}
static void save() {
    char p[600], t[610], b[610]; path(p, sizeof p, ""); path(t, sizeof t, ".tmp"); path(b, sizeof b, ".bak");
    FILE* f = fopen(t, "w"); if (!f) { LOG("MPVR_ENCOUNTER_DEV251: cannot write %s", t); return; }
    fprintf(f, "MPVR_ENCOUNTERS 1\n");
    for (auto& e : g_e) { fprintf(f, "E %d %d %u %.3f %.3f %.3f %.2f\n", e.chapter, e.idx, e.room, e.z[0], e.z[1], e.z[2], e.radius); if (e.line) fprintf(f, "L %d %d %.4f %.4f %.2f\n", e.chapter, e.idx, e.ld[0], e.ld[1], e.lw); for (auto& tg : e.tags) if (tg.id >= 0) fprintf(f, "T %d %d %u %.3f %.3f %.3f %d\n", e.chapter, e.idx, tg.room, tg.p[0], tg.p[1], tg.p[2], tg.id); else fprintf(f, "T %d %d %u %.3f %.3f %.3f\n", e.chapter, e.idx, tg.room, tg.p[0], tg.p[1], tg.p[2]); if (e.book > 0) fprintf(f, "B %d %d %d\n", e.chapter, e.idx, e.book); }
    fflush(f); fclose(f); rename(p, b); rename(t, p);
    LOG("MPVR_ENCOUNTER_DEV251: saved %zu encounters", g_e.size());
#ifdef MPVR_RELEASE
    if (g_encProf1000 < 0.5f) { g_encProf1000 = 1.f; ::options_save_now(); LOG("MPVR_ENC_PROFILE_1000: the player's first save: profile MINE (a copy of the author's set + the change)"); }
#endif
}
static void level_check() {
    const void* pl = player_now();
    if (pl != g_lvPlayer) {   // a level (re)load: the characters are new
        if (g_rec >= 0) { if (!g_manual) LOG("MPVR_ENCOUNTER_DEV251: CANCEL (level change)"); chapvid_event(2, 0, 0); }
        memset(g_sideOk, 0, sizeof g_sideOk);   // DEV309
        g_lvPlayer = pl; g_chN = 0; g_rec = -1; memset(g_done, 0, sizeof g_done); memset(g_warn, 0, sizeof g_warn); g_firstKill = false;
    }
}
static const void* cbase(const void* ch) { return ch ? (const uint8_t*)ch + 0x34 : nullptr; }   // DEV252
static bool char_room_pos(const void* ch, unsigned* room, float p[3]) {
    static auto getRoom = (const void* (*)(const void*))dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    static auto getT = (const float* (*)(const void*))dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase12getTransformEv");
    const void* r = ch && getRoom ? getRoom(cbase(ch)) : nullptr; const float* t = ch && getT ? getT(cbase(ch)) : nullptr;
    if (!r || !t || !isfinite(t[9]) || !isfinite(t[10]) || !isfinite(t[11])) return false;
    const float s = g_worldScale > 1e-6f ? g_worldScale : 1.f;
    *room = surf_room_id(r); for (int k = 0; k < 3; k++) p[k] = t[9 + k] / s;
    return true;
}
struct Ad1208 { const void* ch; const void* room; float p[3]; double t; };   /* MPVR_AIM_DOT_1208: the living characters' feet, recorded in their own update */
static Ad1208 s_ad1208[96]; static int s_adN1208;
static void ad_seen1208(const void* ch) {
    static auto getRoom = (const void* (*)(const void*))dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase14getCurrentRoomEv");
    static auto getT = (const float* (*)(const void*))dlsym(g_lib, "_ZNK24X_LevelRuntimeObjectBase12getTransformEv");
    static auto hp = (float (*)(const void*))dlsym(g_lib, "_ZNK11X_Character19getNormalizedHealthEv");
    if (!getRoom || !getT) return; const void* r = getRoom(cbase(ch)); const float* t = getT(cbase(ch));
    if (!r || !t || !isfinite(t[9]) || !isfinite(t[10]) || !isfinite(t[11])) return;
    const bool alive = !hp || hp(ch) > 0.f; const double tn = now_s(); int k = -1;
    for (int i = 0; i < s_adN1208; i++) if (s_ad1208[i].ch == ch) { k = i; break; }
    if (k < 0) { for (int i = 0; i < s_adN1208; i++) if (tn - s_ad1208[i].t > 1.0) { k = i; break; } if (k < 0) { if (s_adN1208 >= 96) return; k = s_adN1208++; } }
    Ad1208& e = s_ad1208[k]; e.ch = ch; e.room = r; memcpy(e.p, t + 9, 12); e.t = alive ? tn : 0.0; }
static void char_seen(void* ch) {   // X_Character::update, every character every frame
    if (!ch || ch == (void*)player_now()) return;
    ad_seen1208(ch);   /* MPVR_AIM_DOT_1208 */
    level_check();
    for (int i = 0; i < g_chN; i++) if (g_ch[i].p == ch) {
        Ch& o = g_ch[i]; const double tn = now_s();
        if (tn - o.posT > 0.3) {   // DEV264: the same address, another character (a reloaded level): it stands far from where the old one was
            o.posT = tn; unsigned rm; float p[3];
            if (char_room_pos(ch, &rm, p) && rm == o.room) { const float d0 = p[0] - o.spawn[0], d1 = p[1] - o.spawn[1], d2 = p[2] - o.spawn[2]; static auto hp767 = (float (*)(const void*))dlsym(g_lib, "_ZNK11X_Character19getNormalizedHealthEv"); if (o.dead && d0 * d0 + d1 * d1 + d2 * d2 > 36.f && (!hp767 || hp767(ch) > 0.f)) { o.dead = false; o.deadT = 0; memcpy(o.spawn, p, 12); o.lp[0] = o.lp[1] = o.lp[2] = 1e9f; LOG("MPVR_ENCOUNTER_DEV264: a new character at an old address: entry renewed"); } }
        }
        return;
    }
    if (g_chN >= 160) return;
    Ch c; c.p = ch; c.dead = false; c.deadT = 0; c.still = 0; c.lp[0] = c.lp[1] = c.lp[2] = 1e9f; c.posT = now_s(); if (!char_room_pos(ch, &c.room, c.spawn)) return;
    g_ch[g_chN++] = c;
}
static void killed(void* ch) { for (int i = 0; i < g_chN; i++) if (g_ch[i].p == ch) { g_ch[i].dead = true; g_ch[i].deadT = now_s(); } }
static bool near_tag(const Ch& c, const Tag& t) { if (t.id >= 0) return ::gun_ce_id_of(c.p) == t.id; if (c.room != t.room) return false; const float d0 = c.spawn[0] - t.p[0], d1raw = c.spawn[1] - t.p[1], d1 = fabsf(d1raw) > 30.f ? 0.f : d1raw, d2 = c.spawn[2] - t.p[2]; return d0 * d0 + d1 * d1 + d2 * d2 < 1.f; }   // DEV767: out of the level, waiting
static bool tagged(const Enc& e, const Ch& c) { if (!c.dead && ::gun_ce_weapon_hidden(c.p)) return false;   // DEV869: a hidden waiting added enemy never holds a video
    for (auto& t : e.tags) if (near_tag(c, t)) return true; return false; }
static int chapter_now() { return mission_dev::current_index(); }
static int chapter_play() {   // DEV275: the chapter of the level being played, recognised by its tagged enemies; else the one chosen in the menu / a book
    { const int lm = gun_level_mission1057(); if (lm >= 0) return lm; }   /* DEV1057: the loaded level decides (Prologue and Chapter Two share enemies) */
    int best = -1, bestN = 0;
    for (const Enc& a : g_e) {
        bool seen = false; for (const Enc& b : g_e) { if (&b == &a) break; if (b.chapter == a.chapter) { seen = true; break; } } if (seen) continue;   // DEV288: a chapter is counted even when its first encounter has no tags
        int n = 0; for (int i = 0; i < g_chN; i++) for (const Enc& e : g_e) if (e.chapter == a.chapter && tagged(e, g_ch[i])) n++;   // every encounter that knows the enemy counts
        if (n > bestN) { bestN = n; best = a.chapter; }
    }
    static int told = -9; if (best >= 0 && best != told) { told = best; LOG("MPVR_ENCOUNTER_DEV275: this level is chapter %d (%d of its tagged enemies found)", best, bestN); }
    return best >= 0 ? best : chapter_now();
}
static Enc* cur() {   // the encounter being edited: the selected number of the current chapter
    const int ch = chapter_play();   /* DEV287 */ if (ch < 0) return nullptr; const int idx = (int)(g_enSel + 0.5f);
    for (auto& e : g_e) if (e.chapter == ch && e.idx == idx) return &e;
    return nullptr;
}
static Enc* cur_make() {
    if (Enc* e = cur()) return e;
    const int ch = chapter_play();   /* DEV287 */ if (ch < 0) return nullptr;
    Enc e; e.chapter = ch; e.idx = (int)(g_enSel + 0.5f); e.zone = false; e.room = 0; e.z[0] = e.z[1] = e.z[2] = 0.f; e.radius = g_enRadius; g_e.push_back(e); return &g_e.back();
}
static void event(const char* what, const Enc& e, const char* why) {
    LOG("MPVR_ENCOUNTER_DEV251: %s chapter %d encounter %d (%s, %zu tags)", what, e.chapter, e.idx, why, e.tags.size()); host_haptic(what[1] == 'T' ? 40 : 20);
    if (!strcmp(what, "START")) chapvid_event(0, e.chapter, e.idx); else if (!strcmp(what, "STOP")) chapvid_event(1, e.chapter, e.idx);   // DEV256: the recording
}
// the character the right hand points at (alive, not Max): nearest to the ray within 0.7 m of its chest
static float g_aimMin; static int g_aimNoPos;
static int g_stM, g_stA, g_stFar;   // DEV308: the running scene: marked, alive, alive but far away
static const Ch* aimed() {
    g_aimMin = 1e9f; g_aimNoPos = 0;
    if (!g_handWorldValid[1] || now_s() - g_handWorldT > 0.25) return nullptr;
    const float s = g_worldScale, *P = g_handWorld[1], *F = g_handWorldRot[1] + 6; const Ch* best = nullptr; float bd = 1.0f * s;   // DEV260: easier to point at
    for (int i = 0; i < g_chN; i++) {
        if (g_ch[i].dead) continue; float w[3]; if (!ground_item_point(cbase(g_ch[i].p), w)) { g_aimNoPos++; continue; } w[1] += 0.9f * s;
        const float q[3] = {w[0] - P[0], w[1] - P[1], w[2] - P[2]}, t = q[0] * F[0] + q[1] * F[1] + q[2] * F[2];
        if (t < 0.f || t > 40.f * s) continue;
        const float d2 = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] - t * t, d = d2 > 0.f ? sqrtf(d2) : 0.f;
        if (d < g_aimMin) g_aimMin = d;
        if (d < bd) { bd = d; best = &g_ch[i]; }
    }
    return best;
}
void death1262_now() {   /* MPVR_DEATH_AB_1262: dead Max: A / B / X / Y / a trigger loads the newest save; runs every frame (hk_gm_render) */
    if (!(g_isInGame && *g_isInGame)) return; const uint8_t* player = player_now(); if (!player) return; const double now = now_s();
    static auto pHealth = (float (*)(const void*))dlsym(g_lib, "_ZNK11X_Character19getNormalizedHealthEv"); const bool pdead = pHealth && pHealth(player) <= 0.01f;
    static double deadT = -1.0; static bool armed = false, sent = false; if (!pdead || ::g_fresh1357) { deadT = -1.0; armed = false; sent = false; return; }   /* MPVR_FRESH_ALIVE_1357 */
    if (deadT < 0.0) { deadT = now; LOG("MPVR_DEATH_AB_1262: Max died: A / B loads the last save"); }
    HostInput in{}; host_get_input(&in); const bool any = (in.buttons & ~0x10u) != 0 || in.axes[4] > 0.5f || in.axes[5] > 0.5f; if (!any) armed = true;
    { static double t1; if (now - t1 > 1.0) { t1 = now; LOG("MPVR_DEATH_AB_1262: dead %.1f s: buttons 0x%x, triggers %.2f %.2f, let go first %d, menu %d, sent %d", now - deadT, in.buttons, in.axes[4], in.axes[5], (int)armed, (int)(g_isInMenu && *g_isInMenu), (int)sent); } }
    if (sent || !armed || !any || now - deadT < 1.5) return; sent = true; int best = -1; time_t bt = 0; char dir[600]; snprintf(dir, sizeof dir, "%s/savegames", g_root);
    if (DIR* d = opendir(dir)) { while (dirent* e = readdir(d)) { int sl = -1; if (sscanf(e->d_name, "savegame%d", &sl) != 1 || !strstr(e->d_name, ".mps")) continue;
        char f[900]; snprintf(f, sizeof f, "%s/%s", dir, e->d_name); struct stat st; if (stat(f, &st) == 0 && (best < 0 || st.st_mtime > bt)) { best = sl; bt = st.st_mtime; } } closedir(d); }
    if (best >= 0) ::mission_reload_slot(best); LOG("MPVR_DEATH_AB_1262: button 0x%x %.1f s after death: %s slot %d", in.buttons, now - deadT, best >= 0 ? "LOAD" : "NO SAVE, nothing", best); }
static void frame(const CamSave& base) {
    if (::g_classic936) return;   /* MPVR_CLASSIC_SEPARATE_1350: the encounters are NIGHTMARE's */
    { static float lp = -1.f; if (lp != g_encProf1000) { if (lp >= 0.f) g_loaded = false; lp = g_encProf1000; } }   /* MPVR_ENC_PROFILE_1000: switched -> reload */
    if (!g_loaded) load();
    level_check();
    { static bool was; const bool on = g_enActive > 0.5f; if (on && !was) g_enHide = false; was = on; }   // DEV308: switched on in the VR menu: shown
    if (!(g_isInGame && *g_isInGame)) return;
    static double lastT; const double now = now_s(); const bool step = now - lastT > 0.05; if (step) lastT = now;
    const void* room = vr_max_room(); const uint8_t* player = player_now(); const float s = g_worldScale;
    if (step && room && player) {
        const float* pp = (const float*)(player + 0x34 + 0x7c); const unsigned key = surf_room_id(room); const int chap = chapter_play();   // DEV275
        static auto pHealth = (float (*)(const void*))dlsym(g_lib, "_ZNK11X_Character19getNormalizedHealthEv");
        const bool pdead = pHealth && pHealth(player) <= 0.01f;
        if (pdead) { if (g_rec >= 0) { LOG("MPVR_ENCOUNTER_DEV265: Max died: the recording is dropped"); g_rec = -1; g_manual = false; } chapvid_event(2, 0, 0); }   // DEV265
        {   /* MPVR_DEATH_LOAD_DEV1506: Max is dead -> any button loads the newest save */
            static double deadT = -1.0; static bool armed = false, sent = false;
            if (!pdead) { deadT = -1.0; armed = false; sent = false; }
            else {
                if (deadT < 0.0) { deadT = now; LOG("MPVR_DEATH_LOAD_DEV1506: Max died: any button loads the last save"); }
                HostInput in{}; host_get_input(&in);
                const bool any = (in.buttons & ~0x10u) != 0 || in.axes[4] > 0.5f || in.axes[5] > 0.5f;
                if (!any) armed = true;   /* the trigger held while dying does not count: let go first */
                { static double t1262; if (now - t1262 > 1.0) { t1262 = now; LOG("MPVR_DEATH_AB_1262: dead %.1f s: buttons 0x%x, triggers %.2f %.2f, let go first %d, the game in a menu (the death screen) %d, sent %d", now - deadT, in.buttons, in.axes[4], in.axes[5], (int)armed, (int)(g_isInMenu && *g_isInMenu), (int)sent); } }   /* MPVR_DEATH_AB_1262 */
                if (false) {   /* MPVR_DEATH_AB_1262: done by enc::death1262 (every frame, the death is a scene: this one is not called then) */
                    sent = true; int best = -1; time_t bt = 0; char dir[600]; snprintf(dir, sizeof dir, "%s/savegames", g_root);
                    if (DIR* d = opendir(dir)) { while (dirent* e = readdir(d)) { int sl = -1; if (sscanf(e->d_name, "savegame%d", &sl) != 1 || !strstr(e->d_name, ".mps")) continue;
                        char f[900]; snprintf(f, sizeof f, "%s/%s", dir, e->d_name); struct stat st; if (stat(f, &st) == 0 && (best < 0 || st.st_mtime > bt)) { best = sl; bt = st.st_mtime; } } closedir(d); }
                    if (best >= 0) ::mission_reload_slot(best);
                    LOG("MPVR_DEATH_LOAD_DEV1506: button 0x%x trig %.2f %.2f %.1f s after death: %s slot %d", in.buttons, in.axes[4], in.axes[5], now - deadT, best >= 0 ? "LOAD" : "NO SAVE, nothing", best);
                }
            }
        }
        {   // DEV262: every 5 s in a level: why a recording does or does not start
            static double dt0; if (now - dt0 > 5.0) { dt0 = now; int ne = 0, nt = 0, nm = 0, na = 0; for (auto& x : g_e) if (x.chapter == chap) { ne++; nt += (int)x.tags.size(); for (int k = 0; k < g_chN; k++) if (tagged(x, g_ch[k])) { nm++; if (!g_ch[k].dead) na++; } }
                LOG("MPVR_ENCOUNTER_DEV262: chapter %d: %d encounters, %d tags, marked enemies alive %d of %d found, rec %d, enemies seen %d", chap, ne, nt, na, nm, g_rec, g_chN); }
        }
        if (g_rec < 0 && chap >= 0) for (auto& w : g_e) if (w.chapter == chap && w.zone && w.tags.empty() && !g_warn[w.idx & 63]) { g_warn[w.idx & 63] = true; LOG("MPVR_ENCOUNTER_DEV251: chapter %d encounter %d has a zone but no tagged enemy: it never starts a recording (tag the enemies with X)", chap, w.idx); }   // DEV256
        if (g_rec < 0 && chap >= 0 && !g_manual && !pdead) {
            for (size_t i = 0; i < g_e.size(); i++) {
                const Enc& e = g_e[i]; if (e.chapter != chap || e.tags.empty() || g_done[e.idx & 63] || chapvid_has(e.chapter, e.idx)) continue;   // DEV263: delete the video in the book to record again
                bool go = false; const char* why = "player in the zone";
                if (e.line) {   // DEV309: the start line, crossed forward within its width
                    const int sk = e.idx & 63; bool cross = false;
                    if (e.room == key) {
                        const float dx = pp[0] - e.z[0] * s, dy = pp[1] - e.z[1] * s, dz = pp[2] - e.z[2] * s, side = dx * e.ld[0] + dz * e.ld[1], lat = fabsf(dx * e.ld[1] - dz * e.ld[0]);
                        if (lat < e.lw * s && fabsf(dy) < 6.f * s) { cross = g_sideOk[sk] && g_side[sk] < 0.f && side >= 0.f; g_side[sk] = side; g_sideOk[sk] = true; } else g_sideOk[sk] = false;
                    } else g_sideOk[sk] = false;
                    go = cross; why = "the start line was crossed";
                } else if (e.zone && e.room == key) { const float dx = pp[0] - e.z[0] * s, dy = pp[1] - e.z[1] * s, dz = pp[2] - e.z[2] * s; go = dx * dx + dz * dz < e.radius * e.radius * s * s && fabsf(dy) < 6.f * s; }
                if (!go && !e.line) for (int k = 0; k < g_chN && !go; k++) if (!g_ch[k].dead && tagged(e, g_ch[k])) {   // DEV260: no zone needed: a marked enemy is within 20 m
                    float w[3]; if (ground_item_point(cbase(g_ch[k].p), w)) { const float dx = w[0] - pp[0], dz = w[2] - pp[2]; if (dx * dx + dz * dz < e.radius * e.radius * s * s) { go = true; why = "a marked enemy is near"; } }
                }
                if (go) { int mm = 0, aa = 0; for (int k = 0; k < g_chN; k++) if (tagged(e, g_ch[k])) { mm++; if (!g_ch[k].dead) aa++; } if (mm > 0 && aa == 0) { g_done[e.idx & 63] = true; go = false; } }   // DEV295: its enemies are already dead
                if (go) { g_rec = (int)i; g_recT = now; g_firstKill = false; event("START", e, why); break; }
            }
        }
        if (g_rec >= 0 && g_rec < (int)g_e.size()) {
            const Enc& e = g_e[g_rec]; int matched = 0, alive = 0;
            for (int i = 0; i < g_chN; i++) if (tagged(e, g_ch[i])) { matched++; if (!g_ch[i].dead) alive++; }
            const bool timeout = now - g_recT > g_enMaxSec;
            bool settled = false; double lastDeath = 0, still = 1e30; float nearest = 1e30f; int aliveNear = 0;   // DEV260: the video ends when the last marked body has landed and lies still
            for (int i = 0; i < g_chN; i++) if (tagged(e, g_ch[i])) {
                Ch& c = g_ch[i]; float w[3]; if (!ground_item_point(cbase(c.p), w)) continue;
                if (!c.dead) { const float dx = w[0] - pp[0], dz = w[2] - pp[2], dd = sqrtf(dx * dx + dz * dz); nearest = fminf(nearest, dd); if (dd <= fmaxf(40.f, 2.f * e.radius) * s) aliveNear++; continue; }
                if (c.deadT > lastDeath) lastDeath = c.deadT;
                const float d0 = w[0] - c.lp[0], d1 = w[1] - c.lp[1], d2 = w[2] - c.lp[2];
                if (d0 * d0 + d1 * d1 + d2 * d2 > 0.0004f * s * s) { c.still = now; for (int k = 0; k < 3; k++) c.lp[k] = w[k]; }
                still = fmin(still, now - c.still);
            }
            g_stM = matched; g_stA = alive; g_stFar = alive - aliveNear;   // DEV308
            { static double t869; if (now - t869 > 5.0 && alive > 0) { t869 = now; for (int i = 0; i < g_chN; i++) if (!g_ch[i].dead && tagged(e, g_ch[i])) { float w[3]; const bool ok = ground_item_point(cbase(g_ch[i].p), w); const float dx = ok ? w[0] - pp[0] : 0.f, dz = ok ? w[2] - pp[2] : 0.f;
                LOG("MPVR_ENCOUNTER_DEV869: scene %d still alive: enemy id %d (added >= 0, original -1) %.1f m away, spawn %.2f %.2f %.2f room %u", e.idx, ::gun_ce_id_of(g_ch[i].p), ok ? sqrtf(dx * dx + dz * dz) / s : -1.f, g_ch[i].spawn[0], g_ch[i].spawn[1], g_ch[i].spawn[2], g_ch[i].room); } } }
            { static int told = -1; if (g_firstKill && alive > 0 && aliveNear == 0 && lastDeath > 0 && told != e.idx) { told = e.idx; LOG("MPVR_ENCOUNTER_DEV308: scene %d: %d marked enemies are far away, the video ends without them", e.idx, alive); } }
            if (matched > 0 && (alive == 0 || (g_firstKill && aliveNear == 0 && lastDeath > 0))) settled = (now - lastDeath > 2.0 && still > 0.8) || now - lastDeath > 8.0;
            if (matched == 0 && g_firstKill) { double any = 0; for (int i = 0; i < g_chN; i++) if (g_ch[i].dead && g_ch[i].deadT > any) any = g_ch[i].deadT; if (any > 0 && now - any > 6.0) { settled = true; LOG("MPVR_REC_UNMARKED_1234: scene %d without marked enemies: no kill for 6 s, the video ends", e.idx); } }   /* MPVR_REC_UNMARKED_1234 */
            if (!g_firstKill && !g_manual && matched > 0 && alive == 0) { LOG("MPVR_ENCOUNTER_DEV295: chapter %d encounter %d: its enemies died without a recorded kill, the recorder is freed", e.chapter, e.idx); chapvid_event(2, 0, 0); g_done[e.idx & 63] = true; g_rec = -1; }
            else if (!g_firstKill && !g_manual && alive > 0 && nearest > fmaxf(40.f, 2.f * e.radius) * s) { LOG("MPVR_ENCOUNTER_DEV251: chapter %d encounter %d left behind before the first kill, recording dropped", e.chapter, e.idx); chapvid_event(2, 0, 0); g_rec = -1; }
            else if (settled || timeout) { event("STOP", e, timeout ? "time limit" : "the last marked enemy lies still"); g_done[e.idx & 63] = true; g_rec = -1; g_manual = false; }
        }
    }
#ifdef MPVR_DEV_PACKAGE
    if (g_enActive > 0.5f && !g_enHide && !g_panelOpen) {
        if (player) {   // DEV264: the radius round the player, from the start: where the recording would arm if the start point is set here (B)
            const Enc* ce = cur(); const float R = ce ? ce->radius : g_enRadius; const float* pq = (const float*)(player + 0x34 + 0x7c);
            for (int k = 0; k < 36; k++) { const float a = 6.2831853f * k / 36.f, w[3] = {pq[0] + R * cosf(a) * s, pq[1], pq[2] + R * sinf(a) * s}; float t[3]; world_to_track(base, w, false, t); holster_marker(t, false); }
        }
        if (const Enc* e = cur()) {
            float c[3], t[3];   // the zone: a ring on the floor round its centre
            if (e->line && e->room == surf_room_id(room)) {   // DEV309: the start line and three arrow markers the way it is crossed
                for (int k = -8; k <= 8; k++) { const float f = e->lw * k / 8.f, w[3] = {(e->z[0] + e->ld[1] * f) * s, e->z[1] * s, (e->z[2] - e->ld[0] * f) * s}; world_to_track(base, w, false, t); holster_marker(t, true); }
                for (int k = 1; k <= 3; k++) { const float w[3] = {(e->z[0] + e->ld[0] * 0.4f * k) * s, e->z[1] * s, (e->z[2] + e->ld[1] * 0.4f * k) * s}; world_to_track(base, w, false, t); holster_marker(t, false); }
            } else if (e->zone && e->room == surf_room_id(room)) for (int k = 0; k < 18; k++) {
                const float a = 6.2831853f * k / 18.f, w[3] = {(e->z[0] + e->radius * cosf(a)) * s, e->z[1] * s, (e->z[2] + e->radius * sinf(a)) * s};
                world_to_track(base, w, false, t); holster_marker(t, true); (void)c;
            }
            for (int i = 0; i < g_chN; i++) if (!g_ch[i].dead && tagged(*e, g_ch[i])) { float w[3]; if (ground_item_point(cbase(g_ch[i].p), w)) { w[1] += 2.1f * s; world_to_track(base, w, false, t); holster_marker(t, true); } }
        }
        if (g_handWorldValid[1] && now_s() - g_handWorldT < 0.25) for (int k = 1; k <= 10; k++) {   // DEV260: the pointer: a line of dots from the right hand
            const float *P = g_handWorld[1], *F = g_handWorldRot[1] + 6; float w[3], t[3];
            for (int j = 0; j < 3; j++) w[j] = P[j] + F[j] * 2.f * k * s;
            world_to_track(base, w, false, t); holster_marker(t, false);
        }
        if (const Ch* a = aimed()) { float w[3], t[3]; if (ground_item_point(cbase(a->p), w)) for (int k = 0; k < 3; k++) { float v[3] = {w[0], w[1] + (2.1f + 0.3f * k) * s, w[2]}; world_to_track(base, v, false, t); holster_marker(t, false); } }   // the aimed enemy: three markers
    }
#endif
}
}  // namespace enc
static void enc_killed(void* ch) {
    enc::killed(ch);
    if (enc::g_rec < 0) {   // DEV287: a marked enemy killed while nothing is armed: the recording starts now
        using namespace enc;
        const int chap = chapter_play();
        for (size_t i = 0; i < g_e.size() && g_rec < 0; i++) {
            const Enc& en = g_e[i];
            if (en.chapter != chap || en.tags.empty() || g_done[en.idx & 63] || chapvid_has(en.chapter, en.idx)) continue;
            for (int k = 0; k < g_chN; k++) if (g_ch[k].p == ch && tagged(en, g_ch[k])) { g_rec = (int)i; g_recT = now_s(); g_firstKill = false; g_manual = false; event("START", en, "a marked enemy was killed before the start"); break; }
        }
    }
    if (enc::g_rec >= 0 && enc::g_rec < (int)enc::g_e.size() && !enc::g_firstKill) {   // DEV296: the kill belongs to another encounter: the recording goes over to it
        using namespace enc;
        bool mine = false; for (int k = 0; k < g_chN; k++) if (g_ch[k].p == ch && tagged(g_e[g_rec], g_ch[k])) mine = true;
        if (!mine) {
            const int chap = g_e[g_rec].chapter;
            for (size_t i = 0; i < g_e.size(); i++) {
                const Enc& en = g_e[i];
                if ((int)i == g_rec || en.chapter != chap || en.tags.empty() || g_done[en.idx & 63] || chapvid_has(en.chapter, en.idx)) continue;
                bool t = false; for (int k = 0; k < g_chN; k++) if (g_ch[k].p == ch && tagged(en, g_ch[k])) t = true;
                if (t) { LOG("MPVR_ENCOUNTER_DEV296: encounter %d waited, a marked enemy of encounter %d died: the recording goes over to it", g_e[g_rec].idx, en.idx); g_rec = (int)i; g_recT = now_s(); chapvid_event(4, en.chapter, en.idx); break; }
            }
        }
    }
    int mk1234 = 0; if (enc::g_rec >= 0 && enc::g_rec < (int)enc::g_e.size()) for (int i = 0; i < enc::g_chN; i++) if (enc::tagged(enc::g_e[enc::g_rec], enc::g_ch[i])) mk1234++;   /* MPVR_REC_UNMARKED_1234: no marked enemy of the scene is in this level: every kill counts */
    if (enc::g_rec >= 0 && enc::g_rec < (int)enc::g_e.size() && mk1234 == 0) { LOG("MPVR_REC_UNMARKED_1234: scene %d has no marked enemy in this level: the kill of enemy id %d counts%s", enc::g_e[enc::g_rec].idx, ::gun_ce_id_of(ch), enc::g_firstKill ? "" : ", the video starts now"); enc::g_firstKill = true; chapvid_event(3, 0, 0); }
    else if (enc::g_rec >= 0 && enc::g_rec < (int)enc::g_e.size()) { bool m929 = false; for (int i = 0; i < enc::g_chN; i++) if (enc::g_ch[i].p == ch && enc::tagged(enc::g_e[enc::g_rec], enc::g_ch[i])) m929 = true; if (!m929) LOG("MPVR_REC_KILL_DEV929: scene %d: a killed enemy (id %d) is not marked for it: not counted", enc::g_e[enc::g_rec].idx, ::gun_ce_id_of(ch)); }   /* DEV929 */
    if (enc::g_rec >= 0 && enc::g_rec < (int)enc::g_e.size() && mk1234 > 0) for (int i = 0; i < enc::g_chN; i++) if (enc::g_ch[i].p == ch && enc::tagged(enc::g_e[enc::g_rec], enc::g_ch[i])) { enc::g_firstKill = true; chapvid_event(3, 0, 0); break; }   // DEV258: the first kill of a marked enemy starts the video
}
bool gun_enc_mode() { return g_enActive > 0.5f && g_isInGame && *g_isInGame; }
bool gun_enc_active() { return gun_enc_mode() && !g_enHide; }
bool gun_enc_hidden() { return g_enHide; }   /* DEV929: the REC strip hides with the editor */
void gun_enc_triple(int which) {   // 0 left stick x3: radius; 1 right stick x3: hide / show the editor
    using namespace enc;
    if (which == 1) { g_enHide = !g_enHide; host_haptic(g_enHide ? 30 : 60); LOG("MPVR_ENCOUNTER_DEV262: editor and REC strip %s (the recording keeps working)", g_enHide ? "hidden" : "shown"); return; }
    static const float v[5] = {10.f, 20.f, 40.f, 60.f, 100.f}; float nx = v[0];
    for (int i = 0; i < 5; i++) if (v[i] > g_enRadius + 0.5f) { nx = v[i]; break; }
    g_enRadius = nx; if (Enc* en = cur_make()) { en->radius = nx; save(); }
    host_haptic(40); LOG("MPVR_ENCOUNTER_DEV262: radius %.0f m", nx);
}
void gun_enc_action(int what);
void gun_enc_button(int which) {   // 0 tag / untag the pointed enemy, 1 remove the last tag, 2 save
    using namespace enc;
    if (which == 5) {   // DEV309: Y held: the scene being marked is deleted (marks, start); it can be marked again at once
        const int sel = (int)(g_enSel + 0.5f), ch = chapter_play(); bool any = false;
        if (g_rec >= 0) { chapvid_event(2, 0, 0); g_rec = -1; g_manual = false; }
        for (size_t i = 0; i < g_e.size(); i++) if (g_e[i].chapter == ch && g_e[i].idx == sel) { g_e.erase(g_e.begin() + i); any = true; break; }
        g_done[sel & 63] = false; g_sideOk[sel & 63] = false; save(); host_haptic(90);
        snprintf(g_note, sizeof g_note, any ? "SCENE %d DELETED: MARK IT AGAIN" : "SCENE %d WAS EMPTY", sel); g_noteT = now_s();
        LOG("MPVR_ENCOUNTER_DEV309: chapter %d scene %d %s", ch, sel, any ? "deleted" : "was empty"); return;
    }
    if (which == 2) { save(); const int was = (int)(g_enSel + 0.5f), n = was % 3 + 1; g_enSel = (float)n; host_haptic(40); LOG("MPVR_ENCOUNTER_DEV308: scene %d closed (saved), marking scene %d now", was, n); return; }   // DEV308: left stick click
    if (which == 4) { g_chN = 0; memset(g_done, 0, sizeof g_done); if (g_rec >= 0) { chapvid_event(2, 0, 0); g_rec = -1; } host_haptic(80); LOG("MPVR_ENCOUNTER_DEV264: all characters rescanned (A)"); return; }
    if (which == 3) { gun_enc_action(0); save(); host_haptic(50); return; }   // DEV263: B = the recording starts HERE (e.g. before a door)
    Enc* e = cur_make(); if (!e) { LOG("MPVR_ENCOUNTER_DEV251: no chapter known (start the chapter from the menu or a book)"); host_haptic(60); return; }
    if (which == 1) { if (!e->tags.empty()) { e->tags.pop_back(); host_haptic(20); LOG("MPVR_ENCOUNTER_DEV251: last tag removed (%zu left)", e->tags.size()); save(); } return; }
    const Ch* a = aimed(); if (!a) { LOG("MPVR_ENCOUNTER_DEV262: nothing to tag: hand ray valid %d (%.2f s old), closest enemy to the ray %.1f m, %d without a position, enemies seen %d (alive %d)", (int)g_handWorldValid[1], now_s() - g_handWorldT, g_aimMin / g_worldScale, g_aimNoPos, g_chN, [&] { int n = 0; for (int i = 0; i < g_chN; i++) n += !g_ch[i].dead; return n; }()); host_haptic(60); return; }
    for (size_t i = 0; i < e->tags.size(); i++) if (near_tag(*a, e->tags[i])) { e->tags.erase(e->tags.begin() + i); host_haptic(20); LOG("MPVR_ENCOUNTER_DEV251: enemy untagged (%zu tags)", e->tags.size()); save(); return; }
    Tag t; t.room = a->room; memcpy(t.p, a->spawn, 12); { const int cid = ::gun_ce_id_of(a->p); t.id = cid >= 0 ? cid : -1; LOG("MPVR_ENCOUNTER_DEV869: marked %s %d", cid >= 0 ? "added enemy" : "original enemy at", cid); } e->tags.push_back(t); host_haptic(30);
    LOG("MPVR_ENCOUNTER_DEV251: enemy tagged (%zu tags, spawn %.1f %.1f %.1f)", e->tags.size(), t.p[0], t.p[1], t.p[2]); save();
}
int gun_enc_list(int chapter, int* out, int max);
int gun_enc_book(int chapter, int* out, int max) {   // DEV766: the book's order: the places first, then the others by number
    using namespace enc; int ids[16]; int n = gun_enc_list(chapter, ids, 16); std::sort(ids, ids + n); int m = 0;
    auto place = [&](int id) { for (const auto& e : g_e) if (e.chapter == chapter && e.idx == id) return e.book; return 0; };
    for (int s = 1; s <= 3; s++) for (int i = 0; i < n; i++) if (place(ids[i]) == s && m < max) out[m++] = ids[i];
    for (int i = 0; i < n; i++) if (place(ids[i]) == 0 && m < max) out[m++] = ids[i];
    return m;
}
void gun_enc_action(int what) {   // 0 zone here, 1 test start, 2 test stop, 3 clear tags, 4 delete the encounter, 5 save
    using namespace enc;
    if (what == 5) { save(); return; }
    if (what == 6) { Enc* b = cur_make(); if (!b) { LOG("MPVR_BOOK_PLACE_DEV766: no chapter known"); return; } const int pl = (int)(g_enBook + 0.5f); if (pl > 0) for (auto& e : g_e) if (e.chapter == b->chapter && e.book == pl) e.book = 0; b->book = pl; save(); snprintf(g_note, sizeof g_note, pl > 0 ? "SCENE %d IS NUMBER %d IN THE BOOK" : "SCENE %d: AUTO PLACE IN THE BOOK", b->idx, pl); g_noteT = now_s(); LOG("MPVR_BOOK_PLACE_DEV766: chapter %d scene %d: place %d", b->chapter, b->idx, pl); return; }
    if (what == 7) { const int chb = chapter_play(), sb = (int)(g_enSel + 0.5f); int v = 0; for (const auto& e : g_e) if (e.chapter == chb && e.idx == sb) v = e.book; g_enBook = (float)v; return; }   // DEV766: the row shows the chosen scene's place
    Enc* e = cur_make(); const void* room = vr_max_room(); const uint8_t* player = player_now();
    if (!e) { LOG("MPVR_ENCOUNTER_DEV251: no chapter known (start the chapter from the menu or a book)"); return; }
    const float s = g_worldScale > 1e-6f ? g_worldScale : 1.f;
    if (what == 0 && room && player) { const float* pp = (const float*)(player + 0x34 + 0x7c); e->zone = true; e->room = surf_room_id(room); for (int k = 0; k < 3; k++) e->z[k] = pp[k] / s; e->radius = g_enRadius; LOG("MPVR_ENCOUNTER_DEV251: zone of encounter %d at %.1f %.1f %.1f r %.1f m", e->idx, e->z[0], e->z[1], e->z[2], e->radius);
        if (g_handWorldValid[1] && now_s() - g_handWorldT < 0.25) {   // DEV309: the start line across the way the right hand points, 0.5 m ahead
            const float* F = g_handWorldRot[1] + 6; const float l = sqrtf(F[0] * F[0] + F[2] * F[2]);
            if (l > 0.2f) { e->line = true; e->ld[0] = F[0] / l; e->ld[1] = F[2] / l; e->lw = 4.f; e->z[0] += e->ld[0] * 0.5f; e->z[2] += e->ld[1] * 0.5f; g_sideOk[e->idx & 63] = false;
                snprintf(g_note, sizeof g_note, "START LINE OF SCENE %d SET: CROSS IT TO RECORD", e->idx); g_noteT = now_s(); LOG("MPVR_ENCOUNTER_DEV309: scene %d start line at %.1f %.1f, forward %.2f %.2f", e->idx, e->z[0], e->z[2], e->ld[0], e->ld[1]); }
        } }
    else if (what == 1) { g_rec = (int)(e - &g_e[0]); g_recT = now_s(); g_manual = true; event("START", *e, "test"); }
    else if (what == 2 && g_rec >= 0) { event("STOP", g_e[g_rec], "test stopped by hand"); g_rec = -1; g_manual = false; }
    else if (what == 3) { e->tags.clear(); LOG("MPVR_ENCOUNTER_DEV251: tags cleared"); }
    else if (what == 4) { const int ch = e->chapter, ix = e->idx; for (size_t i = 0; i < g_e.size(); i++) if (g_e[i].chapter == ch && g_e[i].idx == ix) { g_e.erase(g_e.begin() + i); break; } g_rec = -1; g_manual = false; LOG("MPVR_ENCOUNTER_DEV251: encounter deleted"); }
}
bool gun_enc_recording() { return enc::g_rec >= 0; }
const char* gun_enc_note() { return now_s() - enc::g_noteT < 4.0 ? enc::g_note : nullptr; }   // DEV309: the strip
void gun_enc_counts(int* idx, int* m, int* a, int* nfar) {   // DEV308: the strip
    using namespace enc;
    if (g_rec >= 0 && g_rec < (int)g_e.size()) { *idx = g_e[g_rec].idx; *m = g_stM; *a = g_stA; *nfar = g_stFar; } else { *idx = -1; *m = *a = *nfar = 0; }
}
bool gun_enc_editor_info(int* sel, int tags[3], int* chapter) {   // DEV308: the strip (false: the editor is not shown)
    using namespace enc;
    if (!gun_enc_active()) return false;
    *sel = (int)(g_enSel + 0.5f); const int ch = chapter_play(); *chapter = ch;
    for (int i = 0; i < 3; i++) tags[i] = 0;
    for (auto& e : g_e) if (e.chapter == ch && e.idx >= 1 && e.idx <= 3) tags[e.idx - 1] = (int)e.tags.size();
    return true;
}
bool gun_enc_all_dead() {   // DEV291
    using namespace enc;
    if (g_rec < 0 || g_rec >= (int)g_e.size()) return false;
    int m = 0, a = 0; for (int i = 0; i < g_chN; i++) if (tagged(g_e[g_rec], g_ch[i])) { m++; if (!g_ch[i].dead) a++; }
    return m > 0 && a == 0;
}
void gun_enc_level_reset() {   // DEV289: a load (also of the same level): the characters are new, every encounter may run again
    using namespace enc;
    if (g_rec >= 0) { chapvid_event(2, 0, 0); g_rec = -1; }
    g_chN = 0; memset(g_done, 0, sizeof g_done); memset(g_warn, 0, sizeof g_warn); g_firstKill = false; g_manual = false;
    LOG("MPVR_ENCOUNTER_DEV289: a load: tracked characters and finished encounters cleared");
}
int gun_enc_list(int chapter, int* out, int max) {   // DEV256: the encounters of a chapter that can record (zone and tagged enemies), for its book page
    if (!enc::g_loaded) enc::load();
    int n = 0; for (auto& x : enc::g_e) if (x.chapter == chapter && !x.tags.empty() && n < max) out[n++] = x.idx;
    return n;
}
namespace ce { static bool gate(void* self); }   // DEV321 (char_editor.h)
static void (*orig_char_update)(void*, const void*);
static void hk_char_update(void* self, const void* tm) {
    if (g_enFreeze > 0.5f && g_enActive > 0.5f && !g_enHide && g_isInGame && *g_isInGame && self != (void*)player_now()) { enc::char_seen(self); return; }   // DEV264: FREEZE ENEMIES: they stand while the editor is shown
    if (self != (void*)player_now()) { NpcRate1115 own; orig_char_update(self, tm); } else { pump_rate_apply(); orig_char_update(self, tm); }   /* MPVR_NPC_RATE_1115 */
    if (self == (void*)player_now()) rag1599_tick(tm);   /* MPVR_RAGDOLL_DEV1599 */
    enc::char_seen(self);
}

float gun_enc_ray1208(const void* room, const float o[3], const float d[3], float maxT, float sc) {   /* MPVR_AIM_DOT_1208: the nearest living character on the ray (world units) */
    using namespace enc; const double tn = now_s(); float best = maxT; const float R = 0.30f * sc, H = 1.85f * sc;
    const float a = d[0] * d[0] + d[2] * d[2]; if (a < 1e-6f) return best;
    for (int i = 0; i < s_adN1208; i++) { const Ad1208& e = s_ad1208[i]; if (e.room != room || tn - e.t > 0.25) continue;
        const float px = o[0] - e.p[0], pz = o[2] - e.p[2], b = 2.f * (px * d[0] + pz * d[2]), c = px * px + pz * pz - R * R, disc = b * b - 4.f * a * c; if (disc < 0.f) continue;
        const float q = sqrtf(disc); for (float t : {(-b - q) / (2.f * a), (-b + q) / (2.f * a)}) { if (t < 0.f || t >= best) continue; const float y = o[1] + d[1] * t - e.p[1]; if (y >= 0.f && y <= H) { best = t; break; } } }
    return best; }
