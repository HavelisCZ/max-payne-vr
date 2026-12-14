// MPVR_WRIST_HUD_DEV23: a small HUD panel on the wrist (health, ammo, painkillers, weapon), drawn with the VR hands (vr_hands.h).
// Included only by vr_hands.h (game.cpp, one translation unit). The values are the game's own: X_Character::getNormalizedHealth / getPainkillerCount,
// X_WeaponArsenal::getAmmoInClips / getActiveWeaponInventory -> X_WeaponInventory::getPocketAmmo, getActiveWeaponID / getWeaponIDByName (all resolved by
// name with dlsym; every one checked before use). The 256 x 128 RGBA picture is redrawn and uploaded only when a shown value changes; nothing is allocated
// per frame. The classic 2D HUD is left exactly as it is (hiding its parts is a separate, later step).
#pragma once
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "menu_font.h"

bool g_whPreview1140 = false; float g_whPlace1140 = 0.f;   /* MPVR_WRIST_ANCHOR_1140 */
float g_whLift1138[2] = {4.f, 5.f}, g_whAlong1138[2] = {10.f, 10.f};   /* MPVR_WRIST_ONTOP_1139: the start of the sleeve */   /* MPVR_WRIST_SLEEVE_1138: [0] suit, [1] leather jacket; index x 0.5 cm */
extern float g_outfit1594, g_handsModel, g_bodyCoat;
float g_wristHudMode = 0.f;   // 0 WRIST HUD, 1 CLASSIC HUD (wrist panel off), 2 OFF (wrist panel off; the classic HUD is not touched yet)
float g_wristHudHand = 0.f;   // 0 left wrist, 1 right wrist
float g_wristHudVis = 0.f;    // 0 always visible, 1 wrist glance (only while the wrist faces the eyes)

namespace wristhud {
constexpr int TW = 256, TH = 128;
static uint32_t px[TW * TH];
static GLuint tex;
static bool apiOk, apiTried;

struct Api {
    void* (*player)();
    float (*health)(const void*);
    int (*painkillers)(const void*);
    void* (*arsenal)(const void*);
    int (*clips)(const void*);
    void* (*inventory)(const void*);
    int (*pocket)(const void*);
    int (*activeId)(const void*);
    int (*idByName)(const void*, const char*);
};
static Api A;

struct Shown { bool valid; int health, clip, pocket, pk, weapon; };
static Shown shown{false, -1, -1, -1, -1, -2};

static bool api() {
    static double t1142 = -100.0; if (apiTried && (apiOk || now_s() - t1142 < 2.0)) return apiOk;   /* MPVR_WRIST_RETRY_1142: not found = asked again every 2 s */
    const bool first1142 = !apiTried; t1142 = now_s(); apiTried = true;
    *(void**)&A.player = dlsym(g_lib, "_Z25Helper_GetPlayerCharacterv");
    *(void**)&A.health = dlsym(g_lib, "_ZNK11X_Character19getNormalizedHealthEv");
    *(void**)&A.painkillers = dlsym(g_lib, "_ZNK11X_Character18getPainkillerCountEv");
    *(void**)&A.arsenal = dlsym(g_lib, "_ZNK11X_Character16getWeaponArsenalEv");
    *(void**)&A.clips = dlsym(g_lib, "_ZNK15X_WeaponArsenal14getAmmoInClipsEv");
    *(void**)&A.inventory = dlsym(g_lib, "_ZNK15X_WeaponArsenal24getActiveWeaponInventoryEv");
    *(void**)&A.pocket = dlsym(g_lib, "_ZNK17X_WeaponInventory13getPocketAmmoEv");
    *(void**)&A.activeId = dlsym(g_lib, "_ZNK15X_WeaponArsenal17getActiveWeaponIDEv");
    *(void**)&A.idByName = dlsym(g_lib, "_ZNK15X_WeaponArsenal17getWeaponIDByNameEPKc");
    apiOk = A.player && A.health && A.painkillers && A.arsenal && A.clips && A.inventory && A.pocket && A.activeId && A.idByName;
    if (first1142 || apiOk) LOG("MPVR_WRIST_HUD_DEV23: game values %s", apiOk ? "found" : "MISSING - asked again every 2 s (MPVR_WRIST_RETRY_1142)");
    return apiOk;
}

// weapon names as the game knows them (vr_weapon_test.h) -> what the panel shows; kind 0 = clip + pocket, 1 = thrown (count), 2 = melee
struct Weapon { const char* game; const char* label; int kind; };
static const Weapon kWeapons[] = {
    {"beretta", "BERETTA", 0}, {"berettadual", "DUAL BERETTAS", 0}, {"deserteagle", "DESERT EAGLE", 0}, {"sawedshotgun", "SAWED-OFF", 0},
    {"pumpshotgun", "PUMP SHOTGUN", 0}, {"jackhammer", "JACKHAMMER", 0}, {"ingram", "INGRAM", 0}, {"ingramdual", "DUAL INGRAMS", 0},
    {"mp5", "COLT COMMANDO", 0}, {"sniper", "SNIPER RIFLE", 0}, {"m79", "M79", 0}, {"grenade", "GRENADES", 1}, {"molotov", "MOLOTOVS", 1},
    {"baseballbat", "BASEBALL BAT", 2}, {"leadpipe", "LEAD PIPE", 2}};
static const Weapon* weapon_of(const void* arsenal, int id) {
    static const void* cachedArsenal;
    static int ids[sizeof(kWeapons) / sizeof(*kWeapons)];
    if (arsenal != cachedArsenal) {   // ids are per arsenal: looked up once, not per frame
        cachedArsenal = arsenal;
        for (size_t i = 0; i < sizeof(kWeapons) / sizeof(*kWeapons); i++) ids[i] = A.idByName(arsenal, kWeapons[i].game);
    }
    for (size_t i = 0; i < sizeof(kWeapons) / sizeof(*kWeapons); i++) if (id >= 0 && ids[i] == id) return &kWeapons[i];
    return nullptr;
}

// ---- drawing into px (top row first, 0xAABBGGRR) ----
static inline uint32_t rgba(int r, int g, int b, int a) { return uint32_t(r) | uint32_t(g) << 8 | uint32_t(b) << 16 | uint32_t(a) << 24; }
static void blend(int x, int y, int r, int g, int b, float a) {   // "over" with the panel's own alpha
    if (x < 0 || y < 0 || x >= TW || y >= TH || a <= 0.f) return;
    uint32_t& d = px[y * TW + x];
    const float da = float(d >> 24) / 255.f, oa = a + da * (1.f - a);
    if (oa <= 0.f) return;
    auto ch = [&](int s, int sh) { return int((s * a + float((d >> sh) & 255) * da * (1.f - a)) / oa + .5f); };
    d = rgba(ch(r, 0), ch(g, 8), ch(b, 16), int(oa * 255.f + .5f));
}
static void rect(int x0, int y0, int x1, int y1, int r, int g, int b, float a) {
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) blend(x, y, r, g, b, a);
}
static float text_width(const char* s, float scale) { return menu_font::width(s, scale); }
static void text(float x, int y, float scale, int r, int g, int b, const char* s) {   // box-filtered glyphs of the menu font
    const auto& at = menu_font::atlas();
    for (const char* p = s; *p;) {
        const int gl = menu_font::glyph(menu_font::next(p)), gx = (gl % 16) * 32, gy = (gl / 16) * 36;
        const int w = int(ceilf(32 * scale)), h = int(ceilf(36 * scale));
        for (int dy = 0; dy < h; dy++) for (int dx = 0; dx < w; dx++) {
            const float sx0 = dx / scale, sx1 = (dx + 1) / scale, sy0 = dy / scale, sy1 = (dy + 1) / scale;
            float sum = 0.f; int cnt = 0;
            for (int sy = int(sy0); sy < int(ceilf(sy1)) && sy < 36; sy++) for (int sx = int(sx0); sx < int(ceilf(sx1)) && sx < 32; sx++) { sum += at[(gy + sy) * kMenuAtlasW + gx + sx]; cnt++; }
            if (cnt) blend(int(x) + dx, y + dy, r, g, b, sum / cnt / 255.f);
        }
        x += kMenuAdvances[gl] * scale;
    }
}
static void pill(int x, int y) {   // a small white / red capsule
    for (int yy = 0; yy < 14; yy++) for (int xx = 0; xx < 30; xx++) {
        const float fx = xx + .5f, cx = fx < 7.f ? 7.f : fx > 23.f ? 23.f : fx, dx = fx - cx, dy = yy + .5f - 7.f;
        const float d = sqrtf(dx * dx + dy * dy);
        if (d > 7.f) continue;
        const float a = d > 6.f ? 7.f - d : 1.f;
        if (xx < 15) blend(x + xx, y + yy, 235, 235, 235, a); else blend(x + xx, y + yy, 200, 30, 30, a);
    }
}
static void redraw(const Shown& s, const Weapon* w) {
    for (int i = 0; i < TW * TH; i++) px[i] = 0;
    // background: dark, slightly transparent, rounded corners
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
        const float rx = x < 10 ? 10.f - x : x > TW - 11 ? float(x - (TW - 11)) : 0.f, ry = y < 10 ? 10.f - y : y > TH - 11 ? float(y - (TH - 11)) : 0.f;
        const float d = sqrtf(rx * rx + ry * ry);
        if (d > 10.f) continue;
        const bool edge = d > 8.6f || x == 0 || y == 0 || x == TW - 1 || y == TH - 1;
        if (edge) blend(x, y, 210, 210, 210, .45f); else blend(x, y, 12, 12, 16, .66f);
    }
    // HEALTH: label + bar
    const bool low = s.health < 30;
    text(12, 8, .5f, low ? 255 : 230, low ? 70 : 230, low ? 60 : 230, "HEALTH");
    rect(96, 12, 244, 28, 60, 14, 14, .9f);
    rect(96, 12, 96 + (148 * (s.health < 0 ? 0 : s.health > 100 ? 100 : s.health)) / 100, 28, low ? 255 : 200, low ? 40 : 28, low ? 40 : 28, 1.f);
    // AMMO: weapon name and the numbers
    text(12, 40, .45f, 175, 175, 180, w ? w->label : "");
    char buf[48];
    if (!w || w->kind == 0) snprintf(buf, sizeof buf, "%d | %d", s.clip < 0 ? 0 : s.clip, s.pocket < 0 ? 0 : s.pocket);
    else if (w->kind == 1) snprintf(buf, sizeof buf, "x %d", s.pocket < 0 ? 0 : s.pocket);
    else snprintf(buf, sizeof buf, "-");
    const bool empty = (!w || w->kind != 2) && s.clip == 0 && s.pocket == 0;
    text(12, 58, .78f, empty ? 255 : 245, empty ? 70 : 245, empty ? 60 : 245, buf);
    text(TW - 12 - text_width("AMMO", .45f), 40, .45f, 175, 175, 180, "AMMO");
    // PAINKILLERS
    pill(12, 104);
    snprintf(buf, sizeof buf, "x %d", s.pk < 0 ? 0 : s.pk);
    text(50, 98, .55f, 245, 245, 245, buf);
    text(TW - 12 - text_width("PAINKILLERS", .45f), 100, .45f, 175, 175, 180, "PAINKILLERS");
}

// Reads the game's values; redraws / uploads only on a change. False: nothing to show (no player, values not found).
static bool update() {
    const bool ok1142 = api(); if (!ok1142 && !::g_whPreview1140) return false;
    const void* player = ok1142 ? A.player() : nullptr;
    if (!player && !::g_whPreview1140) return false;   /* MPVR_WRIST_ANCHOR_1140: in the menu: sample values */
    const void* ars = player ? A.arsenal(player) : nullptr;
    Shown s{true, -1, -1, -1, -1, -1};
    const float h = player ? A.health(player) : 1.f;
    s.health = int(h * 100.f + .5f);
    s.pk = player ? A.painkillers(player) : 0;
    const Weapon* w = nullptr;
    if (ars) {
        s.weapon = A.activeId(ars);
        s.clip = A.clips(ars);
        const void* inv = A.inventory(ars);
        s.pocket = inv ? A.pocket(inv) : -1;
        w = weapon_of(ars, s.weapon);
    }
    if (!tex) {
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, TW, TH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        shown.valid = false;
        LOG("MPVR_WRIST_HUD_DEV23: wrist HUD texture %dx%d", TW, TH);
    }
    if (!shown.valid || s.health != shown.health || s.clip != shown.clip || s.pocket != shown.pocket || s.pk != shown.pk || s.weapon != shown.weapon) {
        shown = s;
        redraw(s, w);
        glBindTexture(GL_TEXTURE_2D, tex);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);   // restored by vrhands::State
        glPixelStorei(GL_UNPACK_SKIP_ROWS, 0); glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, TW, TH, GL_RGBA, GL_UNSIGNED_BYTE, px);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    return true;
}
}   // namespace wristhud
