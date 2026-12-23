// MPVR host app: the OpenXR + GLES session on Quest (controllers, per-eye swapchains, the HUD quad) that the game port in game.cpp runs inside.
// `debug.mpvr.mode scene` shows a head-tracked test scene (cubes and a checkered floor) instead of the game, to check a runtime's session and matrices.

#include <android_native_app_glue.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <jni.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/system_properties.h>
#include <vector>

#include "game.h"
#include "audio.h"
#include "host.h"

#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#include "identity.h"
// MPVR_FOVEATION_DEV576: the edges of the eye images at a lower density (XR_FB_foveation_configuration); saves GPU where the swapchain itself is drawn to.
int g_hostRefresh1483 = 72, g_hostSharpen1483 = 0; float g_hostHz1483 = 72.f; static bool g_rrExt1483, g_lsExt1483;   /* MPVR_GFX_EXTRA_DEV1483 (settings.cpp) */
static bool g_perfExt1498;   /* MPVR_PERF_MAX_DEV1498 */
static int g_rectW1485, g_rectH1485; void host_stereo_rect1485(int w, int h) { g_rectW1485 = w; g_rectH1485 = h; }   /* MPVR_HOUSE_RES_DEV1485 */
int g_hostFoveation = 0;   // 0 off, 1 low, 2 medium, 3 high (settings.cpp)
static bool g_fovExt;
static void host_foveation_apply(XrInstance inst, XrSession session, XrSwapchain a, XrSwapchain b, int level) {
    PFN_xrCreateFoveationProfileFB create = nullptr; PFN_xrDestroyFoveationProfileFB destroy = nullptr; PFN_xrUpdateSwapchainFB update = nullptr;
    xrGetInstanceProcAddr(inst, "xrCreateFoveationProfileFB", (PFN_xrVoidFunction*)&create);
    xrGetInstanceProcAddr(inst, "xrDestroyFoveationProfileFB", (PFN_xrVoidFunction*)&destroy);
    xrGetInstanceProcAddr(inst, "xrUpdateSwapchainFB", (PFN_xrVoidFunction*)&update);
    if (!create || !destroy || !update) return;
    XrFoveationLevelProfileCreateInfoFB lv{XR_TYPE_FOVEATION_LEVEL_PROFILE_CREATE_INFO_FB};
    lv.level = level == 3 ? XR_FOVEATION_LEVEL_HIGH_FB : level == 2 ? XR_FOVEATION_LEVEL_MEDIUM_FB : level == 1 ? XR_FOVEATION_LEVEL_LOW_FB : XR_FOVEATION_LEVEL_NONE_FB;
    lv.verticalOffset = 0.f; lv.dynamic = XR_FOVEATION_DYNAMIC_DISABLED_FB;
    XrFoveationProfileCreateInfoFB pi{XR_TYPE_FOVEATION_PROFILE_CREATE_INFO_FB}; pi.next = &lv;
    XrFoveationProfileFB profile = XR_NULL_HANDLE;
    const XrResult r = create(session, &pi, &profile);
    if (XR_SUCCEEDED(r)) {
        XrSwapchainStateFoveationFB st{XR_TYPE_SWAPCHAIN_STATE_FOVEATION_FB}; st.profile = profile;
        update(a, (const XrSwapchainStateBaseHeaderFB*)&st); update(b, (const XrSwapchainStateBaseHeaderFB*)&st);
        destroy(profile);
    }
    __android_log_print(ANDROID_LOG_INFO, "MPVR", "MPVR_FOVEATION_DEV576: level %d (%d)", level, (int)r);
}
#define TAG WARVR_LOG_TAG

__attribute__((weak)) void game_hand_adjust1590(HostHand*) {}   // MPVR_RIGHT_HAND_DEV1590: a game may move a hand right after it is read
__attribute__((weak)) void game_render_size(android_app*, int*, int*) {}   // the default: keep the size the host proposes (see game.h)
#define LOG(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
extern "C" __attribute__((weak)) float mpvr_grip_toggle1160(); extern "C" __attribute__((weak)) bool mpvr_grip_holds1160(int);   /* MPVR_GRIP_TOGGLE_1160 */
static bool g_pmExt1189; static XrInstance g_pmInst1189; static XrSession g_pmSes1189;   /* MPVR_DYNRES_1189 */
static void perf_max1498(XrInstance inst, XrSession ses) { g_pmInst1189 = inst; g_pmSes1189 = ses;
    if (!g_perfExt1498) { LOG("MPVR_PERF_MAX_DEV1498: XR_EXT_performance_settings not offered: CPU / GPU levels left to the system"); return; }
    PFN_xrPerfSettingsSetPerformanceLevelEXT set = nullptr; xrGetInstanceProcAddr(inst, "xrPerfSettingsSetPerformanceLevelEXT", (PFN_xrVoidFunction*)&set); if (!set) { LOG("MPVR_PERF_MAX_DEV1498: no xrPerfSettingsSetPerformanceLevelEXT"); return; }
    const XrPerfSettingsDomainEXT dom[2] = {XR_PERF_SETTINGS_DOMAIN_CPU_EXT, XR_PERF_SETTINGS_DOMAIN_GPU_EXT}; const char* nm[2] = {"CPU", "GPU"};
    for (int i = 0; i < 2; i++) { XrResult r = set(ses, dom[i], XR_PERF_SETTINGS_LEVEL_BOOST_EXT); const char* lv = "BOOST (max)";
        if (XR_FAILED(r)) { r = set(ses, dom[i], XR_PERF_SETTINGS_LEVEL_SUSTAINED_HIGH_EXT); lv = "SUSTAINED_HIGH"; }
        LOG("MPVR_PERF_MAX_DEV1498: %s level %s: %s (%d)", nm[i], lv, XR_SUCCEEDED(r) ? "set" : "REFUSED", (int)r); } }

static void die(const char* what, int code, const char* file, int line) {
    __android_log_print(ANDROID_LOG_ERROR, TAG, "FATAL %s = %d (%s:%d)", what, code, file, line);
    exit(1);
}
#define XR(x) do { XrResult r_ = (x); if (XR_FAILED(r_)) die(#x, (int)r_, __FILE__, __LINE__); } while (0)

struct Eye {
    XrSwapchain swapchain = XR_NULL_HANDLE;
    int32_t width = 0, height = 0;
    std::vector<XrSwapchainImageOpenGLESKHR> images;
    GLuint depth = 0;
};

struct App {
    android_app* android = nullptr;
    bool resumed = false;
    bool sessionRunning = false;
    bool exitRequested = false;
    XrSessionState state = XR_SESSION_STATE_UNKNOWN;

    EGLDisplay dpy = EGL_NO_DISPLAY;
    EGLConfig cfg = nullptr;
    EGLContext ctx = EGL_NO_CONTEXT;
    EGLSurface pbuffer = EGL_NO_SURFACE;

    XrInstance instance = XR_NULL_HANDLE;
    XrSystemId system = XR_NULL_SYSTEM_ID;
    XrSession session = XR_NULL_HANDLE;
    XrSpace space = XR_NULL_HANDLE;
    XrSpace stage1299 = XR_NULL_HANDLE;   /* MPVR_FLOOR_1299: the real floor */
    Eye eyes[2];
    GLuint fbo = 0;
};

static App g;

// ---- matrix helpers (column-major, OpenGL convention) -------------------------------------

struct Mat4 { float m[16]; };

static Mat4 mat_identity() { Mat4 r{}; r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.f; return r; }

static Mat4 mat_mul(const Mat4& a, const Mat4& b) {
    Mat4 r{};
    for (int c = 0; c < 4; c++)
        for (int row = 0; row < 4; row++) {
            float v = 0;
            for (int k = 0; k < 4; k++) v += a.m[k * 4 + row] * b.m[c * 4 + k];
            r.m[c * 4 + row] = v;
        }
    return r;
}

static Mat4 mat_translate(float x, float y, float z) { Mat4 r = mat_identity(); r.m[12] = x; r.m[13] = y; r.m[14] = z; return r; }
static Mat4 mat_scale(float x, float y, float z) { Mat4 r = mat_identity(); r.m[0] = x; r.m[5] = y; r.m[10] = z; return r; }

// Rotation matrix from a unit quaternion.
static Mat4 mat_from_quat(const XrQuaternionf& q) {
    float x = q.x, y = q.y, z = q.z, w = q.w;
    Mat4 r = mat_identity();
    r.m[0] = 1 - 2 * (y * y + z * z); r.m[1] = 2 * (x * y + z * w);     r.m[2] = 2 * (x * z - y * w);
    r.m[4] = 2 * (x * y - z * w);     r.m[5] = 1 - 2 * (x * x + z * z); r.m[6] = 2 * (y * z + x * w);
    r.m[8] = 2 * (x * z + y * w);     r.m[9] = 2 * (y * z - x * w);     r.m[10] = 1 - 2 * (x * x + y * y);
    return r;
}

// View matrix = inverse of the eye pose (pose is rigid: transpose the rotation, rotate the negated position).
static Mat4 mat_view_from_pose(const XrPosef& pose) {
    Mat4 rot = mat_from_quat(pose.orientation);
    Mat4 t = mat_identity();
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) t.m[j * 4 + i] = rot.m[i * 4 + j];  // transpose
    Mat4 neg = mat_translate(-pose.position.x, -pose.position.y, -pose.position.z);
    return mat_mul(t, neg);
}

// Off-axis perspective projection from OpenXR fov angles (OpenGL clip space, -1..1 depth).
static Mat4 mat_projection_from_fov(const XrFovf& fov, float zn, float zf) {
    float tl = tanf(fov.angleLeft), tr = tanf(fov.angleRight), tu = tanf(fov.angleUp), td = tanf(fov.angleDown);
    float w = tr - tl, h = tu - td;
    Mat4 r{};
    r.m[0] = 2.f / w;
    r.m[5] = 2.f / h;
    r.m[8] = (tr + tl) / w;
    r.m[9] = (tu + td) / h;
    r.m[10] = -(zf + zn) / (zf - zn);
    r.m[11] = -1.f;
    r.m[14] = -2.f * zf * zn / (zf - zn);
    return r;
}

// ---- test scene -----------------------------------------------------------------------------

static GLuint g_prog, g_vao, g_vbo, g_ibo;
static GLint g_uVP, g_uModel, g_uFloor;
static const int kCubeIndexCount = 36;

static GLuint compile(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[512]; glGetShaderInfoLog(sh, sizeof log, nullptr, log); die(log, 0, __FILE__, __LINE__); }
    return sh;
}

static void init_scene() {
    const char* vs = "#version 300 es\n"
        "layout(location=0) in vec3 aPos; layout(location=1) in vec3 aCol;\n"
        "uniform mat4 uVP; uniform mat4 uModel; out vec3 vCol; out vec3 vWorld;\n"
        "void main(){ vec4 w = uModel*vec4(aPos,1.0); vWorld = w.xyz; vCol = aCol; gl_Position = uVP*w; }\n";
    const char* fs = "#version 300 es\nprecision mediump float;\n"
        "in vec3 vCol; in vec3 vWorld; uniform int uFloor; out vec4 o;\n"
        "void main(){ vec3 c = vCol;\n"
        "  if (uFloor==1) { vec2 g = floor(vWorld.xz*1.0); float k = mod(g.x+g.y, 2.0);\n"
        "    c = mix(vec3(0.10,0.10,0.12), vec3(0.28,0.28,0.32), k); }\n"
        "  o = vec4(c,1.0); }\n";
    g_prog = glCreateProgram();
    glAttachShader(g_prog, compile(GL_VERTEX_SHADER, vs));
    glAttachShader(g_prog, compile(GL_FRAGMENT_SHADER, fs));
    glLinkProgram(g_prog);
    g_uVP = glGetUniformLocation(g_prog, "uVP");
    g_uModel = glGetUniformLocation(g_prog, "uModel");
    g_uFloor = glGetUniformLocation(g_prog, "uFloor");

    // Unit cube (24 verts, a distinct colour per face) followed by a floor quad (4 verts).
    static const float faceCol[6][3] = {{0.9f,0.2f,0.2f},{0.2f,0.8f,0.3f},{0.2f,0.4f,0.95f},{0.95f,0.85f,0.2f},{0.8f,0.3f,0.85f},{0.2f,0.85f,0.85f}};
    static const float n[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    static const float u[6][3] = {{0,0,-1},{0,0,1},{1,0,0},{1,0,0},{1,0,0},{-1,0,0}};
    std::vector<float> v;
    std::vector<unsigned short> idx;
    for (int f = 0; f < 6; f++) {
        float vx = n[f][1] * u[f][2] - n[f][2] * u[f][1];
        float vy = n[f][2] * u[f][0] - n[f][0] * u[f][2];
        float vz = n[f][0] * u[f][1] - n[f][1] * u[f][0];
        float vv[3] = {vx, vy, vz};
        unsigned short base = (unsigned short)(v.size() / 6);
        for (int k = 0; k < 4; k++) {
            float su = (k == 0 || k == 3) ? -1.f : 1.f, sv = (k < 2) ? -1.f : 1.f;
            for (int a = 0; a < 3; a++) v.push_back(n[f][a] * 0.5f + u[f][a] * 0.5f * su + vv[a] * 0.5f * sv);
            for (int a = 0; a < 3; a++) v.push_back(faceCol[f][a]);
        }
        unsigned short q[6] = {0, 1, 2, 0, 2, 3};
        for (unsigned short i : q) idx.push_back(base + i);
    }
    unsigned short floorBase = (unsigned short)(v.size() / 6);
    const float fl[4][3] = {{-30, 0, -30}, {30, 0, -30}, {30, 0, 30}, {-30, 0, 30}};
    for (auto& p : fl) { v.insert(v.end(), {p[0], p[1], p[2], 0.f, 0.f, 0.f}); }
    for (unsigned short i : {0, 1, 2, 0, 2, 3}) idx.push_back(floorBase + i);

    glGenVertexArrays(1, &g_vao);
    glBindVertexArray(g_vao);
    glGenBuffers(1, &g_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &g_ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned short), idx.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, (void*)12);
    glBindVertexArray(0);
}

static void draw_cube(float x, float y, float z, float sx, float sy, float sz) {
    Mat4 m = mat_mul(mat_translate(x, y, z), mat_scale(sx, sy, sz));
    glUniformMatrix4fv(g_uModel, 1, GL_FALSE, m.m);
    glUniform1i(g_uFloor, 0);
    glDrawElements(GL_TRIANGLES, kCubeIndexCount, GL_UNSIGNED_SHORT, nullptr);
}

static void draw_scene(const XrView& view, int w, int h) {
    Mat4 vp = mat_mul(mat_projection_from_fov(view.fov, 0.05f, 100.f), mat_view_from_pose(view.pose));
    glViewport(0, 0, w, h);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glUseProgram(g_prog);
    glUniformMatrix4fv(g_uVP, 1, GL_FALSE, vp.m);
    glBindVertexArray(g_vao);

    // Floor 1.6 m below the starting head position.
    Mat4 fm = mat_translate(0.f, -1.6f, 0.f);
    glUniformMatrix4fv(g_uModel, 1, GL_FALSE, fm.m);
    glUniform1i(g_uFloor, 1);
    glDisable(GL_CULL_FACE);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, (void*)(kCubeIndexCount * sizeof(unsigned short)));
    glEnable(GL_CULL_FACE);

    draw_cube(0.f, 0.f, -2.f, 0.4f, 0.4f, 0.4f);      // straight ahead
    draw_cube(1.5f, 0.3f, -1.5f, 0.25f, 0.5f, 0.25f);  // right
    draw_cube(-1.5f, -0.2f, -2.5f, 0.3f, 0.3f, 0.3f);  // left
    draw_cube(0.f, 1.2f, -3.f, 0.5f, 0.2f, 0.5f);      // above
    draw_cube(0.f, -1.2f, -1.2f, 0.2f, 0.4f, 0.2f);    // near the floor
    draw_cube(0.f, 0.f, 2.5f, 0.4f, 0.4f, 0.4f);       // behind you

    glBindVertexArray(0);
    glDisable(GL_DEPTH_TEST);
}

// ---- EGL ----------------------------------------------------------------------------------

static void init_egl() {
    g.dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(g.dpy, nullptr, nullptr);
    const EGLint cfgAttrs[] = {EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
                               EGL_DEPTH_SIZE, 0, EGL_STENCIL_SIZE, 0,
                               EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE};
    EGLint n = 0;
    if (!eglChooseConfig(g.dpy, cfgAttrs, &g.cfg, 1, &n) || n < 1) die("eglChooseConfig", 0, __FILE__, __LINE__);
    const EGLint ctxAttrs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    g.ctx = eglCreateContext(g.dpy, g.cfg, EGL_NO_CONTEXT, ctxAttrs);
    if (g.ctx == EGL_NO_CONTEXT) die("eglCreateContext", eglGetError(), __FILE__, __LINE__);
    const EGLint pbAttrs[] = {EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE};
    g.pbuffer = eglCreatePbufferSurface(g.dpy, g.cfg, pbAttrs);
    if (!eglMakeCurrent(g.dpy, g.pbuffer, g.pbuffer, g.ctx)) die("eglMakeCurrent", eglGetError(), __FILE__, __LINE__);
    LOG("GL: %s | %s", glGetString(GL_RENDERER), glGetString(GL_VERSION));
}

// ---- OpenXR -------------------------------------------------------------------------------

static void init_input();

// withEyes: also create the per-eye swapchains used by the 3D test scene.
static void init_xr(bool withEyes) {
    PFN_xrInitializeLoaderKHR initLoader = nullptr;
    XR(xrGetInstanceProcAddr(XR_NULL_HANDLE, "xrInitializeLoaderKHR", (PFN_xrVoidFunction*)&initLoader));
    XrLoaderInitInfoAndroidKHR li{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};
    li.applicationVM = g.android->activity->vm;
    li.applicationContext = g.android->activity->clazz;
    XR(initLoader((const XrLoaderInitInfoBaseHeaderKHR*)&li));

    const char* exts[12] = {XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME, XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME};   /* MPVR_PERF_MAX_DEV1498: room for one more */
    uint32_t nExt = 2;
    {   // DEV576: only when the runtime has them
        uint32_t en = 0; xrEnumerateInstanceExtensionProperties(nullptr, 0, &en, nullptr);
        std::vector<XrExtensionProperties> ep(en, {XR_TYPE_EXTENSION_PROPERTIES}); if (en) xrEnumerateInstanceExtensionProperties(nullptr, en, &en, ep.data());
        const char* want[3] = {XR_FB_SWAPCHAIN_UPDATE_STATE_EXTENSION_NAME, XR_FB_FOVEATION_EXTENSION_NAME, XR_FB_FOVEATION_CONFIGURATION_EXTENSION_NAME}; int have = 0;
        for (const char* w : want) for (const auto& p : ep) if (!strcmp(p.extensionName, w)) { have++; break; }
        if (have == 3) { for (const char* w : want) exts[nExt++] = w; g_fovExt = true; }
        for (const auto& p : ep) { if (!strcmp(p.extensionName, XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME)) { exts[nExt++] = XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME; g_rrExt1483 = true; }   /* MPVR_GFX_EXTRA_DEV1483 */
            else if (!strcmp(p.extensionName, XR_FB_COMPOSITION_LAYER_SETTINGS_EXTENSION_NAME)) { exts[nExt++] = XR_FB_COMPOSITION_LAYER_SETTINGS_EXTENSION_NAME; g_lsExt1483 = true; }
            else if (!strcmp(p.extensionName, XR_META_PERFORMANCE_METRICS_EXTENSION_NAME)) { exts[nExt++] = XR_META_PERFORMANCE_METRICS_EXTENSION_NAME; g_pmExt1189 = true; }   /* MPVR_DYNRES_1189 */
            else if (!strcmp(p.extensionName, XR_EXT_PERFORMANCE_SETTINGS_EXTENSION_NAME)) { exts[nExt++] = XR_EXT_PERFORMANCE_SETTINGS_EXTENSION_NAME; g_perfExt1498 = true; } }   /* MPVR_PERF_MAX_DEV1498 */
    }
    XrInstanceCreateInfoAndroidKHR ai{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR};
    ai.applicationVM = g.android->activity->vm;
    ai.applicationActivity = g.android->activity->clazz;
    XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
    ci.next = &ai;
    strcpy(ci.applicationInfo.applicationName, WARVR_LOG_TAG);
    ci.applicationInfo.applicationVersion = 1;
    strcpy(ci.applicationInfo.engineName, "mpvr");
    ci.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 34);
    ci.enabledExtensionCount = nExt;
    ci.enabledExtensionNames = exts;
    XR(xrCreateInstance(&ci, &g.instance));

    XrInstanceProperties ip{XR_TYPE_INSTANCE_PROPERTIES};
    XR(xrGetInstanceProperties(g.instance, &ip));
    LOG("OpenXR runtime: %s %u.%u.%u", ip.runtimeName, XR_VERSION_MAJOR(ip.runtimeVersion),
        XR_VERSION_MINOR(ip.runtimeVersion), XR_VERSION_PATCH(ip.runtimeVersion));

    XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};
    si.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    XR(xrGetSystem(g.instance, &si, &g.system));

    PFN_xrGetOpenGLESGraphicsRequirementsKHR getReq = nullptr;
    XR(xrGetInstanceProcAddr(g.instance, "xrGetOpenGLESGraphicsRequirementsKHR", (PFN_xrVoidFunction*)&getReq));
    XrGraphicsRequirementsOpenGLESKHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};
    XR(getReq(g.instance, g.system, &req));

    XrGraphicsBindingOpenGLESAndroidKHR gb{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR};
    gb.display = g.dpy;
    gb.config = g.cfg;
    gb.context = g.ctx;
    XrSessionCreateInfo sci{XR_TYPE_SESSION_CREATE_INFO};
    sci.next = &gb;
    sci.systemId = g.system;
    XR(xrCreateSession(g.instance, &sci, &g.session));

    init_input();

    XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    rs.poseInReferenceSpace.orientation.w = 1.f;
    XR(xrCreateReferenceSpace(g.session, &rs, &g.space));
    { XrReferenceSpaceCreateInfo st{XR_TYPE_REFERENCE_SPACE_CREATE_INFO}; st.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_STAGE; st.poseInReferenceSpace.orientation.w = 1.f;   /* MPVR_FLOOR_1299 */
      const XrResult rr = xrCreateReferenceSpace(g.session, &st, &g.stage1299); if (!XR_SUCCEEDED(rr)) g.stage1299 = XR_NULL_HANDLE;
      LOG("MPVR_FLOOR_1299: the Quest floor (STAGE space) %s", g.stage1299 != XR_NULL_HANDLE ? "found: every recenter keeps the feet on it" : "NOT available: the height as before"); }

    if (!withEyes) return;
    uint32_t viewCount = 0;
    XR(xrEnumerateViewConfigurationViews(g.instance, g.system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &viewCount, nullptr));
    std::vector<XrViewConfigurationView> vcv(viewCount, {XR_TYPE_VIEW_CONFIGURATION_VIEW});
    XR(xrEnumerateViewConfigurationViews(g.instance, g.system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, viewCount, &viewCount, vcv.data()));
    if (viewCount != 2) die("viewCount", viewCount, __FILE__, __LINE__);

    uint32_t fmtCount = 0;
    XR(xrEnumerateSwapchainFormats(g.session, 0, &fmtCount, nullptr));
    std::vector<int64_t> fmts(fmtCount);
    XR(xrEnumerateSwapchainFormats(g.session, fmtCount, &fmtCount, fmts.data()));
    int64_t fmt = fmts[0];
    for (int64_t f : fmts) if (f == GL_SRGB8_ALPHA8) fmt = f;
    LOG("swapchain format %lld (of %u)", (long long)fmt, fmtCount);

    for (int e = 0; e < 2; e++) {
        Eye& eye = g.eyes[e];
        eye.width = vcv[e].recommendedImageRectWidth;
        eye.height = vcv[e].recommendedImageRectHeight;
        XrSwapchainCreateInfo sc{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        sc.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
        sc.format = fmt;
        sc.sampleCount = 1;
        sc.width = eye.width;
        sc.height = eye.height;
        sc.faceCount = 1;
        sc.arraySize = 1;
        sc.mipCount = 1;
        XR(xrCreateSwapchain(g.session, &sc, &eye.swapchain));
        uint32_t n = 0;
        XR(xrEnumerateSwapchainImages(eye.swapchain, 0, &n, nullptr));
        eye.images.assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
        XR(xrEnumerateSwapchainImages(eye.swapchain, n, &n, (XrSwapchainImageBaseHeader*)eye.images.data()));
        LOG("eye %d: %dx%d, %u images", e, eye.width, eye.height, n);
        glGenRenderbuffers(1, &eye.depth);
        glBindRenderbuffer(GL_RENDERBUFFER, eye.depth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, eye.width, eye.height);
    }
    glGenFramebuffers(1, &g.fbo);
    init_scene();
}

static bool g_recenterEvent;  // the system recentered the view (set while handling events)
static void handle_xr_events() {
    XrEventDataBuffer ev{XR_TYPE_EVENT_DATA_BUFFER};
    while (xrPollEvent(g.instance, &ev) == XR_SUCCESS) {
        if (ev.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
            auto* s = (XrEventDataSessionStateChanged*)&ev;
            g.state = s->state;
            LOG("session state -> %d", (int)s->state);
            switch (s->state) {
            case XR_SESSION_STATE_READY: {
                XrSessionBeginInfo bi{XR_TYPE_SESSION_BEGIN_INFO};
                bi.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                XR(xrBeginSession(g.session, &bi));
                g.sessionRunning = true;
                perf_max1498(g.instance, g.session);   /* MPVR_PERF_MAX_DEV1498 */
                break;
            }
            case XR_SESSION_STATE_STOPPING:
                XR(xrEndSession(g.session));
                g.sessionRunning = false;
                break;
            case XR_SESSION_STATE_EXITING:
            case XR_SESSION_STATE_LOSS_PENDING:
                g.exitRequested = true;
                break;
            default: break;
            }
        }
        if (ev.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING) { g_recenterEvent = true; LOG("system recenter"); }
        ev = {XR_TYPE_EVENT_DATA_BUFFER};
    }
}

float g_gripVal[2];   // DEV400
float host_grip_value(int hand) { return hand >= 0 && hand < 2 ? g_gripVal[hand] : 0.f; }
bool host_take_recenter_event() { bool r = g_recenterEvent; g_recenterEvent = false; return r; }

static void host_refresh_apply1483() {   /* MPVR_GFX_EXTRA_DEV1483: the refresh rate the settings ask for, the nearest the headset has (not above) */
    static int done = -1; if (!g_rrExt1483 || g.session == XR_NULL_HANDLE) return;
    {   /* MPVR_REFRESH_CHECK_1168: asked before the session had the focus = ignored by the headset: read the real rate, ask again (5 times at most for one choice) */
        static double next = 0.0; static int tries = 0, forHz = -1; timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); const double t = ts.tv_sec + ts.tv_nsec * 1e-9;
        if (forHz != g_hostRefresh1483) { forHz = g_hostRefresh1483; tries = 0; next = t + 2.0; }
        if (done == g_hostRefresh1483 && t > next && tries < 5) { next = t + 2.0; static PFN_xrGetDisplayRefreshRateFB gr = nullptr; if (!gr) xrGetInstanceProcAddr(g.instance, "xrGetDisplayRefreshRateFB", (PFN_xrVoidFunction*)&gr);
            float hz = 0.f; if (gr && XR_SUCCEEDED(gr(g.session, &hz)) && hz > 1.f && fabsf(hz - g_hostHz1483) > 1.f) { tries++; LOG("MPVR_REFRESH_CHECK_1168: the display runs at %.0f Hz, not %.0f: asked again (%d)", hz, g_hostHz1483, tries); done = -1; } } }
    if (done == g_hostRefresh1483) return; done = g_hostRefresh1483;
    PFN_xrEnumerateDisplayRefreshRatesFB en = nullptr; PFN_xrRequestDisplayRefreshRateFB rq = nullptr; xrGetInstanceProcAddr(g.instance, "xrEnumerateDisplayRefreshRatesFB", (PFN_xrVoidFunction*)&en); xrGetInstanceProcAddr(g.instance, "xrRequestDisplayRefreshRateFB", (PFN_xrVoidFunction*)&rq);
    uint32_t n = 0; float r[16]; if (!en || !rq || XR_FAILED(en(g.session, 16, &n, r)) || !n) { LOG("MPVR_GFX_EXTRA_DEV1483: refresh rates not readable"); return; }
    float best = 0.f; char av[96] = ""; for (uint32_t i = 0; i < n && i < 16; i++) { if (r[i] <= g_hostRefresh1483 + 0.5f && r[i] > best) best = r[i]; char t[12]; snprintf(t, sizeof t, " %.0f", r[i]); strncat(av, t, sizeof av - strlen(av) - 1); } if (best <= 0.f) best = r[0];
    const XrResult x = rq(g.session, best); if (XR_SUCCEEDED(x)) g_hostHz1483 = best; LOG("MPVR_GFX_EXTRA_DEV1483: refresh rate %d Hz asked -> %.0f Hz (result %d; the headset has%s)", g_hostRefresh1483, best, (int)x, av); }
static XrCompositionLayerSettingsFB g_lset1483{XR_TYPE_COMPOSITION_LAYER_SETTINGS_FB};
static const void* host_layer_next1483() {   /* MPVR_GFX_EXTRA_DEV1483: the headset's own sharpening / smoothing of the world layer */
    static int lg = -1; const int v = g_hostSharpen1483 < 0 ? 0 : g_hostSharpen1483 > 3 ? 3 : g_hostSharpen1483; if (lg != v) { lg = v; LOG("MPVR_GFX_EXTRA_DEV1483: sharpening %d (0 off, 1 sharpen, 2 sharpen+, 3 smooth), extension %s", v, g_lsExt1483 ? "yes" : "NO"); }
    if (!g_lsExt1483 || v <= 0) return nullptr; static const XrCompositionLayerSettingsFlagsFB f[4] = {0, XR_COMPOSITION_LAYER_SETTINGS_NORMAL_SHARPENING_BIT_FB, XR_COMPOSITION_LAYER_SETTINGS_QUALITY_SHARPENING_BIT_FB, XR_COMPOSITION_LAYER_SETTINGS_QUALITY_SUPER_SAMPLING_BIT_FB};
    g_lset1483.next = nullptr; g_lset1483.layerFlags = f[v]; return &g_lset1483; }
static void render_eye(int e, const XrView& view) {
    Eye& eye = g.eyes[e];
    uint32_t idx = 0;
    XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XR(xrAcquireSwapchainImage(eye.swapchain, &ai, &idx));
    XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wi.timeout = XR_INFINITE_DURATION;
    XR(xrWaitSwapchainImage(eye.swapchain, &wi));

    glBindFramebuffer(GL_FRAMEBUFFER, g.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, eye.images[idx].image, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, eye.depth);
    glViewport(0, 0, eye.width, eye.height);
    glClearColor(0.03f, 0.03f, 0.05f, 1.f);
    glClearDepthf(1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw_scene(view, eye.width, eye.height);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    XR(xrReleaseSwapchainImage(eye.swapchain, &ri));
}

static void frame() {
    XrFrameWaitInfo fwi{XR_TYPE_FRAME_WAIT_INFO};
    XrFrameState fs{XR_TYPE_FRAME_STATE};
    XR(xrWaitFrame(g.session, &fwi, &fs));
    XrFrameBeginInfo fbi{XR_TYPE_FRAME_BEGIN_INFO};
    XR(xrBeginFrame(g.session, &fbi));

    XrView views[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
    XrCompositionLayerProjectionView pv[2] = {{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}, {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
    XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    const XrCompositionLayerBaseHeader* layers[1] = {nullptr};
    uint32_t layerCount = 0;

    if (fs.shouldRender) {
        XrViewLocateInfo vli{XR_TYPE_VIEW_LOCATE_INFO};
        vli.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        vli.displayTime = fs.predictedDisplayTime;
        vli.space = g.space;
        XrViewState vs{XR_TYPE_VIEW_STATE};
        uint32_t n = 0;
        XR(xrLocateViews(g.session, &vli, &vs, 2, &n, views));
        const XrViewStateFlags ok = XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_VALID_BIT;
        if ((vs.viewStateFlags & ok) == ok) {
            for (int e = 0; e < 2; e++) {
                render_eye(e, views[e]);
                pv[e].pose = views[e].pose;
                pv[e].fov = views[e].fov;
                pv[e].subImage.swapchain = g.eyes[e].swapchain;
                pv[e].subImage.imageRect = {{0, 0}, {g.eyes[e].width, g.eyes[e].height}};
                pv[e].subImage.imageArrayIndex = 0;
            }
            layer.space = g.space;
            layer.viewCount = 2;
            layer.views = pv;
            layers[0] = (const XrCompositionLayerBaseHeader*)&layer;
            layerCount = 1;
        }
    }
    XrFrameEndInfo fei{XR_TYPE_FRAME_END_INFO};
    fei.displayTime = fs.predictedDisplayTime;
    fei.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    fei.layerCount = layerCount;
    fei.layers = layers;
    { static int fovNow = 0; if (g_fovExt && g_hostFoveation != fovNow) { fovNow = g_hostFoveation; host_foveation_apply(g.instance, g.session, g.eyes[0].swapchain, g.eyes[1].swapchain, fovNow); } }   // DEV576
    host_refresh_apply1483();
    XR(xrEndFrame(g.session, &fei));
}


// ---- controller input (Quest touch controllers) ------------------------------------------------

static XrActionSet g_actionSet = XR_NULL_HANDLE;
static XrAction g_aThumbRest;   // DEV439
static XrAction g_aStick, g_aTrigger, g_aSqueeze, g_aPrimary, g_aSecondary, g_aMenu, g_aStickClick, g_aHaptic, g_aAim;
static XrSpace g_handSpace[2] = {XR_NULL_HANDLE, XR_NULL_HANDLE};
static XrPath g_hand[2];
static HostInput g_input;

static XrPath path_of(const char* s) {
    XrPath p = XR_NULL_PATH;
    XR(xrStringToPath(g.instance, s, &p));
    return p;
}

static XrAction make_action(const char* name, XrActionType type) {
    XrActionCreateInfo ci{XR_TYPE_ACTION_CREATE_INFO};
    strcpy(ci.actionName, name);
    strcpy(ci.localizedActionName, name);
    ci.actionType = type;
    ci.countSubactionPaths = 2;
    ci.subactionPaths = g_hand;
    XrAction a = XR_NULL_HANDLE;
    XR(xrCreateAction(g_actionSet, &ci, &a));
    return a;
}

static void init_input() {
    g_hand[0] = path_of("/user/hand/left");
    g_hand[1] = path_of("/user/hand/right");
    XrActionSetCreateInfo si{XR_TYPE_ACTION_SET_CREATE_INFO};
    strcpy(si.actionSetName, "game");
    strcpy(si.localizedActionSetName, "Game");
    XR(xrCreateActionSet(g.instance, &si, &g_actionSet));
    g_aStick = make_action("thumbstick", XR_ACTION_TYPE_VECTOR2F_INPUT);
    g_aTrigger = make_action("trigger", XR_ACTION_TYPE_FLOAT_INPUT);
    g_aSqueeze = make_action("squeeze", XR_ACTION_TYPE_FLOAT_INPUT);
    g_aPrimary = make_action("primary", XR_ACTION_TYPE_BOOLEAN_INPUT);      // X / A
    g_aSecondary = make_action("secondary", XR_ACTION_TYPE_BOOLEAN_INPUT);  // Y / B
    g_aStickClick = make_action("thumbstick_click", XR_ACTION_TYPE_BOOLEAN_INPUT);
    g_aThumbRest = make_action("thumbrest_touch", XR_ACTION_TYPE_BOOLEAN_INPUT);   // DEV439
    g_aHaptic = make_action("haptic", XR_ACTION_TYPE_VIBRATION_OUTPUT);
    g_aAim = make_action("aim_pose", XR_ACTION_TYPE_POSE_INPUT);
    // The menu button exists on the left controller only.
    {
        XrActionCreateInfo ci{XR_TYPE_ACTION_CREATE_INFO};
        strcpy(ci.actionName, "menu");
        strcpy(ci.localizedActionName, "menu");
        ci.actionType = XR_ACTION_TYPE_BOOLEAN_INPUT;
        XR(xrCreateAction(g_actionSet, &ci, &g_aMenu));
    }

    std::vector<XrActionSuggestedBinding> b;
    auto bind = [&](XrAction a, const char* path) { b.push_back({a, path_of(path)}); };
    for (int h = 0; h < 2; h++) {
        const char* side = h == 0 ? "/user/hand/left" : "/user/hand/right";
        char buf[96];
        auto P = [&](const char* tail) { snprintf(buf, sizeof buf, "%s/%s", side, tail); return buf; };
        bind(g_aStick, P("input/thumbstick"));
        bind(g_aTrigger, P("input/trigger/value"));
        bind(g_aSqueeze, P("input/squeeze/value"));
        bind(g_aStickClick, P("input/thumbstick/click"));
        bind(g_aThumbRest, P("input/thumbrest/touch"));   // DEV439
        bind(g_aHaptic, P("output/haptic"));
        bind(g_aAim, P("input/aim/pose"));
        bind(g_aPrimary, P(h == 0 ? "input/x/click" : "input/a/click"));
        bind(g_aSecondary, P(h == 0 ? "input/y/click" : "input/b/click"));
    }
    bind(g_aMenu, "/user/hand/left/input/menu/click");
    XrInteractionProfileSuggestedBinding sb{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    sb.interactionProfile = path_of("/interaction_profiles/oculus/touch_controller");
    sb.suggestedBindings = b.data();
    sb.countSuggestedBindings = (uint32_t)b.size();
    XR(xrSuggestInteractionProfileBindings(g.instance, &sb));

    XrSessionActionSetsAttachInfo ai{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
    ai.countActionSets = 1;
    ai.actionSets = &g_actionSet;
    XR(xrAttachSessionActionSets(g.session, &ai));

    for (int h = 0; h < 2; h++) {
        XrActionSpaceCreateInfo asi{XR_TYPE_ACTION_SPACE_CREATE_INFO};
        asi.action = g_aAim;
        asi.subactionPath = g_hand[h];
        asi.poseInActionSpace.orientation.w = 1.f;
        if (XR_FAILED(xrCreateActionSpace(g.session, &asi, &g_handSpace[h]))) { g_handSpace[h] = XR_NULL_HANDLE; LOG("hand %d: no aim space", h); }
    }
}

static bool get_bool(XrAction a, int hand) {
    XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};
    gi.action = a;
    gi.subactionPath = hand >= 0 ? g_hand[hand] : XR_NULL_PATH;
    XrActionStateBoolean st{XR_TYPE_ACTION_STATE_BOOLEAN};
    return XR_SUCCEEDED(xrGetActionStateBoolean(g.session, &gi, &st)) && st.isActive && st.currentState;
}
static float get_float(XrAction a, int hand) {
    XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};
    gi.action = a;
    gi.subactionPath = g_hand[hand];
    XrActionStateFloat st{XR_TYPE_ACTION_STATE_FLOAT};
    return (XR_SUCCEEDED(xrGetActionStateFloat(g.session, &gi, &st)) && st.isActive) ? st.currentState : 0.f;
}
static XrVector2f get_vec2(XrAction a, int hand) {
    XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};
    gi.action = a;
    gi.subactionPath = g_hand[hand];
    XrActionStateVector2f st{XR_TYPE_ACTION_STATE_VECTOR2F};
    if (XR_SUCCEEDED(xrGetActionStateVector2f(g.session, &gi, &st)) && st.isActive) return st.currentState;
    return {0.f, 0.f};
}

#include "rebind1355.h"   /* MPVR_REBIND_1355 */
static XrAction g_aFx1355[10]; static bool g_frame1355, g_rest1355[2];   /* the Steam Frame's own buttons: d-pad up, down, left, right, X, Y, view, menu, left bumper, right bumper */
void host_haptic_tick(int hand, float milliseconds, float amplitude);
static double now_s1355() { timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return (double)ts.tv_sec + ts.tv_nsec * 1e-9; }
static void sync_input() {
    XrActiveActionSet as{g_actionSet, XR_NULL_PATH};
    XrActionsSyncInfo si{XR_TYPE_ACTIONS_SYNC_INFO};
    si.countActiveActionSets = 1;
    si.activeActionSets = &as;
    if (XR_FAILED(xrSyncActions(g.session, &si))) return;  // a real failure (session lost): keep the last state. (XR_SESSION_NOT_FOCUSED is a success code: the inputs read as inactive, i.e. zero.)

    HostInput in{};
    in.connected = true;
    float fn[rb1355::NF];   /* MPVR_REBIND_1355: the real buttons -> the functions */
    { using namespace rb1355; float raw[NP] = {}; for (int h = 0; h < 2; h++) { raw[h ? P_A : P_X] = get_bool(g_aPrimary, h); raw[h ? P_B : P_Y] = get_bool(g_aSecondary, h); raw[P_L3 + h] = get_bool(g_aStickClick, h); raw[P_LG + h] = get_float(g_aSqueeze, h);
          raw[P_LT + h] = get_float(g_aTrigger, h); raw[P_TL + h] = get_bool(g_aThumbRest, h); }
      raw[P_MENU] = get_bool(g_aMenu, -1); static const int fh[10] = {0, 0, 0, 0, 1, 1, 0, 1, 0, 1}; for (int i = 0; i < 10; i++) if (g_aFx1355[i]) raw[P_DU + i] = get_bool(g_aFx1355[i], fh[i]);
      step(raw, g_frame1355, now_s1355(), fn); g_rest1355[0] = fn[F_TL] > 0.5f; g_rest1355[1] = fn[F_TR] > 0.5f; if (s_done) { const float ms = s_done == 2 ? 200.f : 60.f; s_done = 0; host_haptic_tick(0, ms, 0.8f); host_haptic_tick(1, ms, 0.8f); } }
    XrVector2f l = get_vec2(g_aStick, rb1355::s_swap ? 1 : 0), r = get_vec2(g_aStick, rb1355::s_swap ? 0 : 1);
    in.axes[0] = l.x; in.axes[1] = -l.y;
    in.axes[2] = r.x; in.axes[3] = -r.y;
    in.axes[4] = fn[rb1355::F_LT];
    in.axes[5] = fn[rb1355::F_RT];
    if (fn[rb1355::F_A] > 0.5f) in.buttons |= 0x1;      // A  -> cross
    if (fn[rb1355::F_B] > 0.5f) in.buttons |= 0x2;    // B  -> circle
    if (fn[rb1355::F_X] > 0.5f) in.buttons |= 0x4;      // X  -> square
    if (fn[rb1355::F_Y] > 0.5f) in.buttons |= 0x8;    // Y  -> triangle
    if (fn[rb1355::F_MENU] > 0.5f) in.buttons |= 0x10;       // menu -> start
    if (fn[rb1355::F_R3] > 0.5f) in.buttons |= 0x20;  // right stick click -> select
    g_gripVal[0] = fn[rb1355::F_LG]; g_gripVal[1] = fn[rb1355::F_RG];   // DEV400: the analogue squeeze for the fingers
    {   /* MPVR_GRIP_TOGGLE_1160: COMFORT > WEAPON GRIP PRESS ON / OFF: a hand with a weapon keeps it after the grip is let go, the next press lets it go */
        static int st[2]; const bool on = mpvr_grip_toggle1160 && mpvr_grip_holds1160 && mpvr_grip_toggle1160() > 0.5f;
        for (int h = 0; h < 2; h++) { const int was = st[h]; if (!on) { st[h] = 0; continue; }
            const bool p = g_gripVal[h] > 0.5f, holds = mpvr_grip_holds1160(h);
            if (st[h] == 0) { if (p && holds) st[h] = 1; }
            else if (st[h] == 1) { if (!holds) st[h] = 0; else if (!p) { st[h] = 2; g_gripVal[h] = 1.f; } }
            else if (st[h] == 2) { if (!holds) st[h] = 0; else if (p) { st[h] = 3; g_gripVal[h] = 0.f; } else g_gripVal[h] = 1.f; }
            else { g_gripVal[h] = 0.f; if (!p) st[h] = 0; }
            if (st[h] != was) LOG("MPVR_GRIP_TOGGLE_1160: hand %d: %s", h, st[h] == 1 ? "took it with the grip" : st[h] == 2 ? "grip let go: STILL HOLDS (press on / off)" : st[h] == 3 ? "grip pressed again: LETS GO" : "free"); }
    }
    if (g_gripVal[0] > 0.5f) in.buttons |= 0x40;  // left grip  -> L1
    if (g_gripVal[1] > 0.5f) in.buttons |= 0x80;  // right grip -> R1
    in.recenter = fn[rb1355::F_L3] > 0.5f;                 // left stick click -> recenter
    g_input = in;
}

bool panel_is_open();
/* MPVR_TV_1338: the hand that holds the television's remote (0 left, 1 right, -1 none): its stick, trigger and buttons belong to the remote, nothing else sees them (until they are let go too) */
int g_rmHand1338 = -1; uint32_t g_rmRaw1338 = 0; float g_rmStick1338[2] = {0.f, 0.f};
static void tv_mask1338(HostInput* o) {
    static int last = -1; static uint32_t tail; static const uint32_t kB[2] = {0x4u | 0x8u, 0x1u | 0x2u | 0x20u}; static bool l3, st; const int h = g_rmHand1338; g_rmRaw1338 = o->buttons;
    if (h == 0 || h == 1) { last = h; g_rmStick1338[0] = o->axes[h * 2]; g_rmStick1338[1] = o->axes[h * 2 + 1]; tail = o->buttons & kB[h]; l3 = h == 0 && o->recenter; st = true; o->buttons &= ~kB[h]; o->axes[h * 2] = o->axes[h * 2 + 1] = 0.f; o->axes[4 + h] = 0.f; if (h == 0) o->recenter = false; return; }
    if (last < 0) return; tail &= o->buttons; o->buttons &= ~tail; if (l3 && o->recenter) o->recenter = false; else l3 = false; const float x = o->axes[last * 2], y = o->axes[last * 2 + 1]; if (st && x * x + y * y + o->axes[4 + last] > 0.09f) { o->axes[last * 2] = o->axes[last * 2 + 1] = o->axes[4 + last] = 0.f; } else st = false; if (!tail && !l3 && !st) last = -1; }
void host_get_input(HostInput* out) {   // DEV828: a button that closed the options panel is hidden from everything until it is let go
    *out = g_input; static bool wasOpen; static uint32_t mask; const bool op = panel_is_open();
    if (wasOpen && !op) mask = g_input.buttons; wasOpen = op; mask &= g_input.buttons; out->buttons &= ~mask; tv_mask1338(out); }
bool host_thumbrest(int hand) { return hand >= 0 && hand < 2 && g_rest1355[hand]; }   // DEV439

void host_haptic_tick(int hand, float milliseconds, float amplitude) {   // DEV651
    if (hand < 0 || hand > 1 || milliseconds <= 0.f || amplitude <= 0.f || !g_aHaptic || !g.sessionRunning) return;
    XrHapticVibration hv{XR_TYPE_HAPTIC_VIBRATION}; hv.duration = (XrDuration)(milliseconds * 1000000.f); hv.frequency = 240.f; hv.amplitude = amplitude > 1.f ? 1.f : amplitude;
    XrHapticActionInfo hi{XR_TYPE_HAPTIC_ACTION_INFO}; hi.action = g_aHaptic; hi.subactionPath = g_hand[hand]; xrApplyHapticFeedback(g.session, &hi, (const XrHapticBaseHeader*)&hv);
}
void host_haptic(int milliseconds) {
    if (milliseconds <= 0 || !g_aHaptic || !g.sessionRunning) return;
    if (milliseconds > 500) milliseconds = 500;
    XrHapticVibration hv{XR_TYPE_HAPTIC_VIBRATION};
    hv.duration = (XrDuration)milliseconds * 1000000;
    hv.frequency = XR_FREQUENCY_UNSPECIFIED;
    hv.amplitude = milliseconds < 40 ? 0.5f : 0.9f;  // the menus tick with ~26 ms pulses; shots and hits are longer
    for (int hand = 0; hand < 2; hand++) {
        XrHapticActionInfo hi{XR_TYPE_HAPTIC_ACTION_INFO};
        hi.action = g_aHaptic;
        hi.subactionPath = g_hand[hand];
        xrApplyHapticFeedback(g.session, &hi, (const XrHapticBaseHeader*)&hv);
    }
}

// ---- hosting the game's picture on a virtual screen -----------------------------------------------

static XrSwapchain g_gsc = XR_NULL_HANDLE;
static std::vector<XrSwapchainImageOpenGLESKHR> g_gimgs;
static int g_gw, g_gh;
static GLuint g_blitProg, g_blitVao, g_blitFbo;
extern "C" void gltag1520(const char* tag, int eye);   /* MPVR_GL_TRACE_DEV1520 */
static void blit_vao_guard1431() {   /* MPVR_BLIT_GUARD_DEV1431: a gone VAO or an attribute left on in it = a null pointer in the driver */
    static int nl = 0; if (!glIsVertexArray(g_blitVao)) { glGenVertexArrays(1, &g_blitVao); if (nl++ < 20) LOG("MPVR_BLIT_GUARD_DEV1431: the blit VAO was gone: made anew"); }
    glBindVertexArray(g_blitVao); for (GLuint a = 0; a < 8; a++) { GLint en = 0; glGetVertexAttribiv(a, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &en); if (en) { glDisableVertexAttribArray(a); if (nl++ < 20) LOG("MPVR_BLIT_GUARD_DEV1431: attribute %u was on in the blit VAO: off", a); } } }
extern "C" { float g_floorY1299 = 0.f, g_eyeP1299 = -1.f; int g_floorOk1299 = 0, g_floorStill1299 = 0; }   /* MPVR_FLOOR_1299: the floor in the tracking space, the player's standing eye height above it */
static XrSpace g_viewSpace = XR_NULL_HANDLE;
static XrPosef g_quadPose;
static bool g_quadPlaced;
static const float kScreenWidth = 2.4f;   // the virtual screen quad's width in metres (its height follows the game picture's aspect)
static bool g_ptrValid;
static float g_ptrU, g_ptrV;
static XrFrameState g_gfs;
static bool g_gFrameOpen;
static GLuint g_blitProgAlpha;  // like g_blitProg but keeps the picture's alpha (HUD over the stereo world)

// Stereo world rendering: per-eye swapchains and the views located for the current frame.
static XrSwapchain g_ssc[2] = {XR_NULL_HANDLE, XR_NULL_HANDLE};
static std::vector<XrSwapchainImageOpenGLESKHR> g_simgs[2];
static int g_sw, g_sh;
static bool g_sRendered[2];
static HostStereoFrame g_sFrame;
static float g_hudDist = 1.5f, g_hudWidth = 1.2f;
static bool g_hudFollow = true;
static float g_hudYaw, g_hudPitch;   // direction of the HUD pane over the stereo world (follows the head with a dead zone)
static bool g_hudInit;
static double g_hudT;

static void pump_android(int timeoutMs) {
    for (;;) {
        int events = 0;
        android_poll_source* src = nullptr;
        if (ALooper_pollOnce(timeoutMs, nullptr, &events, (void**)&src) < 0) break;
        if (src) src->process(g.android, src);
        timeoutMs = 0;
    }
}

bool host_game_init(int width, int height) {
    g_gw = width;
    g_gh = height;
    XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
    rs.poseInReferenceSpace.orientation.w = 1.f;
    XR(xrCreateReferenceSpace(g.session, &rs, &g_viewSpace));

    XrSwapchainCreateInfo sc{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    sc.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
    sc.format = GL_SRGB8_ALPHA8;
    sc.sampleCount = 1;
    sc.width = width;
    sc.height = height;
    sc.faceCount = 1;
    sc.arraySize = 1;
    sc.mipCount = 1;
    XR(xrCreateSwapchain(g.session, &sc, &g_gsc));
    uint32_t n = 0;
    XR(xrEnumerateSwapchainImages(g_gsc, 0, &n, nullptr));
    g_gimgs.assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
    XR(xrEnumerateSwapchainImages(g_gsc, n, &n, (XrSwapchainImageBaseHeader*)g_gimgs.data()));

    const char* vs = "#version 300 es\n"
        "out vec2 uv; void main(){ vec2 p = vec2((gl_VertexID<<1)&2, gl_VertexID&2);\n"
        "  uv = p; gl_Position = vec4(p*2.0-1.0, 0.0, 1.0); }\n";
    const char* fs = "#version 300 es\nprecision mediump float;\n"
        "in vec2 uv; uniform sampler2D tex; out vec4 o; void main(){ o = vec4(texture(tex, uv).rgb, 1.0); }\n";
    g_blitProg = glCreateProgram();
    glAttachShader(g_blitProg, compile(GL_VERTEX_SHADER, vs));
    glAttachShader(g_blitProg, compile(GL_FRAGMENT_SHADER, fs));
    glLinkProgram(g_blitProg);
    // The game's 2D picture over the stereo world holds premultiplied colour and a true coverage (see hk_glDrawElements); the layer is
    // submitted as unpremultiplied, so the colour is divided by the coverage here (a fully covered pixel is unchanged).
    const char* fsAlpha = "#version 300 es\nprecision mediump float;\n"
        "in vec2 uv; uniform sampler2D tex; out vec4 o; void main(){ vec4 c = texture(tex, uv);\n"
        "  o = vec4(c.a > 0.004 ? min(c.rgb / c.a, vec3(1.0)) : vec3(0.0), c.a); }\n";
    g_blitProgAlpha = glCreateProgram();
    glAttachShader(g_blitProgAlpha, compile(GL_VERTEX_SHADER, vs));
    glAttachShader(g_blitProgAlpha, compile(GL_FRAGMENT_SHADER, fsAlpha));
    glLinkProgram(g_blitProgAlpha);
    glGenVertexArrays(1, &g_blitVao);
    glGenFramebuffers(1, &g_blitFbo);

    const char* ext = (const char*)glGetString(GL_EXTENSIONS);
    LOG("game screen %dx%d, %u swapchain images, EXT_sRGB_write_control=%d", width, height, n,
        ext && strstr(ext, "GL_EXT_sRGB_write_control") != nullptr);
    return true;
}


// The game keeps its own idea of the GL state between frames, so everything the host's blits touch is saved and put back.
struct GlSaved {
    GLint fbo, vp[4], prog, active, tex0, vao;
    GLboolean scissor, depth, blend, cull, srgb;
};
static GlSaved gl_save() {
    GlSaved s{};
    s.scissor = glIsEnabled(GL_SCISSOR_TEST); s.depth = glIsEnabled(GL_DEPTH_TEST); s.blend = glIsEnabled(GL_BLEND);
    s.cull = glIsEnabled(GL_CULL_FACE); s.srgb = glIsEnabled(0x8DB9);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &s.fbo);
    glGetIntegerv(GL_VIEWPORT, s.vp);
    glGetIntegerv(GL_CURRENT_PROGRAM, &s.prog);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &s.active);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &s.vao);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &s.tex0);
    return s;
}
static void gl_restore(const GlSaved& s) {
    glBindVertexArray((GLuint)s.vao);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)s.fbo);
    glViewport(s.vp[0], s.vp[1], s.vp[2], s.vp[3]);
    glUseProgram((GLuint)s.prog);
    glBindTexture(GL_TEXTURE_2D, (GLuint)s.tex0);
    glActiveTexture((GLenum)s.active);
    (s.scissor ? glEnable : glDisable)(GL_SCISSOR_TEST);
    (s.depth ? glEnable : glDisable)(GL_DEPTH_TEST);
    (s.blend ? glEnable : glDisable)(GL_BLEND);
    (s.cull ? glEnable : glDisable)(GL_CULL_FACE);
    (s.srgb ? glEnable : glDisable)(0x8DB9);
}

// ---- options panel (a floating quad) ----------------------------------------------------------------------------
static XrSwapchain g_psc = XR_NULL_HANDLE;
static std::vector<XrSwapchainImageOpenGLESKHR> g_pimgs;
static int g_pw, g_ph;
static GLuint g_panelTex;
static bool g_panelVisible, g_panelPlaced;
static XrPosef g_panelPose;

static float g_panelY1005; static float g_pFx1002, g_pFz1002; static float g_panelW939 = 1.2f, g_panelD939 = 1.2f;   /* DEV939: the panel's width and distance (the mode choice: big) */
void host_panel_big(bool big) { g_panelW939 = big ? 12.0f : 1.2f; g_panelD939 = big ? 9.0f : 1.2f; g_panelY1005 = 0.f; g_panelPlaced = false; }
void host_panel_set(float width, float distance, float height) { g_panelW939 = width; g_panelD939 = distance; g_panelY1005 = height; g_panelPlaced = false; }   /* DEV1005 */
void host_panel(bool visible, const uint32_t* px, int w, int h, bool changed) {
    if (visible && !g_panelVisible) g_panelPlaced = false;  // place it where the user is looking when it opens
    g_panelVisible = visible;
    if (!visible || !g.session) return;
    if (g_psc != XR_NULL_HANDLE && (w != g_pw || h != g_ph)) { xrDestroySwapchain(g_psc); g_psc = XR_NULL_HANDLE; g_pimgs.clear(); changed = true; }   /* DEV938: another size: a new swapchain (the quad follows its proportions) */
    if (g_psc == XR_NULL_HANDLE) {
        XrSwapchainCreateInfo sc{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        sc.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
        sc.format = GL_SRGB8_ALPHA8;
        sc.sampleCount = 1; sc.width = w; sc.height = h; sc.faceCount = 1; sc.arraySize = 1; sc.mipCount = 1;
        if (XR_FAILED(xrCreateSwapchain(g.session, &sc, &g_psc))) { g_psc = XR_NULL_HANDLE; g_panelVisible = false; return; }
        uint32_t n = 0;
        XR(xrEnumerateSwapchainImages(g_psc, 0, &n, nullptr));
        g_pimgs.assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
        XR(xrEnumerateSwapchainImages(g_psc, n, &n, (XrSwapchainImageBaseHeader*)g_pimgs.data()));
        g_pw = w; g_ph = h;
    }
    if (changed || !g_panelTex) {
        GlSaved s = gl_save();
        if (!g_panelTex) {
            glGenTextures(1, &g_panelTex);
            glBindTexture(GL_TEXTURE_2D, g_panelTex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }
        glBindTexture(GL_TEXTURE_2D, g_panelTex);
        std::vector<uint32_t> flipped((size_t)w * h);  // GL's first row is the bottom one
        for (int y = 0; y < h; y++) memcpy(&flipped[(size_t)(h - 1 - y) * w], px + (size_t)y * w, (size_t)w * 4);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, flipped.data());
        gl_restore(s);
    }
}

/* MPVR_CREDITS_LAYER_1108: one more quad layer, its picture drawn by the port every frame with straight alpha (the runtime samples it at the display's own resolution) */
static void (*g_tlDraw)() = nullptr; static float g_tlC[3], g_tlYaw, g_tlW, g_tlH; static int g_tlPw, g_tlPh;
static XrSwapchain g_tlSc = XR_NULL_HANDLE; static std::vector<XrSwapchainImageOpenGLESKHR> g_tlImgs;
bool host_text_layer(void (*draw)(), const float* centre, float yaw, float width, float height, int pw, int ph) {
    g_tlDraw = nullptr;
    if (!draw || (g_tlSc != XR_NULL_HANDLE && (pw != g_tlPw || ph != g_tlPh))) { if (g_tlSc != XR_NULL_HANDLE) { xrDestroySwapchain(g_tlSc); g_tlSc = XR_NULL_HANDLE; g_tlImgs.clear(); } if (!draw) return false; }
    if (!g.session) return false;
    if (g_tlSc == XR_NULL_HANDLE) {
        static int fails = 0; if (fails > 2) return false;
        XrSwapchainCreateInfo sc{XR_TYPE_SWAPCHAIN_CREATE_INFO}; sc.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT; sc.format = GL_SRGB8_ALPHA8;
        sc.sampleCount = 1; sc.width = pw; sc.height = ph; sc.faceCount = 1; sc.arraySize = 1; sc.mipCount = 1;
        if (XR_FAILED(xrCreateSwapchain(g.session, &sc, &g_tlSc))) { g_tlSc = XR_NULL_HANDLE; fails++; LOG("MPVR_CREDITS_LAYER_1108: no swapchain, the text stays in the picture"); return false; }
        uint32_t n = 0; XR(xrEnumerateSwapchainImages(g_tlSc, 0, &n, nullptr)); g_tlImgs.assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
        XR(xrEnumerateSwapchainImages(g_tlSc, n, &n, (XrSwapchainImageBaseHeader*)g_tlImgs.data())); g_tlPw = pw; g_tlPh = ph;
    }
    memcpy(g_tlC, centre, 12); g_tlYaw = yaw; g_tlW = width; g_tlH = height; g_tlDraw = draw; return true;
}
static bool text_layer1108(XrCompositionLayerQuad& q) {
    if (!g_tlDraw || g_tlSc == XR_NULL_HANDLE) return false;
    uint32_t i = 0; XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO}; XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO}; wi.timeout = XR_INFINITE_DURATION;
    if (XR_FAILED(xrAcquireSwapchainImage(g_tlSc, &ai, &i)) || XR_FAILED(xrWaitSwapchainImage(g_tlSc, &wi))) return false;
    GlSaved s = gl_save(); GLfloat cc[4]; glGetFloatv(GL_COLOR_CLEAR_VALUE, cc); GLboolean cm[4]; glGetBooleanv(GL_COLOR_WRITEMASK, cm);
    glBindFramebuffer(GL_FRAMEBUFFER, g_blitFbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_tlImgs[i].image, 0);
    glViewport(0, 0, g_tlPw, g_tlPh); glDisable(GL_SCISSOR_TEST); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(0x8DB9); glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glActiveTexture(GL_TEXTURE0); g_tlDraw(); g_tlDraw = nullptr; glFlush();   /* asked for anew every frame: it never stays after the credits */
    glClearColor(cc[0], cc[1], cc[2], cc[3]); glColorMask(cm[0], cm[1], cm[2], cm[3]); gl_restore(s);
    XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO}; xrReleaseSwapchainImage(g_tlSc, &ri);
    q.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT | XR_COMPOSITION_LAYER_UNPREMULTIPLIED_ALPHA_BIT; q.space = g.space; q.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
    q.subImage.swapchain = g_tlSc; q.subImage.imageRect = {{0, 0}, {g_tlPw, g_tlPh}}; q.subImage.imageArrayIndex = 0;
    q.pose.position = {g_tlC[0], g_tlC[1], g_tlC[2]}; q.pose.orientation = {0.f, sinf(g_tlYaw * 0.5f), 0.f, cosf(g_tlYaw * 0.5f)}; q.size = {g_tlW, g_tlH};
    return true;
}

static void place_quad(XrTime t) {
    XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
    xrLocateSpace(g_viewSpace, g.space, t, &loc);
    const XrSpaceLocationFlags ok = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
    if ((loc.locationFlags & ok) != ok) return;  // try again next frame
    const XrQuaternionf& q = loc.pose.orientation;
    // Forward = rotation of (0,0,-1); keep only the horizontal part so the screen stays upright.
    float fx = -(2.f * (q.x * q.z + q.w * q.y));
    float fz = -(1.f - 2.f * (q.x * q.x + q.y * q.y));
    float len = sqrtf(fx * fx + fz * fz);
    if (len < 0.1f) { fx = 0.f; fz = -1.f; len = 1.f; }
    fx /= len; fz /= len;
    float yaw = atan2f(-fx, -fz);
    const float dist = 2.0f;
    g_quadPose.position = {loc.pose.position.x + fx * dist, loc.pose.position.y, loc.pose.position.z + fz * dist};
    g_quadPose.orientation = {0.f, sinf(yaw * 0.5f), 0.f, cosf(yaw * 0.5f)};
    g_quadPlaced = true;
    LOG("screen placed at (%.2f %.2f %.2f) yaw %.0f deg", g_quadPose.position.x, g_quadPose.position.y,
        g_quadPose.position.z, yaw * 57.2958f);
}

// Where the right controller's aim ray hits the virtual screen: (u, v) in 0..1, v downwards. For a game that is driven by touch (see host_pointer in host.h).
static void rotate_by(const XrQuaternionf& q, float x, float y, float z, float out[3]) {
    float tx = 2.f * (q.y * z - q.z * y), ty = 2.f * (q.z * x - q.x * z), tz = 2.f * (q.x * y - q.y * x);
    out[0] = x + q.w * tx + (q.y * tz - q.z * ty);
    out[1] = y + q.w * ty + (q.z * tx - q.x * tz);
    out[2] = z + q.w * tz + (q.x * ty - q.y * tx);
}
static void compute_pointer() {
    g_ptrValid = false;
    const HostHand& h = g_sFrame.hand[1];
    if (!h.valid || !g_quadPlaced) return;
    XrQuaternionf hq{h.quat[0], h.quat[1], h.quat[2], h.quat[3]};
    float dir[3];
    rotate_by(hq, 0.f, 0.f, -1.f, dir);
    XrQuaternionf qq = g_quadPose.orientation;
    float n[3], right[3], up[3];
    rotate_by(qq, 0.f, 0.f, 1.f, n);
    rotate_by(qq, 1.f, 0.f, 0.f, right);
    rotate_by(qq, 0.f, 1.f, 0.f, up);
    float denom = dir[0] * n[0] + dir[1] * n[1] + dir[2] * n[2];
    if (fabsf(denom) < 1e-4f) return;
    float d[3] = {g_quadPose.position.x - h.pos[0], g_quadPose.position.y - h.pos[1], g_quadPose.position.z - h.pos[2]};
    float t = (d[0] * n[0] + d[1] * n[1] + d[2] * n[2]) / denom;
    if (t <= 0.f) return;
    float p[3] = {h.pos[0] + dir[0] * t - g_quadPose.position.x, h.pos[1] + dir[1] * t - g_quadPose.position.y, h.pos[2] + dir[2] * t - g_quadPose.position.z};
    float lx = p[0] * right[0] + p[1] * right[1] + p[2] * right[2];
    float ly = p[0] * up[0] + p[1] * up[1] + p[2] * up[2];
    float w = kScreenWidth, hh = kScreenWidth * g_gh / g_gw;   // the virtual screen's size in metres (see the quad layer)
    float u = lx / w + 0.5f, v = 0.5f - ly / hh;
    if (u < 0.f || u > 1.f || v < 0.f || v > 1.f) return;
    g_ptrU = u; g_ptrV = v; g_ptrValid = true;
}
bool host_recommended_eye_size(int* width, int* height) {
    if (!g.instance || g.system == XR_NULL_SYSTEM_ID) return false;
    uint32_t n = 0;
    XrViewConfigurationView v[2] = {{XR_TYPE_VIEW_CONFIGURATION_VIEW}, {XR_TYPE_VIEW_CONFIGURATION_VIEW}};
    if (XR_FAILED(xrEnumerateViewConfigurationViews(g.instance, g.system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 2, &n, v)) || n != 2) return false;
    *width = (int)v[0].recommendedImageRectWidth;
    *height = (int)v[0].recommendedImageRectHeight;
    return *width > 0 && *height > 0;
}
bool host_pointer(float* u, float* v) { if (g_ptrValid) { *u = g_ptrU; *v = g_ptrV; } return g_ptrValid; }
bool host_panel_pointer(float* u, float* v) {   // MPVR_PANEL_LASER_DEV341
    const HostHand& h = g_sFrame.hand[1];
    if (!h.valid || !g_panelVisible || !g_panelPlaced || g_pw <= 0) return false;
    XrQuaternionf hq{h.quat[0], h.quat[1], h.quat[2], h.quat[3]}; float dir[3]; rotate_by(hq, 0.f, 0.f, -1.f, dir);
    const XrQuaternionf qq = g_panelPose.orientation; float n[3], right[3], up[3];
    rotate_by(qq, 0.f, 0.f, 1.f, n); rotate_by(qq, 1.f, 0.f, 0.f, right); rotate_by(qq, 0.f, 1.f, 0.f, up);
    const float denom = dir[0] * n[0] + dir[1] * n[1] + dir[2] * n[2]; if (fabsf(denom) < 1e-4f) return false;
    const float d[3] = {g_panelPose.position.x - h.pos[0], g_panelPose.position.y - h.pos[1], g_panelPose.position.z - h.pos[2]};
    const float t = (d[0] * n[0] + d[1] * n[1] + d[2] * n[2]) / denom; if (t <= 0.f) return false;
    const float p[3] = {h.pos[0] + dir[0] * t - g_panelPose.position.x, h.pos[1] + dir[1] * t - g_panelPose.position.y, h.pos[2] + dir[2] * t - g_panelPose.position.z};
    const float lx = p[0] * right[0] + p[1] * right[1] + p[2] * right[2], ly = p[0] * up[0] + p[1] * up[1] + p[2] * up[2];
    const float w = g_panelW939, hh = g_panelW939 * g_ph / g_pw, uu = lx / w + 0.5f, vv = 0.5f - ly / hh;
    if (uu < 0.f || uu > 1.f || vv < 0.f || vv > 1.f) return false;
    *u = uu; *v = vv; return true;
}

bool host_game_frame_begin() {
    bool paused = false;
    for (;;) {
        pump_android(g.sessionRunning ? 0 : 50);
        handle_xr_events();
        if (g.exitRequested || g.android->destroyRequested) return false;
        if (g.sessionRunning) break;
        if (!paused) { paused = true; audio_set_paused(true); }  // headset off: silence the game while it waits
    }
    if (paused) audio_set_paused(false);
    XrFrameWaitInfo fwi{XR_TYPE_FRAME_WAIT_INFO};
    g_gfs = {XR_TYPE_FRAME_STATE};
    if (XR_FAILED(xrWaitFrame(g.session, &fwi, &g_gfs))) { g_gFrameOpen = false; return true; }
    XrFrameBeginInfo fbi{XR_TYPE_FRAME_BEGIN_INFO};
    g_gFrameOpen = XR_SUCCEEDED(xrBeginFrame(g.session, &fbi));
    if (!g_quadPlaced) place_quad(g_gfs.predictedDisplayTime);
    sync_input();
    g_sFrame.valid = false;
    g_sFrame.hand[0].valid = g_sFrame.hand[1].valid = false;
    g_sRendered[0] = g_sRendered[1] = false;
    if (g_gFrameOpen) {
        for (int hnd = 0; hnd < 2; hnd++) {
            if (g_handSpace[hnd] == XR_NULL_HANDLE) continue;
            XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
            const XrSpaceLocationFlags ok = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
            if (XR_SUCCEEDED(xrLocateSpace(g_handSpace[hnd], g.space, g_gfs.predictedDisplayTime, &loc)) && (loc.locationFlags & ok) == ok) {
                HostHand& o = g_sFrame.hand[hnd];
                o.valid = true;
                o.pos[0] = loc.pose.position.x; o.pos[1] = loc.pose.position.y; o.pos[2] = loc.pose.position.z;
                o.quat[0] = loc.pose.orientation.x; o.quat[1] = loc.pose.orientation.y;
                o.quat[2] = loc.pose.orientation.z; o.quat[3] = loc.pose.orientation.w;
            }
        }
        game_hand_adjust1590(g_sFrame.hand);   // MPVR_RIGHT_HAND_DEV1590
    }
    compute_pointer();
    if (g_gFrameOpen && g_gfs.shouldRender && g_ssc[0] != XR_NULL_HANDLE) {
        XrView views[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
        XrViewLocateInfo vli{XR_TYPE_VIEW_LOCATE_INFO};
        vli.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        vli.displayTime = g_gfs.predictedDisplayTime;
        vli.space = g.space;
        XrViewState vs{XR_TYPE_VIEW_STATE};
        uint32_t n = 0;
        const XrViewStateFlags ok = XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_VALID_BIT;
        if (g.stage1299 != XR_NULL_HANDLE) { XrSpaceLocation fl{XR_TYPE_SPACE_LOCATION};   /* MPVR_FLOOR_1299 */
            if (XR_SUCCEEDED(xrLocateSpace(g.stage1299, g.space, g_gfs.predictedDisplayTime, &fl)) && (fl.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)) { const float y = fl.pose.position.y;
                if (!g_floorOk1299 || fabsf(y - g_floorY1299) > 0.003f) g_floorStill1299 = 0; else if (g_floorStill1299 < 1000000) g_floorStill1299++; g_floorY1299 = y; g_floorOk1299 = 1; } else { g_floorOk1299 = 0; g_floorStill1299 = 0; } }
        if (XR_SUCCEEDED(xrLocateViews(g.session, &vli, &vs, 2, &n, views)) && n == 2 && (vs.viewStateFlags & ok) == ok) {
            for (int e = 0; e < 2; e++) {
                HostStereoEye& o = g_sFrame.eye[e];
                o.pos[0] = views[e].pose.position.x; o.pos[1] = views[e].pose.position.y; o.pos[2] = views[e].pose.position.z;
                o.quat[0] = views[e].pose.orientation.x; o.quat[1] = views[e].pose.orientation.y;
                o.quat[2] = views[e].pose.orientation.z; o.quat[3] = views[e].pose.orientation.w;
                const XrFovf& f = views[e].fov;
                o.tanX = fmaxf(tanf(f.angleRight), -tanf(f.angleLeft));
                o.tanY = fmaxf(tanf(f.angleUp), -tanf(f.angleDown));
            }
            g_sFrame.valid = true;
            static float loggedX = 0.f, loggedY = 0.f;   // the real field of view, for judging the eye image's shape (it is rendered 16:9)
            const HostStereoEye& a = g_sFrame.eye[0];
            if (fabsf(a.tanX - loggedX) > 0.02f || fabsf(a.tanY - loggedY) > 0.02f) {
                loggedX = a.tanX; loggedY = a.tanY;
                LOG("eye field of view: tan half-angles %.3f x %.3f (horizontal/vertical ratio %.2f; the eye image is rendered 16:9 = 1.78)", a.tanX, a.tanY, a.tanX / a.tanY);
            }
        }
    }
    return true;
}

void host_recenter_screen() { g_quadPlaced = false; g_hudInit = false; }
void host_set_hud(float distance, float width, bool follow) { g_hudDist = distance; g_hudWidth = width; g_hudFollow = follow; }

bool host_stereo_init(int width, int height) {
    g_sw = width;
    g_sh = height;
    for (int e = 0; e < 2; e++) {
        XrSwapchainCreateInfo sc{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        sc.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
        sc.format = GL_SRGB8_ALPHA8;
        sc.sampleCount = 1;
        sc.width = width;
        sc.height = height;
        sc.faceCount = 1;
        sc.arraySize = 1;
        sc.mipCount = 1;
        if (XR_FAILED(xrCreateSwapchain(g.session, &sc, &g_ssc[e]))) { LOG("stereo: xrCreateSwapchain failed"); return false; }
        uint32_t n = 0;
        XR(xrEnumerateSwapchainImages(g_ssc[e], 0, &n, nullptr));
        g_simgs[e].assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
        XR(xrEnumerateSwapchainImages(g_ssc[e], n, &n, (XrSwapchainImageBaseHeader*)g_simgs[e].data()));
    }
    LOG("stereo: per-eye swapchains %dx%d", width, height);
    return true;
}

/* MPVR_DYNRES_1189: the app's GPU time of the last frame in ms, measured by the headset; < 0 = not offered */
float host_gpu_ms1189() {
    static int st; static PFN_xrQueryPerformanceMetricsCounterMETA q; static XrPath path; if (st < 0) return -1.f;
    if (!st) { if (g_pmSes1189 == XR_NULL_HANDLE) return -1.f; st = -1; PFN_xrSetPerformanceMetricsStateMETA set = nullptr; XrResult a = XR_ERROR_EXTENSION_NOT_PRESENT, b = a;
        if (g_pmExt1189) { xrGetInstanceProcAddr(g_pmInst1189, "xrSetPerformanceMetricsStateMETA", (PFN_xrVoidFunction*)&set); xrGetInstanceProcAddr(g_pmInst1189, "xrQueryPerformanceMetricsCounterMETA", (PFN_xrVoidFunction*)&q);
            if (set && q) { XrPerformanceMetricsStateMETA s{XR_TYPE_PERFORMANCE_METRICS_STATE_META}; s.enabled = XR_TRUE; a = set(g_pmSes1189, &s); b = xrStringToPath(g_pmInst1189, "/perfmetrics_meta/app/gpu_frametime", &path); if (XR_SUCCEEDED(a) && XR_SUCCEEDED(b)) st = 1; } }
        LOG("MPVR_DYNRES_1189: the headset's GPU time: %s (extension %d, results %d %d)", st > 0 ? "measured" : "NOT available, the GL timer instead", (int)g_pmExt1189, (int)a, (int)b); if (st < 0) return -1.f; }
    XrPerformanceMetricsCounterMETA c{XR_TYPE_PERFORMANCE_METRICS_COUNTER_META}; const XrResult r = q(g_pmSes1189, path, &c); static int bad; if (XR_FAILED(r)) { if (++bad == 300) { st = -1; LOG("MPVR_DYNRES_1189: the headset's GPU time fails (%d): the GL timer", (int)r); } return -1.f; }
    if (!(c.counterFlags & XR_PERFORMANCE_METRICS_COUNTER_FLOAT_VALUE_VALID_BIT_META)) return -1.f; bad = 0; return c.floatValue; }

bool host_stereo_frame(HostStereoFrame* out) {
    *out = g_sFrame;
    return g_sFrame.valid;
}

// The poses the stereo world picture was rendered for. The compositor corrects a picture for the difference between the pose it was rendered for and the
// latest one, so it must be told the real render pose: a game renders a frame or two behind the located views and sets them here (host.h).
static HostStereoFrame g_worldFrame;
static bool g_worldFrameValid;
void host_set_world_poses(const HostStereoFrame* f) { if (f) { g_worldFrame = *f; g_worldFrameValid = f->valid; } else g_worldFrameValid = false; }

static uint32_t g_sAcquiredIdx[2];
GLuint host_stereo_acquire(int eye) {
    if (eye < 0 || eye > 1 || g_ssc[eye] == XR_NULL_HANDLE) return 0;
    XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wi.timeout = XR_INFINITE_DURATION;
    if (XR_FAILED(xrAcquireSwapchainImage(g_ssc[eye], &ai, &g_sAcquiredIdx[eye])) || XR_FAILED(xrWaitSwapchainImage(g_ssc[eye], &wi))) return 0;
    return g_simgs[eye][g_sAcquiredIdx[eye]].image;
}

void host_stereo_release(int eye) {
    if (eye < 0 || eye > 1 || g_ssc[eye] == XR_NULL_HANDLE) return;
    XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    g_sRendered[eye] = XR_SUCCEEDED(xrReleaseSwapchainImage(g_ssc[eye], &ri));
}

void host_game_frame_end(GLuint game_texture, bool has_world) {
    if (!g_gFrameOpen) return;
    g_gFrameOpen = false;

    const XrCompositionLayerBaseHeader* layers[4] = {nullptr, nullptr, nullptr, nullptr};
    uint32_t layerCount = 0;
    XrCompositionLayerQuad quad{XR_TYPE_COMPOSITION_LAYER_QUAD};

    // Stereo world: a projection layer with the two eye images, rendered for the located eye poses.
    XrCompositionLayerProjectionView pv[2] = {{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}, {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
    XrCompositionLayerProjection projLayer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    bool worldLayer = has_world && g_sFrame.valid && g_sRendered[0] && g_sRendered[1];
    if (worldLayer) {
        const HostStereoFrame& wf = g_worldFrameValid ? g_worldFrame : g_sFrame;   // the poses the picture was rendered for, if the game said
        for (int e = 0; e < 2; e++) {
            const HostStereoEye& o = wf.eye[e];
            pv[e].pose.position = {o.pos[0], o.pos[1], o.pos[2]};
            pv[e].pose.orientation = {o.quat[0], o.quat[1], o.quat[2], o.quat[3]};
            pv[e].fov = {-atanf(o.tanX), atanf(o.tanX), atanf(o.tanY), -atanf(o.tanY)};
            pv[e].subImage.swapchain = g_ssc[e];
            pv[e].subImage.imageRect = {{0, 0}, {g_rectW1485 > 0 && g_rectW1485 <= g_sw ? g_rectW1485 : g_sw, g_rectH1485 > 0 && g_rectH1485 <= g_sh ? g_rectH1485 : g_sh}};   /* MPVR_HOUSE_RES_DEV1485 */
            pv[e].subImage.imageArrayIndex = 0;
        }
        projLayer.space = g.space;
        projLayer.viewCount = 2;
        projLayer.views = pv;
        projLayer.next = host_layer_next1483();   /* MPVR_GFX_EXTRA_DEV1483 */
        layers[layerCount++] = (const XrCompositionLayerBaseHeader*)&projLayer;
    }

    uint32_t idx = 0;
    XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wi.timeout = XR_INFINITE_DURATION;
    if ((g_quadPlaced || worldLayer) && XR_SUCCEEDED(xrAcquireSwapchainImage(g_gsc, &ai, &idx)) &&
        XR_SUCCEEDED(xrWaitSwapchainImage(g_gsc, &wi))) {
        // Copy the game's gamma-encoded picture into the sRGB swapchain without re-encoding it.
        // The game keeps its own idea of the GL state between frames (some screens enable blending once and rely on it
        // staying on), so everything this blit touches is saved here and put back afterwards.
        GLint prevFbo = 0, prevVp[4] = {0}, prevProg = 0, prevActive = GL_TEXTURE0, prevTex0 = 0, prevVao = 0;
        GLboolean prevScissor = glIsEnabled(GL_SCISSOR_TEST), prevDepth = glIsEnabled(GL_DEPTH_TEST),
                  prevBlend = glIsEnabled(GL_BLEND), prevCull = glIsEnabled(GL_CULL_FACE), prevSrgb = glIsEnabled(0x8DB9);
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
        glGetIntegerv(GL_VIEWPORT, prevVp);
        glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActive);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex0);
        glBindFramebuffer(GL_FRAMEBUFFER, g_blitFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_gimgs[idx].image, 0);
        glViewport(0, 0, g_gw, g_gh);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glDisable(0x8DB9);  // GL_FRAMEBUFFER_SRGB_EXT
        GLuint blit = worldLayer ? g_blitProgAlpha : g_blitProg;
        glUseProgram(blit);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, game_texture);
        glUniform1i(glGetUniformLocation(blit, "tex"), 0);
        gltag1520("frame-end blit: before", -1); blit_vao_guard1431();
        glDrawArrays(GL_TRIANGLES, 0, 3); gltag1520("frame-end blit: the blit itself", -1);
        { static double tl = -100.0; const bool ok = prevVao == 0 || glIsVertexArray((GLuint)prevVao); const double tn = (double)clock() / CLOCKS_PER_SEC; if (!ok || tn - tl > 10.0) { tl = tn; LOG("MPVR_BLIT_VAO_DEV1433: the VAO bound before the blit: %d (%s): not bound back, the frame ends with VAO 0", (int)prevVao, ok ? "valid" : "NOT VALID"); } glBindVertexArray(0); }   /* MPVR_BLIT_VAO_DEV1433 */
        glFlush();
        glBindFramebuffer(GL_FRAMEBUFFER, prevFbo);
        glViewport(prevVp[0], prevVp[1], prevVp[2], prevVp[3]);
        glUseProgram((GLuint)prevProg);
        glBindTexture(GL_TEXTURE_2D, (GLuint)prevTex0);
        glActiveTexture((GLenum)prevActive);
        (prevScissor ? glEnable : glDisable)(GL_SCISSOR_TEST);
        (prevDepth ? glEnable : glDisable)(GL_DEPTH_TEST);
        (prevBlend ? glEnable : glDisable)(GL_BLEND);
        (prevCull ? glEnable : glDisable)(GL_CULL_FACE);
        (prevSrgb ? glEnable : glDisable)(0x8DB9);
        XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        xrReleaseSwapchainImage(g_gsc, &ri);

        quad.layerFlags = worldLayer ? (XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT | XR_COMPOSITION_LAYER_UNPREMULTIPLIED_ALPHA_BIT) : 0;
        quad.space = g.space;
        quad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
        quad.subImage.swapchain = g_gsc;
        quad.subImage.imageRect = {{0, 0}, {g_gw, g_gh}};
        quad.subImage.imageArrayIndex = 0;
        quad.pose = g_quadPose;
        quad.size = {kScreenWidth, kScreenWidth * g_gh / g_gw};
        if (worldLayer) {
            // Over the stereo world the HUD floats close in front of the head and follows its heading with a dead zone,
            // so it stays readable after turning around but does not stick to every small head movement.
            const HostStereoEye& a = g_sFrame.eye[0];
            const HostStereoEye& b = g_sFrame.eye[1];
            float hx = 0.5f * (a.pos[0] + b.pos[0]), hy = 0.5f * (a.pos[1] + b.pos[1]), hz = 0.5f * (a.pos[2] + b.pos[2]);
            float qx = a.quat[0], qy = a.quat[1], qz = a.quat[2], qw = a.quat[3];
            float fx = -(2.f * (qx * qz + qw * qy)), fz = -(1.f - 2.f * (qx * qx + qy * qy));
            float fy = -(2.f * (qy * qz - qw * qx));
            float len = sqrtf(fx * fx + fz * fz);
            if (len > 0.1f) {
                float headYaw = atan2f(-fx / len, -fz / len);
                float headPitch = asinf(fmaxf(-1.f, fminf(1.f, fy)));
                struct timespec ts;
                clock_gettime(CLOCK_MONOTONIC, &ts);
                double now = ts.tv_sec + ts.tv_nsec * 1e-9;
                float dt = g_hudInit ? (float)(now - g_hudT) : 0.f;
                if (dt > 0.1f) dt = 0.1f;
                g_hudT = now;
                if (!g_hudInit) { g_hudYaw = headYaw; g_hudPitch = 0.f; g_hudInit = true; }   // starts level, in front of the head
                float diff = headYaw - g_hudYaw;
                while (diff > 3.14159f) diff -= 6.28318f;
                while (diff < -3.14159f) diff += 6.28318f;
                // Inside the dead zone the pane stays where it is; outside it follows the head with a lag, at a limited speed so that it does not
                // swing back fast once the head stops (the catch-up after a quick turn used to be a visible bump).
                auto follow = [&](float& cur, float d, float dead, float maxRate) {
                    if (fabsf(d) <= dead) return;
                    float step = (d - (d > 0 ? dead : -dead)) * fminf(1.f, 4.5f * dt);
                    float cap = maxRate * dt;
                    cur += fmaxf(-cap, fminf(cap, step));
                };
                if (g_hudFollow) {
                    follow(g_hudYaw, diff, 0.45f, 2.2f);                          // dead zone about 25 degrees, at most about 125 degrees per second
                    follow(g_hudPitch, headPitch - g_hudPitch, 0.22f, 1.5f);      // about 12 degrees, at most about 85 degrees per second
                    g_hudPitch = fmaxf(-1.1f, fminf(1.1f, g_hudPitch));
                }
                const float dist = g_hudDist, width = g_hudWidth;
                float cp = cosf(g_hudPitch), sp = sinf(g_hudPitch);
                quad.pose.position = {hx - sinf(g_hudYaw) * cp * dist, hy - 0.05f + sp * dist, hz - cosf(g_hudYaw) * cp * dist};
                // yaw about Y, then pitch about X (the pane faces the head: its +z points back at it)
                float sy = sinf(g_hudYaw * 0.5f), cy = cosf(g_hudYaw * 0.5f), sx = sinf(g_hudPitch * 0.5f), cx = cosf(g_hudPitch * 0.5f);
                quad.pose.orientation = {cy * sx, sy * cx, -sy * sx, cy * cx};
                quad.size = {width, width * g_gh / g_gw};
            }
        }
        if (g_panelW939 < 2.f) layers[layerCount++] = (const XrCompositionLayerBaseHeader*)&quad;
    }
    // The options panel, on top of everything when open.
    XrCompositionLayerQuad panelQuad{XR_TYPE_COMPOSITION_LAYER_QUAD};
    if (g_panelVisible && g_psc != XR_NULL_HANDLE && g_panelTex) {
        if (!g_panelPlaced) {
            XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
            xrLocateSpace(g_viewSpace, g.space, g_gfs.predictedDisplayTime, &loc);
            const XrSpaceLocationFlags okf = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
            if ((loc.locationFlags & okf) == okf) {
                const XrQuaternionf& q = loc.pose.orientation;
                float fx = -(2.f * (q.x * q.z + q.w * q.y)), fz = -(1.f - 2.f * (q.x * q.x + q.y * q.y));
                float len = sqrtf(fx * fx + fz * fz);
                if (len < 0.1f) { fx = 0.f; fz = -1.f; len = 1.f; }
                fx /= len; fz /= len;
                float yaw = atan2f(-fx, -fz);
                g_pFx1002 = fx; g_pFz1002 = fz; g_panelPose.position = {loc.pose.position.x + fx * g_panelD939, loc.pose.position.y - 0.05f + g_panelY1005, loc.pose.position.z + fz * g_panelD939};
                g_panelPose.orientation = {0.f, sinf(yaw * 0.5f), 0.f, cosf(yaw * 0.5f)};
                g_panelPlaced = true;
            }
        }
        uint32_t pidx = 0;
        XrSwapchainImageAcquireInfo pai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        XrSwapchainImageWaitInfo pwi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        pwi.timeout = XR_INFINITE_DURATION;
        if (g_panelPlaced && XR_SUCCEEDED(xrAcquireSwapchainImage(g_psc, &pai, &pidx)) && XR_SUCCEEDED(xrWaitSwapchainImage(g_psc, &pwi))) {
            GlSaved s = gl_save();
            glBindFramebuffer(GL_FRAMEBUFFER, g_blitFbo);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_pimgs[pidx].image, 0);
            glViewport(0, 0, g_pw, g_ph);
            glDisable(GL_SCISSOR_TEST); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(0x8DB9);
            glUseProgram(g_blitProg);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, g_panelTex);
            glUniform1i(glGetUniformLocation(g_blitProg, "tex"), 0);
            blit_vao_guard1431();
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glFlush();
            gl_restore(s);
            XrSwapchainImageReleaseInfo pri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
            xrReleaseSwapchainImage(g_psc, &pri);
            panelQuad.layerFlags = 0;
            panelQuad.space = g.space;
            panelQuad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
            panelQuad.subImage.swapchain = g_psc;
            panelQuad.subImage.imageRect = {{0, 0}, {g_pw, g_ph}};
            panelQuad.pose = g_panelPose;
            panelQuad.size = {g_panelW939, g_panelW939 * g_ph / g_pw};
            layers[layerCount++] = (const XrCompositionLayerBaseHeader*)&panelQuad;
        }
    }
    XrCompositionLayerQuad textQuad{XR_TYPE_COMPOSITION_LAYER_QUAD}; if (worldLayer && !g_panelVisible && text_layer1108(textQuad)) layers[layerCount++] = (const XrCompositionLayerBaseHeader*)&textQuad;   /* MPVR_CREDITS_LAYER_1108 */
    XrFrameEndInfo fei{XR_TYPE_FRAME_END_INFO};
    fei.displayTime = g_gfs.predictedDisplayTime;
    fei.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    fei.layerCount = layerCount;
    fei.layers = layers;
    host_refresh_apply1483();   /* MPVR_GFX_EXTRA_DEV1483 */
    xrEndFrame(g.session, &fei);
    g_worldFrameValid = false;   // host_set_world_poses applies to one picture: the port sets it again for the next frame
}

static void on_cmd(android_app* app, int32_t cmd) {
    switch (cmd) {
    case APP_CMD_RESUME: g.resumed = true; LOG("RESUME"); break;
    case APP_CMD_PAUSE: { g.resumed = false; LOG("PAUSE"); extern void gpu_guard_pause1116(); gpu_guard_pause1116(); } break;   /* MPVR_GPU_GUARD_1116 */
    case APP_CMD_DESTROY: g.exitRequested = true; break;
    default: break;
    }
}

// The game has returned: its frame loop no longer drains the Android looper.
// NativeActivity PAUSE/STOP/window callbacks synchronously wait for that looper.
// Finish first and keep acknowledging callbacks until DESTROY, rather than
// blocking in OpenXR teardown while Android's UI thread waits for us.
// This runs only on final game return, never on suspend/headset removal.
[[noreturn]] static void finish_game_activity(android_app* app) {
    LOG("MPVR_EXIT_09533: finishing Activity and draining lifecycle callbacks");
    ANativeActivity_finish(app->activity);
    while (!app->destroyRequested) {
        int events = 0;
        android_poll_source* src = nullptr;
        ALooper_pollOnce(50, nullptr, &events, (void**)&src);
        if (src) src->process(app, src);
    }
    LOG("MPVR_EXIT_09533: DESTROY acknowledged; exiting game process");
    // The legacy engine and host keep process-global state. A fresh process
    // is required for the next launch; Android reclaims its XR/GL/audio handles.
    // Avoid exit() handlers belonging to the closed-source engine.
    _exit(0);
}

void android_main(android_app* app) {
    JNIEnv* env = nullptr;
    app->activity->vm->AttachCurrentThread(&env, nullptr);
    g.android = app;
    app->onAppCmd = on_cmd;
    LOG("MPVR host starting");

    init_egl();

    // Modes, selected with `adb shell setprop debug.mpvr.mode <mode>`:
    //   game (default)  run the game on a virtual screen in VR
    //   headless        run the game without VR output (frames can be dumped with debug.mpvr.dump)
    //   scene           the 3D XR test scene
    char mode[PROP_VALUE_MAX] = {0};
    __system_property_get(WARVR_PROP("mode"), mode);
    if (!strcmp(mode, "headless")) {
        { int rw = 1920, rh = 1080; game_render_size(app, &rw, &rh); }   // a port that wants another size sets its own screen size here
        game_run(app, false);
        LOG("game_run returned");
        finish_game_activity(app);
    }
    if (mode[0] == 0 || !strcmp(mode, "game")) {
        init_xr(false);
        int rw = 1920, rh = 1080;
        game_render_size(app, &rw, &rh);
        LOG("render size %dx%d", rw, rh);
        host_game_init(rw, rh);
        host_stereo_init(rw, rh);
        game_run(app, true);
        LOG("game_run returned");
        finish_game_activity(app);
    }

    init_xr(true);

    while (!app->destroyRequested && !g.exitRequested) {
        for (;;) {
            int events = 0;
            android_poll_source* src = nullptr;
            // OpenXR events don't wake the ALooper, so never block indefinitely while a session may start.
            int timeout = g.sessionRunning ? 0 : 50;
            if (ALooper_pollOnce(timeout, nullptr, &events, (void**)&src) < 0) break;
            if (src) src->process(app, src);
            if (g.sessionRunning) break;
        }
        handle_xr_events();
        if (g.sessionRunning) frame();
    }

    LOG("MPVR host exiting");
    if (g.session) xrDestroySession(g.session);
    if (g.instance) xrDestroyInstance(g.instance);
    ANativeActivity_finish(app->activity);
    app->activity->vm->DetachCurrentThread();
}

// The GL context follows a game that renders on its own thread (see host.h).
bool host_egl_make_current(bool on) {
    if (on) return eglMakeCurrent(g.dpy, g.pbuffer, g.pbuffer, g.ctx) == EGL_TRUE;
    return eglMakeCurrent(g.dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT) == EGL_TRUE;
}
