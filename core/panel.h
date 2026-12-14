// A small options panel drawn by the port itself (the game's own menus are left alone). It renders into a CPU pixel buffer
// that the host shows on a floating quad, and is driven by controller input while open.
#pragma once
#include <stdint.h>

enum PanelKind { PANEL_TOGGLE = 0, PANEL_CHOICE = 1, PANEL_NUMBER = 2, PANEL_ACTION = 3, PANEL_SUBMENU = 4 };   // SUBMENU opens the page `target`

struct PanelItem {
    const char* label;
    PanelKind kind;
    float* value;               // TOGGLE: 0/1, CHOICE: index into `names`, NUMBER: the value
    float min, max, step;       // NUMBER range and step
    const char* const* names;   // CHOICE labels
    int nnames;
    float* choiceValues;        // CHOICE: optional real values stored instead of the index (parallel to names); null = store index
    int page = 0;               // the page this row is shown on (0 = the first page)
    int target = 0;             // SUBMENU: the page it opens (a page needs a SUBMENU row back to 0)
    bool leading = false;       // DEV192: display first without changing action IDs or saved keys
};

// Items must stay valid while the panel exists. `on_change(item_index)` is called after a value changed or an action ran.
void panel_init(PanelItem* items, int count, void (*on_change)(int));
void panel_set_title(const char* title);   // the heading of the options page (upper case; call before the panel is first shown)

bool panel_is_open();
void panel_set_open(bool open);

// Feed this frame's input while the panel is open (buttons use the HostInput layout; stick axes are -1..1, y down positive).
void panel_input(uint32_t buttons, float stick_x, float stick_y, float dt);
void panel_pointer(float u, float v, bool click);   // DEV341: the laser (u, v 0..1 on the panel), click = the trigger pressed

// The panel's pixels (RGBA8, top row first). `changed` is set when they differ from the last call.
const uint32_t* panel_pixels(int* width, int* height, bool* changed);

// Shows a static message (lines of at most ~50 characters) in place of the options. Call panel_pixels() to get the picture.
void panel_show_message(const char* title, const char* const* lines, int n);

void panel_show_page(int page);
int panel_selected_item();            // MPVR_DEVMENU_0900: item index of the highlighted row (-1 none)
void panel_select_item(int item);     // highlight that item if it is on the current page
