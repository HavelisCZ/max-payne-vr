#include <map>
/* MPVR_REVOLVER_DEV1246: the .357 revolver (the user's GLB, -Arthur-, CC BY 4.0): an added weapon on the Deagle (key 3, variant 4), its own
   model, its own calibration of everything (own slot RV_OWN in every table, the flintlock's way), its own sounds. Phase 1: the double action:
   the trigger turns the cylinder 45 deg, cocks and drops the hammer: a live round fires, its case stays in the cylinder; an empty / spent
   chamber clicks. 8 chambers. The crane (swing-out) and the loading come in phase 2. Log MPVR_REVOLVER_DEV1246. Included in armory.h. */
bool holster_new1521(int ev, int hand);   /* MPVR_NEW_SOUNDS_DEV1521 */ bool armory_rev_game_hand(int h); void magsys_rev_cases(int G, const float* M, int n); void magsys_rev_live(int G, const float* M, int n); void magsys_rev_at1308(int G, const float* M, const float* lp, bool live); void holster_rev_spin(int hand);   /* DEV1247 */ void holster_pistol_snd(int which, int hand);   /* DEV1248 */ bool magsys_ammo_in_hand_mv(int h);   /* DEV1255 */
namespace armory {
struct RevSt { int ch[8] = {1, 1, 1, 1, 1, 1, 1, 1}; float rot = 0.f, rotT = 0.f, ham = 0.f, crane = 0.f; bool open = false; float spinV = 0.f; double openT = -10.0, btnT = -10.0;   /* DEV1247: the crane, the spin */ double fireT = -10.0; bool fired[2] = {false, false}; float trig[2] = {0.f, 0.f}; };
static std::vector<float> s_rvPts;   /* DEV1252: its own surface for the finger wrap */ static RevSt s_rv; static GLuint s_rvVao, s_rvVbo, s_rvTex; static int s_rvN, s_rvTry, s_rvPart[21]; static float s_rvPiv[4][3], s_rvAng[8], s_rvChC1308[8][3]; static bool s_rvChOk1308; static int s_rvG = -1; static float s_rvM[16]; static double s_rvT = -10.0;
static std::map<int, RevSt> s_rvAll1522; static int s_rvCur1522 = -1; static float s_rvMh1522[2][16]; static double s_rvTh1522[2] = {-10.0, -10.0};   /* MPVR_REV_OWN_DEV1522 */
static void rev_use1522(int slot) { if (slot < 0 || slot == s_rvCur1522) return; if (s_rvCur1522 >= 0) s_rvAll1522[s_rvCur1522] = s_rv; const auto it = s_rvAll1522.find(slot); s_rv = it != s_rvAll1522.end() ? it->second : RevSt(); const int was = s_rvCur1522; s_rvCur1522 = slot;
    static double lt; const double t = now_s(); if (t - lt > 2.0) { lt = t; int l = 0; for (int c : s_rv.ch) l += c == 1; LOG("MPVR_REV_OWN_DEV1522: revolver %s %d (was %d): its own cylinder: %d live, %s (%d revolvers known)", slot >= 1000 ? "GAME hand" : "object", slot >= 1000 ? slot - 1000 : slot, was, l, s_rv.open ? "OPEN" : "shut", (int)s_rvAll1522.size() + 1); } }
static bool rev_obj(int i);
static int rev_slot1522(int h) { if (h < 0 || h > 1) return -1; if (g_isInGame && *g_isInGame) return ::armory_rev_game_hand(h) ? 1000 + h : -1; return s_held[h] >= 0 && rev_obj(s_held[h]) && !s_front[h] ? s_held[h] : -1; }
static void rev_held1522() { int h = s_rvG; if (rev_slot1522(h) < 0) h = rev_slot1522(1) >= 0 ? 1 : 0; rev_use1522(rev_slot1522(h)); }
static int rev_top() { int best = 6; float bd = 1e9f; for (int k = 0; k < 8; k++) { float a = fmodf(s_rv.rotT + s_rvAng[k] - 90.f, 360.f); if (a < 0.f) a += 360.f; const float d = fminf(a, 360.f - a); if (d < bd) { bd = d; best = k; } } return best; }
static bool rev_ready() { if (s_rvN > 0) return true; if (s_rvTry > 2) return false; s_rvTry++;
    char p[700]; snprintf(p, sizeof p, "%s/ragnarock/revolver_parts.txt", g_root); bool okp = false;
    if (FILE* f = fopen(p, "r")) { char ln[400]; while (fgets(ln, sizeof ln, f)) { int* q = s_rvPart; if (!strncmp(ln, "parts ", 6)) okp = sscanf(ln + 6, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", q, q + 1, q + 2, q + 3, q + 4, q + 5, q + 6, q + 7, q + 8, q + 9, q + 10, q + 11, q + 12, q + 13, q + 14, q + 15, q + 16, q + 17, q + 18, q + 19, q + 20) == 21;
            char nm[32]; float a, b, c; if (sscanf(ln, "pivot %31s %f %f %f", nm, &a, &b, &c) == 4) { const int k = !strcmp(nm, "cyl") ? 0 : !strcmp(nm, "crane") ? 1 : !strcmp(nm, "hammer") ? 2 : 3; s_rvPiv[k][0] = a; s_rvPiv[k][1] = b; s_rvPiv[k][2] = c; }
            float* g = s_rvAng; if (!strncmp(ln, "chambers ", 9)) sscanf(ln + 9, "%f %f %f %f %f %f %f %f", g, g + 1, g + 2, g + 3, g + 4, g + 5, g + 6, g + 7); } fclose(f); }
    if (!okp) { LOG("MPVR_REVOLVER_DEV1246: %s missing", p); return false; }
    snprintf(p, sizeof p, "%s/ragnarock/revolver_2048.mphair", g_root); FILE* f = fopen(p, "rb"); if (!f) { snprintf(p, sizeof p, "%s/ragnarock/revolver_1024.mphair", g_root); f = fopen(p, "rb"); }
    char mg[8]; uint32_t h[5]; if (!f || fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPHAIR02", 8) || fread(h, 4, 5, f) != 5 || !h[0] || h[0] > 400000 || h[1] != h[0] || h[2] > 4096 || h[3] > 4096) { if (f) fclose(f); LOG("MPVR_REVOLVER_DEV1246: %s missing", p); return false; }
    std::vector<float> iv((size_t)h[0] * 8); std::vector<uint32_t> idx(h[1]); std::vector<uint8_t> tex((size_t)h[2] * h[3] * 4);
    const bool ok = fread(iv.data(), 32, h[0], f) == h[0] && fread(idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); fclose(f); if (!ok) return false;
    int tot = 0; for (int k = 0; k < 21; k++) tot += s_rvPart[k]; if (tot != (int)h[0]) { LOG("MPVR_REVOLVER_DEV1246: the parts do not match the model (%d vs %u)", tot, h[0]); return false; }
    s_rvPts.clear(); s_rvPts.reserve((size_t)(s_rvPart[0] + s_rvPart[2]) * 3); for (int i = 0; i < s_rvPart[0]; i++) s_rvPts.insert(s_rvPts.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 3);   /* DEV1252: the body = where the fingers wrap */
    { const int* P = s_rvPart; const int oc = P[0] + P[1] + P[2] + P[3] + P[4] + P[5] * 8; s_rvChOk1308 = P[13] > 0; for (int k = 0; k < 8 && s_rvChOk1308; k++) { double a[3] = {0, 0, 0}; for (int i = 0; i < P[13]; i++) for (int q = 0; q < 3; q++) a[q] += iv[(size_t)(oc + k * P[13] + i) * 8 + q]; for (int q = 0; q < 3; q++) s_rvChC1308[k][q] = (float)(a[q] / P[13]); }   /* MPVR_REVOLVER_DROP_DEV1308: each chamber's case centre */
      LOG("MPVR_REVOLVER_DROP_DEV1308: chamber 0 at %.3f %.3f %.3f, chamber 4 at %.3f %.3f %.3f", s_rvChC1308[0][0], s_rvChC1308[0][1], s_rvChC1308[0][2], s_rvChC1308[4][0], s_rvChC1308[4][1], s_rvChC1308[4][2]); }
    std::vector<float> v; v.reserve((size_t)h[0] * 11); for (uint32_t i = 0; i < h[0]; i++) { v.insert(v.end(), &iv[(size_t)i * 8], &iv[(size_t)i * 8] + 8); v.push_back(0.f); v.push_back(0.f); v.push_back(0.f); }
    GLint pVao, pArr, pTex; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    glGenVertexArrays(1, &s_rvVao); glGenBuffers(1, &s_rvVbo); glGenTextures(1, &s_rvTex); own_bind1323(s_rvVao); glBindBuffer(GL_ARRAY_BUFFER, s_rvVbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (const void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 44, (const void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 44, (const void*)24); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 44, (const void*)32);
    glBindTexture(GL_TEXTURE_2D, s_rvTex); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data()); glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, pTex); own_bind1323(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr); s_rvN = (int)h[0];
    LOG("MPVR_REVOLVER_DEV1246: the revolver loaded (%s): %d triangles, cylinder pivot %.3f %.3f %.3f, the chamber under the hammer %d", p, s_rvN / 3, s_rvPiv[0][0], s_rvPiv[0][1], s_rvPiv[0][2], rev_top()); return true; }
static void rv_rot_z(const float* m, const float* pv, float deg, float* o) { const float a = deg * 0.0174533f, c = cosf(a), s = sinf(a); const float R[16] = {c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, pv[0] - (c * pv[0] - s * pv[1]), pv[1] - (s * pv[0] + c * pv[1]), 0, 1}; m_mul(m, R, o); }
static void rev_draw(const float* m0, int G, bool scene, int obj) { OwnLodEnd1321 le1321_;   /* MPVR_OWN_LOD_DEV1321 */   /* the revolver: body, the crane + the cylinder (turned), its rounds as their state, the hammer, the trigger; then its attachments */
    if (!rev_ready()) return; rev_use1522(obj >= 0 ? obj : rev_slot1522(G)); float m[16]; memcpy(m, m0, 64); for (int c = 0; c < 3; c++) { const float L = sqrtf(m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]); if (L > 1e-6f) for (int k = 0; k < 3; k++) m[c * 4 + k] /= L; }   /* 1:1, the model is in metres */
    const bool mir1250 = G == 0; GLint ff1250 = GL_CCW; if (mir1250) { for (int k = 0; k < 3; k++) m[k] = -m[k]; glGetIntegerv(GL_FRONT_FACE, &ff1250); glFrontFace(ff1250 == GL_CCW ? GL_CW : GL_CCW); }   /* DEV1250: in the LEFT hand a mirrored revolver: the cylinder swings out to the right, towards the right hand that loads it */
    rem_fin_off(); glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); own_bind1323(s_rvVao); glBindTexture(GL_TEXTURE_2D, s_rvTex); int o = 0; const int* P = s_rvPart;
    glUniformMatrix4fv(u_m, 1, GL_FALSE, m); own_draw1321(GL_TRIANGLES, o, P[0]); o += P[0];
    float mc[16]; rv_rot_z(m, s_rvPiv[1], s_rv.crane, mc); glUniformMatrix4fv(u_m, 1, GL_FALSE, mc); own_draw1321(GL_TRIANGLES, o, P[1]); o += P[1];   /* the crane (it swings out to the left) */
    float my[16]; rv_rot_z(mc, s_rvPiv[0], s_rv.rot, my); glUniformMatrix4fv(u_m, 1, GL_FALSE, my); own_draw1321(GL_TRIANGLES, o, P[2]); o += P[2];   /* the cylinder */
    const int ob = P[0] + P[1] + P[2] + P[3] + P[4], oc = ob + P[5] * 8; for (int k = 0; k < 8; k++) { if (s_rv.ch[k] == 1) own_draw1321(GL_TRIANGLES, ob + k * P[5], P[5]); if (s_rv.ch[k] >= 1) own_draw1321(GL_TRIANGLES, oc + k * P[13], P[13]); }   /* live: bullet + case, spent: the case */
    o += P[5] * 8 + P[13] * 8; (void)oc;
    float mh[16]; fl_rot_x(m, s_rvPiv[2], s_rv.ham, mh); glUniformMatrix4fv(u_m, 1, GL_FALSE, mh); own_draw1321(GL_TRIANGLES, P[0] + P[1] + P[2], P[3]);
    const float ta = G >= 0 && G < 2 ? -14.f * fminf(1.f, s_rv.trig[G]) : 0.f; float mt[16]; fl_rot_x(m, s_rvPiv[3], ta, mt); glUniformMatrix4fv(u_m, 1, GL_FALSE, mt); own_draw1321(GL_TRIANGLES, P[0] + P[1] + P[2] + P[3], P[4]);
    glUniformMatrix4fv(u_m, 1, GL_FALSE, m); (void)scene; if (G == 0 || G == 1) { memcpy(s_rvM, m, 64); s_rvT = now_s(); s_rvG = G; memcpy(s_rvMh1522[G], m, 64); s_rvTh1522[G] = s_rvT; own_mr1411(1, m);   /* MPVR_OWN_MR_DEV1411 */ }   /* DEV1252: the finger wrap fits the drawn revolver */
    ::wacc_on_gun(10, m, G, obj);   /* its attachments (the red dot, the flashlight) */ own_bind1323(s_rvVao); if (mir1250) glFrontFace((GLenum)ff1250); }
static int rev_live() { int l = 0; for (int c : s_rv.ch) l += c == 1; return l; }
static void rev_eject(int live1249) { int n = 0, nl = 0; float I[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}, A[16], B[16]; rv_rot_z(I, s_rvPiv[1], s_rv.crane, A); rv_rot_z(A, s_rvPiv[0], s_rv.rot, B);   /* MPVR_REVOLVER_DROP_DEV1308: each round out of its own chamber */
    for (int k = 0; k < 8; k++) { int& c = s_rv.ch[k]; const bool sp = c == 2, lv = c == 1 && live1249; if (!sp && !lv) continue; c = 0; (sp ? n : nl)++;
        if (s_rvChOk1308) { const float* q = s_rvChC1308[k]; float lp[3]; for (int j = 0; j < 3; j++) lp[j] = B[j] * q[0] + B[4 + j] * q[1] + B[8 + j] * q[2] + B[12 + j]; ::magsys_rev_at1308(s_rvG, s_rvM, lp, lv); } }
    if (n + nl > 0) { if (!s_rvChOk1308) { ::magsys_rev_cases(s_rvG, s_rvM, n); ::magsys_rev_live(s_rvG, s_rvM, nl); } ::host_haptic(40); } LOG("MPVR_REVOLVER_DEV1249: the muzzle up, the cylinder out: %d spent cases and %d live rounds fall out (%d live stay)", n, nl, rev_live()); }
static void rev_shut(int G, const char* how, float v) { s_rv.open = false; s_rv.spinV = 0.f; s_rv.rotT = roundf(s_rv.rot / 45.f) * 45.f; ::host_haptic(80); if (!::holster_new1521(8, G)) holster_menu_shot(4, G); LOG("MPVR_REVOLVER_DEV1247: %s (%.2f m/s): the cylinder clicks shut (%d live)", how, v, rev_live()); }
static void rev_crane_tick(const HostHand* hands, const HostInput& in, double tn, float dt) {   /* DEV1254: X / A held + a jerk TOWARDS the cylinder's side swings it out, the opposite jerk shuts it (a mirrored revolver in the left hand: the other side); the other hand at the cylinder (out or in) + its trigger + a jerk spins it the way of the jerk; the muzzle up with it out: the rounds fall */
    static float pv[2][3]; static double pt[2]; static bool bp[2]; static double lgT;
    const float ca = s_rv.open ? 92.f : 0.f; s_rv.crane += (ca - s_rv.crane) * fminf(1.f, dt * 18.f);
    if (fabsf(s_rv.spinV) > 1.f) { s_rv.rot += s_rv.spinV * dt; s_rv.rotT = s_rv.rot; s_rv.spinV *= expf(-dt * 1.6f); if (fabsf(s_rv.spinV) < 60.f) { s_rv.spinV = 0.f; s_rv.rotT = roundf(s_rv.rot / 45.f) * 45.f; } }
    const int G = s_rvG; if (G < 0 || G > 1 || tn - s_rvT > 0.3 || !hands[G].valid) return;
    const bool holds = (g_isInGame && *g_isInGame) ? ::armory_rev_game_hand(G) : (s_held[G] >= 0 && rev_obj(s_held[G]) && !s_front[G]); if (!holds) return;
    float v[3] = {0, 0, 0}; const double dtt = tn - pt[G]; if (dtt > 1e-3 && dtt < 0.1) for (int k = 0; k < 3; k++) v[k] = (hands[G].pos[k] - pv[G][k]) / (float)dtt; memcpy(pv[G], hands[G].pos, 12); pt[G] = tn;
    const float* q = hands[G].quat; const float x = q[0], y = q[1], z = q[2], w = q[3]; const float X[3] = {1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w)};   /* the controller's right */
    const float side = G == 0 ? 1.f : -1.f;   /* the cylinder's side: the right hand's revolver: its left (-X); the left hand's mirrored one: its right (+X) */
    const float toward = (v[0] * X[0] + v[1] * X[1] + v[2] * X[2]) * side;   /* + = a jerk towards the cylinder's side */
    const bool b = (in.buttons & (G == 1 ? 1u : 4u)) != 0, be = b && !bp[G]; bp[G] = b; if (b) s_rv.btnT = tn; if (be) ::holster_pistol_snd(0, G);   /* DEV1248: the release's click */
    { static double tog; if (b && tn - tog > 0.5) {
        if (!s_rv.open && toward > 1.0f) { tog = tn; s_rv.open = true; s_rv.openT = tn; s_rv.spinV = 0.f; s_rv.rotT = roundf(s_rv.rot / 45.f) * 45.f; ::host_haptic(60); if (!::holster_new1521(10, G)) holster_menu_sound(1, G); LOG("MPVR_REVOLVER_DEV1254: hand %d: X/A held + a jerk towards its side (%.2f m/s): the cylinder swings out (%d live)", G, toward, rev_live()); return; }
        if (s_rv.open && toward < -1.0f && tn - s_rv.openT > 0.4) { tog = tn; rev_shut(G, "X/A held + a jerk away from its side", -toward); return; }
        static double lj; const float sp = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (sp > 1.0f && tn - lj > 0.5) { lj = tn; LOG("MPVR_REVOLVER_DEV1254: hand %d: X/A held + a jerk %.2f m/s, %.2f towards the cylinder's side: %s", G, sp, toward, s_rv.open ? "out already (shut: the other way)" : "in (out: towards its side)"); } } }
    if (!b && s_rv.open && toward < -1.2f && tn - s_rv.openT > 0.4) { rev_shut(G, "a jerk away from its side, no X/A needed (MPVR_REVOLVER_SHUT_DEV1308)", -toward); return; }
    if (s_rv.open && s_rv.crane > 80.f) { float D[3] = {-s_rvM[8], -s_rvM[9], -s_rvM[10]}; const float dl = sqrtf(D[0] * D[0] + D[1] * D[1] + D[2] * D[2]) + 1e-9f; if (D[1] / dl > 0.75f) { bool any = false; for (int c : s_rv.ch) any |= c != 0; if (any) rev_eject(1); } }   /* the muzzle up: the rounds slide out */
    const int S = 1 - G; if (!hands[S].valid) return; static float sp[3]; static double st; float sv[3] = {0, 0, 0}; const double sdt = tn - st; if (sdt > 1e-3 && sdt < 0.1) for (int k = 0; k < 3; k++) sv[k] = (hands[S].pos[k] - sp[k]) / (float)sdt; memcpy(sp, hands[S].pos, 12); st = tn;
    float c[3]; { float mc[16]; rv_rot_z(s_rvM, s_rvPiv[1], s_rv.crane, mc); for (int k = 0; k < 3; k++) c[k] = mc[k] * s_rvPiv[0][0] + mc[4 + k] * s_rvPiv[0][1] + mc[8 + k] * s_rvPiv[0][2] + mc[12 + k]; }   /* the cylinder's centre, out or in (the drawn space) */
    float hs[3]; memcpy(hs, hands[S].pos, 12); float hsc[3]; cinemenu_rig::to_scene(hs, hsc); float d1 = 0.f, d2 = 0.f; for (int k = 0; k < 3; k++) { d1 += (hs[k] - c[k]) * (hs[k] - c[k]); d2 += (hsc[k] - c[k]) * (hsc[k] - c[k]); }
    const bool scn = d2 < d1; const float dd = sqrtf(fminf(d1, d2)); float hv[3], vv[3]; if (scn) { memcpy(hv, hsc, 12); cinemenu_rig::dir_to_scene(sv, vv); } else { memcpy(hv, hs, 12); memcpy(vv, sv, 12); }   /* the hand and its speed in the revolver's space */
    const float spd = sqrtf(vv[0] * vv[0] + vv[1] * vv[1] + vv[2] * vv[2]); const bool ammo1255 = ::magsys_ammo_in_hand_mv(S); const bool trg = in.axes[S ? 5 : 4] > 0.5f && !ammo1255;   /* DEV1255: not with rounds in that hand (its trigger holds them; loading turns one chamber only) */
    if (tn - lgT > 1.0 && dd < 0.15f) { lgT = tn; LOG("MPVR_REVOLVER_DEV1254: the other hand %.1f cm from the cylinder (%s), %.2f m/s, trigger %d", dd * 100.f, s_rv.open ? "out" : "in", spd, (int)trg); }
    if (dd < 0.09f && trg && spd > 0.6f && fabsf(s_rv.spinV) < 300.f) {   /* the spin: the way of the jerk round the cylinder's axis */
        float A[3] = {s_rvM[8], s_rvM[9], s_rvM[10]}; const float al = sqrtf(A[0] * A[0] + A[1] * A[1] + A[2] * A[2]) + 1e-9f; for (float& a : A) a /= al;
        const float r[3] = {hv[0] - c[0], hv[1] - c[1], hv[2] - c[2]}; const float cr[3] = {r[1] * vv[2] - r[2] * vv[1], r[2] * vv[0] - r[0] * vv[2], r[0] * vv[1] - r[1] * vv[0]};
        const float m3 = s_rvM[0] * (s_rvM[5] * s_rvM[10] - s_rvM[6] * s_rvM[9]) - s_rvM[4] * (s_rvM[1] * s_rvM[10] - s_rvM[2] * s_rvM[9]) + s_rvM[8] * (s_rvM[1] * s_rvM[6] - s_rvM[2] * s_rvM[5]);   /* mirrored (the left hand): the model turns the other way */
        const float rl = sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]) + 1e-3f, tang = (cr[0] * A[0] + cr[1] * A[1] + cr[2] * A[2]) / rl;   /* DEV1255: only the speed ROUND the cylinder counts */
        if (fabsf(tang) < 0.8f) { static double lt; if (tn - lt > 0.5) { lt = tn; LOG("MPVR_REVOLVER_DEV1255: hand %d (trigger) at the cylinder: %.2f m/s, only %.2f round it (0.80 to spin)", S, spd, tang); } }
        else { const float sg = (tang >= 0.f ? 1.f : -1.f) * (m3 < 0.f ? -1.f : 1.f);
        s_rv.spinV = sg * fminf(2400.f, fabsf(tang) * 1500.f); ::holster_rev_spin(S); ::host_haptic(30); LOG("MPVR_REVOLVER_DEV1255: hand %d (trigger) spins the cylinder %s (%.2f m/s round it, %s)", S, sg > 0.f ? "+" : "-", tang, s_rv.open ? "out" : "in"); return; } }
    if (s_rv.open && dd < 0.08f && !trg) { const float push = (sv[0] * X[0] + sv[1] * X[1] + sv[2] * X[2]) * -side; if (push > 0.9f && tn - s_rv.openT > 0.4) { rev_shut(G, "the other hand pushed it in", push); return; } } }
static void rev_tick(const HostHand* hands) {   /* once a frame: the cylinder turns, the hammer follows the trigger of the hand that holds it */
    (void)hands; static double last; const double tn = now_s(); const float dt = last > 0 ? fminf(0.05f, (float)(tn - last)) : 0.f; last = tn;
    HostInput in; host_get_input(&in); float tg = 0.f;
    for (int h = 0; h < 2; h++) { const bool holds = (g_isInGame && *g_isInGame) ? ::armory_rev_game_hand(h) : (s_held[h] >= 0 && rev_obj(s_held[h]) && !s_front[h]); s_rv.trig[h] = holds ? in.axes[h ? 5 : 4] : 0.f; if (holds) tg = fmaxf(tg, s_rv.trig[h]); if (s_rv.trig[h] < 0.3f) s_rv.fired[h] = false; }
    if (g_isInGame && *g_isInGame) for (int h = 0; h < 2; h++) if (::armory_rev_game_hand(h)) { const int c = ::gun_hand_clip1131(h, -1); if (c >= 0 && c < 1) ::gun_hand_clip1131(h, 1); }   /* the game Deagle: the cylinder decides */
    (void)tg; for (int h = 0; h < 2; h++) { const int sl = rev_slot1522(h); if (sl < 0) continue; rev_use1522(sl);   /* MPVR_REV_OWN_DEV1522: each held revolver ticks its own cylinder */
        s_rv.trig[h] = in.axes[h ? 5 : 4]; s_rv.trig[1 - h] = 0.f; if (s_rv.trig[h] < 0.3f) s_rv.fired[h] = false;
        const float d = s_rv.rotT - s_rv.rot; s_rv.rot += fabsf(d) < 0.5f ? d : d * fminf(1.f, dt * 30.f);
        s_rvG = h; memcpy(s_rvM, s_rvMh1522[h], 64); s_rvT = s_rvTh1522[h]; rev_crane_tick(hands, in, tn, dt);   /* DEV1247 */
        { static bool ck[2]; if (s_rv.trig[h] < 0.3f) ck[h] = false; else if (s_rv.trig[h] > 0.45f && !ck[h] && !s_rv.open && s_rv.crane < 2.f) { ck[h] = true; ::holster_new1521(9, h); } }   /* MPVR_NEW_SOUNDS_DEV1521: the hammer cocked */
        s_rv.ham = tn - s_rv.fireT < 0.12 ? 0.f : fminf(1.f, s_rv.trig[h] / 0.6f) * 34.f; } }
static bool rev_try_fire(int h) { rev_use1522(rev_slot1522(h));   /* the double action: the cylinder turns one chamber, the hammer falls on the chamber under it */
    if (s_rv.open || s_rv.crane > 2.f) return false;   /* DEV1247: the cylinder out */ s_rv.rotT -= 45.f; const int k = rev_top(); s_rv.fireT = now_s(); if (h >= 0 && h < 2) s_rv.fired[h] = true;
    if (s_rv.ch[k] == 1) { s_rv.ch[k] = 2; int live = 0; for (int c : s_rv.ch) live += c == 1; LOG("MPVR_REVOLVER_DEV1246: hand %d: chamber %d fires (%d live left)", h, k, live); return true; }
    holster_menu_sound(2, h); LOG("MPVR_REVOLVER_DEV1246: hand %d: chamber %d %s: click", h, k, s_rv.ch[k] == 2 ? "spent" : "empty"); return false; }
static int rev_top_w1512(float rotA) {   /* MPVR_REV_TOP_DEV1512: the chamber highest in the world (the crane open), else the model top */
    if (!s_rv.open || s_rv.crane < 60.f || now_s() - s_rvT > 0.3) return rev_top(); float mc[16], my[16]; rv_rot_z(s_rvM, s_rvPiv[1], s_rv.crane, mc); rv_rot_z(mc, s_rvPiv[0], rotA, my); int best = rev_top(); float by = -1e9f;
    for (int k = 0; k < 8; k++) { const float a = s_rvAng[k] * 0.0174533f, r = 0.0149f; const float l[3] = {s_rvPiv[0][0] + r * cosf(a), s_rvPiv[0][1] + r * sinf(a), s_rvPiv[0][2] + 0.024f}; const float y = my[1] * l[0] + my[5] * l[1] + my[9] * l[2] + my[13]; if (y > by) { by = y; best = k; } } return best; }
static bool rev_chamber_pt(float* p) {   /* DEV1247: the mouth of the chamber that takes the next round (its rear, the drawn space) */
    if (!s_rv.open || s_rv.crane < 60.f || now_s() - s_rvT > 0.3) return false; float mc[16], my[16]; rv_rot_z(s_rvM, s_rvPiv[1], s_rv.crane, mc); rv_rot_z(mc, s_rvPiv[0], s_rv.rot, my);
    const int k = rev_top_w1512(s_rv.rotT); const float a = s_rvAng[k] * 0.0174533f, r = 0.0149f; const float l[3] = {s_rvPiv[0][0] + r * cosf(a), s_rvPiv[0][1] + r * sinf(a), s_rvPiv[0][2] + 0.024f};
    for (int j = 0; j < 3; j++) p[j] = my[j] * l[0] + my[4 + j] * l[1] + my[8 + j] * l[2] + my[12 + j]; return true; }
static bool rev_load_one() {   /* DEV1247: a round into the empty chamber at the loading place; the cylinder turns one chamber on (the next one ready) */
    if (!s_rv.open) return false; for (int t = 0; t < 8; t++) { const int k = rev_top_w1512(s_rv.rotT); const float st1512 = s_rvG == 0 ? 45.f : -45.f; if (s_rv.ch[k] == 0) { s_rv.ch[k] = 1; s_rv.rotT += st1512; LOG("MPVR_REVOLVER_DEV1247 MPVR_REV_TOP_DEV1512: a round into the top chamber %d (%d live), the cylinder turns one chamber %s (the revolver in the %s hand)", k, rev_live(), s_rvG == 0 ? "+45" : "-45", s_rvG == 0 ? "left" : "right"); return true; } s_rv.rotT += st1512; s_rv.rot = s_rv.rotT; }
    LOG("MPVR_REVOLVER_DEV1247: no empty chamber (the spent cases out first: X/A)"); return false; }
static void rev_round_draw(const float* M) {   /* DEV1247: one .357 round (its case base at the origin, its nose to -Z) in the revolver's texture */
    if (!rev_ready()) return; const int* P = s_rvPart; const float a = s_rvAng[0] * 0.0174533f, r = 0.0149f; const float T[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -(s_rvPiv[0][0] + r * cosf(a)), -(s_rvPiv[0][1] + r * sinf(a)), -(s_rvPiv[0][2] + 0.0216f), 1};
    float m[16]; m_mul(M, T, m); rem_fin_off(); glUniform3f(u_tint, 1.f, 1.f, 1.f); glUniform1i(u_mode, 0); own_bind1323(s_rvVao); glBindTexture(GL_TEXTURE_2D, s_rvTex); glUniformMatrix4fv(u_m, 1, GL_FALSE, m);
    const int ob = P[0] + P[1] + P[2] + P[3] + P[4]; own_draw1321(GL_TRIANGLES, ob, P[5]); own_draw1321(GL_TRIANGLES, ob + P[5] * 8, P[13]); glUniformMatrix4fv(u_m, 1, GL_FALSE, M); }
static void rev_refill() { s_rvAll1522.clear(); for (int& c : s_rv.ch) c = 1; LOG("MPVR_REVOLVER_DEV1246: 8 rounds in the cylinder"); }
}   /* namespace armory */
bool armory_rev_obj(int i) { return armory::rev_obj(i); }
bool armory_rev_game_hand(int h) { return g_isInGame && *g_isInGame && h >= 0 && h < 2 && ::holster_hand_var1257(h) == 4 && ::gun_hand_key(h) == 3; }   /* DEV1257: the revolver in THIS hand */
bool armory_rev_hand(int h) { using namespace armory; if (h < 0 || h > 1) return false; if (g_isInGame && *g_isInGame) return armory_rev_game_hand(h); return rev_obj(s_held[h]) && !s_front[h]; }
float* armory_rev_cal() { armory::rev_cal(); return armory::g_revCal; }
bool armory_rev_try_fire(int h) { return armory::rev_try_fire(h); }
void armory_rev_refill() { armory::rev_refill(); }
bool armory_rev_chamber_pt(float* p) { armory::rev_held1522(); return armory::rev_chamber_pt(p); }   /* DEV1247 */
bool armory_rev_load_one(int G) { (void)G; armory::rev_held1522(); return armory::rev_load_one(); }
void armory_rev_refill_obj1522(int j) { armory::rev_use1522(j); armory::s_rv = armory::RevSt(); }
bool armory_rev_full1521() { armory::rev_held1522(); return armory::rev_live() >= 8; }   /* MPVR_NEW_SOUNDS_DEV1521 */
void armory_rev_round_draw(const float* M) { armory::rev_round_draw(M); }
int armory_rev_gun_hand() { return armory::s_rvG; }
bool armory_rev_open() { armory::rev_held1522(); return armory::s_rv.open; }
float* armory_rev_spin() { armory::rev_cal(); return armory::g_revSpin; }   /* DEV1249: its own spin pivot */
const float* armory_rev_pts(int* n) { *n = (int)(armory::s_rvPts.size() / 3); return armory::s_rvPts.data(); }   /* DEV1252 */
