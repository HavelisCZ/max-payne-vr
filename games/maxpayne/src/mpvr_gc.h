/* MPVR_GAME_COLT_DEV1373: the game's own Colt (patch/gamewpn/gw_convert.py gc, gw_cfg.py): an added weapon on the Colt (rp 7, magsys profile 4,
   variant 12), made from mpvr_gc.h (the game Colt). Its own model, slide / handle, trigger and magazine model (kind 10); its own calibration,
   finger keys 89 (the weapon) and 90 (its handle); its magazine shares the Colt magazine's keys. Log MPVR_GAME_COLT_DEV1373. */
namespace armory {
static GLuint s_gcVao, s_gcVbo, s_gcMagVbo; static int s_gcN, s_gcTry, s_gcPart[5]; static std::vector<float> s_gcPts;
static float s_gcMuzP[3] = {0.0003f, 0.0164f, -0.2136f}, s_gcTrig[2] = {-0.0210f, -0.0547f};   /* the muzzle, the trigger's pivot (y z) */
static const float kGcAnchor[3] = {0.0015f, 0.000f, -0.060f};   /* the grip's middle: drawn 1:1 about it */
static bool s_gcWM; static int s_gcFolN; static float s_gcFolY; static double s_gcShotT[2] = {-10.0, -10.0};
static bool gc_ready() { if (s_gcN > 0) return true; if (s_gcTry > 2) return false; s_gcTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/gc_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[300]; while (fgets(ln, sizeof ln, f)) { float a, b, c, d;
            if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d %d %d", s_gcPart, s_gcPart + 1, s_gcPart + 2, s_gcPart + 3, s_gcPart + 4) == 5;
            else if (sscanf(ln, "seat %f %f %f", &a, &b, &c) == 3) { ::g_gcSeat[0] = a; ::g_gcSeat[1] = b; ::g_gcSeat[2] = c; }
            else if (sscanf(ln, "axis %f %f %f", &a, &b, &c) == 3) { ::g_gcAx[0] = a; ::g_gcAx[1] = b; ::g_gcAx[2] = c; }
            else if (sscanf(ln, "travel %f", &a) == 1) ::g_gcL = a;
            else if (sscanf(ln, "slide %f %f %f %f", &a, &b, &c, &d) == 4) { ::g_gcSlideP[0] = a; ::g_gcSlideP[1] = b; ::g_gcSlideP[2] = c; ::g_gcSlideMax = d; }
            else if (sscanf(ln, "trigger %f %f", &a, &b) == 2) { s_gcTrig[0] = a; s_gcTrig[1] = b; }
            else if (sscanf(ln, "muzzle %f %f %f", &a, &b, &c) == 3) { s_gcMuzP[0] = a; s_gcMuzP[1] = b; s_gcMuzP[2] = c; }
            else if (!strncmp(ln, "follower ", 9)) { int fn = 0; float fy = 0.f; if (sscanf(ln + 9, "%d %f", &fn, &fy) == 2) { s_gcFolN = fn; s_gcFolY = fy; } }
            else if (sscanf(ln, "port %f %f %f", &a, &b, &c) == 3) { ::g_gcPort[0] = a; ::g_gcPort[1] = b; ::g_gcPort[2] = c; } } fclose(f); }
    if (!okp) { LOG("MPVR_GAME_COLT_DEV1373: %s missing", p); return false; }
    gw_file1464("gc", p, sizeof p);   /* MPVR_GW_FROM_GAME_DEV1464 */ FILE* f = fopen(p, "rb");
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 200000 || !h[1] || h[1] > 200000 || h[2] < 64 || h[2] > 4096 || h[3] < 64 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_GAME_COLT_DEV1373: %s missing or bad", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_GAME_COLT_DEV1373: %s short", p); return false; }
    const int g4 = s_gcPart[0] + s_gcPart[1] + s_gcPart[2] + s_gcPart[3]; if (g4 + s_gcPart[4] != (int)h[1] || s_gcPart[0] <= 0 || s_gcPart[1] <= 0 || s_gcPart[4] <= 0) { LOG("MPVR_GAME_COLT_DEV1373: the parts do not match the model (%d %d %d %d %d vs %u)", s_gcPart[0], s_gcPart[1], s_gcPart[2], s_gcPart[3], s_gcPart[4], h[1]); return false; }
    for (uint32_t i = 0; i < h[1]; i++) if (idx[i] >= h[0]) { LOG("MPVR_GAME_COLT_DEV1373: a bad index"); return false; }
    s_gcPts.clear(); { std::vector<uint8_t> seen(h[0], 0); for (int i = 0; i < s_gcPart[0]; i++) seen[idx[i]] = 1; for (uint32_t i = 0; i < h[0]; i++) if (seen[i]) s_gcPts.insert(s_gcPts.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 3); }   /* the finger wrap: the frame (few vertices: all) */
    std::vector<float> v, mA; v.reserve((size_t)g4 * 11); mA.reserve((size_t)s_gcPart[4] * 11);
    for (uint32_t i = 0; i < h[1]; i++) { const float* s = &iv[(size_t)idx[i] * 8]; std::vector<float>& o = (int)i < g4 ? v : mA; o.insert(o.end(), s, s + 8); o.push_back(0.f); o.push_back(0.f); o.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    mag_stack1158(mA, tex, h[2], h[3], 10);   /* its own 9 mm rounds in its own magazine (the brass texels into the texture's corner, before the upload) */
    auto attrs = []() { glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32); };
    glGenVertexArrays(1, &s_gcVao); glGenBuffers(1, &s_gcVbo); own_bind1323(s_gcVao); glBindBuffer(GL_ARRAY_BUFFER, s_gcVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW); attrs();
    glGenVertexArrays(1, &::g_gcMagVao1373); glGenBuffers(1, &s_gcMagVbo); glBindVertexArray(::g_gcMagVao1373); glBindBuffer(GL_ARRAY_BUFFER, s_gcMagVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(mA.size() * 4), mA.data(), GL_STATIC_DRAW); attrs();
    obb1309_set(::g_gcMagBB1373, mA, ::g_gcAx); mag_geo1312(4, mA, ::g_gcSeat, ::g_gcAx);   /* MPVR_MAG_GEO_1312 */   /* MPVR_JOLT_OBB_1309 */ { float* B = ::g_gcMagBB1373; for (int k = 0; k < 3; k++) { B[k] = 1e9f; B[3 + k] = -1e9f; } for (size_t i = 0; i + 11 <= mA.size(); i += 11) for (int k = 0; k < 3; k++) { B[k] = fminf(B[k], mA[i + k]); B[3 + k] = fmaxf(B[3 + k], mA[i + k]); } }
    GLuint t = 0; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    ::g_gcTex1373 = t; glBindTexture(GL_TEXTURE_2D, pTex); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); ::g_gcMagN1373 = (int)(mA.size() / 11); s_gcN = g4;
    LOG("MPVR_GAME_COLT_DEV1373: the game Colt loaded (%s, MPVR_GAME_TEX_DEV1375 the uv v = the image row, texture %u x %u): frame %d, slide %d, trigger %d, magazine %d triangles (%d rounds fit); seat %.4f %.4f %.4f, axis %.3f %.3f %.3f, travel %.3f, slide max %.3f, muzzle z %.3f",
        p, h[2], h[3], s_gcPart[0] / 3, s_gcPart[1] / 3, s_gcPart[3] / 3, s_gcPart[4] / 3, s_rkCap[10], ::g_gcSeat[0], ::g_gcSeat[1], ::g_gcSeat[2], ::g_gcAx[0], ::g_gcAx[1], ::g_gcAx[2], ::g_gcL, ::g_gcSlideMax, s_gcMuzP[2]); return true; }
static void gc_mag_draw(const float* M, int n) {   /* the magazine, its rounds (the top n), the follower under the last one */
    if (!gc_ready()) return; const int N = ::g_gcMagN1373, F = s_gcFolN > 0 && s_gcFolN % 3 == 0 && s_gcFolN < N ? s_gcFolN : 0; if (N <= 0) return;
    glBindVertexArray(::g_gcMagVao1373); glBindTexture(GL_TEXTURE_2D, ::g_gcTex1373); glUniformMatrix4fv(u_m, 1, GL_FALSE, M); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f); glDrawArrays(GL_TRIANGLES, 0, N - F); rem_fin_off();
    rounds1158(10, n); if (F <= 0) return;
    const int cap = s_rkCap[10], k = n < 0 ? cap : std::min(n, cap); float yt = s_gcFolY;
    if (cap > 0) yt = k > 0 ? s_rkY0_1327[10] - (k - 1) * s_rkSt_1327[10] - s_rkR_1327[10] - 0.0003f : s_rkY0_1327[10] + s_rkR_1327[10] - 0.0010f;
    const float ay = -::g_gcAx[1], az = -::g_gcAx[2], t = ay > 0.1f ? fmaxf(0.f, yt - s_gcFolY) / ay : 0.f; const float T[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, ay * t, az * t, 1}; float MT[16]; m_mul(M, T, MT);
    glBindVertexArray(::g_gcMagVao1373); glBindTexture(GL_TEXTURE_2D, ::g_gcTex1373); glUniformMatrix4fv(u_m, 1, GL_FALSE, MT); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f); glDrawArrays(GL_TRIANGLES, N - F, F); rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, M);
    static int lk = -99; static double lt; if (k != lk && now_s() - lt > 2.0) { lk = k; lt = now_s(); LOG("MPVR_GAME_COLT_DEV1373: its magazine with %d rounds: the follower %.1f mm up", k, t * 1000.f); } }
static void gc_fix(float* m) {   /* 1:1 (the model is in metres) about the grip: the Colt's calibration may scale its own model */
    float a0[3]; for (int k = 0; k < 3; k++) a0[k] = m[k] * kGcAnchor[0] + m[4 + k] * kGcAnchor[1] + m[8 + k] * kGcAnchor[2] + m[12 + k];
    for (int c = 0; c < 3; c++) { const float L = sqrtf(m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]); if (L > 1e-6f) for (int k = 0; k < 3; k++) m[c * 4 + k] /= L; }
    for (int k = 0; k < 3; k++) m[12 + k] = a0[k] - (m[k] * kGcAnchor[0] + m[4 + k] * kGcAnchor[1] + m[8 + k] * kGcAnchor[2]); }
static void gc_part(int p, const float* mm) { if (p < 0 || p > 3 || s_gcPart[p] <= 0) return; int f = 0; for (int i = 0; i < p; i++) f += s_gcPart[i]; glUniformMatrix4fv(u_m, 1, GL_FALSE, mm); glDrawArrays(GL_TRIANGLES, f, s_gcPart[p]); }
static void gc_log(const char* st, int G, int obj, const float* m) { static const char* last[8]; static double t[8]; int k = 0; for (; k < 8; k++) if (last[k] == st || !last[k]) break; if (k == 8) k = 0; last[k] = st; if (now_s() - t[k] < 3.0) return; t[k] = now_s();
    LOG("MPVR_GAME_COLT_DEV1373: drawn as THE GAME COLT (own model): %s, hand %d, obj %d (id %d), at %.2f %.2f %.2f, its magazine %s", st, G, obj, obj >= 0 && obj < (int)s_obj.size() ? s_obj[obj].id : -1, m[12], m[13], m[14], s_gcWM ? "drawn with it (its own kind)" : "NOT ASKED (drawn by the game after it)"); }
static void gc_draw(const float* m0, int G, int obj, bool withMag, const char* st) { OwnLodEnd1321 le1373_;   /* MPVR_OWN_LOD_DEV1321 */
    if (!gc_ready()) return; float m[16]; memcpy(m, m0, 64); gc_fix(m); const bool hv = G == 0 || G == 1; s_gcWM = withMag; gc_log(st, G, obj, m);
    glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); sld_set(0, m, nullptr); rem_fin_off(); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f);
    own_bind1323(s_gcVao); glBindTexture(GL_TEXTURE_2D, ::g_gcTex1373);
    gc_part(0, m);
    float so[16]; memcpy(so, m, 64); float off = 0.f; { const bool b0 = ::g_coGc; ::g_coGc = true; if ((obj >= 0 || hv) && ::magsys_slide_m(G, obj >= 0 ? obj : -10 - G, m, so)) off = (so[12] - m[12]) * m[8] + (so[13] - m[13]) * m[9] + (so[14] - m[14]) * m[10]; ::g_coGc = b0; }   /* the Colt's slide (racked, held open) with its own travel */
    if (hv && false) { const float tk = (float)(now_s() - s_gcShotT[G]); if (tk >= 0.f && tk < 0.09f) { const float sm = ::g_gcSlideMax > 0.005f ? ::g_gcSlideMax : 0.040f, k = sm * sinf(3.14159f * tk / 0.09f); if (k > off) { for (int q = 0; q < 3; q++) so[12 + q] = m[12 + q] + m[8 + q] * k; off = k; } } }   /* the recoil: the slide back and forward at a shot */
    gc_part(1, so);
    { float pl = 0.f; if (hv) { HostInput in; host_get_input(&in); pl = fmaxf(0.f, fminf(1.f, in.axes[G ? 5 : 4])); } float mt[16]; wd_rx(m, -13.f * pl, s_gcTrig[0], s_gcTrig[1], mt); gc_part(3, mt); }   /* the trigger with the hand's trigger (13 deg back) */
    rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
    if (hv) own_mr1411(7, m);   /* MPVR_OWN_MR_DEV1411 */   /* the finger wrap fits the drawn game Colt */
    if (withMag) { const bool b0 = ::g_coGc; ::g_coGc = ::g_gcMagN1373 > 0; ::magsys_draw_mv(7, m, G, obj); ::g_coGc = b0; }   /* its magazine always as its own (the Colt's magsys reads its places) */
    own_bind1323(s_gcVao); }
static void gc_muz_init(float* o) {   /* the 9th muzzle row: from its own muzzle (the model) over the game model's muzzle, once */
    const float* gm = fire::muzzle(9); if (!gm || !gc_ready()) { memcpy(o, g_repMuz[7], 12); return; }
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = -1; s_calOverride = g_gcCal; rem_cal(C, 7); s_calOverride = nullptr; s_calHand = sh; } gc_fix(C);
    float w[3]; for (int k = 0; k < 3; k++) w[k] = C[k] * s_gcMuzP[0] + C[4 + k] * s_gcMuzP[1] + C[8 + k] * s_gcMuzP[2] + C[12 + k];
    o[0] = (w[0] - gm[0]) * 100.f; o[1] = (w[1] - gm[1]) * 100.f; o[2] = -(w[2] - gm[2]) * 100.f; LOG("MPVR_GAME_COLT_DEV1373: its own muzzle row from the model: %.2f %.2f %.2f cm (the Colt's %.2f %.2f %.2f)", o[0], o[1], o[2], g_repMuz[7][0], g_repMuz[7][1], g_repMuz[7][2]); }
}   /* namespace armory */
bool armory_gc_obj(int i) { return armory::gc_obj(i); }
void armory_gc_shot(int G) { if (G < 0 || G > 1) return; armory::s_gcShotT[G] = now_s(); static double lg; if (now_s() - lg > 1.0) { lg = now_s(); LOG("MPVR_GAME_COLT_DEV1373: hand %d: a shot: the slide kicks back", G); } }   /* magsys: a round fired */
bool armory_gc_game_hand(int h) { if (!(g_isInGame && *g_isInGame) || h < 0 || h > 1 || ::holster_hand_var1257(h) != 12) return false; const int k = ::gun_hand_key(h); return (k == 9); }   /* the game Colt in THIS hand (the game) */
bool armory_gc_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_gc_game_hand(h); return gc_obj(s_held[h]) && !s_front[h]; }
bool armory_gc_mag_obj(int i) { return armory::gcmag_obj(i); }
float* armory_gc_cal() { armory::gc_cal(); return armory::g_gcCal; }
float* armory_gc_spin() { armory::gc_cal(); return armory::g_gcSpin; }
const float* armory_gc_pts(int* n) { *n = (int)(armory::s_gcPts.size() / 3); return armory::s_gcPts.data(); }
namespace armory {
static bool gc_held_any() { if (g_isInGame && *g_isInGame) return ::armory_gc_game_hand(0) || ::armory_gc_game_hand(1); return gc_obj(s_held[0]) || gc_obj(s_held[1]); }
static void gc_use1373(bool gc) { if (gc && ::g_gcMagN1373 <= 0) gc = false; if (gc == ::g_coGc) return; ::g_coGc = gc;   /* the Colt's magsys reads the game Colt's seat, magazine, keys and grasp while one is drawn or held */
    static double lg; if (now_s() - lg > 3.0) { lg = now_s(); LOG("MPVR_GAME_COLT_DEV1373: the Colt's magazine system now reads %s", gc ? "THE GAME COLT (its seat, magazine model, handle key 90; its magazine: finger 100, ITEM GRIP 106, mpvr_magpalm_gc.txt)" : "the Colt"); } }
}   /* namespace armory */
