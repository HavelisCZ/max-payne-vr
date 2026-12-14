cmake_minimum_required(VERSION 3.18)
project(mpvr_host C CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../../core/core.cmake)

warvr_add_game(mpvr_host SOURCES src/game.cpp src/controls.cpp src/gun.cpp src/trace.cpp src/subtitles.cpp src/settings.cpp src/menu_extensions.cpp ../../core/menu_i18n.cpp src/hd_textures.cpp src/weapon_sounds.cpp src/comic_textures.cpp src/mission_dev.cpp src/holsters.cpp src/pclang1441.cpp src/lzma/7zAlloc.c src/lzma/7zArcIn.c src/lzma/7zBuf.c src/lzma/7zCrc.c src/lzma/7zCrcOpt.c src/lzma/7zDec.c src/lzma/7zFile.c src/lzma/7zStream.c src/lzma/Bcj2.c src/lzma/Bra.c src/lzma/Bra86.c src/lzma/BraIA64.c src/lzma/CpuArch.c src/lzma/Delta.c src/lzma/Lzma2Dec.c src/lzma/LzmaDec.c src/lzma/Ppmd7.c src/lzma/Ppmd7Dec.c)

target_compile_definitions(mpvr_host PRIVATE MPVR_MISSION_DEV_BUILD=1)
target_link_libraries(mpvr_host mediandk)   # MPVR_FLASHBACK_REC_DEV57: MediaCodec / MediaMuxer
