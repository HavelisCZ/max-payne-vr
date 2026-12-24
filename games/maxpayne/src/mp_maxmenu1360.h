#include "mpvr_legik1316.h"   /* MPVR_LEG_IK_1316 */
/* MPVR_MAXMENU_DEV1360: MAX BODY in the menu house: Max's own model (<root>/ragnarock/maxbody1360.bin, captured in a level by 10.358,
   converted by patch_dev1360/make_maxbody.py) under the head as in the game (the same MAX BODY calibration g_mbCal: side, up, forward, turn, size),
   his arms on the wrists of our FPS hands (the finger calibration), his own hands and his head folded away. Posed once a frame, drawn for each eye.
   Bones: 2 neck, 3 head, 4 chest, 13 14 15 16 right arm to gun, 17 18 19 left arm. Skin frame of the file: rest pose X (bone frames, rows + origin),
   inverse bind Bs, Max's right Rs, up Us, forward Fs (the frame is left-handed: the mapping below keeps his right on the player's right). */
extern "C" float g_hwDist1510; extern "C" void mpvr_step1510(int);   /* MPVR_MAXWALK_DEV1510 */
extern "C" void gltag1520(const char* tag, int eye);   /* MPVR_GL_TRACE_DEV1520 */
extern float g_rhMove1590[3];
extern "C" const float* mbarm_get1279(int side);   /* MPVR_MBODY_ARMS_1279 */
extern "C" { extern float g_maxSole1299; extern double g_maxSoleT1299; extern float g_stat1313, g_maxLegR1313, g_floorT1316; }   /* MPVR_STATURE_1313 */   /* MPVR_FEET_FLOOR_1299 (game.cpp) */
namespace maxmenu1360 {
struct V { float p[3], n[3], uv[2]; uint8_t bi[4]; float bw[4]; };
static bool tried, ok; static std::vector<V> vs; static std::vector<uint32_t> ix; static int nd, dFirst[8], dCount[8]; static GLuint dTex[8];
static float X[28][12], Bs[28][12], Rs[3], Us[3], Fs[3], eyeS[3];
static GLuint prog, vao, vbo, ebo; static GLint uVP, uT; static std::vector<float> buf;
static float s_H[2][9]; static double s_T[2] = {-1e9, -1e9}; static float psi; static bool psiOk; static uint64_t lastF = ~0ull; static bool posed;
static float dot3(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void cross3(const float* a, const float* b, float* o) { o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0]; }
static void norm3(float* v) { const float l = sqrtf(dot3(v, v)); if (l > 1e-6f) { v[0] /= l; v[1] /= l; v[2] /= l; } }
static int s_par1514[28]; static bool s_parOk1514;   /* MPVR_MAXWALK_STEP_DEV1514 */
#include "mp_outfit1594.h"
static bool hdr1594; static bool first1594();
static bool use1594(int k);
static bool load() {
    if (tried) { if (ok) use1594(g_outfit1594 > 0.5f && g_outfit1594 < 1.5f ? 1 : 0); else if (hdr1594) return first1594(); return ok; } tried = true; char p[600]; snprintf(p, sizeof p, "%s/ragnarock/maxbase1594.bin", g_root); FILE* f = fopen(p, "rb");
    if (!f) { LOG("MPVR_MAXMENU_DEV1360: %s missing: no Max in the menu", p); return false; }
    char mg[8]; uint32_t nb = 0, n = 0; int par[28]; bool good = fread(mg, 1, 8, f) == 8 && !memcmp(mg, "MPVRMB60", 8) && fread(&nb, 4, 1, f) == 1 && fread(&n, 4, 1, f) == 1 && nb == 28
        && fread(X, 4, 336, f) == 336 && fread(Bs, 4, 336, f) == 336 && fread(par, 4, 28, f) == 28 && fread(Rs, 4, 3, f) == 3 && fread(Us, 4, 3, f) == 3 && fread(Fs, 4, 3, f) == 3 && fread(eyeS, 4, 3, f) == 3;
    fclose(f);
    if (!good) { LOG("MPVR_MAXMENU_DEV1360: %s is broken: no Max in the menu", p); return false; }
    memcpy(s_par1514, par, sizeof s_par1514); s_parOk1514 = true; hdr1594 = true; return first1594(); }
static bool first1594() { const int k = g_outfit1594 > 0.5f && g_outfit1594 < 1.5f ? 1 : 0; if (!outfit_ok1594(k)) return false;   /* MPVR_OUTFITS_DEV1594: his skeleton from the file, the body from the player's game */
    const char* vsS = "#version 300 es\nlayout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec2 aU; uniform mat4 uVP; out vec2 vU; out vec3 vN; void main(){ vU=aU; vN=aN; gl_Position=uVP*vec4(aP,1.0); }";
    const char* fsS = "#version 300 es\nprecision mediump float; in vec2 vU; in vec3 vN; uniform sampler2D uT; out vec4 o; void main(){ vec3 c=texture(uT,vU).rgb; vec3 n=normalize(vN); float l=0.5+0.5*max(dot(n,normalize(vec3(0.3,1.0,0.4))),0.0)+0.15*abs(n.z); o=vec4(c*min(l,1.1),1.0); }";
    fsS = ::lamp_fs1193(fsS);   /* MPVR_HOUSE_LAMP_1193 */
    auto sh = [](GLenum t, const char* x) { GLuint h = glCreateShader(t); glShaderSource(h, 1, &x, nullptr); glCompileShader(h); return h; }; GLuint a = sh(GL_VERTEX_SHADER, vsS), b = sh(GL_FRAGMENT_SHADER, fsS);
    prog = glCreateProgram(); glAttachShader(prog, a); glAttachShader(prog, b); glLinkProgram(prog); glDeleteShader(a); glDeleteShader(b); GLint lk = 0; glGetProgramiv(prog, GL_LINK_STATUS, &lk);
    if (!lk) { LOG("MPVR_MAXMENU_DEV1360: the shader did not link: no Max in the menu"); return false; }
    ::lamp_reg1193(prog);
    uVP = glGetUniformLocation(prog, "uVP"); uT = glGetUniformLocation(prog, "uT");
    GLint pv = 0, pa = 0, pe = 0; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pv); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pa);
    glGenVertexArrays(1, &vao); glBindVertexArray(vao); glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo); 
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 32, (void*)12); glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 32, (void*)24);
    glGenBuffers(1, &ebo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo); 
    glBindVertexArray(pv); glBindBuffer(GL_ARRAY_BUFFER, pa); (void)pe;
    if (!use1594(k)) return false;
    ok = true; LOG("MPVR_MAXMENU_DEV1360: Max's model loaded: %d parts, %d vertices, %d triangles", nd, (int)vs.size(), (int)ix.size() / 3); return true;
}
static bool use1594(int k) { if (s_cur1594 == k) return true; if (!outfit_ok1594(k)) return false; Of1594& o = s_of1594[k]; vs = o.vs; ix = o.ix; nd = o.nd; for (int d = 0; d < nd; d++) { dFirst[d] = o.first[d]; dCount[d] = o.count[d]; dTex[d] = o.tex[d]; } buf.assign(vs.size() * 8, 0.f);
    GLint pv = 0, pa = 0; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pv); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pa); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, buf.size() * 4, buf.data(), GL_DYNAMIC_DRAW); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, ix.size() * 4, ix.data(), GL_STATIC_DRAW); glBindVertexArray(pv); glBindBuffer(GL_ARRAY_BUFFER, pa);
    s_cur1594 = k; lastF = ~0ull; posed = false; LOG("MPVR_OUTFITS_DEV1594: Max wears outfit %d (%s) in the house", k, k ? "leather jacket" : "suit"); return true; }
static bool ready() { return g_handsModel > 1.5f && load(); }
static void hand(int s, const float* W, const float* f, const float* n) { memcpy(s_H[s], W, 12); memcpy(s_H[s] + 3, f, 12); memcpy(s_H[s] + 6, n, 12); s_T[s] = now_s(); }
/* once a frame: the bones in the skin frame, the skinning on the CPU, straight into the tracking space */
static float fit1361(float hNow, float hMax, double tn, float* ref, double* tp) {   /* MPVR_MAXBODY_FIT_DEV1361: standing eye-to-floor reference: up fast, down slowly, a crouch (below 85 %) ignored */
    const float dt = *tp > 0.0 ? fminf(0.2f, (float)(tn - *tp)) : 0.f; *tp = tn; if (hMax < 0.5f || hNow < 0.3f || hNow > 3.f) return *ref > 0.f ? *ref / hMax : 1.f;
    if (*ref <= 0.f) *ref = hNow; else if (hNow > *ref) *ref += (hNow - *ref) * (1.f - expf(-dt / 0.7f)); else if (hNow > 0.85f * *ref) *ref += (hNow - *ref) * (1.f - expf(-dt / 15.f));
    return fminf(1.5f, fmaxf(0.6f, *ref / hMax)); }
static float s_ref1361; static double s_tp1361;
static bool wTried, wOk; static int wN; static float wLoop, wPos, wW, wVs, wLastHw, wHead[3]; static double wT = -1.0; static bool wHeadOk; static std::vector<float> wD, wS, wEv;
static float s_ph1514;
static void rot_sub1514(float (*Q)[12], int b, const float* piv, const float* k, float a) {   /* turns bone b and all its children about piv, axis k */
    const float c = cosf(a), s = sinf(a);
    for (int d = 0; d < 28; d++) { int x = d, g = 0; while (x >= 0 && x < 28 && x != b && g++ < 30) x = s_par1514[x]; if (x != b) continue;
        auto rv = [&](float* v) { float kv[3]; cross3(k, v, kv); const float kd = dot3(k, v); for (int j = 0; j < 3; j++) v[j] = v[j] * c + kv[j] * s + k[j] * kd * (1.f - c); };
        for (int r = 0; r < 3; r++) rv(Q[d] + r * 3); float o[3] = {Q[d][9] - piv[0], Q[d][10] - piv[1], Q[d][11] - piv[2]}; rv(o); for (int j = 0; j < 3; j++) Q[d][9 + j] = piv[j] + o[j]; } }
static void proc1514(float (*Q)[12], float mv, float sz, float wgt) {   /* MPVR_MAXWALK_STEP_DEV1514: Max's own step until the game's walk is recorded */
    if (!s_parOk1514) return; const float stride = 1.5f * fmaxf(0.5f, sz), prev = s_ph1514; s_ph1514 = fmodf(s_ph1514 + mv / stride, 1.f);
    for (int h = 0; h < 2; h++) { const float at = h * 0.5f; float x = at; if (x < prev) x += 1.f; if (wgt > 0.5f && mv > 0.f && x >= prev && x < prev + mv / stride) mpvr_step1510(h); }
    float down[3] = {-Us[0], -Us[1], -Us[2]}, k[3]; cross3(down, Fs, k); norm3(k);
    static int roots[2] = {-1, -1}; static bool found; if (!found) { found = true; int n = 0; for (int b = 20; b < 28 && n < 2; b++) if (s_par1514[b] < 20 || s_par1514[b] > 27) roots[n++] = b;
        LOG("MPVR_MAXWALK_STEP_DEV1514: Max's legs: roots %d %d (parents %d %d)", roots[0], roots[1], roots[0] >= 0 ? s_par1514[roots[0]] : -1, roots[1] >= 0 ? s_par1514[roots[1]] : -1); }
    for (int l = 0; l < 2; l++) { const int th = roots[l]; if (th < 0) continue; int kn = -1; for (int b = 0; b < 28; b++) if (s_par1514[b] == th) { kn = b; break; }
        const float ph = 6.2831853f * (s_ph1514 + l * 0.5f), swing = 0.42f * sinf(ph) * wgt, bend = 0.75f * fmaxf(0.f, sinf(ph + 1.5708f)) * wgt;
        if (kn >= 0) { float pk[3] = {Q[kn][9], Q[kn][10], Q[kn][11]}; rot_sub1514(Q, kn, pk, k, -bend); }
        float pt[3] = {Q[th][9], Q[th][10], Q[th][11]}; rot_sub1514(Q, th, pt, k, swing); } }
static void align1537() {   /* MPVR_MAXWALK_ALIGN_DEV1537: the recorded walk mapped onto the rest hips (frame mismatch = legs bent backwards) */
    float Hr[9] = {}, Hs[9]; const float* ax[3] = {Rs, Us, Fs};
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) Hs[r * 3 + c] = X[0][r * 3] * ax[c][0] + X[0][r * 3 + 1] * ax[c][1] + X[0][r * 3 + 2] * ax[c][2];
    for (int i = 0; i < wN; i++) for (int k = 0; k < 9; k++) Hr[k] += wS[(size_t)i * 108 + k] / (float)wN;
    const float d = Hr[0] * (Hr[4] * Hr[8] - Hr[5] * Hr[7]) - Hr[1] * (Hr[3] * Hr[8] - Hr[5] * Hr[6]) + Hr[2] * (Hr[3] * Hr[7] - Hr[4] * Hr[6]);
    if (fabsf(d) < 1e-4f) { LOG("MPVR_MAXWALK_ALIGN_DEV1537: recorded hips degenerate (det %.5f), walk off", d); wOk = false; return; }
    const float I[9] = {(Hr[4] * Hr[8] - Hr[5] * Hr[7]) / d, (Hr[2] * Hr[7] - Hr[1] * Hr[8]) / d, (Hr[1] * Hr[5] - Hr[2] * Hr[4]) / d,
                        (Hr[5] * Hr[6] - Hr[3] * Hr[8]) / d, (Hr[0] * Hr[8] - Hr[2] * Hr[6]) / d, (Hr[2] * Hr[3] - Hr[0] * Hr[5]) / d,
                        (Hr[3] * Hr[7] - Hr[4] * Hr[6]) / d, (Hr[1] * Hr[6] - Hr[0] * Hr[7]) / d, (Hr[0] * Hr[4] - Hr[1] * Hr[3]) / d};
    float M[9]; for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) M[r * 3 + c] = I[r * 3] * Hs[c] + I[r * 3 + 1] * Hs[3 + c] + I[r * 3 + 2] * Hs[6 + c];
    for (int i = 0; i < wN; i++) for (int b = 0; b < 9; b++) for (int r = 0; r < 4; r++) { float* v = &wS[(size_t)i * 108 + b * 12 + r * 3]; const float a0 = v[0], a1 = v[1], a2 = v[2]; for (int c = 0; c < 3; c++) v[c] = a0 * M[c] + a1 * M[3 + c] + a2 * M[6 + c]; }
    const float dm = M[0] * (M[4] * M[8] - M[5] * M[7]) - M[1] * (M[3] * M[8] - M[5] * M[6]) + M[2] * (M[3] * M[7] - M[4] * M[6]);
    LOG("MPVR_MAXWALK_ALIGN_DEV1537: the game's walk on the menu's rest hips: map %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f (det %.2f%s)", M[0], M[1], M[2], M[3], M[4], M[5], M[6], M[7], M[8], dm, dm < 0.f ? ": the recording was mirrored" : ""); }
/* MPVR_WALK_FORWARD_1359: n samples of 108 floats (9 bones x right, up, forward rows + the place under the neck); feet = bones 4 and 8 */
static bool walk_forward1359(const float* S, int n, float* side, float* front, float* back) {
    *side = 0.f; *front = 1e9f; float carry = 0.f, all = 0.f;
    for (int f = 4; f <= 8; f += 4) { float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
        for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++) { const float v = S[(size_t)i * 108 + f * 12 + 9 + k]; if (!(fabsf(v) < 10.f)) return false; lo[k] = fminf(lo[k], v); hi[k] = fmaxf(hi[k], v); }
        *side = fmaxf(*side, hi[0] - lo[0]); *front = fminf(*front, hi[2] - lo[2]); }
    for (int i = 0; i + 1 < n; i++) { const float* a = S + (size_t)i * 108; const float* b = a + 108; const int f = a[4 * 12 + 10] < a[8 * 12 + 10] ? 4 : 8; const float d = b[f * 12 + 11] - a[f * 12 + 11]; carry += d; all += fabsf(d); }
    *back = all > 1e-4f ? -carry / all : 0.f;   /* 1 = the lower foot always goes backwards under him */
    return n > 4 && *front > 0.25f && *side < 0.5f * *front && *back > 0.4f; }
static void walk1510(float (*Q)[12], double tn, const float* head, float sz) {   /* MPVR_MAXWALK_DEV1510: the game's walk cycle on the legs */
    if (!wTried) { wTried = true; char p[600]; snprintf(p, sizeof p, "%s/mpvr_maxwalk1359.bin", g_root); FILE* f = fopen(p, "rb"); char mg[8];
        if (f && fread(mg, 1, 8, f) == 8 && !memcmp(mg, "MPVRWK10", 8) && fread(&wN, 4, 1, f) == 1 && fread(&wLoop, 4, 1, f) == 1 && wN > 4 && wN < 20000 && wLoop > 0.3f) { wD.resize(wN); wS.resize((size_t)wN * 108); wOk = fread(wD.data(), 4, wN, f) == (size_t)wN && fread(wS.data(), 4, wS.size(), f) == wS.size(); }
        if (f) fclose(f);
        if (wOk) { auto walk_ok1540 = [](const float* S, int n, float* hr, float* fh) { float lo = 1e9f, hi = -1e9f, ft = -1e9f; for (int i = 0; i < n; i++) { const float* q = S + (size_t)i * 108; lo = fminf(lo, q[10]); hi = fmaxf(hi, q[10]); ft = fmaxf(ft, fmaxf(q[4 * 12 + 10], q[8 * 12 + 10])); } *hr = hi - lo; *fh = ft; return n > 4 && hi - lo < 0.15f && hi < -0.45f && ft < -1.15f; }; float hr, fh; if (!walk_ok1540(wS.data(), wN, &hr, &fh)) { wOk = false; remove(p); LOG("MPVR_MAXWALK_CHECK_DEV1540: menu: the recorded walk is no walk (hips move %.2f, highest foot %.2f under the neck): deleted, Max's own step until the game records a new one (walk 4 m in a level)", hr, -fh); } else LOG("MPVR_MAXWALK_CHECK_DEV1540: menu: the recorded walk is a walk (hips move %.2f, highest foot %.2f under the neck)", hr, -fh); }
        if (wOk) { float sd, fr, bk; if (!walk_forward1359(wS.data(), wN, &sd, &fr, &bk)) { wOk = false; remove(p); } LOG("MPVR_WALK_FORWARD_1359: menu: the recorded walk: %.2f m along his front, %.2f m to the side, backwards while carrying %.2f: %s", fr, sd, bk, wOk ? "a walk forward" : "NOT a walk forward: deleted, Max's own step"); }
        if (wOk) { static int said; if (!said++) LOG("MPVR_MAXWALK_ALIGN_OFF_DEV1538: the recorded walk as before 10.537"); (void)align1537; }
        if (wOk) for (int side = 0; side < 2; side++) { std::vector<float> h(wN); float lo = 1e9f, hi = -1e9f; for (int i = 0; i < wN; i++) { float m = 1e9f; for (int b = 1 + side * 4; b < 5 + side * 4; b++) m = fminf(m, wS[(size_t)i * 108 + b * 12 + 10]); h[i] = m; lo = fminf(lo, m); hi = fmaxf(hi, m); }
            const float th = lo + 0.25f * (hi - lo); for (int i = 0; i < wN; i++) { const int pi = (i + wN - 1) % wN; if (h[pi] > th && h[i] <= th) { wEv.push_back(wD[i]); wEv.push_back((float)side); } } }
        LOG("MPVR_MAXWALK_DEV1510: menu: %s (%d samples, loop %.2f m, %d footfalls)", wOk ? "the game's walk loaded" : "no walk recorded yet (walk 4 m in a level with MAX BODY)", wN, wLoop, (int)wEv.size() / 2); }
    const float dt = wT > 0.0 ? fminf(0.1f, (float)(tn - wT)) : 0.f; wT = tn; if (dt <= 0.f) return;
    float mv = g_hwDist1510 - wLastHw; wLastHw = g_hwDist1510; if (mv < 0.f || mv > 0.5f) mv = 0.f;
    if (wHeadOk) { const float dx = head[0] - wHead[0], dz = head[2] - wHead[2]; const float hm = sqrtf(dx * dx + dz * dz); if (hm < 0.3f && hm > mv) mv = hm; } memcpy(wHead, head, 12); wHeadOk = true;
    wVs += (mv / dt - wVs) * fminf(1.f, dt * 8.f); wW += ((wVs > 0.25f ? 1.f : 0.f) - wW) * fminf(1.f, dt * 6.f);
    { static double tl; if (tn - tl > 5.0 && wW > 0.05f) { tl = tn; LOG("MPVR_MAXWALK_DEV1510: menu walk %.2f m/s, blend %.2f, at %.2f of %.2f m", wVs, wW, wPos, wLoop); } }
    if (wW < 0.01f) return;
    if (!wOk) { proc1514(Q, mv, sz, wW); return; }   /* MPVR_MAXWALK_STEP_DEV1514 */
    const float adv = mv / fmaxf(0.3f, sz), prev = wPos; wPos = fmodf(wPos + adv, wLoop);
    if (wW > 0.5f && adv > 0.f) for (size_t e = 0; e + 1 < wEv.size(); e += 2) { float x = wEv[e]; if (x < prev) x += wLoop; if (x >= prev && x < prev + adv) mpvr_step1510((int)wEv[e + 1]); }
    int i = 0; while (i + 1 < wN && wD[i + 1] <= wPos) i++; const float d0 = wD[i], d1 = i + 1 < wN ? wD[i + 1] : wLoop, t = d1 > d0 ? fminf(1.f, fmaxf(0.f, (wPos - d0) / (d1 - d0))) : 0.f;
    const float* A = &wS[(size_t)i * 108]; const float* B = &wS[(size_t)((i + 1) % wN) * 108]; const float* NL = X[2] + 9;
    static const int kB[9] = {0, 20, 21, 22, 23, 24, 25, 26, 27};
    for (int b = 0; b < 9; b++) { float m[12]; for (int r = 0; r < 4; r++) { float c[3]; for (int k = 0; k < 3; k++) c[k] = A[b * 12 + r * 3 + k] + (B[b * 12 + r * 3 + k] - A[b * 12 + r * 3 + k]) * t;
            for (int k = 0; k < 3; k++) m[r * 3 + k] = c[0] * Rs[k] + c[1] * Us[k] + c[2] * Fs[k] + (r == 3 ? NL[k] : 0.f); }
        float* q = Q[kB[b]]; for (int k = 0; k < 12; k++) q[k] += (m[k] - q[k]) * wW; } }
static void pose_now(const float* head, const float* hf) {
    const float* c = ::g_mbCal; const float g_mbShow = ::g_mbShow; const double tn = now_s();
    { const float want = atan2f(hf[0], -hf[2]); if (!psiOk) { psi = want; psiOk = true; } else { float df = want - psi; while (df > 3.14159f) df -= 6.28318f; while (df < -3.14159f) df += 6.28318f; const float sl = 0.436f; const float go = df > sl ? df - sl : df < -sl ? df + sl : 0.f; psi += go * (1.f - expf(-0.0139f / 0.12f)); } }   /* the head's heading, 25 degrees of slack (as the game) */
    const float th = psi + c[3] * 0.0174533f, sz0 = fmaxf(0.3f, c[4] * 0.01f);
    const float Ft[3] = {sinf(th), 0.f, -cosf(th)}, Rt[3] = {-Ft[2], 0.f, Ft[0]}, Ut[3] = {0.f, 1.f, 0.f}, Fo[3] = {sinf(psi), 0.f, -cosf(psi)}, Ro[3] = {-Fo[2], 0.f, Fo[0]};
    float HU7[3], HF7[3]; { auto qrot1537 = [](const float* q, const float* v, float* o) { const float x = q[0], y = q[1], z = q[2], w = q[3]; const float t[3] = {2.f * (y * v[2] - z * v[1]), 2.f * (z * v[0] - x * v[2]), 2.f * (x * v[1] - y * v[0])}; o[0] = v[0] + w * t[0] + (y * t[2] - z * t[1]); o[1] = v[1] + w * t[1] + (z * t[0] - x * t[2]); o[2] = v[2] + w * t[2] + (x * t[1] - y * t[0]); }; const float u0[3] = {0.f, 1.f, 0.f}, f0[3] = {0.f, 0.f, -1.f}; qrot1537(g_mbHeadQ1537, u0, HU7); qrot1537(g_mbHeadQ1537, f0, HF7); }   /* MPVR_HEAD_PIVOT_DEV1537: the neck is the head's pivot */
    float neckT[3]; for (int k = 0; k < 3; k++) neckT[k] = head[k] - (k == 1 ? 0.10f * HU7[1] + 0.09f * HF7[1] + 0.04f /* MPVR_MENU_NECK_1304: the head pivot, not the eyes */ : 0.14f * HU7[k] + 0.08f * HF7[k])   /* MPVR_HEAD_PIVOT_DEV1541: height as calibrated */ + 0.01f * (c[0] * Ro[k] + c[1] * Ut[k] + (c[2] - 14.f) * hf[k]);   /* MPVR_MAXBODY_ORIG_DEV1363: as the game */   /* MPVR_MAXBODY_FIT_DEV1361: the neck under the centre of the head, along the head's heading (as the game) */
    if (g_stat1313 >= 150.f) for (int k = 0; k < 3; k++) neckT[k] -= 0.01f * c[1] * Ut[k];   /* MPVR_STATURE_LEG_1314: at a chosen height BODY UP is not added */
    static float leg1313, ik1320;   /* MPVR_STATURE_1313: Max's neck to sole (his own size, the last frame) */
    const float sz = g_stat1313 >= 150.f && leg1313 > 0.5f ? sz0 * fmaxf(0.6f, fminf(1.6f, (g_stat1313 * 0.01f - 0.11f - 0.14f) / leg1313)) : sz0; { static double tl; if (tn - tl > 5.0) { tl = tn; LOG("MPVR_MAXBODY_ORIG_DEV1363: house: original body size %.2f, 14 cm behind along the head", sz); LOG("MPVR_STATURE_1313: house: Max %.2f m neck to sole, height %.0f cm: size %.3f (BODY SIZE %.0f %%), sole / lowest bone %.3f", leg1313, g_stat1313, sz, c[4], g_maxLegR1313); } }
    const float* NL = X[2] + 9;
    auto toSkin = [&](const float* t, float* o) { const float d[3] = {t[0] - neckT[0], t[1] - neckT[1], t[2] - neckT[2]}; const float a = dot3(d, Rt) / sz, b = dot3(d, Ut) / sz, e = dot3(d, Ft) / sz; for (int k = 0; k < 3; k++) o[k] = NL[k] + a * Rs[k] + b * Us[k] + e * Fs[k]; };
    float Q[28][12]; memcpy(Q, X, sizeof Q); walk1510(Q, tn, head, sz); bool fold[28] = {}; float at[28][3];
    auto doFold = [&](int b, const float* p) { fold[b] = true; memcpy(at[b], p, 12); };
    float chest[3]; memcpy(chest, X[4] + 9, 12); doFold(3, X[2] + 9); if (g_mbShow > 0.5f) for (int b = 0; b < 28; b++) if (b < 13 || b >= 20) doFold(b, chest);
    static double tl; const bool logNow = tn - tl > 5.0; if (logNow) tl = tn;
    for (int side = 0; side < 2; side++) {
        const int ua = side ? 13 : 17, la = side ? 14 : 18, ha = side ? 15 : 19;
        if (tn - s_T[side] > 0.3) { continue; }   /* no hand: the arm hangs as in the rest pose */
        float t[3]; toSkin(s_H[side], t); float f[3]; { const float* fh = s_H[side] + 3; const float a = dot3(fh, Rt), b = dot3(fh, Ut), e = dot3(fh, Ft); for (int k = 0; k < 3; k++) f[k] = a * Rs[k] + b * Us[k] + e * Fs[k]; norm3(f); const float bk = side ? 0.045f : 0.015f; for (int k = 0; k < 3; k++) t[k] -= f[k] * bk; }   /* MPVR_MAXBODY_ELBOW_DEV1362: the hand direction in his frame; his cuff ends at our wrist */
        const float* S0r = X[ua] + 9; const float* S = S0r; float L1v[3], L2v[3]; for (int k = 0; k < 3; k++) { L1v[k] = X[la][9 + k] - S[k]; L2v[k] = X[ha][9 + k] - X[la][9 + k]; } const float L10 = sqrtf(dot3(L1v, L1v)), L20 = sqrtf(dot3(L2v, L2v)); if (L10 < 0.01f || L20 < 0.01f) continue;
        float Sr[3]; if (side) { float v[3]; for (int k = 0; k < 3; k++) v[k] = X[17][9 + k] - NL[k]; const float a = dot3(v, Rs); for (int k = 0; k < 3; k++) Sr[k] = X[17][9 + k] - 2.f * a * Rs[k] + 0.01f / sz * (::g_rhMove1590[0] * Rs[k] + ::g_rhMove1590[1] * Us[k] + ::g_rhMove1590[2] * Fs[k]); S = Sr;
            static double l1591; if (tn - l1591 > 5.0) { l1591 = tn; LOG("MPVR_RIGHT_SHOULDER_DEV1591: house: his right shoulder %.1f %.1f %.1f cm -> the left's mirror + own move %.2f %.2f %.2f", 100.f * (Sr[0] - S0r[0]), 100.f * (Sr[1] - S0r[1]), 100.f * (Sr[2] - S0r[2]), ::g_rhMove1590[0], ::g_rhMove1590[1], ::g_rhMove1590[2]); } }
        float Sa1279[3]; const float* A1279 = mbarm_get1279(side); for (int k = 0; k < 3; k++) { Sa1279[k] = S[k] + 0.01f / sz * (A1279[1] * Rs[k] + A1279[0] * Us[k] + A1279[2] * Fs[k]); t[k] += 0.01f / sz * (A1279[7] * Rs[k] + A1279[6] * Us[k]); } S = Sa1279;   /* MPVR_MBODY_ARMS_1279: his shoulder and cuff moved */
        if (logNow) LOG("MPVR_MBODY_ARMS_1279: house arm %d: shoulder %.0f %.0f %.0f elbow %.0f %.0f %.0f wrist %.0f %.0f cm, turn %.0f twist %.0f deg", side, A1279[0], A1279[1], A1279[2], A1279[3], A1279[4], A1279[5], A1279[6], A1279[7], A1279[8], A1279[9]);
        float d[3] = {t[0] - S[0], t[1] - S[1], t[2] - S[2]}; const float dl = sqrtf(dot3(d, d)); if (dl < 0.02f) continue; const float dn[3] = {d[0] / dl, d[1] / dl, d[2] / dl};
        const float kk = dl > (L10 + L20) * 0.98f ? fminf(1.6f, dl / ((L10 + L20) * 0.98f)) : 1.f, L1 = L10 * kk, L2 = L20 * kk;
        const float so = side ? 0.7f : -0.7f; float pole[3]; for (int k = 0; k < 3; k++) pole[k] = Rs[k] * so - Fs[k] * 0.3f - Us[k];
        { const float pd = dot3(pole, dn); for (int k = 0; k < 3; k++) pole[k] -= pd * dn[k]; if (dot3(pole, pole) < 0.04f) { for (int k = 0; k < 3; k++) pole[k] = Rs[k] * so - Fs[k] * 0.5f; const float q = dot3(pole, dn); for (int k = 0; k < 3; k++) pole[k] -= q * dn[k]; } } norm3(pole); if (A1279[8] != 0.f) { const float an = A1279[8] * 0.0174533f * (side ? 1.f : -1.f), ca = cosf(an), sa = sinf(an); float cx[3]; cross3(dn, pole, cx); for (int k = 0; k < 3; k++) pole[k] = pole[k] * ca + cx[k] * sa; norm3(pole); }   /* MPVR_MBODY_ARMS_1279: arm turn */
        const float reach = fminf(dl, (L1 + L2) * 0.999f), aa = fminf(L1, fmaxf(-L1, (L1 * L1 + reach * reach - L2 * L2) / (2.f * reach))), he = sqrtf(fmaxf(0.f, L1 * L1 - aa * aa));
        float E[3], d1[3], d2[3], h[3]; for (int k = 0; k < 3; k++) { E[k] = S[k] + dn[k] * aa + pole[k] * he; d1[k] = E[k] - S[k]; d2[k] = t[k] - E[k]; } norm3(d1); norm3(d2); cross3(pole, dn, h); norm3(h);
        float k1_1279 = kk, k2_1279 = kk, kq1279 = kk; const float tw1279 = A1279[9] * 0.0174533f * (side ? 1.f : -1.f); if (A1279[3] != 0.f || A1279[4] != 0.f || A1279[5] != 0.f) { for (int k = 0; k < 3; k++) { E[k] += 0.01f / sz * (A1279[4] * Rs[k] + A1279[3] * Us[k] + A1279[5] * Fs[k]); d1[k] = E[k] - S[k]; d2[k] = t[k] - E[k]; } k1_1279 = sqrtf(dot3(d1, d1)) / L10; k2_1279 = sqrtf(dot3(d2, d2)) / L20; norm3(d1); norm3(d2); }   /* MPVR_MBODY_ARMS_1279 */
        float hR[3]; { const float* Er = X[la] + 9; const float* Wr = X[ha] + 9; float dr[3], pr[3]; for (int k = 0; k < 3; k++) { dr[k] = Wr[k] - S0r[k]; pr[k] = Er[k] - S0r[k]; } norm3(dr); { const float q = dot3(pr, dr); for (int k = 0; k < 3; k++) pr[k] -= q * dr[k]; } if (dot3(pr, pr) < 1e-6f) for (int k = 0; k < 3; k++) pr[k] = Rs[k] * so - Fs[k] * 0.3f - Us[k]; { const float q = dot3(pr, dr); for (int k = 0; k < 3; k++) pr[k] -= q * dr[k]; } norm3(pr); cross3(pr, dr, hR); norm3(hR); }
        auto remap = [&](int b, int c, const float* zn, float* Qo) { float zr[3], yr[3], hr[3], yn[3], hn[3]; for (int k = 0; k < 3; k++) zr[k] = X[c][9 + k] - X[b][9 + k]; norm3(zr); { const float q = dot3(hR, zr); for (int k = 0; k < 3; k++) hr[k] = hR[k] - q * zr[k]; } norm3(hr); cross3(zr, hr, yr);
            { const float q = dot3(h, zn); for (int k = 0; k < 3; k++) hn[k] = h[k] - q * zn[k]; } norm3(hn); cross3(zn, hn, yn); if (tw1279 != 0.f) { const float ca = cosf(tw1279), sa = sinf(tw1279); for (int k = 0; k < 3; k++) { const float a0 = hn[k], b0 = yn[k]; hn[k] = a0 * ca + b0 * sa; yn[k] = b0 * ca - a0 * sa; } }
            for (int r = 0; r < 3; r++) { const float* v = X[b] + r * 3; const float a = dot3(v, hr), bb = dot3(v, yr), cc = dot3(v, zr); float o[3]; for (int k = 0; k < 3; k++) o[k] = a * hn[k] + bb * yn[k] + cc * zn[k]; const float st = (kq1279 - 1.f) * dot3(o, zn); for (int k = 0; k < 3; k++) Qo[r * 3 + k] = o[k] + st * zn[k]; } };   /* MPVR_MAX_ARM_DEV1365: from his own pose, the true segment */
        {   /* MPVR_HUD_PATCH_1165: the drawn forearm in the tracking space */
            float* o = ::g_slv1165[0][side]; const float* in[2] = {E, t}; for (int q = 0; q < 2; q++) { const float v[3] = {in[q][0] - NL[0], in[q][1] - NL[1], in[q][2] - NL[2]}; const float a1 = dot3(v, Rs) * sz, b1 = dot3(v, Us) * sz, e1 = dot3(v, Fs) * sz; for (int k = 0; k < 3; k++) o[q * 3 + k] = neckT[k] + a1 * Rt[k] + b1 * Ut[k] + e1 * Ft[k]; }
            const float a1 = dot3(h, Rs), b1 = dot3(h, Us), e1 = dot3(h, Fs); for (int k = 0; k < 3; k++) o[6 + k] = a1 * Rt[k] + b1 * Ut[k] + e1 * Ft[k]; o[9] = kk; ::g_slvT1165[0][side] = tn; }
        kq1279 = k1_1279; remap(ua, la, d1, Q[ua]); for (int k = 0; k < 3; k++) Q[ua][9 + k] = S[k]; kq1279 = k2_1279; remap(la, ha, d2, Q[la]); for (int k = 0; k < 3; k++) Q[la][9 + k] = E[k];
        { static double tl1365[2]; if (tn - tl1365[side] > 5.0) { tl1365[side] = tn; LOG("MPVR_MAX_ARM_DEV1365: house arm %d: bones turned from his own pose (the elbow joined), stretch %.2f", side, kk); } } doFold(ha, t); doFold(16, t);   /* his hand (and the gun bone) into the wrist: our FPS hand is drawn there */
        if (g_mbShow > 1.5f) doFold(ua, E); if (g_mbShow > 2.5f) { doFold(ua, t); doFold(la, t); }
        if (logNow) LOG("MPVR_MAXMENU_DEV1360: arm %d shoulder %.3f %.3f %.3f elbow %.3f %.3f %.3f wrist %.3f %.3f %.3f stretch %.2f", side, S[0], S[1], S[2], E[0], E[1], E[2], t[0], t[1], t[2], kk);
    }
    {   /* MPVR_LEG_IK_1316: a real crouch: his standing soles would go under the floor: he bends his knees, the feet stay on it */
        static float lift; const float want = g_floorT1316 > -1e8f && leg1313 > 0.5f && sz > 0.3f ? fmaxf(0.f, (g_floorT1316 - (neckT[1] - sz * leg1313)) / sz) : 0.f; lift += (want - lift) * 0.5f; ik1320 = lift;   /* MPVR_CROUCH_NEVER_UP_1320 */
        const float tr47 = trunk_part1347(lift * sz) / fmaxf(0.3f, sz), kn47 = lift - tr47; trunk1347(&Q[0][0], nullptr, NL, Us, tr47);   /* MPVR_SEAT_LEGS_1347 */
        { static double t47; if (lift > 0.02f && tn - t47 > 5.0) { t47 = tn; LOG("MPVR_SEAT_LEGS_1347: house: your head %.0f cm lower than your height: the trunk takes %.0f cm, the knees %.0f cm", lift * sz * 100.f, tr47 * sz * 100.f, kn47 * sz * 100.f); } }
        const int lg = kn47 > 0.005f ? legik1316(&Q[0][0], nullptr, NL, Us, Fs, Rs, kn47, 0, true)   /* MPVR_LEG_CHAIN_1321 */ : 0; static double tk; if (lift > 0.02f && tn - tk > 5.0) { tk = tn; LOG("MPVR_LEG_IK_1316: house: crouched: his feet up %.0f cm, %d legs bent (knees forward), the base held (MPVR_CROUCH_FREE_1316)", lift * sz * 100.f, lg); } }
    float M[28][12]; for (int i = 0; i < 28; i++) { float* m = M[i];
        if (fold[i]) { for (int k = 0; k < 9; k++) m[k] = (k % 4 == 0) ? 0.001f : 0.f; for (int k = 0; k < 3; k++) m[9 + k] = at[i][k]; continue; }
        const float* B = Bs[i]; const float* q = Q[i]; for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) m[a * 3 + k] = B[a * 3] * q[k] + B[a * 3 + 1] * q[3 + k] + B[a * 3 + 2] * q[6 + k]; for (int k = 0; k < 3; k++) m[9 + k] = B[9] * q[k] + B[10] * q[3 + k] + B[11] * q[6 + k] + q[9 + k]; }
    float sole1299 = 1e9f, soleU1313 = 0.f;   /* MPVR_FEET_FLOOR_1299 */   /* MPVR_STATURE_1313 */
    for (size_t v = 0; v < vs.size(); v++) { const V& a = vs[v]; float p[3] = {0, 0, 0}, n[3] = {0, 0, 0};
        for (int j = 0; j < 4; j++) { const float w = a.bw[j]; if (w <= 0.f) continue; const float* m = M[a.bi[j]]; for (int k = 0; k < 3; k++) { p[k] += w * (a.p[0] * m[k] + a.p[1] * m[3 + k] + a.p[2] * m[6 + k] + m[9 + k]); n[k] += w * (a.n[0] * m[k] + a.n[1] * m[3 + k] + a.n[2] * m[6 + k]); } }
        const float dd[3] = {p[0] - NL[0], p[1] - NL[1], p[2] - NL[2]}; const float r = dot3(dd, Rs) * sz, u = dot3(dd, Us) * sz, f = dot3(dd, Fs) * sz, nr = dot3(n, Rs), nu = dot3(n, Us), nf = dot3(n, Fs);
        float* o = &buf[v * 8]; for (int k = 0; k < 3; k++) { o[k] = neckT[k] + r * Rt[k] + u * Ut[k] + f * Ft[k]; o[3 + k] = nr * Rt[k] + nu * Ut[k] + nf * Ft[k]; } o[6] = a.uv[0]; o[7] = a.uv[1]; if (o[1] < sole1299) sole1299 = o[1]; if (u / sz < soleU1313) soleU1313 = u / sz; }
    if (sole1299 < 1e8f) { g_maxSole1299 = sole1299; g_maxSoleT1299 = tn; }
    {   /* MPVR_STATURE_1313: his leg (standing pose: the longest seen) and the sole below his lowest bone, for the game */
        const float L = -soleU1313; if (ik1320 < 0.005f && L > 0.5f && L < 2.5f) leg1313 = leg1313 < 0.5f ? L : fmaxf(L, leg1313 - 0.0005f);
        float lb = 0.f; for (int i = 0; i < 28; i++) { const float d[3] = {Q[i][9] - NL[0], Q[i][10] - NL[1], Q[i][11] - NL[2]}; const float u = dot3(d, Us); if (u < lb) lb = u; }
        if (lb < -0.3f && L > 0.5f) { const float r = L / -lb; if (r > 1.f && r < 1.6f) g_maxLegR1313 = r; } }   /* MPVR_FEET_FLOOR_1299: his lowest point (the standing sole), tracking space */
    GLint pa = 0; glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pa); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferSubData(GL_ARRAY_BUFFER, 0, buf.size() * 4, buf.data()); glBindBuffer(GL_ARRAY_BUFFER, pa);
    if (logNow) LOG("MPVR_MAXMENU_DEV1360: Max posed in the menu: neck %.2f %.2f %.2f heading %.0f size %.2f hands %d %d show %.0f", neckT[0], neckT[1], neckT[2], psi * 57.3f, sz, (int)(tn - s_T[0] < 0.3), (int)(tn - s_T[1] < 0.3), g_mbShow);
}
static bool prepose1165(const float* head, const float* hf) {   /* MPVR_HUD_PATCH_1165: this frame's pose before the HUD is built (draw() reuses it) */
    if (!ready() || ::g_mbShow > 2.5f) return false; if (::g_frame != lastF) { lastF = ::g_frame; pose_now(head, hf); posed = true; } return true; }
static void draw(const float* vp, const float* head, const float* hf) { gltag1520("Max's body (menu)", -1);
    if (!ready() || ::g_mbShow > 2.5f) return;   /* MPVR_HANDS_ONLY_DEV1431: no body, our hands are drawn on their own */
    if (::g_frame != lastF) { lastF = ::g_frame; pose_now(head, hf); posed = true; }   /* the second eye reuses the pose */
    if (!posed) return;
    GLint pv = 0, pt = 0, pact = 0; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pv); glGetIntegerv(GL_ACTIVE_TEXTURE, &pact); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pt);
    glUseProgram(prog); glUniformMatrix4fv(uVP, 1, GL_FALSE, vp); glUniform1i(uT, 0); glBindVertexArray(vao);
    for (int d = 0; d < nd; d++) { glBindTexture(GL_TEXTURE_2D, dTex[d]); glDrawElements(GL_TRIANGLES, dCount[d], GL_UNSIGNED_INT, (void*)(size_t)(dFirst[d] * 4)); }
    glBindVertexArray(pv); glBindTexture(GL_TEXTURE_2D, pt); glActiveTexture(pact);
}
#include "outfit_game1595.h"
}   // namespace maxmenu1360
int outfit_hang1594(int k, std::vector<float>* m, int* first, int* count, GLuint* tex) { using namespace maxmenu1360;   /* the clothes alone, the arms hanging down, as on a hanger: x right, y up (the shoes at 9 cm), z to the front */
    if (!outfit_ok1594(k)) return 0; const Of1594& o = s_of1594[k]; float feet = -9.f; for (const V& v : o.vs) feet = fmaxf(feet, v.p[2]); int n = 0;
    for (int d = 0; d < o.nd; d++) { if (!o.cloth[d]) continue; first[n] = (int)m->size() / 8; for (int i = 0; i < o.count[d]; i++) { const V& v = o.vs[o.ix[o.first[d] + i]]; float p[3] = {v.p[0], v.p[1], v.p[2]}, q[3] = {v.n[0], v.n[1], v.n[2]};
            for (int s = 0; s < 2; s++) { float w = 0.f; for (int j = 0; j < 4; j++) { const int b = v.bi[j]; if (s ? b >= 13 && b <= 16 : b >= 17 && b <= 19) w += v.bw[j]; } if (w <= 0.f) continue; const float a = (s ? 0.30f : -0.30f) * w, c = cosf(a), sn = sinf(a), px = s ? 0.232f : -0.232f, pz = 0.117f, x = p[0] - px, z = p[2] - pz; p[0] = px + x * c - z * sn; p[2] = pz + x * sn + z * c; const float nx = q[0] * c - q[2] * sn; q[2] = q[0] * sn + q[2] * c; q[0] = nx; }
            m->insert(m->end(), {-p[0], feet - p[2] + 0.09f, p[1], -q[0], -q[2], q[1], v.uv[0], v.uv[1]}); }
        count[n] = (int)m->size() / 8 - first[n]; tex[n] = o.tex[d]; n++; }
    return n; }

bool maxrest1592(const float (**x)[12], const float** r, const float** u, const float** f) { using namespace maxmenu1360; if (!ok) return false; *x = X; *r = Rs; *u = Us; *f = Fs; return true; }   /* MPVR_ARM_STEADY_DEV1592 */
