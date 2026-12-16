extern bool g_classic936;   /* DEV944 */
// DEV308: the encounter strip (DEV package), low in the view, head-locked from the centre of both eyes, drawn in play with the VR hands
// (StopSceneFill), on top. While the ENCOUNTERS editor is shown: the scenes 1 / 2 / 3 of the chapter (the one being marked highlighted, how many
// enemies each has marked) and the buttons. While a recording is armed or running, and for a few seconds after it ended: which scene, how many of
// its marked enemies are down, the ones far away that no longer hold the video back, SAVED or why nothing was saved.
#pragma once

void gun_enc_counts(int* idx, int* marked, int* alive, int* nfar);   // gun.cpp (encounters.h): the running encounter (idx -1 none)
bool gun_enc_editor_info(int* sel, int tags[3], int* chapter);
const char* gun_enc_note();
bool gun_enc_hidden();   /* DEV929 */   // DEV309
const char* gun_ce_strip(char* l1, size_t n1, char* l2, size_t n2);   // DEV321 (char_editor.h): the hint, null while the CHARACTER EDITOR is not shown    // gun.cpp (encounters.h): false while the editor is not shown
struct CeLabel { float t[3]; char l1[44], l2[44]; int col; };   // DEV663: tracking space; col 0 white, 1 the selected, 2 waiting, 3 an original
extern CeLabel g_ceLabels[16]; extern int g_ceLabelN; bool gun_ce_active();
const char* armory_wiz_strip(char* l1, size_t n1, char* l2, size_t n2);   /* DEV987 */
const char* intro_strip(char* l1, size_t n1, char* l2, size_t n2);   /* DEV1005 */
namespace rec_badge {
constexpr int TW = 512, TH = 104;
static uint32_t px[TW * TH];
static GLuint tex, prog, vao;
static GLint u_c, u_r, u_u, u_eye, u_q, u_fov, u_blink;
static bool failed, editor;
static std::string shownKey;
static float head[3], hq[4];
static int kind;   // 0 none, 1 armed, 2 recording, 3 saving, 4 saved, 5 not saved, 6 editor only

static inline uint32_t rgba(int r, int g, int b, int a) { return uint32_t(r) | uint32_t(g) << 8 | uint32_t(b) << 16 | uint32_t(a) << 24; }
static void blend(int x, int y, int r, int g, int b, float a) {
    if (x < 0 || y < 0 || x >= TW || y >= TH || a <= 0.f) return;
    uint32_t& d = px[y * TW + x];
    const float da = float(d >> 24) / 255.f, oa = a + da * (1.f - a);
    if (oa <= 0.f) return;
    auto ch = [&](int s, int sh) { return int((s * a + float((d >> sh) & 255) * da * (1.f - a)) / oa + .5f); };
    d = rgba(ch(r, 0), ch(g, 8), ch(b, 16), int(oa * 255.f + .5f));
}
static void box(int x0, int y0, int x1, int y1, int r, int g, int b, float a) { for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) blend(x, y, r, g, b, a); }
static void text(float x, int y, float scale, int r, int g, int b, const char* s) {   // the wrist HUD's menu font
    const auto& at = menu_font::atlas();
    for (const char* p = s; *p;) {
        const int gl = menu_font::glyph(menu_font::next(p)), gx = (gl % 16) * 32, gy = (gl / 16) * 36;
        const int w = int(ceilf(32 * scale)), h = int(ceilf(36 * scale));
        for (int dy = 0; dy < h; dy++) for (int dx = 0; dx < w; dx++) {
            const float sx0 = dx / scale, sx1 = (dx + 1) / scale, sy0 = dy / scale, sy1 = (dy + 1) / scale;
            float sum = 0.f; int cnt = 0;
            for (int sy = int(sy0); sy < int(ceilf(sy1)) && sy < 36; sy++) for (int sx = int(sx0); sx < int(ceilf(sx1)) && sx < 32; sx++) { sum += at[(gy + sy) * kMenuAtlasW + gx + sx]; cnt++; }
            if (cnt) blend(int(x) + dx, y + dy, r, g, b, sum / cnt / 255.f);
        }
        x += kMenuAdvances[gl] * scale;
        if (x > TW - 8) break;
    }
}
static void redraw(int k, bool ed, int sel, const int* tags, const char* line1, const char* line2, const char* hint) {
    for (int i = 0; i < TW * TH; i++) px[i] = 0;
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {   // dark rounded strip
        const float rx = x < 12 ? 12.f - x : x > TW - 13 ? float(x - (TW - 13)) : 0.f, ry = y < 12 ? 12.f - y : y > TH - 13 ? float(y - (TH - 13)) : 0.f;
        if (sqrtf(rx * rx + ry * ry) <= 12.f) blend(x, y, 10, 10, 12, .74f);
    }
    if (ed) for (int i = 0; i < 3; i++) {   // the scenes: the one being marked is red
        const int x0 = 12 + i * 164, x1 = x0 + 156; const bool on = sel == i + 1;
        box(x0, 6, x1, 30, on ? 150 : 40, on ? 25 : 40, on ? 20 : 44, .95f);
        char b[32]; snprintf(b, sizeof b, "SCENE %d  (%d)", i + 1, tags[i]); text(x0 + 10, 9, .5f, 240, 240, 240, b);
    }
    int r = 230, g = 40, b = 35;   // recording: red
    if (k == 1) { r = 245; g = 170; b = 40; } else if (k == 4) { r = 70; g = 220; b = 90; } else if (k == 5 || k == 6) { r = 170; g = 170; b = 175; }
    const int y1 = ed ? 36 : 14;
    if (k != 6) for (int y = 0; y < 22; y++) for (int x = 0; x < 22; x++) { const float d = sqrtf((x - 10.5f) * (x - 10.5f) + (y - 10.5f) * (y - 10.5f)); if (d < 10.f) blend(14 + x, y1 + 2 + y, r, g, b, d > 9.f ? 10.f - d : 1.f); }   // the dot
    text(k != 6 ? 46 : 16, y1, .58f, r, g, b, line1);
    text(k != 6 ? 46 : 16, y1 + 26, .46f, 225, 225, 228, line2);
    if (hint[0]) text(16, TH - 20, .4f, 160, 160, 170, hint);
}
static bool gl_init() {
    if (prog || failed) return prog != 0;
    const char* vs = R"(#version 300 es
uniform vec3 uC,uR,uU,uEye; uniform vec4 uQ; uniform vec2 uFov; out vec2 vT;
vec3 rot(vec4 q, vec3 v){ return v+2.0*cross(q.xyz,cross(q.xyz,v)+q.w*v); }
void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0);
  vT=vec2(a.x*0.5+0.5,0.5-a.y*0.5); vec3 q=rot(uQ,uC+uR*a.x+uU*a.y-uEye); gl_Position=vec4(q.xy/uFov,0.0,-q.z); })";
    const char* fs = R"(#version 300 es
precision mediump float; in vec2 vT; uniform sampler2D uT; uniform float uBlink; out vec4 o;
void main(){ vec4 c=texture(uT,vT); if(vT.x<0.09) c.a*=uBlink; o=c; })";
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
    GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { glDeleteProgram(p); failed = true; LOG("MPVR_REC_BADGE_DEV308: shader failed, no strip"); return false; }
    prog = p; u_c = glGetUniformLocation(p, "uC"); u_r = glGetUniformLocation(p, "uR"); u_u = glGetUniformLocation(p, "uU"); u_eye = glGetUniformLocation(p, "uEye");
    u_q = glGetUniformLocation(p, "uQ"); u_fov = glGetUniformLocation(p, "uFov"); u_blink = glGetUniformLocation(p, "uBlink");
    glGenVertexArrays(1, &vao);
    glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, TW, TH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    return true;
}
// Once per game frame (both eyes known): what the strip says now, and the head pose it hangs from.
static void frame(const HostStereoFrame& sf) {
    { if (::g_classic936) { kind = 0; return; } }   /* DEV944: no REC strip in CLASSIC */
    for (int k = 0; k < 3; k++) head[k] = 0.5f * (sf.eye[0].pos[k] + sf.eye[1].pos[k]);
    memcpy(hq, sf.eye[0].quat, 16);
    int idx = -1, m = 0, a = 0, nfar = 0; gun_enc_counts(&idx, &m, &a, &nfar);
    int sel = 1, tags[3] = {0, 0, 0}, chap = -1; editor = gun_enc_editor_info(&sel, tags, &chap);
    char c1[96], c2[128]; const char* ceHint = intro_strip(c1, sizeof c1, c2, sizeof c2); if (!ceHint) ceHint = armory_wiz_strip(c1, sizeof c1, c2, sizeof c2); if (!ceHint) ceHint = gun_ce_strip(c1, sizeof c1, c2, sizeof c2);   // DEV321
    const double t = now_s(); char l1[96] = "", l2[128] = "";
    const int encIdx = chapvid::s_active ? chapvid::s_idx : idx;
    if (chapvid::s_active && chapvid::s_stopAt > 0.0) { kind = 3; snprintf(l1, sizeof l1, "REC  SCENE %d", encIdx); snprintf(l2, sizeof l2, "ALL MARKED ENEMIES DOWN - SAVING..."); }
    else if (chapvid::s_active && chapvid::s_encOn) {
        kind = 2; snprintf(l1, sizeof l1, "REC  SCENE %d   KILLED %d / %d", encIdx, m - a, m);
        if (m == 0) { snprintf(l1, sizeof l1, "REC  SCENE %d", encIdx); snprintf(l2, sizeof l2, "NO MARKED ENEMY: IT ENDS 6 S AFTER THE LAST KILL"); }   /* MPVR_REC_UNMARKED_1234 */
        else if (nfar > 0) snprintf(l2, sizeof l2, "%d MARKED FAR AWAY: NOT WAITED FOR", nfar); else snprintf(l2, sizeof l2, "KILL EVERY MARKED ENEMY TO SAVE THE VIDEO");
    }
    else if (chapvid::s_active) { kind = 1; snprintf(l1, sizeof l1, "REC ARMED  SCENE %d   %d MARKED", encIdx, m); snprintf(l2, sizeof l2, "%s", m > 0 ? "THE VIDEO STARTS WITH THE FIRST MARKED KILL" : "NO MARKED ENEMY HERE: THE FIRST KILL STARTS IT"); }   /* MPVR_REC_UNMARKED_1234 */
    else if (chapvid::s_resKind == 1 && t - chapvid::s_resT < 6.0) { kind = 4; snprintf(l1, sizeof l1, "VIDEO SAVED  SCENE %d", chapvid::s_resIdx); snprintf(l2, sizeof l2, "IT PLAYS IN THE CHAPTER BOOK"); }
    else if (chapvid::s_resKind == 2 && t - chapvid::s_resT < 8.0) {
        kind = 5; snprintf(l1, sizeof l1, "NOT SAVED  SCENE %d", chapvid::s_resIdx);
        snprintf(l2, sizeof l2, "%s", chapvid::s_resWhy ? chapvid::s_resWhy : ""); for (char* c = l2; *c; c++) if (*c >= 'a' && *c <= 'z') *c -= 32;
    }
    else if (ceHint) { kind = 6; editor = false; snprintf(l1, sizeof l1, "%s", c1); snprintf(l2, sizeof l2, "%s", c2); }   // DEV321
    else if (editor) {
        kind = 6; snprintf(l1, sizeof l1, "MARKING SCENE %d   %d ENEMIES MARKED", sel, tags[sel >= 1 && sel <= 3 ? sel - 1 : 0]);
        const char* note = gun_enc_note();
        snprintf(l2, sizeof l2, "%s", note ? note : chap < 0 ? "NO CHAPTER KNOWN: START IT FROM A BOOK" : "POINT AT AN ENEMY AND PRESS X");
    }
    else kind = 0;
    if (kind != 6 && !editor) { static int was = 0; if (kind && kind != was) LOG("MPVR_NO_REC_STRIP_DEV1594: not shown: %s / %s", l1, l2); was = kind; kind = 0; }   /* the recording runs unseen; the strip only with the ENCOUNTER EDITOR */
    if (gun_enc_hidden() && kind != 6) kind = 0;   /* DEV929: right stick x3: nothing on the screen */
    if (!kind) return;
    const char* hint = kind == 6 && ceHint ? ceHint : editor ? "X MARK  Y UNDO/HOLD DELETE  B START LINE  L NEXT  R X3 HIDE" : "";
    const std::string key = std::to_string(kind) + (editor ? "E" : "") + std::to_string(sel) + std::to_string(tags[0]) + "," + std::to_string(tags[1]) + "," + std::to_string(tags[2]) + l1 + "|" + l2;
    if (key != shownKey && gl_init()) {
        shownKey = key; redraw(kind, editor, sel, tags, l1, l2, hint);
        GLint pt, pa, pp; glGetIntegerv(GL_TEXTURE_BINDING_2D, &pt); glGetIntegerv(GL_UNPACK_ALIGNMENT, &pa); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pp);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glBindTexture(GL_TEXTURE_2D, tex); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, TW, TH, GL_RGBA, GL_UNSIGNED_BYTE, px);
        glPixelStorei(GL_UNPACK_ALIGNMENT, pa); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pp); glBindTexture(GL_TEXTURE_2D, pt);
        if (kind != 6) LOG("MPVR_REC_BADGE_DEV308: %s / %s", l1, l2);
    }
}
// DEV663: the CHARACTER EDITOR's labels over the enemies: a 2 x 8 atlas, redrawn when a cell's text changes
constexpr int LCW = 256, LCH = 64, LTW = LCW * 2, LTH = LCH * 8;
static GLuint ltex, lprog; static bool lfail; static GLint lu_c, lu_r, lu_u, lu_eye, lu_q, lu_fov, lu_uv; static std::string lkey[16];
static uint32_t lcell[LCW * LCH];
static void ltext(int x0, int y, float scale, int r, int g, int b, const char* s) {
    const auto& at = menu_font::atlas(); float x = (float)x0;
    for (const char* p = s; *p;) { const int gl = menu_font::glyph(menu_font::next(p)), gx = (gl % 16) * 32, gy = (gl / 16) * 36; const int w = int(ceilf(32 * scale)), h = int(ceilf(36 * scale));
        for (int dy = 0; dy < h; dy++) for (int dx = 0; dx < w; dx++) { const int X = int(x) + dx, Y = y + dy; if (X < 0 || Y < 0 || X >= LCW || Y >= LCH) continue; float sum = 0.f; int cnt = 0; for (int sy = int(dy / scale); sy < int(ceilf((dy + 1) / scale)) && sy < 36; sy++) for (int sx = int(dx / scale); sx < int(ceilf((dx + 1) / scale)) && sx < 32; sx++) { sum += at[(gy + sy) * kMenuAtlasW + gx + sx]; cnt++; }
            if (!cnt) continue; const float a = sum / cnt / 255.f; uint32_t& d = lcell[Y * LCW + X]; const int dr = d & 255, dg = (d >> 8) & 255, db = (d >> 16) & 255; d = rgba(int(dr + (r - dr) * a), int(dg + (g - dg) * a), int(db + (b - db) * a), 215); }
        x += kMenuAdvances[gl] * scale; if (x > LCW - 6) break; }
}
static bool lgl_init() {
    if (lprog || lfail) return lprog != 0;
    const char* vs = R"(#version 300 es
uniform vec3 uC,uR,uU,uEye; uniform vec4 uQ; uniform vec2 uFov; out vec2 vT;
vec3 rot(vec4 q, vec3 v){ return v+2.0*cross(q.xyz,cross(q.xyz,v)+q.w*v); }
void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0);
  vT=vec2(a.x*0.5+0.5,0.5-a.y*0.5); vec3 q=rot(uQ,uC+uR*a.x+uU*a.y-uEye); gl_Position=vec4(q.xy/uFov,0.0,-q.z); })";
    const char* fs = R"(#version 300 es
precision mediump float; in vec2 vT; uniform sampler2D uT; uniform vec4 uUV; out vec4 o;
void main(){ o=texture(uT,uUV.xy+vT*uUV.zw); })";
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
    GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f); GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { glDeleteProgram(p); lfail = true; LOG("MPVR_CE_LABELS_DEV663: shader failed, no labels"); return false; }
    lprog = p; lu_c = glGetUniformLocation(p, "uC"); lu_r = glGetUniformLocation(p, "uR"); lu_u = glGetUniformLocation(p, "uU"); lu_eye = glGetUniformLocation(p, "uEye"); lu_q = glGetUniformLocation(p, "uQ"); lu_fov = glGetUniformLocation(p, "uFov"); lu_uv = glGetUniformLocation(p, "uUV");
    if (!vao) glGenVertexArrays(1, &vao);
    glGenTextures(1, &ltex); glBindTexture(GL_TEXTURE_2D, ltex); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, LTW, LTH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); LOG("MPVR_CE_LABELS_DEV663: ready");
    return true;
}
static void labels(const HostStereoEye& eye) {
    if (!gun_ce_active() || g_ceLabelN <= 0) return;
    GLint prevProg, prevVao, prevTex, prevAct, prevSamp; glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao); glGetIntegerv(GL_ACTIVE_TEXTURE, &prevAct); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_SAMPLER_BINDING, &prevSamp);
    if (!lgl_init()) { glActiveTexture(prevAct); return; }
    const GLboolean depth = glIsEnabled(GL_DEPTH_TEST), bl = glIsEnabled(GL_BLEND), cull = glIsEnabled(GL_CULL_FACE); GLboolean mask; glGetBooleanv(GL_DEPTH_WRITEMASK, &mask);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDepthMask(GL_FALSE); glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    glUseProgram(lprog); glBindVertexArray(vao); glBindSampler(0, 0); glBindTexture(GL_TEXTURE_2D, ltex);
    const float ex[3] = {1.f, 0.f, 0.f}, ey[3] = {0.f, 1.f, 0.f}; const float* q = eye.quat; auto rt = [&](const float* v, float* o) { const float x = q[0], y = q[1], z = q[2], w = q[3]; const float c1[3] = {y * v[2] - z * v[1] + w * v[0], z * v[0] - x * v[2] + w * v[1], x * v[1] - y * v[0] + w * v[2]}; o[0] = v[0] + 2.f * (y * c1[2] - z * c1[1]); o[1] = v[1] + 2.f * (z * c1[0] - x * c1[2]); o[2] = v[2] + 2.f * (x * c1[1] - y * c1[0]); };
    float R[3], U[3]; rt(ex, R); rt(ey, U); const float qi[4] = {-q[0], -q[1], -q[2], q[3]}; glUniform3fv(lu_eye, 1, eye.pos); glUniform4fv(lu_q, 1, qi); glUniform2f(lu_fov, eye.tanX, eye.tanY);
    for (int i = 0; i < g_ceLabelN && i < 16; i++) { const CeLabel& L = g_ceLabels[i]; std::string key = std::to_string(L.col) + L.l1 + "|" + L.l2;
        if (key != lkey[i]) { lkey[i] = key; const uint32_t bg = L.col == 1 ? rgba(120, 90, 10, 215) : L.col == 2 ? rgba(90, 40, 10, 215) : L.col == 3 ? rgba(45, 45, 50, 215) : rgba(12, 12, 16, 215); for (uint32_t& c : lcell) c = bg; ltext(8, 8, 0.48f, 245, 245, 245, L.l1); ltext(8, 36, 0.42f, 215, 215, 220, L.l2);
            GLint pa, pp; glGetIntegerv(GL_UNPACK_ALIGNMENT, &pa); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pp); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexSubImage2D(GL_TEXTURE_2D, 0, (i % 2) * LCW, (i / 2) * LCH, LCW, LCH, GL_RGBA, GL_UNSIGNED_BYTE, lcell); glPixelStorei(GL_UNPACK_ALIGNMENT, pa); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pp); }
        const float d[3] = {L.t[0] - eye.pos[0], L.t[1] - eye.pos[1], L.t[2] - eye.pos[2]}, dist = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), hw = fmaxf(0.10f, fminf(1.2f, dist * 0.085f)), hh = hw * LCH / LCW; float r[3], u[3]; for (int k = 0; k < 3; k++) { r[k] = R[k] * hw; u[k] = U[k] * hh; }
        glUniform3fv(lu_c, 1, L.t); glUniform3fv(lu_r, 1, r); glUniform3fv(lu_u, 1, u); glUniform4f(lu_uv, (float)(i % 2) * 0.5f, (float)(i / 2) * 0.125f, 0.5f, 0.125f); glDrawArrays(GL_TRIANGLES, 0, 6); }
    (depth ? glEnable : glDisable)(GL_DEPTH_TEST); (bl ? glEnable : glDisable)(GL_BLEND); (cull ? glEnable : glDisable)(GL_CULL_FACE); glDepthMask(mask);
    glBindSampler(0, prevSamp); glBindTexture(GL_TEXTURE_2D, prevTex); glActiveTexture(prevAct); glBindVertexArray(prevVao); glUseProgram(prevProg);
}
static void draw(const HostStereoEye& eye) {
    if (!kind || !gl_init()) return;
    auto rot = [](const float* q, const float* v, float* o) {   // q * v
        const float x = q[0], y = q[1], z = q[2], w = q[3];
        const float c1[3] = {y * v[2] - z * v[1] + w * v[0], z * v[0] - x * v[2] + w * v[1], x * v[1] - y * v[0] + w * v[2]};
        o[0] = v[0] + 2.f * (y * c1[2] - z * c1[1]); o[1] = v[1] + 2.f * (z * c1[0] - x * c1[2]); o[2] = v[2] + 2.f * (x * c1[1] - y * c1[0]);
    };
    const float off[3] = {0.f, -0.30f, -1.2f}, rx[3] = {0.28f, 0.f, 0.f}, uy[3] = {0.f, 0.28f * TH / TW, 0.f};
    float c[3], r[3], u[3]; rot(hq, off, c); rot(hq, rx, r); rot(hq, uy, u); for (int k = 0; k < 3; k++) c[k] += head[k];
    const float qi[4] = {-eye.quat[0], -eye.quat[1], -eye.quat[2], eye.quat[3]};
    GLint prevProg, prevVao, prevTex, prevAct, prevSamp; glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevAct); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_SAMPLER_BINDING, &prevSamp);
    const GLboolean depth = glIsEnabled(GL_DEPTH_TEST), blend = glIsEnabled(GL_BLEND), cull = glIsEnabled(GL_CULL_FACE); GLboolean mask; glGetBooleanv(GL_DEPTH_WRITEMASK, &mask);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDepthMask(GL_FALSE); glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    glUseProgram(prog); glBindVertexArray(vao); glBindSampler(0, 0); glBindTexture(GL_TEXTURE_2D, tex);
    glUniform3fv(u_c, 1, c); glUniform3fv(u_r, 1, r); glUniform3fv(u_u, 1, u); glUniform3fv(u_eye, 1, eye.pos); glUniform4fv(u_q, 1, qi); glUniform2f(u_fov, eye.tanX, eye.tanY);
    glUniform1f(u_blink, kind == 2 || kind == 3 ? (fmod(now_s(), 1.0) < 0.6 ? 1.f : 0.25f) : 1.f);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    (depth ? glEnable : glDisable)(GL_DEPTH_TEST); (blend ? glEnable : glDisable)(GL_BLEND); (cull ? glEnable : glDisable)(GL_CULL_FACE); glDepthMask(mask);
    glBindSampler(0, prevSamp); glBindTexture(GL_TEXTURE_2D, prevTex); glActiveTexture(prevAct); glBindVertexArray(prevVao); glUseProgram(prevProg);
}
}  // namespace rec_badge
// DEV681: the board over the workbench: its text, a quad in the scene
void house_board_draw(const float* vp, const float* c, const float* r, const float* u, const char* text) {
    constexpr int BW = 512, BH = 320; static uint32_t bpx[BW * BH]; static GLuint btex, bprog, bvao; static GLint bu_vp, bu_c, bu_r, bu_u; static bool bfail; static std::string bkey; if (bfail) return;
    GLint pProg, pVao, pTex, pAct, pSamp; glGetIntegerv(GL_CURRENT_PROGRAM, &pProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ACTIVE_TEXTURE, &pAct); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex); glGetIntegerv(GL_SAMPLER_BINDING, &pSamp);
    if (!bprog) { const char* vs = R"(#version 300 es
uniform mat4 uVp; uniform vec3 uC,uR,uU; out vec2 vT;
void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0); vT=vec2(a.x*0.5+0.5,0.5-a.y*0.5); gl_Position=uVp*vec4(uC+uR*a.x+uU*a.y,1.0); })"; const char* fs = R"(#version 300 es
precision mediump float; in vec2 vT; uniform sampler2D uT; out vec4 o; void main(){ o=texture(uT,vT); })";
        GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f); GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f); GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
        if (!ok) { glDeleteProgram(p); bfail = true; LOG("MPVR_BOARD_DEV681: shader failed"); glActiveTexture(pAct); return; }
        bprog = p; bu_vp = glGetUniformLocation(p, "uVp"); bu_c = glGetUniformLocation(p, "uC"); bu_r = glGetUniformLocation(p, "uR"); bu_u = glGetUniformLocation(p, "uU"); glGenVertexArrays(1, &bvao); glGenTextures(1, &btex); glBindTexture(GL_TEXTURE_2D, btex); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, BW, BH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); }
    glBindTexture(GL_TEXTURE_2D, btex);
    if (bkey != text) { bkey = text; for (int py = 0; py < BH; py++) for (int px = 0; px < BW; px++) { const int e = std::min(std::min(px, BW - 1 - px), std::min(py, BH - 1 - py)); if (e >= 20) { bpx[py * BW + px] = rec_badge::rgba(16, 15, 15, 240); continue; } const bool across = (std::min(px, BW - 1 - px) < std::min(py, BH - 1 - py)); const float u = across ? (float)py : (float)px, v = across ? (float)px : (float)py, grain = 0.5f + 0.5f * sinf(v * 0.9f + 2.2f * sinf(u * 0.021f) + 1.3f * sinf(u * 0.067f + v * 0.2f)), edge = e < 2 || e > 17 ? 0.55f : 1.f, l = (0.72f + 0.28f * grain) * edge; bpx[py * BW + px] = rec_badge::rgba(int(112 * l), int(70 * l), int(36 * l), 255); } const auto& at = menu_font::atlas(); int line = 0; for (const char* s = text; *s && line < 10; line++) { const char* e = strchr(s, '\n'); std::string ln(s, e ? (size_t)(e - s) : strlen(s)); s = e ? e + 1 : s + ln.size(); const float sc = line == 0 ? 0.62f : 0.54f; const int r0 = line == 0 ? 245 : 235, g0 = line == 0 ? 200 : 235, b0 = line == 0 ? 80 : 238; float x = 34.f; const int y = 28 + line * 25;
            for (const char* p = ln.c_str(); *p;) { const int gl = menu_font::glyph(menu_font::next(p)), gx = (gl % 16) * 32, gy = (gl / 16) * 36, w = int(ceilf(32 * sc)), h = int(ceilf(36 * sc)); for (int dy = 0; dy < h; dy++) for (int dx = 0; dx < w; dx++) { const int X = int(x) + dx, Y = y + dy; if (X < 0 || Y < 0 || X >= BW || Y >= BH) continue; float sum = 0.f; int cnt = 0; for (int sy = int(dy / sc); sy < int(ceilf((dy + 1) / sc)) && sy < 36; sy++) for (int sx = int(dx / sc); sx < int(ceilf((dx + 1) / sc)) && sx < 32; sx++) { sum += at[(gy + sy) * kMenuAtlasW + gx + sx]; cnt++; } if (!cnt) continue; const float a = sum / cnt / 255.f; uint32_t& d = bpx[Y * BW + X]; const int dr = d & 255, dg = (d >> 8) & 255, db = (d >> 16) & 255; d = rec_badge::rgba(int(dr + (r0 - dr) * a), int(dg + (g0 - dg) * a), int(db + (b0 - db) * a), 240); } x += kMenuAdvances[gl] * sc; if (x > BW - 34) break; } }
        GLint pa, pp; glGetIntegerv(GL_UNPACK_ALIGNMENT, &pa); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pp); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, BW, BH, GL_RGBA, GL_UNSIGNED_BYTE, bpx); glPixelStorei(GL_UNPACK_ALIGNMENT, pa); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pp); LOG("MPVR_BOARD_DEV681: %s", text); }
    const GLboolean bl = glIsEnabled(GL_BLEND), cull = glIsEnabled(GL_CULL_FACE); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    glUseProgram(bprog); glBindVertexArray(bvao); glBindSampler(0, 0); glUniformMatrix4fv(bu_vp, 1, GL_FALSE, vp); glUniform3fv(bu_c, 1, c); glUniform3fv(bu_r, 1, r); glUniform3fv(bu_u, 1, u); glDrawArrays(GL_TRIANGLES, 0, 6);
    (bl ? glEnable : glDisable)(GL_BLEND); (cull ? glEnable : glDisable)(GL_CULL_FACE); glBindSampler(0, pSamp); glBindTexture(GL_TEXTURE_2D, pTex); glActiveTexture(pAct); glBindVertexArray(pVao); glUseProgram(pProg);
}
static void rec_badge_draw(const HostStereoEye& eye) { rec_badge::draw(eye); rec_badge::labels(eye); }
