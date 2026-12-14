// Options panel and saved settings (see settings.cpp).
#pragma once

extern float g_czechSubtitles; // saved toggle; OFF for a new installation
void settings_init();   // builds the panel items from the settings, loads <root>/mpvr_settings.txt, hands the panel to panel.cpp
void panel_poll();      // once per presented frame: opens/closes the panel, feeds it the controllers, shows it
