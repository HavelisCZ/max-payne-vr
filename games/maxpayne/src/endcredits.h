// MPVR_ENDCREDITS_DEV305: Player's Journey Credits. When the game is finished (any difficulty: the engine's MaxPayne_GameMode receives
// SendEndOfGameMessages), the end is remembered in <root>/mpvr_endcredits_pending.txt. The original ending, its scenes and the game's own credits run
// as before; the next time the VR main menu is up, the house goes dark and a big 2D screen in front of the player plays the recorded firefights of the
// chapter books (chapvid.h: the same files, read only, never copied or deleted), in story order (chapter, then firefight 1 / 2 / 3), one after another
// with the book's cinematic entrance and a fade through black. The credits roll over them (YOUR JOURNEY THROUGH THE NIGHTMARE, the project's
// credits and thanks) on a soft dark band. Videos shorter than the roll loop; longer ones keep playing after it and the sequence ends with the last
// one. No videos: the credits roll on the dark screen. The trigger (twice) returns to the menu at any time. One decoder, one video at a time.
// DEV306: in Max's house the screen takes the place of the title and the menu above the fireplace, and the player is seated in the middle at the back
// of the room facing it (other menu environments: a screen 3 m ahead in a dark room). DEV page ENCOUNTERS > SIMULATE GAME END: switched on, it fires
// when the VR menu closes: the end of the game is armed and a running level returns to the main menu, where the credits start.
// Test: SIMULATE GAME END, or create the pending file by hand (adb) and open the main menu.
#pragma once
#include <atomic>

float g_simEnd = 0.f;   // DEV306: ENCOUNTERS > SIMULATE GAME END (not saved)
#include "credits_font1107.h"
void menu_tree_dev_call();   /* MPVR_REL_MENU_1000 */
namespace endcredits {
static std::atomic<bool> s_pending{false};
static bool s_checked, s_on, s_failed, s_house;
static double s_t0, s_endAt = -1.0, s_vEndAt = -1.0, s_skipArm = -1.0;
static std::vector<std::string> s_files, s_labels;
static int s_cur = -1, s_errors;
static bool s_passDone, s_creditsDone, s_trigPrev = true;
static float s_c[3], s_r[3], s_n[3], s_w = 3.2f, s_h = 2.0f;   // the screen: centre, right, toward the viewer (scene space in the house, else tracking space), size
static GLuint s_qprog, s_bprog, s_vao, s_rollTex, s_capTex;
static GLint q_ev, q_c, q_r, q_u, q_t, q_scroll, q_win, q_h, q_dark, q_a, q_edge, q_solid, b_a;
static int s_rollH, s_capKey = -2;
static std::string s_capText;
static const float kDist = 3.0f, kSpeed = 55.f, kRollW = 768.f;   // every screen is 16:10
static bool s_alone = false, s_layer = false; static GLuint s_lprog; static float s_strip = 0.4f, s_win = 1200.f;   /* MPVR_CREDITS_SHARP_1107: the text column: part of the screen width, its height in texels */

static void pending_path(char* b, size_t n) { snprintf(b, n, "%s/mpvr_endcredits_pending.txt", g_root); }
static void arm(const char* why) {
    s_pending = true;
    if (!strstr(why, "DEV")) { char q[700]; snprintf(q, sizeof q, "%s/mpvr_game_finished.txt", g_root); if (FILE* f = fopen(q, "w")) { fprintf(f, "%s\n", why); fclose(f); } ::menu_tree_dev_call(); }   /* MPVR_REL_MENU_1000: finished -> the encounters row shows */   /* DEV1008: the secret maps */
    char p[700]; pending_path(p, sizeof p);
    if (FILE* f = fopen(p, "w")) { fprintf(f, "%s\n", why); fclose(f); }
    LOG("MPVR_ENDCREDITS_DEV305: END OF GAME (%s): the journey credits play when the main menu is up", why);
}
static void collect() {   // the book videos in story order; a missing or broken file is simply not there
    s_files.clear(); s_labels.clear();
    for (unsigned i = 0; i < kMissionCount; i++)
        for (int idx = 1; idx <= 3; idx++) {
            const std::string p = chapvid::file_for(kMissions[i].id, idx);
            if (!chapvid::file_ok(p)) continue;
            std::string l = kMissions[i].label; const size_t c = l.find(", "); if (c != std::string::npos) l.replace(c, 2, "  -  ");
            s_files.push_back(p); s_labels.push_back(l);
        }
    LOG("MPVR_ENDCREDITS_DEV305: %zu recorded firefights found for the credits", s_files.size());
}

// ---- pictures: the roll (rendered once) and the caption line ----
static void to_tex(GLuint& t, const cinemenu_ui::Canvas& cv) {
    std::vector<uint8_t> px((size_t)cv.w * cv.h * 4);
    for (size_t i = 0; i < px.size(); i++) px[i] = (uint8_t)(fminf(1.f, fmaxf(0.f, cv.c[i])) * 255.f + 0.5f);   // premultiplied
    GLint pt, pa, pp; glGetIntegerv(GL_TEXTURE_BINDING_2D, &pt); glGetIntegerv(GL_UNPACK_ALIGNMENT, &pa); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pp);
    glActiveTexture(GL_TEXTURE0); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (t) glDeleteTextures(1, &t);
    glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, cv.w, cv.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, pa); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pp); glBindTexture(GL_TEXTURE_2D, pt);
}
static std::string up(const std::string& s) { std::string r = s; for (char& c : r) if (c >= 'a' && c <= 'z') c -= 32; return r; }
static void centred(cinemenu_ui::Canvas& cv, const std::string& s, int y, float sc, bool bright, float op) {
    const cinemenu_ui::Font& f = *g_cmFont; const std::string t = up(s);
    float w = cinemenu_ui::text_width(f, t.c_str()) * sc; if (w > cv.w - 40) { sc *= (cv.w - 40) / w; w = cv.w - 40.f; }
    cinemenu_ui::draw_text(cv, f, bright, t.c_str(), (int)((cv.w - w) * 0.5f), y, op, sc);
}
struct Line { const char* s; float sc; bool bright; int gapAfter; };
static const Line kRoll[] = {
    {"SPECIAL THANKS", 0.6f, false, 8}, {"GANDORK VONWOWERSTEIN", 1.0f, true, 6}, {"CREATOR OF THE ORIGINAL MAX PAYNE VR", 0.55f, false, 14}, {"WITHOUT YOU, THIS PROJECT", 0.65f, true, 2}, {"WOULD NEVER HAVE EXISTED", 0.65f, true, 10}, {"GITLAB.COM/GANDORK", 0.45f, false, 120},
    {"SPECIAL THANKS", 0.6f, false, 8}, {"NEO_MINIGAN", 1.0f, true, 6}, {"FOR THE MAGNIFICENT MODEL OF MAX PAYNE'S HOUSE", 0.55f, false, 2}, {"THAT BROUGHT OUR INTERACTIVE VR MENU TO LIFE", 0.55f, false, 14}, {"MAX PAYNE HOUSE MAP REMAKE  (CC BY 4.0)", 0.45f, false, 120},
    {"SPECIAL THANKS", 0.6f, false, 8}, {"THE LOCALIZATION AUTHORS", 0.9f, true, 6}, {"FOR LETTING PLAYERS LIVE THIS STORY", 0.55f, false, 2}, {"IN THEIR OWN LANGUAGE", 0.55f, false, 14}, {"CZECH TRANSLATION: M.I.D. & AJANTIS", 0.5f, true, 2}, {"OFFICIAL LOCALIZATIONS REPACK", 0.5f, true, 2}, {"NEXUSMODS.COM/MAXPAYNE/MODS/24", 0.45f, false, 140},   /* MPVR_CREDITS_THANKS_1100 */
    {"YOUR JOURNEY", 1.15f, true, 4}, {"THROUGH THE NIGHTMARE", 1.15f, true, 70},
    {"MP:N", 1.0f, true, 90},
    {"CREATED BY", 0.5f, false, 4}, {"HAVELISKYWALKER", 0.8f, true, 60},
    /* MPVR_CREDITS_ALL_1105 */
    {"3D MODELS", 0.9f, true, 4}, {"THANK YOU FOR SHARING YOUR WORK", 0.45f, false, 34},
    {"SERVARETUR", 0.6f, true, 0}, {"MOSSBERG 590A1 SHOTGUN", 0.42f, false, 18},
    {"BAMENWO05  (BAMEN)", 0.6f, true, 0}, {"FPS ARMS", 0.42f, false, 18},
    {"BALAGANILA", 0.6f, true, 0}, {"M79 GRENADE LAUNCHER", 0.42f, false, 18},
    {"GINTOKI1234", 0.6f, true, 0}, {"UZI", 0.42f, false, 18},
    {"ELIZION", 0.6f, true, 0}, {"DESERT EAGLE", 0.42f, false, 18},
    {"EMRAN.BAYATI", 0.6f, true, 0}, {"BERETTA M9", 0.42f, false, 18},
    {"KENNETHTZH", 0.6f, true, 0}, {"AKM ASSAULT RIFLE", 0.42f, false, 18},
    {"BARCODEGAMES", 0.6f, true, 0}, {"M4 ASSAULT RIFLE", 0.42f, false, 18},
    {"ELLIOTGRIFFITHS24", 0.6f, true, 0}, {"M1014 AUTOMATIC SHOTGUN", 0.42f, false, 18},
    {".ARTHUR", 0.6f, true, 0}, {"REVOLVER .357 MAGNUM", 0.42f, false, 18},
    {"ARTHUR NICAISE", 0.6f, true, 0}, {"MOSIN NAGANT M91/30", 0.42f, false, 18},
    {"ALEXANDER_OVELAR  (BURNER)", 0.6f, true, 0}, {"SNIPER RIFLE", 0.42f, false, 18},
    {"ROTTENDESIGN3D", 0.6f, true, 0}, {"WEAPON ATTACHMENTS", 0.42f, false, 18},
    {"OAK12384", 0.6f, true, 0}, {"RUSSIAN F1 GRENADE", 0.42f, false, 18},
    {"CJSAVAGE56  (SHAGGY6736)", 0.6f, true, 0}, {"MOLOTOV COCKTAIL", 0.42f, false, 18},
    {"LILIUMLETIFER", 0.6f, true, 0}, {"ANIMATED MOLOTOV COCKTAIL", 0.42f, false, 18},
    {"ALBISLUNAR", 0.6f, true, 0}, {"STYLISH LIGHTER", 0.42f, false, 18},
    {"LUMOIZE", 0.6f, true, 0}, {"AMMO BOX", 0.42f, false, 18},
    {"AMONGMODELS", 0.6f, true, 0}, {"TRASH CAN", 0.42f, false, 18},
    {"GRAHAM.JOLLIFFE", 0.6f, true, 0}, {"TABLE AND CHAIRS", 0.42f, false, 18},
    {"AIZITY", 0.6f, true, 0}, {"TABLE AND CHAIRS, CONVERSION", 0.42f, false, 18},
    {"YANNICK DEHARO", 0.6f, true, 0}, {"ANIMATED FIRE", 0.42f, false, 18},
    {"YANIX", 0.6f, true, 0}, {"SONY DISCMAN D-181", 0.42f, false, 18},
    {"INNERSCENE", 0.6f, true, 0}, {"PILL BOTTLE", 0.42f, false, 18},
    {"BRANDON WESTLAKE  (DR.BADASS2142)", 0.6f, true, 0}, {"GUN CABINET", 0.42f, false, 18},
    {"GAMEGA", 0.6f, true, 0}, {"CONTROLS POSTERS", 0.42f, false, 90},
    {"VISUAL EFFECTS", 0.9f, true, 34},
    {"BRACKEYS", 0.6f, true, 0}, {"VFX BUNDLE", 0.42f, false, 18},
    {"PICSTER", 0.6f, true, 0}, {"VFX BUNDLE", 0.42f, false, 18},
    {"KENNEY", 0.6f, true, 0}, {"VFX BUNDLE", 0.42f, false, 18},
    {"THOMAS ICHE", 0.6f, true, 0}, {"VFX BUNDLE", 0.42f, false, 18},
    {"CODEMANU", 0.6f, true, 0}, {"VFX BUNDLE", 0.42f, false, 90},
    {"SOUNDS", 0.9f, true, 34},
    {"ZOTT820", 0.6f, true, 0}, {"PUMP ACTION SHOTGUN SOUND / FREESOUND", 0.42f, false, 18},
    {"KING OF THE CHRISTMAS", 0.6f, true, 0}, {"FIREPLACE SOUND / PIXABAY", 0.42f, false, 18},
    {"NIOCZKUS", 0.6f, true, 0}, {"HOLSTER PISTOL", 0.42f, false, 18},
    {"VALENTINPETITEAU", 0.6f, true, 0}, {"BOTTLE GLASS LIQUID", 0.42f, false, 18},
    {"J1987", 0.6f, true, 0}, {"PUT ITEM", 0.42f, false, 18},
    {"SFXMINT.COM", 0.6f, true, 0}, {"SHOTGUN SHELL INSERT", 0.42f, false, 18},
    {"GFL7", 0.6f, true, 0}, {"HANDGUN MAGAZINE RELOAD", 0.42f, false, 18},
    {"SEROUTONIN--DEPRIVED", 0.6f, true, 0}, {"UZI RELOAD", 0.42f, false, 18},
    {"AJOYCE86", 0.6f, true, 0}, {"REVOLVER COCKING", 0.42f, false, 18},
    {"JACKTHEMURRAY", 0.6f, true, 0}, {"PISTOL SLIDE", 0.42f, false, 18},
    {"BUDGETPIXEL AI", 0.6f, true, 0}, {"REVOLVER CYLINDER, SHOTGUN PUMP RACK", 0.42f, false, 18},
    {"PIXABAY", 0.6f, true, 0}, {"SOUND EFFECTS", 0.42f, false, 18},
    {"FREESOUND.ORG", 0.6f, true, 0}, {"SOUND EFFECTS", 0.42f, false, 90},
    {"FONTS AND LIBRARIES", 0.9f, true, 34},
    {"SEAN BARRETT", 0.6f, true, 0}, {"STB_IMAGE", 0.42f, false, 18},
    {"THE KHRONOS GROUP", 0.6f, true, 0}, {"OPENXR LOADER", 0.42f, false, 18},
    {"DEJAVU FONTS TEAM", 0.6f, true, 0}, {"DEJAVU SANS FONT", 0.42f, false, 18},
    {"THE NOTO PROJECT AUTHORS", 0.6f, true, 0}, {"NOTO SANS FONT", 0.42f, false, 90},
    {"AND EVERYONE WHO SHARES THEIR WORK FREELY", 0.5f, true, 4}, {"LICENCES AND LINKS: THIRD_PARTY_CREDITS.TXT IN THE APP", 0.42f, false, 100},
    {"CITY SKYLINE", 0.5f, false, 4}, {"CITY AT NIGHT LOW POLY SKYSCRAPERS", 0.6f, true, 2}, {"SKETCHFAB", 0.55f, false, 60},
    {"MAX PAYNE", 0.5f, false, 4}, {"REMEDY ENTERTAINMENT", 0.75f, true, 2}, {"ROCKSTAR GAMES", 0.75f, true, 90},
    {"THE FIREFIGHTS", 0.5f, false, 4}, {"PLAYED AND RECORDED BY YOU", 0.8f, true, 120},
    {"THANK YOU FOR PLAYING", 1.0f, true, 0},
};
/* MPVR_CREDITS_SHARP_1107: own text renderer: coverage + brightness, two bytes a pixel, wrapped to the column */
struct Pic { int w, h; std::vector<uint8_t> c; Pic(int w_, int h_) : w(w_), h(h_), c((size_t)w_ * h_ * 2, 0) {} };
static const std::vector<uint8_t>& cf_atlas() { static const std::vector<uint8_t> a = [] { std::vector<uint8_t> v; v.reserve((size_t)kCfW * 16 * kCfH * 4); for (size_t i = 0; i + 1 < sizeof kCfRle; i += 2) v.insert(v.end(), kCfRle[i], kCfRle[i + 1]); return v; }(); return a; }
static int cf_g(char ch) { if (ch >= 'a' && ch <= 'z') ch -= 32; return ch >= 32 && ch < 96 ? ch - 32 : '?' - 32; }
static float cf_width(const std::string& s, float em) { float w = 0; for (char ch : s) w += kCfAdv[cf_g(ch)]; return w * em / kCfEm; }
static void cf_text(Pic& p, const std::string& s, float x, int y, float em, bool bright, float op) {
    const std::vector<uint8_t>& A = cf_atlas(); const int aw = kCfW * 16; const float inv = kCfEm / em;
    auto at = [&](int g, int X, int Y) -> float { return X < 0 || Y < 0 || X >= kCfW || Y >= kCfH ? 0.f : A[(size_t)((g / 16) * kCfH + Y) * aw + (g % 16) * kCfW + X]; };
    auto smp = [&](int g, float sx, float sy) { const int X = (int)floorf(sx), Y = (int)floorf(sy); const float fx = sx - X, fy = sy - Y; return (at(g, X, Y) * (1 - fx) + at(g, X + 1, Y) * fx) * (1 - fy) + (at(g, X, Y + 1) * (1 - fx) + at(g, X + 1, Y + 1) * fx) * fy; };
    for (char ch : s) {
        const int g = cf_g(ch), x0 = (int)floorf(x) - 4, x1 = (int)(x + kCfW / inv) + 1, h = (int)(kCfH / inv) + 1;
        if (g) for (int dy = 0; dy < h; dy++) for (int X = x0; X < x1; X++) {
            if (X < 0 || X >= p.w || y + dy < 0 || y + dy >= p.h) continue;
            float a = 0; for (int k = 0; k < 4; k++) a += smp(g, (X + 0.25f + 0.5f * (k & 1) - x) * inv + 4 * 0.9f - 0.5f, (dy + 0.25f + 0.5f * (k >> 1)) * inv - 0.5f);
            a *= 0.25f * op; if (a < 1.f) continue;
            uint8_t* d = &p.c[((size_t)(y + dy) * p.w + X) * 2]; const uint8_t v = (uint8_t)(a > 255.f ? 255.f : a); if (v > d[0]) { d[0] = v; d[1] = bright ? v : 0; }
        }
        x += kCfAdv[g] / inv;
    }
}
static void to_tex2(GLuint& t, const Pic& p) {
    GLint pt, pa, pp; glGetIntegerv(GL_ACTIVE_TEXTURE, &pa); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pt); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pp);
    GLint al; glGetIntegerv(GL_UNPACK_ALIGNMENT, &al); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (t) glDeleteTextures(1, &t);
    glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, GL_RG8, p.w, p.h, 0, GL_RG, GL_UNSIGNED_BYTE, p.c.data()); glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glTexParameterf(GL_TEXTURE_2D, 0x84FE, 4.f);
    glPixelStorei(GL_UNPACK_ALIGNMENT, al); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pp); glBindTexture(GL_TEXTURE_2D, pt); glActiveTexture(pa);
}
static float roll_em(float sc) { const float e = sc * 100.f; return e < 47.f ? 47.f : e > 74.f ? 74.f : e; }
static void roll_wrap1(const char* str, float em, float lim, std::vector<std::string>& out) {   /* words to lines of the column; a word never breaks */
    std::string s = str, cur; size_t i = 0;
    while (i < s.size()) {
        size_t e = s.find(' ', i); if (e == std::string::npos) e = s.size(); const std::string w = s.substr(i, e - i); i = e + 1; if (w.empty()) continue;
        const std::string n = cur.empty() ? w : cur + " " + w; if (!cur.empty() && cf_width(n, em) > lim) { out.push_back(cur); cur = w; } else cur = n;
    }
    if (!cur.empty()) out.push_back(cur);
}
static void roll_wrap(const char* str, float em, std::vector<std::string>& out) {   /* balanced: the narrowest column with the same number of lines */
    roll_wrap1(str, em, kRollW - 36.f, out); if (out.size() < 2) return;
    for (float lim = kRollW - 52.f; lim > 150.f; lim -= 16.f) { std::vector<std::string> t; roll_wrap1(str, em, lim, t); if (t.size() != out.size()) break; out = t; }
}
static bool render_roll() {
    if (!g_cmFont || !g_cmFont->ok) return false;
    int y = 20, h = 0; Pic* pic = nullptr; GLint mt = 8192; glGetIntegerv(GL_MAX_TEXTURE_SIZE, &mt);
    for (int pass = 0; pass < 2; pass++) {
        y = 20;
        for (const Line& l : kRoll) {
            const float em = roll_em(l.sc); std::vector<std::string> L; roll_wrap(l.s, em, L);
            for (const std::string& s : L) { float e = em, w = cf_width(s, e); if (w > kRollW - 36.f) { e *= (kRollW - 36.f) / w; w = kRollW - 36.f; } if (pic) cf_text(*pic, s, (kRollW - w) * 0.5f, y, e, l.bright, 1.f); y += (int)(em * 1.2f); }
            y += (int)(l.gapAfter * 1.6f);
        }
        if (!pass) { h = y + 40; if (h > mt) { LOG("MPVR_CREDITS_SHARP_1107: the roll is %d px, cut to %d", h, mt); h = mt; } pic = new Pic((int)kRollW, h); }
    }
    to_tex2(s_rollTex, *pic); delete pic; s_rollH = h;
    LOG("MPVR_CREDITS_SHARP_1107: credits roll ready (%d x %d px, %.0f s)", (int)kRollW, h, (h + s_win) / kSpeed);
    return true;
}
static void render_caption(const std::string& left, const std::string& right) {
    Pic p(1024, 72); const std::string& s = right.empty() ? left : right; float em = 46.f, w = cf_width(s, em); if (w > 980.f) { em *= 980.f / w; w = 980.f; }
    if (!s.empty()) cf_text(p, s, right.empty() ? 20.f : (1024.f - w) * 0.5f, 8, em, !right.empty(), 1.f);   /* the trigger hint takes the place of the chapter's name */
    to_tex2(s_capTex, p);
}
static bool gl_init() {
    if (s_qprog || s_failed) return s_qprog != 0;
    auto prog = [](const char* vs, const char* fs) {
        GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
        GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f);
        GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { glDeleteProgram(p); p = 0; } return p;
    };
    s_qprog = prog(R"(#version 300 es
uniform mat4 uEV; uniform vec3 uC,uR,uU; out vec2 vT;
void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0);
  vT=vec2(a.x*0.5+0.5,0.5-a.y*0.5); gl_Position=uEV*vec4(uC+uR*a.x+uU*a.y,1.0); })",
        R"(#version 300 es
precision highp float; in vec2 vT; uniform highp sampler2D uT; uniform float uScroll,uWin,uH,uDark,uA,uEdge; uniform vec4 uSolid; out vec4 o;
void main(){ if(uSolid.a>0.0){ o=uSolid*uA; return; }
  float py=uScroll-uWin+vT.y*uWin; vec2 uv=vec2(vT.x,py/uH); vec2 g=texture(uT,uv).rg; float sh=texture(uT,uv-vec2(0.004,3.0/uH)).r;
  float in1=step(0.0,py)*step(py,uH); vec3 tc=mix(vec3(0.80,0.72,0.56),vec3(0.98,0.96,0.91),g.r>0.001?clamp(g.g/g.r,0.0,1.0):0.0);
  vec4 t=vec4(tc*g.r,g.r+sh*0.85*(1.0-g.r))*in1;
  float e=mix(1.0,smoothstep(0.0,0.14,vT.y)*smoothstep(0.0,0.14,1.0-vT.y),uEdge); t*=e;
  float band=uDark*smoothstep(0.0,0.4,vT.x);
  o=vec4(t.rgb,t.a+band*(1.0-t.a))*uA; })");
    s_bprog = prog(R"(#version 300 es
void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0); gl_Position=vec4(a,0.0,1.0); })",
        R"(#version 300 es
precision mediump float; uniform float uA; out vec4 o; void main(){ o=vec4(0.0,0.0,0.0,uA); })");
    if (!s_qprog || !s_bprog) { s_failed = true; LOG("MPVR_ENDCREDITS_DEV305: shader failed, the journey credits are off"); return false; }
    q_ev = glGetUniformLocation(s_qprog, "uEV"); q_c = glGetUniformLocation(s_qprog, "uC"); q_r = glGetUniformLocation(s_qprog, "uR"); q_u = glGetUniformLocation(s_qprog, "uU");
    q_t = glGetUniformLocation(s_qprog, "uT"); q_scroll = glGetUniformLocation(s_qprog, "uScroll"); q_win = glGetUniformLocation(s_qprog, "uWin"); q_h = glGetUniformLocation(s_qprog, "uH");
    q_dark = glGetUniformLocation(s_qprog, "uDark"); q_a = glGetUniformLocation(s_qprog, "uA"); q_edge = glGetUniformLocation(s_qprog, "uEdge"); q_solid = glGetUniformLocation(s_qprog, "uSolid");
    b_a = glGetUniformLocation(s_bprog, "uA");
    glGenVertexArrays(1, &s_vao);
    return true;
}

// ---- the sequence ----
static void open_video(int i) {
    s_cur = i; s_vEndAt = -1.0;
    chapvid::play_start(s_files[i]);
    LOG("MPVR_ENDCREDITS_DEV305: video %d / %zu: %s", i + 1, s_files.size(), s_files[i].c_str());
}
static void seat(const HostStereoFrame& sf) {   // DEV306: the head to the middle of the back of the living room, facing the fireplace (scene -z)
    static const float cand[][2] = {{1.15f, -0.4f}, {1.15f, -0.9f}, {1.15f, 0.1f}, {0.6f, -0.4f}, {0.6f, -0.9f}, {1.15f, -1.4f}};
    cinemenu_rig::Rig& R = cinemenu_rig::r;
    const float f0 = R.floor0 + R.P[1]; int pick = -1;
    for (int i = 0; i < 6 && pick < 0; i++) { float y = f0; if (cinemenu_scene::walk_now(cand[i][0], cand[i][1], &y) && fabsf(y - f0) < 0.45f) pick = i; }
    if (pick < 0) { LOG("MPVR_ENDCREDITS_DEV306: no free place at the back of the room, the player stays in place"); return; }
    float ht[3]; cinemenu_rig::head_pos(sf, ht);
    R.theta = cinemenu_rig::head_yaw(sf.eye[0].quat);
    const float d[3] = {ht[0] - R.A[0], 0.f, ht[2] - R.A[2]}; float o[3]; cinemenu_rig::rot_y(-R.theta, d, o);
    R.P[0] = cand[pick][0] - o[0]; R.P[2] = cand[pick][1] - o[2];
    LOG("MPVR_ENDCREDITS_DEV306: seated at %.2f %.2f, facing the screen above the fireplace", cand[pick][0], cand[pick][1]);
}
static void begin(const HostStereoFrame& sf) {
    if (!gl_init()) { s_pending = false; return; }
    collect();
    if (!render_roll()) { LOG("MPVR_ENDCREDITS_DEV305: the menu font is not ready yet"); return; }
    s_house = cinemenu_house::s_env == 0 && cinemenu_house::s_state > 0 && cinemenu_rig::r.placed;
    if (s_house) {   // DEV306: over the fireplace, where the title and the menu are (the title is 4.8 m wide at z -7.90, centre x 1.15)
        s_w = 3.6f; s_h = 2.25f;
        const float c[3] = {1.15f, 0.30f, -7.84f}, r[3] = {1.f, 0.f, 0.f}, n[3] = {0.f, 0.f, 1.f};
        memcpy(s_c, c, 12); memcpy(s_r, r, 12); memcpy(s_n, n, 12);
        seat(sf);
    } else {
        s_w = 3.2f; s_h = 2.0f;
        float head[3]; for (int k = 0; k < 3; k++) head[k] = 0.5f * (sf.eye[0].pos[k] + sf.eye[1].pos[k]);
        const float* q = sf.eye[0].quat;   // the head's levelled forward and right at the start
        float fx = -(2 * (q[0] * q[2] + q[1] * q[3])), fz = -(1 - 2 * (q[0] * q[0] + q[1] * q[1]));
        const float l = sqrtf(fx * fx + fz * fz); if (l < 1e-4f) { fx = 0; fz = -1; } else { fx /= l; fz /= l; }
        s_n[0] = -fx; s_n[1] = 0; s_n[2] = -fz; s_r[0] = -fz; s_r[1] = 0; s_r[2] = fx;
        for (int k = 0; k < 3; k++) s_c[k] = head[k] - s_n[k] * kDist;
        s_c[1] -= 0.1f;
    }
    s_alone = s_files.empty(); s_strip = 0.35f; LOG("MPVR_CREDITS_RIGHT_1109: the column at the right edge, %.0f %% of the screen", s_strip * 100.f); s_win = kRollW * s_h / (s_strip * s_w);   /* MPVR_CREDITS_LAYER_1108 */
    chapvid::play_stop();   // a book video (none should run in the menu now)
    s_on = true; g_creditsOn = true; s_t0 = now_s(); s_endAt = -1.0; s_skipArm = -1.0; s_cur = -1; s_errors = 0; s_passDone = s_creditsDone = false; s_trigPrev = true; s_capKey = -2;
    LOG("MPVR_ENDCREDITS_DEV305: JOURNEY CREDITS START (%zu videos, %s)", s_files.size(), s_house ? "screen above the fireplace" : "screen ahead");
    if (!s_files.empty()) open_video(0);
}
static void finish_now() {
    chapvid::play_stop(); chapvid::s_pFadeMul = 1.f;
    if (s_rollTex) { glDeleteTextures(1, &s_rollTex); s_rollTex = 0; }
    if (s_capTex) { glDeleteTextures(1, &s_capTex); s_capTex = 0; }
    host_text_layer(nullptr, nullptr, 0.f, 0.f, 0.f, 0, 0); s_layer = false;
    s_on = false; g_creditsOn = false; s_pending = false;
    char p[700]; pending_path(p, sizeof p); remove(p);
    LOG("MPVR_ENDCREDITS_DEV305: JOURNEY CREDITS END, back in the main menu (the videos stay in the books)");
}
static float fade_all(double t) {
    float a = (float)fmin(1.0, (t - s_t0) / 1.5);
    if (s_endAt > 0.0) a = fminf(a, (float)fmax(0.0, 1.0 - (t - s_endAt) / 1.2));
    return a;
}
// Once per frame (eye 0): start when the menu is free, then the videos, the roll, the trigger. Returns true while the credits own the menu.
/* MPVR_CREDITS_LAYER_1108: the text column as a compositor layer (the eye buffer has too few pixels at 7.4 m) */
static void layer_draw() {
    const double t = now_s();
    glClearColor(0.f, 0.f, 0.f, 0.f); glClear(GL_COLOR_BUFFER_BIT);
    if (!s_rollTex || !s_lprog) return;
    glBindVertexArray(s_vao); glUseProgram(s_lprog); glBindTexture(GL_TEXTURE_2D, s_rollTex);
    auto U = [](const char* n) { return glGetUniformLocation(s_lprog, n); };
    glUniform1i(U("uT"), 0); glUniform1f(U("uScroll"), (float)fmax(0.0, (t - s_t0 - 2.0) * kSpeed)); glUniform1f(U("uWin"), s_win); glUniform1f(U("uH"), (float)s_rollH);
    glUniform1f(U("uDark"), s_alone ? 0.f : 0.72f); glUniform1f(U("uA"), fade_all(t));
    glDrawArrays(GL_TRIANGLES, 0, 6);
}
static void layer_frame() {
    static bool tried = false;
    if (!tried) {
        tried = true;
        const char* vs = "#version 300 es\nout vec2 vT; void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0); vT=vec2(a.x*0.5+0.5,0.5-a.y*0.5); gl_Position=vec4(a,0.0,1.0); }";
        const char* fs = "#version 300 es\nprecision highp float; in vec2 vT; uniform highp sampler2D uT; uniform float uScroll,uWin,uH,uDark,uA; out vec4 o;\n"
            "void main(){ float py=uScroll-uWin+vT.y*uWin; vec2 uv=vec2(vT.x,py/uH); vec2 g=texture(uT,uv).rg; float sh=texture(uT,uv-vec2(0.004,3.0/uH)).r;\n"
            "  float e=step(0.0,py)*step(py,uH)*smoothstep(0.0,0.12,vT.y)*smoothstep(0.0,0.12,1.0-vT.y); vec3 tc=mix(vec3(0.84,0.76,0.60),vec3(1.0,0.98,0.94),g.r>0.001?clamp(g.g/g.r,0.0,1.0):0.0);\n"
            "  float c=g.r*e; float under=1.0-(1.0-sh*0.85*e)*(1.0-uDark*smoothstep(0.0,0.4,vT.x)); float a=c+under*(1.0-c); o=vec4(a>0.001?tc*(c/a):vec3(0.0),a*uA); }";
        GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
        s_lprog = glCreateProgram(); glAttachShader(s_lprog, v); glAttachShader(s_lprog, f); glLinkProgram(s_lprog); glDeleteShader(v); glDeleteShader(f);
        GLint ok = 0; glGetProgramiv(s_lprog, GL_LINK_STATUS, &ok); if (!ok) { glDeleteProgram(s_lprog); s_lprog = 0; LOG("MPVR_CREDITS_LAYER_1108: shader failed, the text stays in the picture"); }
    }
    if (!s_lprog) { s_layer = false; return; }
    float c[3], yaw; const float off = (1.f - s_strip) * s_w * 0.5f;
    for (int k = 0; k < 3; k++) c[k] = s_c[k] + s_r[k] * off + s_n[k] * 0.01f;
    if (s_house) { const cinemenu_rig::Rig& R = cinemenu_rig::r; float d[3] = {c[0] - R.P[0], c[1] - R.P[1], c[2] - R.P[2]}, q[3]; cinemenu_rig::rot_y(R.theta, d, q); for (int k = 0; k < 3; k++) c[k] = q[k] + R.A[k]; yaw = R.theta; }
    else yaw = atan2f(s_n[0], s_n[2]);
    const bool was = s_layer; s_layer = host_text_layer(s_creditsDone ? nullptr : layer_draw, c, yaw, s_strip * s_w, s_h, 512, 900);
    if (s_layer != was) LOG("MPVR_CREDITS_LAYER_1108: the text %s (%.2f x %.2f m at %.2f %.2f %.2f, yaw %.2f)", s_layer ? "is an own layer in the display's resolution" : "layer is off", s_strip * s_w, s_h, c[0], c[1], c[2], yaw);
}
// Once per frame (eye 0): start when the menu is free, then the videos, the roll, the trigger. Returns true while the credits own the menu.
static bool update(const HostStereoFrame& sf) {
    if (!s_checked) { s_checked = true; char p[700]; pending_path(p, sizeof p); if (FILE* f = fopen(p, "r")) { fclose(f); s_pending = true; LOG("MPVR_ENDCREDITS_DEV305: the game was finished: the journey credits are waiting for the menu"); } }
    if (!s_on) {
        if (!s_pending || g_panelOpen || g_flashbackOn || g_bookHeld || nightmare_title::menu_alpha() < 0.999f || !sf.valid) return false;
        begin(sf);
        if (!s_on) return false;
    }
    const double t = now_s();
    {   // the trigger: once arms, a second pull within 4 s (or one after the roll) returns to the menu
        const bool pull = trigger_value(4) > 0.6f || trigger_value(5) > 0.6f;
        if (pull && !s_trigPrev && t - s_t0 > 1.0 && s_endAt < 0.0) {
            if (s_creditsDone) { s_endAt = t; LOG("MPVR_CREDITS_NOSKIP_1106: the roll was shown to its end, the trigger: the menu"); }
            if (s_creditsDone) host_haptic(15); else LOG("MPVR_CREDITS_NOSKIP_1106: the trigger does not skip the credits");
        }
        s_trigPrev = pull;
        if (s_skipArm > 0.0 && t - s_skipArm >= 4.0) s_skipArm = -1.0;
    }
    const float scroll = (float)fmax(0.0, (t - s_t0 - 2.0) * kSpeed);
    if (!s_creditsDone && scroll > s_rollH + s_win) { s_creditsDone = true; LOG("MPVR_ENDCREDITS_DEV305: the credits roll is over%s", s_files.empty() || s_passDone ? "" : ", the videos play on"); }
    if (!s_files.empty() && s_cur >= 0) {
        const bool err = !chapvid::play_err().empty();
        if ((chapvid::s_pEnded || err) && s_vEndAt < 0.0) s_vEndAt = t;
        if (s_vEndAt > 0.0 && (err || t - s_vEndAt > 0.45)) {   // faded through black: the next one
            if (err) { LOG("MPVR_ENDCREDITS_DEV305: video skipped (%s)", chapvid::play_err().c_str()); s_errors++; } else s_errors = 0;
            int n = s_cur + 1; if (n >= (int)s_files.size()) { n = 0; s_passDone = true; }
            if (s_errors >= (int)s_files.size()) { LOG("MPVR_ENDCREDITS_DEV305: no video can be played, the credits roll alone"); chapvid::play_stop(); s_files.clear(); s_cur = -1; }
            else if (s_creditsDone && s_passDone) { if (s_endAt < 0.0) s_endAt = t; }   // every firefight shown and the roll over
            else open_video(n);
        }
    }
    if (s_creditsDone && s_files.empty() && s_endAt < 0.0 && t - s_t0 > 3.0) s_endAt = t;
    if (s_endAt > 0.0 && t - s_endAt > 1.2 && trigger_value(4) < 0.3f && trigger_value(5) < 0.3f) { finish_now(); return false; }   // the menu gets no held trigger
    chapvid::s_pFadeMul = fade_all(t) * (s_vEndAt > 0.0 ? (float)fmax(0.0, 1.0 - (t - s_vEndAt) / 0.45) : 1.f);
    const int key = (s_cur + 1) * 4 + (s_skipArm > 0.0 ? 1 : 0) + (s_creditsDone ? 2 : 0);
    if (key != s_capKey) {
        s_capKey = key;
        render_caption(s_cur >= 0 && s_cur < (int)s_labels.size() ? s_labels[s_cur] : std::string(),
                       s_skipArm > 0.0 ? "PULL THE TRIGGER AGAIN FOR THE MENU" : s_creditsDone ? "PULL THE TRIGGER FOR THE MENU" : "");
    }
    layer_frame();
    chapvid::upload();
    return true;
}
static void quad(const float* ev, const float* c, const float* r, const float* u) {
    glUniformMatrix4fv(q_ev, 1, GL_FALSE, ev); glUniform3fv(q_c, 1, c); glUniform3fv(q_r, 1, r); glUniform3fv(q_u, 1, u); glDrawArrays(GL_TRIANGLES, 0, 6);
}
// Per eye, instead of the menu panel and the props: the dark room, the screen, the video, the roll and the caption.
static void draw(const HostStereoFrame& sf, int eye, const float* vpScene) {
    if (!s_on || !gl_init()) return;
    const double t = now_s(); const float a = fade_all(t);
    GLint prevProg, prevVao, prevTex, prevAct; glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevAct); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
    const GLboolean depth = glIsEnabled(GL_DEPTH_TEST), blend = glIsEnabled(GL_BLEND), cull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDepthMask(GL_FALSE); glBindVertexArray(s_vao);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(s_bprog); glUniform1f(b_a, (s_house ? 0.6f : 0.94f) * a); glDrawArrays(GL_TRIANGLES, 0, 6);   // the house dims like a cinema
    float evT[16]; cinemenu_scene::eye_matrix(sf.eye[eye], evT);
    const float* ev = s_house ? vpScene : evT;   // the fireplace screen is a place in the house (scene space)
    const float kW = s_w, kH = s_h;
    float c[3], r[3], u[3] = {0.f, kH * 0.5f, 0.f};
    for (int k = 0; k < 3; k++) { c[k] = s_c[k]; r[k] = s_r[k] * kW * 0.5f; }
    const float* s_right = s_r; const float s_fwd[3] = {-s_n[0], -s_n[1], -s_n[2]};
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(s_qprog); glUniform1i(q_t, 0); glUniform1f(q_a, a);
    {   // the screen: a thin frame and black
        float r2[3], u2[3]; for (int k = 0; k < 3; k++) { r2[k] = r[k] * 1.015f; u2[k] = u[k] * 1.024f; }
        glUniform4f(q_solid, 0.10f, 0.085f, 0.07f, 1.f); quad(ev, c, r2, u2);
        glUniform4f(q_solid, 0.012f, 0.012f, 0.014f, 1.f); quad(ev, c, r, u);
    }
    if (s_cur >= 0 && chapvid::play_has_picture()) {   // the video (chapvid's own quad: x right, y toward the viewer, z down)
        const float m[16] = {s_right[0], s_right[1], s_right[2], 0.f, -s_fwd[0], -s_fwd[1], -s_fwd[2], 0.f, 0.f, -1.f, 0.f, 0.f, c[0], c[1], c[2], 1.f};
        const float rect[4] = {-kW * 0.5f, kW * 0.5f, -kH * 0.5f, kH * 0.5f};
        glDisable(GL_BLEND); chapvid::draw_picture(ev, m, rect, 0.004f); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(s_qprog); glBindVertexArray(s_vao);
    }
    float cf[3]; for (int k = 0; k < 3; k++) cf[k] = c[k] - s_fwd[k] * 0.01f;
    glUniform4f(q_solid, 0.f, 0.f, 0.f, 0.f);
    if (s_rollTex && !s_creditsDone && !s_layer) {   // the roll over the middle of the screen
        const float scroll = (float)fmax(0.0, (t - s_t0 - 2.0) * kSpeed);
        float rr[3], ct[3]; const float off = 1.f - s_strip; for (int k = 0; k < 3; k++) { rr[k] = r[k] * s_strip; ct[k] = cf[k] + r[k] * off; }
        glBindTexture(GL_TEXTURE_2D, s_rollTex); glUniform1f(q_scroll, scroll); glUniform1f(q_win, s_win); glUniform1f(q_h, (float)s_rollH);
        glUniform1f(q_dark, s_alone ? 0.f : 0.72f); glUniform1f(q_edge, 1.f); quad(ev, ct, rr, u);
    }
    if (s_capTex) {   // the chapter of the video and the trigger hint, along the bottom of the screen
        float cc[3], ru[3] = {0.f, kW * 72.f / 1024.f * 0.5f, 0.f}; for (int k = 0; k < 3; k++) cc[k] = cf[k]; cc[1] -= kH * 0.5f - ru[1] - 0.02f;
        glBindTexture(GL_TEXTURE_2D, s_capTex); glUniform1f(q_scroll, 72.f); glUniform1f(q_win, 72.f); glUniform1f(q_h, 72.f);
        glUniform1f(q_dark, 0.f); glUniform1f(q_edge, 0.f); quad(ev, cc, r, ru);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    (depth ? glEnable : glDisable)(GL_DEPTH_TEST); (blend ? glEnable : glDisable)(GL_BLEND); (cull ? glEnable : glDisable)(GL_CULL_FACE); glDepthMask(GL_TRUE);
    glBindTexture(GL_TEXTURE_2D, prevTex); glActiveTexture(prevAct); glBindVertexArray(prevVao); glUseProgram(prevProg);
}
// DEV306: SIMULATE GAME END fires when the VR menu closes (every frame, in play and in the menu)
static void sim_tick() {
    if (g_simEnd < 0.5f || g_panelOpen) return;
    g_simEnd = 0.f;
    arm("DEV SIMULATE GAME END");
    if (g_isInGame && *g_isInGame) LOG("MPVR_ENDCREDITS_DEV306: simulated end: back to the main menu %s", mission_dev::request_menu() ? "requested" : "NOT AVAILABLE");
}
}  // namespace endcredits

// MaxPayne_GameMode::receive(SendEndOfGameMessages): the end of the last chapter (any difficulty); the game's own handling runs first
static void (*orig_end_of_game)(void*, const void*);
static void hk_end_of_game(void* self, const void* msg) {
    orig_end_of_game(self, msg);
    endcredits::arm("SendEndOfGameMessages");
}
