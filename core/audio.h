// Audio output for the game's bundled OpenAL Soft: the game opens a loopback device, and a low-latency
// AAudio stream pulls the mixed samples from it (alcRenderSamplesSOFT).
#pragma once

// Hooks alcOpenDevice/alcCreateContext in the loaded game library. Call before the game initialises audio.
// `lib_name` is the game library's file name (for example "libMaxPayne.so"), as it appears in /proc/self/maps.
bool audio_install(void* game_lib, const char* lib_name);

// Pause/resume output (e.g. when the headset is taken off and the game is waiting).
void audio_set_paused(bool paused);
