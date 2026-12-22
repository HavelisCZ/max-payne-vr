/* RELEASE 1.1.0 (1193) MPVR_HOUSE_LAMP_1193: a lamp on the wall of the menu house: a touch puts it out, the room is lit by the fireplace and the moon only; a touch lights it again.
   The house computes the fire's light per pixel (cinemenu_house.h uDk1193), every other program of the house gets one darkness (uLamp1193 = 1 - light, so 0 = as before: the game never sees it). */
#include <EGL/egl.h>
#include <deque>
extern float g_fireBoost1195;   /* MPVR_FIRE_LOGS_1195 */
typedef void (*LampPU1193)(GLuint, GLint, GLfloat, GLfloat, GLfloat);
struct LampPr1193 { GLuint p; GLint u; };
static std::vector<LampPr1193> s_lampPr1193; static float s_lampK1193 = 0.f; static bool s_lampOff1193, s_lampRead1193, s_lampSet1193; static float s_lampHead1193[3]; static double s_lampT1193, s_lampPress1193 = -10.0;
static const float kLampP1193[3] = {-8.306f, -0.12f, -2.72f};   /* 1196: the user's screenshot: the strip of wallpaper between the bookcase and the post of the passage; the wall faces +x */
const char* lamp_fs1193(const char* fs) {   /* the program's main wrapped: its colour times (1 - uLamp1193) */
    static std::deque<std::string> keep; std::string s(fs); const size_t at = s.find("void main("); if (at == std::string::npos || s.find("out vec4 o;") == std::string::npos) return fs;
    s.replace(at, 10, "void mainL1193("); const bool flash = s.find("uMode==6") != std::string::npos;   /* the muzzle flash shines by itself */
    s += std::string("\nuniform vec3 uLamp1193;\nvoid main(){ mainL1193(); ") + (flash ? "if(uMode!=6&&uMode!=7&&uMode!=9) " : "") + "o.rgb*=1.0-uLamp1193; }"; keep.push_back(s); return keep.back().c_str(); }
GLuint lamp_reg1193(GLuint p) { if (p) { const GLint u = glGetUniformLocation(p, "uLamp1193"); if (u >= 0) s_lampPr1193.push_back({p, u}); LOG("MPVR_HOUSE_LAMP_1193: program %u follows the lamp (%d)", (unsigned)p, (int)u); } return p; }
static LampPU1193 lamp_pu1193() { static LampPU1193 f = (LampPU1193)eglGetProcAddress("glProgramUniform3f"); return f; }
static float lamp_flick1193() { const float t = (float)fmod(now_s(), 1000.0); return g_fireBoost1195 * 0.90f + 0.07f * sinf(t * 7.9f) * sinf(t * 3.3f + 0.7f) + 0.05f * sinf(t * 17.3f + 1.1f) + 0.03f * sinf(t * 29.f); }
static void lamp_dark1193(const float* q, float* d) { const float a[3] = {q[0] - 1.15f, q[1] + 1.15f, q[2] + 8.25f}; float f = 1.7f / (1.f + (a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) / 12.f) * lamp_flick1193(); f /= 1.f + 0.25f * f;
    const float l[3] = {0.28f + f, 0.30f + f * 0.50f, 0.36f + f * 0.20f}; for (int k = 0; k < 3; k++) d[k] = s_lampK1193 * (1.f - fminf(1.f, l[k])); }
static void lamp_all1193(const float* d) { if (!lamp_pu1193()) return; for (const LampPr1193& x : s_lampPr1193) lamp_pu1193()(x.p, x.u, d[0], d[1], d[2]); }
void lamp_obj1193(const float* q, GLuint a, GLuint b) {   /* a lying thing by its own distance from the fire; null = the player's place; a, b: the armory's two programs */
    if (s_lampK1193 <= 0.f || !s_lampSet1193 || !lamp_pu1193()) return; float d[3]; lamp_dark1193(q ? q : s_lampHead1193, d); for (const LampPr1193& x : s_lampPr1193) if (x.p == a || x.p == b) lamp_pu1193()(x.p, x.u, d[0], d[1], d[2]); }
static int s_lampPrev1193;
void lamp_board1193(bool on, GLuint a, GLuint b) {   /* the boards stay readable */
    if (s_lampK1193 <= 0.f || !s_lampSet1193 || !lamp_pu1193()) return; if (!on) { lamp_obj1193(nullptr, a, b); return; } const float d = 0.28f * s_lampK1193; for (const LampPr1193& x : s_lampPr1193) if (x.p == a || x.p == b) lamp_pu1193()(x.p, x.u, d, d, d); }
static std::string lamp_file1193() { return cinemenu_house::s_root1425 + "/house_lamp1193.txt"; }
float lamp_k1193() { return cinemenu_house::s_env == 0 ? s_lampK1193 : 0.f; }
static int lamp_size1194(int v) {   /* MPVR_HOUSE_LAMP_FAST_1194: the dark house 10 % smaller a side (a fifth fewer pixels pays for the fire's light) */
    const bool d = lamp_k1193() > 0.5f; static int was = -1; if (was != (int)d) { was = d; LOG("MPVR_HOUSE_LAMP_FAST_1194: the house drawn at %d %% of its size, the far things %s", d ? 90 : 100, d ? "a step simpler" : "as before"); } return d ? ((int)(v * 0.9f) & ~7) : v; }
float lamp_fl1193() { return lamp_flick1193(); }
#include "logs1195.h"   /* MPVR_FIRE_LOGS_1195 */
void log_draw_g1195(const float* vp) { log_draw1195(vp); void sword1210_house_draw(const float*); sword1210_house_draw(vp); }   /* MPVR_SWORD_1210 */
void lamp_begin1193(const HostStereoFrame& sf, int eye) {   /* before the house of each eye */
    if (!s_lampRead1193 && !cinemenu_house::s_root1425.empty()) { s_lampRead1193 = true; int v = 0; if (FILE* f = fopen(lamp_file1193().c_str(), "r")) { if (fscanf(f, "%d", &v) != 1) v = 0; fclose(f); } s_lampOff1193 = v == 1; s_lampK1193 = s_lampOff1193 ? 1.f : 0.f; LOG("MPVR_HOUSE_LAMP_1193: the lamp on the wall is %s", s_lampOff1193 ? "OUT: the fireplace lights the house" : "lit"); }
    if (eye == 0) {   /* MPVR_FIRE_MENU_HIDE_1196: within 2.7 m of the fireplace (back at 3.2 m) or with a log in a hand the menu's choice is away (the title stays, 1197) */
        static bool near, was; static double tp; float hh[3]; cinemenu_rig::head_scene(sf, hh); const float d = sqrtf((hh[0] - 1.15f) * (hh[0] - 1.15f) + (hh[2] + 8.4f) * (hh[2] + 8.4f)); if (d < 2.7f) near = true; else if (d > 3.2f) near = false; extern float g_fireMenuOn1296; const bool hide = (cinemenu_house::s_env == 0 && hh[1] < 1.2f && (near || log_hand1195(0) || log_hand1195(1))) || g_fireMenuOn1296 < 0.5f;   /* MPVR_FIRE_MENU_SET_1296: off = always away */
        const double tn = now_s(); const float st = (float)fmin(0.1, fmax(0.0, tn - tp)) / 0.3f; tp = tn; g_fireMenu1196 = hide ? fmaxf(0.f, g_fireMenu1196 - st) : fminf(1.f, g_fireMenu1196 + st); if (hide != was) { was = hide; LOG("MPVR_FIRE_MENU_HIDE_1196: the menu %s (%.1f m from the fireplace; MPVR_FIRE_MENU_1353: FIREPLACE MENU is %s)", hide ? "away" : "back", d, g_fireMenuOn1296 < 0.5f ? "OFF" : "ON"); } }
    if (eye == 0) { void sword1210_house_tick(const HostStereoFrame&, bool); sword1210_house_tick(sf, !g_panelOpen && !g_secretEnv && nightmare_title::menu_alpha() >= 0.999f); }   /* MPVR_SWORD_1210 */
    if (eye == 0) log_tick1195(sf, !g_panelOpen && !g_secretEnv && nightmare_title::menu_alpha() >= 0.999f);
    if (eye == 0) { const double t = now_s(); const float dt = (float)fmin(0.1, fmax(0.0, t - s_lampT1193)), st = dt / 0.35f; s_lampT1193 = t; if (s_lampOff1193) s_lampK1193 = fminf(1.f, s_lampK1193 + st); else s_lampK1193 = fmaxf(0.f, s_lampK1193 - st); cinemenu_rig::head_scene(sf, s_lampHead1193); }
    if (cinemenu_house::s_env == 0 && s_lampK1193 > 0.f) { float d[3]; lamp_dark1193(s_lampHead1193, d); s_lampSet1193 = true; lamp_all1193(d); } else if (s_lampSet1193) { const float z[3] = {0, 0, 0}; lamp_all1193(z); s_lampSet1193 = false; } }
void lamp_end1193() { if (s_lampSet1193) { const float z[3] = {0, 0, 0}; lamp_all1193(z); s_lampSet1193 = false; } }   /* after both eyes: the game draws with its own light */
static void lamp_update1193(const HostStereoFrame& sf, bool on) {
    static bool arm[2] = {true, true}; if (cinemenu_house::s_env != 0) return;
    for (int h = 0; h < 2; h++) { const HostHand& g = sf.hand[h]; if (!g.valid) continue; const Quat q = {g.quat[0], g.quat[1], g.quat[2], g.quat[3]}; const float ez[3] = {0, 0, 1}; float Z[3]; qrot(q, ez, Z); float dm = 1e9f;
        for (int k = 0; k < 2; k++) { const float r = k ? 0.11f : 0.02f; const float t[3] = {g.pos[0] - Z[0] * r, g.pos[1] - Z[1] * r, g.pos[2] - Z[2] * r}; float s[3]; cinemenu_rig::to_scene(t, s); const float a[3] = {s[0] - kLampP1193[0] - 0.03f, s[1] - kLampP1193[1], s[2] - kLampP1193[2]}; dm = fminf(dm, sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2])); }
        if (dm > 0.16f) arm[h] = true;
        if (on && dm < 0.095f && arm[h] && now_s() - s_lampPress1193 > 0.4) { arm[h] = false; s_lampPress1193 = now_s(); s_lampOff1193 = !s_lampOff1193; host_haptic(40); holster_menu_sound(2, -1); if (FILE* f = fopen(lamp_file1193().c_str(), "w")) { fprintf(f, "%d\n", s_lampOff1193 ? 1 : 0); fclose(f); }
            LOG("MPVR_HOUSE_LAMP_1193: hand %d touched the lamp on the wall: %s", h, s_lampOff1193 ? "OUT: the fireplace lights the house" : "lit"); } } }
void lamp_draw1193(const float* vp) {   /* the lamp: a steel ring, a glass dome and its glow on the wall */
    if (cinemenu_house::s_env != 0) return; static GLuint pr, vao, vb; static GLint uV, uP, uO, uM; static int nS, nA; static bool bad; if (bad) return;
    GLint pp = 0, pv = 0, pb = 0; glGetIntegerv(GL_CURRENT_PROGRAM, &pp); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pv); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pb);
    if (!pr) {
        static const char* vs = "#version 300 es\nlayout(location=0) in vec3 aP; layout(location=1) in vec3 aN; uniform mat4 uV; uniform vec4 uP; out vec3 vN; out vec3 vL; void main(){ vN=aN; vL=aP; vec3 p=aP; p.x=aP.x>0.012?aP.x-uP.w:aP.x; gl_Position=uV*vec4(uP.x+p.x,uP.y+p.y,uP.z+p.z,1.0); }";
        static const char* fs = "#version 300 es\nprecision mediump float; in vec3 vN; in vec3 vL; uniform vec3 uO; uniform int uM; out vec4 o; void main(){ float r=length(vL.yz); vec3 n=normalize(vN);\n"
            " if(uM==1){ float q=clamp(r/0.42,0.0,1.0); o=vec4(vec3(1.0,0.72,0.40)*(0.30*(1.0-q)*(1.0-q))*uO.x,1.0); return; }\n"
            " if(r>0.0585||vL.x<0.016){ float l=0.35+0.65*max(dot(n,normalize(vec3(0.5,0.8,0.3))),0.0); o=vec4(vec3(0.20,0.17,0.13)*l*uO.y+vec3(0.10,0.06,0.02)*uO.x,1.0); return; }\n"
            " float c=1.0-r/0.0585; vec3 off=vec3(0.36,0.35,0.32)*(0.45+0.55*max(dot(n,normalize(vec3(0.5,0.8,0.3))),0.0))*uO.y+vec3(0.10,0.035,0.01)*uO.z*c; vec3 lit=mix(vec3(1.0,0.74,0.42),vec3(1.0,0.95,0.84),c); o=vec4(mix(off,lit,uO.x),1.0); }";
        auto sh = [](GLenum t, const char* x) { GLuint h = glCreateShader(t); glShaderSource(h, 1, &x, nullptr); glCompileShader(h); return h; }; const GLuint a = sh(GL_VERTEX_SHADER, vs), b = sh(GL_FRAGMENT_SHADER, fs);
        pr = glCreateProgram(); glAttachShader(pr, a); glAttachShader(pr, b); glLinkProgram(pr); glDeleteShader(a); glDeleteShader(b); GLint ok = 0; glGetProgramiv(pr, GL_LINK_STATUS, &ok); if (!ok) { bad = true; LOG("MPVR_HOUSE_LAMP_1193: the lamp's shader did not link"); glUseProgram((GLuint)pp); return; }
        uV = glGetUniformLocation(pr, "uV"); uP = glGetUniformLocation(pr, "uP"); uO = glGetUniformLocation(pr, "uO"); uM = glGetUniformLocation(pr, "uM");
        /* the profile (radius, height off the wall): the steel ring, then the dome */
        static const float R[12][2] = {{0.074f, 0.f}, {0.074f, 0.014f}, {0.070f, 0.019f}, {0.061f, 0.019f}, {0.0586f, 0.0165f}, {0.058f, 0.0165f}, {0.0555f, 0.028f}, {0.049f, 0.038f}, {0.039f, 0.046f}, {0.026f, 0.052f}, {0.013f, 0.055f}, {0.0001f, 0.056f}};
        std::vector<float> v; const int N = 40; auto put = [&](int i, int k) { const float an = 6.2831853f * k / N; const int i0 = std::max(0, i - 1), i1 = std::min(11, i + 1); float nx = -(R[i1][0] - R[i0][0]), nr = R[i1][1] - R[i0][1]; const float l = sqrtf(nx * nx + nr * nr) + 1e-9f; nx /= l; nr /= l; const float q[6] = {R[i][1], R[i][0] * cosf(an), R[i][0] * sinf(an), nx, nr * cosf(an), nr * sinf(an)}; v.insert(v.end(), q, q + 6); };
        for (int i = 0; i < 11; i++) for (int k = 0; k < N; k++) { put(i, k); put(i + 1, k); put(i + 1, k + 1); put(i, k); put(i + 1, k + 1); put(i, k + 1); }
        nS = (int)v.size() / 6; for (int k = 0; k < N; k++) { const float a0 = 6.2831853f * k / N, a1 = 6.2831853f * (k + 1) / N; const float q[18] = {0.006f, 0, 0, 1, 0, 0, 0.006f, 0.42f * cosf(a0), 0.42f * sinf(a0), 1, 0, 0, 0.006f, 0.42f * cosf(a1), 0.42f * sinf(a1), 1, 0, 0}; v.insert(v.end(), q, q + 18); } nA = (int)v.size() / 6 - nS;
        glGenVertexArrays(1, &vao); glBindVertexArray(vao); glGenBuffers(1, &vb); glBindBuffer(GL_ARRAY_BUFFER, vb); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, (void*)12);
        LOG("MPVR_HOUSE_LAMP_1193: the lamp hangs on the wall at %.2f %.2f %.2f (%d triangles), gl %x", kLampP1193[0], kLampP1193[1], kLampP1193[2], (nS + nA) / 3, (unsigned)glGetError()); }
    const GLboolean cull = glIsEnabled(GL_CULL_FACE), bl = glIsEnabled(GL_BLEND); GLint bs[4]; glGetIntegerv(GL_BLEND_SRC_RGB, &bs[0]); glGetIntegerv(GL_BLEND_DST_RGB, &bs[1]); glGetIntegerv(GL_BLEND_SRC_ALPHA, &bs[2]); glGetIntegerv(GL_BLEND_DST_ALPHA, &bs[3]);
    const float pd = (float)(now_s() - s_lampPress1193), push = pd < 0.18f ? 0.010f * sinf(pd / 0.18f * 3.14159f) : 0.f, on = 1.f - s_lampK1193;
    glUseProgram(pr); glUniformMatrix4fv(uV, 1, GL_FALSE, vp); glUniform4f(uP, kLampP1193[0], kLampP1193[1], kLampP1193[2], push); glUniform3f(uO, on, 1.f - 0.62f * s_lampK1193, s_lampK1193); glUniform1i(uM, 0);
    glBindVertexArray(vao); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDrawArrays(GL_TRIANGLES, 0, nS);
    if (on > 0.01f) { glUniform1i(uM, 1); glUniform4f(uP, kLampP1193[0], kLampP1193[1], kLampP1193[2], 0.f); glEnable(GL_BLEND); glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE); glDepthMask(GL_FALSE); glDrawArrays(GL_TRIANGLES, nS, nA); glDepthMask(GL_TRUE); }
    glBlendFuncSeparate((GLenum)bs[0], (GLenum)bs[1], (GLenum)bs[2], (GLenum)bs[3]); if (!bl) glDisable(GL_BLEND); else glEnable(GL_BLEND); if (cull) glEnable(GL_CULL_FACE); glBindVertexArray((GLuint)pv); glBindBuffer(GL_ARRAY_BUFFER, (GLuint)pb); glUseProgram((GLuint)pp); }
