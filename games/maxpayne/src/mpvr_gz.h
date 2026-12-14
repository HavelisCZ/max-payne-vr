/* MPVR_GAME_SAWED_DEV1374: the game's own sawed-off (x_data.ras: sawedshotgun_lod0.kf2, patch/gamewpn/gw3_convert.py gz): an added weapon on the
   sawed-off (rp 3, variant 15), its own model 1:1 in the HD sawed-off's frame, the game's texture(s), its own moving part (the barrels) drawn by the
   sawed-off's manual reload (magsys_slide_m: the barrels + forend broken open on its own hinge), its own trigger. Its own calibration of everything: mpvr_gz_cal.txt + mpvr_gz_spin.txt,
   finger key 94, muzzle row 14, cabinet pose 29. Its own hinge and chambers (g_gzHinge / g_gzCh: the shells into its own bores). Log MPVR_GAME_SAWED_DEV1374. */
namespace armory {
static GLuint s_gzVao, s_gzVbo, s_gzTex; static int s_gzN, s_gzTry, s_gzPart[3]; static std::vector<float> s_gzPts;
static float s_gzMuzP[3] = {0.f, 0.02f, -0.4f}, s_gzTrig[2] = {-0.03f, -0.1f};   /* the muzzle, the trigger's pivot (y z) */
static const float kGzAnchor[3] = {0.f, -0.030f, 0.030f};   /* the grip: drawn 1:1 about it */
static bool gz_ready() { if (s_gzN > 0) return true; if (s_gzTry > 2) return false; s_gzTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/gz_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[300]; while (fgets(ln, sizeof ln, f)) { float a, b, c;
            if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d", s_gzPart, s_gzPart + 1, s_gzPart + 2) == 3;
            else if (sscanf(ln, "muzzle %f %f %f", &a, &b, &c) == 3) { s_gzMuzP[0] = a; s_gzMuzP[1] = b; s_gzMuzP[2] = c; }
            else if (sscanf(ln, "trigger %f %f", &a, &b) == 2) { s_gzTrig[0] = a; s_gzTrig[1] = b; }
            else if (sscanf(ln, "hinge %f %f", &a, &b) == 2) { ::g_gzHinge[0] = a; ::g_gzHinge[1] = b; }
            else if (sscanf(ln, "ch0 %f %f %f", &a, &b, &c) == 3) { ::g_gzCh[0][0] = a; ::g_gzCh[0][1] = b; ::g_gzCh[0][2] = c; }
            else if (sscanf(ln, "ch1 %f %f %f", &a, &b, &c) == 3) { ::g_gzCh[1][0] = a; ::g_gzCh[1][1] = b; ::g_gzCh[1][2] = c; } } fclose(f); }
    if (!okp) { LOG("MPVR_GAME_SAWED_DEV1374: %s missing", p); return false; }
    gw_file1464("gz", p, sizeof p);   /* MPVR_GW_FROM_GAME_DEV1464 */ FILE* f = fopen(p, "rb");
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 200000 || !h[1] || h[1] > 200000 || h[2] < 64 || h[2] > 4096 || h[3] < 64 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_GAME_SAWED_DEV1374: %s missing or bad", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_GAME_SAWED_DEV1374: %s short", p); return false; }
    if (s_gzPart[0] + s_gzPart[1] + s_gzPart[2] != (int)h[1] || s_gzPart[0] <= 0) { LOG("MPVR_GAME_SAWED_DEV1374: the parts do not match the model (%d %d %d vs %u)", s_gzPart[0], s_gzPart[1], s_gzPart[2], h[1]); return false; }
    for (uint32_t i = 0; i < h[1]; i++) if (idx[i] >= h[0]) { LOG("MPVR_GAME_SAWED_DEV1374: a bad index"); return false; }
    s_gzPts.clear(); { std::vector<uint8_t> seen(h[0], 0); for (int i = 0; i < s_gzPart[0]; i++) seen[idx[i]] = 1; for (uint32_t i = 0; i < h[0]; i++) if (seen[i]) s_gzPts.insert(s_gzPts.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 3); }   /* the finger wrap: the frame */
    std::vector<float> v; v.reserve((size_t)h[1] * 11);
    for (uint32_t i = 0; i < h[1]; i++) { const float* s = &iv[(size_t)idx[i] * 8]; v.insert(v.end(), s, s + 8); v.push_back(0.f); v.push_back(0.f); v.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    glGenVertexArrays(1, &s_gzVao); glGenBuffers(1, &s_gzVbo); own_bind1323(s_gzVao); glBindBuffer(GL_ARRAY_BUFFER, s_gzVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32);
    GLuint t = 0; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    s_gzTex = t; glBindTexture(GL_TEXTURE_2D, pTex); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); s_gzN = (int)h[1];
    LOG("MPVR_GAME_SAWED_DEV1374: the game sawed-off loaded (%s, MPVR_GAME_TEX_DEV1375 the uv v = the image row, texture %u x %u): frame %d, the barrels %d, trigger %d triangles; muzzle z %.3f, hinge y %.3f z %.3f, chamber %.3f %.3f %.3f",
        p, h[2], h[3], s_gzPart[0] / 3, s_gzPart[1] / 3, s_gzPart[2] / 3, s_gzMuzP[2], ::g_gzHinge[0], ::g_gzHinge[1], ::g_gzCh[0][0], ::g_gzCh[0][1], ::g_gzCh[0][2]); return true; }
static void gz_fix(float* m) {   /* 1:1 (the model is in metres) about the grip: the sawed-off's calibration may scale its own model */
    float a0[3]; for (int k = 0; k < 3; k++) a0[k] = m[k] * kGzAnchor[0] + m[4 + k] * kGzAnchor[1] + m[8 + k] * kGzAnchor[2] + m[12 + k];
    for (int c = 0; c < 3; c++) { const float L = sqrtf(m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]); if (L > 1e-6f) for (int k = 0; k < 3; k++) m[c * 4 + k] /= L; }
    for (int k = 0; k < 3; k++) m[12 + k] = a0[k] - (m[k] * kGzAnchor[0] + m[4 + k] * kGzAnchor[1] + m[8 + k] * kGzAnchor[2]); }
static void gz_part(int p, const float* mm) { if (p < 0 || p > 2 || s_gzPart[p] <= 0) return; int f = 0; for (int i = 0; i < p; i++) f += s_gzPart[i]; glUniformMatrix4fv(u_m, 1, GL_FALSE, mm); glDrawArrays(GL_TRIANGLES, f, s_gzPart[p]); }
static void gz_log(const char* st, int G, int obj, const float* m, bool mv, bool wm) { static const char* last[8]; static double t[8]; int k = 0; for (; k < 8; k++) if (last[k] == st || !last[k]) break; if (k == 8) k = 0; last[k] = st; if (now_s() - t[k] < 3.0) return; t[k] = now_s();
    LOG("MPVR_GAME_SAWED_DEV1374: drawn as THE GAME SAWED (own model): %s, hand %d, obj %d (id %d), at %.2f %.2f %.2f, the barrels %s, the sawed-off's reload parts %s", st, G, obj, obj >= 0 && obj < (int)s_obj.size() ? s_obj[obj].id : -1, m[12], m[13], m[14], mv ? "MOVED" : "home", wm ? "drawn with it" : "by the game after it"); }
static void gz_draw(const float* m0, int G, int obj, bool withMag, const char* st) { OwnLodEnd1321 le1374_;   /* MPVR_OWN_LOD_DEV1321 */
    if (!gz_ready()) return; float m[16]; memcpy(m, m0, 64); gz_fix(m); const bool hv = G == 0 || G == 1;
    glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); sld_set(0, m, nullptr); rem_fin_off(); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f);
    own_bind1323(s_gzVao); glBindTexture(GL_TEXTURE_2D, s_gzTex);
    gz_part(0, m);
    float so[16]; memcpy(so, m, 64); bool mv = false; if (obj >= 0 || hv) mv = ::magsys_slide_m(G, obj >= 0 ? obj : -10 - G, m, so);   /* the sawed-off's reload: the barrels + forend broken open on its own hinge */
    gz_part(1, mv ? so : m); gz_log(st, G, obj, m, mv, withMag);
    { float pl = 0.f; if (hv) { HostInput in; host_get_input(&in); pl = fmaxf(0.f, fminf(1.f, in.axes[G ? 5 : 4])); } float mt[16]; wd_rx(m, -13.f * pl, s_gzTrig[0], s_gzTrig[1], mt); gz_part(2, mt); }   /* the trigger with the hand's trigger */
    rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
    if (hv) own_mr1411(3, m);   /* MPVR_OWN_MR_DEV1411 */   /* the finger wrap fits the drawn game sawed-off */
    if (withMag) ::magsys_draw_mv(3, m, G, obj);   /* the sawed-off's reload parts (shells in the chambers, the handle's place) */
    own_bind1323(s_gzVao); }
static void gz_muz_init(float* o) {   /* its muzzle row: from its own muzzle (the model) over the game model's muzzle, once */
    const float* gm = fire::muzzle(4); if (!gm || !gz_ready()) { memcpy(o, g_repMuz[3], 12); return; }
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = -1; s_calOverride = g_gzCal; rem_cal(C, 3); s_calOverride = nullptr; s_calHand = sh; } gz_fix(C);
    float w[3]; for (int k = 0; k < 3; k++) w[k] = C[k] * s_gzMuzP[0] + C[4 + k] * s_gzMuzP[1] + C[8 + k] * s_gzMuzP[2] + C[12 + k];
    o[0] = (w[0] - gm[0]) * 100.f; o[1] = (w[1] - gm[1]) * 100.f; o[2] = -(w[2] - gm[2]) * 100.f; LOG("MPVR_GAME_SAWED_DEV1374: its own muzzle row from the model: %.2f %.2f %.2f cm (the sawed-off's %.2f %.2f %.2f)", o[0], o[1], o[2], g_repMuz[3][0], g_repMuz[3][1], g_repMuz[3][2]); }
}   /* namespace armory */
bool armory_gz_obj(int i) { return armory::gz_obj(i); }
bool armory_gz_game_hand(int h) { if (!(g_isInGame && *g_isInGame) || h < 0 || h > 1 || ::holster_hand_var1257(h) != 15) return false; const int k = ::gun_hand_key(h); return (k == 4); }   /* the game sawed-off in THIS hand (the game) */
bool armory_gz_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_gz_game_hand(h); return gz_obj(s_held[h]) && !s_front[h]; }
float* armory_gz_cal() { armory::gz_cal(); return armory::g_gzCal; }
float* armory_gz_spin() { armory::gz_cal(); return armory::g_gzSpin; }
const float* armory_gz_pts(int* n) { *n = (int)(armory::s_gzPts.size() / 3); return armory::s_gzPts.data(); }
