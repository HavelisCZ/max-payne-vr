/* MPVR_DBL_DEV1299: the double-barrel shotgun (the user's GLB prop, bored and chambered by dbl_convert.py): an added weapon on the sawed-off
   (holster key 4, rp 3, variant 5). Its own model 1:1 (metres), its own calibration of everything (finger key 73, its shells key 74 / ITEM GRIP 80 /
   shellpalm slot 4, mpvr_dbl_cal.txt, the 5th muzzle row), the sawed-off's break logic (magsys saw_tick) with its own hinge, chambers and angle.
   Log MPVR_DBL_DEV1299. Included in armory.h after mpvr_revolver.h.
   MPVR_DBL_HAMMER_DEV1300: its hammer is its own part (dbl_parts.txt: hammer = pivot y z + the cocked angle): cocked when the gun is loaded,
   a shot drops it (a spark at its nose), it cocks itself again while a live chamber is left; breaking the gun open cocks it. */
void armory_dbl_event(int G, int ev, int live);
bool armory_dbl_game_hand(int h); bool armory_dbl_hand(int h);
float g_dblHinge[2] = {-0.03374f, -0.07978f}, g_dblCh[2][3] = {{0.01629f, 0.01500f, -0.09024f}, {-0.01629f, 0.01500f, -0.09024f}}, g_dblMuzP[3] = {0.f, 0.015f, -0.23029f}, g_dblOpen = 0.663f, g_dblHam[3] = {-0.00512f, -0.01541f, -0.400f}, g_dblSpark[3] = {-0.0189f, 0.02472f, -0.02093f};   /* from dbl_parts.txt */
namespace armory {
static GLuint s_dbVao, s_dbVbo, s_dbTex; static int s_dbN, s_dbTry, s_dbPart[4];   /* DEV1300: + the hammer */ static float s_dbHamT = 1.f; static double s_dbCockT0 = -10.0, s_dbFireT = -10.0, s_dbRecockAt = -1.0; static int s_dbFireG = -1; static std::vector<float> s_dbPts;
static bool dbl_ready() { if (s_dbN > 0) return true; if (s_dbTry > 2) return false; s_dbTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/dbl_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[300]; while (fgets(ln, sizeof ln, f)) { int k; float a, b, c;
            if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d %d", s_dbPart, s_dbPart + 1, s_dbPart + 2, s_dbPart + 3) == 4;
            else if (sscanf(ln, "hinge %f %f", &a, &b) == 2) { g_dblHinge[0] = a; g_dblHinge[1] = b; }
            else if (sscanf(ln, "chamber %d %f %f %f", &k, &a, &b, &c) == 4 && k >= 0 && k < 2) { g_dblCh[k][0] = a; g_dblCh[k][1] = b; g_dblCh[k][2] = c; }
            else if (sscanf(ln, "muzzle %d %f %f %f", &k, &a, &b, &c) == 4 && k == 0) { g_dblMuzP[1] = b; g_dblMuzP[2] = c; }
            else if (sscanf(ln, "hammer %f %f %f", &a, &b, &c) == 3) { g_dblHam[0] = a; g_dblHam[1] = b; g_dblHam[2] = c; }
            else if (sscanf(ln, "spark %f %f %f", &a, &b, &c) == 3) { g_dblSpark[0] = a; g_dblSpark[1] = b; g_dblSpark[2] = c; }
            else if (sscanf(ln, "open %f", &a) == 1 && a > 0.2f && a < 1.2f) g_dblOpen = a; } fclose(f); }
    if (!okp) { LOG("MPVR_DBL_DEV1299: %s missing", p); return false; }
    snprintf(p, sizeof p, "%s/ragnarock/dbl_2048.mphair", g_root); FILE* f = fopen(p, "rb"); if (!f) { snprintf(p, sizeof p, "%s/ragnarock/dbl_1024.mphair", g_root); f = fopen(p, "rb"); }
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 400000 || !h[1] || h[1] > 900000 || h[2] > 4096 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_DBL_DEV1299: %s missing or bad", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_DBL_DEV1299: %s short", p); return false; }
    if (s_dbPart[0] + s_dbPart[1] + s_dbPart[2] + s_dbPart[3] != (int)h[1]) { LOG("MPVR_DBL_DEV1299: the parts do not match the model (%d %d %d %d vs %u)", s_dbPart[0], s_dbPart[1], s_dbPart[2], s_dbPart[3], h[1]); return false; }
    for (uint32_t i = 0; i < h[1]; i++) if (idx[i] >= h[0]) { LOG("MPVR_DBL_DEV1299: a bad index"); return false; }
    s_dbPts.clear(); { std::vector<uint8_t> seen(h[0], 0); for (int i = 0; i < s_dbPart[0] + s_dbPart[1]; i++) seen[idx[i]] = 1; int n = 0; for (uint32_t i = 0; i < h[0]; i++) if (seen[i] && (n++ % 4) == 0) s_dbPts.insert(s_dbPts.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 3); }   /* the finger wrap: the body and the barrels (every 4th point) */
    std::vector<float> v; v.reserve((size_t)h[1] * 11); for (uint32_t i = 0; i < h[1]; i++) { const float* s = &iv[(size_t)idx[i] * 8]; v.insert(v.end(), s, s + 8); v.push_back(0.f); v.push_back(0.f); v.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    glGenVertexArrays(1, &s_dbVao); glGenBuffers(1, &s_dbVbo); glGenTextures(1, &s_dbTex); own_bind1323(s_dbVao); glBindBuffer(GL_ARRAY_BUFFER, s_dbVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32);
    glBindTexture(GL_TEXTURE_2D, s_dbTex); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data()); glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, pTex); own_bind1323(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); s_dbN = (int)h[1];
    LOG("MPVR_DBL_DEV1299: the double-barrel loaded (%s, texture %ux%u): body %d, barrels %d, shell %d triangles; hinge %.4f %.4f, chambers x %.4f / %.4f z %.4f, muzzle z %.4f, open %.3f rad; MPVR_DBL_HAMMER_DEV1300: hammer %d triangles (MPVR_DBL_MODEL_DEV1302: the classic grip, gunmetal), pivot %.4f %.4f, cocked %.2f rad", p, h[2], h[3], s_dbPart[0] / 3, s_dbPart[1] / 3, s_dbPart[2] / 3, g_dblHinge[0], g_dblHinge[1], g_dblCh[0][0], g_dblCh[1][0], g_dblCh[0][2], g_dblMuzP[2], g_dblOpen, s_dbPart[3] / 3, g_dblHam[0], g_dblHam[1], g_dblHam[2]); return true; }
static void dbl_norm(float* m) { for (int c = 0; c < 3; c++) { const float L = sqrtf(m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]); if (L > 1e-6f) for (int k = 0; k < 3; k++) m[c * 4 + k] /= L; } }   /* 1:1, the model is in metres */
static void dbl_log(const char* st, int G, int obj, const float* m) { static const char* last[8]; static double t[8]; int k = 0; for (; k < 8; k++) if (last[k] == st || !last[k]) break; if (k == 8) k = 0; last[k] = st; if (now_s() - t[k] < 3.0) return; t[k] = now_s();
    LOG("MPVR_DBL_DEV1299: drawn as THE DOUBLE-BARREL (own model): %s, hand %d, obj %d (id %d), at %.2f %.2f %.2f", st, G, obj, obj >= 0 && obj < (int)s_obj.size() ? s_obj[obj].id : -1, m[12], m[13], m[14]); }
static void dbl_draw(const float* m0, int G, int obj, bool withMag, const char* st) { OwnLodEnd1321 le1321_;   /* MPVR_OWN_LOD_DEV1321 */   /* the body, then the barrels turned on the hinge (the sawed-off's break, magsys_slide_m), the shells in the chambers (magsys_draw_mv) */
    if (!dbl_ready()) return; float m[16]; memcpy(m, m0, 64); dbl_norm(m); dbl_log(st, G, obj, m);
    rem_fin_off(); glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); own_bind1323(s_dbVao); glBindTexture(GL_TEXTURE_2D, s_dbTex);
    glUniformMatrix4fv(u_m, 1, GL_FALSE, m); own_draw1321(GL_TRIANGLES, 0, s_dbPart[0]);
    float mb[16]; const bool brk = (G >= 0 && G < 2) || obj >= 0 ? ::magsys_slide_m(G, obj >= 0 ? obj : -10 - G, m, mb) : false; glUniformMatrix4fv(u_m, 1, GL_FALSE, brk ? mb : m); own_draw1321(GL_TRIANGLES, s_dbPart[0], s_dbPart[1]); glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
    if (G == 0 || G == 1) own_mr1411(3, m);   /* MPVR_OWN_MR_DEV1411 */   /* the finger wrap fits the drawn double-barrel */
    {   /* MPVR_DBL_HAMMER_DEV1300: the hammer: 1 = cocked; a shot drops it at once, cocking takes 0.15 s */
        const double tn = now_s(); if (s_dbRecockAt > 0.0 && tn >= s_dbRecockAt) { s_dbHamT = 1.f; s_dbCockT0 = s_dbRecockAt; s_dbRecockAt = -1.0; LOG("MPVR_DBL_HAMMER_DEV1300: cocked itself again (a live chamber left)"); }
        const float k = s_dbHamT > 0.5f ? (float)fmin(1.0, fmax(0.0, (tn - s_dbCockT0) / 0.15)) : (float)fmax(0.0, 1.0 - (tn - s_dbFireT) / 0.03);
        const float a = k * g_dblHam[2], c = cosf(a), sn = sinf(a), py = g_dblHam[0], pz = g_dblHam[1]; const float R[16] = {1, 0, 0, 0, 0, c, -sn, 0, 0, sn, c, 0, 0, py - (c * py + sn * pz), pz - (-sn * py + c * pz), 1};
        float mh[16]; m_mul(m, R, mh); glUniformMatrix4fv(u_m, 1, GL_FALSE, mh); own_draw1321(GL_TRIANGLES, s_dbPart[0] + s_dbPart[1] + s_dbPart[2], s_dbPart[3]); glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
        const double ts = tn - s_dbFireT; if (ts >= 0.0 && ts < 0.09 && (G == s_dbFireG || G < 0) && s_vaoF) {   /* the spark at the hammer's nose: small hot stars, flying up and out */
            float sp[3]; for (int q = 0; q < 3; q++) sp[q] = m[q] * g_dblSpark[0] + m[4 + q] * g_dblSpark[1] + m[8 + q] * g_dblSpark[2] + m[12 + q]; const int pst = ::wcal::s_flStyle; ::wcal::s_flStyle = 0;
            for (int j = 0; j < 4; j++) { const float f = (float)ts * (0.20f + 0.08f * j), ox = (j == 1 ? -0.6f : j == 2 ? 0.5f : j == 3 ? -0.2f : 0.1f) * f, oz = (j == 3 ? -0.5f : 0.3f) * f; float cj[3]; for (int q = 0; q < 3; q++) cj[q] = sp[q] + m[q] * ox + m[4 + q] * f + m[8 + q] * oz;
                ::wcal::flash_at(cj, m, m + 4, (j == 0 ? 0.007f : 0.0035f) * (float)(1.0 - ts / 0.09), s_dbFireT + j * 0.37); }
            ::wcal::s_flStyle = pst; glUniform1i(u_mode, 0); glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniformMatrix4fv(u_m, 1, GL_FALSE, m); own_bind1323(s_dbVao); glBindTexture(GL_TEXTURE_2D, s_dbTex); } }
    if (withMag) ::magsys_draw_mv(3, m, G, obj); own_bind1323(s_dbVao); }
static void dbl_shell_draw(const float* M) {   /* one of its own 12 ga shells (the shell12 frame: the centre at the origin, the brass head to -Z) */
    if (!dbl_ready()) return; rem_fin_off(); glUniform1i(u_mode, 0); own_bind1323(s_dbVao); glBindTexture(GL_TEXTURE_2D, s_dbTex); glUniformMatrix4fv(u_m, 1, GL_FALSE, M);
    own_draw1321(GL_TRIANGLES, s_dbPart[0] + s_dbPart[1], s_dbPart[2]); }
static void dbl_muz_init(float* o) {   /* the 5th muzzle row: from its own muzzle (the model) over the game model's muzzle, once */
    const float* gm = fire::muzzle(4); if (!gm || !dbl_ready()) { memcpy(o, g_repMuz[3], 12); return; }
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = -1; s_calOverride = dbl_cal(); rem_cal(C, 3); s_calOverride = nullptr; s_calHand = sh; } dbl_norm(C);   /* MPVR_DBL_SPIN_DEV1304: not spun */
    float w[3]; for (int k = 0; k < 3; k++) w[k] = C[k] * g_dblMuzP[0] + C[4 + k] * g_dblMuzP[1] + C[8 + k] * g_dblMuzP[2] + C[12 + k];
    o[0] = (w[0] - gm[0]) * 100.f; o[1] = (w[1] - gm[1]) * 100.f; o[2] = -(w[2] - gm[2]) * 100.f; LOG("MPVR_DBL_DEV1299: its own muzzle row from the model: %.2f %.2f %.2f cm (the sawed-off's %.2f %.2f %.2f)", o[0], o[1], o[2], g_repMuz[3][0], g_repMuz[3][1], g_repMuz[3][2]); }
}   /* namespace armory */
void armory_dbl_event(int G, int ev, int live) { using namespace armory; const double tn = now_s();   /* MPVR_DBL_HAMMER_DEV1300: 1 a shot, 2 broken open, 3 shut */
    if (ev == 1) { s_dbHamT = 0.f; s_dbFireT = tn; s_dbFireG = G; s_dbRecockAt = -1.0; }   /* MPVR_DBL_HAMMER_DEV1303: down after the shot, it stays down */
    else if (ev == 3 && live > 0 && s_dbHamT < 0.5f) { s_dbHamT = 1.f; s_dbCockT0 = tn; s_dbRecockAt = -1.0; }   /* cocked when it is shut loaded */
    else s_dbRecockAt = -1.0;
    LOG("MPVR_DBL_HAMMER_DEV1300: hand %d: %s (live chambers %d): the hammer %s", G, ev == 1 ? "a shot, the hammer falls, the spark" : ev == 2 ? "broken open" : "shut", live, s_dbHamT > 0.5f ? "cocked" : live > 0 ? "down (MPVR_DBL_HAMMER_DEV1303: cocks when shut loaded)" : "down (empty)"); }
bool armory_dbl_obj(int i) { return armory::dbl_obj(i); }
bool armory_dbl_game_hand(int h) { return g_isInGame && *g_isInGame && h >= 0 && h < 2 && ::holster_hand_var1257(h) == 5 && ::gun_hand_key(h) == 4; }   /* the double-barrel in THIS hand (the game) */
bool armory_dbl_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_dbl_game_hand(h); return dbl_obj(s_held[h]) && !s_front[h]; }
float* armory_dbl_cal() { armory::dbl_cal(); return armory::g_dblCal; }
float* armory_dbl_spin() { armory::dbl_cal(); return armory::g_dblSpin; }   /* MPVR_DBL_SPIN_DEV1304: its own spin pivot */
void armory_dbl_shell_draw(const float* M) { armory::dbl_shell_draw(M); }
const float* armory_dbl_pts(int* n) { *n = (int)(armory::s_dbPts.size() / 3); return armory::s_dbPts.data(); }

int armory_case_var1303(int k) { using namespace armory; if (!s_caseGameOn) return -1;   /* MPVR_DBL_CASE_VAR_DEV1303: the variant the case holds under key k (-1 none) */
    for (const CaseW& e : s_caseWp) { const int j = case_obj_of(e.id); if (j >= 0 && case_key_of(j) == k && (obj_var1257(j) == 5 || obj_var1257(j) == 6 || obj_var1257(j) == 7 || obj_var1257(j) == 8 || obj_var1257(j) == 9 || obj_var1257(j) == 10 || obj_var1257(j) == 11 || obj_var1257(j) == 12 || obj_var1257(j) == 13 || obj_var1257(j) == 14 || obj_var1257(j) == 15 || obj_var1257(j) == 16 || obj_var1257(j) == 17 || obj_var1257(j) == 18)) return obj_var1257(j);   /* MPVR_GAME_PUMP_DEV1374 */   /* MPVR_GAME_INGRAM_DEV1373 */   /* MPVR_GAME_DEAGLE_DEV1372 */   /* MPVR_GAME_BERETTA_DEV1371 */   /* MPVR_MOSIN_DEV1346: + the Mosin (key 10) */   /* MPVR_WILDEY_DEV1324: + the Wildey (key 3) */ } return -1; }   /* MPVR_STRIKER_DEV1311: + the drum shotgun (key 6) */   /* DEV1308: only the double-barrel (every variant has a key now) */
