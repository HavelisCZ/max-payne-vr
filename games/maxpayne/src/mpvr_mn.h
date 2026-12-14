/* MPVR_MOSIN_DEV1346: the Mosin Nagant M91/30 (the user's GLB, Sketchfab iCreep CC-BY-NC, patch_mosin/mn_convert.py): an added weapon on
   the sniper rifle (holster key 10, type 10, rp 8, variant 8). Its own model 1:1 (1232 mm, metres, the sniper's frame: x right, y up,
   -z forward, the trigger at the sniper's trigger), the texture 1:1 (metal + wood atlas 2048 x 1024, the metal in the alpha) and its
   normal maps baked into one object-space map (mn_nrm.rgba, the shader's nrm1333). Its own moving parts: the bolt (the sniper's magsys
   bolt: the first 12 mm of the pull turn the handle up 90 deg, the rest slides it back 85 mm), the cocking piece (slides with it, cocked
   back by the turn), the trigger (with the hand's trigger). The shared sniper rounds: the sniper's magazine is its charger: pushed down
   into the open action from above, its rounds go into the fixed 5-round box (the magazine itself is not drawn in the rifle).
   Its own calibration of everything: mpvr_mn_cal.txt + mpvr_mn_spin.txt, finger key 79 (the rifle), 80 (its bolt), the 8th muzzle row,
   the cabinet pose 22, no scope (iron sights: the sniper's scope view is not made for it). Log MPVR_MOSIN_DEV1346.
   Included in armory.h after mpvr_wd.h. */
namespace armory {
static GLuint s_mnVao, s_mnVbo, s_mnTex, s_mnNrm; static int s_mnN, s_mnTry, s_mnPart[4]; static std::vector<float> s_mnPts;
static float s_mnBore[2] = {0.0712f, -0.1427f}, s_mnTrig[2] = {0.0296f, -0.0741f}, s_mnMuzP[3] = {0.f, 0.0712f, -0.9609f}, s_mnLift = 0.012f, s_mnBolt = 0.085f;
static const float kMnAnchor[3] = {0.f, 0.02f, -0.03f};   /* the wrist of the stock: drawn 1:1 about it */
static const float kMnFin = 9.f;
static double s_mnLogT[8];
static bool mn_ready() { if (s_mnN > 0) return true; if (s_mnTry > 2) return false; s_mnTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/mn_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[300]; while (fgets(ln, sizeof ln, f)) { float a, b, c;
            if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d %d", s_mnPart, s_mnPart + 1, s_mnPart + 2, s_mnPart + 3) == 4;
            else if (sscanf(ln, "bore %f %f", &a, &b) == 2) { s_mnBore[0] = a; s_mnBore[1] = b; }
            else if (sscanf(ln, "knob %f %f %f", &a, &b, &c) == 3) { ::g_mnSlideP[0] = a; ::g_mnSlideP[1] = b; ::g_mnSlideP[2] = c; }
            else if (sscanf(ln, "trigger %f %f", &a, &b) == 2) { s_mnTrig[0] = a; s_mnTrig[1] = b; }
            else if (sscanf(ln, "muzzle %f %f %f", &a, &b, &c) == 3) { s_mnMuzP[0] = a; s_mnMuzP[1] = b; s_mnMuzP[2] = c; }
            else if (sscanf(ln, "port %f %f %f", &a, &b, &c) == 3) { ::g_mnPort[0] = a; ::g_mnPort[1] = b; ::g_mnPort[2] = c; }
            else if (sscanf(ln, "seat %f %f %f", &a, &b, &c) == 3) { ::g_mnSeat[0] = a; ::g_mnSeat[1] = b; ::g_mnSeat[2] = c; }
            else if (sscanf(ln, "axis %f %f %f", &a, &b, &c) == 3) { ::g_mnAx[0] = a; ::g_mnAx[1] = b; ::g_mnAx[2] = c; }
            else if (sscanf(ln, "travel %f", &a) == 1) ::g_mnL = a;
            else if (sscanf(ln, "lift %f", &a) == 1) s_mnLift = a;
            else if (sscanf(ln, "bolt %f", &a) == 1) s_mnBolt = a; } fclose(f); }
    ::g_mnSlideMax = s_mnLift + s_mnBolt;
    if (!okp) { LOG("MPVR_MOSIN_DEV1346: %s missing", p); return false; }
    snprintf(p, sizeof p, "%s/ragnarock/mn_2048.mphair", g_root); FILE* f = fopen(p, "rb");
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 400000 || h[1] != h[0] || h[2] < 64 || h[2] > 4096 || h[3] < 64 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_MOSIN_DEV1346: %s missing or bad", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_MOSIN_DEV1346: %s short", p); return false; }
    if (s_mnPart[0] + s_mnPart[1] + s_mnPart[2] + s_mnPart[3] != (int)h[1] || s_mnPart[0] <= 0 || s_mnPart[1] <= 0) { LOG("MPVR_MOSIN_DEV1346: the parts do not match the model (%d %d %d %d vs %u)", s_mnPart[0], s_mnPart[1], s_mnPart[2], s_mnPart[3], h[1]); return false; }
    std::vector<uint8_t> nm; uint32_t nw = 0, nh = 0; snprintf(p, sizeof p, "%s/ragnarock/mn_nrm.rgba", g_root);
    if (FILE* g = fopen(p, "rb")) { char m2[8]; if (fread(m2, 1, 8, g) == 8 && !memcmp(m2, "MPNRM001", 8) && fread(&nw, 4, 1, g) == 1 && fread(&nh, 4, 1, g) == 1 && nw >= 64 && nw <= 4096 && nh >= 64 && nh <= 4096) { nm.resize((size_t)nw * nh * 4); if (fread(nm.data(), 1, nm.size(), g) != nm.size()) nm.clear(); } fclose(g); }
    s_mnPts.clear(); for (int i = 0; i < s_mnPart[0]; i += 9) s_mnPts.insert(s_mnPts.end(), &iv[(size_t)idx[i] * 8], &iv[(size_t)idx[i] * 8] + 3);   /* the finger wrap: the body */
    std::vector<float> v; v.reserve((size_t)h[1] * 11);
    for (uint32_t i = 0; i < h[1]; i++) { if (idx[i] >= h[0]) { LOG("MPVR_MOSIN_DEV1346: a bad index"); return false; } const float* s = &iv[(size_t)idx[i] * 8]; v.insert(v.end(), s, s + 8); v.push_back(0.f); v.push_back(0.f); v.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    glGenVertexArrays(1, &s_mnVao); glGenBuffers(1, &s_mnVbo); glBindVertexArray(s_mnVao); glBindBuffer(GL_ARRAY_BUFFER, s_mnVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32);
    auto up = [](GLuint* t, uint32_t w, uint32_t hh, const uint8_t* d) { glGenTextures(1, t); glBindTexture(GL_TEXTURE_2D, *t); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, hh, 0, GL_RGBA, GL_UNSIGNED_BYTE, d);
        glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); };
    up(&s_mnTex, h[2], h[3], tex.data()); if (!nm.empty()) up(&s_mnNrm, nw, nh, nm.data());
    glBindTexture(GL_TEXTURE_2D, pTex); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); s_mnN = (int)h[1];
    LOG("MPVR_MOSIN_DEV1346: the Mosin loaded (%s, texture %u x %u, normal map %s): body %d, bolt %d, cocking piece %d, trigger %d triangles; bolt lift %.3f + travel %.3f m, the knob %.4f %.4f %.4f, the charger seat %.4f %.4f %.4f, muzzle z %.3f",
        p, h[2], h[3], s_mnNrm ? "yes" : "NO", s_mnPart[0] / 3, s_mnPart[1] / 3, s_mnPart[2] / 3, s_mnPart[3] / 3, s_mnLift, s_mnBolt, ::g_mnSlideP[0], ::g_mnSlideP[1], ::g_mnSlideP[2], ::g_mnSeat[0], ::g_mnSeat[1], ::g_mnSeat[2], s_mnMuzP[2]); return true; }
static void mn_fix(float* m) {   /* 1:1 (the model is in metres) about the wrist: the sniper's calibration may scale its own model */
    float a0[3]; for (int k = 0; k < 3; k++) a0[k] = m[k] * kMnAnchor[0] + m[4 + k] * kMnAnchor[1] + m[8 + k] * kMnAnchor[2] + m[12 + k];
    for (int c = 0; c < 3; c++) { const float L = sqrtf(m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]); if (L > 1e-6f) for (int k = 0; k < 3; k++) m[c * 4 + k] /= L; }
    for (int k = 0; k < 3; k++) m[12 + k] = a0[k] - (m[k] * kMnAnchor[0] + m[4 + k] * kMnAnchor[1] + m[8 + k] * kMnAnchor[2]); }
static void mn_part(int p, const float* mm) { if (p < 0 || p > 3 || s_mnPart[p] <= 0) return; int f = 0; for (int i = 0; i < p; i++) f += s_mnPart[i]; glUniformMatrix4fv(u_m, 1, GL_FALSE, mm); glDrawArrays(GL_TRIANGLES, f, s_mnPart[p]); }
static void mn_rz(const float* m, float deg, float px, float py, float dz, float* o) { const float a = deg * 0.0174533f, c = cosf(a), s = sinf(a); const float R[16] = {c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, px - (c * px - s * py), py - (s * px + c * py), dz, 1}; m_mul(m, R, o); }   /* about the z axis (the bore) through (px, py), then dz along it */
static void mn_log(const char* st, int G, int obj, const float* m, float off) { int k = 0; for (const char* c = st; *c; c++) k = (k * 31 + *c) & 7; if (now_s() - s_mnLogT[k] < 3.0) return; s_mnLogT[k] = now_s();
    LOG("MPVR_MOSIN_DEV1346: drawn as THE MOSIN (own model): %s, hand %d, obj %d (id %d), at %.2f %.2f %.2f, the bolt %.1f mm (%s)", st, G, obj, obj >= 0 && obj < (int)s_obj.size() ? s_obj[obj].id : -1, m[12], m[13], m[14], off * 1000.f, off < 0.001f ? "closed, down" : off < s_mnLift ? "turning up" : "open, back"); }
static void mn_draw(const float* m0, int G, int obj, bool withMag, const char* st) { OwnLodEnd1321 le1346_;
    if (!mn_ready()) return; float m[16]; memcpy(m, m0, 64); mn_fix(m); const bool hv = G == 0 || G == 1;
    glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); sld_set(0, m, nullptr); rem_fin_off(); if (u_fin >= 0) glUniform4f(u_fin, kMnFin, 0.f, s_mnNrm && u_nrm1333 >= 0 ? 1.f : 0.f, 1.f);
    if (s_mnNrm && u_nrm1333 >= 0) { glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, s_mnNrm); glActiveTexture(GL_TEXTURE0); glUniform1i(u_nrm1333, 1); }
    glBindVertexArray(s_mnVao); glBindTexture(GL_TEXTURE_2D, s_mnTex);
    mn_part(0, m);
    float so[16]; memcpy(so, m, 64); float off = 0.f; if ((obj >= 0 || hv) && ::magsys_slide_m(G, obj >= 0 ? obj : -10 - G, m, so)) off = (so[12] - m[12]) * m[8] + (so[13] - m[13]) * m[9] + (so[14] - m[14]) * m[10];   /* the sniper's bolt (worked by the other hand) */
    off = fmaxf(0.f, fminf(off, s_mnLift + s_mnBolt)); const float turn = off < s_mnLift ? off / s_mnLift : 1.f, back = fmaxf(0.f, off - s_mnLift);
    { float mb[16]; mn_rz(m, 90.f * turn, 0.f, s_mnBore[0], back, mb); mn_part(1, mb); }   /* the bolt: the handle up, then back */
    { float mc[16]; mn_rz(m, 0.f, 0.f, s_mnBore[0], back + 0.010f * turn, mc); mn_part(2, mc); }   /* the cocking piece: cocked back by the turn, then with the bolt */
    float pl = 0.f; if (hv) { HostInput in; host_get_input(&in); pl = fmaxf(0.f, fminf(1.f, in.axes[G ? 5 : 4])); }
    { float mt[16]; wd_rx(m, -12.f * pl, s_mnTrig[0], s_mnTrig[1], mt); mn_part(3, mt); }   /* the trigger with the hand's trigger (12 deg back) */
    rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, m); mn_log(st, G, obj, m, off);
    if (hv) own_mr1411(8, m);   /* MPVR_OWN_MR_DEV1411 */   /* the finger wrap fits the drawn Mosin */
    if (withMag) { const bool w0 = ::g_snMn; ::g_snMn = true; ::magsys_draw_mv(8, m, G, obj); ::g_snMn = w0; }   /* the sniper's magsys: its bolt, the charger (the seated magazine is not drawn: the fixed box) */ }
static void mn_muz_init(float* o) {   /* the 8th muzzle row: from its own muzzle (the model) over the game model's muzzle, once */
    const float* gm = fire::muzzle(10); if (!gm || !mn_ready()) { memcpy(o, g_repMuz[8], 12); return; }
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = -1; s_calOverride = mn_cal(); rem_cal(C, 8); s_calOverride = nullptr; s_calHand = sh; } mn_fix(C);
    float w[3]; for (int k = 0; k < 3; k++) w[k] = C[k] * s_mnMuzP[0] + C[4 + k] * s_mnMuzP[1] + C[8 + k] * s_mnMuzP[2] + C[12 + k];
    o[0] = (w[0] - gm[0]) * 100.f; o[1] = (w[1] - gm[1]) * 100.f; o[2] = -(w[2] - gm[2]) * 100.f; LOG("MPVR_MOSIN_DEV1346: its own muzzle row from the model: %.2f %.2f %.2f cm (the sniper's %.2f %.2f %.2f)", o[0], o[1], o[2], g_repMuz[8][0], g_repMuz[8][1], g_repMuz[8][2]); }
}   /* namespace armory */
bool armory_mn_obj(int i) { return armory::mn_obj(i); }
bool armory_mn_game_hand(int h) { return g_isInGame && *g_isInGame && h >= 0 && h < 2 && ::holster_hand_var1257(h) == 8 && ::gun_hand_key(h) == 10; }   /* the Mosin in THIS hand (the game) */
bool armory_mn_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_mn_game_hand(h); return mn_obj(s_held[h]) && !s_front[h]; }
float* armory_mn_cal() { armory::mn_cal(); return armory::g_mnCal; }
float* armory_mn_spin() { armory::mn_cal(); return armory::g_mnSpin; }
const float* armory_mn_pts(int* n) { *n = (int)(armory::s_mnPts.size() / 3); return armory::s_mnPts.data(); }
namespace armory {
static bool mn_held_any() { if (g_isInGame && *g_isInGame) return ::armory_mn_game_hand(0) || ::armory_mn_game_hand(1); return mn_obj(s_held[0]) || mn_obj(s_held[1]); }
static void sn_use1346(bool mn) { if (mn == ::g_snMn) return; ::g_snMn = mn;   /* the sniper's magsys reads the Mosin's bolt, charger seat, port and bolt finger key while a Mosin is drawn or held */
    static double lg; if (now_s() - lg > 3.0) { lg = now_s(); LOG("MPVR_MOSIN_DEV1346: the sniper's magazine / bolt system now reads %s", mn ? "THE MOSIN (its bolt, the charger from above, finger key 80)" : "the sniper"); } }
}   /* namespace armory */
