// The options panel's engine: the settings file and the panel's open/close/input handling. Moved out of settings.cpp unchanged; the item list
// and what a change does belong to the port (OptionsConfig).

#include "options.h"

#include <android/log.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/system_properties.h>
#include <vector>
#include <string>

#include "host.h"
#include "panel.h"
#include "runtime.h"

// Values live in the port's globals, are saved to <root>/<settings file> on every change, and the port's developer properties still override at start.
bool g_panelOpen;
uint32_t g_swallowButtons;

static OptionsConfig g_cfg;
static PanelItem* g_panelItems;
static float g_defaults[2048];   /* 1161: the WEAPON PULL row was the 1025th */   /* 11. 11. 2026: 1024 -> 2048 rows */   // DEV388: 512 -> 1024 rows   // by item index (MPVR_HOLSTERS_0954: 64 -> 128 rows)
static const char* const* kSettingKeys;
static int S_COUNT;

static void settings_path(char* out, size_t n) { snprintf(out, n, "%s/%s", g_root, g_cfg.settingsFile ? g_cfg.settingsFile : WARVR_PROP_PREFIX "_settings.txt"); }

// Only the existing scene-prop calibration keys need float-exact round trips.
static bool prop_calibration_key(const char* key) {
    for(const char* prefix : {"painkiller","whiskey","glass","photo"}) {
        const size_t n=strlen(prefix);
        if(strncmp(key,prefix,n))continue;
        const char* axis=key+n;
        if(*axis=='r')++axis;
        if((axis[0]=='x'||axis[0]=='y'||axis[0]=='z')&&axis[1]==0)return true;
    }
    return false;
}
static bool settings_save() {
    char path[600], line[256];
    settings_path(path, sizeof path);
    std::string text;
    for (int i = 0; i < S_COUNT; i++) {
        if(!kSettingKeys[i] || !g_panelItems[i].value)continue;
        const char* key=kSettingKeys[i];
        const int n=snprintf(line,sizeof line,prop_calibration_key(key)?"%s=%.9g\n":"%s=%g\n",key,(double)*g_panelItems[i].value);
        if(n<0 || (size_t)n>=sizeof line){LOG("settings: cannot serialize %s",key);return false;}
        text.append(line,(size_t)n);
    }
    const bool ok=write_file_atomic(path,text.data(),text.size());
    if (!ok) LOG("settings: cannot write %s", path);
    return ok;
}

// A value read from the settings file (hand-edited, or from another version) is forced into what the panel can show.
static float sanitize_setting(const PanelItem& it, float v) {
    switch (it.kind) {
    case PANEL_TOGGLE: return v > 0.5f ? 1.f : 0.f;
    case PANEL_CHOICE: {
        if (it.choiceValues) {   // snap to the nearest listed value
            int best = 0;
            for (int k = 1; k < it.nnames; k++) if (fabsf(it.choiceValues[k] - v) < fabsf(it.choiceValues[best] - v)) best = k;
            return it.choiceValues[best];
        }
        int idx = (int)(v + 0.5f);
        return (float)(idx < 0 ? 0 : idx >= it.nnames ? it.nnames - 1 : idx);
    }
    case PANEL_NUMBER: return v < it.min ? it.min : v > it.max ? it.max : v;
    default: return v;
    }
}

static void settings_load() {
    char path[600], line[160];
    settings_path(path, sizeof path);
    { char b[620]; snprintf(b, sizeof b, "%s.bak", path); FILE* s = fopen(path, "rb"); if (s) { FILE* d = fopen(b, "wb"); if (d) { char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof buf, s)) > 0) fwrite(buf, 1, n, d); fclose(d); } fclose(s); } }   // DEV415: a copy at each start
    FILE* f = fopen(path, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        float v = (float)atof(eq + 1);
        if (!std::isfinite(v)) continue;
        for (int i = 0; i < S_COUNT; i++)
            if (kSettingKeys[i] && g_panelItems[i].value && !strcmp(kSettingKeys[i], line)) *g_panelItems[i].value = sanitize_setting(g_panelItems[i], v);
    }
    fclose(f);
}

extern bool g_classic936;   /* MPVR_REL_NO_VRMENU_1100: CLASSIC has no settings board: it keeps the menu */
static void close_panel() { g_panelOpen = false; panel_set_open(false); }
static void open_panel() {
    g_panelOpen = true;
    if (g_cfg.on_open) g_cfg.on_open();
    panel_set_open(true); // render the current title, including a pending restart
}

static void settings_on_change(int i) {
    if (i == g_cfg.resetItem) {
        for (int k = 0; k < S_COUNT; k++) if (g_panelItems[k].value) *g_panelItems[k].value = g_defaults[k];
    } else if (i == g_cfg.closeItem) {
        close_panel();
    }
    if (g_cfg.on_change) g_cfg.on_change(i);
    bool saved = settings_save();
    if (g_cfg.on_saved) g_cfg.on_saved(i, saved);
}

void options_save_now() { settings_save(); }   // DEV446

void options_start(const OptionsConfig& cfg) {
    g_cfg = cfg;
    g_panelItems = cfg.items;
    kSettingKeys = cfg.keys;
    const int capacity = (int)(sizeof g_defaults / sizeof g_defaults[0]);
    S_COUNT = cfg.count < 0 ? 0 : cfg.count < capacity ? cfg.count : capacity;
    for (int i = 0; i < S_COUNT; i++) g_defaults[i] = g_panelItems[i].value ? *g_panelItems[i].value : 0.f;
    settings_load();
    panel_set_title(cfg.title);
    panel_init(g_panelItems, S_COUNT, settings_on_change);
}

static void write_panel_bmp() {
    int w, h;
    bool ch;
    const uint32_t* px = panel_pixels(&w, &h, &ch);
    char path[600];
    snprintf(path, sizeof path, "%s/panel.bmp", g_root);
    FILE* f = fopen(path, "wb");
    if (!f) return;
    int rowBytes = (w * 3 + 3) & ~3;
    uint32_t imgSize = (uint32_t)rowBytes * h, fileSize = 54 + imgSize, off = 54, dib = 40, pb = (24u << 16) | 1u;
    int32_t ww = w, hh = h;
    uint8_t hdr[54] = {'B', 'M'};
    memcpy(hdr + 2, &fileSize, 4); memcpy(hdr + 10, &off, 4); memcpy(hdr + 14, &dib, 4);
    memcpy(hdr + 18, &ww, 4); memcpy(hdr + 22, &hh, 4); memcpy(hdr + 26, &pb, 4); memcpy(hdr + 34, &imgSize, 4);
    fwrite(hdr, 1, 54, f);
    std::vector<uint8_t> row(rowBytes, 0);
    for (int y = h - 1; y >= 0; y--) {
        for (int x = 0; x < w; x++) {
            uint32_t p = px[(size_t)y * w + x];
            row[x * 3 + 0] = (p >> 16) & 255; row[x * 3 + 1] = (p >> 8) & 255; row[x * 3 + 2] = p & 255;
        }
        fwrite(row.data(), 1, rowBytes, f);
    }
    fclose(f);
    LOG("dumped %s", path);
}

// Per frame: open/close (both thumbsticks held for 0.6 s, or `debug.mpvr.panel` 1/0), feed the panel, show it in VR.
void rebind_rows1355();   /* MPVR_REBIND_1355 (settings.cpp) */
void options_poll() {
    rebind_rows1355();
    static double lastT;
    double t = now_s();
    float dt = lastT > 0 ? (float)(t - lastT) : 0.016f;
    lastT = t;
    if (dt > 0.1f) dt = 0.1f;
    HostInput in;
    host_get_input(&in);
    uint32_t buttons = in.buttons | (g_inject.active ? g_inject.buttons : 0);
    float ax[4] = {in.axes[0], in.axes[1], in.axes[2], in.axes[3]};
    if (g_inject.active) for (int i = 0; i < 4; i++) if (fabsf(g_inject.axes[i]) > fabsf(ax[i])) ax[i] = g_inject.axes[i];
    const bool useRight = false;   // DEV346: the left stick only
    float sx = ax[useRight ? 2 : 0], sy = ax[useRight ? 3 : 1];

    static float chordT;
    static bool chordDone;
    if (in.recenter && (in.buttons & 0x20)) {
        chordT += dt;
        if (chordT > 0.6f && !chordDone) { chordDone = true; if (g_panelOpen) close_panel(); else if (g_classic936) open_panel(); else LOG("MPVR_REL_NO_VRMENU_1100: both sticks: no VR menu in NIGHTMARE (the settings board of the house)"); }
    } else { chordT = 0.f; chordDone = false; }

    static int tick;
    if (g_dev && tick++ % 10 == 0) {
        static char lastPanel[PROP_VALUE_MAX], lastShot[PROP_VALUE_MAX];
        static bool primed;
        char p[PROP_VALUE_MAX] = {0}, s[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("panel"), p);
        __system_property_get(WARVR_PROP("panelshot"), s);
        if (!primed) { primed = true; strcpy(lastPanel, p); strcpy(lastShot, s); }
        if (p[0] && strcmp(p, lastPanel) != 0) { strcpy(lastPanel, p); if (p[0] == '1') open_panel(); else close_panel(); }
        if (s[0] && strcmp(s, lastShot) != 0) { strcpy(lastShot, s); write_panel_bmp(); }
    }

    static bool wasOpen;
    if (g_panelOpen) {
        panel_input(buttons, sx, sy, dt);
        { float pu, pv; static bool trigPrev; const bool trig = in.axes[5] > 0.6f; (void)pu; (void)pv;   /* DEV346: no laser in the menu */ trigPrev = trig; }   // DEV341: the laser
        if (!panel_is_open()) g_panelOpen = false;
    }
    if (wasOpen && !g_panelOpen) {   // B, Menu or A (CLOSE) is still down: the game would take it as a new press
        g_swallowButtons = buttons;
        if (g_dev) LOG("panel closed, buttons 0x%x hidden from the game until released", buttons);
    }
    wasOpen = g_panelOpen;
    if (g_xr) {
        int w, h;
        bool changed;
        const uint32_t* px = panel_pixels(&w, &h, &changed);
        host_panel(g_panelOpen, px, w, h, changed);
    }
}

void options_close(){close_panel();}
void options_open(){open_panel();}
