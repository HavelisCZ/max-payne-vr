// MPVR_CALPROF_DEV1358: the weapon calibration per hands model (0 ORIGINAL = your hands, 1 FPS ARMS, 2 MAX BODY), on the user's wish: changing
// one model's never touches another's. The calibration files (fingers, finger sizes, curls, foregrip, the weapons' place in the hand incl. the left
// hand's own and the added weapons' own, ITEM GRIP) always hold the CURRENT model's set; when the model changes (VR menu, the settings board, any
// way) that set is kept in <root>/mpvr_calprof_<old>.bin and the new model's set is read from mpvr_calprof_<new>.bin (the first time it does not
// exist: the new model starts as a copy of the current one and is its own from then), then the normal files are written. The hand calibration
// (mpvr_handcal.txt) already had a table per model. Which model the normal files hold: <root>/mpvr_calprof_cur.txt. Log MPVR_CALPROF_DEV1358.
namespace calprof1358 {
struct Sec { const char* name; void* p; size_t n; };
static int secs(Sec* s) { using namespace fpsarms; int n = 0;
    s[n++] = {"fpTab", fpTab, sizeof fpTab}; s[n++] = {"wsz", wsz, sizeof wsz}; s[n++] = {"wszS", wszS, sizeof wszS}; s[n++] = {"fsz", fsz, sizeof fsz};
    s[n++] = {"fcTab", fcTab, sizeof fcTab}; s[n++] = {"fcHas", fcHas1210, sizeof fcHas1210}; s[n++] = {"fgL", fgL, sizeof fgL}; s[n++] = {"fgSet", fgSet, sizeof fgSet};
    s[n++] = {"repCal", g_repCal, sizeof g_repCal}; s[n++] = {"repCalL", g_repCalL, sizeof g_repCalL}; s[n++] = {"repLOwn", g_repLOwn, sizeof g_repLOwn}; s[n++] = {"itemGrip", g_itemGrip, sizeof g_itemGrip};
    s[n++] = {"calAnton", armory_anton_cal(), 24}; s[n++] = {"calStk", armory_stk_cal(), 24}; s[n++] = {"calDbl", armory_dbl_cal(), 24}; s[n++] = {"calMn", armory_mn_cal(), 24};
    s[n++] = {"calWd", armory_wd_cal(), 24}; s[n++] = {"calRev", armory_rev_cal(), 24}; s[n++] = {"calFlint", armory_flint_cal(), 24}; s[n++] = {"calAkm", armory_akm_cal(), 24}; s[n++] = {"calGb", armory_gb_cal(), 24}; s[n++] = {"calGd", armory_gd_cal(), 24}; s[n++] = {"calGi", armory_gi_cal(), 24}; s[n++] = {"calGc", armory_gc_cal(), 24}; s[n++] = {"calGs", armory_gs_cal(), 24}; s[n++] = {"calGq", armory_gq_cal(), 24}; s[n++] = {"calMb", armory_msb_cal(), 24}; s[n++] = {"calGz", armory_gz_cal(), 24}; s[n++] = {"calGy", armory_gy_cal(), 24}; s[n++] = {"calGj", armory_gj_cal(), 24};   /* MPVR_GAME_DEAGLE_DEV1372 */   /* MPVR_GAME_BERETTA_DEV1371 */
    return n; }
static uint32_t sum(const void* p, size_t n) { uint32_t h = 2166136261u; for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t*)p)[i]) * 16777619u; return h; }
static void path(char* b, size_t n, const char* what) { snprintf(b, n, "%s/mpvr_calprof_%s", g_root, what); }
static void load_all() { using namespace fpsarms;   /* every table read from its file before anything is kept or replaced */
    if (!fpLoaded) { fpLoaded = true; fp_io(false); } if (!fgLoaded) { fgLoaded = true; fg_io(false); } if (!fcLoaded) fc_sync(); if (!g_igLoaded) itemgrip_io(false); if (!armory::s_loaded) armory::load(); }
static bool keep(int m) { Sec s[32]; const int n = secs(s); char p[700], t[710]; char w[8]; snprintf(w, sizeof w, m >= 10 ? "u%d.bin" : "%d.bin", m >= 10 ? m - 10 : m); path(p, sizeof p, w); snprintf(t, sizeof t, "%s.tmp", p);
    FILE* f = fopen(t, "wb"); if (!f) return false; fwrite("MPVRCPF1", 1, 8, f); const uint32_t c = (uint32_t)n; fwrite(&c, 4, 1, f);
    uint32_t all = 0; for (int i = 0; i < n; i++) { char nm[16] = {0}; strncpy(nm, s[i].name, 15); const uint32_t sz = (uint32_t)s[i].n; fwrite(nm, 1, 16, f); fwrite(&sz, 4, 1, f); fwrite(s[i].p, 1, s[i].n, f); all ^= sum(s[i].p, s[i].n) + i; }
    fclose(f); rename(t, p); LOG("MPVR_CALPROF_DEV1358: model %d's calibration kept in %s (%d parts, sum %08x)", m, p, n, all); return true; }
static int take(int m) {   /* 1 read, 0 none yet (the new model starts as a copy), -1 a broken file (nothing changed) */
    Sec s[32]; const int n = secs(s); char p[700]; char w[8]; snprintf(w, sizeof w, m >= 10 ? "u%d.bin" : "%d.bin", m >= 10 ? m - 10 : m); path(p, sizeof p, w); FILE* f = fopen(p, "rb"); if (!f) return 0;
    char mg[8]; uint32_t c = 0; if (fread(mg, 1, 8, f) != 8 || memcmp(mg, "MPVRCPF1", 8) || fread(&c, 4, 1, f) != 1 || c > 64) { fclose(f); LOG("MPVR_CALPROF_DEV1358: %s broken: model %d keeps the current calibration", p, m); return -1; }
    std::vector<uint8_t> buf; int got = 0, odd = 0;
    for (uint32_t i = 0; i < c; i++) { char nm[16]; uint32_t sz = 0; if (fread(nm, 1, 16, f) != 16 || fread(&sz, 4, 1, f) != 1 || sz > (64u << 20)) break; nm[15] = 0; buf.resize(sz); if (sz && fread(buf.data(), 1, sz, f) != sz) break;
        bool hit = false; for (int k = 0; k < n; k++) if (!strcmp(s[k].name, nm)) { hit = true; if (s[k].n == sz) { memcpy(s[k].p, buf.data(), sz); got++; } else if (sz > 0 && sz < s[k].n) { memcpy(s[k].p, buf.data(), sz); got++; LOG("MPVR_CALPROF_GROW_DEV1371: part %s of model %d kept with %u bytes, now %zu (more keys): its first %u bytes taken, the new keys stay as they are", nm, m, sz, s[k].n, sz); } else { odd++; LOG("MPVR_CALPROF_DEV1358: part %s of model %d has %u bytes, now %zu: that part stays as it is", nm, m, sz, s[k].n); } }
        if (!hit) odd++; }
    fclose(f); LOG("MPVR_CALPROF_DEV1358: model %d's calibration read from %s (%d parts, %d left as they were)", m, p, got, odd); return 1; }
static void write_files() { using namespace fpsarms;   /* the normal files now hold the new model's set */
    fp_io(true); fg_io(true); fgSave = 0;
    { char p[600]; snprintf(p, sizeof p, "%s/mpvr_fingers.txt", g_root); FILE* f = fopen(p, "w"); if (f) { for (int i = 0; i < FP_KEYS; i++) { fprintf(f, "%d", i); for (float v : fcTab[i]) fprintf(f, " %g", v); fprintf(f, "\n"); } fclose(f); } fcSave = 0; }
    fcW = -1; apRp[0] = apRp[1] = -1; itemgrip_io(true); armory_save_cal(); armory::save(); rep_cal_rows(1); }
static void set_cur(int m) { char p[700]; path(p, sizeof p, "cur.txt"); if (FILE* f = fopen(p, "w")) { fprintf(f, "%d\n", m); fclose(f); } }
static int get_cur() { char p[700]; path(p, sizeof p, "cur.txt"); int m = -1; if (FILE* f = fopen(p, "r")) { if (fscanf(f, "%d", &m) != 1) m = -1; fclose(f); } return m >= 0 && m <= 2 ? m : -1; }
}  // namespace calprof1358
void calprof_tick1358() {   /* every frame (menu and game) */
    using namespace calprof1358; static int cur = -2; static double t0 = -1.0; const double tn = now_s(); if (t0 < 0.0) t0 = tn; if (tn - t0 < 3.0) return;
    const int m = g_handsModel > 1.5f ? 2 : g_handsModel > 0.5f ? 1 : 0;
    if (cur == -2) { cur = get_cur(); if (cur < 0) { cur = m; set_cur(m); LOG("MPVR_CALPROF_DEV1358: first start: the calibration files are model %d's (%s)", m, m == 2 ? "MAX BODY" : m == 1 ? "FPS ARMS" : "ORIGINAL"); return; } }
    if (m == cur || ::g_fedOn > 0.5f) return;   /* never while the finger editor is on: switched once it is off */
    load_all(); if (!keep(cur)) { LOG("MPVR_CALPROF_DEV1358: model %d's set could not be kept: no switch, the files stay", cur); cur = m; set_cur(m); return; }
    const int r = take(m); if (r == 0) { keep(m); LOG("MPVR_CALPROF_DEV1358: model %d has no set yet: it starts as a copy of model %d's and is its own from now", m, cur); }
    write_files(); LOG("MPVR_CALPROF_DEV1358: hands model %d -> %d (%s): its own weapon calibration in use, model %d's kept apart", cur, m, m == 2 ? "MAX BODY" : m == 1 ? "FPS ARMS" : "ORIGINAL", cur); cur = m; set_cur(m); }

/* MPVR_CAL_PROFILE_DEV1503: the player's own calibration profiles 1..3 (settings board, CALIBRATION, FINGER PROFILE): SAVE N keeps everything,
   LOAD N switches to it at once. The tables above (fingers, sizes, curls, foregrip, weapons, ITEM GRIP) in mpvr_calprof_uN.bin, the grasp files as copies. */
extern float g_hsAdj1503; void holster_adjust_reset1503();
namespace calprof1358 {
static const char* const kUF1503[] = {"mpvr_handcal.txt", "mpvr_shellpalm.txt", "mpvr_wacc_grip.txt", "mpvr_propgrip1431.txt", "mpvr_bookpalm.txt", "mpvr_case_grip.txt",
    "mpvr_magpalm.txt", "mpvr_magpalm_akm.txt", "mpvr_magpalm_col.txt", "mpvr_magpalm_de.txt", "mpvr_magpalm_gb.txt", "mpvr_magpalm_gc.txt", "mpvr_magpalm_gd.txt", "mpvr_magpalm_gi.txt",
    "mpvr_magpalm_gs.txt", "mpvr_magpalm_mn.txt", "mpvr_magpalm_sni.txt", "mpvr_magpalm_uzi.txt", "mpvr_magpalm_wd.txt", "mpvr_vmuz.txt", "mpvr_vmuzcal1390.txt", "mpvr_shot_calibration.txt", "mpvr_case_back.txt"};
static int s_user1503 = -2;
static bool cpy1503(const char* a, const char* b) { FILE* f = fopen(a, "rb"); if (!f) return false; std::vector<char> d; char t[4096]; size_t n; while ((n = fread(t, 1, sizeof t, f)) > 0) d.insert(d.end(), t, t + n); fclose(f);
    char tmp[760]; snprintf(tmp, sizeof tmp, "%s.tmp", b); FILE* g = fopen(tmp, "wb"); if (!g) return false; const bool ok = fwrite(d.data(), 1, d.size(), g) == d.size(); fclose(g); if (!ok) return false; rename(tmp, b); return true; }
static void ufile1503(char* o, size_t n, int u, const char* f) { snprintf(o, n, "%s/mpvr_calprof_u%d_%s", g_root, u, f); }
static int user_cur1503() { if (s_user1503 == -2) { s_user1503 = -1; char p[700]; path(p, sizeof p, "user.txt"); if (FILE* f = fopen(p, "r")) { if (fscanf(f, "%d", &s_user1503) != 1 || s_user1503 < 1 || s_user1503 > 3) s_user1503 = -1; fclose(f); } } return s_user1503; }
static void user_set1503(int u) { s_user1503 = u; char p[700]; path(p, sizeof p, "user.txt"); if (FILE* f = fopen(p, "w")) { fprintf(f, "%d\n", u); fclose(f); } }
}  // namespace calprof1358
static const char* calprof_user1503(int u, bool load) { using namespace calprof1358; static char b[128];
    load_all();
    if (!load) { write_files(); const bool ok = keep(10 + u); int nf = 0; for (const char* f : kUF1503) { char a[700], d[760]; snprintf(a, sizeof a, "%s/%s", g_root, f); ufile1503(d, sizeof d, u, f); if (cpy1503(a, d)) nf++; }
        if (ok) user_set1503(u); snprintf(b, sizeof b, ok ? "FINGER PROFILE %d SAVED (ALL CALIBRATION)" : "FINGER PROFILE %d: SAVE FAILED", u);
        LOG("MPVR_CAL_PROFILE_DEV1503: SAVE %d: tables %s, %d grasp files copied", u, ok ? "kept" : "NOT kept", nf); return b; }
    const int r = take(10 + u); if (r <= 0) { snprintf(b, sizeof b, r < 0 ? "FINGER PROFILE %d IS BROKEN: NOTHING CHANGED" : "FINGER PROFILE %d IS EMPTY: SAVE IT FIRST", u); LOG("MPVR_CAL_PROFILE_DEV1503: LOAD %d: %s", u, r < 0 ? "broken file, nothing changed" : "no profile yet, nothing changed"); return b; }
    write_files(); int nf = 0; for (const char* f : kUF1503) { char a[700], d[760]; snprintf(a, sizeof a, "%s/%s", g_root, f); ufile1503(d, sizeof d, u, f); if (cpy1503(d, a)) nf++; }
    fpsarms::hcLoaded = false; fpsarms::hcSave = 0; magsys::s_shpLd = false; memset(magsys::s_palmLdP, 0, sizeof magsys::s_palmLdP); wacc::s_gripLd = false; painkillers::s_pgLd1431 = false; menu_books::s_bcLd = false; armory::s_caseGripLd = false;
    user_set1503(u); snprintf(b, sizeof b, "FINGER PROFILE %d LOADED: IN USE NOW", u); LOG("MPVR_CAL_PROFILE_DEV1503: LOAD %d: tables read, %d grasp files back, every grasp read again", u, nf); return b; }
const char* cal_row1503(int r, int k) { static char b[160];   /* the settings board, CALIBRATION rows 2 / 3 */
    if (r == 2) { if (k < 0 || k > 5) { snprintf(b, sizeof b, "FINGER PROFILE: SAVE = KEEP THE CALIBRATION, LOAD = SWITCH TO IT"); return b; } return calprof_user1503(k / 2 + 1, (k & 1) != 0); }
    if (r == 3) { if (k < 0 || k > 2) { snprintf(b, sizeof b, "HOLSTERS BY HAND: ON = ALL HOLSTERS, BELT ITEMS, DISCMAN, AMMO SHOWN: GRIP ONE AND MOVE IT"   /* MPVR_HOLSTER_PLACE_1273 */); return b; }
        if (k == 2) { holster_adjust_reset1503(); g_hsAdj1503 = 0.f; armory::s_caseBackOk1321[0] = armory::s_caseBackOk1321[1] = false; armory::case_back_io1321(true);   /* MPVR_CASE_SEAT_LOCK_1276 */ snprintf(b, sizeof b, "HOLSTERS AND BELT SLOTS BACK ON THEIR PLACES (SAVED)"); }
        else { g_hsAdj1503 = (float)k; snprintf(b, sizeof b, k ? "HOLSTERS BY HAND ON: GRIP A HOLSTER / BELT SLOT, MOVE IT, LET GO = SAVED" : "HOLSTERS BY HAND OFF"); }
        LOG("MPVR_HOLSTER_HAND_DEV1503: board: %s", b); return b; }
    if (r == 4) { static double armT = -10.0; const double t = now_s();   /* MPVR_BOARD_RESTORE_1230 */
        if (k < 0) { snprintf(b, sizeof b, "RESTORE: PRESS TWICE = THE GAME FRESH: WEAPONS, HOLSTERS, GRIPS, FINGERS, HANDS, BODY"   /* MPVR_FRESH_RESTORE_1277 */); return b; }
        if (t - armT > 6.0) { armT = t; snprintf(b, sizeof b, "PRESS AGAIN: ALL CALIBRATION BACK TO DEFAULT (THE GAME CLOSES)"); LOG("MPVR_BOARD_RESTORE_1230: armed (press again within 6 s)"); return b; }
        int bundle_calrestore1220(const char*); const int w = bundle_calrestore1220(g_root); if (w <= 0) { snprintf(b, sizeof b, "RESTORE FAILED (NOTHING CHANGED)"); LOG("MPVR_BOARD_RESTORE_1230: FAILED"); return b; }
        LOG("MPVR_BOARD_RESTORE_1230: %d calibration files back to default, the game closes: start it again", w); _exit(0); }
    return ""; }
int cal_row_val1503(int r) { if (r == 2) { const int u = calprof1358::user_cur1503(); return u > 0 ? (u - 1) * 2 + 1 : -1; } if (r == 3) return g_hsAdj1503 > 0.5f ? 1 : 0; return -1; }
