#include "panel.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vector>

static const int W = 1024, H = 940;

#include "menu_i18n.h"
#include "menu_font.h"
// ---- drawing --------------------------------------------------------------------------------------------------

static std::vector<uint32_t> g_buf(W * H);
static bool g_dirty = true;

static uint32_t rgba(int r, int g, int b, int a = 255) { return (uint32_t)((a << 24) | (b << 16) | (g << 8) | r); }

static void fill_rect(int x, int y, int w, int h, uint32_t c) {
    for (int j = y < 0 ? 0 : y; j < y + h && j < H; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < W; i++) g_buf[j * W + i] = c;
}

static int text_width(const char* text, int scale) { return int(menu_font::width(text,scale/4.f)); }
static void draw_text(int x,int y,int scale,uint32_t color,const char* text) { menu_font::draw(g_buf,W,H,x,y,scale/4.f,color,text); }
static float fitted(const char* text,int scale,int width){float natural=menu_font::width(text,1.f);return natural>0?std::min(scale/4.f,width/natural):scale/4.f;}
static void draw_fit(int x,int y,int scale,int width,uint32_t color,const char* text){menu_font::draw(g_buf,W,H,x,y,fitted(text,scale,width),color,text);}

// ---- state ----------------------------------------------------------------------------------------------------

static PanelItem* g_items;
static int g_count;
static void (*g_onChange)(int);
static bool g_open;
static int g_sel;     // position among the rows of the current page
static int g_page;    // the page being shown
static int g_backSel; // where the cursor was on the page we came from
static struct { int page, sel, first; } g_stk[16]; static int g_stkN;   // DEV828: the pages came through, to go back one at a time
// The rows of the current page, in order: item index of the n-th one (-1 past the end), and how many there are.
static int nth_row(int n) {
    for(int pass=0;pass<2;pass++)for(int i=0;i<g_count;i++)
        if(g_items[i].page==g_page && g_items[i].leading==(pass==0) && n--==0)return i;
    return -1;
}
static int row_count() {
    int c = 0;
    for (int i = 0; i < g_count; i++) if (g_items[i].page == g_page) c++;
    return c;
}
static const char* g_title = "OPTIONS";
static void redraw();
static int g_first;   // DEV341: the first visible row (kept while pointing)
void panel_set_title(const char* title) { g_title = title; g_dirty=true; if(g_open)redraw(); }

static void format_value(const PanelItem& it, char* out, size_t n) {
    switch (it.kind) {
    case PANEL_TOGGLE: snprintf(out, n, "%s", menu_i18n::text(*it.value > 0.5f ? "ON" : "OFF")); break;
    case PANEL_CHOICE: {
        int idx = (int)(*it.value + 0.5f);
        if (it.choiceValues) {  // find the entry whose stored value is closest
            float best = 1e9f;
            idx = 0;
            for (int i = 0; i < it.nnames; i++) if (fabsf(it.choiceValues[i] - *it.value) < best) { best = fabsf(it.choiceValues[i] - *it.value); idx = i; }
        }
        if (idx < 0) idx = 0;
        if (idx >= it.nnames) idx = it.nnames - 1;
        snprintf(out, n, "%s", menu_i18n::text(it.names[idx]));
        break;
    }
    case PANEL_NUMBER: snprintf(out, n, it.step >= 1.f ? "%.0f" : "%.2f", *it.value); break;   /* MPVR_RENDER_SLIDER_DEV1481 */
    case PANEL_ACTION: snprintf(out, n, "[A]"); break;
    case PANEL_SUBMENU: snprintf(out, n, "[A]"); break;
    }
}

#include "panel_mc1349.h"   /* MPVR_CLASSIC_MENU_1349 */
static bool g_mcShown1349;
static void redraw() {
    g_mcShown1349 = g_panelStyle1349; if (g_panelStyle1349) { mc1349::redraw(); return; }
    fill_rect(0, 0, W, H, rgba(12, 14, 22, 250));
    fill_rect(0, 0, W, 6, rgba(200, 40, 40));
    draw_fit(40, 28, 5, W-80, rgba(255,255,255), menu_i18n::text(g_title));
    int y = 112;
    // DEV192: long developer pages scroll with selection instead of clipping rows.
    const int visibleRows=(H-112-24)/43;
    if (g_sel < g_first) g_first = g_sel; if (g_sel >= g_first + visibleRows) g_first = g_sel - visibleRows + 1; if (g_first < 0) g_first = 0;
    const int firstVisible = g_first;   // DEV341: scrolls only to keep the selection visible
    for (int r = firstVisible, i; r<firstVisible+visibleRows && (i = nth_row(r)) >= 0; r++, y += 43) {
        bool sel = r == g_sel;
        if (sel) fill_rect(24, y - 8, W - 48, 40, rgba(60, 64, 90));
        const PanelItem& it = g_items[i];
        const char* label=menu_i18n::text(!strcmp(it.label,"BACK")&&it.kind==PANEL_CHOICE?"Back holster":it.label);
        char v[256];format_value(it,v,sizeof v);
        float vs=fitted(v,4,400);int vw=int(menu_font::width(v,vs));
        draw_fit(48,y-4,4,W-56-vw-40-48-20,sel?rgba(255,255,255):rgba(190,195,210),label);
        uint32_t vc=it.kind==PANEL_ACTION||it.kind==PANEL_SUBMENU?rgba(255,200,80):(sel?rgba(120,220,255):rgba(100,170,200));
        menu_font::draw(g_buf,W,H,W-56-vw,y-4,vs,vc,v);
        if (sel && it.kind != PANEL_ACTION && it.kind != PANEL_SUBMENU) {
            draw_text(W - 56 - vw - 40, y-4, 4, rgba(255, 200, 80), "<");
            draw_text(W - 56 + 12, y-4, 4, rgba(255, 200, 80), ">");
        }
    }
    draw_fit(40,H-80,3,W-80,rgba(150,155,175),menu_i18n::text("UP/DOWN: SELECT   LEFT/RIGHT: CHANGE"));
    draw_fit(40,H-48,3,W-80,rgba(150,155,175),menu_i18n::text(g_page!=0?"A: DO / NEXT   B OR MENU: BACK":"A: DO / NEXT   B OR MENU: CLOSE"));
    g_dirty = true;
}

void panel_init(PanelItem* items, int count, void (*on_change)(int)) {
    g_items = items;
    g_count = count;
    g_onChange = on_change;
    g_sel = 0;
    g_page = 0;
    redraw();
}

bool panel_is_open() { return g_open; }

void panel_set_open(bool open) {
    (void)0;   // DEV458: opened where it was closed (the page, the row and the scroll kept)
    g_open = open;
    redraw();
}

static void change_item(int i, int dir) {
    PanelItem& it = g_items[i];
    switch (it.kind) {
    case PANEL_TOGGLE: *it.value = *it.value > 0.5f ? 0.f : 1.f; break;
    case PANEL_CHOICE: {
        int idx = (int)(*it.value + 0.5f);
        if (it.choiceValues) {
            float best = 1e9f;
            idx = 0;
            for (int k = 0; k < it.nnames; k++) if (fabsf(it.choiceValues[k] - *it.value) < best) { best = fabsf(it.choiceValues[k] - *it.value); idx = k; }
        }
        idx = (idx + dir + it.nnames) % it.nnames;
        *it.value = it.choiceValues ? it.choiceValues[idx] : (float)idx;
        break;
    }
    case PANEL_NUMBER: {
        float v = *it.value + dir * it.step;
        if (v < it.min) v = it.min;
        if (v > it.max) v = it.max;
        *it.value = roundf(v / it.step) * it.step;  // keep values on the step grid
        break;
    }
    case PANEL_ACTION: break;
    case PANEL_SUBMENU:   // DEV828: into a page: remembered; a BACK row to the page we came from: back to its row
        if (g_stkN > 0 && g_stk[g_stkN - 1].page == it.target) { g_stkN--; g_page = it.target; g_sel = g_stk[g_stkN].sel; g_first = g_stk[g_stkN].first; return; }
        if (it.target == 0) { g_stkN = 0; g_page = 0; g_sel = g_backSel; return; }
        if (g_page == 0) g_backSel = g_sel; if (g_stkN < 16) { g_stk[g_stkN].page = g_page; g_stk[g_stkN].sel = g_sel; g_stk[g_stkN].first = g_first; g_stkN++; } g_page = it.target; g_sel = 0; g_first = 0; return;
    }
    if (g_onChange) g_onChange(i);
}

void panel_input(uint32_t buttons, float sx, float sy, float dt) {
    if (!g_open) return;
    static uint32_t prevButtons;
    static float holdUp = -1.f, holdDown = -1.f, holdLeft = -1.f, holdRight = -1.f;  // < 0: not held
    uint32_t pressed = buttons & ~prevButtons;
    prevButtons = buttons;

    // direction with key-repeat: one step at once, then after 0.35 s a step every 0.12 s while held
    auto step = [&](bool on, float& hold) {
        if (!on) { hold = -1.f; return false; }
        if (hold < 0.f) { hold = 0.f; return true; }
        float prev = hold;
        hold += dt;
        if (hold <= 0.35f) return false;
        return prev <= 0.35f || (int)((hold - 0.35f) / 0.12f) > (int)((prev - 0.35f) / 0.12f);
    };
    bool up = sy < -0.6f || (buttons & 0x100), down = sy > 0.6f || (buttons & 0x200);
    bool left = sx < -0.6f || (buttons & 0x400), right = sx > 0.6f || (buttons & 0x800);
    bool changed = false;
    int rows = row_count();
    if (rows < 1) return;
    if (g_sel >= rows) g_sel = 0;
    if (step(up, holdUp)) { g_sel = (g_sel + rows - 1) % rows; changed = true; }
    if (step(down, holdDown)) { g_sel = (g_sel + 1) % rows; changed = true; }
    // Sideways pushes only change values; an action (reset, close) runs from A alone, so a stray push of the stick cannot wipe the settings.
    int cur = nth_row(g_sel);
    bool onAction = cur >= 0 && (g_items[cur].kind == PANEL_ACTION || g_items[cur].kind == PANEL_SUBMENU);
    if (step(left, holdLeft) && !onAction && cur >= 0) { change_item(cur, -1); changed = true; }
    if (step(right, holdRight) && !onAction && cur >= 0) { change_item(cur, +1); changed = true; }
    if ((pressed & 0x1) && cur >= 0) { change_item(cur, +1); changed = true; }  // A: toggle / next / run the action / open the page
    if (pressed & (0x2 | 0x10)) { if (g_stkN > 0) { g_stkN--; g_page = g_stk[g_stkN].page; g_sel = g_stk[g_stkN].sel; g_first = g_stk[g_stkN].first; } else if (g_page != 0) { g_page = 0; g_sel = g_backSel; } else g_open = false; changed = true; }  // B or menu: back one page (DEV828), or close
    if (changed) redraw();
}

void panel_pointer(float u, float v, bool click) {   // MPVR_PANEL_LASER_DEV341
    if (!g_open) return;
    const int rows = row_count(), visibleRows = g_panelStyle1349 ? mc1349::kRows : (H - 112 - 24) / 43, k = g_panelStyle1349 ? mc1349::row_at(v) : (int)floorf((v * H - 104.f) / 43.f);
    if (k < 0 || k >= visibleRows) return;
    const int r = g_first + k; if (r < 0 || r >= rows) return;
    bool changed = false; if (r != g_sel) { g_sel = r; changed = true; }
    if (click) { const int cur = nth_row(g_sel); if (cur >= 0) { const PanelItem& it = g_items[cur]; const bool num = it.kind == PANEL_NUMBER || it.kind == PANEL_CHOICE; const bool big = it.kind == PANEL_NUMBER && it.step == 1.f && it.max - it.min >= 50.f; change_item(cur, num && u < 0.5f ? (big && u < 0.2f ? -10 : -1) : (big && u > 0.8f ? 10 : 1));   /* MPVR_RENDER_SLIDER_DEV1481 */ changed = true; } }
    if (changed) redraw();
}
const uint32_t* panel_pixels(int* width, int* height, bool* changed) {
    *changed = g_dirty;
    g_dirty = false;
    if (g_mcShown1349) { *width = mc1349::MW; *height = mc1349::MH; return mc1349::buf.data(); }
    *width = W;
    *height = H;
    return g_buf.data();
}

// A static message (title and short lines, upper-case font) instead of the options: used when the game cannot start.
void panel_show_message(const char* title, const char* const* lines, int n) {
    g_mcShown1349 = false;
    fill_rect(0, 0, W, H, rgba(12, 14, 22, 250));
    fill_rect(0, 0, W, 6, rgba(200, 40, 40));
    draw_text(40, 36, 5, rgba(255, 255, 255), title);
    int y = 130;
    for (int i = 0; i < n; i++, y += 36) draw_text(40, y, 3, rgba(210, 215, 230), lines[i]);
    g_dirty = true;
}

void panel_show_page(int page){if(page==0)g_stkN=0;else if(g_stkN>0&&g_stk[g_stkN-1].page==page)g_stkN--;g_page=page;g_sel=0;g_first=0;redraw();}
int panel_selected_item(){return nth_row(g_sel);}   // MPVR_DEVMENU_0900
void panel_select_item(int item){
    if(item>=0&&item<g_count&&g_items[item].page==g_page){for(int n=0;n<row_count();n++)if(nth_row(n)==item){g_sel=n;break;}}
    else{const int rows=row_count();if(g_sel>=rows)g_sel=rows>0?rows-1:0;}
    g_dirty=true;if(g_open)redraw();
}
