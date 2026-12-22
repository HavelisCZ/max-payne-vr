/* MPVR_WILDEY_DEV1324: the Wildey Magnum (the user's GLB prop wildey-magnum-rekvizita-v2, patch_wildey/wd_convert.py): an added weapon on
   the Desert Eagle (holster key 3, type 3, rp 1, variant 7). Its own model 1:1 (metres, the Deagle's frame: x right, y up, -z forward,
   drawn 1:1 about the grip), the texture 1:1 (2048, the metal in the alpha), its own moving parts: the slide (the Deagle's magsys slide:
   racked by the other hand, back at a shot, held open when empty), the hammer (cocked by the slide, falls at the trigger's break,
   double action with the trigger), the trigger (with the hand's trigger). Its own magazine (generated in the grip's well, the model's
   base plate), the shared magnum rounds (the Deagle's magazines and pockets), drawn with its own rounds (kind 6, .45 Win Mag, 7).
   Its own calibration of everything: mpvr_wd_cal.txt + mpvr_wd_spin.txt, finger key 76 (the weapon), 77 (its magazine), 78 (its slide),
   ITEM GRIP 83 (its magazine), the magazine grasp mpvr_magpalm_wd.txt, the 7th muzzle row, the cabinet pose 21. Log MPVR_WILDEY_DEV1324.
   Included in armory.h after mpvr_stk.h. */
namespace armory {
static GLuint s_wdVao, s_wdVbo, s_wdMagVbo; static int s_wdN, s_wdTry, s_wdPart[5]; static std::vector<float> s_wdPts;
static float s_wdTrig[2] = {-0.0144f, -0.0413f}, s_wdHam[2] = {0.0076f, 0.0222f}, s_wdMuzP[3] = {0.f, 0.0188f, -0.2643f};   /* the pivots (y z), the muzzle (from wd_parts.txt) */
static const float kWdAnchor[3] = {0.f, -0.080f, 0.0152f};   /* the grip's middle = the Deagle's: drawn 1:1 about it */
static const float kWdFin = 9.f, kWdHamDown = -28.f;   /* the metal: the texture's own colours; the hammer: the model is cocked, down = 28 deg forward */
static bool s_wdWM1328; static int s_wdFolN; static float s_wdFolY;   /* MPVR_WD_FILL_DEV1327: the follower = the magazine's last s_wdFolN vertices, its top y */
static GLuint s_wdLVao1333, s_wdLVbo1333, s_wdNrm1333; static int s_wdLPart1333[4], s_wdLTry1333; static bool s_wdLite1333;   /* MPVR_WD_LITE_DEV1333 */
static float s_wdHamA[2] = {kWdHamDown, kWdHamDown}, s_wdPlP[2]; static bool s_wdCock[2]; static double s_wdHamT[2], s_wdShotT[2] = {-10.0, -10.0};   /* + the last shot (magsys: the slide kicks back 0.1 s, the hammer cocked again) */
static bool wd_ready() { if (s_wdN > 0) return true; if (s_wdTry > 2) return false; s_wdTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/wd_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[300]; while (fgets(ln, sizeof ln, f)) { float a, b, c, d;
            if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d %d %d", s_wdPart, s_wdPart + 1, s_wdPart + 2, s_wdPart + 3, s_wdPart + 4) == 5;
            else if (sscanf(ln, "seat %f %f %f", &a, &b, &c) == 3) { ::g_wdSeat[0] = a; ::g_wdSeat[1] = b; ::g_wdSeat[2] = c; }
            else if (sscanf(ln, "axis %f %f %f", &a, &b, &c) == 3) { ::g_wdAx[0] = a; ::g_wdAx[1] = b; ::g_wdAx[2] = c; }
            else if (sscanf(ln, "travel %f", &a) == 1) ::g_wdL = a;
            else if (sscanf(ln, "slide %f %f %f %f", &a, &b, &c, &d) == 4) { ::g_wdSlideP[0] = a; ::g_wdSlideP[1] = b; ::g_wdSlideP[2] = c; ::g_wdSlideMax = d; }
            else if (sscanf(ln, "trigger %f %f", &a, &b) == 2) { s_wdTrig[0] = a; s_wdTrig[1] = b; }
            else if (sscanf(ln, "hammer %f %f", &a, &b) == 2) { s_wdHam[0] = a; s_wdHam[1] = b; }
            else if (sscanf(ln, "muzzle %f %f %f", &a, &b, &c) == 3) { s_wdMuzP[0] = a; s_wdMuzP[1] = b; s_wdMuzP[2] = c; }
            else if (!strncmp(ln, "follower ", 9)) { int fn = 0; float fy = 0.f; if (sscanf(ln + 9, "%d %f", &fn, &fy) == 2) { s_wdFolN = fn; s_wdFolY = fy; } }
            else if (sscanf(ln, "port %f %f %f", &a, &b, &c) == 3) { ::g_wdPort[0] = a; ::g_wdPort[1] = b; ::g_wdPort[2] = c; } } fclose(f); }
    if (!okp) { LOG("MPVR_WILDEY_DEV1324: %s missing", p); return false; }
    snprintf(p, sizeof p, "%s/ragnarock/wd_2048.mphair", g_root); FILE* f = fopen(p, "rb");
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 1200000 || !h[1] || h[1] > 1500000 || h[2] < 64 || h[2] > 4096 || h[3] < 64 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_WILDEY_DEV1324: %s missing or bad", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_WILDEY_DEV1324: %s short", p); return false; }
    const int g4 = s_wdPart[0] + s_wdPart[1] + s_wdPart[2] + s_wdPart[3]; if (g4 + s_wdPart[4] != (int)h[1] || s_wdPart[0] <= 0 || s_wdPart[1] <= 0 || s_wdPart[4] <= 0) { LOG("MPVR_WILDEY_DEV1324: the parts do not match the model (%d %d %d %d %d vs %u)", s_wdPart[0], s_wdPart[1], s_wdPart[2], s_wdPart[3], s_wdPart[4], h[1]); return false; }
    for (uint32_t i = 0; i < h[1]; i++) if (idx[i] >= h[0]) { LOG("MPVR_WILDEY_DEV1324: a bad index"); return false; }
    s_wdPts.clear(); { std::vector<uint8_t> seen(h[0], 0); for (int i = 0; i < s_wdPart[0]; i++) seen[idx[i]] = 1; int n = 0; for (uint32_t i = 0; i < h[0]; i++) if (seen[i] && (n++ % 3) == 0) s_wdPts.insert(s_wdPts.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 3); }   /* the finger wrap: the frame */
    std::vector<float> v, mA; v.reserve((size_t)g4 * 11); mA.reserve((size_t)s_wdPart[4] * 11);
    for (uint32_t i = 0; i < h[1]; i++) { const float* s = &iv[(size_t)idx[i] * 8]; std::vector<float>& o = (int)i < g4 ? v : mA; o.insert(o.end(), s, s + 8); o.push_back(0.f); o.push_back(0.f); o.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    mag_stack1158(mA, tex, h[2], h[3], 6);   /* its own .45 Win Mag rounds in its own magazine (the brass texels into the texture's corner, before the upload) */
    auto attrs = []() { glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32); };
    glGenVertexArrays(1, &s_wdVao); glGenBuffers(1, &s_wdVbo); own_bind1323(s_wdVao); glBindBuffer(GL_ARRAY_BUFFER, s_wdVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW); attrs();
    glGenVertexArrays(1, &::g_wdMagVao1324); glGenBuffers(1, &s_wdMagVbo); glBindVertexArray(::g_wdMagVao1324); glBindBuffer(GL_ARRAY_BUFFER, s_wdMagVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(mA.size() * 4), mA.data(), GL_STATIC_DRAW); attrs();
    obb1309_set(::g_wdMagBB1324, mA, ::g_wdAx); mag_geo1312(2, mA, ::g_wdSeat, ::g_wdAx);   /* MPVR_MAG_GEO_1312 */   /* MPVR_JOLT_OBB_1309 */ { float* B = ::g_wdMagBB1324; for (int k = 0; k < 3; k++) { B[k] = 1e9f; B[3 + k] = -1e9f; } for (size_t i = 0; i + 11 <= mA.size(); i += 11) for (int k = 0; k < 3; k++) { B[k] = fminf(B[k], mA[i + k]); B[3 + k] = fmaxf(B[3 + k], mA[i + k]); } }
    GLuint t = 0; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    ::g_wdTex1324 = t; glBindTexture(GL_TEXTURE_2D, pTex); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); ::g_wdMagN1324 = (int)(mA.size() / 11); s_wdN = g4;
    LOG("MPVR_WILDEY_DEV1324: MPVR_WILDEY_SIZE_DEV1325 MPVR_WD_HIRES_DEV1326 MPVR_WD_FILL_DEV1327 real size, 200 k, filled inside, PBR finish 9: the Wildey loaded (%s, texture %u x %u): frame %d, slide %d, hammer %d, trigger %d, magazine %d triangles (%d rounds fit); seat %.4f %.4f %.4f, axis %.3f %.3f %.3f, travel %.3f, slide max %.3f, muzzle z %.3f",
        p, h[2], h[3], s_wdPart[0] / 3, s_wdPart[1] / 3, s_wdPart[2] / 3, s_wdPart[3] / 3, s_wdPart[4] / 3, s_rkCap[6], ::g_wdSeat[0], ::g_wdSeat[1], ::g_wdSeat[2], ::g_wdAx[0], ::g_wdAx[1], ::g_wdAx[2], ::g_wdL, ::g_wdSlideMax, s_wdMuzP[2]); return true; }
static void wd_mag_draw(const float* M, int n) {   /* MPVR_WD_FILL_DEV1327: the magazine, its rounds (the top n), the follower under the last one */
    const int N = ::g_wdMagN1324, F = s_wdFolN > 0 && s_wdFolN % 3 == 0 && s_wdFolN < N ? s_wdFolN : 0; if (N <= 0) return;
    glBindVertexArray(::g_wdMagVao1324); glBindTexture(GL_TEXTURE_2D, ::g_wdTex1324); glUniformMatrix4fv(u_m, 1, GL_FALSE, M); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f); glDrawArrays(GL_TRIANGLES, 0, N - F); rem_fin_off();   /* MPVR_WD_LITE_DEV1333: full again (10.332 back) */
    rounds1158(6, n); if (F <= 0) return;
    const int cap = s_rkCap[6], k = n < 0 ? cap : std::min(n, cap); float yt = s_wdFolY;
    if (cap > 0) yt = k > 0 ? s_rkY0_1327[6] - (k - 1) * s_rkSt_1327[6] - s_rkR_1327[6] - 0.0003f : s_rkY0_1327[6] + s_rkR_1327[6] - 0.0010f;
    const float ay = -::g_wdAx[1], az = -::g_wdAx[2], t = ay > 0.1f ? fmaxf(0.f, yt - s_wdFolY) / ay : 0.f; const float T[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, ay * t, az * t, 1}; float MT[16]; m_mul(M, T, MT);
    glBindVertexArray(::g_wdMagVao1324); glBindTexture(GL_TEXTURE_2D, ::g_wdTex1324); glUniformMatrix4fv(u_m, 1, GL_FALSE, MT); if (u_fin >= 0) glUniform4f(u_fin, 9.f, 0.f, 0.f, 1.f); glDrawArrays(GL_TRIANGLES, N - F, F); rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, M);
    static int lk = -99; static double lt1332; if (k != lk && now_s() - lt1332 > 2.0) { lk = k; lt1332 = now_s(); LOG("MPVR_WD_FILL_DEV1327 MPVR_WD_MAG_HOLSTER_DEV1327: the Wildey magazine with %d rounds: the follower %.1f mm up", k, t * 1000.f); } }
static void wd_fix(float* m) {   /* 1:1 (the model is in metres) about the grip: the Deagle's calibration may scale its own model */
    float a0[3]; for (int k = 0; k < 3; k++) a0[k] = m[k] * kWdAnchor[0] + m[4 + k] * kWdAnchor[1] + m[8 + k] * kWdAnchor[2] + m[12 + k];
    for (int c = 0; c < 3; c++) { const float L = sqrtf(m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]); if (L > 1e-6f) for (int k = 0; k < 3; k++) m[c * 4 + k] /= L; }
    for (int k = 0; k < 3; k++) m[12 + k] = a0[k] - (m[k] * kWdAnchor[0] + m[4 + k] * kWdAnchor[1] + m[8 + k] * kWdAnchor[2]); }
static bool wd_low_ready1333() { if (s_wdLVao1333) return true; if (s_wdLTry1333 > 0) return false; s_wdLTry1333++;   /* MPVR_WD_LITE_DEV1333: the light copy + the baked normal map, once */
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/wd_low.bin", g_root); FILE* f = fopen(p, "rb"); char mg[8]; uint32_t h[6];
    if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPWDLOW1", 8) || fread(h, 4, 6, f) != 6 || h[4] < 64 || h[4] > 4096 || h[5] < 64 || h[5] > 4096) { if (f) fclose(f); LOG("MPVR_WD_LITE_DEV1333: %s missing or bad: the full model lying", p); return false; }
    size_t nv = 0; for (int k = 0; k < 4; k++) { if (h[k] % 3 || h[k] > 600000) { fclose(f); LOG("MPVR_WD_LITE_DEV1333: bad part counts"); return false; } nv += h[k]; }
    std::vector<float> iv(nv * 8); std::vector<uint8_t> tex((size_t)h[4] * h[5] * 4); const bool ok = fread(iv.data(), 32, nv, f) == nv && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_WD_LITE_DEV1333: %s short", p); return false; }
    std::vector<float> v; v.reserve(nv * 11); for (size_t i = 0; i < nv; i++) { v.insert(v.end(), &iv[i * 8], &iv[i * 8] + 8); v.push_back(0.f); v.push_back(0.f); v.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    glGenVertexArrays(1, &s_wdLVao1333); glGenBuffers(1, &s_wdLVbo1333); glBindVertexArray(s_wdLVao1333); glBindBuffer(GL_ARRAY_BUFFER, s_wdLVbo1333); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32);
    glGenTextures(1, &s_wdNrm1333); glBindTexture(GL_TEXTURE_2D, s_wdNrm1333); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[4], h[5], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data()); glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, pTex); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); for (int k = 0; k < 4; k++) s_wdLPart1333[k] = (int)h[k];
    LOG("MPVR_WD_LITE_DEV1333: the light Wildey loaded: %d triangles (the full %d), the baked normal map %u x %u", (int)(nv / 3), s_wdN / 3, h[4], h[5]); return true; }
static void wd_part(int p, const float* mm) { if (p < 0 || p > 3 || s_wdPart[p] <= 0) return; if (s_wdLite1333 && s_wdLPart1333[p] > 0) { int f = 0; for (int i = 0; i < p; i++) f += s_wdLPart1333[i]; glUniformMatrix4fv(u_m, 1, GL_FALSE, mm); glDrawArrays(GL_TRIANGLES, f, s_wdLPart1333[p]); return; } int f = 0; for (int i = 0; i < p; i++) f += s_wdPart[i]; glUniformMatrix4fv(u_m, 1, GL_FALSE, mm); own_draw1321(GL_TRIANGLES, f, s_wdPart[p]); }
static void wd_rx(const float* m, float deg, float py, float pz, float* o) { const float a = deg * 0.0174533f, c = cosf(a), s = sinf(a); const float R[16] = {1, 0, 0, 0, 0, c, s, 0, 0, -s, c, 0, 0, py - (c * py - s * pz), pz - (s * py + c * pz), 1}; m_mul(m, R, o); }   /* about the x axis through (py, pz) */
static void wd_log(const char* st, int G, int obj, const float* m) { static const char* last[8]; static double t[8]; int k = 0; for (; k < 8; k++) if (last[k] == st || !last[k]) break; if (k == 8) k = 0; last[k] = st; if (now_s() - t[k] < 3.0) return; t[k] = now_s();
    LOG("MPVR_WILDEY_DEV1324 MPVR_WD_MAG_STATE_DEV1328: drawn as THE WILDEY (own model): %s, hand %d, obj %d (id %d), at %.2f %.2f %.2f, hammer %.0f deg, its magazine %s", st, G, obj, obj >= 0 && obj < (int)s_obj.size() ? s_obj[obj].id : -1, m[12], m[13], m[14], G == 0 || G == 1 ? s_wdHamA[G] : kWdHamDown, !s_wdWM1328 ? "NOT ASKED (drawn by the game after it)" : obj >= 0 && obj < (int)fire::s_noMag.size() && fire::s_noMag[obj] ? "out (none in the gun)" : "drawn with it"); }
static void wd_draw(const float* m0, int G, int obj, bool withMag, const char* st) { OwnLodEnd1321 le1324_;   /* MPVR_OWN_LOD_DEV1321: lying = its own simplified copy */
    if (!wd_ready()) return; float m[16]; memcpy(m, m0, 64); wd_fix(m); const bool hv = G == 0 || G == 1, game = g_isInGame && *g_isInGame; s_wdWM1328 = withMag; wd_log(st, G, obj, m);
    glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); sld_set(0, m, nullptr); rem_fin_off(); if (u_fin >= 0) glUniform4f(u_fin, kWdFin, 0.f, 0.f, 1.f);
    own_bind1323(s_wdVao); glBindTexture(GL_TEXTURE_2D, ::g_wdTex1324);
    s_wdLite1333 = false;   /* MPVR_FULL_LOOK_DEV1345: the light Wildey off */ if (s_wdLite1333) { glBindVertexArray(s_wdLVao1333); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, s_wdNrm1333); glActiveTexture(GL_TEXTURE0); glUniform1i(u_nrm1333, 1); if (u_fin >= 0) glUniform4f(u_fin, kWdFin, 0.f, 1.f, 1.f);
        static double lt; if (now_s() - lt > 10.0) { lt = now_s(); LOG("MPVR_WD_LITE_DEV1333: a lying Wildey (%s) drawn light: %d triangles with the baked normal map", st, (s_wdLPart1333[0] + s_wdLPart1333[1] + s_wdLPart1333[2] + s_wdLPart1333[3]) / 3); } }
    wd_part(0, m);
    float so[16]; memcpy(so, m, 64); float off = 0.f; if ((obj >= 0 || hv) && ::magsys_slide_m(G, obj >= 0 ? obj : -10 - G, m, so)) off = (so[12] - m[12]) * m[8] + (so[13] - m[13]) * m[9] + (so[14] - m[14]) * m[10];   /* the Deagle's slide (racked, held open) */
    if (hv) { const float tk = (float)(now_s() - s_wdShotT[G]); if (tk >= 0.f && tk < 0.10f) { const float sm = ::g_wdSlideMax > 0.005f ? ::g_wdSlideMax : 0.038f, k = sm * sinf(3.14159f * tk / 0.10f); if (k > off) { for (int q = 0; q < 3; q++) so[12 + q] = m[12 + q] + m[8 + q] * k; off = k; } } }   /* the recoil: the slide back and forward at a shot */
    wd_part(1, so);
    float pl = 0.f; if (hv) { HostInput in; host_get_input(&in); pl = fmaxf(0.f, fminf(1.f, in.axes[G ? 5 : 4])); }
    { float ha = kWdHamDown; if (hv) { const double tn = now_s(); const float dt = (float)fmin(0.05, fmax(0.0, tn - s_wdHamT[G])); s_wdHamT[G] = tn; const float sm = ::g_wdSlideMax > 0.005f ? ::g_wdSlideMax : 0.038f;
            if (off > 0.55f * sm && !s_wdCock[G]) { s_wdCock[G] = true; LOG("MPVR_WILDEY_DEV1324: hand %d: the slide back: the hammer cocked", G); }
            if (pl > 0.9f && s_wdPlP[G] <= 0.9f && s_wdCock[G] && tn - s_wdShotT[G] > 0.4) {   /* a dry pull (a shot cocks it again) */ s_wdCock[G] = false; LOG("MPVR_WILDEY_DEV1324: hand %d: the trigger broke: the hammer falls", G); } s_wdPlP[G] = pl;
            const float tg = s_wdCock[G] ? 0.f : kWdHamDown * (1.f - fminf(1.f, fmaxf(off / (0.55f * sm), pl > 0.9f ? 0.f : pl * 0.9f)));   /* cocked; else pushed back by the slide or the double action pull */
            const float d = tg - s_wdHamA[G], sp = (d < 0.f ? 2400.f : 500.f) * dt; s_wdHamA[G] += fabsf(d) < sp ? d : (d > 0.f ? sp : -sp); ha = s_wdHamA[G]; }   /* it falls fast */
      float mh[16]; wd_rx(m, ha, s_wdHam[0], s_wdHam[1], mh); wd_part(2, mh); }
    { float mt[16]; wd_rx(m, -13.f * pl, s_wdTrig[0], s_wdTrig[1], mt); wd_part(3, mt); }   /* the trigger with the hand's trigger (13 deg back) */
    s_wdLite1333 = false; rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
    if (hv) own_mr1411(1, m);   /* MPVR_OWN_MR_DEV1411 */   /* the finger wrap fits the drawn Wildey */
    if (withMag) { const bool w0 = ::g_deWd; ::g_deWd = ::g_wdMagN1324 > 0; ::magsys_draw_mv(1, m, G, obj); ::g_deWd = w0; }   /* MPVR_FE_MAG_DEV1329: always as the Wildey (the holster pass had the Deagle's state) */   /* its magazine (de_use1324: its own), the Deagle's magsys (the game: drawn once, after this) */
    (void)game; own_bind1323(s_wdVao); }
static void wd_muz_init(float* o) {   /* the 7th muzzle row: from its own muzzle (the model) over the game model's muzzle, once */
    const float* gm = fire::muzzle(3); if (!gm || !wd_ready()) { memcpy(o, g_repMuz[1], 12); return; }
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = -1; s_calOverride = wd_cal(); rem_cal(C, 1); s_calOverride = nullptr; s_calHand = sh; } wd_fix(C);
    float w[3]; for (int k = 0; k < 3; k++) w[k] = C[k] * s_wdMuzP[0] + C[4 + k] * s_wdMuzP[1] + C[8 + k] * s_wdMuzP[2] + C[12 + k];
    o[0] = (w[0] - gm[0]) * 100.f; o[1] = (w[1] - gm[1]) * 100.f; o[2] = -(w[2] - gm[2]) * 100.f; LOG("MPVR_WILDEY_DEV1324: its own muzzle row from the model: %.2f %.2f %.2f cm (the Deagle's %.2f %.2f %.2f)", o[0], o[1], o[2], g_repMuz[1][0], g_repMuz[1][1], g_repMuz[1][2]); }
}   /* namespace armory */
bool armory_wd_obj(int i) { return armory::wd_obj(i); }
void armory_wd_shot(int G) { if (G < 0 || G > 1) return; armory::s_wdShotT[G] = now_s(); armory::s_wdCock[G] = true; static double lg; if (now_s() - lg > 1.0) { lg = now_s(); LOG("MPVR_WILDEY_DEV1324: hand %d: a shot: the slide kicks back, the hammer cocked again", G); } }   /* magsys: a round fired */
bool armory_wd_game_hand(int h) { return g_isInGame && *g_isInGame && h >= 0 && h < 2 && ::holster_hand_var1257(h) == 7 && ::gun_hand_key(h) == 3; }   /* the Wildey in THIS hand (the game) */
bool armory_wd_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_wd_game_hand(h); return wd_obj(s_held[h]) && !s_front[h]; }
bool armory_wd_mag_obj(int i) { return armory::wdmag_obj(i); }   /* MPVR_WD_MAG_DEV1326 */
float* armory_wd_cal() { armory::wd_cal(); return armory::g_wdCal; }
float* armory_wd_spin() { armory::wd_cal(); return armory::g_wdSpin; }   /* its own spin pivot */
const float* armory_wd_pts(int* n) { *n = (int)(armory::s_wdPts.size() / 3); return armory::s_wdPts.data(); }
namespace armory {
static bool wd_held_any() { if (g_isInGame && *g_isInGame) return ::armory_wd_game_hand(0) || ::armory_wd_game_hand(1); return wd_obj(s_held[0]) || wd_obj(s_held[1]); }
static void de_use1324(bool wd) { if (wd && ::g_wdMagN1324 <= 0) wd = false; if (wd == ::g_deWd) return; ::g_deWd = wd;   /* the Deagle's magsys reads the Wildey's seat, magazine, rounds, keys and grasp while a Wildey is drawn or held */
    static double lg; if (now_s() - lg > 3.0) { lg = now_s(); LOG("MPVR_WILDEY_DEV1324: the Deagle's magazine system now reads %s", wd ? "THE WILDEY (its seat, magazine, finger keys 77/78, ITEM GRIP 83)" : "the Deagle"); } }
}   /* namespace armory */
