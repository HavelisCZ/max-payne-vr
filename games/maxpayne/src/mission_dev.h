#pragma once
struct android_app;
namespace mission_dev {
bool storage_ok(android_app* app);
void install();
bool request_start(int index=0);
bool request_menu();
bool request_cinematic_menu();
bool request_new_game();   // MPVR_CINEMENU_UI_DEV41: the game's own NEW GAME messages (from the main menu only)
bool request_quit();
bool request_load(int slot);   // MPVR_CINEMENU_DEV44: X_ModeSwitch->S_LoadGame( slot )
bool request_resume();     // MPVR_CINEMENU_DEV43: X_ModeSwitch->S_ModeSwitch( game ) (the level in memory)
bool main_menu_ready();    // MPVR_CINEMENU_DEV43: the game's main menu is up and the start-up movies are over       // MPVR_CINEMENU_UI_DEV41: X_ModeSwitch->S_Quit()
int cinematic_phase();   // 0 off, 1-3 loading / switching, 4 main menu over the loaded startup_level   // MPVR_CINEMENU_DEV31: load startup_level, then back to the menu with it loaded (test)
void cancel();
}

namespace mission_dev{bool map_available(unsigned index);int last_error();}
#ifdef MPVR_DEV_PACKAGE
namespace mission_dev{   // MPVR_CUTSCENE_TEST_DEV64
bool cutscene_test_request(int mode);   // 0 all, 1 current level, 2 failed, 9 stop
void cutscene_test_export();
bool dev_state(bool load);   // MPVR_SAVESTATE_DEV92: save / load the quick-save slot
float* cutscene_test_debug();          // CAMERA DEBUG toggle
void cutscene_cinema(bool cinema, bool camPath);
void cutscene_camera_sample(const float filmPos[3], const float filmRot[9], const float rigPos[3], const float rigRot[9], float mode);
}
#endif
