/* MPVR_GAME_INGRAM_DEV1373: the game's own Ingram (patch/gamewpn/gw_convert.py gi, gw_cfg.py): an added weapon on the Uzi (rp 5, magsys profile 2,
   variant 11), made from mpvr_gi.h (the game Ingram). Its own model, slide / handle, trigger and magazine model (kind 9); its own calibration,
   finger keys 87 (the weapon) and 88 (its handle); its magazine shares the Uzi magazine's keys. Log MPVR_GAME_INGRAM_DEV1373. */
namespace armory {
static GLuint s_giVao, s_giVbo, s_giMagVbo; static int s_giN, s_giTry, s_giPart[5]; static std::vector<float> s_giPts;
static float s_giMuzP[3] = {0.0003f, 0.0164f, -0.2136f}, s_giTrig[2] = {-0.0210f, -0.0547f};   /* the muzzle, the trigger's pivot (y z) */
static const float kGiAnchor[3] = {-0.0005f, -0.070f, -0.035f};   /* the grip's middle: drawn 1:1 about it */
static bool s_giWM; static int s_giFolN; static float s_giFolY; static double s_giShotT[2] = {-10.0, -10.0};
static bool gi_ready() { if (s_giN > 0) return true; if (s_giTry > 2) return false; s_giTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/gi_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[300]; while (fgets(ln, sizeof ln, f)) { float a, b, c, d;
            if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d %d %d", s_giPart, s_giPart + 1, s_giPart + 2, s_giPart + 3, s_giPart + 4) == 5;
            else if (sscanf(ln, "seat %f %f %f", &a, &b, &c) == 3) { ::g_giSeat[0] = a; ::g_giSeat[1] = b; ::g_giSeat[2] = c; }
            else if (sscanf(ln, "axis %f %f %f", &a, &b, &c) == 3) { ::g_giAx[0] = a; ::g_giAx[1] = b; ::g_giAx[2] = c; }
            else if (sscanf(ln, "travel %f", &a) == 1) ::g_giL = a;
            else if (sscanf(ln, "slide %f %f %f %f", &a, &b, &c, &d) == 4) { ::g_giSlideP[0] = a; ::g_giSlideP[1] = b; ::g_giSlideP[2] = c; ::g_giSlideMax = d; }
            else if (sscanf(ln, "trigger %f %f", &a, &b) == 2) { s_giTrig[0] = a; s_giTrig[1] = b; }
            else if (sscanf(ln, "muzzle %f %f %f", &a, &b, &c) == 3) { s_giMuzP[0] = a; s_giMuzP[1] = b; s_giMuzP[2] = c; }
            else if (!strncmp(ln, "follower ", 9)) { int fn = 0; float fy = 0.f; if (sscanf(ln + 9, "%d %f", &fn, &fy) == 2) { s_giFolN = fn; s_giFolY = fy; } }
            else if (sscanf(ln, "port %f %f %f", &a, &b, &c) == 3) { ::g_giPort[0] = a; ::g_giPort[1] = b; ::g_giPort[2] = c; } } fclose(f); }
    if (!okp) { LOG("MPVR_GAME_INGRAM_DEV1373: %s missing", p); return false; }
    gw_file1464("gi", p, sizeof p);   /* MPVR_GW_FROM_GAME_DEV1464 */ FILE* f = fopen(p, "rb");
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 200000 || !h[1] || h[1] > 200000 || h[2] < 64 || h[2] > 4096 || h[3] < 64 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_GAME_INGRAM_DEV1373: %s missing or bad", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_GAME_INGRAM_DEV1373: %s short", p); return false; }
    const int g4 = s_giPart[0] + s_giPart[1] + s_giPart[2] + s_giPart[3]; if (g4 + s_giPart[4] != (int)h[1] || s_giPart[0] <= 0 || s_giPart[1] <= 0 || s_giPart[4] <= 0) { LOG("MPVR_GAME_INGRAM_DEV1373: the parts do not match the model (%d %d %d %d %d vs %u)", s_giPart[0], s_giPart[1], s_giPart[2], s_giPart[3], s_giPart[4], h[1]); return false; }
    for (uint32_t i = 0; i < h[1]; i++) if (idx[i] >= h[0]) { LOG("MPVR_GAME_INGRAM_DEV1373: a bad index"); return false; }
    s_giPts.clear(); { std::vector<uint8_t> seen(h[0], 0); for (int i = 0; i < s_giPart[0]; i++) seen[idx[i]] = 1; for (uint32_t i = 0; i < h[0]; i++) if (seen[i]) s_giPts.insert(s_giPts.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 3); }   /* the finger wrap: the frame (few vertices: all) */
    std::vector<float> v, mA; v.reserve((size_t)g4 * 11); mA.reserve((size_t)s_giPart[4] * 11);
    for (uint32_t i = 0; i < h[1]; i++) { const float* s = &iv[(size_t)idx[i] * 8]; std::vector<float>& o = (int)i < g4 ? v : mA; o.insert(o.end(), s, s + 8); o.push_back(0.f); o.push_back(0.f); o.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    mag_stack1158(mA, tex, h[2], h[3], 9);   /* its own 9 mm rounds in its own magazine (the brass texels into the texture's corner, before the upload) */
    auto attrs = []() { glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32); };
    glGenVertexArrays(1, &s_giVao); glGenBuffers(1, &s_giVbo); own_bind1323(s_giVao); glBindBuffer(GL_ARRAY_BUFFER, s_giVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW); attrs();
    glGenVertexArrays(1, &::g_giMagVao1373); glGenBuffers(1, &s_giMagVbo); glBindVertexArray(::g_giMagVao1373); glBindBuffer(GL_ARRAY_BUFFER, s_giMagVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(mA.size() * 4), mA.data(), GL_STATIC_DRAW); attrs();
    obb1309_set(::g_giMagBB1373, mA, ::g_giAx); mag_geo1312(5, mA, ::g_giSeat, ::g_giAx);   /* MPVR_MAG_GEO_1312 */   /* MPVR_JOLT_OBB_1309 */ { float* B = ::g_giMagBB1373; for (int k = 0; k < 3; k++) { B[k] = 1e9f; B[3 + k] = -1e9f; } for (size_t i = 0; i + 11 <= mA.size(); i += 11) for (int k = 0; k < 3; k++) { B[k] = fminf(B[k], mA[i + k]); B[3 + k] = fmaxf(B[3 + k], mA[i + k]); } }
    GLuint t = 0; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    ::g_giTex1373 = t; glBindTexture(GL_TEXTURE_2D, pTex); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); ::g_giMagN1373 = (int)(mA.size() / 11); s_giN = g4;
    LOG("MPVR_GAME_INGRAM_DEV1373: the game Ingram loaded (%s, MPVR_GAME_TEX_DEV1375 the uv v = the image row, texture %u x %u): frame %d, slide %d, trigger %d, magazine %d triangles (%d rounds fit); seat %.4f %.4f %.4f, axis %.3f %.3f %.3f, travel %.3f, slide max %.3f, muzzle z %.3f",
        p, h[2], h[3], s_giPart[0] / 3, s_giPart[1] / 3, s_giPart[3] / 3, s_giPart[4] / 3, s_rkCap[9], ::g_giSeat[0], ::g_giSeat[1], ::g_giSeat[2], ::g_giAx[0], ::g_giAx[1], ::g_giAx[2], ::g_giL, ::g_giSlideMax, s_giMuzP[2]); return true; }
static void gi_mag_draw(const float* M, int n) {   /* the magazine, its rounds (the top n), the follower under the last one */
    if (!gi_ready()) return; const int N = ::g_giMagN1373, F = s_giFolN > 0 && s_giFolN % 3 == 0 && s_giFolN < N ? s_giFolN : 0; if (N <= 0) return;
    glBindVertexArray(::g_giMagVao1373); glBindTexture(GL_TEXTURE_2D, ::g_giTex1373); glUniformMatrix4fv(u_m, 1, GL_FALSE, M); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f); glDrawArrays(GL_TRIANGLES, 0, N - F); rem_fin_off();
    rounds1158(9, n); if (F <= 0) return;
    const int cap = s_rkCap[9], k = n < 0 ? cap : std::min(n, cap); float yt = s_giFolY;
    if (cap > 0) yt = k > 0 ? s_rkY0_1327[9] - (k - 1) * s_rkSt_1327[9] - s_rkR_1327[9] - 0.0003f : s_rkY0_1327[9] + s_rkR_1327[9] - 0.0010f;
    const float ay = -::g_giAx[1], az = -::g_giAx[2], t = ay > 0.1f ? fmaxf(0.f, yt - s_giFolY) / ay : 0.f; const float T[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, ay * t, az * t, 1}; float MT[16]; m_mul(M, T, MT);
    glBindVertexArray(::g_giMagVao1373); glBindTexture(GL_TEXTURE_2D, ::g_giTex1373); glUniformMatrix4fv(u_m, 1, GL_FALSE, MT); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f); glDrawArrays(GL_TRIANGLES, N - F, F); rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, M);
    static int lk = -99; static double lt; if (k != lk && now_s() - lt > 2.0) { lk = k; lt = now_s(); LOG("MPVR_GAME_INGRAM_DEV1373: its magazine with %d rounds: the follower %.1f mm up", k, t * 1000.f); } }
static void gi_fix(float* m) {   /* 1:1 (the model is in metres) about the grip: the Uzi's calibration may scale its own model */
    float a0[3]; for (int k = 0; k < 3; k++) a0[k] = m[k] * kGiAnchor[0] + m[4 + k] * kGiAnchor[1] + m[8 + k] * kGiAnchor[2] + m[12 + k];
    for (int c = 0; c < 3; c++) { const float L = sqrtf(m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]); if (L > 1e-6f) for (int k = 0; k < 3; k++) m[c * 4 + k] /= L; }
    for (int k = 0; k < 3; k++) m[12 + k] = a0[k] - (m[k] * kGiAnchor[0] + m[4 + k] * kGiAnchor[1] + m[8 + k] * kGiAnchor[2]); }
static void gi_part(int p, const float* mm) { if (p < 0 || p > 3 || s_giPart[p] <= 0) return; int f = 0; for (int i = 0; i < p; i++) f += s_giPart[i]; glUniformMatrix4fv(u_m, 1, GL_FALSE, mm); glDrawArrays(GL_TRIANGLES, f, s_giPart[p]); }
static void gi_log(const char* st, int G, int obj, const float* m) { static const char* last[8]; static double t[8]; int k = 0; for (; k < 8; k++) if (last[k] == st || !last[k]) break; if (k == 8) k = 0; last[k] = st; if (now_s() - t[k] < 3.0) return; t[k] = now_s();
    LOG("MPVR_GAME_INGRAM_DEV1373: drawn as THE GAME INGRAM (own model): %s, hand %d, obj %d (id %d), at %.2f %.2f %.2f, its magazine %s", st, G, obj, obj >= 0 && obj < (int)s_obj.size() ? s_obj[obj].id : -1, m[12], m[13], m[14], s_giWM ? "drawn with it (its own kind)" : "NOT ASKED (drawn by the game after it)"); }
static void gi_draw(const float* m0, int G, int obj, bool withMag, const char* st) { OwnLodEnd1321 le1373_;   /* MPVR_OWN_LOD_DEV1321 */
    if (!gi_ready()) return; float m[16]; memcpy(m, m0, 64); gi_fix(m); const bool hv = G == 0 || G == 1; s_giWM = withMag; gi_log(st, G, obj, m);
    glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); sld_set(0, m, nullptr); rem_fin_off(); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f);
    own_bind1323(s_giVao); glBindTexture(GL_TEXTURE_2D, ::g_giTex1373);
    gi_part(0, m);
    float so[16]; memcpy(so, m, 64); float off = 0.f; { const bool b0 = ::g_uzGi; ::g_uzGi = true; if ((obj >= 0 || hv) && ::magsys_slide_m(G, obj >= 0 ? obj : -10 - G, m, so)) off = (so[12] - m[12]) * m[8] + (so[13] - m[13]) * m[9] + (so[14] - m[14]) * m[10]; ::g_uzGi = b0; }   /* the Uzi's slide (racked, held open) with its own travel */
    if (hv && true) { const float tk = (float)(now_s() - s_giShotT[G]); if (tk >= 0.f && tk < 0.09f) { const float sm = ::g_giSlideMax > 0.005f ? ::g_giSlideMax : 0.040f, k = sm * sinf(3.14159f * tk / 0.09f); if (k > off) { for (int q = 0; q < 3; q++) so[12 + q] = m[12 + q] + m[8 + q] * k; off = k; } } }   /* the recoil: the slide back and forward at a shot */
    gi_part(1, so);
    { float pl = 0.f; if (hv) { HostInput in; host_get_input(&in); pl = fmaxf(0.f, fminf(1.f, in.axes[G ? 5 : 4])); } float mt[16]; wd_rx(m, -13.f * pl, s_giTrig[0], s_giTrig[1], mt); gi_part(3, mt); }   /* the trigger with the hand's trigger (13 deg back) */
    rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
    if (hv) own_mr1411(5, m);   /* MPVR_OWN_MR_DEV1411 */   /* the finger wrap fits the drawn game Ingram */
    if (withMag) { const bool b0 = ::g_uzGi; ::g_uzGi = ::g_giMagN1373 > 0; ::magsys_draw_mv(5, m, G, obj); ::g_uzGi = b0; }   /* its magazine always as its own (the Uzi's magsys reads its places) */
    own_bind1323(s_giVao); }
static void gi_muz_init(float* o) {   /* the 9th muzzle row: from its own muzzle (the model) over the game model's muzzle, once */
    const float* gm = fire::muzzle(7); if (!gm || !gi_ready()) { memcpy(o, g_repMuz[5], 12); return; }
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = -1; s_calOverride = g_giCal; rem_cal(C, 5); s_calOverride = nullptr; s_calHand = sh; } gi_fix(C);
    float w[3]; for (int k = 0; k < 3; k++) w[k] = C[k] * s_giMuzP[0] + C[4 + k] * s_giMuzP[1] + C[8 + k] * s_giMuzP[2] + C[12 + k];
    o[0] = (w[0] - gm[0]) * 100.f; o[1] = (w[1] - gm[1]) * 100.f; o[2] = -(w[2] - gm[2]) * 100.f; LOG("MPVR_GAME_INGRAM_DEV1373: its own muzzle row from the model: %.2f %.2f %.2f cm (the Uzi's %.2f %.2f %.2f)", o[0], o[1], o[2], g_repMuz[5][0], g_repMuz[5][1], g_repMuz[5][2]); }
}   /* namespace armory */
bool armory_gi_obj(int i) { return armory::gi_obj(i); }
void armory_gi_shot(int G) { if (G < 0 || G > 1) return; armory::s_giShotT[G] = now_s(); static double lg; if (now_s() - lg > 1.0) { lg = now_s(); LOG("MPVR_GAME_INGRAM_DEV1373: hand %d: a shot: the slide kicks back", G); } }   /* magsys: a round fired */
bool armory_gi_game_hand(int h) { if (!(g_isInGame && *g_isInGame) || h < 0 || h > 1 || ::holster_hand_var1257(h) != 11) return false; const int k = ::gun_hand_key(h); return (k == 7 || k == 8); }   /* the game Ingram in THIS hand (the game) */
bool armory_gi_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_gi_game_hand(h); return gi_obj(s_held[h]) && !s_front[h]; }
bool armory_gi_mag_obj(int i) { return armory::gimag_obj(i); }
float* armory_gi_cal() { armory::gi_cal(); return armory::g_giCal; }
float* armory_gi_spin() { armory::gi_cal(); return armory::g_giSpin; }
const float* armory_gi_pts(int* n) { *n = (int)(armory::s_giPts.size() / 3); return armory::s_giPts.data(); }
namespace armory {
static bool gi_held_any() { if (g_isInGame && *g_isInGame) return ::armory_gi_game_hand(0) || ::armory_gi_game_hand(1); return gi_obj(s_held[0]) || gi_obj(s_held[1]); }
static void gi_use1373(bool gi) { if (gi && ::g_giMagN1373 <= 0) gi = false; if (gi == ::g_uzGi) return; ::g_uzGi = gi;   /* the Uzi's magsys reads the game Ingram's seat, magazine, keys and grasp while one is drawn or held */
    static double lg; if (now_s() - lg > 3.0) { lg = now_s(); LOG("MPVR_GAME_INGRAM_DEV1373: the Uzi's magazine system now reads %s", gi ? "THE GAME INGRAM (its seat, magazine model, handle key 88; its magazine: finger 99, ITEM GRIP 105, mpvr_magpalm_gi.txt)" : "the Uzi"); } }
}   /* namespace armory */
