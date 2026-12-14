#include "war_files.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "runtime.h"

// A name with ".." could leave the data folder: it becomes "" (the folder itself, which none of the three operations below can harm).
static void data_path(char* out, size_t n, const char* name) { snprintf(out, n, "%s/%s", g_root, name && !strstr(name, "..") ? name : ""); }

static int hk_file_rename(int, const char* from, const char* to, bool) {
    char a[640], b[640];
    data_path(a, sizeof a, from);
    data_path(b, sizeof b, to);
    int r = rename(a, b);
    LOG("OS_FileRename('%s' -> '%s') = %d", from ? from : "?", to ? to : "?", r);
    return r == 0;
}
static int hk_file_delete(int, const char* name) {
    char a[640];
    data_path(a, sizeof a, name);
    int r = unlink(a);
    LOG("OS_FileDelete('%s') = %d", name ? name : "?", r);
    return r == 0;
}
static int hk_file_create_dir(int, const char* name) {
    char a[640];
    data_path(a, sizeof a, name);
    int r = mkdir(a, 0777);
    LOG("OS_FileCreateDirectory('%s') = %d", name ? name : "?", r);
    return r == 0 || errno == EEXIST;
}

static void recover_temp_files(const char* prefix) {
    DIR* d = opendir(g_root);
    if (!d) return;
    size_t pl = strlen(prefix);
    while (dirent* e = readdir(d)) {
        size_t n = strlen(e->d_name);
        if (n > pl + 4 && !strcmp(e->d_name + n - 4, ".tmp") && !strncmp(e->d_name, prefix, pl)) {
            char from[640], to[640];
            snprintf(from, sizeof from, "%s/%s", g_root, e->d_name);
            snprintf(to, sizeof to, "%s/%.*s", g_root, (int)(n - 4), e->d_name);
            struct stat st;   // an empty .tmp is a write that never started: not a save worth promoting
            if (access(to, F_OK) != 0 && stat(from, &st) == 0 && st.st_size > 0 && rename(from, to) == 0) LOG("recovered %s", e->d_name);
        }
    }
    closedir(d);
}

void war_files_install(const char* recoverTmpPrefix) {
    if (recoverTmpPrefix) recover_temp_files(recoverTmpPrefix);
    hook("_Z13OS_FileRename14OSFileDataAreaPKcS1_b", (void*)hk_file_rename);
    hook("_Z13OS_FileDelete14OSFileDataAreaPKc", (void*)hk_file_delete);
    hook("_Z22OS_FileCreateDirectory14OSFileDataAreaPKc", (void*)hk_file_create_dir);   // a library may have this as a short stub: hook() then refuses it and logs
}
