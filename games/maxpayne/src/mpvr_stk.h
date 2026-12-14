/* MPVR_STRIKER_DEV1311: the drum shotgun (the user's GLB prop, stk_convert.py): an added weapon on the Jackhammer (holster key 6, type 6, rp 4,
   variant 6). Its own model 1:1 (metres, anchored at the Jackhammer's grip), its own calibration of everything (finger key 75, ITEM GRIP 81,
   mpvr_stk_cal.txt, the 6th muzzle row), semi-automatic. The Jackhammer's hand loading (magsys jk_tick / shell_load_one) with its own
   places: 12 shells one by one through the loading gate on the drum's right rear (the drum turns a chamber, 30 deg, at every shell and
   every shot), the spent shells out of the gate; after loading it empty the other hand winds the clockwork spring with the key on the
   drum's front (grip it, turn the wrist ~150 deg). The shells are the shared 12 gauge ones (pocket, boxes).
   Log MPVR_STRIKER_DEV1311. Included in armory.h after mpvr_dbl.h. */
void armory_stk_event(int G, int ev); bool armory_stk_hand(int h); bool armory_stk_game_hand(int h); int magsys_stk_rounds1319(int G, int obj);   /* MPVR_STRIKER_SHELLS_DEV1319 */
float g_stkAxis[2] = {0.f, -0.0966f}, g_stkDrum[4] = {-0.375f, -0.265f, 0.0797f, 0.0558f}, g_stkGate[3] = {0.0483f, -0.1245f, -0.2605f}, g_stkKeyZ = -0.387f, g_stkMuzP[3] = {0.f, -0.0224f, -0.6356f};
static const float kStkAnchor[3] = {0.f, -0.110f, -0.185f};   /* the pistol grip's middle = the Jackhammer's: the model is drawn 1:1 about it */
double g_stkGateT[2] = {-10.0, -10.0};   /* MPVR_STRIKER_GATE_DEV1317: the gate open until this time (magsys: a shell near) */
float g_stkKeyA[2];   /* the winding key's turn per hand (magsys) */
float g_stkSeatD[2][16]; bool g_stkSeatOn[2], g_stkSeatSave[2], g_stkMuzRedo1313; double g_stkSeatT1313 = -10.0;   /* MPVR_STRIKER_SEAT_DEV1313: the other hand moves it (the gun's own space), X / A saves */
namespace armory {
static GLuint s_skVao, s_skVbo, s_skTex, s_skTex2; static int s_skN, s_skTry, s_skPart[6], s_skSplit[6]; static float g_stkGH[2] = {-0.0756f, -0.2645f}, s_skGateO[2]; static double s_skGateTm[2];   /* MPVR_STRIKER_GATE_DEV1317: + the loading gate (part 6), its hinge (x z), how open */ static bool s_skSplitOk; static float g_stkTrig[3] = {-0.14f, -0.229f, 1.f}, g_stkFin = 3.f;   /* MPVR_STRIKER_V6_DEV1315: the steel's finish from the parts file */   /* MPVR_STRIKER_STEEL_DEV1314: + the trigger part, the steel triangles first in each part, the trigger's pivot (y z) and sign */ static float s_skRot[2], s_skRotT[2]; static double s_skRotTm[2]; static std::vector<float> s_skPts;
static bool stk_ready() { if (s_skN > 0) return true; if (s_skTry > 2) return false; s_skTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/stk_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[300]; while (fgets(ln, sizeof ln, f)) { float a, b, c, d;
            if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d %d %d %d", s_skPart, s_skPart + 1, s_skPart + 2, s_skPart + 3, s_skPart + 4, s_skPart + 5) >= 4;
            else if (!strncmp(ln, "split ", 6)) s_skSplitOk = sscanf(ln + 6, "%d %d %d %d %d %d", s_skSplit, s_skSplit + 1, s_skSplit + 2, s_skSplit + 3, s_skSplit + 4, s_skSplit + 5) >= 5;
            else if (sscanf(ln, "gatehinge %f %f", &a, &b) == 2) { g_stkGH[0] = a; g_stkGH[1] = b; LOG("MPVR_STRIKER_GATE_DEV1317 / MPVR_STRIKER_PORT_DEV1320: the round loading gate's hinge x %.4f z %.4f", a, b); }
            else if (sscanf(ln, "finish %f", &a) == 1) { g_stkFin = a; LOG("MPVR_STRIKER_V6_DEV1315: the steel drawn with finish %.0f (the texture's own colours)", a); }
            else if (sscanf(ln, "trigger %f %f %f", &a, &b, &c) == 3) { g_stkTrig[0] = a; g_stkTrig[1] = b; g_stkTrig[2] = c; }
            else if (sscanf(ln, "axis %f %f", &a, &b) == 2) { g_stkAxis[0] = a; g_stkAxis[1] = b; }
            else if (sscanf(ln, "drum %f %f %f %f", &a, &b, &c, &d) == 4) { g_stkDrum[0] = a; g_stkDrum[1] = b; g_stkDrum[2] = c; g_stkDrum[3] = d; }
            else if (sscanf(ln, "gate %f %f %f", &a, &b, &c) == 3) { g_stkGate[0] = a; g_stkGate[1] = b; g_stkGate[2] = c; }
            else if (sscanf(ln, "key %f", &a) == 1) g_stkKeyZ = a;
            else if (sscanf(ln, "muzzle %f %f %f", &a, &b, &c) == 3) { g_stkMuzP[0] = a; g_stkMuzP[1] = b; g_stkMuzP[2] = c; } } fclose(f); }
    if (!okp) { LOG("MPVR_STRIKER_DEV1311: %s missing", p); return false; }
    snprintf(p, sizeof p, "%s/ragnarock/stk_1024.mphair", g_root); FILE* f = fopen(p, "rb");
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 400000 || !h[1] || h[1] > 900000 || h[2] > 4096 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_STRIKER_DEV1311: %s missing or bad", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_STRIKER_DEV1311: %s short", p); return false; }
    if (s_skPart[0] + s_skPart[1] + s_skPart[2] + s_skPart[3] + s_skPart[4] + s_skPart[5] != (int)h[1]) { LOG("MPVR_STRIKER_DEV1311: the parts do not match the model (%d %d %d %d vs %u)", s_skPart[0], s_skPart[1], s_skPart[2], s_skPart[3], h[1]); return false; }
    for (uint32_t i = 0; i < h[1]; i++) if (idx[i] >= h[0]) { LOG("MPVR_STRIKER_DEV1311: a bad index"); return false; }
    s_skPts.clear(); { std::vector<uint8_t> seen(h[0], 0); for (int i = 0; i < s_skPart[0]; i++) seen[idx[i]] = 1; int n = 0; for (uint32_t i = 0; i < h[0]; i++) if (seen[i] && (n++ % 3) == 0) s_skPts.insert(s_skPts.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 3); }   /* the finger wrap: the body */
    std::vector<float> v; v.reserve((size_t)h[1] * 11); for (uint32_t i = 0; i < h[1]; i++) { const float* s = &iv[(size_t)idx[i] * 8]; v.insert(v.end(), s, s + 8); v.push_back(0.f); v.push_back(0.f); v.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    glGenVertexArrays(1, &s_skVao); glGenBuffers(1, &s_skVbo); glGenTextures(1, &s_skTex); own_bind1323(s_skVao); glBindBuffer(GL_ARRAY_BUFFER, s_skVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32);
    glBindTexture(GL_TEXTURE_2D, s_skTex); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    if (!s_skSplitOk) for (int q = 0; q < 6; q++) s_skSplit[q] = s_skPart[q];   /* an old model: all steel */
    auto tpar = []() { glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT); };
    tpar();   /* MPVR_STRIKER_STEEL_DEV1314: the steel repeats (8 cm a tile), mipmapped */
    { char q[700]; snprintf(q, sizeof q, "%s/ragnarock/stk_poly.rgba", g_root); FILE* pf = fopen(q, "rb"); char m8[8]; uint32_t wh[2] = {0, 0}; std::vector<uint8_t> pt;
      if (pf && fread(m8, 1, 8, pf) == 8 && !memcmp(m8, "MPRGBA01", 8) && fread(wh, 4, 2, pf) == 2 && wh[0] && wh[0] <= 2048 && wh[1] && wh[1] <= 2048) { pt.resize((size_t)wh[0] * wh[1] * 4); if (fread(pt.data(), 1, pt.size(), pf) != pt.size()) pt.clear(); } if (pf) fclose(pf);
      glGenTextures(1, &s_skTex2); glBindTexture(GL_TEXTURE_2D, s_skTex2); if (!pt.empty()) glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, wh[0], wh[1], 0, GL_RGBA, GL_UNSIGNED_BYTE, pt.data()); else { const uint8_t d4[4] = {28, 28, 29, 255}; glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, d4); } tpar();
      LOG("MPVR_STRIKER_STEEL_DEV1314: steel %u x %u (gunmetal finish), polymer %s, trigger part %d triangles (pivot %.3f %.3f, sign %.0f), steel / polymer per part %d/%d %d/%d %d/%d", h[2], h[3], pt.empty() ? "MISSING (plain)" : "loaded", s_skPart[4] / 3, g_stkTrig[0], g_stkTrig[1], g_stkTrig[2], s_skSplit[0] / 3, s_skPart[0] / 3, s_skSplit[1] / 3, s_skPart[1] / 3, s_skSplit[2] / 3, s_skPart[2] / 3); }   /* a palette: no blending between the colours */
    glBindTexture(GL_TEXTURE_2D, pTex); own_bind1323(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); s_skN = (int)h[1];
    LOG("MPVR_STRIKER_DEV1311: the drum shotgun loaded (%s): body %d, drum %d, key %d triangles; drum axis %.4f %.4f, faces %.3f / %.3f, gate %.3f %.3f %.3f, key z %.3f, muzzle z %.3f", p, s_skPart[0] / 3, s_skPart[1] / 3, s_skPart[2] / 3, g_stkAxis[0], g_stkAxis[1], g_stkDrum[0], g_stkDrum[1], g_stkGate[0], g_stkGate[1], g_stkGate[2], g_stkKeyZ, g_stkMuzP[2]); return true; }
static void stk_part(int p, const float* mm) {   /* MPVR_STRIKER_STEEL_DEV1314: the steel with the gunmetal finish, then the polymer matte */
    if (p < 0 || p > 5 || s_skPart[p] <= 0) return; int f = 0; for (int i = 0; i < p; i++) f += s_skPart[i]; const int sp = std::min(std::max(s_skSplit[p], 0), s_skPart[p]); glUniformMatrix4fv(u_m, 1, GL_FALSE, mm);
    if (sp > 0) { glBindTexture(GL_TEXTURE_2D, s_skTex); if (u_fin >= 0) glUniform4f(u_fin, g_stkFin, 0.f, 0.f, 1.f); own_draw1321(GL_TRIANGLES, f, sp); }
    if (s_skPart[p] - sp > 0) { glBindTexture(GL_TEXTURE_2D, s_skTex2 ? s_skTex2 : s_skTex); rem_fin_off(); own_draw1321(GL_TRIANGLES, f + sp, s_skPart[p] - sp); }
    rem_fin_off(); glBindTexture(GL_TEXTURE_2D, s_skTex); }
static void stk_fix(float* m) {   /* 1:1 (the model is in metres) about the grip: the Jackhammer's calibration may scale its own model */
    float a0[3]; for (int k = 0; k < 3; k++) a0[k] = m[k] * kStkAnchor[0] + m[4 + k] * kStkAnchor[1] + m[8 + k] * kStkAnchor[2] + m[12 + k];
    for (int c = 0; c < 3; c++) { const float L = sqrtf(m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]); if (L > 1e-6f) for (int k = 0; k < 3; k++) m[c * 4 + k] /= L; }
    for (int k = 0; k < 3; k++) m[12 + k] = a0[k] - (m[k] * kStkAnchor[0] + m[4 + k] * kStkAnchor[1] + m[8 + k] * kStkAnchor[2]); }
static void stk_rz(const float* m, float deg, float* o) { const float a = deg * 0.0174533f, c = cosf(a), s = sinf(a), px = g_stkAxis[0], py = g_stkAxis[1]; const float R[16] = {c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, px - (c * px - s * py), py - (s * px + c * py), 0, 1}; m_mul(m, R, o); }   /* about the drum's axis */
static void stk_log(const char* st, int G, int obj, const float* m) { static const char* last[8]; static double t[8]; int k = 0; for (; k < 8; k++) if (last[k] == st || !last[k]) break; if (k == 8) k = 0; last[k] = st; if (now_s() - t[k] < 3.0) return; t[k] = now_s();
    LOG("MPVR_STRIKER_DEV1311: drawn as THE DRUM SHOTGUN (own model): %s, hand %d, obj %d (id %d), at %.2f %.2f %.2f", st, G, obj, obj >= 0 && obj < (int)s_obj.size() ? s_obj[obj].id : -1, m[12], m[13], m[14]); }
static void stk_seat_save(int G) {   /* MPVR_STRIKER_SEAT_DEV1313: the seated pose -> the calibration (rem_cal: Ry(a) Rx(b) Rz(c), the Jackhammer's turn round the barrel, the right hand mirrored) */
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = G; s_calOverride = stk_cal(); rem_cal(C, 4); s_calOverride = nullptr; s_calHand = sh; } stk_fix(C);
    float N[16]; m_mul(C, g_stkSeatD[G], N); float R[3][3]; for (int cc = 0; cc < 3; cc++) { float L = sqrtf(N[cc * 4] * N[cc * 4] + N[cc * 4 + 1] * N[cc * 4 + 1] + N[cc * 4 + 2] * N[cc * 4 + 2]); if (L < 1e-6f) L = 1.f; for (int r = 0; r < 3; r++) R[r][cc] = N[cc * 4 + r] / L * (cc < 2 ? -1.f : 1.f); }
    const float b = asinf(fmaxf(-1.f, fminf(1.f, -R[1][2]))), a = atan2f(R[0][2], R[2][2]), z = atan2f(R[1][0], R[1][1]); float* k = g_stkCal; const float old[6] = {k[0], k[1], k[2], k[3], k[4], k[5]};
    k[0] = N[12] * 100.f; k[1] = N[13] * 100.f; k[2] = N[14] * 100.f; k[3] = b * 57.2958f; k[4] = a * 57.2958f; k[5] = z * 57.2958f; if (G == 1) { k[0] = -k[0]; k[4] = -k[4]; k[5] = -k[5]; }
    stk_cal_io(true); g_stkMuzRedo1313 = true; LOG("MPVR_STRIKER_SEAT_DEV1313: hand %d: the drum shotgun seated: calibration %.2f %.2f %.2f cm, %.1f %.1f %.1f deg (was %.2f %.2f %.2f, %.1f %.1f %.1f), saved", G, k[0], k[1], k[2], k[3], k[4], k[5], old[0], old[1], old[2], old[3], old[4], old[5]); }
static void stk_draw(const float* m0, int G, int obj, bool withMag, const char* st) { OwnLodEnd1321 le1321_;   /* MPVR_OWN_LOD_DEV1321 */   /* the body, the drum turned to its chamber, the winding key; in a hand the Jackhammer's loading (magsys) gets this frame */
    if (!stk_ready()) return; float m[16]; memcpy(m, m0, 64); stk_fix(m); float mu[16]; memcpy(mu, m, 64);   /* mu: as calibrated (the loading, the seat's reference) */
    if ((G == 0 || G == 1) && g_stkSeatOn[G]) { m_mul(mu, g_stkSeatD[G], m); if (g_stkSeatSave[G]) { stk_seat_save(G); g_stkSeatSave[G] = g_stkSeatOn[G] = false; } }   /* MPVR_STRIKER_SEAT_DEV1313: drawn where the other hand holds it */
    stk_log(st, G, obj, m);
    rem_fin_off(); glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); own_bind1323(s_skVao); glBindTexture(GL_TEXTURE_2D, s_skTex);
    stk_part(0, m);
    const bool hv = G == 0 || G == 1; float rot = 0.f, ka = 0.f;
    if (hv) { const double tn = now_s(); const float dt = (float)fmin(0.05, fmax(0.0, tn - s_skRotTm[G])); s_skRotTm[G] = tn; const float d = s_skRotT[G] - s_skRot[G]; s_skRot[G] += fabsf(d) < 600.f * dt ? d : (d > 0 ? 600.f : -600.f) * dt; rot = s_skRot[G]; ka = g_stkKeyA[G] * 57.2958f; }   /* the drum: 600 deg/s to its chamber */
    float md[16]; stk_rz(m, rot, md); stk_part(1, md);
    if (s_skPart[3] > 0) { const int n = std::min(12, ::magsys_stk_rounds1319(G, obj)); static GLuint brT; if (!brT) { const uint8_t b4[4] = {196, 156, 74, 255}; glGenTextures(1, &brT); glBindTexture(GL_TEXTURE_2D, brT); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, b4); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); }   /* MPVR_STRIKER_SHELLS_DEV1319: the loaded shells in the chambers (brass heads at the drum's rear) */
      if (n > 0) { glBindTexture(GL_TEXTURE_2D, brT); if (u_fin >= 0) glUniform4f(u_fin, 3.f, 0.f, 0.f, 1.f); const int f3 = s_skPart[0] + s_skPart[1] + s_skPart[2]; const float tr = hv ? s_skRotT[G] : 0.f, cz = g_stkDrum[1] - 0.0342f,   /* MPVR_STRIKER_PORT_DEV1320: the brass head at the drum's rear face (the round port shows it) */ ax0 = g_stkAxis[0], ax1 = g_stkAxis[1], rc = g_stkDrum[3];
        for (int q = 1; q <= n; q++) { const float a = (150.f + 30.f * q - tr) * 0.0174533f; const float S[16] = {-1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, 0, ax0 + rc * cosf(a), ax1 + rc * sinf(a), cz, 1}; float ms[16]; m_mul(md, S, ms); glUniformMatrix4fv(u_m, 1, GL_FALSE, ms); own_draw1321(GL_TRIANGLES, f3, s_skPart[3]); }
        rem_fin_off(); glBindTexture(GL_TEXTURE_2D, s_skTex); }
      static int ln[3] = {-9, -9, -9}; const int li = hv ? G : 2; if (n != ln[li]) { ln[li] = n; LOG("MPVR_STRIKER_SHELLS_DEV1319: hand %d: %d shells drawn in the drum", G, n); } }
    float mk[16]; stk_rz(m, ka, mk); stk_part(2, mk);
    { float pl = 0.f; if (hv) { HostInput in; host_get_input(&in); pl = fmaxf(0.f, fminf(1.f, in.axes[G ? 5 : 4])); }   /* MPVR_STRIKER_STEEL_DEV1314: the trigger with the hand's trigger (14 deg) */
      const float ta = g_stkTrig[2] * 14.f * pl * 0.0174533f, tc = cosf(ta), ts = sinf(ta), py = g_stkTrig[0], pz = g_stkTrig[1]; const float Rt[16] = {1, 0, 0, 0, 0, tc, ts, 0, 0, -ts, tc, 0, 0, py - (tc * py - ts * pz), pz - (ts * py + tc * pz), 1}; float mt[16]; m_mul(m, Rt, mt); stk_part(4, mt); }
    if (s_skPart[5] > 0) { float tg = 0.f; if (hv) { const double tn = now_s(); const float dg = (float)fmin(0.05, fmax(0.0, tn - s_skGateTm[G])); s_skGateTm[G] = tn; tg = tn < g_stkGateT[G] ? 1.f : 0.f; const float st = dg / 0.12f; s_skGateO[G] += fmaxf(-st, fminf(st, tg - s_skGateO[G])); tg = s_skGateO[G]; }   /* MPVR_STRIKER_GATE_DEV1317: the gate swings out and back (80 deg, 0.12 s) */
      const float ga = -80.f * 0.0174533f * tg, gc = cosf(ga), gs = sinf(ga), hx = g_stkGH[0], hz = g_stkGH[1]; const float Rg[16] = {gc, 0, -gs, 0, 0, 1, 0, 0, gs, 0, gc, 0, hx - (gc * hx + gs * hz), 0, hz - (-gs * hx + gc * hz), 1}; float mg[16]; m_mul(m, Rg, mg); stk_part(5, mg);
      static int lo[2] = {-1, -1}; if (hv) { const int o = tg > 0.5f; if (o != lo[G]) { lo[G] = o; LOG("MPVR_STRIKER_GATE_DEV1317: hand %d: the loading gate %s", G, o ? "OPEN" : "closed"); } } }
    glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
    if (hv) own_mr1411(4, m);   /* MPVR_OWN_MR_DEV1411 */   /* the finger wrap fits the drawn drum shotgun */
    if (withMag || hv) ::magsys_draw_mv(4, mu, G, obj); own_bind1323(s_skVao); }
static void stk_muz_init(float* o) {   /* the 6th muzzle row: from its own muzzle (the model) over the game model's muzzle, once */
    const float* gm = fire::muzzle(6); if (!gm || !stk_ready()) { memcpy(o, g_repMuz[4], 12); return; }
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = -1; s_calOverride = stk_cal(); rem_cal(C, 4); s_calOverride = nullptr; s_calHand = sh; } stk_fix(C);
    float w[3]; for (int k = 0; k < 3; k++) w[k] = C[k] * g_stkMuzP[0] + C[4 + k] * g_stkMuzP[1] + C[8 + k] * g_stkMuzP[2] + C[12 + k];
    o[0] = (w[0] - gm[0]) * 100.f; o[1] = (w[1] - gm[1]) * 100.f; o[2] = -(w[2] - gm[2]) * 100.f; LOG("MPVR_STRIKER_DEV1311: its own muzzle row from the model: %.2f %.2f %.2f cm (the Jackhammer's %.2f %.2f %.2f)", o[0], o[1], o[2], g_repMuz[4][0], g_repMuz[4][1], g_repMuz[4][2]); }
}   /* namespace armory */
void armory_stk_event(int G, int ev) { using namespace armory; if (G < 0 || G > 1) return; g_stkGateT[G] = fmax(g_stkGateT[G], now_s() + (ev == 1 ? 0.30 : 0.15));   /* MPVR_STRIKER_GATE_DEV1317: open at a shot (the shell out) and a shell in */ s_skRotT[G] += 30.f; if (s_skRotT[G] > 3600.f) { s_skRotT[G] -= 3600.f; s_skRot[G] -= 3600.f; }   /* 1 a shot, 2 a shell in: the next chamber */
    static double lt; if (now_s() - lt > 0.3) { lt = now_s(); LOG("MPVR_STRIKER_DEV1311: hand %d: %s: the drum turns a chamber (30 deg)", G, ev == 1 ? "a shot" : "a shell through the gate"); } }
bool armory_stk_obj(int i) { return armory::stk_obj(i); }
bool armory_stk_game_hand(int h) { return g_isInGame && *g_isInGame && h >= 0 && h < 2 && ::holster_hand_var1257(h) == 6 && ::gun_hand_key(h) == 6; }   /* the drum shotgun in THIS hand (the game) */
bool armory_stk_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_stk_game_hand(h); return stk_obj(s_held[h]) && !s_front[h]; }
float* armory_stk_cal() { armory::stk_cal(); return armory::g_stkCal; }
const float* armory_stk_pts(int* n) { *n = (int)(armory::s_skPts.size() / 3); return armory::s_skPts.data(); }
void armory_stk_gate(float* o) { armory::stk_ready(); memcpy(o, g_stkGate, 12); }
void armory_stk_key_pt(float* o) { armory::stk_ready(); o[0] = g_stkAxis[0]; o[1] = g_stkAxis[1]; o[2] = g_stkKeyZ; }
void armory_stk_rot_m(const float* M, float ang, float* o) { armory::stk_rz(M, ang * 57.2958f, o); }   /* the pinned hand turns with the key */
