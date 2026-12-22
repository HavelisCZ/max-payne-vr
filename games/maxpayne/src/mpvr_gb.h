/* MPVR_GAME_BERETTA_DEV1371: the game's own Beretta (x_data.ras: beretta_lod0.kf2 + beretta.jpg, patch/gamewpn/gb_convert.py): an added
   weapon on the Beretta (holster key 1 / 2, type 1, rp 2, magsys profile 0, variant 9). Its own model 1:1 in the HD Beretta's frame
   (217 mm, the game's 336 triangles + its own magazine), the game's texture (256 -> 512), its own moving parts: the slide (the
   Beretta's magsys slide: racked by the other hand, back at a shot, held open when empty), its own magazine (generated in the grip:
   body, lips, follower, a black base plate; the grip's bottom has the well), 9 mm x 15 (kind 7). Its own calibration of everything:
   mpvr_gb_cal.txt + mpvr_gb_spin.txt, finger keys 82 (the weapon), 83 (its magazine), 84 (its slide), ITEM GRIP 89 (its magazine),
   the magazine grasp mpvr_magpalm_gb.txt (slot 7), the 9th muzzle row, the cabinet pose 23. Only from the main menu (the house).
   Log MPVR_GAME_BERETTA_DEV1371. Included in armory.h after mpvr_mn.h. */
#include "gw_recipe1464.h"   /* MPVR_GW_FROM_GAME_DEV1464 */
namespace armory {
static GLuint s_gbVao, s_gbVbo, s_gbMagVbo; static int s_gbN, s_gbTry, s_gbPart[5]; static std::vector<float> s_gbPts;
static float s_gbMuzP[3] = {-0.002f, 0.0105f, -0.166f}, s_gbTrig[2] = {-0.0207f, -0.0404f};   /* the muzzle, the trigger's pivot (y z) */
static const float kGbAnchor[3] = {-0.002f, -0.080f, 0.020f};   /* the grip's middle: drawn 1:1 about it */
static bool s_gbWM; static int s_gbFolN; static float s_gbFolY; static double s_gbShotT[2] = {-10.0, -10.0};
static bool gb_ready() { if (s_gbN > 0) return true; if (s_gbTry > 2) return false; s_gbTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/gb_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[300]; while (fgets(ln, sizeof ln, f)) { float a, b, c, d;
            if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d %d %d", s_gbPart, s_gbPart + 1, s_gbPart + 2, s_gbPart + 3, s_gbPart + 4) == 5;
            else if (sscanf(ln, "seat %f %f %f", &a, &b, &c) == 3) { ::g_gbSeat[0] = a; ::g_gbSeat[1] = b; ::g_gbSeat[2] = c; }
            else if (sscanf(ln, "axis %f %f %f", &a, &b, &c) == 3) { ::g_gbAx[0] = a; ::g_gbAx[1] = b; ::g_gbAx[2] = c; }
            else if (sscanf(ln, "travel %f", &a) == 1) ::g_gbL = a;
            else if (sscanf(ln, "slide %f %f %f %f", &a, &b, &c, &d) == 4) { ::g_gbSlideP[0] = a; ::g_gbSlideP[1] = b; ::g_gbSlideP[2] = c; ::g_gbSlideMax = d; }
            else if (sscanf(ln, "trigger %f %f", &a, &b) == 2) { s_gbTrig[0] = a; s_gbTrig[1] = b; }
            else if (sscanf(ln, "muzzle %f %f %f", &a, &b, &c) == 3) { s_gbMuzP[0] = a; s_gbMuzP[1] = b; s_gbMuzP[2] = c; }
            else if (!strncmp(ln, "follower ", 9)) { int fn = 0; float fy = 0.f; if (sscanf(ln + 9, "%d %f", &fn, &fy) == 2) { s_gbFolN = fn; s_gbFolY = fy; } }
            else if (sscanf(ln, "port %f %f %f", &a, &b, &c) == 3) { ::g_gbPort[0] = a; ::g_gbPort[1] = b; ::g_gbPort[2] = c; } } fclose(f); }
    if (!okp) { LOG("MPVR_GAME_BERETTA_DEV1371: %s missing", p); return false; }
    gw_file1464("gb", p, sizeof p);   /* MPVR_GW_FROM_GAME_DEV1464 */ FILE* f = fopen(p, "rb");
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 200000 || !h[1] || h[1] > 200000 || h[2] < 64 || h[2] > 4096 || h[3] < 64 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_GAME_BERETTA_DEV1371: %s missing or bad", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_GAME_BERETTA_DEV1371: %s short", p); return false; }
    const int g4 = s_gbPart[0] + s_gbPart[1] + s_gbPart[2] + s_gbPart[3]; if (g4 + s_gbPart[4] != (int)h[1] || s_gbPart[0] <= 0 || s_gbPart[1] <= 0 || s_gbPart[4] <= 0) { LOG("MPVR_GAME_BERETTA_DEV1371: the parts do not match the model (%d %d %d %d %d vs %u)", s_gbPart[0], s_gbPart[1], s_gbPart[2], s_gbPart[3], s_gbPart[4], h[1]); return false; }
    for (uint32_t i = 0; i < h[1]; i++) if (idx[i] >= h[0]) { LOG("MPVR_GAME_BERETTA_DEV1371: a bad index"); return false; }
    s_gbPts.clear(); { std::vector<uint8_t> seen(h[0], 0); for (int i = 0; i < s_gbPart[0]; i++) seen[idx[i]] = 1; for (uint32_t i = 0; i < h[0]; i++) if (seen[i]) s_gbPts.insert(s_gbPts.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 3); }   /* the finger wrap: the frame (few vertices: all) */
    std::vector<float> v, mA; v.reserve((size_t)g4 * 11); mA.reserve((size_t)s_gbPart[4] * 11);
    for (uint32_t i = 0; i < h[1]; i++) { const float* s = &iv[(size_t)idx[i] * 8]; std::vector<float>& o = (int)i < g4 ? v : mA; o.insert(o.end(), s, s + 8); o.push_back(0.f); o.push_back(0.f); o.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    mag_stack1158(mA, tex, h[2], h[3], 7);   /* its own 9 mm rounds in its own magazine (the brass texels into the texture's corner, before the upload) */
    auto attrs = []() { glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32); };
    glGenVertexArrays(1, &s_gbVao); glGenBuffers(1, &s_gbVbo); own_bind1323(s_gbVao); glBindBuffer(GL_ARRAY_BUFFER, s_gbVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW); attrs();
    glGenVertexArrays(1, &::g_gbMagVao1371); glGenBuffers(1, &s_gbMagVbo); glBindVertexArray(::g_gbMagVao1371); glBindBuffer(GL_ARRAY_BUFFER, s_gbMagVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(mA.size() * 4), mA.data(), GL_STATIC_DRAW); attrs();
    obb1309_set(::g_gbMagBB1371, mA, ::g_gbAx); mag_geo1312(0, mA, ::g_gbSeat, ::g_gbAx);   /* MPVR_MAG_GEO_1312 */   /* MPVR_JOLT_OBB_1309 */ { float* B = ::g_gbMagBB1371; for (int k = 0; k < 3; k++) { B[k] = 1e9f; B[3 + k] = -1e9f; } for (size_t i = 0; i + 11 <= mA.size(); i += 11) for (int k = 0; k < 3; k++) { B[k] = fminf(B[k], mA[i + k]); B[3 + k] = fmaxf(B[3 + k], mA[i + k]); } }
    GLuint t = 0; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    ::g_gbTex1371 = t; glBindTexture(GL_TEXTURE_2D, pTex); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); ::g_gbMagN1371 = (int)(mA.size() / 11); s_gbN = g4;
    LOG("MPVR_GAME_BERETTA_DEV1371: the game Beretta loaded (%s, MPVR_GAME_TEX_DEV1375 the uv v = the image row, texture %u x %u): frame %d, slide %d, trigger %d, magazine %d triangles (%d rounds fit); seat %.4f %.4f %.4f, axis %.3f %.3f %.3f, travel %.3f, slide max %.3f, muzzle z %.3f",
        p, h[2], h[3], s_gbPart[0] / 3, s_gbPart[1] / 3, s_gbPart[3] / 3, s_gbPart[4] / 3, s_rkCap[7], ::g_gbSeat[0], ::g_gbSeat[1], ::g_gbSeat[2], ::g_gbAx[0], ::g_gbAx[1], ::g_gbAx[2], ::g_gbL, ::g_gbSlideMax, s_gbMuzP[2]); return true; }
static void gb_mag_draw(const float* M, int n) {   /* the magazine, its rounds (the top n), the follower under the last one */
    if (!gb_ready()) return; const int N = ::g_gbMagN1371, F = s_gbFolN > 0 && s_gbFolN % 3 == 0 && s_gbFolN < N ? s_gbFolN : 0; if (N <= 0) return;
    glBindVertexArray(::g_gbMagVao1371); glBindTexture(GL_TEXTURE_2D, ::g_gbTex1371); glUniformMatrix4fv(u_m, 1, GL_FALSE, M); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f); glDrawArrays(GL_TRIANGLES, 0, N - F); rem_fin_off();
    rounds1158(7, n); if (F <= 0) return;
    const int cap = s_rkCap[7], k = n < 0 ? cap : std::min(n, cap); float yt = s_gbFolY;
    if (cap > 0) yt = k > 0 ? s_rkY0_1327[7] - (k - 1) * s_rkSt_1327[7] - s_rkR_1327[7] - 0.0003f : s_rkY0_1327[7] + s_rkR_1327[7] - 0.0010f;
    const float ay = -::g_gbAx[1], az = -::g_gbAx[2], t = ay > 0.1f ? fmaxf(0.f, yt - s_gbFolY) / ay : 0.f; const float T[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, ay * t, az * t, 1}; float MT[16]; m_mul(M, T, MT);
    glBindVertexArray(::g_gbMagVao1371); glBindTexture(GL_TEXTURE_2D, ::g_gbTex1371); glUniformMatrix4fv(u_m, 1, GL_FALSE, MT); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f); glDrawArrays(GL_TRIANGLES, N - F, F); rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, M);
    static int lk = -99; static double lt; if (k != lk && now_s() - lt > 2.0) { lk = k; lt = now_s(); LOG("MPVR_GAME_BERETTA_DEV1371: its magazine with %d rounds: the follower %.1f mm up", k, t * 1000.f); } }
static void gb_fix(float* m) {   /* 1:1 (the model is in metres) about the grip: the Beretta's calibration may scale its own model */
    float a0[3]; for (int k = 0; k < 3; k++) a0[k] = m[k] * kGbAnchor[0] + m[4 + k] * kGbAnchor[1] + m[8 + k] * kGbAnchor[2] + m[12 + k];
    for (int c = 0; c < 3; c++) { const float L = sqrtf(m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]); if (L > 1e-6f) for (int k = 0; k < 3; k++) m[c * 4 + k] /= L; }
    for (int k = 0; k < 3; k++) m[12 + k] = a0[k] - (m[k] * kGbAnchor[0] + m[4 + k] * kGbAnchor[1] + m[8 + k] * kGbAnchor[2]); }
static void gb_part(int p, const float* mm) { if (p < 0 || p > 3 || s_gbPart[p] <= 0) return; int f = 0; for (int i = 0; i < p; i++) f += s_gbPart[i]; glUniformMatrix4fv(u_m, 1, GL_FALSE, mm); glDrawArrays(GL_TRIANGLES, f, s_gbPart[p]); }
static void gb_log(const char* st, int G, int obj, const float* m) { static const char* last[8]; static double t[8]; int k = 0; for (; k < 8; k++) if (last[k] == st || !last[k]) break; if (k == 8) k = 0; last[k] = st; if (now_s() - t[k] < 3.0) return; t[k] = now_s();
    LOG("MPVR_GAME_BERETTA_DEV1371: drawn as THE GAME BERETTA (own model): %s, hand %d, obj %d (id %d), at %.2f %.2f %.2f, its magazine %s", st, G, obj, obj >= 0 && obj < (int)s_obj.size() ? s_obj[obj].id : -1, m[12], m[13], m[14], s_gbWM ? "drawn with it (its own kind)" : "NOT ASKED (drawn by the game after it)"); }
static void gb_draw(const float* m0, int G, int obj, bool withMag, const char* st) { OwnLodEnd1321 le1371_;   /* MPVR_OWN_LOD_DEV1321 */
    if (!gb_ready()) return; float m[16]; memcpy(m, m0, 64); gb_fix(m); const bool hv = G == 0 || G == 1; s_gbWM = withMag; gb_log(st, G, obj, m);
    glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); sld_set(0, m, nullptr); rem_fin_off(); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f);
    own_bind1323(s_gbVao); glBindTexture(GL_TEXTURE_2D, ::g_gbTex1371);
    gb_part(0, m);
    float so[16]; memcpy(so, m, 64); float off = 0.f; { const bool b0 = ::g_beGb; ::g_beGb = true; if ((obj >= 0 || hv) && ::magsys_slide_m(G, obj >= 0 ? obj : -10 - G, m, so)) off = (so[12] - m[12]) * m[8] + (so[13] - m[13]) * m[9] + (so[14] - m[14]) * m[10]; ::g_beGb = b0; }   /* the Beretta's slide (racked, held open) with its own travel */
    if (hv) { const float tk = (float)(now_s() - s_gbShotT[G]); if (tk >= 0.f && tk < 0.09f) { const float sm = ::g_gbSlideMax > 0.005f ? ::g_gbSlideMax : 0.040f, k = sm * sinf(3.14159f * tk / 0.09f); if (k > off) { for (int q = 0; q < 3; q++) so[12 + q] = m[12 + q] + m[8 + q] * k; off = k; } } }   /* the recoil: the slide back and forward at a shot */
    gb_part(1, so);
    { float pl = 0.f; if (hv) { HostInput in; host_get_input(&in); pl = fmaxf(0.f, fminf(1.f, in.axes[G ? 5 : 4])); } float mt[16]; wd_rx(m, -13.f * pl, s_gbTrig[0], s_gbTrig[1], mt); gb_part(3, mt); }   /* the trigger with the hand's trigger (13 deg back) */
    rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
    if (hv) own_mr1411(2, m);   /* MPVR_OWN_MR_DEV1411 */   /* the finger wrap fits the drawn game Beretta */
    if (withMag) { const bool b0 = ::g_beGb; ::g_beGb = ::g_gbMagN1371 > 0; ::magsys_draw_mv(2, m, G, obj); ::g_beGb = b0; }   /* its magazine always as its own (the Beretta's magsys reads its places) */
    own_bind1323(s_gbVao); }
static void gb_muz_init(float* o) {   /* the 9th muzzle row: from its own muzzle (the model) over the game model's muzzle, once */
    const float* gm = fire::muzzle(1); if (!gm || !gb_ready()) { memcpy(o, g_repMuz[2], 12); return; }
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = -1; s_calOverride = g_gbCal; rem_cal(C, 2); s_calOverride = nullptr; s_calHand = sh; } gb_fix(C);
    float w[3]; for (int k = 0; k < 3; k++) w[k] = C[k] * s_gbMuzP[0] + C[4 + k] * s_gbMuzP[1] + C[8 + k] * s_gbMuzP[2] + C[12 + k];
    o[0] = (w[0] - gm[0]) * 100.f; o[1] = (w[1] - gm[1]) * 100.f; o[2] = -(w[2] - gm[2]) * 100.f; LOG("MPVR_GAME_BERETTA_DEV1371: its own muzzle row from the model: %.2f %.2f %.2f cm (the Beretta's %.2f %.2f %.2f)", o[0], o[1], o[2], g_repMuz[2][0], g_repMuz[2][1], g_repMuz[2][2]); }
}   /* namespace armory */
bool armory_gb_obj(int i) { return armory::gb_obj(i); }
void armory_gb_shot(int G) { if (G < 0 || G > 1) return; armory::s_gbShotT[G] = now_s(); static double lg; if (now_s() - lg > 1.0) { lg = now_s(); LOG("MPVR_GAME_BERETTA_DEV1371: hand %d: a shot: the slide kicks back", G); } }   /* magsys: a round fired */
bool armory_gb_game_hand(int h) { if (!(g_isInGame && *g_isInGame) || h < 0 || h > 1 || ::holster_hand_var1257(h) != 9) return false; const int k = ::gun_hand_key(h); return k == 1 || k == 2; }   /* the game Beretta in THIS hand (the game) */
bool armory_gb_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_gb_game_hand(h); return gb_obj(s_held[h]) && !s_front[h]; }
bool armory_gb_mag_obj(int i) { return armory::gbmag_obj(i); }
float* armory_gb_cal() { armory::gb_cal(); return armory::g_gbCal; }
float* armory_gb_spin() { armory::gb_cal(); return armory::g_gbSpin; }
const float* armory_gb_pts(int* n) { *n = (int)(armory::s_gbPts.size() / 3); return armory::s_gbPts.data(); }
namespace armory {
static bool gb_held_any() { if (g_isInGame && *g_isInGame) return ::armory_gb_game_hand(0) || ::armory_gb_game_hand(1); return gb_obj(s_held[0]) || gb_obj(s_held[1]); }
static void be_use1371(bool gb) { if (gb && ::g_gbMagN1371 <= 0) gb = false; if (gb == ::g_beGb) return; ::g_beGb = gb;   /* the Beretta's magsys reads the game Beretta's seat, magazine, keys and grasp while one is drawn or held */
    static double lg; if (now_s() - lg > 3.0) { lg = now_s(); LOG("MPVR_GAME_BERETTA_DEV1371: the Beretta's magazine system now reads %s", gb ? "THE GAME BERETTA (its seat, magazine, finger keys 83/84, ITEM GRIP 89)" : "the Beretta"); } }
}   /* namespace armory */
