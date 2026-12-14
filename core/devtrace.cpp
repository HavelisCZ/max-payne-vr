// Developer diagnostics that do not depend on the game: GL shadow state and on-demand draw tracing, image dumps, file-access and backtrace
// logging. Nothing here runs in normal play: the port installs it only in developer mode (`debug.mpvr.dev 1`, or headless), and the
// `debug.mpvr.*` properties that drive it are polled from trace_poll(). Moved out of the Max Payne port's trace.cpp unchanged.

#include "devtrace.h"

#include <GLES3/gl3.h>
#include <android/log.h>
#include <cxxabi.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <math.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <string>
#include <unordered_map>
#include <unwind.h>
#include <vector>

#include "hook.h"
#include "runtime.h"

int g_traceFrames;
bool g_eyeShot;
static bool g_traceDumps;
static int g_traceDumpCount;
static TraceHooks g_hooks;
static int g_logMatrices;  // number of upcoming draws whose WorldToView/ObjToWorld are logged

void trace_set_hooks(const TraceHooks& h) { g_hooks = h; }
void trace_log_matrices(int draws) { g_logMatrices = draws; }

// ---- image dumps ------------------------------------------------------------------------------------

static void dump_alpha_bmp(const char* name) {
    std::vector<uint8_t> rgba((size_t)g_w * g_h * 4);
    GLint prev = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev);
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
    glReadPixels(0, 0, g_w, g_h, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindFramebuffer(GL_FRAMEBUFFER, prev);
    char path[600];
    snprintf(path, sizeof path, "%s/%s", g_root, name);
    FILE* f = fopen(path, "wb");
    if (!f) return;
    int rowBytes = (g_w * 3 + 3) & ~3;
    uint32_t imgSize = rowBytes * g_h, fileSize = 54 + imgSize, off = 54, dib = 40, pb = (24u << 16) | 1u;
    int32_t w = g_w, h = g_h;
    uint8_t hdr[54] = {'B', 'M'};
    memcpy(hdr + 2, &fileSize, 4); memcpy(hdr + 10, &off, 4); memcpy(hdr + 14, &dib, 4); memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4);
    memcpy(hdr + 26, &pb, 4); memcpy(hdr + 34, &imgSize, 4);
    fwrite(hdr, 1, 54, f);
    std::vector<uint8_t> row(rowBytes, 0);
    unsigned violations = 0, partial = 0;
    for (int y = 0; y < g_h; y++) {
        for (int x = 0; x < g_w; x++) {
            const uint8_t* p = &rgba[((size_t)y * g_w + x) * 4];
            row[x * 3] = row[x * 3 + 1] = row[x * 3 + 2] = p[3];
            if (p[3] > 0 && p[3] < 255) partial++;
            if (p[0] > p[3] + 2 || p[1] > p[3] + 2 || p[2] > p[3] + 2) violations++;   // premultiplied colour never exceeds its alpha
        }
        fwrite(row.data(), 1, rowBytes, f);
    }
    fclose(f);
    LOG("alpha dump %s: %u partially covered pixels, %u pixels with colour above alpha (premultiplied if 0)", path, partial, violations);
}

void dump_bmp(const char* name, int step, GLuint fbo) {  // step 4 writes a quarter-resolution image
    std::vector<uint8_t> rgba((size_t)g_w * g_h * 4);
    GLint prev = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo ? fbo : g_fbo);
    glReadPixels(0, 0, g_w, g_h, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindFramebuffer(GL_FRAMEBUFFER, prev);
    char path[600];
    snprintf(path, sizeof path, "%s/%s", g_root, name);
    FILE* f = fopen(path, "wb");
    if (!f) { LOG("dump: cannot open %s", path); return; }
    int ow = g_w / step, oh = g_h / step;
    int rowBytes = (ow * 3 + 3) & ~3;
    uint32_t imgSize = rowBytes * oh, fileSize = 54 + imgSize;
    uint8_t hdr[54] = {'B', 'M'};
    memcpy(hdr + 2, &fileSize, 4);
    uint32_t off = 54, dib = 40, planes_bpp = (24u << 16) | 1u;
    int32_t w = ow, h = oh;
    memcpy(hdr + 10, &off, 4); memcpy(hdr + 14, &dib, 4); memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4);
    memcpy(hdr + 26, &planes_bpp, 4); memcpy(hdr + 34, &imgSize, 4);
    fwrite(hdr, 1, 54, f);
    std::vector<uint8_t> row(rowBytes, 0);
    for (int y = 0; y < oh; y++) {  // GL rows are bottom-up, as BMP expects
        for (int x = 0; x < ow; x++) {
            const uint8_t* p = &rgba[((size_t)(y * step) * g_w + (size_t)(x * step)) * 4];
            row[x * 3 + 0] = p[2]; row[x * 3 + 1] = p[1]; row[x * 3 + 2] = p[0];
        }
        fwrite(row.data(), 1, rowBytes, f);
    }
    fclose(f);
    LOG("dumped %s (%dx%d)", path, ow, oh);
}

void dump_eye_bmp(int eye, GLuint fbo, const char* sfx) {
    char name[32];
    snprintf(name, sizeof name, "eye_%c%s.bmp", eye == 0 ? 'L' : 'R', sfx);
    dump_bmp(name, 2, fbo);
}

// ---- file access tracing (logs failures only) -----------------------------------------------------

static bool g_trace;  // `adb shell setprop debug.mpvr.trace 1` logs failed file lookups
static FILE* (*real_fopen)(const char*, const char*);
static int (*real_open)(const char*, int, ...);
static int (*real_stat)(const char*, struct stat*);
static DIR* (*real_opendir)(const char*);


extern bool g_classic936;   /* DEV941: CLASSIC keeps its own saves */
static const char* save941(const char* path, char* buf, size_t n) {
    if (!g_classic936 || !path) return path; const char* p = strstr(path, "/savegames"); if (!p || (p[10] && p[10] != '/')) return path;
    if (strstr(path, "/savegames_classic")) return path;
    const size_t pre = (size_t)(p - path); if (pre + strlen(p) + 10 >= n) return path;
    memcpy(buf, path, pre); snprintf(buf + pre, n - pre, "/savegames_classic%s", p + 10);
    static bool made; if (!made) { made = true; char d[600]; snprintf(d, sizeof d, "%.*s/savegames_classic", (int)pre, path); mkdir(d, 0777); LOG("MPVR_CLASSIC_SAVES_DEV941: CLASSIC saves in %s", d); }
    return buf;
}
extern bool mpvr_language_asset_path(const char*, char*, size_t) __attribute__((weak));
static const char* lang1117(const char* path, char* b, size_t n) {   /* MPVR_CZECH_1117: the language pack in the English archive's place */
    if (!path || !mpvr_language_asset_path) return path; const char* e = strrchr(path, '/'); e = e ? e + 1 : path; if (strcasecmp(e, "x_english.ras")) return path;
    const bool ok = mpvr_language_asset_path("x_english.ras", b, n); static int said; if (said++ < 4) LOG("MPVR_CZECH_1117: the game opens %s -> %s", path, ok ? b : "the original"); return ok ? b : path; }
static FILE* hk_fopen(const char* path, const char* mode) {
    char b941[700]; path = save941(path, b941, sizeof b941); char b1117[700]; if (mode && mode[0] == 'r') path = lang1117(path, b1117, sizeof b1117);
    FILE* f = real_fopen(path, mode);
    if (!f && (g_trace || strpbrk(mode, "wa+"))) LOG("fopen FAIL '%s' (%s) errno=%d", path, mode, errno);
    return f;
}
static int hk_open(const char* path, int flags, ...) {
    mode_t mode = 0;
    if (flags & O_CREAT) { va_list ap; va_start(ap, flags); mode = (mode_t)va_arg(ap, int); va_end(ap); }
    char b941[700]; path = save941(path, b941, sizeof b941); char b1117[700]; if (!(flags & (O_WRONLY | O_RDWR | O_CREAT))) path = lang1117(path, b1117, sizeof b1117);
    int fd = real_open(path, flags, mode);
    if (fd < 0 && (g_trace || (flags & (O_WRONLY | O_RDWR | O_CREAT)))) LOG("open FAIL '%s' flags=0x%x errno=%d", path, flags, errno);
    return fd;
}
static int hk_stat(const char* path, struct stat* st) {
    char b941[700]; path = save941(path, b941, sizeof b941);
    int r = real_stat(path, st);
    if (r != 0 && g_trace) LOG("stat FAIL '%s' errno=%d", path, errno);
    return r;
}
static DIR* hk_opendir(const char* path) {
    char b941[700]; path = save941(path, b941, sizeof b941);
    DIR* d = real_opendir(path);
    if (!d && g_trace) LOG("opendir FAIL '%s' errno=%d", path, errno);
    return d;
}

static int (*real_rename941)(const char*, const char*); static int (*real_remove941)(const char*); static int (*real_unlink941)(const char*); static int (*real_mkdir941)(const char*, mode_t);
static int hk_rename941(const char* a, const char* b) { char x[700], y[700]; return real_rename941(save941(a, x, sizeof x), save941(b, y, sizeof y)); }
static int hk_remove941(const char* a) { char x[700]; return real_remove941(save941(a, x, sizeof x)); }
static int hk_unlink941(const char* a) { char x[700]; return real_unlink941(save941(a, x, sizeof x)); }
static int hk_mkdir941(const char* a, mode_t m) { char x[700]; return real_mkdir941(save941(a, x, sizeof x), m); }
void trace_file_access() {
    char tp[PROP_VALUE_MAX] = {0};
    __system_property_get(WARVR_PROP("trace"), tp);
    g_trace = tp[0] == '1';
    real_fopen = (decltype(real_fopen))dlsym(RTLD_DEFAULT, "fopen");
    real_open = (decltype(real_open))dlsym(RTLD_DEFAULT, "open");
    real_stat = (decltype(real_stat))dlsym(RTLD_DEFAULT, "stat");
    real_opendir = (decltype(real_opendir))dlsym(RTLD_DEFAULT, "opendir");
    real_rename941 = (decltype(real_rename941))dlsym(RTLD_DEFAULT, "rename"); real_remove941 = (decltype(real_remove941))dlsym(RTLD_DEFAULT, "remove"); real_unlink941 = (decltype(real_unlink941))dlsym(RTLD_DEFAULT, "unlink"); real_mkdir941 = (decltype(real_mkdir941))dlsym(RTLD_DEFAULT, "mkdir");
    LOG("MPVR_CLASSIC_SAVES_DEV941: rename %d remove %d unlink %d mkdir %d", got_patch(g_libName, "rename", (void*)hk_rename941), got_patch(g_libName, "remove", (void*)hk_remove941), got_patch(g_libName, "unlink", (void*)hk_unlink941), got_patch(g_libName, "mkdir", (void*)hk_mkdir941));
    LOG("file trace: fopen=%d open=%d stat=%d opendir=%d",
        got_patch(g_libName, "fopen", (void*)hk_fopen), got_patch(g_libName, "open", (void*)hk_open),
        got_patch(g_libName, "stat", (void*)hk_stat), got_patch(g_libName, "opendir", (void*)hk_opendir));
}

// ---- on-demand diagnostics: `adb shell setprop debug.mpvr.bt <new value>` logs the game's call stack ------

struct Backtrace { void* pcs[40]; int n; };
static _Unwind_Reason_Code bt_cb(_Unwind_Context* c, void* arg) {
    Backtrace* b = (Backtrace*)arg;
    if (b->n < 40) b->pcs[b->n++] = (void*)_Unwind_GetIP(c);
    return _URC_NO_REASON;
}
static void log_backtrace() {
    Backtrace b{};
    _Unwind_Backtrace(bt_cb, &b);
    for (int i = 0; i < b.n; i++) {
        Dl_info di;
        if (dladdr(b.pcs[i], &di) && di.dli_sname) {
            int st = 0;
            char* dem = abi::__cxa_demangle(di.dli_sname, nullptr, nullptr, &st);
            LOG("  #%d %s +0x%lx", i, st == 0 && dem ? dem : di.dli_sname, (long)((char*)b.pcs[i] - (char*)di.dli_saddr));
            free(dem);
        } else {
            LOG("  #%d %p", i, b.pcs[i]);
        }
    }
}
static void log_game_state() {
    if (g_hooks.log_state) g_hooks.log_state();
    log_backtrace();
}

// ---- GL state tracking and on-demand draw tracing ------------------------------------------------------
// `adb shell setprop debug.mpvr.gltrace <new value>` logs every draw call of the next two frames:
// program, bound texture (with its size/format), framebuffer and viewport.

struct TexInfo { int w, h; unsigned fmt; bool compressed; int minf = -1, magf = -1; };
static std::unordered_map<GLuint, TexInfo> g_texInfo;
static GLuint g_tex2d[8];
static int g_unit;
static GLuint g_prog;
static void log_draw_vertices(GLenum mode, GLsizei count, GLenum type, const void* idx);
static void log_program_source(GLuint prog);
static void log_draw_state();

static void (*real_glActiveTexture)(GLenum);
static void (*real_glBindTexture)(GLenum, GLuint);
static void (*real_glTexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
static void (*real_glCompressedTexImage2D)(GLenum, GLint, GLenum, GLsizei, GLsizei, GLint, GLsizei, const void*);
static void (*real_glDeleteTextures)(GLsizei, const GLuint*);
static void (*real_glTexParameteri)(GLenum, GLenum, GLint);
static void (*real_glTexParameterf)(GLenum, GLenum, GLfloat);
static void (*real_glUseProgram)(GLuint);

static void hk_glActiveTexture(GLenum t) { g_unit = (int)(t - GL_TEXTURE0) & 7; real_glActiveTexture(t); }
static void hk_glBindTexture(GLenum target, GLuint tex) {
    if (target == GL_TEXTURE_2D) g_tex2d[g_unit] = tex;
    real_glBindTexture(target, tex);
}
static void log_backtrace();
static void hk_glTexImage2D(GLenum target, GLint level, GLint ifmt, GLsizei w, GLsizei h, GLint b, GLenum fmt, GLenum type, const void* data) {
    if (target == GL_TEXTURE_2D && level == 0) g_texInfo[g_tex2d[g_unit]] = {w, h, (unsigned)ifmt, false};
    // Diagnostic for the graphic-novel page texture (1024x512 RGB): what data does the game upload, and from where?
    static int pageLogs;
    if (target == GL_TEXTURE_2D && level == 0 && w == 1024 && h == 512 && ifmt == GL_RGB && pageLogs < 6) {
        pageLogs++;
        unsigned sum = 0, nz = 0;
        if (data) { const uint8_t* d = (const uint8_t*)data; for (int i = 0; i < 1024 * 512 * 3; i += 97) { sum += d[i]; nz += d[i] != 0; } }
        LOG("texImage2D 1024x512 RGB: tex=%u data=%p fmt=0x%x type=0x%x sampled-nonzero=%u sum=%u", g_tex2d[g_unit], data, fmt, type, nz, sum);
        log_backtrace();
    }
    bool isPage = target == GL_TEXTURE_2D && level == 0 && w == 1024 && h == 512 && ifmt == GL_RGB;
    if (isPage) { GLenum stale = glGetError(); if (stale) LOG("  (stale GL error before upload: 0x%x)", stale); }
    real_glTexImage2D(target, level, ifmt, w, h, b, fmt, type, data);
    if (isPage && pageLogs <= 6) {
        GLenum e = glGetError();
        if (e) LOG("  glGetError after upload: 0x%x", e);
    }
}
static void hk_glCompressedTexImage2D(GLenum target, GLint level, GLenum ifmt, GLsizei w, GLsizei h, GLint b, GLsizei sz, const void* data) {
    if (target == GL_TEXTURE_2D && level == 0) g_texInfo[g_tex2d[g_unit]] = {w, h, (unsigned)ifmt, true};
    real_glCompressedTexImage2D(target, level, ifmt, w, h, b, sz, data);
}
static void hk_glDeleteTextures(GLsizei n, const GLuint* t) {
    for (GLsizei i = 0; i < n; i++) g_texInfo.erase(t[i]);
    real_glDeleteTextures(n, t);
}
static void note_param(GLenum target, GLenum pname, GLint v) {
    if (target != GL_TEXTURE_2D) return;
    auto it = g_texInfo.find(g_tex2d[g_unit]);
    if (it == g_texInfo.end()) return;
    if (pname == GL_TEXTURE_MIN_FILTER) it->second.minf = v;
    if (pname == GL_TEXTURE_MAG_FILTER) it->second.magf = v;
    if (it->second.w == 1024 && it->second.h == 512 && it->second.fmt == GL_RGB)
        LOG("  page tex %u param 0x%x = 0x%x", g_tex2d[g_unit], pname, v);
}
static void hk_glTexParameteri(GLenum t, GLenum n, GLint v) { note_param(t, n, v); real_glTexParameteri(t, n, v); }
static void hk_glTexParameterf(GLenum t, GLenum n, GLfloat v) { note_param(t, n, (GLint)v); real_glTexParameterf(t, n, v); }
static void hk_glUseProgram(GLuint p) { g_prog = p; real_glUseProgram(p); }

// `adb shell setprop debug.mpvr.texdump <texture id>` writes that texture to shot_tex.bmp (quarter size if > 512 wide).
static void dump_texture(GLuint tex) {
    auto it = g_texInfo.find(tex);
    if (it == g_texInfo.end()) { LOG("texdump: unknown texture %u", tex); return; }
    int w = it->second.w, h = it->second.h;
    GLint prevFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
    GLuint fbo = 0;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    LOG("texdump: tex=%u %dx%d fmt=0x%x%s minf=0x%x magf=0x%x fbo-status=0x%x", tex, w, h, it->second.fmt,
        it->second.compressed ? " compressed" : "", it->second.minf, it->second.magf, st);
    if (st == GL_FRAMEBUFFER_COMPLETE) {
        std::vector<uint8_t> rgba((size_t)w * h * 4);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        GLenum e = glGetError();
        char path[600];
        snprintf(path, sizeof path, "%s/shot_tex.bmp", g_root);
        if (FILE* f = fopen(path, "wb")) {
            int rowBytes = (w * 3 + 3) & ~3;
            uint32_t imgSize = rowBytes * h, fileSize = 54 + imgSize, off = 54, dib = 40, pb = (24u << 16) | 1u;
            int32_t ww = w, hh = h;
            uint8_t hdr[54] = {'B', 'M'};
            memcpy(hdr + 2, &fileSize, 4); memcpy(hdr + 10, &off, 4); memcpy(hdr + 14, &dib, 4);
            memcpy(hdr + 18, &ww, 4); memcpy(hdr + 22, &hh, 4); memcpy(hdr + 26, &pb, 4); memcpy(hdr + 34, &imgSize, 4);
            fwrite(hdr, 1, 54, f);
            std::vector<uint8_t> row(rowBytes, 0);
            unsigned nz = 0;
            for (int y = 0; y < h; y++) {
                for (int x = 0; x < w; x++) {
                    const uint8_t* p = &rgba[((size_t)y * w + x) * 4];
                    row[x * 3 + 0] = p[2]; row[x * 3 + 1] = p[1]; row[x * 3 + 2] = p[0];
                    nz += (p[0] | p[1] | p[2]) != 0;
                }
                fwrite(row.data(), 1, rowBytes, f);
            }
            fclose(f);
            LOG("texdump: wrote %s (glGetError=0x%x, %u of %d pixels non-black)", path, e, nz, w * h);
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, prevFbo);
    glDeleteFramebuffers(1, &fbo);
}
static void list_big_textures() {
    LOG("texlist begin");
    for (auto& kv : g_texInfo)
        if (kv.second.w >= 512 || kv.second.h >= 512)
            LOG("  tex %u: %dx%d fmt=0x%x%s minf=0x%x", kv.first, kv.second.w, kv.second.h, kv.second.fmt, kv.second.compressed ? " compressed" : "", kv.second.minf);
    LOG("texlist end");
}


// ---- uniform tracking (name -> location per program, last values) and readback logging ------------------

struct UVal { int n = 0; float v[16] = {}; int kind = 0; };  // kind: 0 float, 1 int
static std::unordered_map<GLuint, std::unordered_map<std::string, GLint>> g_uloc;      // program -> name -> location
static std::unordered_map<GLuint, std::unordered_map<GLint, UVal>> g_uval;              // program -> location -> value

static GLint (*real_glGetUniformLocation)(GLuint, const GLchar*);
static void (*real_glUniform1i)(GLint, GLint);
static void (*real_glUniform1f)(GLint, GLfloat);
static void (*real_glUniform3f)(GLint, GLfloat, GLfloat, GLfloat);
static void (*real_glUniform3fv)(GLint, GLsizei, const GLfloat*);
static void (*real_glUniform4fv)(GLint, GLsizei, const GLfloat*);
static void (*real_glUniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat*);
static void (*real_glReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*);

static GLint hk_glGetUniformLocation(GLuint prog, const GLchar* name) {
    GLint loc = real_glGetUniformLocation(prog, name);
    if (loc >= 0) g_uloc[prog][name] = loc;
    return loc;
}
static void set_uval(GLint loc, int n, const float* v, int kind = 0) {
    UVal& u = g_uval[g_prog][loc];
    u.n = n > 16 ? 16 : n;
    u.kind = kind;
    for (int i = 0; i < u.n; i++) u.v[i] = v[i];
}
static void hk_glUniform1i(GLint l, GLint a) { float f = (float)a; set_uval(l, 1, &f, 1); real_glUniform1i(l, a); }
static void hk_glUniform1f(GLint l, GLfloat a) { set_uval(l, 1, &a); real_glUniform1f(l, a); }
static void hk_glUniform3f(GLint l, GLfloat a, GLfloat b, GLfloat c) { float f[3] = {a, b, c}; set_uval(l, 3, f); real_glUniform3f(l, a, b, c); }
static void hk_glUniform3fv(GLint l, GLsizei n, const GLfloat* v) { set_uval(l, 3, v); real_glUniform3fv(l, n, v); }
static void hk_glUniform4fv(GLint l, GLsizei n, const GLfloat* v) { set_uval(l, 4, v); real_glUniform4fv(l, n, v); }
static void hk_glUniformMatrix4fv(GLint l, GLsizei n, GLboolean t, const GLfloat* v) { set_uval(l, 16, v); real_glUniformMatrix4fv(l, n, t, v); }

static void hk_glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, void* data) {
    GLint fbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
    while (glGetError()) {}
    real_glReadPixels(x, y, w, h, fmt, type, data);
    GLenum e = glGetError();
    LOG("glReadPixels(%d,%d %dx%d fmt=0x%x type=0x%x) fbo=%d -> error 0x%x", x, y, w, h, fmt, type, fbo, e);
}

static void log_program_uniforms() {
    auto pit = g_uloc.find(g_prog);
    if (pit == g_uloc.end()) return;
    for (auto& nl : pit->second) {
        auto vit = g_uval[g_prog].find(nl.second);
        if (vit == g_uval[g_prog].end()) continue;
        const UVal& u = vit->second;
        if (nl.first == "WorldToView" || nl.first == "ObjToWorld") continue;  // matrices: too long to print
        char buf[160];
        int o = snprintf(buf, sizeof buf, "%s=", nl.first.c_str());
        for (int i = 0; i < u.n && o < 150; i++) {
            if (u.kind) o += snprintf(buf + o, sizeof buf - o, "%d ", (int)u.v[i]);
            else o += snprintf(buf + o, sizeof buf - o, "%.3f ", u.v[i]);
        }
        LOG("      uniform %s", buf);
    }
}

static void log_wtv_matrices() {
    auto ul = g_uloc.find(g_prog);
    if (ul == g_uloc.end()) return;
    for (const char* n : {"WorldToView", "ObjToWorld"}) {
        auto l = ul->second.find(n);
        if (l == ul->second.end()) continue;
        auto v = g_uval[g_prog].find(l->second);
        if (v == g_uval[g_prog].end() || v->second.n != 16) continue;
        for (int c = 0; c < 4; c++) LOG("    %s col%d %9.4f %9.4f %9.4f %9.4f", n, c, v->second.v[c * 4], v->second.v[c * 4 + 1], v->second.v[c * 4 + 2], v->second.v[c * 4 + 3]);
    }
}


// ---- vertex data, shader source and render state tracing -------------------------------------------------

struct AttribState { bool enabled = false; GLint size = 0; GLenum type = 0; bool norm = false; GLsizei stride = 0; const void* ptr = nullptr; GLuint vbo = 0; };
static AttribState g_attr[16];
static GLuint g_arrayBuf, g_elemBuf;
static std::unordered_map<GLuint, std::vector<uint8_t>> g_bufData;           // shadow copies of buffer contents
static std::unordered_map<GLuint, std::string> g_shaderSrc;
static std::unordered_map<GLuint, std::vector<GLuint>> g_progShaders;
static std::unordered_map<GLuint, std::unordered_map<GLuint, std::string>> g_attrName;  // program -> location -> name
static std::unordered_map<GLuint, bool> g_sourceShown;

static void (*real_glBindBuffer)(GLenum, GLuint);
static void (*real_glBufferData)(GLenum, GLsizeiptr, const void*, GLenum);
static void (*real_glDeleteBuffers)(GLsizei, const GLuint*);
static void (*real_glVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
static void (*real_glEnableVertexAttribArray)(GLuint);
static void (*real_glDisableVertexAttribArray)(GLuint);
static void (*real_glShaderSource)(GLuint, GLsizei, const GLchar* const*, const GLint*);
static void (*real_glAttachShader)(GLuint, GLuint);
static void (*real_glBindAttribLocation)(GLuint, GLuint, const GLchar*);
static void (*real_glDepthRangef)(GLfloat, GLfloat);
static void (*real_glScissor)(GLint, GLint, GLsizei, GLsizei);

static void hk_glBindBuffer(GLenum target, GLuint buf) {
    if (target == GL_ARRAY_BUFFER) g_arrayBuf = buf;
    if (target == GL_ELEMENT_ARRAY_BUFFER) g_elemBuf = buf;
    real_glBindBuffer(target, buf);
}
static void hk_glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage) {
    GLuint b = target == GL_ARRAY_BUFFER ? g_arrayBuf : target == GL_ELEMENT_ARRAY_BUFFER ? g_elemBuf : 0;
    if (b) {
        auto& v = g_bufData[b];
        v.assign((size_t)size, 0);
        if (data) memcpy(v.data(), data, (size_t)size);
    }
    real_glBufferData(target, size, data, usage);
}
static void hk_glDeleteBuffers(GLsizei n, const GLuint* b) {
    for (GLsizei i = 0; i < n; i++) g_bufData.erase(b[i]);
    real_glDeleteBuffers(n, b);
}
static void hk_glVertexAttribPointer(GLuint i, GLint size, GLenum type, GLboolean norm, GLsizei stride, const void* ptr) {
    if (i < 16) g_attr[i] = {g_attr[i].enabled, size, type, norm != 0, stride, ptr, g_arrayBuf};
    real_glVertexAttribPointer(i, size, type, norm, stride, ptr);
}
static void hk_glEnableVertexAttribArray(GLuint i) { if (i < 16) g_attr[i].enabled = true; real_glEnableVertexAttribArray(i); }
static void hk_glDisableVertexAttribArray(GLuint i) { if (i < 16) g_attr[i].enabled = false; real_glDisableVertexAttribArray(i); }
static void hk_glShaderSource(GLuint sh, GLsizei n, const GLchar* const* str, const GLint* len) {
    std::string& s = g_shaderSrc[sh];
    s.clear();
    for (GLsizei i = 0; i < n; i++) s.append(str[i], len && len[i] >= 0 ? (size_t)len[i] : strlen(str[i]));
    real_glShaderSource(sh, n, str, len);
}
static void hk_glAttachShader(GLuint p, GLuint s) { g_progShaders[p].push_back(s); real_glAttachShader(p, s); }
static void hk_glBindAttribLocation(GLuint p, GLuint i, const GLchar* name) { g_attrName[p][i] = name; real_glBindAttribLocation(p, i, name); }
static void hk_glDepthRangef(GLfloat n, GLfloat f) {
    if (g_traceFrames > 0) LOG("  glDepthRangef(%.3f, %.3f)", n, f);
    real_glDepthRangef(n, f);
}
static void hk_glScissor(GLint x, GLint y, GLsizei w, GLsizei h) {
    if (g_traceFrames > 0) LOG("  glScissor(%d,%d %dx%d)", x, y, w, h);
    real_glScissor(x, y, w, h);
}

static void trace_session_reset() { g_sourceShown.clear(); }

static void log_draw_state() {
    GLfloat dr[2] = {0, 0};
    GLint sb[4] = {0}, bs = 0, bd = 0, cm = 0, ff = 0;
    GLboolean cw[4] = {0};
    glGetFloatv(GL_DEPTH_RANGE, dr);
    glGetIntegerv(GL_SCISSOR_BOX, sb);
    glGetIntegerv(GL_BLEND_SRC_RGB, &bs);
    glGetIntegerv(GL_BLEND_DST_RGB, &bd);
    glGetIntegerv(GL_CULL_FACE_MODE, &cm);
    glGetIntegerv(GL_FRONT_FACE, &ff);
    glGetBooleanv(GL_COLOR_WRITEMASK, cw);
    LOG("      state: depthRange=%.2f..%.2f scissor=%d(%d,%d %dx%d) blendfunc=0x%x/0x%x cullmode=0x%x front=0x%x colormask=%d%d%d%d stencil=%d",
        dr[0], dr[1], glIsEnabled(GL_SCISSOR_TEST), sb[0], sb[1], sb[2], sb[3], bs, bd, cm, ff, cw[0], cw[1], cw[2], cw[3],
        glIsEnabled(GL_STENCIL_TEST));
}

static void log_program_source(GLuint prog) {
    if (g_sourceShown[prog]) return;
    g_sourceShown[prog] = true;
    for (auto& kv : g_attrName[prog]) LOG("      program %u attribute %u = %s", prog, kv.first, kv.second.c_str());
    for (GLuint sh : g_progShaders[prog]) {
        const std::string& s = g_shaderSrc[sh];
        LOG("      program %u shader %u source (%zu bytes):", prog, sh, s.size());
        size_t pos = 0;
        while (pos < s.size()) {
            size_t e = s.find('\n', pos);
            if (e == std::string::npos) e = s.size();
            LOG("        | %s", s.substr(pos, e - pos).c_str());
            pos = e + 1;
        }
    }
}

static int gl_type_size(GLenum t) {
    switch (t) {
    case GL_BYTE: case GL_UNSIGNED_BYTE: return 1;
    case GL_SHORT: case GL_UNSIGNED_SHORT: return 2;
    default: return 4;  // GL_FLOAT, GL_FIXED, GL_INT, GL_UNSIGNED_INT
    }
}
static float attr_component(const uint8_t* p, GLenum type, bool norm) {
    switch (type) {
    case GL_FLOAT: { float f; memcpy(&f, p, 4); return f; }
    case GL_SHORT: { int16_t v; memcpy(&v, p, 2); return norm ? v / 32767.f : (float)v; }
    case GL_UNSIGNED_SHORT: { uint16_t v; memcpy(&v, p, 2); return norm ? v / 65535.f : (float)v; }
    case GL_BYTE: { int8_t v = (int8_t)*p; return norm ? v / 127.f : (float)v; }
    case GL_UNSIGNED_BYTE: return norm ? *p / 255.f : (float)*p;
    case GL_FIXED: { int32_t v; memcpy(&v, p, 4); return v / 65536.f; }
    default: return 0.f;
    }
}

// Decodes the indices and the vertices they reference for one draw (small draws only).
static void log_draw_vertices(GLenum mode, GLsizei count, GLenum type, const void* idx) {
    if (count > 36) return;
    const uint8_t* ib = nullptr;
    size_t ibSize = 0;
    if (g_elemBuf) {
        auto it = g_bufData.find(g_elemBuf);
        if (it == g_bufData.end()) { LOG("      (element buffer %u has no shadow copy)", g_elemBuf); return; }
        ib = it->second.data() + (uintptr_t)idx;
        ibSize = it->second.size() - (size_t)(uintptr_t)idx;
    } else {
        ib = (const uint8_t*)idx;
        ibSize = (size_t)-1;
    }
    int isz = gl_type_size(type);
    if ((size_t)count * isz > ibSize) { LOG("      (index data out of range)"); return; }
    std::vector<uint32_t> ind;
    char line[300];
    int o = snprintf(line, sizeof line, "      indices(%s%s):", isz == 2 ? "u16" : isz == 1 ? "u8" : "u32", g_elemBuf ? " vbo" : " client");
    for (int i = 0; i < count; i++) {
        uint32_t v = 0;
        memcpy(&v, ib + (size_t)i * isz, isz);
        ind.push_back(v);
        if (o < 270) o += snprintf(line + o, sizeof line - o, " %u", v);
    }
    LOG("%s", line);
    for (int a = 0; a < 16; a++) {
        const AttribState& s = g_attr[a];
        if (!s.enabled) continue;
        auto nm = g_attrName[g_prog].find(a);
        const char* name = nm != g_attrName[g_prog].end() ? nm->second.c_str() : "?";
        LOG("      attrib %d (%s): size=%d type=0x%x norm=%d stride=%d %s=%p", a, name, s.size, s.type, s.norm, s.stride,
            s.vbo ? "vbo+offset" : "client", s.ptr);
        const uint8_t* base;
        size_t avail = (size_t)-1;
        if (s.vbo) {
            auto it = g_bufData.find(s.vbo);
            if (it == g_bufData.end()) { LOG("        (vbo %u has no shadow copy)", s.vbo); continue; }
            base = it->second.data() + (uintptr_t)s.ptr;
            avail = it->second.size() - (size_t)(uintptr_t)s.ptr;
        } else {
            base = (const uint8_t*)s.ptr;
        }
        int stride = s.stride ? s.stride : s.size * gl_type_size(s.type);
        // Matrices of the current program, to show where a Position lands on screen (GLSL: WorldToView * (vec4(P,1) * ObjToWorld)).
        const float* w2v = nullptr;
        const float* o2w = nullptr;
        if (a == 0) {
            auto ul = g_uloc.find(g_prog);
            if (ul != g_uloc.end()) {
                auto find_m = [&](const char* n) -> const float* {
                    auto l = ul->second.find(n);
                    if (l == ul->second.end()) return nullptr;
                    auto v = g_uval[g_prog].find(l->second);
                    return v != g_uval[g_prog].end() && v->second.n == 16 ? v->second.v : nullptr;
                };
                w2v = find_m("WorldToView");
                o2w = find_m("ObjToWorld");
            }
            auto pm = [&](const char* n, const float* m) {
                if (!m) { LOG("        %s: (not set)", n); return; }
                for (int r = 0; r < 4; r++) LOG("        %s col%d: %.4f %.4f %.4f %.4f", n, r, m[r * 4], m[r * 4 + 1], m[r * 4 + 2], m[r * 4 + 3]);
            };
            pm("WorldToView", w2v);
            pm("ObjToWorld", o2w);
        }
        std::vector<uint32_t> seen;
        for (uint32_t v : ind) {
            bool dup = false;
            for (uint32_t q : seen) dup |= q == v;
            if (dup) continue;
            seen.push_back(v);
            if (seen.size() > 14) break;
            if ((size_t)v * stride + s.size * gl_type_size(s.type) > avail) { LOG("        v%u: out of range", v); continue; }
            int oo = snprintf(line, sizeof line, "        v%u:", v);
            float comp[4] = {0, 0, 0, 1};
            for (int c = 0; c < s.size && c < 4; c++) {
                comp[c] = attr_component(base + (size_t)v * stride + c * gl_type_size(s.type), s.type, s.norm);
                oo += snprintf(line + oo, sizeof line - oo, " %.4f", comp[c]);
            }
            if (a == 0 && w2v && o2w) {
                float p[4] = {comp[0], comp[1], comp[2], 1.f}, wp[4], cp[4];
                for (int j = 0; j < 4; j++) wp[j] = p[0] * o2w[4 * j] + p[1] * o2w[4 * j + 1] + p[2] * o2w[4 * j + 2] + p[3] * o2w[4 * j + 3];
                for (int i = 0; i < 4; i++) cp[i] = w2v[i] * wp[0] + w2v[4 + i] * wp[1] + w2v[8 + i] * wp[2] + w2v[12 + i] * wp[3];
                oo += snprintf(line + oo, sizeof line - oo, "  => clip %.3f %.3f %.3f %.3f", cp[0], cp[1], cp[2], cp[3]);
                if (cp[3] != 0.f) oo += snprintf(line + oo, sizeof line - oo, "  ndc %.3f %.3f %.3f", cp[0] / cp[3], cp[1] / cp[3], cp[2] / cp[3]);
            }
            LOG("%s", line);
        }
    }
}

// Called from hk_glDrawElements before each draw while a trace is running.
void trace_draw(GLenum mode, GLsizei count, GLenum type, const void* idx) {
    if (g_traceFrames > 0) {
        GLuint tex = g_tex2d[0];
        auto it = g_texInfo.find(tex);
        GLint vp[4];
        glGetIntegerv(GL_VIEWPORT, vp);
        GLboolean mask = 1;
        glGetBooleanv(GL_DEPTH_WRITEMASK, &mask);
        GLint depthFunc = 0;
        glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
        char texdesc[96];
        if (it != g_texInfo.end())
            snprintf(texdesc, sizeof texdesc, "%dx%d fmt=0x%x%s minf=0x%x magf=0x%x", it->second.w, it->second.h, it->second.fmt,
                     it->second.compressed ? " comp" : "", it->second.minf, it->second.magf);
        else
            snprintf(texdesc, sizeof texdesc, "unknown");
        LOG("draw mode=%u count=%d prog=%u tex=%u (%s) fbo=%u vp=%d,%d,%d,%d blend=%d depth=%d(func 0x%x mask %d) cull=%d", mode, count,
            g_prog, tex, texdesc, g_boundFbo_fwd, vp[0], vp[1], vp[2], vp[3], glIsEnabled(GL_BLEND), glIsEnabled(GL_DEPTH_TEST),
            depthFunc, mask, glIsEnabled(GL_CULL_FACE));
        log_program_uniforms();
        log_draw_state();
        log_program_source(g_prog);
        log_draw_vertices(mode, count, type, idx);
    }
    if (g_logMatrices > 0 && g_traceFrames > 0) { g_logMatrices--; LOG("  matrices for draw (prog %u, %d indices):", g_prog, count); log_wtv_matrices(); }
}

// ...and after it: the per-draw readback of `debug.mpvr.gltrace d`.
void trace_after_draw() {
    if (g_traceFrames > 0 && g_traceDumps && g_traceDumpCount < 10) {
        char name[32];
        snprintf(name, sizeof name, "tr_%d.bmp", g_traceDumpCount++);
        dump_bmp(name, 4);
    }
}

void trace_frame_end() {
    if (g_traceFrames > 0) { g_traceFrames--; LOG("---- swap ----"); }
}

// The `debug.mpvr.*` triggers that act once per property change (checked every 15th frame), plus `dump` for one numbered frame.
static char g_primeGl[PROP_VALUE_MAX], g_primeTd[PROP_VALUE_MAX], g_primeBt[PROP_VALUE_MAX];
void trace_poll() {
    char prop[PROP_VALUE_MAX] = {0};
    __system_property_get(WARVR_PROP("dump"), prop);
    if (prop[0] && g_frame == (uint64_t)atoll(prop)) dump_bmp("shot.bmp");
    if (g_frame % 15 == 0) {  // `adb shell setprop debug.mpvr.shot <anything new>` grabs the current frame
        static char last[PROP_VALUE_MAX];
        char shot[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("shot"), shot);
        // Triggers fire on a *change* of the property; values left over from an earlier run must not fire at startup.
        static bool primed;
        if (!primed) {
            primed = true;
            strcpy(last, shot);
            __system_property_get(WARVR_PROP("gltrace"), g_primeGl);
            __system_property_get(WARVR_PROP("texdump"), g_primeTd);
            __system_property_get(WARVR_PROP("bt"), g_primeBt);
        }
        if (shot[0] && strcmp(shot, last) != 0) {
            strcpy(last, shot);
            if (shot[0] == 'a') dump_alpha_bmp("shot_alpha.bmp");   // the alpha channel of the 2D picture as grey levels
            else dump_bmp("shot.bmp", shot[0] == 'q' ? 4 : 1);  // values starting with 'q' give a small image
            if (g_hooks.on_shot) g_hooks.on_shot();
        }
        static char lastGl[PROP_VALUE_MAX];
        if (g_primeGl[0]) { strcpy(lastGl, g_primeGl); g_primeGl[0] = 0; }
        char glp[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("gltrace"), glp);
        if (glp[0] && strcmp(glp, lastGl) != 0) {
            strcpy(lastGl, glp);
            g_traceFrames = 2;
            g_traceDumps = glp[0] == 'd';
            g_traceDumpCount = 0;
            trace_session_reset();
            LOG("gltrace: next 2 frames%s", g_traceDumps ? " (with per-draw readback)" : "");
        }
        static char lastTd[PROP_VALUE_MAX];
        if (g_primeTd[0]) { strcpy(lastTd, g_primeTd); g_primeTd[0] = 0; }
        char tdp[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("texdump"), tdp);
        if (tdp[0] && strcmp(tdp, lastTd) != 0) {
            strcpy(lastTd, tdp);
            if (tdp[0] == 'l') list_big_textures(); else dump_texture((GLuint)atoi(tdp));
        }
        static char lastEye[PROP_VALUE_MAX];
        char eyp[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("eyeshot"), eyp);
        static bool eyePrimed;
        if (!eyePrimed) { eyePrimed = true; strcpy(lastEye, eyp); }
        if (eyp[0] && strcmp(eyp, lastEye) != 0) { strcpy(lastEye, eyp); g_eyeShot = true; }
        static char lastBt[PROP_VALUE_MAX];
        if (g_primeBt[0]) { strcpy(lastBt, g_primeBt); g_primeBt[0] = 0; }
        char btp[PROP_VALUE_MAX] = {0};
        __system_property_get(WARVR_PROP("bt"), btp);
        if (btp[0] && strcmp(btp, lastBt) != 0) {
            strcpy(lastBt, btp);
            log_game_state();
        }
    }
}

void trace_install_gl() {
#define PATCH_GL(name) real_##name = (decltype(real_##name))dlsym(RTLD_DEFAULT, #name); got_patch(g_libName, #name, (void*)hk_##name)
    // These only keep shadow state (textures, uniforms, buffers, shader sources) for the on-demand draw trace and the dumps.
    PATCH_GL(glActiveTexture); PATCH_GL(glBindTexture); PATCH_GL(glTexImage2D); PATCH_GL(glCompressedTexImage2D);
    PATCH_GL(glDeleteTextures); PATCH_GL(glUseProgram);
    PATCH_GL(glTexParameteri); PATCH_GL(glTexParameterf);
    PATCH_GL(glGetUniformLocation); PATCH_GL(glUniform1i); PATCH_GL(glUniform1f); PATCH_GL(glUniform3f);
    PATCH_GL(glUniform3fv); PATCH_GL(glUniform4fv); PATCH_GL(glUniformMatrix4fv); PATCH_GL(glReadPixels);
    PATCH_GL(glBindBuffer); PATCH_GL(glBufferData); PATCH_GL(glDeleteBuffers); PATCH_GL(glVertexAttribPointer);
    PATCH_GL(glEnableVertexAttribArray); PATCH_GL(glDisableVertexAttribArray); PATCH_GL(glShaderSource);
    PATCH_GL(glAttachShader); PATCH_GL(glBindAttribLocation); PATCH_GL(glDepthRangef); PATCH_GL(glScissor);
#undef PATCH_GL
}
