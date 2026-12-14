#pragma once
#include <GLES3/gl3.h>
// Experimental Max Payne VR Czech subtitle overlay. Requires the supplied game and the v0.2.3 port.
void subtitles_init(const char* game_root, void* game_lib);
void subtitles_draw(GLuint game_fbo, int game_width, int game_height);
// MPVR_LOC_DEV31: subtitle language packs in <game data>/localization/<code>/subtitles.tsv
extern float g_subLanguage;
extern const char* g_subLanguageNames[10];
extern int g_subLanguageCount;
void subtitles_refresh_languages();
void subtitles_apply_language();
