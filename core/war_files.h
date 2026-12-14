// File operations the Android builds of the War games do through their Java side, made native for a port with its own data folder: rename,
// delete and create-directory (OS_FileRename / OS_FileDelete / OS_FileCreateDirectory). Games write a save to "<name>.tmp" and rename it into
// place; without the rename the save never completes. Everything lives in the data folder (g_root); the area argument that picks the Java
// side's base folder is ignored.
//
// Opt-in: a port passes WAR_FILES to warvr_add_game (core.cmake) and calls war_files_install() once the game library is loaded (g_lib set).
// A port that does not use it is unchanged.
#pragma once

// recoverTmpPrefix: finish saves that an earlier build left as "<name>.tmp" (it renamed nothing): at install, every file in the data folder whose
// name starts with this prefix and ends in ".tmp" is renamed to the name without ".tmp", unless that file already exists or the .tmp is empty. (A .tmp that a
// crash cut short but that is not empty is still promoted: the host cannot know a save's format.) null = no recovery.
void war_files_install(const char* recoverTmpPrefix);
