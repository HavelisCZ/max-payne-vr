// The options panel's engine: the settings file, the open/close chord, feeding the panel the controllers, and the developer shortcuts
// (see options.cpp). A port supplies the item list and reacts to changes; the panel itself is panel.h.
#pragma once
#include <stdint.h>

#include "panel.h"

struct OptionsConfig {
    const char* title;           // heading of the options page (upper case)
    PanelItem* items;            // must stay valid; item.value points at the port's setting
    const char* const* keys;     // file key per item; null = not saved (actions)
    int count;
    int resetItem, closeItem;    // index of the "reset to defaults" and "close" actions, or -1
    void (*on_change)(int item); // after a value changed or an action ran (after the reset or close was done), before the file is saved
    void (*on_open)();           // the panel was just opened (a port can pause its game)
    const char* settingsFile;    // file name inside g_root; null = "<property prefix>_settings.txt"
    void (*on_saved)(int item, bool success) = nullptr;
};

extern bool g_panelOpen;            // the options panel is showing: the game gets no controller input
extern uint32_t g_swallowButtons;   // buttons held when the panel closed: the game must not see them as a fresh press

// Remembers the defaults, loads <g_root>/mpvr_settings.txt over them and hands the items to the panel.
void options_start(const OptionsConfig& cfg);
// Once per presented frame: opens/closes the panel (both thumbsticks held for 0.6 s, or `debug.mpvr.panel` 1/0), feeds it the controllers, shows it in VR.
void options_poll();

void options_close();
void options_open();
void options_save_now();   // DEV446: write the settings file now (a value changed outside the panel)
