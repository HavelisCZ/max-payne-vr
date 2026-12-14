#pragma once
#include <android_native_app_glue.h>

// Implemented by each game port: loads the game library, patches its platform layer and runs its main loop on the calling thread
// (which must have a current GLES context). With xr=true the picture is presented through host_game_*. Does not return until the game exits.
void game_run(android_app* app, bool xr);

// Optional: called once at start, before the host creates its swapchains, so a port can choose the size of the game's picture and of the eye images (the
// same size: the game renders into the part of the eye image its own screen size covers). *width and *height hold 1920 x 1080; change them to ask for another
// size. The core has a default that leaves them alone; a port that defines this function replaces it and must set its own screen size (g_w, g_h) to match.
void game_render_size(android_app* app, int* width, int* height);
