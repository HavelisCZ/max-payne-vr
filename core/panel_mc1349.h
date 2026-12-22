// MPVR_CLASSIC_MENU_1349: the VR menu of MAX PAYNE CLASSIC in a night street style: the city at night, light trails, slanted plates, bold italic type.
// Everything is drawn here (no pictures); included by panel.cpp after format_value. The pages, rows, buttons and the laser work as before.
#pragma once
#include "panel_mcfont1349.h"
#include <algorithm>
#include <string>
bool g_panelStyle1349 = false;   // set by settings.cpp in CLASSIC
namespace mc1349 {
static const int MW = 1280, MH = 1175, kTop = 214, kPitch = 66, kRows = 13, kL = 56, kR = MW - 78;   // the same proportions as the old panel (1024 x 940)
static std::vector<uint32_t> buf, bg;
struct C { float r, g, b; };
static inline float cl(float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; }
static inline C mix(C a, C b, float t) { t = cl(t); return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
static inline void put(std::vector<uint32_t>& o, int x, int y, C c, float a) {
    if (x < 0 || y < 0 || x >= MW || y >= MH || a <= 0.f) return; if (a > 1.f) a = 1.f; uint32_t& p = o[(size_t)y * MW + x];
    const float r = (p & 255) * (1.f - a) + c.r * a, g = ((p >> 8) & 255) * (1.f - a) + c.g * a, b = ((p >> 16) & 255) * (1.f - a) + c.b * a;
    p = 0xff000000u | ((uint32_t)(b + .5f) << 16) | ((uint32_t)(g + .5f) << 8) | (uint32_t)(r + .5f); }
static inline void add(std::vector<uint32_t>& o, int x, int y, C c, float a) {
    if (x < 0 || y < 0 || x >= MW || y >= MH || a <= 0.f) return; uint32_t& p = o[(size_t)y * MW + x];
    const int r = std::min(255, int((p & 255) + c.r * a)), g = std::min(255, int(((p >> 8) & 255) + c.g * a)), b = std::min(255, int(((p >> 16) & 255) + c.b * a)); p = 0xff000000u | (uint32_t)b << 16 | (uint32_t)g << 8 | (uint32_t)r; }
static const C kIce = {120, 226, 255}, kBlue = {0, 120, 255}, kAmber = {255, 168, 32}, kWhite = {255, 255, 255}, kDim = {150, 172, 205};
static const float kSkew = 0.30f;   // how far the plates lean
/* a leaning plate from x0 to x1 (at its middle), smooth edges, a colour run from a to b; fade: the right end gets clear */
static void plate(std::vector<uint32_t>& o, float x0, float y0, float x1, float h, C a, C b, float al, float fade = 0.f) {
    for (int y = 0; y < (int)h; y++) { const float s = (h * 0.5f - y) * kSkew, l = x0 + s, r = x1 + s; for (int x = (int)l - 1; x <= (int)r + 1; x++) { const float e = std::min(cl(x + 1 - l), cl(r - x)), t = (x - l) / std::max(1.f, r - l); put(o, x, (int)y0 + y, mix(a, b, t), al * e * (1.f - fade * t)); } } }
static void disc(std::vector<uint32_t>& o, float cx, float cy, float rad, C c, float al) { for (int y = (int)(cy - rad - 1); y <= cy + rad + 1; y++) for (int x = (int)(cx - rad - 1); x <= cx + rad + 1; x++) put(o, x, y, c, al * cl(rad + .5f - sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)))); }
/* a chevron: dir +1 > , -1 < */
static void chev(std::vector<uint32_t>& o, float cx, float cy, float sz, float th, int dir, C c, float al) {
    for (int y = (int)-sz; y <= (int)sz; y++) { const float px = cx + dir * (sz * 0.35f - fabsf((float)y) * 0.7f); for (int x = (int)(px - th - 1); x <= (int)(px + th + 1); x++) put(o, x, (int)cy + y, c, al * cl(th + .5f - fabsf(x - px))); } }
struct Font { const McGlyph1349* g; const unsigned char* r; size_t rn; unsigned n; std::vector<unsigned char> px;
    const unsigned char* data() { if (px.empty()) { px.reserve(n); for (size_t i = 0; i < rn; i++) px.insert(px.end(), (r[i] & 15) + 1, (unsigned char)((r[i] >> 4) * 17)); px.resize(n + 1); } return px.data(); } };
static Font fRow = {kMcRowG, kMcRowR, sizeof kMcRowR, kMcRowN, {}}, fTitle = {kMcTitleG, kMcTitleR, sizeof kMcTitleR, kMcTitleN, {}};
static float width(Font& f, const char* s, float k) { float w = 0; while (*s) w += f.g[menu_font::glyph(menu_font::next(s))].adv * k; return w; }
/* text on the baseline y, scaled by k (smooth: each target pixel averages its area) */
static void text(std::vector<uint32_t>& o, Font& f, float x, float y, float k, C c, float al, const char* s, C c2 = {-1, 0, 0}) {
    const unsigned char* d = f.data(); if (c2.r < 0) c2 = c; while (*s) { const McGlyph1349& g = f.g[menu_font::glyph(menu_font::next(s))]; if (g.w > 0 && g.h > 0) {
            const unsigned char* q = d + g.at; const float gx = x + g.ox * k, gy = y + g.oy * k; const int X0 = (int)floorf(gx), X1 = (int)ceilf(gx + g.w * k), Y0 = (int)floorf(gy), Y1 = (int)ceilf(gy + g.h * k); const int ns = k < 0.75f ? 3 : 2;
            for (int Y = Y0; Y < Y1; Y++) for (int X = X0; X < X1; X++) { float sum = 0.f;
                for (int sy = 0; sy < ns; sy++) for (int sx = 0; sx < ns; sx++) { const float u = (X + (sx + .5f) / ns - gx) / k - .5f, v = (Y + (sy + .5f) / ns - gy) / k - .5f; const int iu = (int)floorf(u), iv = (int)floorf(v); const float fu = u - iu, fv = v - iv;
                    auto at = [&](int a, int b) { return a < 0 || b < 0 || a >= g.w || b >= g.h ? 0.f : (float)q[b * g.w + a]; }; sum += (at(iu, iv) * (1 - fu) + at(iu + 1, iv) * fu) * (1 - fv) + (at(iu, iv + 1) * (1 - fu) + at(iu + 1, iv + 1) * fu) * fv; }
                if (sum > 0.f) put(o, X, Y, mix(c, c2, (Y - gy) / std::max(1.f, g.h * k)), al * sum / (255.f * ns * ns)); } }
        x += g.adv * k; } }
static float fit(Font& f, const char* s, float k, float w) { const float n = width(f, s, k); return n > w ? k * w / n : k; }
static unsigned rs; static float rnd() { rs = rs * 1664525u + 1013904223u; return (rs >> 8) / 16777216.f; }
/* the night city, once */
static void city() {
    bg.assign((size_t)MW * MH, 0xff000000u); rs = 7u; const int hor = 742;
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) { const float t = (float)y / hor; C c = t < 1.f ? mix(mix({5, 8, 20}, {14, 26, 66}, t * 1.3f), {58, 40, 104}, (t - .62f) * 2.2f) : mix({12, 14, 32}, {3, 4, 10}, (y - hor) / 210.f);
        const float dx = (x - MW * .74f) / 520.f, dy = (y - hor) / 190.f, gl = expf(-(dx * dx + dy * dy)); c.r += 150 * gl; c.g += 62 * gl; c.b += 58 * gl; put(bg, x, y, {std::min(255.f, c.r), std::min(255.f, c.g), std::min(255.f, c.b)}, 1.f); }
    for (int layer = 0; layer < 3; layer++) { float x = -20.f; while (x < MW) { const float w = 44 + rnd() * (62 + layer * 22), h = (layer == 0 ? 210 : layer == 1 ? 150 : 84) + rnd() * (layer == 0 ? 250 : 190), top = hor - h; const C wall = layer == 0 ? C{19, 25, 58} : layer == 1 ? C{12, 16, 40} : C{6, 8, 22};
            for (int yy = (int)top; yy < hor; yy++) for (int xx = (int)x; xx < (int)(x + w); xx++) put(bg, xx, yy, wall, 0.94f);
            const bool warm = rnd() < .6f; for (int yy = (int)top + 9; yy < hor - 6; yy += 13) for (int xx = (int)x + 6; xx < (int)(x + w) - 7; xx += 10) if (rnd() < .27f) { const float b = (.25f + rnd() * .6f) * (layer == 0 ? .5f : .8f); for (int j = 0; j < 5; j++) for (int i = 0; i < 4; i++) put(bg, xx + i, yy + j, warm ? C{255, 196, 112} : C{140, 206, 255}, b); }
            if (layer == 0 && rnd() < .5f) { const int m = (int)(x + w * .5f); for (int k = 0; k < 42; k++) put(bg, m, (int)top - k, wall, 1.f); disc(bg, (float)m, top - 42, 2.5f, {255, 60, 50}, 1.f); } x += w + rnd() * 10; } }
    for (int y = hor; y < std::min(MH, hor + 260); y++) for (int x = 0; x < MW; x++) { const int my = hor - 1 - (int)((y - hor) * .8f), wob = (int)(sinf(y * .55f) * 3.f + sinf(y * .21f) * 4.f), mx = std::min(MW - 1, std::max(0, x + wob)); if (my < 0) break; const uint32_t p = bg[(size_t)my * MW + mx]; put(bg, x, y, {(float)(p & 255), (float)((p >> 8) & 255), (float)((p >> 16) & 255)}, .42f * (1.f - (y - hor) / 260.f)); }
    /* the light trails of the cars: from the horizon out to the viewer */
    for (int i = 0; i < 15; i++) { const bool red = i % 2 == 0; const C c = red ? C{255, 52 + rnd() * 60, 18} : C{120, 200, 255}; const float vx = MW * .74f, ex = red ? MW * (.95f + rnd() * .5f) : MW * (-.25f + rnd() * .55f), ey = MH + 40 + rnd() * 130, bw = 1.2f + rnd() * 2.8f, a = .16f + rnd() * .3f;
        for (float t = 0.f; t < 1.f; t += .0006f) { const float q = t * t, X = vx + (ex - vx) * (q * .82f + t * .18f), Y = hor + 6 + (ey - hor) * q, r = 1.f + bw * 3.2f * t; const int R = (int)r + 1; for (int d = -R; d <= R; d++) { const float f = 1.f - fabsf((float)d) / (r + 1); if (f > 0) add(bg, (int)X, (int)Y + d, c, a * f * f * (.3f + .7f * t) * .85f); } } }
    for (int i = 0; i < 26; i++) { const float cx = rnd() * MW, cy = hor - 60 + rnd() * 250, r = 7 + rnd() * 24, a = .05f + rnd() * .11f; const int k = (int)(rnd() * 3); const C c = k == 0 ? kAmber : k == 1 ? C{255, 80, 70} : kIce; for (int y = (int)(cy - r); y <= cy + r; y++) for (int x = (int)(cx - r); x <= cx + r; x++) { const float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) / r; if (d < 1.f) add(bg, x, y, c, a * (.7f + .6f * d * d)); } }
    /* dark enough to read on: more at the left, where the names are */
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) { const float m = y < kTop - 24 ? .18f : .46f - .28f * (float)x / MW; put(bg, x, y, {4, 7, 18}, m); }
    /* the head: a leaning blue stripe set */
    plate(bg, 52, 176, 760, 5, kIce, kBlue, 1.f, 1.f); plate(bg, 52, 183, 420, 2, kAmber, kAmber, .9f, 1.f);
    for (int i = 0; i < 5; i++) plate(bg, MW - 236.f + i * 30, 52, MW - 220.f + i * 30, 66, i < 3 ? kBlue : kAmber, i < 3 ? kIce : kAmber, .30f + i * .14f);
    plate(bg, -60, MH - 86.f, MW + 60.f, 90, {3, 6, 16}, {3, 6, 16}, .72f); for (int x = 0; x < MW; x++) { put(bg, x, MH - 86, kIce, .75f * (1.f - (float)x / MW)); put(bg, x, 0, kIce, .5f); put(bg, x, MH - 1, kBlue, .5f); } }
/* capitals, also the accented ones (UTF-8, Latin-1 and Latin Extended-A) */
static std::string up(const std::string& s) { std::string o; for (const char* p = s.c_str(); *p;) { unsigned c = menu_font::next(p); if (c >= 'a' && c <= 'z') c -= 32; else if (c >= 0xe0 && c <= 0xfe && c != 0xf7) c -= 32; else if (c == 0xff) c = 0x178; else if (c == 0x131) c = 'I';
        else if (((c >= 0x100 && c <= 0x137 && c != 0x130) || (c >= 0x14a && c <= 0x177)) && (c & 1)) c--; else if (((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e)) && !(c & 1)) c--;
        if (c < 128) o += (char)c; else if (c < 0x800) { o += (char)(0xc0 | c >> 6); o += (char)(0x80 | (c & 63)); } else { o += (char)(0xe0 | c >> 12); o += (char)(0x80 | ((c >> 6) & 63)); o += (char)(0x80 | (c & 63)); } } return o; }
static std::string head(const char* s, std::string* hint) {   // "NAME (WHAT TO DO)" -> the name + a small line
    std::string t = s; if (hint) hint->clear(); const size_t p = t.find(" ("); if (p != std::string::npos && p > 0 && t.back() == ')') { if (hint) *hint = t.substr(p + 2, t.size() - p - 3); t.resize(p); } return t; }
static void redraw() {
    if (bg.empty()) city(); buf = bg; const int rows = row_count(); int bar = -1;
    if (g_sel < g_first) g_first = g_sel; if (g_sel >= g_first + kRows) g_first = g_sel - kRows + 1; if (g_first < 0) g_first = 0;
    /* the heading: the open folder's name, or what the menu says */
    std::string title = menu_i18n::text(g_title), over = "MAX PAYNE CLASSIC"; if (!strncmp(g_title, "MAX PAYNE VR", 12)) { const char* nm = nullptr; for (int i = 0; i < g_count && g_page != 0; i++) if (g_items[i].kind == PANEL_SUBMENU && g_items[i].target == g_page && g_items[i].page >= 0 && strncmp(g_items[i].label, "BACK", 4)) { nm = g_items[i].label; break; }
        if (nm) { title = head(menu_i18n::text(nm), nullptr); const size_t c = title.find(':'); if (c != std::string::npos && c > 2) title.resize(c); } } title = up(title);
    text(buf, fRow, 60, 60, fit(fRow, over.c_str(), .74f, MW - 330.f), kIce, .95f, over.c_str()); { const float k = fit(fTitle, title.c_str(), 1.18f, MW - 340.f); text(buf, fTitle, 59, 153, k, {0, 0, 0}, .55f, title.c_str()); text(buf, fTitle, 55, 149, k, kWhite, 1.f, title.c_str(), {150, 205, 255}); }
    { char n[24]; snprintf(n, sizeof n, "%02d / %02d", rows ? g_sel + 1 : 0, rows); text(buf, fRow, MW - 64 - width(fRow, n, .82f), 172, .82f, kDim, 1.f, n); }
    int y = kTop; for (int r = g_first, i; r < g_first + kRows && (i = nth_row(r)) >= 0; r++, y += kPitch) { const PanelItem& it = g_items[i]; const bool sel = r == g_sel; const float h = kPitch - 8.f, cy = y + h * .5f;
        if (sel) { for (int k = 5; k > 0; k--) plate(buf, kL - k * 3.f, y - k * 2.f, kR + k * 3.f, h + k * 4.f, kIce, kBlue, .05f); plate(buf, kL, (float)y, kR, h, {0, 150, 255}, {12, 44, 150}, .96f); plate(buf, kL, (float)y, kR, h * .46f, {190, 238, 255}, {60, 120, 255}, .22f, .5f); plate(buf, kL - 22.f, (float)y, kL - 8.f, h, kAmber, kAmber, 1.f); }
        else { plate(buf, kL, (float)y, kR, h, {10, 20, 48}, {8, 14, 34}, .62f, .25f); plate(buf, kL, (float)y, kL + 5.f, h, kBlue, kBlue, .85f); }
        std::string hint; std::string nm = head(menu_i18n::text(!strcmp(it.label, "BACK") && it.kind == PANEL_CHOICE ? "Back holster" : it.label), &hint); nm = up(nm); char v[256]; format_value(it, v, sizeof v); if (it.kind == PANEL_NUMBER && !hint.empty() && hint.size() <= 4) { const size_t n = strlen(v); snprintf(v + n, sizeof v - n, " %s", hint.c_str()); hint.clear(); } snprintf(v, sizeof v, "%s", up(std::string(v)).c_str()); const C tc = sel ? kWhite : C{214, 226, 245}; float right = kR - 26.f;
        const bool back = it.kind == PANEL_SUBMENU && !strncmp(it.label, "BACK", 4);
        if (it.kind == PANEL_SUBMENU) { if (!back) for (int k = 0; k < 3; k++) chev(buf, right - 6 - k * 15, cy, 11, 3, 1, sel ? kAmber : kIce, 1.f - k * .3f); right -= 62; }
        else if (it.kind == PANEL_ACTION) { disc(buf, right - 12, cy, 17, sel ? kAmber : C{60, 84, 130}, 1.f); const float w = width(fRow, "A", .78f); text(buf, fRow, right - 12 - w * .5f - 1, cy + 9.5f, .78f, sel ? C{20, 16, 8} : kWhite, 1.f, "A"); right -= 56; }
        else if (it.kind == PANEL_TOGGLE) { const bool on = *it.value > .5f; const float w = 104, x0 = right - w; plate(buf, x0, cy - 17, right, 34, on ? C{0, 210, 160} : C{26, 34, 58}, on ? C{40, 245, 190} : C{38, 48, 78}, 1.f); plate(buf, on ? right - 26 : x0 + 4, cy - 14, on ? right - 4 : x0 + 26, 28, kWhite, kWhite, on ? 1.f : .55f);
            const float mw = w - 40, k = fit(fRow, v, .74f, mw), tw = width(fRow, v, k); text(buf, fRow, (on ? x0 + 8 : x0 + 32) + (mw - tw) * .5f, cy + 9, k, on ? C{2, 34, 28} : kDim, 1.f, v); right = x0 - 22; }
        else { const float k = fit(fRow, v, .92f, 380.f), tw = width(fRow, v, k), aw = 30.f; const bool num = it.kind == PANEL_NUMBER && it.max > it.min; const float box = std::max(tw, num ? 190.f : 60.f); if (sel) chev(buf, right - 4, cy, 12, 3, 1, kAmber, 1.f); const float bx = right - aw - box; text(buf, fRow, bx + (box - tw) * (num ? .5f : 1.f), cy + (num ? 5.f : 11.f), k, sel ? kWhite : kIce, 1.f, v);
            if (num) { const float t = cl((*it.value - it.min) / (it.max - it.min)); plate(buf, bx, cy + 14, bx + box, 7, {30, 44, 80}, {30, 44, 80}, .95f); if (t > .01f) plate(buf, bx, cy + 14, bx + box * t, 7, kIce, sel ? kAmber : kBlue, 1.f); } if (sel) chev(buf, bx - 22, cy, 12, 3, -1, kAmber, 1.f); right = bx - 48; }
        float lx = kL + 30.f; if (back) { chev(buf, lx + 6, cy, 11, 3, -1, sel ? kAmber : kIce, 1.f); lx += 28; } const float lw = right - lx;
        if (hint.empty()) text(buf, fRow, lx, cy + 12, fit(fRow, nm.c_str(), 1.f, lw), tc, 1.f, nm.c_str()); else { text(buf, fRow, lx + 3, cy + 1, fit(fRow, nm.c_str(), .92f, lw), tc, 1.f, nm.c_str()); text(buf, fRow, lx - 2, cy + 22, fit(fRow, hint.c_str(), .58f, lw), sel ? C{205, 232, 255} : kDim, 1.f, hint.c_str()); } (void)bar; }
    if (rows > kRows) { const float th = kRows * kPitch - 8.f, k = (float)kRows / rows, y0 = kTop + th * g_first / rows; for (int j = 0; j < (int)th; j++) for (int x = 0; x < 6; x++) { const bool in = kTop + j >= y0 && kTop + j < y0 + th * k; put(buf, MW - 40 + x, kTop + j, in ? kAmber : C{40, 60, 104}, in ? 1.f : .7f); } }
    /* the foot: what the buttons do */
    std::string f = menu_i18n::text("UP/DOWN: SELECT   LEFT/RIGHT: CHANGE"); f += "   "; f += menu_i18n::text(g_page != 0 ? "A: DO / NEXT   B OR MENU: BACK" : "A: DO / NEXT   B OR MENU: CLOSE"); std::vector<std::string> part; for (size_t p = 0; p < f.size();) { size_t e = f.find("   ", p); if (e == std::string::npos) e = f.size(); if (e > p) part.push_back(f.substr(p, e - p)); p = e; while (p < f.size() && f[p] == ' ') p++; }
    float tw = 0; for (auto& s : part) tw += width(fRow, s.c_str(), .72f) + 52; const float k = .72f * std::min(1.f, (MW - 110.f) / std::max(1.f, tw)); float x = 58; for (auto& s : part) { plate(buf, x, MH - 54.f, x + 7, 24, kAmber, kAmber, 1.f); x += 20; text(buf, fRow, x, MH - 33.f, k, {206, 220, 242}, 1.f, s.c_str()); x += width(fRow, s.c_str(), k) + 32; }
    g_dirty = true; }
static int row_at(float v) { const float y = v * MH - (kTop - 4); const int k = (int)floorf(y / kPitch); return k < 0 || k >= kRows ? -1 : k; }
}
