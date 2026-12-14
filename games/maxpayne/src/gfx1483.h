// MPVR_GFX_EXTRA_DEV1483 (10.483): MSAA of the eye images (GL_EXT_multisampled_render_to_texture: the tiler resolves on chip)
// and the performance readout (FPS + GPU ms, seven-segment digits in both eyes, house and game alike).
#pragma once
#include <EGL/egl.h>
#include <time.h>
int g_msaa1483 = 0;   // 0 off, 1 2x, 2 4x: the settings key msaa, read once at start (game_render_size)
extern float g_perfHud1483;   // settings.cpp
extern float g_hostHz1483; extern int g_hostRefresh1483; int g_refreshGame1483 = 72; int g_houseW1485, g_houseH1485; static float s_hPct1485; void host_stereo_rect1485(int w, int h);   /* MPVR_HOUSE_RES_DEV1485 */   /* MPVR_GAME_RES_SLIDER_DEV1484: the house stays at 72 Hz */    // core/main.cpp: the display refresh rate now
typedef void (*PfnFbTexMs1483)(GLenum, GLenum, GLenum, GLuint, GLint, GLsizei);
typedef void (*PfnRbMs1483)(GLenum, GLsizei, GLenum, GLsizei, GLsizei);
static PfnFbTexMs1483 s_fbTexMs1483; static PfnRbMs1483 s_rbMs1483;
static int msaa_n1483() { static int n = -1; if (n >= 0) return n; n = 0; const int want = g_msaa1483 >= 2 ? 4 : g_msaa1483 == 1 ? 2 : 0;
    const char* ex = (const char*)glGetString(GL_EXTENSIONS); const bool has = ex && strstr(ex, "GL_EXT_multisampled_render_to_texture"); GLint mx = 0;
    if (want && has) { s_fbTexMs1483 = (PfnFbTexMs1483)eglGetProcAddress("glFramebufferTexture2DMultisampleEXT"); s_rbMs1483 = (PfnRbMs1483)eglGetProcAddress("glRenderbufferStorageMultisampleEXT"); glGetIntegerv(0x8D57, &mx); if (s_fbTexMs1483 && s_rbMs1483 && mx >= 2) n = want < mx ? want : mx; }
    LOG("MPVR_GFX_EXTRA_DEV1483: MSAA of the eye images %dx (asked %dx, extension %s, max %d)", n, want, has ? "yes" : "NO", mx); return n; }
static void msaa_attach1483(GLuint tex) { const int n = msaa_n1483(); if (n > 1 && tex) s_fbTexMs1483(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0, n); else glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0); }
static void msaa_storage1483(int w, int h) { const int n = msaa_n1483(); if (n > 1) s_rbMs1483(GL_RENDERBUFFER, n, GL_DEPTH24_STENCIL8, w, h); else glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h); }
static GLuint eye_depth1483(GLuint plain, int w, int h) {   // the game's eye depth: its own multisampled one (g_depth also serves the flat game target)
    if (msaa_n1483() <= 1) return plain; static GLuint rb; static int rw, rh;
    if (!rb || rw != w || rh != h) { if (!rb) glGenRenderbuffers(1, &rb); GLint pr = 0; glGetIntegerv(GL_RENDERBUFFER_BINDING, &pr); glBindRenderbuffer(GL_RENDERBUFFER, rb); msaa_storage1483(w, h); glBindRenderbuffer(GL_RENDERBUFFER, (GLuint)pr); rw = w; rh = h; LOG("MPVR_GFX_EXTRA_DEV1483: game eye depth %dx%d with %dx MSAA", w, h, msaa_n1483()); }
    return rb; }
// --- the performance readout
typedef void (*PfnQc1483)(GLuint, GLenum); typedef void (*PfnQr64_1483)(GLuint, GLenum, GLuint64*);
static PfnQc1483 s_qc1483; static PfnQr64_1483 s_qr1483; static GLuint s_q1483[4][2], s_phProg1483, s_phVao1483; static GLint s_phRect1483, s_phCol1483;
static int s_qi1483, s_qOk1483 = -1, s_phN1483, s_gpuN1483; static bool s_qUsed1483[4], s_qBegun1483; static double s_phLast1483, s_phAcc1483; static float s_phFps1483, s_phGpu1483 = -1.f, s_gpuAcc1483;
extern float g_gpuLast1189; extern bool g_gpuNeed1189;   /* MPVR_DYNRES_1189: the timer also without the readout */ int dyn_pct1189();
static double ph_now1483() { timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec + ts.tv_nsec * 1e-9; }
static void perf_hud_begin1483() {   // once a frame, before the first eye is drawn
    s_qBegun1483 = false; if (g_perfHud1483 < 0.5f && !g_gpuNeed1189) { s_phLast1483 = 0; return; }
    if (s_qOk1483 < 0) { const char* ex = (const char*)glGetString(GL_EXTENSIONS); s_qOk1483 = 0;
        if (ex && strstr(ex, "GL_EXT_disjoint_timer_query")) { s_qc1483 = (PfnQc1483)eglGetProcAddress("glQueryCounterEXT"); s_qr1483 = (PfnQr64_1483)eglGetProcAddress("glGetQueryObjectui64vEXT"); if (s_qc1483 && s_qr1483) { glGenQueries(8, &s_q1483[0][0]); s_qOk1483 = 1; } }
        LOG("MPVR_PERF_HUD_DEV1483: performance readout on, GPU timestamps %s", s_qOk1483 ? "yes" : "NOT available (FPS only)"); }
    const double t = ph_now1483();
    if (s_phLast1483 > 0 && t - s_phLast1483 < 1.0) { s_phAcc1483 += t - s_phLast1483; s_phN1483++;
        if (s_phAcc1483 >= 0.5) { s_phFps1483 = (float)(s_phN1483 / s_phAcc1483); s_phAcc1483 = 0; s_phN1483 = 0; if (s_gpuN1483) { s_phGpu1483 = s_gpuAcc1483 / s_gpuN1483; s_gpuAcc1483 = 0; s_gpuN1483 = 0; }
            static double lg; if (t - lg > 5.0) { lg = t; LOG("MPVR_PERF_HUD_DEV1483: %.1f fps (display %.0f Hz), GPU %.2f ms", s_phFps1483, g_hostHz1483, s_phGpu1483); } } }
    s_phLast1483 = t;
    if (s_qOk1483 > 0) { const int i = s_qi1483;
        if (s_qUsed1483[i]) { GLuint av = 0; glGetQueryObjectuiv(s_q1483[i][1], GL_QUERY_RESULT_AVAILABLE, &av);
            if (av) { GLuint64 a = 0, b = 0; s_qr1483(s_q1483[i][0], GL_QUERY_RESULT, &a); s_qr1483(s_q1483[i][1], GL_QUERY_RESULT, &b); GLint dj = 0; glGetIntegerv(0x8FBB, &dj); if (!dj && b > a && b - a < 200000000ull) { g_gpuLast1189 = (float)((double)(b - a) * 1e-6); s_gpuAcc1483 += g_gpuLast1189; s_gpuN1483++; } }
            s_qUsed1483[i] = false; }
        s_qc1483(s_q1483[i][0], 0x8E28); s_qBegun1483 = true; } }
static void ph_rect1483(float x, float y, float w, float h) { glUniform4f(s_phRect1483, x, y, w, h); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
static void ph_text1483(const char* s, float x, float y, float h) {   // seven-segment digits, '.' and ' ', left edge x, centre y (NDC)
    static const unsigned char sg[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f}; const float w = h * 0.55f, t = h * 0.13f, gap = h * 0.25f;
    for (; *s; s++) { const char ch = *s; if (ch == '.') { ph_rect1483(x, y - h * 0.5f, t, t); x += t + gap; continue; } if (ch < '0' || ch > '9') { x += w + gap; continue; }
        const unsigned m = sg[ch - '0'];
        if (m & 1) ph_rect1483(x, y + h * 0.5f - t, w, t); if (m & 8) ph_rect1483(x, y - h * 0.5f, w, t); if (m & 64) ph_rect1483(x, y - t * 0.5f, w, t);
        if (m & 2) ph_rect1483(x + w - t, y, t, h * 0.5f); if (m & 4) ph_rect1483(x + w - t, y - h * 0.5f, t, h * 0.5f);
        if (m & 32) ph_rect1483(x, y, t, h * 0.5f); if (m & 16) ph_rect1483(x, y - h * 0.5f, t, h * 0.5f);
        x += w + gap; } }
static void perf_hud_eye1483(int e, int w, int h) {   // at the end of each eye, into the bound eye framebuffer
    if (g_perfHud1483 < 0.5f && !g_gpuNeed1189) return;
    if (e == 1 && s_qOk1483 > 0 && s_qBegun1483) { s_qc1483(s_q1483[s_qi1483][1], 0x8E28); s_qUsed1483[s_qi1483] = true; s_qi1483 = (s_qi1483 + 1) & 3; s_qBegun1483 = false; }
    if (g_perfHud1483 < 0.5f) return;
    if (!s_phProg1483) { const char* vs = "#version 300 es\nuniform vec4 r; void main(){ vec2 p = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1)); gl_Position = vec4(r.xy + p * r.zw, 0.0, 1.0); }\n";
        const char* fs = "#version 300 es\nprecision mediump float; uniform vec4 c; out vec4 o; void main(){ o = c; }\n";
        GLuint a = glCreateShader(GL_VERTEX_SHADER), b = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(a, 1, &vs, nullptr); glCompileShader(a); glShaderSource(b, 1, &fs, nullptr); glCompileShader(b);
        s_phProg1483 = glCreateProgram(); glAttachShader(s_phProg1483, a); glAttachShader(s_phProg1483, b); glLinkProgram(s_phProg1483); s_phRect1483 = glGetUniformLocation(s_phProg1483, "r"); s_phCol1483 = glGetUniformLocation(s_phProg1483, "c"); glGenVertexArrays(1, &s_phVao1483); }
    GLint pProg = 0, pVao = 0, pVp[4]; glGetIntegerv(GL_CURRENT_PROGRAM, &pProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_VIEWPORT, pVp);
    const GLboolean bl = glIsEnabled(GL_BLEND), dt = glIsEnabled(GL_DEPTH_TEST), cf = glIsEnabled(GL_CULL_FACE), sc = glIsEnabled(GL_SCISSOR_TEST), st = glIsEnabled(GL_STENCIL_TEST); GLboolean dm = GL_TRUE; glGetBooleanv(GL_DEPTH_WRITEMASK, &dm);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST); glDisable(GL_STENCIL_TEST); glDepthMask(GL_FALSE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glViewport(0, 0, w, h); glUseProgram(s_phProg1483); glBindVertexArray(s_phVao1483);
    const float x0 = -0.15f, y0 = -0.40f, hz = g_hostHz1483 > 1.f ? g_hostHz1483 : 72.f;
    glUniform4f(s_phCol1483, 0.f, 0.f, 0.f, 0.6f); ph_rect1483(x0 - 0.02f, y0 - 0.045f, 0.34f, 0.09f);
    char b[16]; snprintf(b, sizeof b, "%d", (int)lroundf(s_phFps1483)); const float f = s_phFps1483 / hz;
    if (f >= 0.97f) glUniform4f(s_phCol1483, 0.25f, 0.9f, 0.35f, 1.f); else if (f >= 0.85f) glUniform4f(s_phCol1483, 0.95f, 0.8f, 0.2f, 1.f); else glUniform4f(s_phCol1483, 0.95f, 0.2f, 0.15f, 1.f);
    ph_text1483(b, x0, y0, 0.06f);
    if (s_phGpu1483 >= 0.f) { snprintf(b, sizeof b, "%.1f", s_phGpu1483); if (s_phGpu1483 > 1000.f / hz) glUniform4f(s_phCol1483, 0.95f, 0.2f, 0.15f, 1.f); else glUniform4f(s_phCol1483, 0.9f, 0.9f, 0.88f, 1.f); ph_text1483(b, x0 + 0.15f, y0, 0.045f); }
    if (const int pc = dyn_pct1189()) { glUniform4f(s_phCol1483, 0.f, 0.f, 0.f, 0.6f); ph_rect1483(x0 - 0.02f, y0 - 0.115f, 0.15f, 0.07f); snprintf(b, sizeof b, "%d", pc); if (pc >= 100) glUniform4f(s_phCol1483, 0.25f, 0.9f, 0.35f, 1.f); else glUniform4f(s_phCol1483, 0.95f, 0.8f, 0.2f, 1.f); ph_text1483(b, x0, y0 - 0.08f, 0.045f); }   /* MPVR_DYNRES_1189: the resolution now, % */
    glBindVertexArray((GLuint)pVao); glUseProgram((GLuint)pProg); glViewport(pVp[0], pVp[1], pVp[2], pVp[3]); glDepthMask(dm);
    if (!bl) glDisable(GL_BLEND); if (dt) glEnable(GL_DEPTH_TEST); if (cf) glEnable(GL_CULL_FACE); if (sc) glEnable(GL_SCISSOR_TEST); if (st) glEnable(GL_STENCIL_TEST); }
