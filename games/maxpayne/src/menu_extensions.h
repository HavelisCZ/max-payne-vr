#pragma once
#include "panel.h"
namespace menu_extensions {
void add_rows(PanelItem* items,const char** keys,int first,int capacity);
bool handle(int item);
void refresh();
void poll();
void set_dev_visible(bool visible);   // MPVR_DEVMENU_0900
void scope_defaults();   // MPVR_SCOPE_DEFAULT_09556: after options_start
}
