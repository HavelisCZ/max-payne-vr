// MPVR_CINEMENU_UI_DEV41: the Cinematic main menu's own panel (DEV test), drawn on the CPU.
// Nothing of the game is shipped in the APK: the original menu font (Univers) and the MAX PAYNE logo are read at run time from the
// player's own x_english.ras (read-only). If that fails, the caller falls back to the game's Classic menu.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>

namespace cinemenu_ui {

// ---- RAS 1.2 archive (read-only) --------------------------------------------------------------------------------------------------
inline void ras_decrypt(uint8_t* d, size_t n, int32_t seed) {
    if (!seed) seed = 1;
    unsigned key = 18;
    for (size_t i = 0; i < n; i++) {
        int32_t q = seed / 177;   // truncation toward zero, as in the format
        seed = -2 * q + 171 * (seed - q * 177);
        const unsigned s = (unsigned)(i % 5);
        const unsigned v = d[i];
        d[i] = (uint8_t)(((((v << s) | (v >> (8 - s))) & 255) ^ key) + (unsigned)seed);
        key = (key + 6) & 255;
    }
}
inline uint32_t rd32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

// Reads the stored (unpacked) entries named in `want` (lower case, '/' separators) from the archive at `path`.
inline bool ras_read(const char* path, const char* const* want, int nwant, std::vector<uint8_t>* out) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    bool ok = false;
    uint8_t h[44];
    do {
        if (fread(h, 1, 44, f) != 44 || memcmp(h, "RAS", 4)) break;
        const int32_t seed = (int32_t)rd32(h + 4);
        ras_decrypt(h + 8, 36, seed);
        const uint32_t count = rd32(h + 8), folders = rd32(h + 12), ftsize = rd32(h + 16), dtsize = rd32(h + 20);
        if (count > 200000 || folders > 100000 || ftsize > (64u << 20) || dtsize > (16u << 20)) break;
        std::vector<uint8_t> ft(ftsize), dt(dtsize);
        if (fread(ft.data(), 1, ftsize, f) != ftsize || fread(dt.data(), 1, dtsize, f) != dtsize) break;
        ras_decrypt(ft.data(), ftsize, seed); ras_decrypt(dt.data(), dtsize, seed);
        std::vector<std::string> dirs;
        size_t p = 0;
        for (uint32_t i = 0; i < folders && p < dt.size(); i++) {
            const size_t e = p; while (p < dt.size() && dt[p]) p++;
            dirs.emplace_back((const char*)dt.data() + e, p - e); p += 1 + 16;
        }
        if (dirs.size() != folders) break;
        uint64_t off = 44ull + ftsize + dtsize;
        p = 0; int found = 0; bool bad = false;
        for (uint32_t i = 0; i < count && !bad; i++) {
            const size_t e = p; while (p < ft.size() && ft[p]) p++;
            if (p + 1 + 40 > ft.size()) { bad = true; break; }
            std::string name((const char*)ft.data() + e, p - e); p++;
            const uint32_t size = rd32(&ft[p]), packed = rd32(&ft[p + 4]), folder = rd32(&ft[p + 12]); p += 40;
            if (folder >= dirs.size()) { bad = true; break; }
            std::string full = dirs[folder] + name;
            for (char& c : full) { if (c == '\\') c = '/'; else if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a'); }
            while (!full.empty() && full[0] == '/') full.erase(0, 1);
            for (int w = 0; w < nwant; w++) {
                if (full != want[w] || !out[w].empty()) continue;
                if (packed != size || size == 0 || size > (32u << 20)) { bad = true; break; }   // only stored entries are expected here
                out[w].resize(size);
                if (fseek(f, (long)off, SEEK_SET) || fread(out[w].data(), 1, size, f) != size) { bad = true; break; }
                found++;
            }
            off += packed;
        }
        ok = !bad && found == nwant;
    } while (false);
    fclose(f);
    return ok;
}

// ---- 24/32-bit uncompressed TGA -> top-down RGBA ---------------------------------------------------------------------------------
struct Image { int w = 0, h = 0; std::vector<uint8_t> px; };   // RGBA, top row first
inline bool tga_decode(const std::vector<uint8_t>& b, Image* im) {
    if (b.size() < 18 || b[1] != 0 || b[2] != 2) return false;
    const int w = b[12] | (b[13] << 8), h = b[14] | (b[15] << 8), bpp = b[16], top = (b[17] & 0x20) != 0;
    const size_t start = 18 + b[0], bypp = (size_t)bpp / 8;
    if ((bpp != 24 && bpp != 32) || w <= 0 || h <= 0 || start + (size_t)w * h * bypp > b.size()) return false;
    im->w = w; im->h = h; im->px.assign((size_t)w * h * 4, 255);
    for (int y = 0; y < h; y++) {
        const uint8_t* s = &b[start + (size_t)(top ? y : h - 1 - y) * w * bypp];
        uint8_t* d = &im->px[(size_t)y * w * 4];
        for (int x = 0; x < w; x++, s += bypp, d += 4) { d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; if (bypp == 4) d[3] = s[3]; }
    }
    return true;
}

// ---- the menu font: 256 cells, laid out by alternating runs in the alpha image's top row ------------------------------------------
struct Font {
    Image normal, bright, alpha;
    int x0[256], on[256];
    bool ok = false;
};
inline bool font_build(Font* f) {
    const Image& a = f->alpha;
    if (a.w < 256 || a.h < 8 || f->normal.w != a.w || f->bright.w != a.w || f->normal.h != a.h || f->bright.h != a.h) return false;
    std::vector<int> runStart;
    bool prev = !(a.px[0] > 127);
    for (int x = 0; x < a.w; x++) {
        const bool lit = a.px[(size_t)x * 4] > 127;
        if (lit != prev) { runStart.push_back(x); prev = lit; }
    }
    runStart.push_back(a.w);
    if (runStart.size() < 513) return false;
    for (int c = 0; c < 256; c++) { f->x0[c] = runStart[2 * c]; f->on[c] = runStart[2 * c + 1] - runStart[2 * c]; }
    f->ok = true;
    return true;
}
inline int font_advance(const Font& f, unsigned char c) { return c == ' ' ? 14 : f.on[c] + 3; }
inline int text_width(const Font& f, const char* s) { int w = 0; for (; *s; s++) w += font_advance(f, (unsigned char)*s); return w; }

// ---- the panel (premultiplied RGBA, top row first) ---------------------------------------------------------------------------------
struct Canvas {
    int w, h; std::vector<float> c;   // premultiplied r,g,b,a in 0..1
    Canvas(int w_, int h_) : w(w_), h(h_), c((size_t)w_ * h_ * 4, 0.f) {}
    void over(int x, int y, float r, float g, float b, float a) {   // straight colour over the canvas
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 0.f) return;
        float* d = &c[((size_t)y * w + x) * 4];
        const float k = 1.f - a;
        d[0] = r * a + d[0] * k; d[1] = g * a + d[1] * k; d[2] = b * a + d[2] * k; d[3] = a + d[3] * k;
    }
};
inline void draw_text(Canvas& cv, const Font& f, bool bright, const char* s, int x, int y, float opacity, float scale = 1.f) {
    const Image& col = bright ? f.bright : f.normal;
    const int gh = f.alpha.h - 1;
    float fx = (float)x;
    for (; *s; s++) {
        const unsigned char ch = (unsigned char)*s;
        if (ch != ' ') {
            const int w = (int)ceilf(f.on[ch] * scale), h = (int)ceilf(gh * scale);
            for (int dy = 0; dy < h; dy++)
                for (int dx = 0; dx < w; dx++) {   // bilinear from the glyph cell
                    const float sx = (dx + 0.5f) / scale - 0.5f, sy = (dy + 0.5f) / scale - 0.5f;
                    const int x0 = (int)floorf(sx), y0 = (int)floorf(sy);
                    const float ax = sx - x0, ay = sy - y0;
                    float a = 0, r = 0, g = 0, b = 0;
                    for (int k = 0; k < 4; k++) {
                        const int px = x0 + (k & 1), py = y0 + (k >> 1);
                        if (px < 0 || py < 0 || px >= f.on[ch] || py >= gh) continue;
                        const float wgt = ((k & 1) ? ax : 1 - ax) * ((k >> 1) ? ay : 1 - ay);
                        const size_t i = ((size_t)(py + 1) * f.alpha.w + f.x0[ch] + px) * 4;
                        const float aa = f.alpha.px[i] / 255.f * wgt;
                        a += aa; r += col.px[i] / 255.f * aa; g += col.px[i + 1] / 255.f * aa; b += col.px[i + 2] / 255.f * aa;
                    }
                    if (a > 0.001f) cv.over((int)fx + dx, y + dy, r / a, g / a, b / a, a * opacity);
                }
        }
        fx += font_advance(f, ch) * scale;
    }
}
// The red MAX PAYNE logo keyed out of the main menu wallpaper (its dark background becomes transparent).
inline void draw_logo(Canvas& cv, const Image& bg, int x, int y) {
    if (bg.w != 640 || bg.h != 480) return;
    for (int sy = 66; sy < 132; sy++)
        for (int sx = 40; sx < 310; sx++) {
            const uint8_t* p = &bg.px[((size_t)sy * bg.w + sx) * 4];
            const int m = p[1] > p[2] ? p[1] : p[2];
            float a = (p[0] - m - 25) * 4 / 255.f;
            if (a <= 0.f) continue;
            if (a > 1.f) a = 1.f;
            const float r = p[0] * 1.25f / 255.f;
            cv.over(x + sx - 40, y + sy - 66, r > 1.f ? 1.f : r, p[1] / 255.f, p[2] / 255.f, a);
        }
}

static const int kPanelW = 640, kPanelH = 815;

// Read-only original credits bitmap, displayed inside our custom panel.
inline const Image* credits(const char* root) {
    static Image image; static bool tried;
    if(!tried){tried=true;const char* want[]={"data/menu/bitmaps/menu_bg_credits.tga"};std::vector<uint8_t> raw[1];char path[1024];snprintf(path,sizeof path,"%s/x_english.ras",root);if(ras_read(path,want,1,raw))tga_decode(raw[0],&image);}
    return image.w?&image:nullptr;
}
// The whole panel for one selection: a dark band fading to the right, the logo, the items (the selected one bright, with a red mark).
inline void render_panel(const Font& f, const Image& bg, int selected, const char* const* items, int count, const char* heading, const char* footer, std::vector<uint8_t>* rgba /* bottom row first, for GL */, const bool* enabled = nullptr, const Image* credit = nullptr, bool centered = false) {
    Canvas cv(kPanelW, kPanelH);
    for (int y = 0; y < kPanelH; y++) {
        const float ty = y < 120 ? y / 120.f : y > kPanelH - 120 ? (kPanelH - y) / 120.f : 1.f;
        for (int x = 0; x < kPanelW; x++) {
            const float tx = 1.f - (float)x / kPanelW;
            cv.over(x, y, 0.f, 0.f, 0.f, 0.62f * tx * tx * ty);
        }
    }
    draw_logo(cv, bg, 40, 150);
    if(credit)for(int y=0;y<420;y++)for(int x=0;x<560;x++){
        const int sx=x*credit->w/560,sy=y*credit->h/420;const uint8_t* p=&credit->px[((size_t)sy*credit->w+sx)*4];
        cv.over(40+x,300+y,p[0]/255.f,p[1]/255.f,p[2]/255.f,1.f);
    }
    int top = 330;
    if (heading) { draw_text(cv, f, false, heading, 72, 262, 0.5f, 0.8f); top = 345; }
    if(credit)top=730;
    const float sc = count > 6 ? 0.7f : count > 5 ? 0.85f : 1.f;
    const int step = count > 6 ? (int)((kPanelH - 40 - top) / count) : count > 5 ? 72 : 82;
    for (int i = 0; i < count; i++) {
        const int y = top + i * step;
        const bool active=!enabled||enabled[i];
        const bool sel = i == selected && active;
        const int mh = (int)(44 * sc);
        const float fit=fminf(sc, (kPanelW-92.f)/fmaxf(1.f,(float)text_width(f,items[i])));
        const int tx=centered?(int)((kPanelW-text_width(f,items[i])*fit)*0.5f):72;
        if (sel) for (int yy = y + (int)(6 * sc); yy < y + (int)(6 * sc) + mh; yy++) for (int xx = tx-26; xx < tx-18; xx++) cv.over(xx, yy, 0.62f, 0.09f, 0.06f, 1.f);
        draw_text(cv, f, sel, items[i], tx, y, active?(sel?1.f:0.62f):0.22f, fit);
    }
    if (footer) draw_text(cv, f, false, footer, 72, kPanelH - 34, 0.45f, 0.42f);
    rgba->resize((size_t)kPanelW * kPanelH * 4);
    for (int y = 0; y < kPanelH; y++)
        for (int x = 0; x < kPanelW; x++) {
            const float* s = &cv.c[((size_t)y * kPanelW + x) * 4];
            uint8_t* d = &(*rgba)[((size_t)(kPanelH - 1 - y) * kPanelW + x) * 4];
            for (int k = 0; k < 4; k++) { const float v = s[k] * 255.f + 0.5f; d[k] = (uint8_t)(v > 255.f ? 255.f : v); }
        }
}

// MPVR_CINEMENU_ENV_DEV52: which shown row a point of the panel is on (py: pixels from the top), -1 none. Same layout as render_panel.
inline int row_at(int count, bool heading, bool credit, float py) {
    int top = 330;
    if (heading) top = 345;
    if (credit) top = 730;
    const int step = count > 6 ? (int)((kPanelH - 40 - top) / count) : count > 5 ? 72 : 82;
    for (int i = 0; i < count; i++) { const float y = (float)(top + i * step); if (py >= y - 6.f && py < y + step - 6.f) return i; }
    return -1;
}

// Loads font and wallpaper from <root>/x_english.ras.
inline bool load(const char* root, Font* f, Image* bg) {
    static const char* const kWant[] = {"data/menu/bitmaps/menu_font_univers.tga", "data/menu/bitmaps/menu_font_univers_bright.tga",
                                        "data/menu/bitmaps/menu_font_univers_alpha.tga", "data/menu/bitmaps/menu_bg_mainmenu.tga"};
    std::vector<uint8_t> raw[4];
    char path[1024];
    snprintf(path, sizeof path, "%s/x_english.ras", root);
    if (!ras_read(path, kWant, 4, raw)) return false;
    return tga_decode(raw[0], &f->normal) && tga_decode(raw[1], &f->bright) && tga_decode(raw[2], &f->alpha) && tga_decode(raw[3], bg) && font_build(f);
}
// MPVR_MENU_FONT_DEV1448: the menu's font from the chosen language's text archive (its letters: Cyrillic in x_russian.ras); false = keep English
inline bool load_lang_font(const char* root, const char* langRas, Font* f) {
    static const char* const kWant[] = {"data/menu/bitmaps/menu_font_univers.tga", "data/menu/bitmaps/menu_font_univers_bright.tga",
                                        "data/menu/bitmaps/menu_font_univers_alpha.tga"};
    std::vector<uint8_t> raw[3]; char path[1024]; snprintf(path, sizeof path, "%s/%s", root, langRas);
    Font t;
    if (!ras_read(path, kWant, 3, raw) || !tga_decode(raw[0], &t.normal) || !tga_decode(raw[1], &t.bright) || !tga_decode(raw[2], &t.alpha) || !font_build(&t)) return false;
    *f = t; return true;
}

}  // namespace cinemenu_ui
