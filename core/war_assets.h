// APK assets for a War library running without its APK: the Android builds read some of their files (text, scripts, data) through the NDK's
// AAssetManager, which needs the app's APK. This serves those reads from the game's data folder (g_root) instead, where the user's own
// APK assets have been put next to the OBB contents. Names are resolved as given (the headset's storage is case-insensitive).
//
// Covered: AAssetManager_fromJava / _open and AAsset_read / seek / getLength / getRemainingLength / close (and the 64-bit named variants). NOT covered
// (they would be handed our own handles): AAsset_getBuffer, AAsset_openFileDescriptor*, AAsset_isAllocated and AAssetManager_openDir; a library that
// imports one of those needs it added here. Names containing ".." are "not found".
//
// Opt-in: a port passes WAR_ASSETS to warvr_add_game (core.cmake) and calls war_assets_install() once the game library is loaded
// (g_lib and g_libName set), like audio_install(). A port that does not use it is unchanged.
#pragma once

void war_assets_install();
