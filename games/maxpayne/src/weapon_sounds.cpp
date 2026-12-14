// MPVR CZ v0.9.3: WEAPON SOUNDS ORIGINAL / NEW.
//
// How Max Payne Mobile 1.7 plays a sound (verified in libMaxPayne.so, arm64):
//  - The game does NOT read WAV files. S_Sound::playSoundBuffer -> PlayOpenALSound(name) strips "\data\database\sounds",
//    swaps the extension for "mp3" and calls cSampleManager::StartStreamedFile -> MP3Stream::Create(name).
//  - MP3Stream::Create looks the name up in the table `soundFiles` (soundFilesCount entries of 0x38 bytes) that
//    cSampleManager::GetSoundsFromFile builds from the sound bank englishSoundFile ("/MaxPayneSoundsv2.msf"). An entry holds
//    +0x00 name, +0x08 bank flag (0 = englishSoundFile, 1 = languageSoundFile), +0x0c offset, +0x10 size, +0x18 decoded PCM cache.
//  - The MP3 is read with R_FileStream from the bank at offset/size and decoded by mpg123. An MP3 of at most 15359 bytes is
//    decoded once and kept as an OpenAL buffer (+0x18); larger ones are streamed from the bank on every play.
//  - A language bank (GetSoundsFromFile(path, 1)) overrides entries by name: offset/size from that bank, flag = 1.
// That last mechanism is what NEW uses. With English audio (MPVR answers language 0) the language bank slot is empty, so at the
// moment the game has built its table from the main bank, the matching weapon entries are pointed at our own bank,
// "/mpvr_weapon_sounds.msf" next to the game's bank, exactly as the game would do for a language bank. Every other entry,
// the shooting logic, the messages, the mixer and the decoder are untouched. Our MP3s are <= 15000 bytes, so like the original
// short sounds each one is decoded once and then played from memory. ORIGINAL installs nothing and touches no file.
#include "weapon_sounds.h"

#include <android/asset_manager.h>
#include <ctype.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <math.h>
#include <string>
#include <vector>

#include "hook.h"
#include "runtime.h"
#include "sha256.h"

namespace weapon_sounds {
float requested = 0.f;

static const char* kAsset = "weapon_sounds/mpvr_weapon_sounds.msf";
static const char* kBank = "/mpvr_weapon_sounds.msf";   // engine path, resolved like englishSoundFile ("/MaxPayneSoundsv2.msf")
static const char* kAssetSha = "15434d199f889f8f0ee0dc5dbd7dd83308f6ccef3661539f53b808c5c283288e";
static const size_t kEntry = 0x38;
static const int kCacheLimit = 15359;                   // StartStreamedFile: <= this is decoded once and cached

struct Sound { std::string base; int offset, size; };
struct Saved { int index; uint8_t flag; int offset, size; };
static std::vector<Sound> s_sounds;
static std::vector<Saved> s_saved;
static bool s_started, s_wanted, s_failed, s_bankSeen, s_applied;

static int (*orig_get_sounds)(void*, const char*, int);
static uint8_t** p_table;       // soundFiles
static int* p_count;            // soundFilesCount
static char** p_language;       // languageSoundFile

static uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static std::string lower(const char* s) { std::string r(s ? s : ""); for (char& c : r) { if (c == '/') c = '\\'; c = (char)tolower((unsigned char)c); } return r; }

// Our bank: "MPVC", version 1, count, then per sound: offset, size (big endian like the game's banks), name length, name; MP3 data.
static bool parse(const std::vector<uint8_t>& b) {
    if (b.size() < 12 || be32(b.data()) != 0x4D505643u || be32(b.data() + 4) != 1) return false;
    const uint32_t n = be32(b.data() + 8);
    if (n == 0 || n > 64) return false;
    size_t p = 12;
    for (uint32_t i = 0; i < n; i++) {
        if (p + 9 > b.size()) return false;
        const uint32_t off = be32(&b[p]), size = be32(&b[p + 4]);
        const uint8_t len = b[p + 8];
        p += 9;
        if (!len || p + len > b.size()) return false;
        std::string name((const char*)&b[p], len);
        p += len;
        if (size < 4 || size > (uint32_t)kCacheLimit || off >= b.size() || size > b.size() - off) return false;
        if (b[off] != 0xFF || (b[off + 1] & 0xE0) != 0xE0) return false;   // MPEG audio frame sync
        s_sounds.push_back({lower(name.c_str()), (int)off, (int)size});
    }
    return true;
}

static bool read_asset(std::vector<uint8_t>& out) {
    if (!g_app || !g_app->activity || !g_app->activity->assetManager) return false;
    AAsset* a = AAssetManager_open(g_app->activity->assetManager, kAsset, AASSET_MODE_BUFFER);
    if (!a) {   /* MPVR_NO_GAME_SOUNDS_DEV1467: not in the APK: the bank NEW placed next to the game's bank */
        const std::string path = std::string(g_root) + kBank; FILE* f = fopen(path.c_str(), "rb"); if (!f) { LOG("MPVR_NO_GAME_SOUNDS_DEV1467: no bank %s (not in the APK any more)", path.c_str()); return false; }
        fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); bool ok = n > 0 && n < 4 * 1024 * 1024;
        if (ok) { out.resize((size_t)n); ok = fread(out.data(), 1, out.size(), f) == out.size(); } fclose(f);
        LOG("MPVR_NO_GAME_SOUNDS_DEV1467: the bank NEW from %s (%ld bytes): %s", path.c_str(), n, ok ? "read" : "NOT readable"); return ok; }
    const off_t n = AAsset_getLength(a);
    bool ok = n > 0 && n < 4 * 1024 * 1024;
    if (ok) {
        out.resize((size_t)n);
        size_t got = 0;
        while (got < out.size()) { int r = AAsset_read(a, out.data() + got, out.size() - got); if (r <= 0) break; got += (size_t)r; }
        ok = got == out.size();
    }
    AAsset_close(a);
    return ok;
}

// The bank file next to the game's bank: written only when missing or different (startup, NEW only).
static bool place_bank(const std::vector<uint8_t>& b, const char* sha) {
    std::string path = std::string(g_root) + kBank;
    struct stat st;
    if (stat(path.c_str(), &st) == 0 && (size_t)st.st_size == b.size()) {
        if (FILE* f = fopen(path.c_str(), "rb")) {
            std::vector<uint8_t> cur(b.size());
            const bool full = fread(cur.data(), 1, cur.size(), f) == cur.size();
            fclose(f);
            char h[65];
            if (full) { sha256_hex(cur.data(), cur.size(), h); if (!strcmp(h, sha)) return true; }
        }
    }
    const bool ok = write_file_atomic(path.c_str(), b.data(), b.size());
    LOG("MPVR_WEAPON_SOUNDS_093: bank written to %s: %s", path.c_str(), ok ? "OK" : "FAILED");
    return ok;
}

}   // namespace weapon_sounds
bool ws_orig_sound1463(const char* base, int* off, int* size) {   /* MPVR_FROM_GAME_SOUNDS_DEV1463: the ORIGINAL place of a weapon sound in the player's bank */
    using namespace weapon_sounds; static uint8_t** tab = (uint8_t**)dlsym(g_lib, "soundFiles"); static int* cnt = (int*)dlsym(g_lib, "soundFilesCount");
    if (!tab || !cnt || !*tab || *cnt <= 0 || *cnt > 100000) return false; const std::string want = lower(base);
    for (int i = 0; i < *cnt; i++) { uint8_t* e = *tab + (size_t)i * kEntry; const char* name = *(char* const*)e; if (!name) continue; const std::string low = lower(name); const size_t sl = low.rfind('\\');
        if (sl == std::string::npos || sl < 7 || low.compare(sl - 7, 7, "weapons")) continue; std::string b = low.substr(sl + 1); const size_t dot = b.rfind('.'); if (dot != std::string::npos) b.resize(dot); if (b != want) continue;
        uint8_t flag = e[8]; int o, z; memcpy(&o, e + 0xc, 4); memcpy(&z, e + 0x10, 4); for (const Saved& q : s_saved) if (q.index == i) { flag = q.flag; o = q.offset; z = q.size; }
        if (flag != 0) return false; *off = o; *size = z; return true; }
    return false; }
bool ws_orig_any1509(const char* path, int* off, int* size) {   /* MPVR_SLOMO_MENU_DEV1509: any sound of the player's bank by the end of its path */
    using namespace weapon_sounds; static uint8_t** tab = (uint8_t**)dlsym(g_lib, "soundFiles"); static int* cnt = (int*)dlsym(g_lib, "soundFilesCount");
    if (!tab || !cnt || !*tab || *cnt <= 0 || *cnt > 100000) return false; const std::string want = lower(path);
    for (int i = 0; i < *cnt; i++) { uint8_t* e = *tab + (size_t)i * kEntry; const char* name = *(char* const*)e; if (!name) continue; std::string low = lower(name); const size_t dot = low.rfind('.'); if (dot != std::string::npos) low.resize(dot);
        if (low.size() < want.size() || low.compare(low.size() - want.size(), want.size(), want)) continue;
        if (e[8] != 0) return false; int o, z; memcpy(&o, e + 0xc, 4); memcpy(&z, e + 0x10, 4); *off = o; *size = z; return true; }
    return false; }
namespace weapon_sounds {
static void restore() {
    uint8_t* t = *p_table;
    for (const Saved& s : s_saved) {
        if (!t || s.index >= *p_count) break;
        uint8_t* e = t + (size_t)s.index * kEntry;
        e[8] = s.flag;
        memcpy(e + 0xc, &s.offset, 4);
        memcpy(e + 0x10, &s.size, 4);
    }
    s_saved.clear();
    s_applied = false;
}

// Right after the game built its table from the main bank: point the matching weapon entries at our bank.
static void apply() {
    s_bankSeen = true;
    s_saved.clear();
    s_applied = false;
    uint8_t* t = *p_table;
    const int n = *p_count;
    if (*p_language) { LOG("MPVR_WEAPON_SOUNDS_093: a language sound bank is in use (%s); ORIGINAL weapon sounds kept", *p_language); return; }
    if (!t || n <= 0 || n > 100000) { LOG("MPVR_WEAPON_SOUNDS_093: sound table not available; ORIGINAL kept"); return; }
    std::vector<bool> used(s_sounds.size(), false);
    for (int i = 0; i < n; i++) {
        uint8_t* e = t + (size_t)i * kEntry;
        const char* name = *(char* const*)e;
        if (!name) continue;
        const std::string low = lower(name);
        const size_t slash = low.rfind('\\');
        if (slash == std::string::npos || slash < 7 || low.compare(slash - 7, 7, "weapons") || (slash > 7 && low[slash - 8] != '\\')) continue;
        std::string base = low.substr(slash + 1);
        const size_t dot = base.rfind('.');
        if (dot != std::string::npos) base.resize(dot);
        for (size_t k = 0; k < s_sounds.size(); k++) {
            if (s_sounds[k].base != base) continue;
            void* cached = *(void* const*)(e + 0x18);
            if (cached) { LOG("MPVR_WEAPON_SOUNDS_093: %s already decoded, left ORIGINAL", name); break; }
            int off, size;
            memcpy(&off, e + 0xc, 4);
            memcpy(&size, e + 0x10, 4);
            s_saved.push_back({i, e[8], off, size});
            e[8] = 1;
            memcpy(e + 0xc, &s_sounds[k].offset, 4);
            memcpy(e + 0x10, &s_sounds[k].size, 4);
            used[k] = true;
            LOG("MPVR_WEAPON_SOUNDS_093: NEW %s (original %d bytes -> new %d bytes)", name, size, s_sounds[k].size);
            break;
        }
    }
    if (s_saved.empty()) {
        // Narrow diagnostics: what the weapon entries of this bank are called.
        int shown = 0;
        for (int i = 0; i < n && shown < 60; i++) {
            const char* name = *(char* const*)(t + (size_t)i * kEntry);
            if (name && strstr(lower(name).c_str(), "weapon")) { LOG("MPVR_WEAPON_SOUNDS_093: bank entry %s", name); shown++; }
        }
        LOG("MPVR_WEAPON_SOUNDS_093: no weapon entry matched (%d entries); ORIGINAL kept", n);
        return;
    }
    *p_language = strdup(kBank);   // the game frees it (free) when it later loads a language bank
    s_applied = true;
    for (size_t k = 0; k < s_sounds.size(); k++)
        if (!used[k]) LOG("MPVR_WEAPON_SOUNDS_093: %s not in the game's bank (unused)", s_sounds[k].base.c_str());
    LOG("MPVR_WEAPON_SOUNDS_093: NEW active, %zu weapon sounds from %s", s_saved.size(), kBank);
}

static int hk_get_sounds(void* mgr, const char* path, int language) {
    if (language && s_applied) {   // a real language bank is coming: give the entries back before it takes the language slot
        restore();
        LOG("MPVR_WEAPON_SOUNDS_093: language bank %s requested; NEW weapon sounds switched off", path ? path : "?");
    }
    const int r = orig_get_sounds(mgr, path, language);
    if (!language) apply();
    return r;
}

static void install_bt_pitch();   // MPVR_BT_PITCH_DEV8 (below)

void start() {
    if (s_started) return;
    s_started = true;
    install_bt_pitch();   // MPVR_BT_PITCH_DEV8: ORIGINAL and NEW
    s_wanted = requested > 0.5f;
    if (!s_wanted) { LOG("MPVR_WEAPON_SOUNDS_093: ORIGINAL; native audio untouched"); return; }
    s_failed = true;
    std::vector<uint8_t> bank;
    char sha[65] = {0};
    if (!read_asset(bank)) { LOG("MPVR_WEAPON_SOUNDS_093: asset %s missing; ORIGINAL kept", kAsset); return; }
    sha256_hex(bank.data(), bank.size(), sha);
    if (strcmp(sha, kAssetSha) || !parse(bank)) { LOG("MPVR_WEAPON_SOUNDS_093: asset damaged (%s); ORIGINAL kept", sha); s_sounds.clear(); return; }
    void* target = dlsym(g_lib, "_ZN14cSampleManager17GetSoundsFromFileEPKci");
    p_table = (uint8_t**)dlsym(g_lib, "soundFiles");
    p_count = (int*)dlsym(g_lib, "soundFilesCount");
    p_language = (char**)dlsym(g_lib, "languageSoundFile");
    // adrp x0,0xda6000 / sub sp,sp,#0xe0 / ldr x0,[x0,#0x9e0] / stp x19,x20,[sp] of the supported Mobile 1.7 arm64 build.
    static const uint32_t prologue[] = {0xb0002fe0, 0xd10383ff, 0xf944f000, 0xa90053f3};
    if (!target || !p_table || !p_count || !p_language || memcmp(target, prologue, sizeof prologue) ||
        hook_symbol_size(g_libName, "_ZN14cSampleManager17GetSoundsFromFileEPKci") < 64) {
        LOG("MPVR_WEAPON_SOUNDS_093: sound bank loader mismatch; ORIGINAL kept");
        return;
    }
    if (!place_bank(bank, sha)) { LOG("MPVR_WEAPON_SOUNDS_093: cannot write the bank; ORIGINAL kept"); return; }
    if (!hook_trampoline(target, (void*)hk_get_sounds, (void**)&orig_get_sounds)) { LOG("MPVR_WEAPON_SOUNDS_093: hook failed; ORIGINAL kept"); return; }
    s_failed = false;
    LOG("MPVR_WEAPON_SOUNDS_093: NEW requested, %zu sounds ready; applied when the game loads its sound bank", s_sounds.size());
}

// ==== MPVR_BT_PITCH_DEV8: weapon sounds follow the game's Bullet Time pitch ======================================================
// Cause (verified in Mobile 1.7): MaxPayne_GameMode::setTimeMultiplier gives the 3D listener its slowed frequency
// (S_Listener::set3DSoundFrequency, the cinematic minimum included), but the Android audio back end never uses it: every MP3 sound,
// cached or streamed, is started with alSourcef(source, AL_PITCH, 1.0) (cSampleManager::StartStreamedFile, MP3Stream::Start) and
// nothing sets it again. So in Bullet Time no weapon sound is deeper, ORIGINAL or NEW alike. Fix: right after the game starts a
// weapon shot / pump sound (S_Sound::playSoundBuffer) and whenever it updates it (S_Sound::updateSoundSettings), that sound's own
// OpenAL source gets AL_PITCH = the listener's current 3D sound frequency - an absolute value, so it is never applied twice and
// is 1.0 again in normal time. Only sounds named ...\weapons\shoot_* (shots and Shoot_PumpShotgun_Cock); music, narration,
// dialogue, menus and reload sounds keep their native pitch.
static void (*orig_sound_play)(void*);
static void (*orig_sound_update)(void*);
static void* (*sound_listener)(void*);       // S_Sound::getActiveListener
static float (*listener_3d_freq)(void*);     // S_Listener::get3DSoundFrequency
static bool (*sound_playing)(void*);         // S_Sound::isSoundPlaying
static void (*al_source_f)(unsigned, int, float);
static uint8_t** mp3_streams;               // mp3Stream[16]: the stream (and its OpenAL source at +0x44) of each channel
static bool s_pitch;
static bool weapon_shot_name(const char* name) {
    char low[160];
    size_t i = 0;
    for (; name[i] && i + 1 < sizeof low; i++) { char c = name[i] == '/' ? '\\' : name[i]; low[i] = (char)tolower((unsigned char)c); }
    low[i] = 0;
    // DEV623: not only the shots: reloads, items, impacts, glass, explosions; music, narration, dialogue and menus stay out. Each new name is logged once with the choice
    const bool yes = strstr(low, "weapons\\") || strstr(low, "level_items\\") || strstr(low, "explos") || strstr(low, "impact") || strstr(low, "bullet") || strstr(low, "shell") || strstr(low, "casing") || strstr(low, "glass") || strstr(low, "grenade") || strstr(low, "molotov");
    { static unsigned seen[64]; static int ns; unsigned h = 2166136261u; for (size_t k = 0; k < i; k++) h = (h ^ (unsigned char)low[k]) * 16777619u; bool known = false; for (int k = 0; k < ns; k++) known |= seen[k] == h; if (!known && ns < 64) { seen[ns++] = h; LOG("MPVR_BT_PITCH_DEV623: %s %s", yes ? "slows" : "keeps", low); } }
    return yes;
}
static void grenade_gain(const char* name, unsigned src, int ch);
static void weapon_pitch(void* sound) {
    if (!s_pitch || !sound) return;
    const uint8_t* s = (const uint8_t*)sound;
    const char* name; memcpy(&name, s + 0x158, sizeof name);              // the sound's file (S_Sound::playSoundBuffer -> LoadAndroidSound)
    if (!name || !weapon_shot_name(name) || !sound_playing(sound)) return;
    const uint8_t* handle; memcpy(&handle, s + 0x1ac, sizeof handle);     // playSoundBuffer stores the channel at handle+4
    if (!handle) return;
    int ch; memcpy(&ch, handle + 4, sizeof ch);
    if (ch < 0 || ch >= 16 || !mp3_streams[ch]) return;
    unsigned src; memcpy(&src, mp3_streams[ch] + 0x44, sizeof src);
    void* listener = sound_listener(sound);
    if (!src || !listener) return;
    float f = listener_3d_freq(listener);
    if (!(f > 0.05f) || !(f <= 4.f)) f = 1.f;
    al_source_f(src, 0x1003 /* AL_PITCH */, f);
    grenade_gain(name, src, ch);
}
static void (*al_get_f)(unsigned, int, float*);
static float s_gainBase[16], s_gainSet[16];
static void grenade_gain(const char* name, unsigned src, int ch);   // DEV655
static bool s_inPlay;   // inside playSoundBuffer the channel at handle+4 is still the previous one until the new stream starts
}  // namespace weapon_sounds
double g_pickupQuietUntil;   // MPVR_PICKUP_QUIET_0910: set by gun.cpp when a weapon is taken by hand
double now_s();
int gun_recent_shot_hand1256(int key, double win); bool holster_shot_sound(const char* name, int hand);   /* DEV1256 */
char g_ammoSoundEffect[48] = "pickup_ammo_full";   // MPVR_AMMO_SOUND_0910 (fixed: a learnt name crashed the game; it was once learnt from) the game's own ammo pick-up below
namespace weapon_sounds {
static void hk_sound_play(void* sound) {
    if (false && sound) {   // MPVR_AMMO_SOUND_0910: remember the effect the game plays for ammo (level_items\pickup_*.wav, not the weapon ones)
        const char* n0 = nullptr; memcpy(&n0, (const uint8_t*)sound + 0x158, sizeof n0);
        const char* p0 = n0 ? strstr(n0, "pickup_") : nullptr;
        if (p0 && !strstr(p0, "handgun") && !strstr(p0, "rifle") && !strstr(p0, "painkiller")) {
            const size_t l = strlen(p0);
            if (l > 4 && l < 47 && !strcmp(p0 + l - 4, ".wav") && strncmp(g_ammoSoundEffect, p0, l - 4)) {
                memcpy(g_ammoSoundEffect, p0, l - 4); g_ammoSoundEffect[l - 4] = 0;
                LOG("MPVR_AMMO_SOUND_0910: the game's ammo pick-up sound is '%s'", g_ammoSoundEffect);
            }
        }
    }
    if (sound && now_s() < g_pickupQuietUntil) {   // MPVR_PICKUP_QUIET_0910: the game's pick-up sound of a weapon taken by hand
        const char* name = nullptr; memcpy(&name, (const uint8_t*)sound + 0x158, sizeof name);
        char low[128] = {0}; if (name) for (int i = 0; i < 127 && name[i]; i++) low[i] = (char)tolower((unsigned char)name[i]);
        const bool quiet = strstr(low, "pick") || strstr(low, "ammo") || strstr(low, "clip") || strstr(low, "item");
        LOG("MPVR_PICKUP_QUIET_0910: sound '%s' %s", name ? name : "?", quiet ? "NOT played" : "played");
        if (quiet) return;
    }
    if (sound) { const char* nm = nullptr; memcpy(&nm, (const uint8_t*)sound + 0x158, sizeof nm); if (nm) { char lw[160]; size_t i = 0; for (; nm[i] && i + 1 < sizeof lw; i++) lw[i] = (char)tolower((unsigned char)(nm[i] == '/' ? '\\' : nm[i])); lw[i] = 0;   /* MPVR_COLT_SND_DEV1256: the game starts the Colt's shot itself: the menu's shot instead */
        if (strstr(lw, "weapons\\shoot_colt")) { const int h = ::gun_recent_shot_hand1256(9, 0.25); const bool ours = h >= 0 && ::holster_shot_sound("shoot_colt", h); static double l1256; if (now_s() - l1256 > 1.0) { l1256 = now_s(); LOG("MPVR_COLT_SND_DEV1256: the game starts %s: %s", lw, ours ? "the menu's shot played instead" : h < 0 ? "not the player's Colt (the game's own)" : "the menu's shot not ready (the game's own)"); } if (ours) return; } } }
    s_inPlay = true; orig_sound_play(sound); s_inPlay = false; weapon_pitch(sound);
}
}  // namespace weapon_sounds
extern float g_grenadeVol;
namespace weapon_sounds {
static void grenade_gain(const char* name, unsigned src, int ch) {   // DEV655: GRENADE VOLUME: the game's own grenade and explosion sounds; the game may set the gain again: only then a new base
    if (!al_get_f) return;
    char low[160]; size_t i = 0; for (; name[i] && i + 1 < sizeof low; i++) low[i] = (char)tolower((unsigned char)name[i]); low[i] = 0;
    if (!strstr(low, "grenade") && !strstr(low, "explos")) return;
    const float k = g_grenadeVol * 0.01f; float cur = 1.f; al_get_f(src, 0x100A /* AL_GAIN */, &cur);
    if (fabsf(cur - s_gainSet[ch]) > 0.0005f) s_gainBase[ch] = cur;
    s_gainSet[ch] = s_gainBase[ch] * k; if (k > 1.f) al_source_f(src, 0x100E /* AL_MAX_GAIN */, k); al_source_f(src, 0x100A, s_gainSet[ch]);
}
static void hk_sound_update(void* sound) { orig_sound_update(sound); if (!s_inPlay) weapon_pitch(sound); }
static void install_bt_pitch() {
    void* play = dlsym(g_lib, "_ZN7S_Sound15playSoundBufferEv");
    void* update = dlsym(g_lib, "_ZN7S_Sound19updateSoundSettingsEv");
    sound_listener = (void* (*)(void*))dlsym(g_lib, "_ZN7S_Sound17getActiveListenerEv");
    listener_3d_freq = (float (*)(void*))dlsym(g_lib, "_ZN10S_Listener19get3DSoundFrequencyEv");
    sound_playing = (bool (*)(void*))dlsym(g_lib, "_ZN7S_Sound14isSoundPlayingEv");
    al_source_f = (void (*)(unsigned, int, float))dlsym(g_lib, "alSourcef"); al_get_f = (void (*)(unsigned, int, float*))dlsym(g_lib, "alGetSourcef");
    mp3_streams = (uint8_t**)dlsym(g_lib, "mp3Stream");
    static const uint32_t play_code[] = {0xd10103ff, 0xa9017bf5, 0x9106b015, 0xa90053f3};
    static const uint32_t update_code[] = {0xd10203ff, 0x6d02a7e8, 0xa90053f3, 0x6d03afea};
    static const uint32_t freq_code[] = {0xbd41b400, 0xd65f03c0};          // ldr s0, [x0, #0x1b4]; ret
    static const uint32_t listener_code[] = {0x91087000, 0xf9400000};      // add x0, x0, #0x21c; ldr x0, [x0]
    static const uint32_t playing_code[] = {0x39480001, 0x35000081};       // ldrb w1, [x0, #0x200]; cbnz
    if (!play || !update || !sound_listener || !listener_3d_freq || !sound_playing || !al_source_f || !mp3_streams ||
        memcmp(play, play_code, sizeof play_code) || memcmp(update, update_code, sizeof update_code) ||
        memcmp((void*)listener_3d_freq, freq_code, sizeof freq_code) || memcmp((void*)sound_listener, listener_code, sizeof listener_code) ||
        memcmp((void*)sound_playing, playing_code, sizeof playing_code) ||
        hook_symbol_size(g_libName, "mp3Stream") != 16 * sizeof(void*) ||
        hook_symbol_size(g_libName, "_ZN7S_Sound15playSoundBufferEv") < 64 || hook_symbol_size(g_libName, "_ZN7S_Sound19updateSoundSettingsEv") < 64) {
        LOG("MPVR_BT_PITCH_DEV8: audio functions do not match the supported library; weapon sounds keep the native pitch");
        return;
    }
    if (!hook_trampoline(play, (void*)hk_sound_play, (void**)&orig_sound_play)) { LOG("MPVR_BT_PITCH_DEV8: hook failed"); return; }
    if (!hook_trampoline(update, (void*)hk_sound_update, (void**)&orig_sound_update)) { LOG("MPVR_BT_PITCH_DEV8: update hook failed; pitch set at start only"); }
    s_pitch = true;
    LOG("MPVR_BT_PITCH_DEV8: weapon shot / pump sounds follow the Bullet Time listener pitch (ORIGINAL and NEW)");
}

bool pending() { return s_started && (requested > 0.5f) != s_wanted; }
bool unavailable() { return s_wanted && (s_failed || (s_bankSeen && !s_applied)); }
}  // namespace weapon_sounds
