void mission_reload_slot(int);   /* MPVR_BOOK_LSR_1296 */
float g_bookBoardM1427[16]; bool g_bookBoardOn1427 = false;   /* MPVR_BOOK_SETTINGS_DEV1427: the settings board above the open book (scene) */
bool mpvr_hand_other_holds(int h, int except, const char* who);   /* DEV1122 (armory.h) */
const char* mpvr_mode_sfx943();   /* DEV943: "_classic" in CLASSIC */
// MPVR_BOOKS_DEV246: three books on the coffee table of Max's house (the VR main menu, env 0): Part I, Part II, Part III. Grip near one takes it in that hand: it opens
// (the cover swings on its spine) and turns to face the reader; the other hand points (its ray) at the spread: the chapters of that part, from the game's own mission list
// (mission_catalog.h), PREV / NEXT, a chapter in the list, START CHAPTER (the existing mission start: mission_dev::request_start). Letting go puts the book back, closed.
// The left page has a 2D screen that plays the recording of the chapter's firefight (chapvid.h, DEV256), or says why there is none. Unlocking: the first chapter of each part, and every
// chapter marked in <root>/mpvr_chapters.txt (one mission id per line); the DEV package has every chapter open. Nothing of the menu, the hands or the props is touched:
// one new header, drawn and updated from cinemenu_draw_actors.
#pragma once
int next1339(); bool next1339_go(const char* who); void next1339_set(int m);   /* MPVR_NEXT_CHAPTER_1339 */
#include <GLES3/gl3.h>
const char* lamp_fs1193(const char* fs); GLuint lamp_reg1193(GLuint p);   /* MPVR_HOUSE_LAMP_1193 (lamp1193.h) */
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include "mission_catalog.h"
#include "books_leather.h"   // DEV266
#include "books_cover1424.h"   /* MPVR_BOOK_COVER_DEV1424 */
#include <cstdio>
#include <algorithm>   // DEV300
#include <zlib.h>

int gun_enc_book(int chapter, int* out, int max);   // DEV766
int gun_enc_list(int chapter, int* out, int max);   // gun.cpp (encounters.h): the marked firefights of a chapter

// DEV266 BOOK PLACEMENT EDITOR: the place of each book in the house scene (x y z in metres = the spine centre of the closed book, yaw pitch roll in degrees, scale). Rows of the DEV menu edit them
// live; SAVE POSITION writes <root>/mpvr_books.txt (BOOK_1..3); a book let go in DEVELOPER PLACEMENT MODE keeps where it was let go.
float g_bookPlace = 0.f;
float g_bookPose[3][7] = {{-0.17f, -1.28f, -1.85f, 0.f, 0.f, 0.f, 1.f}, {0.07f, -1.28f, -1.85f, 0.f, 0.f, 0.f, 1.f}, {0.31f, -1.28f, -1.85f, 0.f, 0.f, 0.f, 1.f}};

float house_rest_y(float x, float z, float bottom);   // DEV438 (armory.h)
float armory_table_top1420(float x, float z, float y); bool armory_put_frozen1420(); void books_home1223(int what);   /* MPVR_BOOK_HOME_DEV1422 */   /* MPVR_PROP_ON_TABLE_DEV1420 MPVR_BOOK_FREEZE_DEV1420 (armory.h) */
void itemgrip_xform(int type, int h, const float* O, const float* HX, const float* HY, const float* HZ, float scale, float* P, float (*A)[3]);   // armory.h (DEV554)
extern float g_itemGrip[110][6]; void itemgrip_io(bool save); extern float g_fedOn;   /* DEV1163 */
extern float g_secretOpen; extern bool g_roscoeMode, g_roscoeArmed;   /* DEV1008, DEV1020 */
bool g_tvVideo1338 = false;   /* MPVR_TV_1338: the television plays the video */
namespace menu_books {
static const float kHalfW = 0.16f, kHalfH = 0.115f, kThick = 0.028f, kHinge = 0.014f, kPageY = 0.0204f;
static const float kDefault[3][7] = {{-0.17f, -1.28f, -1.85f, 0.f, 0.f, 0.f, 1.f}, {0.07f, -1.28f, -1.85f, 0.f, 0.f, 0.f, 1.f}, {0.31f, -1.28f, -1.85f, 0.f, 0.f, 0.f, 1.f}};
static const float kTint[3][3] = {{1.20f, 0.85f, 0.70f}, {0.62f, 0.95f, 0.66f}, {0.62f, 0.72f, 1.10f}};   // the leather of Part I / II / III (no inscriptions)
static float s_saved[3][7];
struct Undo { int b; float p[7]; };
static std::vector<Undo> s_undo;
static const int kTexW = 768, kTexH = 552;
struct Book { std::vector<int> ch; int page = 0; float open = 0.f; };
static Book s_b[3];
static int s_held[2] = {-1, -1};
static bool s_gripPrev[2] = {true, true}, s_trigPrev[2] = {true, true}; static bool s_closed1421[3], s_tp1421[2] = {true, true};   /* MPVR_BOOK_TRIGGER_DEV1421 */
static GLuint s_prog, s_vao, s_vbo, s_tprog, s_tvao, s_tvbo, s_spread, s_leather;
static GLint u_vp, u_m, u_tvp, u_tm, u_tt, u_tint, u_lt;
static bool s_failed, s_ready, s_dirty = true;
static int s_range[3][2][2];   // [book][0 right part / 1 left part] first, count
static int s_hover = -1, s_hoverBook = -1;
static std::vector<std::string> s_done;
static double s_t;
struct Vid { int state = 0; std::string path; int n = 0; int idx[3] = {0, 0, 0}; bool has[3] = {false, false, false}; std::string paths[3]; };   // DEV300: up to three firefights   // 0 no firefight marked, 1 marked but not recorded, 2 recorded (path)
static Vid s_vid;
static int s_vidSel, s_vidSelChapter = -1;   // DEV300: the shown firefight of the chapter
static int s_vidBook = -1;
static int s_part;   // DEV436: the one book's page: Part I / II / III
static int cb(int b) { return b == 0 ? s_part : b; }
static bool s_fall; static float s_vy; static double s_fallT; static bool s_frz1420; static double s_tblT1420;   /* MPVR_BOOK_FREEZE_DEV1420 */   // DEV438: the book falling after it was let go
static bool s_replay, s_delNow;
static double s_delArm = -1.0;   // DEV263: the first click on DELETE VIDEO arms it for 4 s, the second deletes
static int s_vidChapter = -1;
static Vid vid_for(int chapter) {   // DEV300: the chapter's first three marked firefights (by number) and the one chosen
    Vid v; int ids[16]; int n = gun_enc_book(chapter, ids, 16);   /* DEV766 */
    if (n > 3) n = 3; v.n = n;
    time_t best = 0; int newest = -1;
    for (int i = 0; i < n; i++) {
        v.idx[i] = ids[i]; v.paths[i] = chapvid::file_for(kMissions[chapter].id, ids[i]); v.has[i] = chapvid::file_ok(v.paths[i]);
        struct stat st; if (v.has[i] && stat(v.paths[i].c_str(), &st) == 0 && (newest < 0 || st.st_mtime > best)) { best = st.st_mtime; newest = i; }
    }
    if (s_vidSelChapter != chapter) { s_vidSelChapter = chapter; s_vidSel = newest >= 0 ? newest : 0; }   // a new page: the newest video first
    if (s_vidSel >= n) s_vidSel = 0;
    v.state = n == 0 ? 0 : v.has[s_vidSel] ? 2 : 1; if (v.state == 2) v.path = v.paths[s_vidSel];
    return v;
}

static const char* kVS = R"(#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC;
uniform mat4 uVP, uM; out vec2 vT; out float vL;
void main(){ vec3 n=normalize(mat3(uM)*aN); vL=0.45+0.75*max(dot(n,normalize(vec3(0.35,0.8,-0.45))),0.0);
  vT=aC.xy; gl_Position=uVP*uM*vec4(aP,1.0); })";
static const char* kFS = R"(#version 300 es
precision mediump float; in vec2 vT; in float vL; uniform sampler2D uT; uniform vec3 uTint; out vec4 o; void main(){ o=vec4(texture(uT,vT).rgb*uTint*vL,1.0); })";
static const char* kTVS = R"(#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec2 aT; uniform mat4 uVP, uM; out vec2 vT;
void main(){ vT=aT; gl_Position=uVP*uM*vec4(aP,1.0); })";
static const char* kTFS = R"(#version 300 es
precision mediump float; in vec2 vT; uniform sampler2D uT; out vec4 o; void main(){ o=vec4(texture(uT,vT).rgb,1.0); })";

static GLuint mkprog(const char* vs, const char* fs) { fs = ::lamp_fs1193(fs);   /* MPVR_HOUSE_LAMP_1193 */
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
    GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { glDeleteProgram(p); return 0; }
    return ::lamp_reg1193(p);
}
static std::vector<float> s_v, s_q; static GLuint s_cover1424;   /* MPVR_BOOK_COVER_DEV1424 */
static void put(float x, float y, float z, float nx, float ny, float nz, const float* c) { const float a[9] = {x, y, z, nx, ny, nz, c[0], c[1], c[2]}; s_v.insert(s_v.end(), a, a + 9); }
static void box(float x0, float x1, float y0, float y1, float z0, float z1, const float* c) {
    const float P[8][3] = {{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}};
    const int F[6][4] = {{0,3,2,1},{4,5,6,7},{0,1,5,4},{3,7,6,2},{0,4,7,3},{1,2,6,5}};
    const float N[6][3] = {{0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{-1,0,0},{1,0,0}};
    for (int f = 0; f < 6; f++) for (int t : {0, 1, 2, 0, 2, 3}) put(P[F[f][t]][0], P[F[f][t]][1], P[F[f][t]][2], N[f][0], N[f][1], N[f][2], c);
}
static void quad(float x0, float x1, float y, float z0, float z1, float u0, float u1) {   // faces +y, v from the top (z0) down
    const float a[6][5] = {{x0,y,z0,u0,0},{x1,y,z0,u1,0},{x1,y,z1,u1,1},{x0,y,z0,u0,0},{x1,y,z1,u1,1},{x0,y,z1,u0,1}};
    for (auto& v : a) s_q.insert(s_q.end(), v, v + 5);
}
// ---- DEV266: textured leather boxes, rotations, poses and their file ----
static void norm3x(float* v) { const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (l > 1e-6f) for (int k = 0; k < 3; k++) v[k] /= l; }
static void lbox(float x0, float x1, float y0, float y1, float z0, float z1, const int* cell) {   // a box whose faces show a cell of the leather atlas (planar, each face over the whole cell)
    const float P[8][3] = {{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}};
    const int F[6][4] = {{0,3,2,1},{4,5,6,7},{0,1,5,4},{3,7,6,2},{0,4,7,3},{1,2,6,5}};
    const float N[6][3] = {{0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{-1,0,0},{1,0,0}};
    const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
    for (int f = 0; f < 6; f++) {
        const int ua = f < 4 ? 0 : 1, va = f < 2 ? 1 : 2;   // face axes: z-faces (x,y), y-faces (x,z), x-faces (y,z)
        for (int t : {0, 1, 2, 0, 2, 3}) {
            const float* p = P[F[f][t]]; const float fu = (p[ua] - lo[ua]) / (hi[ua] - lo[ua]), fv = (p[va] - lo[va]) / (hi[va] - lo[va]);
            const float uv[3] = {(cell[0] + 0.5f + fu * (cell[2] - 1)) / kLeatherW, (cell[1] + 0.5f + fv * (cell[3] - 1)) / kLeatherH, 0.f};
            put(p[0], p[1], p[2], N[f][0], N[f][1], N[f][2], uv);
        }
    }
}
static void roty3(float a, float* R) { const float c = cosf(a), s = sinf(a); const float v[9] = {c, 0, s, 0, 1, 0, -s, 0, c}; memcpy(R, v, 36); }
static void mul3(const float* A, const float* B, float* O) { float t[9]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) t[i * 3 + j] = A[i * 3] * B[j] + A[i * 3 + 1] * B[3 + j] + A[i * 3 + 2] * B[6 + j]; memcpy(O, t, 36); }
static void mulT3(const float* A, const float* B, float* O) { float t[9]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) t[i * 3 + j] = A[i] * B[j] + A[3 + i] * B[3 + j] + A[6 + i] * B[6 + j]; memcpy(O, t, 36); }   // A^T * B
static void mv3(const float* A, const float* v, float* o) { for (int i = 0; i < 3; i++) o[i] = A[i * 3] * v[0] + A[i * 3 + 1] * v[1] + A[i * 3 + 2] * v[2]; }
static void mvT3(const float* A, const float* v, float* o) { for (int i = 0; i < 3; i++) o[i] = A[i] * v[0] + A[3 + i] * v[1] + A[6 + i] * v[2]; }
static void quat_R(const float* q, float* R) {   // (x, y, z, w) -> row-major 3x3
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float v[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)};
    memcpy(R, v, 36);
}
static void orth3(float* R) {   // Gram-Schmidt on the columns X, Y (Z from the cross product)
    float X[3] = {R[0], R[3], R[6]}, Y[3] = {R[1], R[4], R[7]}, Z[3];
    norm3x(X); const float d = X[0] * Y[0] + X[1] * Y[1] + X[2] * Y[2]; for (int k = 0; k < 3; k++) Y[k] -= d * X[k]; norm3x(Y);
    Z[0] = X[1] * Y[2] - X[2] * Y[1]; Z[1] = X[2] * Y[0] - X[0] * Y[2]; Z[2] = X[0] * Y[1] - X[1] * Y[0];
    for (int k = 0; k < 3; k++) { R[k * 3] = X[k]; R[k * 3 + 1] = Y[k]; R[k * 3 + 2] = Z[k]; }
}
static void euler_R(float yawDeg, float pitchDeg, float rollDeg, float* R) {   // R = Ry(yaw) * Rx(pitch) * Rz(roll)
    const float a = yawDeg * 0.0174533f, b = pitchDeg * 0.0174533f, c = rollDeg * 0.0174533f, ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b), cc = cosf(c), sc = sinf(c);
    const float v[9] = {ca * cc + sa * sb * sc, -ca * sc + sa * sb * cc, sa * cb, cb * sc, cb * cc, -sb, -sa * cc + ca * sb * sc, sa * sc + ca * sb * cc, ca * cb};
    memcpy(R, v, 36);
}
static void R_euler(const float* R, float* e) {
    const float sb = fmaxf(-1.f, fminf(1.f, -R[5]));
    e[1] = asinf(sb) * 57.29578f; e[0] = atan2f(R[2], R[8]) * 57.29578f; e[2] = atan2f(R[3], R[4]) * 57.29578f;
}
static void scene_to_track(const float* Rs, const float* ps, float* Rt, float* pt) {
    const cinemenu_rig::Rig& r = cinemenu_rig::r; float Ry[9]; roty3(r.theta, Ry); mul3(Ry, Rs, Rt);
    const float d[3] = {ps[0] - r.P[0], ps[1] - r.P[1], ps[2] - r.P[2]}; float o[3]; mv3(Ry, d, o); for (int k = 0; k < 3; k++) pt[k] = r.A[k] + o[k];
}
static void track_to_scene(const float* Rt, const float* pt, float* Rs, float* ps) {
    const cinemenu_rig::Rig& r = cinemenu_rig::r; float Ry[9]; roty3(-r.theta, Ry); mul3(Ry, Rt, Rs);
    const float d[3] = {pt[0] - r.A[0], pt[1] - r.A[1], pt[2] - r.A[2]}; float o[3]; mv3(Ry, d, o); for (int k = 0; k < 3; k++) ps[k] = o[k] + r.P[k];
}
static void to_m4(const float* R, const float* p, float sc, float* m) { for (int c = 0; c < 3; c++) for (int rr = 0; rr < 3; rr++) m[c * 4 + rr] = R[rr * 3 + c] * sc; m[3] = m[7] = m[11] = 0.f; m[12] = p[0]; m[13] = p[1]; m[14] = p[2]; m[15] = 1.f; }
static bool pose_ok(const float* p) { for (int k = 0; k < 7; k++) if (!std::isfinite(p[k])) return false; return fabsf(p[0]) < 30.f && fabsf(p[1]) < 30.f && fabsf(p[2]) < 30.f && p[6] > 0.2f && p[6] < 5.f; }
static void poses_path(char* b, size_t n, const char* sfx) { snprintf(b, n, "%s/mpvr_books.txt%s", g_root, sfx); }
static void save_poses() {   // atomic: .tmp, then the old file becomes .bak
    char p[600], t[610], bk[610]; poses_path(p, sizeof p, ""); poses_path(t, sizeof t, ".tmp"); poses_path(bk, sizeof bk, ".bak");
    FILE* f = fopen(t, "w"); if (!f) { LOG("MPVR_BOOKS_DEV266: cannot write %s", t); return; }
    fprintf(f, "MPVR_BOOKS 1\n");
    for (int b = 0; b < 3; b++) { fprintf(f, "BOOK_%d", b + 1); for (int k = 0; k < 7; k++) fprintf(f, " %.4f", g_bookPose[b][k]); fprintf(f, "\n"); }
    fflush(f); fclose(f); rename(p, bk); rename(t, p);
    memcpy(s_saved, g_bookPose, sizeof s_saved); s_undo.clear();
    LOG("MPVR_BOOKS_DEV266: positions of BOOK_1..3 saved to %s", p);
}
static void load_poses() {
    memcpy(s_saved, g_bookPose, sizeof s_saved);
    char p[600]; poses_path(p, sizeof p, ""); FILE* f = fopen(p, "r"); if (!f) { poses_path(p, sizeof p, ".bak"); f = fopen(p, "r"); }
    if (!f) { LOG("MPVR_BOOKS_DEV266: no saved positions, the default places are used"); return; }
    char line[256]; int ver = 0; if (fgets(line, sizeof line, f)) sscanf(line, "MPVR_BOOKS %d", &ver);
    int n = 0;
    if (ver == 1) while (fgets(line, sizeof line, f)) {
        int id = 0; float v[7];
        if (sscanf(line, "BOOK_%d %f %f %f %f %f %f %f", &id, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6) == 8 && id >= 1 && id <= 3 && pose_ok(v)) { memcpy(g_bookPose[id - 1], v, 28); n++; }
    }
    fclose(f); memcpy(s_saved, g_bookPose, sizeof s_saved);
    LOG("MPVR_BOOKS_DEV266: %d of 3 saved book positions loaded (file version %d)", n, ver);
}

static bool dev() { return strstr(g_root, ".dev") != nullptr; }
static bool is_done(const char* id) { for (auto& s : s_done) if (s == id) return true; return false; }
static void load_progress() {
    s_done.clear(); char p[700]; snprintf(p, sizeof p, "%s/mpvr_chapters%s.txt", g_root, mpvr_mode_sfx943());
    if (FILE* f = fopen(p, "r")) { char l[128]; while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (l[0]) s_done.push_back(l); } fclose(f); }
}
static bool unlocked(int book, int k) {   // DEV581: one after another, also from one part to the next (ALL CHAPTERS OPEN: every one)
    if (::g_chaptersOpen > 0.5f) return true;
    if (k > 0) return is_done(kMissions[s_b[book].ch[k - 1]].id);
    return book == 0 || s_b[book - 1].ch.empty() || is_done(kMissions[s_b[book - 1].ch.back()].id);
}

static bool init() {
    if (s_ready || s_failed) return s_ready;
    s_prog = mkprog(kVS, kFS); s_tprog = mkprog(kTVS, kTFS);
    if (!s_prog || !s_tprog) { s_failed = true; LOG("MPVR_BOOKS_DEV246: shaders failed, books disabled"); return false; }
    u_vp = glGetUniformLocation(s_prog, "uVP"); u_m = glGetUniformLocation(s_prog, "uM"); u_tint = glGetUniformLocation(s_prog, "uTint"); u_lt = glGetUniformLocation(s_prog, "uT");
    u_tvp = glGetUniformLocation(s_tprog, "uVP"); u_tm = glGetUniformLocation(s_tprog, "uM"); u_tt = glGetUniformLocation(s_tprog, "uT");
    for (unsigned i = 0; i < kMissionCount; i++) { const int p = kMissions[i].part; if (p >= 1 && p <= 3) s_b[p - 1].ch.push_back((int)i); }
    static const int cFront[4] = {0, 0, 128, 192}, cBack[4] = {128, 0, 128, 192}, cSpine[4] = {256, 0, 64, 192}, cPages[4] = {384, 0, 128, 32};   // cells of the leather atlas (books_leather.h)
    for (int b = 0; b < 3; b++) {
        for (int side = 0; side < 2; side++) {   // 0 right part (the back cover), 1 left part (the front cover; mirrored in x)
            const float sg = side ? -1.f : 1.f;
            auto bx = [&](float xa, float xb, float y0, float y1, float z0, float z1, const int* cell) { lbox(sg > 0 ? xa : -xb, sg > 0 ? xb : -xa, y0, y1, z0, z1, cell); };
            s_range[b][side][0] = (int)(s_v.size() / 9);
            bx(0.f, kHalfW, 0.f, 0.006f, -kHalfH - 0.004f, kHalfH + 0.004f, side ? cFront : cBack);   // cover slab
            { const float in = side ? 0.0005f : 0.f;   /* MPVR_BOOK_FLICKER_DEV1424: closed, the halves' pages / spines shared their side planes */
            bx(0.002f + in, kHalfW - 0.004f - in, 0.006f, 0.020f, -kHalfH + in, kHalfH - in, cPages);                    // the pages
            if (side) bx(0.0004f, 0.006f, 0.0004f, kThick - 0.0004f, -kHalfH - 0.0035f, kHalfH + 0.0035f, cSpine);
            else bx(-0.0004f, 0.006f, -0.0004f, kThick + 0.0004f, -kHalfH - 0.0044f, kHalfH + 0.0044f, cSpine); }     // spine strip (each half carries half of it)
            s_range[b][side][1] = (int)(s_v.size() / 9) - s_range[b][side][0];
        }
    }
    // textured quads: 0 right page, 1 left page (spread texture halves)
    quad(0.003f, kHalfW - 0.004f, kPageY, -kHalfH + 0.001f, kHalfH - 0.001f, 0.5f, 1.0f);
    quad(-kHalfW + 0.004f, -0.003f, kPageY, -kHalfH + 0.001f, kHalfH - 0.001f, 0.0f, 0.5f);
    {   /* MPVR_BOOK_COVER_DEV1424: the front cover's outside (the left part, mirrored: x -kHalfW..0, its outer face y < 0), both windings; u from the spine, v from the top (-z) */
        const float y = -0.0006f, x0 = 0.f, x1 = -kHalfW, z0 = -kHalfH - 0.004f, z1 = kHalfH + 0.004f;
        const float a[12][5] = {{x0,y,z0,0,0},{x1,y,z0,1,0},{x1,y,z1,1,1},{x0,y,z0,0,0},{x1,y,z1,1,1},{x0,y,z1,0,1}, {x0,y,z0,0,0},{x1,y,z1,1,1},{x1,y,z0,1,0},{x0,y,z0,0,0},{x0,y,z1,0,1},{x1,y,z1,1,1}};
        for (auto& v : a) s_q.insert(s_q.end(), v, v + 5); }
    GLint pv, pb; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pv); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pb);
    glGenVertexArrays(1, &s_vao); glBindVertexArray(s_vao); glGenBuffers(1, &s_vbo); glBindBuffer(GL_ARRAY_BUFFER, s_vbo); glBufferData(GL_ARRAY_BUFFER, s_v.size() * 4, s_v.data(), GL_STATIC_DRAW);
    for (int a = 0; a < 3; a++) { glEnableVertexAttribArray(a); glVertexAttribPointer(a, 3, GL_FLOAT, GL_FALSE, 36, (void*)(a * 12)); }
    glGenVertexArrays(1, &s_tvao); glBindVertexArray(s_tvao); glGenBuffers(1, &s_tvbo); glBindBuffer(GL_ARRAY_BUFFER, s_tvbo); glBufferData(GL_ARRAY_BUFFER, s_q.size() * 4, s_q.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void*)12);
    glBindVertexArray(pv); glBindBuffer(GL_ARRAY_BUFFER, pb);
    s_v.clear(); s_v.shrink_to_fit();
    GLint pt, pa; glGetIntegerv(GL_TEXTURE_BINDING_2D, &pt); glGetIntegerv(GL_UNPACK_ALIGNMENT, &pa);
    glGenTextures(1, &s_spread); glBindTexture(GL_TEXTURE_2D, s_spread);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kTexW, kTexH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    {   /* MPVR_BOOK_COVER_DEV1424 */
        std::vector<unsigned char> rgb(kCoverRawSize); uLongf len = kCoverRawSize; const bool ok = uncompress(rgb.data(), &len, kCoverZ, sizeof kCoverZ) == Z_OK && len == kCoverRawSize;
        glGenTextures(1, &s_cover1424); glBindTexture(GL_TEXTURE_2D, s_cover1424); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (ok) glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, kCoverW, kCoverH, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data()); else s_cover1424 = 0;
        if (ok) { glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
        LOG("MPVR_BOOK_COVER_DEV1424: the Nightmare Edition cover %s", ok ? "loaded" : "did NOT unpack"); }
    {   // the leather atlas
        std::vector<unsigned char> rgb(kLeatherRawSize); uLongf len = kLeatherRawSize;
        const bool ok = uncompress(rgb.data(), &len, kLeatherZ, sizeof kLeatherZ) == Z_OK && len == kLeatherRawSize;
        glGenTextures(1, &s_leather); glBindTexture(GL_TEXTURE_2D, s_leather); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (ok) glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, kLeatherW, kLeatherH, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
        else { const unsigned char brown[3] = {90, 55, 35}; glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, brown); LOG("MPVR_BOOKS_DEV266: leather atlas did not unpack, plain brown"); }
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, pa); glBindTexture(GL_TEXTURE_2D, pt);
    load_progress(); load_poses();
    s_ready = true;
    LOG("MPVR_BOOKS_DEV246: three leather books ready: %zu / %zu / %zu chapters from the mission list", s_b[0].ch.size(), s_b[1].ch.size(), s_b[2].ch.size());
    return true;
}

// ---- page images (rendered when something changes, never per frame) ----
struct Rect { int x0, y0, x1, y1; };
static const Rect kPrev = {24, 478, 150, 532}, kNext = {618, 478, 744, 532}, kStart = {400, 478, 604, 532}, kReplay = {28, 388, 188, 440}, kDelete = {196, 388, 356, 440};
static const Rect kLsr1296[3] = {{396, 440, 510, 472}, {516, 440, 630, 472}, {636, 440, 748, 472}};   /* MPVR_BOOK_LSR_1296: LOAD / SAVE / RESUME */
static double s_lsrMsgT1296 = -99.0; static const char* s_lsrMsg1296 = "";
static int newest_save1296() { int best = -1; time_t bt = 0; char dir[600]; snprintf(dir, sizeof dir, "%s/savegames", g_root);
    if (DIR* d = opendir(dir)) { while (dirent* e = readdir(d)) { int sl = -1; if (sscanf(e->d_name, "savegame%d", &sl) != 1 || !strstr(e->d_name, ".mps")) continue;
        char f[900]; snprintf(f, sizeof f, "%s/%s", dir, e->d_name); struct stat st; if (stat(f, &st) == 0 && (best < 0 || st.st_mtime > bt)) { best = sl; bt = st.st_mtime; } } closedir(d); } return best; }
static bool s_bookMenu1297; static int s_menuFirst1297; static uintptr_t s_menuId1297; static int s_menuN1297 = -1; static double s_menuT1297 = -9.0;   /* MPVR_BOOK_MENU_1297 */
static bool menu_pick1297(const char* key) { if (now_s() - s_menuT1297 < 0.4) return false; for (int i = 0; i < g_cmNativePage.count; i++) { const auto& r = g_cmNativePage.rows[i]; if (r.enabled && strcasestr(r.label, key)) { s_menuT1297 = now_s(); const bool ok = cinemenu_bridge::request(g_cmNativePage, i, cinemenu_bridge::Select); LOG("MPVR_BOOK_MENU_1297: the game's row %d \"%s\" %s", i, r.label, ok ? "chosen" : "NOT TAKEN"); return ok; } } LOG("MPVR_BOOK_MENU_1297: no enabled row \"%s\" on the page (%d rows)", key, g_cmNativePage.count); return false; }
static bool lsr_on1296(int i) { const bool run = g_cmPlayed && !g_cmChapterDone; return i == 1 ? run : true; }   /* MPVR_BOOK_MENU_1297: LOAD and RESUME always */
static const Rect kSet1427 = {160, 478, 392, 532}; static bool s_bookSet1427 = false;   /* MPVR_BOOK_SETTINGS_DEV1427 */
static const Rect kTab[3] = {{28, 444, 132, 472}, {140, 444, 244, 472}, {252, 444, 356, 472}};   // DEV300
static Rect row_rect(int i) { return {396, 56 + i * 38, 748, 56 + i * 38 + 36}; }
static bool in(const Rect& r, int x, int y) { return x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1; }
static void upload(GLuint t, const cinemenu_ui::Canvas& cv) {
    std::vector<uint8_t> px((size_t)cv.w * cv.h * 4);
    for (size_t i = 0; i < (size_t)cv.w * cv.h; i++) for (int k = 0; k < 4; k++) { const float v = cv.c[i * 4 + k]; px[i * 4 + k] = (uint8_t)(fminf(1.f, fmaxf(0.f, k == 3 ? 1.f : v)) * 255.f + 0.5f); }
    GLint pt, pa, pp; glGetIntegerv(GL_TEXTURE_BINDING_2D, &pt); glGetIntegerv(GL_UNPACK_ALIGNMENT, &pa); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pp);
    glActiveTexture(GL_TEXTURE0); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_2D, t); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cv.w, cv.h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, pa); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pp); glBindTexture(GL_TEXTURE_2D, pt);
}
static std::string up(const char* s) { std::string r = s; for (char& c : r) if (c >= 'a' && c <= 'z') c -= 32; return r; }
static void fill(cinemenu_ui::Canvas& cv, const Rect& r, float R, float G, float B, float a) { for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) cv.over(x, y, R, G, B, a); }
static void frame(cinemenu_ui::Canvas& cv, const Rect& r, float R, float G, float B, float a) { fill(cv, {r.x0, r.y0, r.x1, r.y0 + 2}, R, G, B, a); fill(cv, {r.x0, r.y1 - 2, r.x1, r.y1}, R, G, B, a); fill(cv, {r.x0, r.y0, r.x0 + 2, r.y1}, R, G, B, a); fill(cv, {r.x1 - 2, r.y0, r.x1, r.y1}, R, G, B, a); }
static void text(cinemenu_ui::Canvas& cv, const char* s, int x, int y, float sc, bool bright, float op, int align = 0, int w = 0) {   // align 0 left, 1 centre in w
    const cinemenu_ui::Font& f = *g_cmFont; const std::string t = up(s);
    int px = x; if (align == 1) px = x + (int)((w - cinemenu_ui::text_width(f, t.c_str()) * sc) * 0.5f);
    cinemenu_ui::draw_text(cv, f, bright, t.c_str(), px, y, op, sc);
}
static bool s_secret; static int s_secretSel;   /* DEV1008: the page after the last chapter; DEV1028: 0 Roscoe, 1 Mirova */
static bool secret_open() { if (::g_secretOpen > 0.5f) return true; static double t; static bool f; const double n = now_s(); if (n - t > 3.0) { t = n; char p[700]; snprintf(p, sizeof p, "%s/mpvr_game_finished.txt", g_root); FILE* q = fopen(p, "r"); f = q != nullptr; if (q) fclose(q); } return f; }
static void render_secret() {
    cinemenu_ui::Canvas cv(kTexW, kTexH);
    fill(cv, {0, 0, kTexW, kTexH}, 0.075f, 0.068f, 0.062f, 1.f); fill(cv, {382, 0, 386, kTexH}, 0.f, 0.f, 0.f, 0.6f);
    const bool open = secret_open(); s_vid = Vid(); s_vidChapter = -1;
    text(cv, "SECRET", 28, 20, 0.62f, false, 0.8f); text(cv, "ROSCOE STREET", 28, 54, 1.0f, true, 1.f); text(cv, open ? "AVAILABLE" : "LOCKED", 28, 112, 0.62f, open, 0.9f);
    const Rect scr = {28, 160, 356, 372}; fill(cv, scr, 0.02f, 0.02f, 0.025f, 1.f); frame(cv, scr, 0.45f, 0.40f, 0.30f, 0.9f);
    if (open) { text(cv, "PLAY THE STREET", scr.x0, scr.y0 + 60, 0.6f, true, 0.9f, 1, 328); text(cv, "YOUR WEAPONS COME ALONG", scr.x0, scr.y0 + 100, 0.45f, false, 0.8f, 1, 328); text(cv, "HOLD X + Y TO COME BACK", scr.x0, scr.y0 + 132, 0.45f, false, 0.8f, 1, 328); }
    else { text(cv, "FINISH THE WHOLE GAME", scr.x0, scr.y0 + 76, 0.6f, false, 0.8f, 1, 328); text(cv, "TO OPEN THIS MAP", scr.x0, scr.y0 + 112, 0.6f, false, 0.8f, 1, 328); }
    text(cv, "MAP: NEO_MINIGAN, CC BY 4.0", 28, 392, 0.42f, false, 0.7f);

    text(cv, "SECRET MAPS", 400, 18, 0.62f, false, 0.8f); for (int q = 0; q < 1; q++) { const Rect r = row_rect(q); if (q == s_secretSel) fill(cv, r, 0.30f, 0.05f, 0.04f, 0.55f); if (s_hoverBook == 0 && s_hover == 100 + q) frame(cv, r, 0.9f, 0.8f, 0.5f, 0.9f); text(cv, "ROSCOE STREET", r.x0 + 10, r.y0 + 6, 0.52f, q == s_secretSel, 1.f); }
    auto button = [&](const Rect& r, const char* s, bool on, int id) { const bool hv = s_hoverBook == 0 && s_hover == id; fill(cv, r, on ? 0.30f : 0.12f, on ? 0.06f : 0.11f, on ? 0.05f : 0.10f, 1.f); frame(cv, r, hv ? 0.95f : 0.35f, hv ? 0.85f : 0.30f, hv ? 0.5f : 0.25f, 0.8f); text(cv, s, r.x0, r.y0 + 14, 0.62f, on, on ? 1.f : 0.45f, 1, r.x1 - r.x0); };
    button(kPrev, "< PREV", true, 1); button(kNext, "NEXT >", false, 2); button(kStart, open ? "ENTER" : "LOCKED", open, 3); upload(s_spread, cv); }
static void render_settings1431(int b) {   /* MPVR_BOOK_SETTINGS_PAGE_DEV1431: the settings page: the board lies on it */
    cinemenu_ui::Canvas cv(kTexW, kTexH); fill(cv, {0, 0, kTexW, kTexH}, 0.075f, 0.068f, 0.062f, 1.f); fill(cv, {382, 0, 386, kTexH}, 0.f, 0.f, 0.f, 0.6f);
    const bool hv = s_hoverBook == b && s_hover == 50; fill(cv, kSet1427, 0.30f, 0.06f, 0.05f, 1.f); frame(cv, kSet1427, hv ? 0.95f : 0.35f, hv ? 0.85f : 0.30f, hv ? 0.5f : 0.22f, 0.9f);
    text(cv, "< CHAPTERS", kSet1427.x0, kSet1427.y0 + 14, 0.62f, true, 1.f, 1, kSet1427.x1 - kSet1427.x0); upload(s_spread, cv); }
static void render_menu1297(int b) {
    cinemenu_ui::Canvas cv(kTexW, kTexH); fill(cv, {0, 0, kTexW, kTexH}, 0.075f, 0.068f, 0.062f, 1.f); fill(cv, {382, 0, 386, kTexH}, 0.f, 0.f, 0.f, 0.6f);
    const bool root = g_cmNativePage.root; const int n = g_cmNativePage.count;
    text(cv, "GAME MENU", 28, 20, 0.62f, false, 0.8f); text(cv, root ? "MAIN MENU" : g_cmNativePage.heading, 28, 54, 0.9f, true, 1.f);
    text(cv, "POINT AT A ROW", 28, 120, 0.5f, false, 0.7f); text(cv, "AND PULL THE TRIGGER", 28, 150, 0.5f, false, 0.7f);
    auto button = [&](const Rect& r, const char* s, bool on, int id) { const bool hv = s_hoverBook == b && s_hover == id; fill(cv, r, on ? 0.30f : 0.12f, on ? 0.06f : 0.11f, on ? 0.05f : 0.10f, 1.f); frame(cv, r, hv ? 0.95f : 0.35f, hv ? 0.85f : 0.30f, hv ? 0.5f : 0.22f, 0.9f); text(cv, s, r.x0, r.y0 + 14, 0.62f, on, on ? 1.f : 0.45f, 1, r.x1 - r.x0); };
    button(kSet1427, "< CHAPTERS", true, 70); if (!root) button(kPrev, "< BACK", true, 71); if (n > 10) button(kNext, "MORE >", true, 72);
    for (int i = s_menuFirst1297; i < n && i < s_menuFirst1297 + 10; i++) { const Rect r = row_rect(i - s_menuFirst1297); const auto& w = g_cmNativePage.rows[i];
        if (s_hoverBook == b && s_hover == 200 + i) { fill(cv, r, 0.30f, 0.05f, 0.04f, 0.55f); frame(cv, r, 0.9f, 0.8f, 0.5f, 0.9f); }
        text(cv, w.label, r.x0 + 10, r.y0 + 6, 0.52f, w.enabled, w.enabled ? 1.f : 0.40f); }
    upload(s_spread, cv); }
static void render_spread(int b) {
    if (b == 0 && s_secret) { render_secret(); return; }   /* DEV1008 */
    if (s_bookMenu1297) { render_menu1297(b); return; }   /* MPVR_BOOK_MENU_1297 */
    if (s_bookSet1427) { render_settings1431(b); return; }
    if (!g_cmFont || !g_cmFont->ok) return;
    Book& bk = s_b[cb(b)]; if (bk.ch.empty()) return;
    cinemenu_ui::Canvas cv(kTexW, kTexH);
    fill(cv, {0, 0, kTexW, kTexH}, 0.075f, 0.068f, 0.062f, 1.f);
    fill(cv, {382, 0, 386, kTexH}, 0.f, 0.f, 0.f, 0.6f);   // the gutter
    const int cur = bk.page, idx = bk.ch[cur]; const MissionEntry& m = kMissions[idx];
    const char* comma = strstr(m.label, ", "); const std::string partName = up(std::string(m.label).substr(0, comma ? comma - m.label : 6).c_str()), chName = comma ? comma + 2 : m.label;
    const bool open = unlocked(cb(b), cur), done = is_done(m.id);
    text(cv, partName.c_str(), 28, 20, 0.62f, false, 0.8f);
    text(cv, chName.c_str(), 28, 54, 1.0f, true, 1.f);
    text(cv, done ? "COMPLETED" : open ? (dev() && !done ? "AVAILABLE (DEV)" : "AVAILABLE") : "LOCKED", 28, 112, 0.62f, done || open, 0.9f);
    const Rect scr = {28, 160, 356, 372};
    fill(cv, scr, 0.02f, 0.02f, 0.025f, 1.f); frame(cv, scr, 0.45f, 0.40f, 0.30f, 0.9f);
    s_vid = vid_for(idx); s_vidChapter = idx;
    if (s_vid.n >= 2) for (int i = 0; i < s_vid.n; i++) {   // DEV300: FIGHT 1 / 2 / 3
        const bool sel = i == s_vidSel, hov = s_hoverBook == b && s_hover == 6 + i; char lab[24]; snprintf(lab, sizeof lab, s_vid.has[i] ? "FIGHT %d" : "FIGHT %d -", i + 1);
        fill(cv, kTab[i], sel ? 0.45f : 0.12f, sel ? 0.08f : 0.11f, sel ? 0.06f : 0.10f, 1.f); frame(cv, kTab[i], hov ? 0.95f : 0.30f, hov ? 0.85f : 0.27f, hov ? 0.5f : 0.22f, 0.8f);
        text(cv, lab, kTab[i].x0, kTab[i].y0 + 7, 0.45f, sel, s_vid.has[i] ? 1.f : 0.45f, 1, kTab[i].x1 - kTab[i].x0);
    }
    const std::string perr = s_vid.state == 2 ? chapvid::play_err() : std::string();
    {   // what the screen says while there is no picture (the picture itself is drawn over it)
        const int cx = scr.x0, cw = scr.x1 - scr.x0;
        if (s_vid.state == 0) { text(cv, "NO FIREFIGHT MARKED", cx, scr.y0 + 76, 0.6f, false, 0.8f, 1, cw); text(cv, "FOR THIS CHAPTER", cx, scr.y0 + 108, 0.6f, false, 0.8f, 1, cw); }
        else if (s_vid.state == 1) { text(cv, "NOT RECORDED YET", cx, scr.y0 + 76, 0.6f, false, 0.8f, 1, cw); text(cv, "PLAY THE CHAPTER TO RECORD IT", cx, scr.y0 + 112, 0.45f, false, 0.7f, 1, cw); }
        else if (!perr.empty()) { text(cv, "VIDEO ERROR", cx, scr.y0 + 76, 0.6f, true, 0.9f, 1, cw); text(cv, perr.c_str(), cx, scr.y0 + 112, 0.45f, false, 0.7f, 1, cw); }
        else text(cv, "LOADING VIDEO...", cx, scr.y0 + 90, 0.6f, false, 0.7f, 1, cw);
    }
    const bool canReplay = s_vid.state == 2 && perr.empty(), hovR = s_hoverBook == b && s_hover == 4;
    fill(cv, kReplay, canReplay ? 0.30f : 0.12f, canReplay ? 0.06f : 0.11f, canReplay ? 0.05f : 0.10f, 1.f); frame(cv, kReplay, hovR ? 0.95f : 0.30f, hovR ? 0.85f : 0.27f, hovR ? 0.5f : 0.22f, 0.8f);
    text(cv, "REPLAY", kReplay.x0, kReplay.y0 + 12, 0.62f, canReplay, canReplay ? 1.f : 0.4f, 1, kReplay.x1 - kReplay.x0);
    {   // DEV263: delete the video (to record it again)
        const bool armed = s_delArm > 0.0, hovD = s_hoverBook == b && s_hover == 5, canDel = s_vid.state == 2;
        fill(cv, kDelete, canDel ? (armed ? 0.55f : 0.30f) : 0.12f, canDel ? 0.06f : 0.11f, canDel ? 0.05f : 0.10f, 1.f); frame(cv, kDelete, hovD ? 0.95f : 0.30f, hovD ? 0.85f : 0.27f, hovD ? 0.5f : 0.22f, 0.8f);
        text(cv, armed ? "SURE? CLICK AGAIN" : "DELETE VIDEO", kDelete.x0, kDelete.y0 + 14, armed ? 0.45f : 0.55f, canDel, canDel ? 1.f : 0.4f, 1, kDelete.x1 - kDelete.x0);
    }
    { char pg[48]; if (b == 0) snprintf(pg, sizeof pg, "CHAPTERS - PAGE %d / 3", s_part + 1); else snprintf(pg, sizeof pg, "CHAPTERS"); text(cv, pg, 400, 18, 0.62f, false, 0.8f); }   /* MPVR_BOOK_PAGE_DEV1431 */
    for (int i = 0; i < (int)bk.ch.size() && i < 10; i++) {
        const Rect r = row_rect(i); const MissionEntry& e = kMissions[bk.ch[i]]; const char* c2 = strstr(e.label, ", ");
        if (i == cur) { fill(cv, r, 0.30f, 0.05f, 0.04f, 0.55f); }
        if (s_hoverBook == b && s_hover == 100 + i) frame(cv, r, 0.9f, 0.8f, 0.5f, 0.9f);
        text(cv, c2 ? c2 + 2 : e.label, r.x0 + 10, r.y0 + 6, 0.52f, i == cur, unlocked(cb(b), i) ? 1.f : 0.45f);
    }
    auto button = [&](const Rect& r, const char* s, bool on, int id) {
        fill(cv, r, on ? 0.30f : 0.12f, on ? 0.06f : 0.11f, on ? 0.05f : 0.10f, 1.f); frame(cv, r, s_hoverBook == b && s_hover == id ? 0.95f : 0.35f, s_hoverBook == b && s_hover == id ? 0.85f : 0.30f, s_hoverBook == b && s_hover == id ? 0.5f : 0.22f, 0.9f);
        text(cv, s, r.x0, r.y0 + 14, 0.62f, on, on ? 1.f : 0.45f, 1, r.x1 - r.x0);
    };
    { static const char* const nm[3] = {"LOAD", "SAVE", "RESUME"}; const bool msg = now_s() - s_lsrMsgT1296 < 3.0;   /* MPVR_BOOK_LSR_1296 */
      for (int i = 0; i < 3; i++) { const Rect& r = kLsr1296[i]; const bool on = lsr_on1296(i), hv = s_hoverBook == b && s_hover == 60 + i; fill(cv, r, on ? 0.30f : 0.12f, on ? 0.06f : 0.11f, on ? 0.05f : 0.10f, 1.f); frame(cv, r, hv ? 0.95f : 0.35f, hv ? 0.85f : 0.30f, hv ? 0.5f : 0.22f, 0.9f);
          text(cv, msg && i == 1 ? s_lsrMsg1296 : nm[i], r.x0, r.y0 + 7, 0.5f, on, on ? 1.f : 0.45f, 1, r.x1 - r.x0); } }
    button(kSet1427, s_bookSet1427 ? "SETTINGS: OPEN" : "SETTINGS", true, 50); button(kPrev, "< PREV", cur > 0 || (b == 0 && s_part > 0), 1); button(kNext, "NEXT >", cur + 1 < (int)bk.ch.size() || b == 0, 2); button(kStart, open ? "START CHAPTER" : "LOCKED", open, 3);
    upload(s_spread, cv);
}
// ---- poses ----
static void rest_m(int b, float* m) {   // the saved / edited place of the book: house scene space (spine centre of the closed book)
    float R[9]; euler_R(g_bookPose[b][3], g_bookPose[b][4], g_bookPose[b][5], R); to_m4(R, g_bookPose[b], g_bookPose[b][6], m);
}
static void book_center(int b, const float* m, float* c) { for (int k = 0; k < 3; k++) c[k] = m[12 + k] + m[k] * 0.08f + m[4 + k] * 0.014f; (void)b; }
// 6DoF holding: at the grab the book keeps its pose relative to the hand (no jump); in the normal mode it then eases (0.35 s) into a reading pose
// (the spread faces up / back toward the reader when the controller points forward). The rotation is the controller's own, in all three axes.
struct Grab { float Rrel[9], prel[3]; bool blend; double t0; };
static Grab s_g[3];
static int s_prim[3] = {-1, -1, -1};
static float s_curR[3][9], s_curP[3][3], s_curM[3][16];
static void grab_from(int b, int h, const HostStereoFrame& sf, const float* Rt, const float* pt, bool blend) {
    float Rh[9]; quat_R(sf.hand[h].quat, Rh); Grab& g = s_g[b];
    mulT3(Rh, Rt, g.Rrel); const float d[3] = {pt[0] - sf.hand[h].pos[0], pt[1] - sf.hand[h].pos[1], pt[2] - sf.hand[h].pos[2]}; mvT3(Rh, d, g.prel);
    g.blend = blend; g.t0 = now_s(); s_prim[b] = h;
}
static float s_bcR[2][9], s_bcP[2][3]; static bool s_bcOk, s_bcLd; static int s_bfH = -1, s_bfBy = -1, s_bfB = -1; static float s_bfR[9], s_bfP[3];   /* MPVR_BOOK_FIT_DEV1163 */
static void bc_io(bool save) { char p[700]; snprintf(p, sizeof p, "%s/mpvr_bookpalm.txt", g_root);
    if (!save) { s_bcLd = true; FILE* f = fopen(p, "r"); if (!f) return; char ln[512]; int got = 0; while (fgets(ln, sizeof ln, f)) { char* e = ln; const long h = strtol(e, &e, 10); float v[12]; int n = 0; for (; n < 12; n++) { char* e2; v[n] = strtof(e, &e2); if (e2 == e) break; e = e2; }
            if (n == 12 && h >= 0 && h < 2) { memcpy(s_bcR[h], v, 36); memcpy(s_bcP[h], v + 9, 12); got++; } } fclose(f); s_bcOk = got == 2; return; }
    if (FILE* f = fopen(p, "w")) { for (int h = 0; h < 2; h++) { fprintf(f, "%d", h); for (int i = 0; i < 9; i++) fprintf(f, " %.5f", s_bcR[h][i]); for (int i = 0; i < 3; i++) fprintf(f, " %.5f", s_bcP[h][i]); fprintf(f, "\n"); } fclose(f); } }
static void book_fit(int b, int h, const HostStereoFrame& sf) {   /* after hold_pose: while the other hand holds it, the book follows that hand; let go = the grasp */
    if (s_bfB != b || s_bfH != h) return; const int o = s_bfBy; if (s_held[h] != b || !sf.hand[h].valid || !sf.hand[o].valid || ::g_fedOn < 0.5f) { s_bfB = s_bfH = s_bfBy = -1; return; }
    float Ro[9], t[3]; quat_R(sf.hand[o].quat, Ro); mul3(Ro, s_bfR, s_curR[b]); mv3(Ro, s_bfP, t); for (int k = 0; k < 3; k++) s_curP[b][k] = sf.hand[o].pos[k] + t[k];
    if (grip_held(o)) { to_m4(s_curR[b], s_curP[b], 1.f, s_curM[b]); return; }
    float Rh[9], d[3]; quat_R(sf.hand[h].quat, Rh); mulT3(Rh, s_curR[b], s_bcR[h]); orth3(s_bcR[h]); for (int k = 0; k < 3; k++) d[k] = s_curP[b][k] - sf.hand[h].pos[k]; mvT3(Rh, d, s_bcP[h]);
    static const float sg[3] = {-1.f, 1.f, 1.f}; for (int i = 0; i < 3; i++) { for (int j = 0; j < 3; j++) s_bcR[1 - h][i * 3 + j] = sg[i] * sg[j] * s_bcR[h][i * 3 + j]; s_bcP[1 - h][i] = sg[i] * s_bcP[h][i]; }
    s_bcOk = s_bcLd = true; bc_io(true); for (int k = 0; k < 6; k++) ::g_itemGrip[34][k] = 0.f; ::itemgrip_io(true); s_g[b].blend = true; s_g[b].t0 = now_s() - 10.0; s_bfB = s_bfH = s_bfBy = -1; host_haptic(90);
    to_m4(s_curR[b], s_curP[b], 1.f, s_curM[b]); LOG("MPVR_BOOK_FIT_DEV1163: hand %d: the book's grasp saved (%.0f mm from the hand), the other hand mirrored, ITEM GRIP 34 reset", h, sqrtf(s_bcP[h][0] * s_bcP[h][0] + s_bcP[h][1] * s_bcP[h][1] + s_bcP[h][2] * s_bcP[h][2]) * 1000.f);
}
static void hold_pose(int b, int h, const HostStereoFrame& sf) {
    static const float canon[9] = {1.f, 0.f, 0.f, 0.f, 0.70711f, -0.70711f, 0.f, 0.70711f, 0.70711f}, canonP[3] = {0.f, 0.05f, -0.03f};
    Grab& g = s_g[b]; float Rh[9], Rr[9], pr[3], t[3]; quat_R(sf.hand[h].quat, Rh); if (!s_bcLd) bc_io(false); const float* cR = s_bcOk ? s_bcR[h & 1] : canon; const float* cP = s_bcOk ? s_bcP[h & 1] : canonP;   /* DEV1163: the grasp set by the other hand */
    float k = g.blend ? (float)fmin(1.0, (now_s() - g.t0) / 0.35) : 0.f; k = k * k * (3.f - 2.f * k);
    for (int i = 0; i < 9; i++) Rr[i] = g.Rrel[i] * (1.f - k) + cR[i] * k;
    for (int i = 0; i < 3; i++) pr[i] = g.prel[i] * (1.f - k) + cP[i] * k;
    orth3(Rr); mul3(Rh, Rr, s_curR[b]); mv3(Rh, pr, t); for (int i = 0; i < 3; i++) s_curP[b][i] = sf.hand[h].pos[i] + t[i];
    { float HX[3], HY[3], HZ[3], A[3][3]; for (int k = 0; k < 3; k++) { HX[k] = Rh[k * 3]; HY[k] = Rh[k * 3 + 1]; HZ[k] = Rh[k * 3 + 2]; for (int c = 0; c < 3; c++) A[c][k] = s_curR[b][k * 3 + c]; }   // DEV554: moved in the palm (its item grip)
      ::itemgrip_xform(34, h, sf.hand[h].pos, HX, HY, HZ, 1.f, s_curP[b], A); for (int k = 0; k < 3; k++) for (int c = 0; c < 3; c++) s_curR[b][k * 3 + c] = A[c][k]; }
    to_m4(s_curR[b], s_curP[b], 1.f, s_curM[b]);
}
static void hinge_m(float open, float* m) {   // the left part: rotation about the spine axis (z) through (0, hinge)
    const float a = -3.14159265f * (1.f - open), c = cosf(a), s = sinf(a);
    memset(m, 0, 64); m[0] = c; m[1] = s; m[4] = -s; m[5] = c; m[10] = 1.f; m[15] = 1.f;
    m[12] = s * kHinge; m[13] = kHinge - c * kHinge;
}
static void mul(const float* a, const float* b, float* o) { for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) { float s = 0; for (int k = 0; k < 4; k++) s += a[k * 4 + r] * b[c * 4 + k]; o[c * 4 + r] = s; } }
static bool on_body1352() { return !::g_classic936; }   /* MPVR_BODY_ITEMS_1352: not held = in the middle holster, never in the house */
static void release_hand(int h, const HostStereoFrame& sf) {
    const int b = s_held[h]; s_held[h] = -1; const int o = 1 - h; s_dirty = true;
    if (s_held[o] == b) {   // the other hand keeps it: no jump
        if (s_prim[b] == h) { s_prim[b] = o; grab_from(b, o, sf, s_curR[b], s_curP[b], false); }
        LOG("MPVR_BOOKS_DEV266: book %d: the %s hand lets go, the %s hand holds it", b + 1, h ? "right" : "left", o ? "right" : "left"); return;
    }
    LOG("MPVR_BOOKS_DEV246: book %d put back", b + 1);
    if (on_body1352()) { s_closed1421[b] = false; s_fall = false; ::belt_set1342(1); host_haptic(20); LOG("MPVR_BODY_ITEMS_1352: the book let go: back in the middle holster"); return; }
    s_closed1421[b] = false;   /* MPVR_BOOK_TRIGGER_DEV1421: taken again = open */
    {   // DEV436: where it was let go is its new place, saved (RESET puts it back)
        float Rs[9], ps[3], e[3]; track_to_scene(s_curR[b], s_curP[b], Rs, ps); R_euler(Rs, e);
        bool ok1423 = true; for (int k = 0; k < 3; k++) ok1423 = ok1423 && std::isfinite(ps[k]) && fabsf(ps[k]) < 30.f && std::isfinite(e[k]);   /* MPVR_BOOK_PLACE_DEV1423: pose_ok() read 7 floats of these 3 */
        if (!ok1423) LOG("MPVR_BOOK_PLACE_DEV1423: BOOK_%d: the place where it was let go is not valid: it keeps its old place", b + 1);
        if (ok1423) { for (int k = 0; k < 3; k++) { g_bookPose[b][k] = ps[k]; g_bookPose[b][3 + k] = e[k]; } LOG("MPVR_BOOKS_DEV266: BOOK_%d placed at %.3f %.3f %.3f, yaw/pitch/roll %.1f %.1f %.1f", b + 1, ps[0], ps[1], ps[2], e[0], e[1], e[2]); }
        save_poses(); if (s_frz1420) { ::books_home1223(0); LOG("MPVR_BOOK_HOME_DEV1422: BOOK_%d put down by the button: frozen there, it is its home now (RESET puts it back there)", b + 1); }   /* MPVR_BOOK_HOME_DEV1422 */ if (b == 0 && (s_frz1420 || ::armory_put_frozen1420())) { s_fall = false; LOG("MPVR_BOOK_FREEZE_DEV1420: the book put down FROZEN where it was let go (%s)", s_frz1420 ? "stick click" : "PLACING / FREEZE PUT-DOWN / ARRANGE"); } else if (b == 0) { s_fall = true; s_vy = 0.f; s_fallT = now_s(); }   /* DEV438 */
    }
}

static void update(const HostStereoFrame& sf, bool inputAllowed) {
    { static double progressT; const double pn = now_s(); if (s_ready && pn - progressT > 3.0) { progressT = pn; load_progress(); } }   // DEV581: a chapter finished in this run
    if (!init()) return;
    if (s_fall && s_held[0] != 0 && s_held[1] != 0) {   // DEV438: gravity until it lies on something, then flat
        const double n = now_s(); const float dt = fminf(0.05f, (float)(n - s_fallT)); s_fallT = n; s_vy -= 9.81f * dt; float* bp = g_bookPose[0]; float y = bp[1] + s_vy * dt;
        const float r = house_rest_y(bp[0], bp[2], bp[1]); if (r < -1e8f || y <= r) { if (r > -1e8f) y = r; s_fall = false; s_vy = 0.f; bp[4] = bp[5] = 0.f; bp[1] = y; save_poses(); LOG("MPVR_BOOKS_DEV438: the book lies at %.3f %.3f %.3f", bp[0], y, bp[2]); }
        else bp[1] = y;
    } else if (s_held[0] == 0 || s_held[1] == 0) s_fall = false;
    if (!on_body1352() && now_s() - s_tblT1420 > 0.5 && !s_fall) { s_tblT1420 = now_s();   /* MPVR_PROP_ON_TABLE_DEV1420: a book under the weapon table's top (its old coffee table home, or fallen under it) lies on the top */
        for (int b = 0; b < 3; b++) { if (s_held[0] == b || s_held[1] == b) continue; float* bp = g_bookPose[b]; const float t = ::armory_table_top1420(bp[0], bp[2], bp[1]);
            if (t > bp[1] + 0.02f && t < bp[1] + 1.2f) { LOG("MPVR_PROP_ON_TABLE_DEV1420: BOOK_%d at %.2f %.2f %.2f was under the weapon table: onto its top %.2f", b + 1, bp[0], bp[1], bp[2], t); bp[1] = t; bp[4] = bp[5] = 0.f; s_dirty = true; save_poses(); } } }
    chapvid::housekeeping();   // DEV256: a firefight recording that was still open when the game ended is closed here
    const double now = now_s(); const float dt = s_t > 0 ? (float)fmin(0.1, now - s_t) : 0.f; s_t = now;
    const bool place = g_bookPlace > 0.5f;
    for (int h = 0; h < 2; h++) {
        const bool g = grip_held(h);
        { static bool sp1420[2]; static double st1420[2]; HostInput in1420; host_get_input(&in1420); const bool pr = (h == 0 ? in1420.recenter : (in1420.buttons & 0x20u) != 0) || (in1420.buttons & (h == 0 ? 0x4u : 0x1u)) != 0;   /* MPVR_BOOK_HOME_DEV1422: + X / A */   /* MPVR_BOOK_FREEZE_DEV1420: the stick click puts it down frozen */
          if (pr && !sp1420[h] && s_held[h] >= 0) LOG("MPVR_BOOK_HOME_DEV1422: hand %d pressed the button holding BOOK_%d (other hand holds %d)", h, s_held[h] + 1, s_held[1 - h]);
          if (pr && !sp1420[h]) st1420[h] = now_s(); const bool clk = !pr && sp1420[h] && now_s() - st1420[h] < 0.5; sp1420[h] = pr;
          if (clk && s_held[h] >= 0 && s_held[1 - h] != s_held[h]) { s_frz1420 = true; release_hand(h, sf); s_frz1420 = false; host_haptic(80); s_gripPrev[h] = g; continue; } }
        if (s_held[h] >= 0 && !g) release_hand(h, sf);
        if (inputAllowed && sf.hand[h].valid && s_held[h] < 0 && g && !s_gripPrev[h] && !::mpvr_hand_other_holds(h, 5, "book")) {   /* DEV1122: one thing per hand */
            const int ob = s_held[1 - h];
            if (ob >= 0) {   // the second hand takes hold of the book as well (it supports it; the book follows the first hand)
                const float* hp = sf.hand[h].pos; const float d0 = hp[0] - s_curP[ob][0], d1 = hp[1] - s_curP[ob][1], d2 = hp[2] - s_curP[ob][2];
                if (::g_fedOn > 0.5f && s_bfB < 0 && d0 * d0 + d1 * d1 + d2 * d2 < 0.15f * 0.15f) { float Rh2[9], dd[3] = {-d0, -d1, -d2}; quat_R(sf.hand[h].quat, Rh2); mulT3(Rh2, s_curR[ob], s_bfR); mvT3(Rh2, dd, s_bfP); s_bfB = ob; s_bfH = 1 - h; s_bfBy = h; host_haptic(30); LOG("MPVR_BOOK_FIT_DEV1163: hand %d holds the book in hand %d to set its grasp", h, 1 - h); }   /* DEV1163 */
                else if (d0 * d0 + d1 * d1 + d2 * d2 < 0.3f * 0.3f) { s_held[h] = ob; host_haptic(10); LOG("MPVR_BOOKS_DEV266: book %d held by both hands", ob + 1); }
            } else {
                float hp[3]; cinemenu_rig::to_scene(sf.hand[h].pos, hp);
                int best = -1; float bd = 0.14f * 0.14f;
                for (int b = 0; b < (on_body1352() ? 0 : 1); b++) {   // DEV436: one book; MPVR_BODY_ITEMS_1352: belt1342 gives it
                    if (s_held[0] == b || s_held[1] == b) continue;
                    float m[16], c[3]; rest_m(b, m); book_center(b, m, c);
                    const float d = (hp[0] - c[0]) * (hp[0] - c[0]) + (hp[1] - c[1]) * (hp[1] - c[1]) + (hp[2] - c[2]) * (hp[2] - c[2]);
                    if (d < bd) { bd = d; best = b; }
                }
                if (best >= 0) {
                    float Rs[9], ps[3], Rt[9], pt[3]; euler_R(g_bookPose[best][3], g_bookPose[best][4], g_bookPose[best][5], Rs); memcpy(ps, g_bookPose[best], 12);
                    scene_to_track(Rs, ps, Rt, pt);
                    if (place) { Undo u; u.b = best; memcpy(u.p, g_bookPose[best], 28); s_undo.push_back(u); if (s_undo.size() > 16) s_undo.erase(s_undo.begin()); }
                    grab_from(best, h, sf, Rt, pt, !place); s_held[h] = best; host_haptic(15); s_dirty = true;
                    memcpy(s_curR[best], Rt, 36); memcpy(s_curP[best], pt, 12);
                    LOG("MPVR_BOOKS_DEV246: book %d taken by the %s hand%s", best + 1, h ? "right" : "left", place ? " (placement mode)" : "");
                }
            }
        }
        s_gripPrev[h] = g;
    }
    for (int h = 0; h < 2; h++) { const bool tv = trigger_value(h ? 5 : 4) > 0.6f; const int b = s_held[h];   /* MPVR_BOOK_TRIGGER_DEV1421: the holding hand's trigger opens / closes it */
        if (inputAllowed && tv && !s_tp1421[h] && b == 0 && (s_prim[b] == h || s_prim[b] < 0) && !s_closed1421[b] && s_b[b].open >= 0.99f && !s_bookSet1427 && (s_part < 2 || s_secret)) { s_secret = false; s_part = s_part + 1 > 2 ? 0 : s_part + 1; s_b[s_part].page = 0; s_dirty = true; host_haptic(15); LOG("MPVR_BOOK_PAGE_DEV1431: the holding hand's trigger turned the page: page %d / 3", s_part + 1); }
        else if (inputAllowed && tv && !s_tp1421[h] && b >= 0 && b < 3 && (s_prim[b] == h || s_prim[b] < 0)) { if (b == 0 && !s_closed1421[b]) { s_part = 0; s_secret = false; s_bookSet1427 = false; s_b[0].page = 0; } s_closed1421[b] = !s_closed1421[b]; s_dirty = true; host_haptic(15); LOG("MPVR_BOOK_TRIGGER_DEV1421: book %d %s by the trigger of hand %d", b + 1, s_closed1421[b] ? "CLOSED" : "OPENED", h); }
        s_tp1421[h] = tv; }
    for (int b = 0; b < 3; b++) {   // the pose of a held book follows the hand (the first one that took it)
        const bool held = s_held[0] == b || s_held[1] == b;
        if (held) { int h = s_prim[b]; if (h < 0 || s_held[h] != b) { h = s_held[0] == b ? 0 : 1; s_prim[b] = h; } if (sf.hand[h].valid) { hold_pose(b, h, sf); book_fit(b, h, sf); } }   /* DEV1163 */
        const float target = (held && !place && !s_closed1421[b]) ? 1.f : 0.f, step = dt / 0.35f;   /* MPVR_BOOK_TRIGGER_DEV1421 */   // the cover opens in the hand, closes on the table
        const float was = s_b[b].open; s_b[b].open += fmaxf(-step, fminf(step, target - s_b[b].open));
        if (was < 0.99f && s_b[b].open >= 0.99f) s_dirty = true;
    }
    // the pointing hand: the one the book is not following (it may hold the book as well)
    int hb = -1, hh = -1; for (int h = 0; h < 2; h++) if (s_held[h] >= 0) { hb = s_held[h]; hh = s_prim[hb] >= 0 ? s_prim[hb] : h; break; }
    g_bookHeld = hb >= 0;   // DEV276: the house menu behind takes no input while a book is in a hand
    int hover = -1; ::g_bookPtH1297 = -1;   /* MPVR_BOOK_POINTER_1297 */
    if (s_bookMenu1297 && (g_cmNativePage.identity != s_menuId1297 || g_cmNativePage.count != s_menuN1297)) { if (g_cmNativePage.identity != s_menuId1297) s_menuFirst1297 = 0; s_menuId1297 = g_cmNativePage.identity; s_menuN1297 = g_cmNativePage.count; s_dirty = true; }
    if (hb >= 0 && s_b[hb].open >= 0.99f && inputAllowed) {
        const int ph = 1 - hh; const HostHand& p = sf.hand[ph];
        if (p.valid) {
            const float* m = s_curM[hb];
            const float* q = p.quat; const float f[3] = {-(2 * (q[0] * q[2] + q[1] * q[3])), -(2 * (q[1] * q[2] - q[0] * q[3])), -(1 - 2 * (q[0] * q[0] + q[1] * q[1]))};
            const float* Y = m + 4; const float den = f[0] * Y[0] + f[1] * Y[1] + f[2] * Y[2];
            float O[3]; for (int k = 0; k < 3; k++) O[k] = m[12 + k] + Y[k] * kPageY;
            if (fabsf(den) > 1e-4f) {
                const float t = ((O[0] - p.pos[0]) * Y[0] + (O[1] - p.pos[1]) * Y[1] + (O[2] - p.pos[2]) * Y[2]) / den;
                if (t > 0.f && t < 1.2f) {
                    float P[3]; for (int k = 0; k < 3; k++) P[k] = p.pos[k] + f[k] * t - O[k];
                    const float lx = P[0] * m[0] + P[1] * m[1] + P[2] * m[2], lz = P[0] * m[8] + P[1] * m[9] + P[2] * m[10];
                    const int px = (int)((lx + kHalfW) / (2 * kHalfW) * kTexW), py = (int)((lz + kHalfH) / (2 * kHalfH) * kTexH);
                    if (px >= 0 && px < kTexW && py >= 0 && py < kTexH) {
                        ::g_bookPtH1297 = ph; for (int k = 0; k < 3; k++) ::g_bookHit1297[k] = p.pos[k] + f[k] * t;   /* MPVR_BOOK_POINTER_1297 */
                        Book& bk = s_b[cb(hb)];
                        if (s_bookMenu1297) { if (in(kSet1427, px, py)) hover = 70; else if (!g_cmNativePage.root && in(kPrev, px, py)) hover = 71; else if (g_cmNativePage.count > 10 && in(kNext, px, py)) hover = 72; else for (int i = s_menuFirst1297; i < g_cmNativePage.count && i < s_menuFirst1297 + 10; i++) if (in(row_rect(i - s_menuFirst1297), px, py)) hover = 200 + i; }   /* MPVR_BOOK_MENU_1297 */
                        else if (s_bookSet1427) { if (in(kSet1427, px, py)) hover = 50; } else if (!(hb == 0 && s_secret) && in(kSet1427, px, py)) hover = 50; else if (in(kPrev, px, py)) hover = 1; else if (in(kNext, px, py)) hover = 2; else if (in(kStart, px, py)) hover = 3; else if (in(kReplay, px, py)) hover = 4; else if (in(kDelete, px, py)) hover = 5; else if (s_vid.n >= 2 && in({28, 444, 356, 472}, px, py)) { const int k = (px - 28) / 112; if (k < s_vid.n) hover = 6 + k; }
                        else if (!(hb == 0 && s_secret) && in(kLsr1296[0], px, py)) hover = 60; else if (!(hb == 0 && s_secret) && in(kLsr1296[1], px, py)) hover = 61; else if (!(hb == 0 && s_secret) && in(kLsr1296[2], px, py)) hover = 62;   /* MPVR_BOOK_LSR_1296 */
                        else for (int i = 0; i < (int)bk.ch.size() && i < 10; i++) if (in(row_rect(i), px, py)) hover = 100 + i;
                    }
                }
            }
            const bool tv = trigger_value(ph ? 5 : 4) > 0.6f;
            if (tv && !s_trigPrev[ph] && hover >= 0) {
                Book& bk = s_b[cb(hb)]; host_haptic(12);
                if (s_bookMenu1297 && hover >= 70) {   /* MPVR_BOOK_MENU_1297: the game's own rows */
                    if (hover == 70) { s_bookMenu1297 = false; LOG("MPVR_BOOK_MENU_1297: back to the chapters"); }
                    else if (hover == 71) { if (now_s() - s_menuT1297 > 0.4) { s_menuT1297 = now_s(); cinemenu_bridge::request(g_cmNativePage, 0, cinemenu_bridge::Back); LOG("MPVR_BOOK_MENU_1297: BACK on the page %s", g_cmNativePage.heading); } }
                    else if (hover == 72) { s_menuFirst1297 = s_menuFirst1297 + 10 < g_cmNativePage.count ? s_menuFirst1297 + 10 : 0; }
                    else if (hover >= 200 && hover - 200 < g_cmNativePage.count && now_s() - s_menuT1297 > 0.4) { const int i = hover - 200; const auto& w = g_cmNativePage.rows[i];
                        if (g_cmNativePage.root && ::next1339() >= 0 && strcasestr(w.label, "resume")) ::next1339_go("the book's game menu");
                        else if (g_cmNativePage.root && g_cmPlayed && !g_cmChapterDone && strcasestr(w.label, "resume")) { ::g_bookBack1296 = now_s(); LOG("MPVR_BOOK_MENU_1297: Resume Game: back to the paused game"); }
                        else if (w.enabled) { s_menuT1297 = now_s(); const bool ok = cinemenu_bridge::request(g_cmNativePage, i, cinemenu_bridge::Select); LOG("MPVR_BOOK_MENU_1297: row %d \"%s\" on the page %s: %s", i, w.label, g_cmNativePage.root ? "MAIN" : g_cmNativePage.heading, ok ? "chosen" : "NOT TAKEN"); }
                        else LOG("MPVR_BOOK_MENU_1297: row %d \"%s\" is off in the game", i, w.label); }
                    s_dirty = true; }
                else if (hover == 50) { s_bookSet1427 = !s_bookSet1427; s_dirty = true; LOG("MPVR_BOOK_SETTINGS_PAGE_DEV1431: the settings page of the book %s", s_bookSet1427 ? "OPEN" : "closed"); }
                else if (hb == 0 && s_secret) { if (hover == 1) s_secret = false; else if (hover >= 100 && hover < 101) s_secretSel = 0;   /* MPVR_NO_MIROVA_DEV1463: Mirova is not part of the Max Payne app */ else if (hover == 3 && false && secret_open()) {   /* MPVR_NO_ROSCOE_DEV1505 */ for (int mi = 0; mi < (int)(sizeof kMissions / sizeof *kMissions); mi++) if (!strcmp(kMissions[mi].id, "part1_level1b")) { const bool ok = mission_dev::map_available((unsigned)mi) && mission_dev::request_start(mi); LOG("MPVR_ROSCOE_DEV1020: the secret level -> %s", ok ? "requested" : "not available"); if (ok) { ::g_roscoeMode = true; ::g_roscoeArmed = true; ::armory_mission_start(); } break; } } s_dirty = true; }   /* DEV1008 */
                else if (hover == 1) { if (bk.page > 0) bk.page--; else if (hb == 0 && s_part > 0) { s_part--; s_b[s_part].page = (int)s_b[s_part].ch.size() - 1; } s_dirty = true; }   // DEV436: on to the part before
                else if (hover == 2) { if (bk.page + 1 < (int)bk.ch.size()) bk.page++; else if (hb == 0 && s_part < 2) { s_part++; s_b[s_part].page = 0; } else if (false && hb == 0) s_secret = true;   /* MPVR_NO_ROSCOE_DEV1505 */ s_dirty = true; }   // DEV436: on to the next part
                else if (hover >= 100) { bk.page = hover - 100; s_dirty = true; }
                else if (hover == 3 && unlocked(cb(hb), bk.page)) {
                    const int idx = bk.ch[bk.page];
                    ::g_roscoeMode = false; const bool ok = mission_dev::map_available((unsigned)idx) && mission_dev::request_start(idx);
                    LOG("MPVR_BOOKS_DEV246: START %s -> %s", kMissions[idx].id, ok ? "requested" : "not available");
                    if (ok) ::armory_mission_start();   // DEV344
                }
                else if (hover >= 60 && hover <= 62) {   /* MPVR_BOOK_LSR_1296 MPVR_BOOK_MENU_1297: through the game's own menu */
                    if (hover == 62) { if (::next1339() >= 0) ::next1339_go("the book"); else if (g_cmPlayed && !g_cmChapterDone) { ::g_bookBack1296 = now_s(); LOG("MPVR_BOOK_MENU_1297: RESUME: back to the paused game"); } else { s_bookMenu1297 = true; if (!g_cmNativePage.root) cinemenu_bridge::request(g_cmNativePage, 0, cinemenu_bridge::Back); else menu_pick1297("resume"); } }
                    else { s_bookMenu1297 = true; s_menuN1297 = -1; if (g_cmNativePage.root) menu_pick1297(hover == 60 ? "load" : "save"); else LOG("MPVR_BOOK_MENU_1297: %s: the game shows the page %s, the book shows it", hover == 60 ? "LOAD" : "SAVE", g_cmNativePage.heading); }
                    host_haptic(30); s_dirty = true; }
                else if (hover == 4 && s_vid.state == 2) s_replay = true;
                else if (hover >= 6 && hover <= 8 && hover - 6 < s_vid.n) { s_vidSel = hover - 6; s_dirty = true; }   // DEV300
                else if (hover == 5 && s_vid.state == 2) { if (s_delArm > 0.0 && now_s() - s_delArm < 4.0) { s_delNow = true; s_delArm = -1.0; } else { s_delArm = now_s(); } s_dirty = true; }
            }
            s_trigPrev[ph] = tv;
        }
    }
    { ::g_bookBoardOn1427 = false; if (hb >= 0 && s_bookSet1427 && s_b[hb].open >= 0.99f) {   /* MPVR_BOOK_SETTINGS_DEV1427: past the book's top edge, in its plane */
        const float* m = s_curM[hb]; float A[3][3]; for (int a = 0; a < 3; a++) { float l = 0.f; for (int k = 0; k < 3; k++) l += m[a * 4 + k] * m[a * 4 + k]; l = sqrtf(fmaxf(l, 1e-12f)); for (int k = 0; k < 3; k++) A[a][k] = m[a * 4 + k] / l; }
        const float S = 0.35f; float c[3], Rt[9], Rs[9], ps[3]; for (int k = 0; k < 3; k++) c[k] = m[12 + k] + A[1][k] * (kThick + 0.004f) - A[2][k] * 0.0171f;   /* MPVR_BOOK_SET_1293: above the spine */   /* MPVR_BOOK_SETTINGS_PAGE_DEV1431: on the spread, above < CHAPTERS */
        for (int r = 0; r < 3; r++) for (int a = 0; a < 3; a++) Rt[r * 3 + a] = A[a][r]; track_to_scene(Rt, c, Rs, ps); to_m4(Rs, ps, S, ::g_bookBoardM1427); ::g_bookBoardOn1427 = true; } }
    if (hover != s_hover || (hb >= 0 ? hb : -1) != s_hoverBook) { s_hover = hover; s_hoverBook = hover >= 0 ? hb : -1; s_dirty = true; }
    if (s_delArm > 0.0 && now_s() - s_delArm >= 4.0) { s_delArm = -1.0; s_dirty = true; }
    if (s_delNow) {   // DEV263: the video of the shown chapter goes (the playback is closed first); the page then says NOT RECORDED YET and the next firefight records again
        s_delNow = false; chapvid::play_stop();
        int ids[16]; const int n = s_vidChapter >= 0 ? gun_enc_list(s_vidChapter, ids, 16) : 0;
        (void)n; (void)ids; { const std::string p = s_vid.path; if (!p.empty() && chapvid::file_ok(p)) { remove(p.c_str()); LOG("MPVR_CHAPVIDEO_DEV256: VIDEO DELETED %s", p.c_str()); } }   // DEV300: only the shown firefight
        s_dirty = true;
    }
    if (s_dirty && hb >= 0 && s_b[hb].open >= 0.99f) { render_spread(hb); s_dirty = false; }
    else if (s_dirty && hb < 0) s_dirty = false;
    {   // DEV256: the screen of the open book plays the video of the shown chapter (looping); closing the book closes the video
        const bool show = hb >= 0 && s_b[hb].open >= 0.99f && s_vid.state == 2;
        s_vidBook = show ? hb : -1;
        if ((show || !::g_tvVideo1338) && chapvid::play_tick(show ? s_vid.path : std::string(), s_replay && show)) s_dirty = true;   // an error appeared: the page says so
        s_replay = false;
    }
}

static void draw_book(const HostStereoFrame& sf, int eye, const float* vpScene, int b) {
    const int h = (s_held[0] == b || s_held[1] == b) ? (s_prim[b] >= 0 ? s_prim[b] : (s_held[0] == b ? 0 : 1)) : -1;
    if (h < 0 && on_body1352()) return;   /* MPVR_BODY_ITEMS_1352 */
    float m[16], vp[16];
    if (h >= 0 && sf.hand[h].valid) { memcpy(m, s_curM[b], 64); cinemenu_scene::eye_matrix(sf.eye[eye], vp); }
    else { rest_m(b, m); memcpy(vp, vpScene, 64); }
    float hm[16], ml[16]; hinge_m(s_b[b].open, hm); mul(m, hm, ml);
    glUseProgram(s_prog); glBindVertexArray(s_vao); glUniformMatrix4fv(u_vp, 1, GL_FALSE, vp);
    glActiveTexture(GL_TEXTURE0); glBindSampler(0, 0); glBindTexture(GL_TEXTURE_2D, s_leather); glUniform1i(u_lt, 0); glUniform3fv(u_tint, 1, kTint[cb(b)]);
    glUniformMatrix4fv(u_m, 1, GL_FALSE, m); glDrawArrays(GL_TRIANGLES, s_range[b][0][0], s_range[b][0][1]);
    glUniformMatrix4fv(u_m, 1, GL_FALSE, ml); glDrawArrays(GL_TRIANGLES, s_range[b][1][0], s_range[b][1][1]);
    if (s_cover1424) { glUseProgram(s_tprog); glBindVertexArray(s_tvao); glUniformMatrix4fv(u_tvp, 1, GL_FALSE, vp); glUniform1i(u_tt, 0); glUniformMatrix4fv(u_tm, 1, GL_FALSE, ml);   /* MPVR_BOOK_COVER_DEV1424 */
        glBindTexture(GL_TEXTURE_2D, s_cover1424); glDrawArrays(GL_TRIANGLES, 12, 12); glUseProgram(s_prog); glBindVertexArray(s_vao); glBindTexture(GL_TEXTURE_2D, s_leather); }
    if (h >= 0 && s_b[b].open >= 0.99f) {
        glUseProgram(s_tprog); glBindVertexArray(s_tvao); glUniformMatrix4fv(u_tvp, 1, GL_FALSE, vp); glUniform1i(u_tt, 0);
        glUniformMatrix4fv(u_tm, 1, GL_FALSE, m); glBindTexture(GL_TEXTURE_2D, s_spread); glDrawArrays(GL_TRIANGLES, 0, 6);
        glDrawArrays(GL_TRIANGLES, 6, 6);   // left page: same matrix (the left part is flat when open)
        if (b == s_vidBook) {   // DEV256: the video on the 2D screen (px 28..356 wide, 8:5, from the top of the screen frame), just above the page
            const float x0 = -kHalfW + 0.004f, kx = (kHalfW - 0.007f) / 384.f, z0 = -kHalfH + 0.001f, kz = (2 * kHalfH - 0.002f) / 552.f;
            const float rect[4] = {x0 + 28 * kx, x0 + 356 * kx, z0 + 163.5f * kz, z0 + 368.5f * kz};
            chapvid::draw_picture(vp, m, rect, kPageY + 0.0008f);
        }
    }
}
static void draw(const HostStereoFrame& sf, int eye, const float* vpScene) {
    if (!init()) return;
    if (eye == 0) chapvid::upload();   // DEV256: the newest video picture
    GLint prevProg, prevVao, prevTex, prevAct, prevSamp; glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevAct); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_SAMPLER_BINDING, &prevSamp);
    const GLboolean cull = glIsEnabled(GL_CULL_FACE), blend = glIsEnabled(GL_BLEND);
    glDisable(GL_CULL_FACE); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    draw_book(sf, eye, vpScene, 0);   // DEV436: one book
    (blend ? glEnable : glDisable)(GL_BLEND); (cull ? glEnable : glDisable)(GL_CULL_FACE);
    glBindSampler(0, prevSamp); glBindTexture(GL_TEXTURE_2D, prevTex); glActiveTexture(prevAct);
    glBindVertexArray(prevVao); glUseProgram(prevProg);
}
}  // namespace menu_books

// settings.cpp (BOOK PLACEMENT EDITOR): 0 SAVE POSITION (all three books), 1 UNDO (the last placement, else the last saved state), 2 RESET (the default places)
void books_track_to_scene(const float* Rt, const float* pt, float* Rs, float* ps) { menu_books::track_to_scene(Rt, pt, Rs, ps); }   // DEV436: for the house Discman
void books_scene_to_track(const float* Rs, const float* ps, float* Rt, float* pt) { menu_books::scene_to_track(Rs, ps, Rt, pt); }
void books_action(int what) {
    using namespace menu_books;
    if (what == 0) save_poses();
    else if (what == 1) {
        if (!s_undo.empty()) { const Undo u = s_undo.back(); s_undo.pop_back(); memcpy(g_bookPose[u.b], u.p, 28); LOG("MPVR_BOOKS_DEV266: UNDO book %d", u.b + 1); }
        else { memcpy(g_bookPose, s_saved, sizeof g_bookPose); LOG("MPVR_BOOKS_DEV266: UNDO: back to the saved positions"); }
    } else if (what == 2) { memcpy(g_bookPose, kDefault, sizeof g_bookPose); s_undo.clear(); s_part = 0; save_poses();   /* DEV436: saved */ LOG("MPVR_BOOKS_DEV266: RESET to the default places (not saved until SAVE POSITION)"); }
}
/* MPVR_ONE_SECRET_DEV1505: one secret map (Roscoe Street) */

void books_home1223(int what) {   /* DEV1223: 0: the books' places now are their homes, 1: back to them (RESET) */
    using namespace menu_books; char p[600]; snprintf(p, sizeof p, "%s/mpvr_books_home.txt", g_root);
    if (what == 0) { if (FILE* f = fopen(p, "w")) { for (int b = 0; b < 3; b++) { for (int k = 0; k < 7; k++) fprintf(f, " %.5f", g_bookPose[b][k]); fprintf(f, "\n"); } fclose(f); } LOG("MPVR_PLACES_DEV1223: the books' places saved"); return; }
    FILE* f = fopen(p, "r"); if (!f) return; float v[3][7]; int n = 0; for (int b = 0; b < 3; b++) { int ok = 1; for (int k = 0; k < 7; k++) if (fscanf(f, "%f", &v[b][k]) != 1) ok = 0; n += ok; } fclose(f);
    if (n != 3) return; memcpy(g_bookPose, v, sizeof v); save_poses(); LOG("MPVR_PLACES_DEV1223: the books back on their saved places"); }
