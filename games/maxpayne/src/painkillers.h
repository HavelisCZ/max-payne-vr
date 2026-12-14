bool armory_lay_mode1392();   /* MPVR_PLACE_ALL_DEV1392 (armory.h) */ float armory_table_top1420(float x, float z, float y);   /* MPVR_PROP_ON_TABLE_DEV1420 */
// MPVR_PROPS_DEV56: small props in the main menu's house (env 0): the painkillers on the CRT television, a whiskey bottle and a
// cut-crystal old-fashioned glass on the coffee table. House scene coordinates, measured in the current mpvr_menu_house.bin
// (MPVRSCN2): TV top y -0.71 (x -0.30..0.46, z 0.70..1.21); coffee table top y -1.28 (x -0.41..0.47, z -2.50..-0.72), its cans at
// (-0.11, -1.29) and (0.07, -1.19). Each prop's rest pose can be moved and turned in the VR menu (saved in mpvr_settings.txt, house
// coordinates). Grip near a prop takes it in that hand; letting go puts it back. Taking the painkillers is where the VR flashback
// will start (not built yet: log line FLASHBACK REQUEST). No other object, input or menu is touched.
#pragma once
#include <GLES3/gl3.h>
const char* lamp_fs1193(const char* fs); GLuint lamp_reg1193(GLuint p);   /* MPVR_HOUSE_LAMP_1193 (lamp1193.h) */
#include <cmath>
#include <cstring>
#include <vector>
#include "flashback_play.h"   // MPVR_FLASHBACK_PLAY_DEV60
#include <zlib.h>
#include "photo_data.h"   // MPVR_PHOTO_0900

// Calibration (VR menu): cm along the house x / y / z and degrees about x / y / z, per prop (0 painkillers, 1 whiskey, 2 glass).
extern float g_arFixed; static float s_propVisit[4][3]; void painkillers_reset_visit() { memset(s_propVisit, 0, sizeof s_propVisit); }   // DEV634: fixed: put elsewhere for this visit only
float g_propPos[4][3] = {}, g_propRot[4][3] = {};   // MPVR_PHOTO_0900: + the photo frame

void options_save_now(); float house_rest_y(float x, float z, float bottom);   // DEV446 (core / armory.h)
void itemgrip_xform(int type, int h, const float* O, const float* HX, const float* HY, const float* HZ, float scale, float* P, float (*A)[3]);   // armory.h (DEV554)
extern bool g_amBeltDraw;   /* DEV674 */ void armory_free_pass1606(const float* vp); bool armory_pain_prop(const float* model, const float* vp, int h, const HostHand* hand); int holster_pk_hand(HostHand* out);   // DEV627: armory.h, holsters.cpp
bool mpvr_hand_other_holds(int h, int except, const char* who);   /* DEV1108 (armory.h) */
extern float g_fedOn; extern float g_itemGrip[110][6]; void itemgrip_io(bool save);   /* MPVR_PROP_SEAT_DEV1431 */
namespace painkillers {
struct Prop { const char* name; float rest[3]; float grab[3]; float radius; int first, count; bool glass; };
static Prop s_props[4] = {
    {"painkillers", {0.30f, -0.71f, 0.98f}, {0.f, 0.045f, 0.f}, 0.13f, 0, 0, false},   // on the TV top, clear of the antenna
    {"whiskey",     {0.30f, -1.28f, -0.95f}, {0.f, 0.11f, 0.f}, 0.15f, 0, 0, false},   // coffee table, free end
    {"glass",       {0.32f, -1.28f, -1.22f}, {0.f, 0.045f, 0.f}, 0.12f, 0, 0, true},   // next to the bottle
    {"photo",       {-0.12f, -0.71f, 0.86f}, {0.f, 0.08f, 0.f}, 0.14f, 0, 0, false},   // MPVR_PHOTO_0900: TV top, left of the antenna
};
static GLuint s_prog, s_vao, s_vbo;
static GLint u_vp, u_model;
static bool s_failed;
static int s_held[2] = {-1, -1};          // the prop in each hand
static bool s_gripPrev[2] = {true, true};

static const char* kVS = R"(#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC;
uniform mat4 uVP, uModel; out vec4 vC;
void main(){ vec3 n=normalize(mat3(uModel)*aN); float l=0.35+0.65*max(dot(n,normalize(vec3(0.35,0.8,-0.45))),0.0);
  vC=vec4(aC.rgb*l*0.6,aC.a); gl_Position=uVP*uModel*vec4(aP,1.0); })";
static const char* kFS = R"(#version 300 es
precision mediump float; in vec4 vC; out vec4 o; void main(){ o=vC; })";

static GLuint program(const char* vs, const char* fs) { fs = ::lamp_fs1193(fs);   /* MPVR_HOUSE_LAMP_1193 */
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
    GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { glDeleteProgram(p); return 0; }
    return ::lamp_reg1193(p);
}
// Geometry helpers: vertices are position, normal, RGBA (10 floats). Base of each prop at y 0.
static std::vector<float> s_v;
static void put(float x, float y, float z, float nx, float ny, float nz, const float* c) { float a[10] = {x, y, z, nx, ny, nz, c[0], c[1], c[2], c[3]}; s_v.insert(s_v.end(), a, a + 10); }
// A ring of n sides from (r0, y0) to (r1, y1); colour per side and row from col(side).
template <class F> static void ring(int n, float r0, float y0, float r1, float y1, F col, float phase = 0.f) {
    for (int i = 0; i < n; i++) {
        const float a0 = 6.2831853f * i / n + phase, a1 = 6.2831853f * (i + 1) / n + phase, am = 0.5f * (a0 + a1);
        const float nx = cosf(am), nz = sinf(am), ny = (r0 - r1) / fmaxf(y1 - y0, 1e-4f) * 0.5f;
        const float* c = col(i);
        put(r0 * cosf(a0), y0, r0 * sinf(a0), nx, ny, nz, c); put(r0 * cosf(a1), y0, r0 * sinf(a1), nx, ny, nz, c); put(r1 * cosf(a1), y1, r1 * sinf(a1), nx, ny, nz, c);
        put(r0 * cosf(a0), y0, r0 * sinf(a0), nx, ny, nz, c); put(r1 * cosf(a1), y1, r1 * sinf(a1), nx, ny, nz, c); put(r1 * cosf(a0), y1, r1 * sinf(a0), nx, ny, nz, c);
    }
}
static void disk(int n, float r, float y, float ny, const float* c, float phase = 0.f) {
    for (int i = 0; i < n; i++) {
        const float a0 = 6.2831853f * i / n + phase, a1 = 6.2831853f * (i + 1) / n + phase;
        put(0, y, 0, 0, ny, 0, c); put(r * cosf(a0), y, r * sinf(a0), 0, ny, 0, c); put(r * cosf(a1), y, r * sinf(a1), 0, ny, 0, c);
    }
}
// MPVR_PHOTO_0900: the photograph itself, a textured quad inside the frame's border (drawn with the frame's model matrix).
static void tilt(float* p, float* n) {   // lean the frame back: +y towards +z by 12 degrees
    const float c = 0.9781476f, s = 0.2079117f;
    const float y = p[1], z = p[2]; p[1] = y * c - z * s; p[2] = y * s + z * c;
    const float ny = n[1], nz = n[2]; n[1] = ny * c - nz * s; n[2] = ny * s + nz * c;
}
static GLuint s_photoProg, s_photoTex, s_photoVao;
static GLint u_pVP, u_pModel, u_pCorner, u_pTex;
static float s_photoCorner[4][3];
static bool photo_init() {
    if (s_photoProg) return true;
    const char* vs = "#version 300 es\nuniform mat4 uVP,uModel; uniform vec3 uP[4]; out vec2 vT;\n"
        "void main(){ int k = gl_VertexID==0||gl_VertexID==3 ? 0 : gl_VertexID==1 ? 1 : gl_VertexID==2||gl_VertexID==4 ? 2 : 3;\n"
        "  vT = vec2(k==1||k==2 ? 1.0 : 0.0, k>=2 ? 0.0 : 1.0); gl_Position = uVP*uModel*vec4(uP[k],1.0); }";
    const char* fs = "#version 300 es\nprecision mediump float; in vec2 vT; uniform sampler2D uT; out vec4 o; void main(){ o = vec4(texture(uT,vT).rgb*0.8,1.0); }";
    s_photoProg = program(vs, fs);
    if (!s_photoProg) { LOG("MPVR_PHOTO_0900: photo shader failed"); return false; }
    u_pVP = glGetUniformLocation(s_photoProg, "uVP"); u_pModel = glGetUniformLocation(s_photoProg, "uModel");
    u_pCorner = glGetUniformLocation(s_photoProg, "uP"); u_pTex = glGetUniformLocation(s_photoProg, "uT");
    std::vector<unsigned char> rgb(kPhotoRawSize);
    uLongf len = kPhotoRawSize;
    const bool ok = uncompress(rgb.data(), &len, kPhotoZ, sizeof kPhotoZ) == Z_OK && len == kPhotoRawSize;
    GLint prevTex, prevAlign, prevPbo; glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevAlign); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &prevPbo);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(1, &s_photoTex); glBindTexture(GL_TEXTURE_2D, s_photoTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, kPhotoW, kPhotoH, 0, GL_RGB, GL_UNSIGNED_BYTE, ok ? rgb.data() : nullptr);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, prevAlign); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, prevPbo); glBindTexture(GL_TEXTURE_2D, prevTex);
    glGenVertexArrays(1, &s_photoVao);
    const float c[4][3] = {{-0.066f, 0.018f, -0.002f}, {0.066f, 0.018f, -0.002f}, {0.066f, 0.142f, -0.002f}, {-0.066f, 0.142f, -0.002f}};
    for (int k = 0; k < 4; k++) { float n[3] = {0, 0, -1}; memcpy(s_photoCorner[k], c[k], 12); tilt(s_photoCorner[k], n); }
    LOG("MPVR_PHOTO_0900: photo frame ready (%dx%d picture %s)", kPhotoW, kPhotoH, ok ? "decoded" : "NOT decoded");
    return true;
}
static void draw_photo(const float* vp, const float* model) {
    if (!photo_init()) return;
    GLint prevActive, prevTex, prevSampler; glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActive);
    glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_SAMPLER_BINDING, &prevSampler);
    glUseProgram(s_photoProg); glBindVertexArray(s_photoVao);
    glUniformMatrix4fv(u_pVP, 1, GL_FALSE, vp); glUniformMatrix4fv(u_pModel, 1, GL_FALSE, model);
    glUniform3fv(u_pCorner, 4, &s_photoCorner[0][0]);
    glBindSampler(0, 0); glBindTexture(GL_TEXTURE_2D, s_photoTex); glUniform1i(u_pTex, 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindSampler(0, prevSampler); glBindTexture(GL_TEXTURE_2D, prevTex); glActiveTexture(prevActive);
    glUseProgram(s_prog); glBindVertexArray(s_vao);
}
static void build() {
    auto solid = [](const float* c) { return [c](int) { return c; }; };
    // painkillers: amber pill bottle, cream label with a red stripe, white cap (9 cm)
    static const float amber[4] = {0.55f, 0.24f, 0.05f, 1}, label[4] = {0.82f, 0.78f, 0.66f, 1}, stripe[4] = {0.55f, 0.06f, 0.04f, 1}, cap[4] = {0.85f, 0.85f, 0.82f, 1};
    s_props[0].first = (int)(s_v.size() / 10);
    disk(16, 0.021f, 0.f, -1.f, amber);
    ring(16, 0.021f, 0.000f, 0.021f, 0.016f, solid(amber)); ring(16, 0.0212f, 0.016f, 0.0212f, 0.030f, solid(label));
    ring(16, 0.0212f, 0.030f, 0.0212f, 0.038f, solid(stripe)); ring(16, 0.0212f, 0.038f, 0.0212f, 0.058f, solid(label));
    ring(16, 0.021f, 0.058f, 0.021f, 0.068f, solid(amber)); ring(16, 0.023f, 0.068f, 0.023f, 0.090f, solid(cap)); disk(16, 0.023f, 0.090f, 1.f, cap);
    s_props[0].count = (int)(s_v.size() / 10) - s_props[0].first;
    // whiskey: square bottle (4 sides, turned 45 degrees so the faces are flat), black label, shoulder, neck and black cap (25 cm)
    static const float whisky[4] = {0.30f, 0.13f, 0.03f, 1}, wlabel[4] = {0.06f, 0.055f, 0.05f, 1}, wtext[4] = {0.75f, 0.72f, 0.62f, 1}, wcap[4] = {0.03f, 0.03f, 0.03f, 1};
    const float sq = 0.054f, ph = 0.7853982f;   // half the diagonal of a 7.6 cm square
    s_props[1].first = (int)(s_v.size() / 10);
    disk(4, sq, 0.f, -1.f, whisky, ph);
    ring(4, sq, 0.000f, sq, 0.050f, solid(whisky), ph); ring(4, sq * 1.004f, 0.050f, sq * 1.004f, 0.075f, solid(wlabel), ph);
    ring(4, sq * 1.004f, 0.075f, sq * 1.004f, 0.082f, solid(wtext), ph); ring(4, sq * 1.004f, 0.082f, sq * 1.004f, 0.120f, solid(wlabel), ph);
    ring(4, sq, 0.120f, sq, 0.160f, solid(whisky), ph);
    ring(12, 0.048f, 0.160f, 0.016f, 0.195f, solid(whisky)); ring(12, 0.013f, 0.195f, 0.013f, 0.228f, solid(whisky));
    ring(12, 0.015f, 0.228f, 0.015f, 0.250f, solid(wcap)); disk(12, 0.015f, 0.250f, 1.f, wcap);
    s_props[1].count = (int)(s_v.size() / 10) - s_props[1].first;
    // glass: old-fashioned crystal tumbler (8.5 cm) with a cut grid of square facets, a heavy base and a finger of whiskey
    static const float cutA[4] = {0.78f, 0.84f, 0.90f, 0.30f}, cutB[4] = {0.95f, 0.97f, 1.0f, 0.45f}, base[4] = {0.80f, 0.86f, 0.92f, 0.60f}, liquor[4] = {0.62f, 0.30f, 0.06f, 0.85f};
    s_props[2].first = (int)(s_v.size() / 10);
    disk(12, 0.034f, 0.f, -1.f, base);
    ring(12, 0.034f, 0.000f, 0.036f, 0.012f, solid(base));
    for (int row = 0; row < 4; row++) {   // the "cubes": alternating facets, row by row
        const float y0 = 0.012f + row * 0.018f, y1 = y0 + 0.018f;
        ring(12, 0.036f + row * 0.001f, y0, 0.036f + (row + 1) * 0.001f, y1, [row](int i) { return ((i + row) & 1) ? cutA : cutB; });
    }
    ring(12, 0.040f, 0.084f, 0.040f, 0.086f, solid(cutB));
    ring(12, 0.033f, 0.012f, 0.034f, 0.034f, solid(liquor)); disk(12, 0.034f, 0.034f, 1.f, liquor);
    s_props[2].count = (int)(s_v.size() / 10) - s_props[2].first;
    // MPVR_PHOTO_0900: a standing photo frame (dark wood, lighter border), 17 x 16 cm, leaning back 12 degrees. Local -z faces the room.
    static const float wood[4] = {0.20f, 0.11f, 0.055f, 1}, rim[4] = {0.36f, 0.23f, 0.10f, 1};
    s_props[3].first = (int)(s_v.size() / 10);
    auto box = [&](float x0, float x1, float y0, float y1, float z0, float z1, const float* c) {
        const float P[8][3] = {{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}};
        const int F[6][4] = {{0,3,2,1},{4,5,6,7},{0,1,5,4},{3,7,6,2},{0,4,7,3},{1,2,6,5}};
        const float N[6][3] = {{0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{-1,0,0},{1,0,0}};
        for (int f = 0; f < 6; f++) {
            const int* q = F[f];
            for (int t : {0, 1, 2, 0, 2, 3}) put(P[q[t]][0], P[q[t]][1], P[q[t]][2], N[f][0], N[f][1], N[f][2], c);
        }
    };
    box(-0.085f, 0.085f, 0.000f, 0.160f, 0.000f, 0.012f, wood);    // back board
    box(-0.085f, 0.085f, 0.000f, 0.016f, -0.006f, 0.000f, rim);    // border: bottom, top, left, right
    box(-0.085f, 0.085f, 0.144f, 0.160f, -0.006f, 0.000f, rim);
    box(-0.085f, -0.069f, 0.016f, 0.144f, -0.006f, 0.000f, rim);
    box(0.069f, 0.085f, 0.016f, 0.144f, -0.006f, 0.000f, rim);
    box(-0.010f, 0.010f, 0.000f, 0.090f, 0.012f, 0.060f, wood);    // stand behind
    s_props[3].count = (int)(s_v.size() / 10) - s_props[3].first;
    for (int i = s_props[3].first; i < s_props[3].first + s_props[3].count; i++) tilt(&s_v[(size_t)i * 10], &s_v[(size_t)i * 10 + 3]);
}
static bool init() {
    if (s_prog || s_failed) return s_prog != 0;
    s_prog = program(kVS, kFS);
    if (!s_prog) { s_failed = true; LOG("MPVR_PROPS_DEV56: shader failed, props disabled"); return false; }
    u_vp = glGetUniformLocation(s_prog, "uVP"); u_model = glGetUniformLocation(s_prog, "uModel");
    build();
    GLint prevVao, prevBuf; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevBuf);
    glGenVertexArrays(1, &s_vao); glBindVertexArray(s_vao);
    glGenBuffers(1, &s_vbo); glBindBuffer(GL_ARRAY_BUFFER, s_vbo); glBufferData(GL_ARRAY_BUFFER, s_v.size() * 4, s_v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 40, (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 40, (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 40, (void*)24);
    glBindVertexArray(prevVao); glBindBuffer(GL_ARRAY_BUFFER, prevBuf);
    LOG("MPVR_HOLD_0900: per-prop hand poses (upright, b298); MPVR_PROPS_DEV56: props ready (%zu vertices): painkillers and the photo frame on the TV, whiskey and glass on the coffee table", s_v.size() / 10);
    std::vector<float>().swap(s_v);
    return true;
}
// The rest pose of prop p: rotation R = Ry * Rx * Rz from the calibration, column-major model matrix.
static float s_lift1420[4]; static double s_liftT1420;   /* MPVR_PROP_ON_TABLE_DEV1420 */
static void rest(int p, float* model) {
    const float* rot = g_propRot[p];
    const float ax = rot[0] * 0.0174533f, ay = rot[1] * 0.0174533f, az = rot[2] * 0.0174533f;
    const float cx = cosf(ax), sx = sinf(ax), cy = cosf(ay), sy = sinf(ay), cz = cosf(az), sz = sinf(az);
    const float R[9] = {cy * cz + sy * sx * sz, cx * sz, -sy * cz + cy * sx * sz,
                        -cy * sz + sy * sx * cz, cx * cz, sy * sz + cy * sx * cz,
                        sy * cx, -sx, cy * cx};
    for (int c = 0; c < 3; c++) for (int k = 0; k < 3; k++) model[c * 4 + k] = R[c * 3 + k];
    model[3] = model[7] = model[11] = 0.f; model[15] = 1.f;
    for (int k = 0; k < 3; k++) model[12 + k] = s_props[p].rest[k] + (g_propPos[p][k] + s_propVisit[p][k]) * 0.01f;
    model[13] += s_lift1420[p];   /* MPVR_PROP_ON_TABLE_DEV1420 */
}
static bool in_hand(int p) { return s_held[0] == p || s_held[1] == p; }
/* MPVR_PROP_SEAT_DEV1431: the prop's grasp set by the other hand (tracking space, relative to the holding hand) */
static float s_pg1431[4][2][16], s_lastM1431[4][16], s_T01431[16]; static bool s_pgOk1431[4][2], s_pgLd1431, s_lastOk1431[4], s_gpo1431[2]; static int s_man1431 = -1, s_manP1431 = -1;
static void hand_m1431(const HostHand& hh, float* M) { const Quat q = {hh.quat[0], hh.quat[1], hh.quat[2], hh.quat[3]}; const float e[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}; for (int c = 0; c < 3; c++) { float v[3]; qrot(q, e[c], v); for (int k = 0; k < 3; k++) M[c * 4 + k] = v[k]; M[c * 4 + 3] = 0.f; } for (int k = 0; k < 3; k++) M[12 + k] = hh.pos[k]; M[15] = 1.f; }
static void mul1431(const float* A, const float* B, float* O) { float T[16]; for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) { float v = 0.f; for (int k = 0; k < 4; k++) v += A[k * 4 + r] * B[c * 4 + k]; T[c * 4 + r] = v; } memcpy(O, T, 64); }
static void inv1431(const float* M, float* O) { for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) O[c * 4 + r] = M[r * 4 + c]; for (int r = 0; r < 3; r++) O[12 + r] = -(O[r] * M[12] + O[4 + r] * M[13] + O[8 + r] * M[14]); O[3] = O[7] = O[11] = 0.f; O[15] = 1.f; }
static void pg_io1431(bool save) { char f[700]; snprintf(f, sizeof f, "%s/mpvr_propgrip1431.txt", ::g_root);
    if (!save) { s_pgLd1431 = true; if (FILE* fp = fopen(f, "r")) { int p, h; float v[16]; while (fscanf(fp, "%d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f", &p, &h, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, v + 9, v + 10, v + 11, v + 12, v + 13, v + 14, v + 15) == 18) if (p >= 0 && p < 4 && h >= 0 && h < 2) { memcpy(s_pg1431[p][h], v, 64); s_pgOk1431[p][h] = true; } fclose(fp); } return; }
    if (FILE* fp = fopen(f, "w")) { for (int p = 0; p < 4; p++) for (int h = 0; h < 2; h++) if (s_pgOk1431[p][h]) { fprintf(fp, "%d %d", p, h); for (int k = 0; k < 16; k++) fprintf(fp, " %.5f", s_pg1431[p][h][k]); fprintf(fp, "\n"); } fclose(fp); } }
static void pg_set1431(int p, int h, const float* R) { memcpy(s_pg1431[p][h], R, 64); s_pgOk1431[p][h] = true; float* Mi = s_pg1431[p][1 - h]; const float sg[3] = {-1.f, 1.f, 1.f};
    for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) Mi[c * 4 + r] = sg[r] * sg[c] * R[c * 4 + r]; for (int r = 0; r < 3; r++) Mi[12 + r] = sg[r] * R[12 + r]; Mi[3] = Mi[7] = Mi[11] = 0.f; Mi[15] = 1.f; s_pgOk1431[p][1 - h] = true; pg_io1431(true); }
// Once per frame (eye 0), with the main menu up and the house shown.
static void update(const HostStereoFrame& sf, bool inputAllowed) {
    flashback_play::update();   // MPVR_FLASHBACK_PLAY_DEV60
    if (now_s() - s_liftT1420 > 0.5) { s_liftT1420 = now_s();   /* MPVR_PROP_ON_TABLE_DEV1420: the whiskey and the glass (homes on the old coffee table) onto the weapon table's top */
        for (int p = 1; p <= 2; p++) { float q[3]; for (int k = 0; k < 3; k++) q[k] = s_props[p].rest[k] + (g_propPos[p][k] + s_propVisit[p][k]) * 0.01f; const float t = ::armory_table_top1420(q[0], q[2], q[1]);
            const float l = t > q[1] + 0.02f && t < q[1] + 1.2f ? t - q[1] : 0.f; if (fabsf(l - s_lift1420[p]) > 0.001f) { s_lift1420[p] = l; LOG("MPVR_PROP_ON_TABLE_DEV1420: %s at %.2f %.2f %.2f: %s", s_props[p].name, q[0], q[1], q[2], l > 0.f ? "under the weapon table's top: lies on it" : "free"); if (l > 0.f) LOG("MPVR_PROP_ON_TABLE_DEV1420: raised %.2f m", l); } } }
    if (::g_fedOn > 0.5f) for (int o = 0; o < 2; o++) {   /* MPVR_PROP_SEAT_DEV1431: FINGER CALIBRATION: the other hand turns the held prop into place */
        const bool g = sf.hand[o].valid && grip_held(o), ge = g && !s_gpo1431[o]; s_gpo1431[o] = g; const int h = 1 - o, p = s_held[h];
        if (s_man1431 < 0 && ge && p >= 0 && s_held[o] < 0 && s_lastOk1431[p] && sf.hand[h].valid) { float d2 = 0.f; for (int k = 0; k < 3; k++) d2 += (s_lastM1431[p][12 + k] - sf.hand[o].pos[k]) * (s_lastM1431[p][12 + k] - sf.hand[o].pos[k]);
            if (d2 < 0.16f * 0.16f) { float Ho[16], Oi[16]; hand_m1431(sf.hand[o], Ho); inv1431(Ho, Oi); mul1431(Oi, s_lastM1431[p], s_T01431); s_man1431 = o; s_manP1431 = p; float* c = ::g_itemGrip[35 + p]; for (int k = 0; k < 6; k++) c[k] = 0.f; host_haptic(30); LOG("MPVR_PROP_SEAT_DEV1431: hand %d holds %s in hand %d to turn it into place", o, s_props[p].name, h); } }
        if (s_man1431 == o) { if (s_held[h] != s_manP1431 || !sf.hand[h].valid) s_man1431 = -1;
            else if (!g) { float Ho[16], M[16], H[16], Hi[16], R[16]; hand_m1431(sf.hand[o], Ho); mul1431(Ho, s_T01431, M); hand_m1431(sf.hand[h], H); inv1431(H, Hi); mul1431(Hi, M, R); if (!s_pgLd1431) pg_io1431(false); pg_set1431(s_manP1431, h, R); ::itemgrip_io(true); s_man1431 = -1; host_haptic(90);
                LOG("MPVR_PROP_SEAT_DEV1431: %s seated in hand %d: its grasp saved (%.0f mm from the hand), the other hand mirrored", s_props[s_manP1431].name, h, sqrtf(R[12] * R[12] + R[13] * R[13] + R[14] * R[14]) * 1000.f); } } }
    for (int h = 0; h < 2; h++) {
        const bool g = grip_held(h);
        if (s_held[h] >= 0 && !g) {   // DEV446: it stays where it is let go (on what is under it), saved
            const int p = s_held[h]; const HostHand& hh = sf.hand[h];
            if (hh.valid && !::armory_lay_mode1392()) LOG("MPVR_PROPS_FIXED_DEV1431: %s let go: back on its own place (only PLACING moves it)", s_props[p].name);
            if (hh.valid && ::armory_lay_mode1392()) {
                static const float kHold[4][2] = {{0.f, 0.f}, {0.f, 0.f}, {0.f, 0.f}, {0.f, 180.f}}, kGrab[4][3] = {{0.f, 0.045f, 0.f}, {0.f, 0.085f, 0.f}, {0.f, 0.042f, 0.f}, {0.f, 0.012f, 0.f}};   // as drawn in the hand
                const Quat q = {hh.quat[0], hh.quat[1], hh.quat[2], hh.quat[3]}; const float a = kHold[p][0] * 0.0174533f, b = kHold[p][1] * 0.0174533f, ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b);
                const float ex[3] = {cb, sa * sb, -ca * sb}, ey[3] = {0.f, ca, sa}, ez[3] = {sb, -sa * cb, ca * cb}; float X[3], Y[3], Z[3]; qrot(q, ex, X); qrot(q, ey, Y); qrot(q, ez, Z);
                float o[3], os[3]; for (int k = 0; k < 3; k++) o[k] = hh.pos[k] - X[k] * kGrab[p][0] - Y[k] * kGrab[p][1] - Z[k] * kGrab[p][2];
                cinemenu_rig::to_scene(o, os); const float r = house_rest_y(os[0], os[2], os[1]); if (r > -1e8f && r > os[1] - 2.f) os[1] = r;
                if (g_arFixed > 0.5f) { for (int k = 0; k < 3; k++) s_propVisit[p][k] = (os[k] - s_props[p].rest[k]) * 100.f - g_propPos[p][k]; } else { for (int k = 0; k < 3; k++) { s_propVisit[p][k] = 0.f; g_propPos[p][k] = fmaxf(-6000.f, fminf(6000.f, (os[k] - s_props[p].rest[k]) * 100.f)); }
                options_save_now(); LOG("MPVR_PROPS_DEV446: %s put at %.2f %.2f %.2f (saved)", s_props[p].name, os[0], os[1], os[2]); }
            }
            s_held[h] = -1;
        }
        if (inputAllowed && sf.hand[h].valid && s_held[h] < 0 && g && !s_gripPrev[h] && s_man1431 != h && !::mpvr_hand_other_holds(h, 3, "prop")) {   /* DEV1108 */   // a new grip near a prop takes it
            float hp[3]; cinemenu_rig::to_scene(sf.hand[h].pos, hp);
            int best = -1; float bestD = 1e9f;
            for (int p = 0; p < 4; p++) {
                if (in_hand(p)) continue;
                float m[16]; rest(p, m);
                float c[3];
                for (int k = 0; k < 3; k++) c[k] = m[12 + k] + m[k] * s_props[p].grab[0] + m[4 + k] * s_props[p].grab[1] + m[8 + k] * s_props[p].grab[2];
                const float d = (hp[0] - c[0]) * (hp[0] - c[0]) + (hp[1] - c[1]) * (hp[1] - c[1]) + (hp[2] - c[2]) * (hp[2] - c[2]);
                if (d < s_props[p].radius * s_props[p].radius && d < bestD) { bestD = d; best = p; }
            }
            if (best >= 0) {
                s_held[h] = best; host_haptic(15);
                LOG("MPVR_PROPS_DEV56: %s taken by the %s hand", s_props[best].name, h ? "right" : "left");
                { if (::armory_lay_mode1392()) LOG("MPVR_PLACE_ALL_DEV1392: %s taken while PLACING: no memory, put it where it belongs", s_props[best].name); else flashback_play::start(best, sf); }   /* MPVR_PLACE_ALL_DEV1392 */   // MPVR_FLASHBACK_PLAY_DEV60: its scene (nothing while one runs or without a file)
            }
        }
        s_gripPrev[h] = g;
    }
}
static void draw_prop(const HostStereoFrame& sf, int eye, const float* vpScene, int p) {
    float model[16];
    int h = s_held[0] == p ? 0 : s_held[1] == p ? 1 : -1;
    if (h >= 0 && sf.hand[h].valid) {   // in the hand: tracking space, MPVR_HOLD_0900: each prop's own pose relative to the grip
        // Grip frame: -z runs through the fist (little finger -> thumb), +y up from it, +x across it. Pose = Rx(pitch) * Ry(yaw)
        // of the prop's axes in that frame; grab = the point of the prop (prop coordinates) that sits in the palm.
        //   painkillers: upright along the fist, held at mid height (as before)
        //   whiskey: along the fist, held round the body (label) instead of the shoulder
        //   glass: upright (halfway between the fist axis and grip up), held at mid height
        //   photo: upright, picture turned to the player, held by the bottom edge of the frame
        static const float kHold[4][2] = {{0.f, 0.f}, {0.f, 0.f}, {0.f, 0.f}, {0.f, 180.f}};   // MPVR_HOLD_0900 b298: upright in the fist
        static const float kGrab[4][3] = {{0.f, 0.045f, 0.f}, {0.f, 0.085f, 0.f}, {0.f, 0.042f, 0.f}, {0.f, 0.012f, 0.f}};
        const HostHand& hh = sf.hand[h];
        const Quat q = {hh.quat[0], hh.quat[1], hh.quat[2], hh.quat[3]};
        const float a = kHold[p][0] * 0.0174533f, b = kHold[p][1] * 0.0174533f;
        const float ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b);
        // columns of Rx(a) * Ry(b): the prop's x, y, z axes in the grip frame
        const float ex[3] = {cb, sa * sb, -ca * sb}, ey[3] = {0.f, ca, sa}, ez[3] = {sb, -sa * cb, ca * cb};
        float X[3], Y[3], Z[3]; qrot(q, ex, X); qrot(q, ey, Y); qrot(q, ez, Z);
        const float* g = kGrab[p];
        for (int k = 0; k < 3; k++) { model[k] = X[k]; model[4 + k] = Y[k]; model[8 + k] = Z[k]; model[12 + k] = hh.pos[k] - X[k] * g[0] - Y[k] * g[1] - Z[k] * g[2]; }
        model[3] = model[7] = model[11] = 0.f; model[15] = 1.f;
        { if (!s_pgLd1431) pg_io1431(false); if (s_pgOk1431[p][h]) { float H[16]; hand_m1431(hh, H); mul1431(H, s_pg1431[p][h], model); } }   /* MPVR_PROP_SEAT_DEV1431: its seated grasp */
        { const float e0[3] = {1, 0, 0}, e1[3] = {0, 1, 0}, e2[3] = {0, 0, 1}; float HX[3], HY[3], HZ[3]; qrot(q, e0, HX); qrot(q, e1, HY); qrot(q, e2, HZ);   // DEV554: moved in the palm (its item grip)
          float A[3][3] = {{model[0], model[1], model[2]}, {model[4], model[5], model[6]}, {model[8], model[9], model[10]}}; ::itemgrip_xform(35 + p, h, hh.pos, HX, HY, HZ, 1.f, model + 12, A); for (int c = 0; c < 3; c++) for (int k = 0; k < 3; k++) model[c * 4 + k] = A[c][k]; }
        if (s_man1431 >= 0 && s_manP1431 == p && sf.hand[s_man1431].valid) { float Ho[16]; hand_m1431(sf.hand[s_man1431], Ho); mul1431(Ho, s_T01431, model); }   /* MPVR_PROP_SEAT_DEV1431: turned by the other hand */
        memcpy(s_lastM1431[p], model, 64); s_lastOk1431[p] = true;
        float ev[16]; cinemenu_scene::eye_matrix(sf.eye[eye], ev);
        glUniformMatrix4fv(u_vp, 1, GL_FALSE, ev);
    } else {
        rest(p, model);
        glUniformMatrix4fv(u_vp, 1, GL_FALSE, vpScene);
    }
    glUniformMatrix4fv(u_model, 1, GL_FALSE, model);
    { float vpHd[16]; const bool inHand = h >= 0 && sf.hand[h].valid; if (inHand) cinemenu_scene::eye_matrix(sf.eye[eye], vpHd); else memcpy(vpHd, vpScene, 64); if (!(p == 0 && ::armory_pain_prop(model, vpHd, inHand ? h : -1, inHand ? &sf.hand[h] : nullptr))) glDrawArrays(GL_TRIANGLES, s_props[p].first, s_props[p].count); }   // DEV627
    if (p == 3) {   // MPVR_PHOTO_0900: the picture, with the same matrices
        float vpNow[16]; if (h >= 0 && sf.hand[h].valid) cinemenu_scene::eye_matrix(sf.eye[eye], vpNow); else memcpy(vpNow, vpScene, 64);
        draw_photo(vpNow, model);
    }
}
// MPVR_PAINKILLER_0900: the bottle in play (tracking space), drawn right after the VR hands with the scene's depth mapping of vr_hands.h:
// clip = (x / tanX, y / tanY, -depthA * z + depthB, -z) in the eye frame, so walls and hands hide it as they hide the hands.
static void draw_bottle(const HostStereoEye& e, const float* model, float depthA, float depthB) {
    if (model && !init()) return;
    const Quat q = {e.quat[0], e.quat[1], e.quat[2], e.quat[3]};
    float r[3][3];
    for (int a = 0; a < 3; a++) { const float ax[3] = {a == 0 ? 1.f : 0.f, a == 1 ? 1.f : 0.f, a == 2 ? 1.f : 0.f}; qrot(q, ax, r[a]); }   // the eye's axes
    float view[16] = {0};   // column-major: rows of the view rotation are the eye axes
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) view[j * 4 + i] = r[i][j];
    for (int i = 0; i < 3; i++) view[12 + i] = -(r[i][0] * e.pos[0] + r[i][1] * e.pos[1] + r[i][2] * e.pos[2]);
    view[15] = 1.f;
    float proj[16] = {0};
    proj[0] = 1.f / e.tanX; proj[5] = 1.f / e.tanY; proj[10] = -depthA; proj[11] = -1.f; proj[14] = depthB;
    float vp[16];
    for (int c = 0; c < 4; c++) for (int rr = 0; rr < 4; rr++) { float s = 0.f; for (int k = 0; k < 4; k++) s += proj[k * 4 + rr] * view[c * 4 + k]; vp[c * 4 + rr] = s; }
    if (!model) { ::armory_free_pass1606(vp); return; }   /* MPVR_FREE_PASS_DEV1606 */
    { HostHand phh{}; const int ph = ::holster_pk_hand(&phh); ::g_amBeltDraw = ph < 0; const bool drawn = ::armory_pain_prop(model, vp, ph, ph >= 0 ? &phh : nullptr); ::g_amBeltDraw = false; if (drawn) return; }   // DEV627
    GLint prevProg = 0, prevVao = 0; glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    const GLboolean cull = glIsEnabled(GL_CULL_FACE); glDisable(GL_CULL_FACE);
    const GLboolean blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST); GLboolean dmask; glGetBooleanv(GL_DEPTH_WRITEMASK, &dmask); GLint dfunc; glGetIntegerv(GL_DEPTH_FUNC, &dfunc);   // DEV327
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDepthFunc(GL_LEQUAL);   // MPVR_PK_SOLID_DEV327: always opaque, not the hands' glass state
    glUseProgram(s_prog); glBindVertexArray(s_vao);
    glUniformMatrix4fv(u_vp, 1, GL_FALSE, vp); glUniformMatrix4fv(u_model, 1, GL_FALSE, model);
    glDrawArrays(GL_TRIANGLES, s_props[0].first, s_props[0].count);
    glBindVertexArray(prevVao); glUseProgram(prevProg); if (cull) glEnable(GL_CULL_FACE);
    if (blend) glEnable(GL_BLEND); if (!depth) glDisable(GL_DEPTH_TEST); glDepthMask(dmask); glDepthFunc(dfunc);
}
static void draw_glass(const HostStereoFrame& sf, int eye, const float* vpScene) {   /* MPVR_GLASS_LAST_DEV1420: after the armory: the see-through glass over the table and the weapons */
    if (!init()) return; static bool lg; if (!lg) { lg = true; LOG("MPVR_GLASS_LAST_DEV1420: the crystal glass drawn after the armory (the weapon table)"); }
    GLint prevProg, prevVao; glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao); const GLboolean cull = glIsEnabled(GL_CULL_FACE), blend = glIsEnabled(GL_BLEND), dep = glIsEnabled(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    glUseProgram(s_prog); glBindVertexArray(s_vao);
    for (int p = 0; p < 4; p++) if (s_props[p].glass) draw_prop(sf, eye, vpScene, p);
    glDepthMask(GL_TRUE); (blend ? glEnable : glDisable)(GL_BLEND); (cull ? glEnable : glDisable)(GL_CULL_FACE); (dep ? glEnable : glDisable)(GL_DEPTH_TEST);
    glBindVertexArray(prevVao); glUseProgram(prevProg); }
static void draw(const HostStereoFrame& sf, int eye, const float* vpScene) {
    flashback_play::draw(sf, eye);   // MPVR_FLASHBACK_PLAY_DEV60: dark room and the scene, under the props and hands
    if (!init()) return;
    GLint prevProg, prevVao; glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    const GLboolean cull = glIsEnabled(GL_CULL_FACE), blend = glIsEnabled(GL_BLEND);
    glDisable(GL_CULL_FACE); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glUseProgram(s_prog); glBindVertexArray(s_vao);
    for (int p = 0; p < 4; p++) if (!s_props[p].glass) draw_prop(sf, eye, vpScene, p);
    /* MPVR_GLASS_LAST_DEV1420: the crystal glass: draw_glass() after the armory (the weapon table drawn after it painted over it) */
    (blend ? glEnable : glDisable)(GL_BLEND); (cull ? glEnable : glDisable)(GL_CULL_FACE);
    glBindVertexArray(prevVao); glUseProgram(prevProg);
}
}

void props_home1223() { for (int p = 0; p < 4; p++) for (int k = 0; k < 3; k++) g_propPos[p][k] += s_propVisit[p][k]; memset(s_propVisit, 0, sizeof s_propVisit); g_arFixed = 1.f; options_save_now(); LOG("MPVR_PLACES_DEV1223: the props' places saved (HOUSE ITEMS FIXED on: RESET returns them)"); }   /* DEV1223 */

void props_drop_all1431() { painkillers::s_held[0] = painkillers::s_held[1] = -1; painkillers::s_man1431 = -1; memset(s_propVisit, 0, sizeof s_propVisit); }   /* MPVR_FACTORY_ALL_DEV1431 */
