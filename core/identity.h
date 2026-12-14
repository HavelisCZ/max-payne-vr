// Per-app names that must not collide when two ports are installed on one headset: the prefix of the developer properties
// (`adb shell setprop debug.<prefix>.<name> ...`) and the logcat tag. A port sets them in its CMakeLists.txt through warvr_add_game
// (PROP_PREFIX, LOG_TAG); the defaults are the ones Max Payne has always used.
#pragma once

#ifndef WARVR_PROP_PREFIX
#define WARVR_PROP_PREFIX "mpvr"
#endif
#ifndef WARVR_LOG_TAG
#define WARVR_LOG_TAG "MPVR"
#endif

// A developer property name, joined at compile time: WARVR_PROP("mode") is "debug.mpvr.mode" by default.
#define WARVR_PROP(name) "debug." WARVR_PROP_PREFIX "." name
