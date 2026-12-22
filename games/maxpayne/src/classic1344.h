/* MPVR_CLASSIC_CAL_1344 (the user's order): MAX PAYNE CLASSIC has its own copy of the whole calibration (weapons, fingers, grips, hands, shoulders, MAX BODY, holsters, clothes):
   copied once from NIGHTMARE, separate from then on. The calibration files of <root> are read and written in <root>/mpvr_classic1344/ while CLASSIC runs: the linker sends every
   fopen / rename / remove / unlink / stat / access of this library through here (core.cmake --wrap), so no table can be forgotten. The settings rows: mpvr_settings_classic.txt. */
bool bundle_asset1227(const char* name, std::string* out);
extern "C" { FILE* __real_fopen(const char*, const char*); int __real_rename(const char*, const char*); int __real_remove(const char*); int __real_unlink(const char*); int __real_stat(const char*, struct stat*); int __real_access(const char*, int); }
bool classic_cal1344(const char* n) {   /* a calibration file's name (no folder) */
    if (strncmp(n, "mpvr_", 5) || strstr(n, "_classic") || strstr(n, "maxcap") || strstr(n, "scope_default") || strstr(n, "mirova")) return false;
    static const char* const k[] = {"finger", "handcal", "foregrip", "grip", "palm", "_cal", "calref", "calibration", "vmuz", "gmuz", "spin", "magprof", "slide", "front_", "item_hand", "armreach", "armsets", "whud", "wdhand", "mbarm", "mbody", "ammoicon", "ammorest", "ammo_radius",
        "ammomodels", "ammograb", "case_back", "case_lid", "aimref", "tv1338", "armory.txt", "fp_own", "fp_restore", "ig_own", "restore_grips", "restore_shotgun", "sword_fist", "sword_back", "wacc_mount", "dblmuz", "wdmuz", "msb_muz", "btns1426", "enemy_weapon", "molotov_v1"};
    for (const char* x : k) if (strstr(n, x)) return true; return false; }
static const char* cl_map1344(const char* p, char* b, size_t n) {   /* its place in CLASSIC, or p itself */
    if (!g_classic936 || !p || !g_root[0]) return p; const size_t r = strlen(g_root); if (strncmp(p, g_root, r) || p[r] != '/') return p; const char* f = p + r + 1; if (strchr(f, '/') || !classic_cal1344(f)) return p;
    snprintf(b, n, "%s/mpvr_classic1344/%s", g_root, f); return b; }
static void cl_gone1344(const char* m, bool gone) { char g[800]; snprintf(g, sizeof g, "%s.gone", m); if (gone) { if (FILE* f = __real_fopen(g, "w")) fclose(f); } else __real_remove(g); }
static const char* cl_read1344(const char* p, const char* m) { char g[800]; snprintf(g, sizeof g, "%s.gone", m); return m == p || __real_access(m, 0) == 0 || __real_access(g, 0) == 0 ? m : p; }   /* a file a later version brought: NIGHTMARE's, until CLASSIC writes its own */
extern "C" FILE* __wrap_fopen(const char* p, const char* mode) { char b[800]; const char* m = cl_map1344(p, b, sizeof b); if (m == p || !mode) return __real_fopen(p, mode);
    if (mode[0] == 'r' && !strchr(mode, '+')) return __real_fopen(cl_read1344(p, m), mode); FILE* f = __real_fopen(m, mode); if (f) cl_gone1344(m, false); return f; }
extern "C" int __wrap_rename(const char* a, const char* c) { char x[800], y[800]; const char* ma = cl_map1344(a, x, sizeof x); const char* mc = cl_map1344(c, y, sizeof y); const int r = __real_rename(ma, mc); if (!r) { if (ma != a) cl_gone1344(ma, true); if (mc != c) cl_gone1344(mc, false); } return r; }
static int cl_del1344(const char* p, int (*f)(const char*)) { char b[800]; const char* m = cl_map1344(p, b, sizeof b); const int r = f(m); if (m != p) cl_gone1344(m, true); return r; }
extern "C" int __wrap_remove(const char* p) { return cl_del1344(p, __real_remove); }
extern "C" int __wrap_unlink(const char* p) { return cl_del1344(p, __real_unlink); }
extern "C" int __wrap_stat(const char* p, struct stat* s) { char b[800]; const char* m = cl_map1344(p, b, sizeof b); return __real_stat(m == p ? p : cl_read1344(p, m), s); }
extern "C" int __wrap_access(const char* p, int a) { char b[800]; const char* m = cl_map1344(p, b, sizeof b); return __real_access(m == p ? p : cl_read1344(p, m), a); }
static bool cl_copy1344(const char* a, const char* c) { FILE* f = __real_fopen(a, "rb"); if (!f) return false; char t[800]; snprintf(t, sizeof t, "%s.part", c); FILE* o = __real_fopen(t, "wb"); if (!o) { fclose(f); return false; }
    static char buf[65536]; size_t n; bool ok = true; while ((n = fread(buf, 1, sizeof buf, f)) > 0) if (fwrite(buf, 1, n, o) != n) { ok = false; break; } fclose(f); ok = fclose(o) == 0 && ok; if (ok) ok = __real_rename(t, c) == 0; if (!ok) __real_remove(t); return ok; }
/* the settings rows: everything of the body, hands, weapons, holsters, comfort as in NIGHTMARE; only what makes CLASSIC classic stays its own */
static bool cl_own_key1344(const char* k) { static const char* const p[] = {"classic", "cutscenemode", "mainmenustyle", "menu", "mod", "music", "weaponsounds", "allsounds", "holstersounds", "dryfire", "uzireload", "resolution", "render", "msaa", "refreshrate", "sharpen", "perf", "house", "remtex",
        "hdtexture", "tex4k", "foveation", "dynres", "remmodel", "subtitle", "czech", "comic", "gamelanguage", "rag", "gore", "killcam", "rec", "chaptersopen", "secretopen", "firemenu", "dmbody", "midholster", "enc", "enfreeze", "roscoe", "board", "cfgver", "ce", "intro", "infbt", "home", "ararrange", "arracklock"};
    for (const char* x : p) if (!strncmp(k, x, strlen(x))) return true; return false; }
static void cl_settings1344(bool apk) {
    char p[700], t[720]; snprintf(p, sizeof p, "%s/mpvr_settings_classic.txt", g_root); std::string src, own; char l[512];
    if (!(apk && bundle_asset1227("mpvr_settings.txt", &src))) { char a[700]; snprintf(a, sizeof a, "%s/mpvr_settings.txt", g_root); if (FILE* f = __real_fopen(a, "r")) { while (fgets(l, sizeof l, f)) src += l; fclose(f); } } if (src.size() < 200) { LOG("MPVR_CLASSIC_CAL_1344: no NIGHTMARE settings to copy"); return; }
    if (FILE* f = __real_fopen(p, "r")) { while (fgets(l, sizeof l, f)) own += l; fclose(f); }
    std::string out; int nk = 0, no = 0; auto each = [](const std::string& s, auto fn) { size_t q = 0; while (q < s.size()) { size_t e = s.find('\n', q); if (e == std::string::npos) e = s.size(); std::string ln = s.substr(q, e - q); q = e + 1; while (!ln.empty() && ln.back() == '\r') ln.pop_back(); const size_t c = ln.find('='); if (c != std::string::npos) fn(ln.substr(0, c), ln); } };
    each(own, [&](const std::string& k, const std::string& ln) { if (cl_own_key1344(k.c_str()) && k != "classichd") { out += ln + "\n"; no++; } });
    each(src, [&](const std::string& k, const std::string& ln) { if (cl_own_key1344(k.c_str())) return; if (k == "outfit1594") return; if (k == "bodyhands" && atof(ln.c_str() + 10) < 0.5) out += "bodyhands=2\n"; else out += ln + "\n"; nk++; });
    out += "classichd=0\noutfit1594=2\n";   /* MPVR_CLASSIC_EXP_1348: the original models (with their own grips), the outfit of the level */
    snprintf(t, sizeof t, "%s.tmp", p); if (FILE* f = __real_fopen(t, "w")) { const bool ok = fwrite(out.data(), 1, out.size(), f) == out.size(); if (fclose(f) == 0 && ok) __real_rename(t, p); }
    LOG("MPVR_CLASSIC_CAL_1344: settings: %d rows as in NIGHTMARE%s, %d of CLASSIC's own kept", nk, apk ? " (the delivered ones)" : "", no); }
void classic_pick1344() {   /* CLASSIC was just chosen, before settings_init */
    char d[640], m[700], a[700], c[700]; snprintf(d, sizeof d, "%s/mpvr_classic1344", g_root); mkdir(d, 0775); snprintf(m, sizeof m, "%s/copied.done", d);
    if (__real_access(m, 0) != 0) { int n = 0, bad = 0; if (DIR* q = opendir(g_root)) { while (dirent* e = readdir(q)) if (classic_cal1344(e->d_name) && !strstr(e->d_name, ".tmp")) { snprintf(a, sizeof a, "%s/%s", g_root, e->d_name); snprintf(c, sizeof c, "%s/%s", d, e->d_name); if (cl_copy1344(a, c)) n++; else bad++; } closedir(q); }
        char fa[700]; snprintf(fa, sizeof fa, "%s/from_apk", d); const bool apk = __real_access(fa, 0) == 0; if (!bad && n > 0) { cl_settings1344(apk); __real_remove(fa); if (FILE* f = __real_fopen(m, "w")) { fputs("1\n", f); fclose(f); } }
        LOG("MPVR_CLASSIC_CAL_1344: the first CLASSIC start: %d calibration files copied from NIGHTMARE (%d failed)", n, bad); }
    else LOG("MPVR_CLASSIC_CAL_1344: CLASSIC runs with its own calibration (%s)", d);
    { using namespace fpsarms; fpLoaded = fcLoaded = hcLoaded = fgLoaded = fgFLd1534 = false; fpSave = fszSave = fcSave = hcSave = fgSave = 0; fcW = -1; apRp[0] = apRp[1] = -1; }   /* the hands of the choice picture had read NIGHTMARE's */
    g_igLoaded = false; magsys::s_shpLd = false; memset(magsys::s_palmLdP, 0, sizeof magsys::s_palmLdP); wacc::s_gripLd = false; painkillers::s_pgLd1431 = false; armory::s_caseGripLd = false; void mbarm_again1344(); mbarm_again1344();
    LOG("MPVR_CLASSIC_CAL_1344: every table is read again (weapons read before the choice: %d)", (int)armory::s_loaded); }
void classic_restore1344() { char p[700]; snprintf(p, sizeof p, "%s/mpvr_classic1344/from_apk", g_root); if (FILE* f = __real_fopen(p, "w")) fclose(f); cl_settings1344(true); __real_remove(p); LOG("MPVR_CLASSIC_CAL_1344: RESTORE in CLASSIC: NIGHTMARE's calibration untouched"); }
