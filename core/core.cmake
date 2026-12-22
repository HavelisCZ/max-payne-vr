# Build rules shared by the game ports.  A game's CMakeLists.txt is:
#     cmake_minimum_required(VERSION 3.18)
#     project(<name> C CXX)
#     include(${CMAKE_CURRENT_SOURCE_DIR}/../../core/core.cmake)
#     warvr_add_game(<library name, as in the manifest's android.app.lib_name> [PROP_PREFIX <p>] [LOG_TAG <tag>] [WAR_JNI;WAR_FILES;WAR_ASSETS] [WAR_ASSETS] [WAR_FILES] SOURCES src/game.cpp ...)
# WAR_JNI, WAR_ASSETS and WAR_FILES add the opt-in modules war_jni.cpp (fake Java environment), war_assets.cpp (APK assets read from the data folder) and
# war_files.cpp (native rename / delete / create-directory); a port that does not pass a flag is built without that module (see each header).
# PROP_PREFIX (default mpvr) names the developer properties, debug.<prefix>.<name>; LOG_TAG (default MPVR) is the logcat tag. Two ports on one
# headset need different ones, or a property set for one app also hits the other (see identity.h).
# TOOLCHAIN (the folder fetch.sh fills) is passed in by build.sh.
set(CMAKE_CXX_STANDARD 17)
get_filename_component(WARVR_CORE_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(WARVR_ROOT "${WARVR_CORE_DIR}/.." ABSOLUTE)
set(NDK_GLUE ${CMAKE_ANDROID_NDK}/sources/android/native_app_glue)
set(XR_DIR ${TOOLCHAIN}/openxr/prefab/modules)

add_library(app_glue STATIC ${NDK_GLUE}/android_native_app_glue.c)
target_include_directories(app_glue PUBLIC ${NDK_GLUE})

add_library(openxr_loader SHARED IMPORTED)
set_target_properties(openxr_loader PROPERTIES
    IMPORTED_LOCATION ${XR_DIR}/openxr_loader/libs/android.arm64-v8a/libopenxr_loader.so)

# The game-neutral sources: the OpenXR host, hooks, audio, the options panel and its engine, the first-run setup, the SHA-256, the shared
# runtime state, the developer tracing and the War platform layer.
set(WARVR_CORE_SOURCES
    ${WARVR_CORE_DIR}/main.cpp ${WARVR_CORE_DIR}/hook.cpp ${WARVR_CORE_DIR}/audio.cpp ${WARVR_CORE_DIR}/panel.cpp
    ${WARVR_CORE_DIR}/setup.cpp ${WARVR_CORE_DIR}/sha256.cpp
    ${WARVR_CORE_DIR}/runtime.cpp ${WARVR_CORE_DIR}/options.cpp ${WARVR_CORE_DIR}/devtrace.cpp ${WARVR_CORE_DIR}/war_platform.cpp)

function(warvr_add_game name)
    cmake_parse_arguments(G "WAR_JNI;WAR_ASSETS;WAR_FILES" "PROP_PREFIX;LOG_TAG" "SOURCES" ${ARGN})
    set(_sources ${G_SOURCES} ${WARVR_CORE_SOURCES})
    if(G_WAR_JNI)
        list(APPEND _sources ${WARVR_CORE_DIR}/war_jni.cpp)   # opt-in: the fake Java environment (war_jni.h)
    endif()
    if(G_WAR_ASSETS)
        list(APPEND _sources ${WARVR_CORE_DIR}/war_assets.cpp)   # opt-in (see its header)
    endif()
    if(G_WAR_FILES)
        list(APPEND _sources ${WARVR_CORE_DIR}/war_files.cpp)   # opt-in (see its header)
    endif()
    add_library(${name} SHARED ${_sources})
    target_include_directories(${name} PRIVATE ${XR_DIR}/headers/include ${WARVR_CORE_DIR})
    # Keep the build machine's folder names out of the binary (they end up in __FILE__ strings and debug info).
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -ffile-prefix-map=${WARVR_ROOT}=. -fvisibility=hidden)
    target_link_libraries(${name} app_glue openxr_loader android log EGL GLESv3 aaudio z)
    if(G_PROP_PREFIX)
        target_compile_definitions(${name} PRIVATE WARVR_PROP_PREFIX="${G_PROP_PREFIX}")
    endif()
    if(G_LOG_TAG)
        target_compile_definitions(${name} PRIVATE WARVR_LOG_TAG="${G_LOG_TAG}")
    endif()
    target_link_options(${name} PRIVATE -u ANativeActivity_onCreate -Wl,--wrap=fopen,--wrap=rename,--wrap=remove,--wrap=unlink,--wrap=stat,--wrap=access)
endfunction()
