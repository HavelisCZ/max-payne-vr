/* MPVR_MOSSBERG_DEV1472: the black Mossberg 590A1 (Sketchfab, Servaretur, CC BY; patch/mossberg/mb_convert.py: in the HD manual pump's frame) as its own weapon
   on the manual pump (rp 9, variant 18): its own model, forend (pumped by the manual pump's manual reload), trigger, calibration (mpvr_mb_cal.txt + mpvr_mb_spin.txt),
   finger key 104, muzzle row 17, cabinet pose 32; the shells are the manual pump's. Made from the game pump module. Log MPVR_MOSSBERG_DEV1472. */
namespace armory {
static GLuint s_msbVao, s_msbVbo, s_msbTex; static int s_msbN, s_msbTry, s_msbPart[3]; static std::vector<float> s_msbPts;
static float s_msbMuzP[3] = {0.f, 0.02f, -0.4f}, s_msbTrig[2] = {-0.03f, -0.1f};   /* the muzzle, the trigger's pivot (y z) */
static const float kMsbAnchor[3] = {0.f, -0.050f, -0.120f};   /* the grip: drawn 1:1 about it */
static bool msb_ready() { if (s_msbN > 0) return true; if (s_msbTry > 2) return false; s_msbTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/msb_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[300]; while (fgets(ln, sizeof ln, f)) { float a, b, c;
            if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d", s_msbPart, s_msbPart + 1, s_msbPart + 2) == 3;
            else if (sscanf(ln, "muzzle %f %f %f", &a, &b, &c) == 3) { s_msbMuzP[0] = a; s_msbMuzP[1] = b; s_msbMuzP[2] = c; }
            else if (sscanf(ln, "trigger %f %f", &a, &b) == 2) { s_msbTrig[0] = a; s_msbTrig[1] = b; }
            else if (sscanf(ln, "hinge %f %f", &a, &b) == 2) { ::g_msbHinge[0] = a; ::g_msbHinge[1] = b; }
            else if (sscanf(ln, "ch0 %f %f %f", &a, &b, &c) == 3) { ::g_msbCh[0][0] = a; ::g_msbCh[0][1] = b; ::g_msbCh[0][2] = c; }
            else if (sscanf(ln, "ch1 %f %f %f", &a, &b, &c) == 3) { ::g_msbCh[1][0] = a; ::g_msbCh[1][1] = b; ::g_msbCh[1][2] = c; } } fclose(f); }
    if (!okp) { LOG("MPVR_MOSSBERG_DEV1472: %s missing", p); return false; }
    snprintf(p, sizeof p, "%s/ragnarock/msb_2048.mphair", g_root); FILE* f = fopen(p, "rb");   /* our own model in the APK */
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 200000 || !h[1] || h[1] > 200000 || h[2] < 64 || h[2] > 4096 || h[3] < 64 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_MOSSBERG_DEV1472: %s missing or bad", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) { LOG("MPVR_MOSSBERG_DEV1472: %s short", p); return false; }
    if (s_msbPart[0] + s_msbPart[1] + s_msbPart[2] != (int)h[1] || s_msbPart[0] <= 0) { LOG("MPVR_MOSSBERG_DEV1472: the parts do not match the model (%d %d %d vs %u)", s_msbPart[0], s_msbPart[1], s_msbPart[2], h[1]); return false; }
    for (uint32_t i = 0; i < h[1]; i++) if (idx[i] >= h[0]) { LOG("MPVR_MOSSBERG_DEV1472: a bad index"); return false; }
    s_msbPts.clear(); { std::vector<uint8_t> seen(h[0], 0); for (int i = 0; i < s_msbPart[0]; i++) seen[idx[i]] = 1; for (uint32_t i = 0; i < h[0]; i++) if (seen[i]) s_msbPts.insert(s_msbPts.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 3); }   /* the finger wrap: the frame */
    std::vector<float> v; v.reserve((size_t)h[1] * 11);
    for (uint32_t i = 0; i < h[1]; i++) { const float* s = &iv[(size_t)idx[i] * 8]; v.insert(v.end(), s, s + 8); v.push_back(0.f); v.push_back(0.f); v.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    glGenVertexArrays(1, &s_msbVao); glGenBuffers(1, &s_msbVbo); own_bind1323(s_msbVao); glBindBuffer(GL_ARRAY_BUFFER, s_msbVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32);
    GLuint t = 0; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    s_msbTex = t; glBindTexture(GL_TEXTURE_2D, pTex); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); s_msbN = (int)h[1];
    LOG("MPVR_MOSSBERG_DEV1472: the Mossberg 590A1 loaded (%s, MPVR_GAME_TEX_DEV1375 the uv v = the image row, texture %u x %u): frame %d, the forend %d, trigger %d triangles; muzzle z %.3f",
        p, h[2], h[3], s_msbPart[0] / 3, s_msbPart[1] / 3, s_msbPart[2] / 3, s_msbMuzP[2]); return true; }
static void msb_fix(float*) { }   /* MPVR_MOSSBERG_SCALE_DEV1473: 1:1 like the brown manual pump: its calibration matrix as it is (its scale too) */
static void msb_part(int p, const float* mm) { if (p < 0 || p > 2 || s_msbPart[p] <= 0) return; int f = 0; for (int i = 0; i < p; i++) f += s_msbPart[i]; glUniformMatrix4fv(u_m, 1, GL_FALSE, mm); glDrawArrays(GL_TRIANGLES, f, s_msbPart[p]); }
static void msb_log(const char* st, int G, int obj, const float* m, bool mv, bool wm) { static const char* last[8]; static double t[8]; int k = 0; for (; k < 8; k++) if (last[k] == st || !last[k]) break; if (k == 8) k = 0; last[k] = st; if (now_s() - t[k] < 3.0) return; t[k] = now_s();
    LOG("MPVR_MOSSBERG_DEV1472: drawn as THE MOSSBERG 590A1 (own model): %s, hand %d, obj %d (id %d), at %.2f %.2f %.2f, the forend %s, the manual pump's reload parts %s", st, G, obj, obj >= 0 && obj < (int)s_obj.size() ? s_obj[obj].id : -1, m[12], m[13], m[14], mv ? "MOVED" : "home", wm ? "drawn with it" : "by the game after it"); }
static void msb_draw(const float* m0, int G, int obj, bool withMag, const char* st) { OwnLodEnd1321 le1374_;   /* MPVR_OWN_LOD_DEV1321 */
    if (!msb_ready()) return; float m[16]; memcpy(m, m0, 64); msb_fix(m); const bool hv = G == 0 || G == 1;
    glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); sld_set(0, m, nullptr); rem_fin_off(); if (u_fin >= 0) glUniform4f(u_fin, 10.f, 0.f, 0.f, 1.f);
    own_bind1323(s_msbVao); glBindTexture(GL_TEXTURE_2D, s_msbTex);
    msb_part(0, m);
    float so[16]; memcpy(so, m, 64); bool mv = false; const int sh1473 = hv ? G : s_msbSlideH; s_msbSlideH = -1; if (obj >= 0 || hv) mv = ::magsys_slide_m(sh1473, obj >= 0 ? obj : -2, m, so);   /* the manual pump's reload: the forend pumped back by the support hand */
    msb_part(1, mv ? so : m); msb_log(st, G, obj, m, mv, withMag);
    { float pl = 0.f; if (hv) { HostInput in; host_get_input(&in); pl = fmaxf(0.f, fminf(1.f, in.axes[G ? 5 : 4])); } float mt[16]; wd_rx(m, -13.f * pl, s_msbTrig[0], s_msbTrig[1], mt); msb_part(2, mt); }   /* the trigger with the hand's trigger */
    rem_fin_off(); glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
    if (hv) own_mr1411(9, m);   /* MPVR_OWN_MR_DEV1411 */   /* the finger wrap fits the drawn game pump shotgun */
    if (withMag) ::magsys_draw_mv(9, m, sh1473, obj);   /* the manual pump's reload parts (shells in the chambers, the handle's place) */
    own_bind1323(s_msbVao); }
static void msb_muz_init(float* o) {   /* its muzzle row: from its own muzzle (the model) over the game model's muzzle, once */
    const float* gm = fire::muzzle(5); if (!gm || !msb_ready()) { memcpy(o, g_repMuz[9], 12); return; }
    float C[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; { const int sh = s_calHand; s_calHand = -1; s_calOverride = g_msbCal; rem_cal(C, 9); s_calOverride = nullptr; s_calHand = sh; } msb_fix(C);
    float w[3]; for (int k = 0; k < 3; k++) w[k] = C[k] * s_msbMuzP[0] + C[4 + k] * s_msbMuzP[1] + C[8 + k] * s_msbMuzP[2] + C[12 + k];
    o[0] = (w[0] - gm[0]) * 100.f; o[1] = (w[1] - gm[1]) * 100.f; o[2] = -(w[2] - gm[2]) * 100.f; LOG("MPVR_MOSSBERG_DEV1472: its own muzzle row from the model: %.2f %.2f %.2f cm (the manual pump's %.2f %.2f %.2f)", o[0], o[1], o[2], g_repMuz[9][0], g_repMuz[9][1], g_repMuz[9][2]); }
}   /* namespace armory */
bool armory_msb_obj(int i) { return armory::msb_obj(i); }
bool armory_msb_game_hand(int h) { if (!(g_isInGame && *g_isInGame) || h < 0 || h > 1 || ::holster_hand_var1257(h) != 18) return false; const int k = ::gun_hand_key(h); return (k == 5); }   /* the Mossberg in THIS hand (the game) */
bool armory_msb_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_msb_game_hand(h); return msb_obj(s_held[h]) && !s_front[h]; }
float* armory_msb_cal() { armory::msb_cal(); return armory::g_msbCal; }
float* armory_msb_spin() { armory::msb_cal(); return armory::g_msbSpin; }
const float* armory_msb_pts(int* n) { *n = (int)(armory::s_msbPts.size() / 3); return armory::s_msbPts.data(); }
