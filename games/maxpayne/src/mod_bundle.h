#pragma once
// MPVR_MOD_BUNDLE_DEV386: the mod's own files travel inside the APK (assets/mpvr_bundle/...) instead of being pushed to the Quest by hand:
//  - ragnarock/*  (the dancer, hair / beards, the HD weapons, the workbench, the RESET button): written to <root>/ragnarock when missing or a
//    different size (the APK is their source);
//  - config/*     (the armory layout, the added enemies, the encounters, the dancer's placement): defaults, written to <root> only when missing
//    (what the player saved is never overwritten).
// Streamed in 256 KB pieces to a temporary file + rename; done once at start, before anything reads them.
#include <android/asset_manager.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <time.h>
#include <string>
#include <vector>
#include "runtime.h"

namespace mod_bundle {
static bool copy_asset(AAssetManager* am, const std::string& asset, const std::string& dst) {
    AAsset* a = AAssetManager_open(am, asset.c_str(), AASSET_MODE_STREAMING); if (!a) return false;
    const std::string tmp = dst + ".tmp"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) { AAsset_close(a); return false; }
    std::vector<char> buf(256 * 1024); bool ok = true; int n;
    while ((n = AAsset_read(a, buf.data(), buf.size())) > 0) if (fwrite(buf.data(), 1, (size_t)n, f) != (size_t)n) { ok = false; break; }
    if (n < 0) ok = false;
    AAsset_close(a); ok = fclose(f) == 0 && ok;
    if (ok) ok = rename(tmp.c_str(), dst.c_str()) == 0; if (!ok) remove(tmp.c_str());
    return ok;
}
static const char* const kCfgStamp = "cfg-2026-12-09b";   /* DEV1444: the Quest 3 files really in the APK (MPVR_Q3_WINS_DEV1444) */   /* DEV1443: every state file of the Quest 3 */   /* MPVR_CFG_STAMP_DEV1396: a new config snapshot = a new stamp */
static int s_bk1396, s_fail1396;
static void dir(AAssetManager* am, const char* sub, const std::string& to, bool onlyMissing, int* wrote, int* kept, const std::string& bk = std::string()) {
    AAssetDir* d = AAssetManager_openDir(am, (std::string("mpvr_bundle/") + sub).c_str()); if (!d) return;
    mkdir(to.c_str(), 0775);
    while (const char* name = AAssetDir_getNextFileName(d)) {
        const std::string asset = std::string("mpvr_bundle/") + sub + "/" + name, dst = to + "/" + name;
        struct stat st; const bool have = stat(dst.c_str(), &st) == 0;
        if (have && onlyMissing) { (*kept)++; continue; }
        if (have && !bk.empty()) {   /* MPVR_CFG_STAMP_DEV1396: the APK's state over the old one, the old one kept aside */
            AAsset* a = AAssetManager_open(am, asset.c_str(), AASSET_MODE_UNKNOWN); const off_t len = a ? AAsset_getLength(a) : -1; if (a) AAsset_close(a);
            if (st.st_size > 4 * 1024 * 1024 || len > 4 * 1024 * 1024) { if (len == st.st_size) { (*kept)++; continue; } }
            else { const std::string old = bk + "/" + name; if (rename(dst.c_str(), old.c_str()) == 0) s_bk1396++; }
            if (copy_asset(am, asset, dst)) (*wrote)++; else { s_fail1396++; LOG("MPVR_CFG_STAMP_DEV1396: could not write %s", dst.c_str()); rename((bk + "/" + name).c_str(), dst.c_str()); }
            continue; }
        if (have) { AAsset* a = AAssetManager_open(am, asset.c_str(), AASSET_MODE_UNKNOWN); const off_t len = a ? AAsset_getLength(a) : -1; if (a) AAsset_close(a); if (len == st.st_size) { (*kept)++; continue; } }
        if (copy_asset(am, asset, dst)) (*wrote)++; else LOG("MPVR_MOD_BUNDLE_DEV386: could not write %s", dst.c_str());
    }
    AAssetDir_close(d);
}
static bool keep1425(const char* n) {   /* MPVR_FACTORY_RESET_DEV1425: the player's calibration and settings stay; every other config file is a place / state */
    static const char* const k[] = {"settings", "finger", "handcal", "foregrip", "grip", "palm", "spin", "cal", "magprof", "shellgrip", "slidepin", "scope_default", "front_", "item_hand", "characters", "encounters", "level_", "choice", "dancer", "restore_", "import", "ammo_radius", "ammoicon", "ammomodels", "molotov", "enemy_weapon", "ground_weapon", "armreach", "armsets", "vmuz"};
    for (const char* x : k) if (strstr(n, x)) return true; return false; }
static void factory1425(AAssetManager* am, const char* root) {
    char bk[700]; snprintf(bk, sizeof bk, "%s/zaloha_reset", root); mkdir(bk, 0775); snprintf(bk, sizeof bk, "%s/zaloha_reset/%ld", root, (long)time(nullptr)); mkdir(bk, 0775); int w = 0, kept = 0, fail = 0;
    LOG("MPVR_CFG_ALL_DEV1443: factory reset from the APK config");
    if (AAssetDir* d = AAssetManager_openDir(am, "mpvr_bundle/config")) { while (const char* name = AAssetDir_getNextFileName(d)) { if (keep1425(name)) { kept++; continue; }
            const std::string dst = std::string(root) + "/" + name;
            if (!strcmp(name, "mpvr_armory.txt")) {   /* the objects (O) from the APK, the weapons' calibration lines (repcal, handk ...) of the player stay, no V (lying elsewhere) */
                AAsset* a = AAssetManager_open(am, "mpvr_bundle/config/mpvr_armory.txt", AASSET_MODE_BUFFER); if (!a) { fail++; continue; } const std::string def((const char*)AAsset_getBuffer(a), (size_t)AAsset_getLength(a)); AAsset_close(a);
                std::string cur; if (FILE* f = fopen(dst.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) cur.append(b, n); fclose(f); }
                std::string out; int no = 0; auto each = [](const std::string& t, auto fn) { size_t q = 0; while (q < t.size()) { size_t e = t.find('\n', q); if (e == std::string::npos) e = t.size(); std::string l = t.substr(q, e - q); if (!l.empty() && l.back() == '\r') l.pop_back(); fn(l); q = e + 1; } };
                each(cur, [&](const std::string& l) { if (l.compare(0, 2, "O ") && l.compare(0, 2, "V ") && l.compare(0, 2, "W ") && l.compare(0, 2, "H ") && !l.empty()) { out += l; out += '\n'; } }); each(def, [&](const std::string& l) { if (!l.compare(0, 2, "O ")) { out += l; out += '\n'; no++; } else if (!l.compare(0, 2, "H ")) { out += l; out += '\n'; } });   /* MPVR_HOLSTER_KEEP_DEV1434 */
                if (cur.empty() || !no) { rename(dst.c_str(), (std::string(bk) + "/" + name).c_str()); if (copy_asset(am, "mpvr_bundle/config/mpvr_armory.txt", dst)) w++; else fail++; continue; }
                if (FILE* f = fopen((std::string(bk) + "/" + name).c_str(), "wb")) { fwrite(cur.data(), 1, cur.size(), f); fclose(f); }
                const std::string tmp = dst + ".tmp"; bool ok = false; if (FILE* f = fopen(tmp.c_str(), "wb")) { ok = fwrite(out.data(), 1, out.size(), f) == out.size(); ok = fclose(f) == 0 && ok; if (ok) ok = rename(tmp.c_str(), dst.c_str()) == 0; }
                if (ok) { w++; LOG("MPVR_FACTORY_RESET_DEV1425: mpvr_armory.txt: %d objects as delivered, the weapons' calibration lines kept", no); } else { fail++; LOG("MPVR_FACTORY_RESET_DEV1425: mpvr_armory.txt could NOT be written"); } continue; }
            rename(dst.c_str(), (std::string(bk) + "/" + name).c_str());
            if (copy_asset(am, std::string("mpvr_bundle/config/") + name, dst)) { w++; LOG("MPVR_FACTORY_RESET_DEV1425: %s back as delivered", name); } else { fail++; rename((std::string(bk) + "/" + name).c_str(), dst.c_str()); LOG("MPVR_FACTORY_RESET_DEV1425: %s could NOT be written", name); } }
        AAssetDir_close(d); }
    int pr = 0; if (AAsset* a = AAssetManager_open(am, "mpvr_bundle/config/mpvr_settings.txt", AASSET_MODE_BUFFER)) {   /* the props' places (painkillers, whiskey, glass, photo) */
        const std::string def((const char*)AAsset_getBuffer(a), (size_t)AAsset_getLength(a)); AAsset_close(a); static const char* const pk[] = {"painkiller", "whiskey", "glass", "photo"};
        auto prop = [&](const std::string& l) { for (const char* x : pk) { const size_t n = strlen(x); if (l.compare(0, n, x) == 0) { const size_t e = l.find('='); if (e == std::string::npos) return std::string(); const std::string k = l.substr(n, e - n); if (k == "x" || k == "y" || k == "z" || k == "rx" || k == "ry" || k == "rz") return l.substr(0, e); } } return std::string(); };
        std::vector<std::string> dl; { size_t q = 0; while (q < def.size()) { size_t e = def.find('\n', q); if (e == std::string::npos) e = def.size(); std::string l = def.substr(q, e - q); if (!l.empty() && l.back() == '\r') l.pop_back(); if (!prop(l).empty()) dl.push_back(l); q = e + 1; } }
        const std::string sp = std::string(root) + "/mpvr_settings.txt"; std::string cur; if (FILE* f = fopen(sp.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) cur.append(b, n); fclose(f); }
        if (!dl.empty() && !cur.empty()) { if (FILE* f = fopen((std::string(bk) + "/mpvr_settings.txt").c_str(), "wb")) { fwrite(cur.data(), 1, cur.size(), f); fclose(f); }
            std::string out; std::vector<bool> used(dl.size(), false); size_t q = 0; while (q < cur.size()) { size_t e = cur.find('\n', q); if (e == std::string::npos) e = cur.size(); std::string l = cur.substr(q, e - q); if (!l.empty() && l.back() == '\r') l.pop_back(); const std::string k = prop(l);
                if (!k.empty()) { for (size_t j = 0; j < dl.size(); j++) if (prop(dl[j]) == k) { l = dl[j]; used[j] = true; pr++; break; } } out += l; out += '\n'; q = e + 1; }
            for (size_t j = 0; j < dl.size(); j++) if (!used[j]) { out += dl[j]; out += '\n'; pr++; }
            const std::string tmp = sp + ".tmp"; if (FILE* f = fopen(tmp.c_str(), "wb")) { const bool ok = fwrite(out.data(), 1, out.size(), f) == out.size(); if (fclose(f) == 0 && ok) rename(tmp.c_str(), sp.c_str()); } } }
    LOG("MPVR_FACTORY_RESET_DEV1425: done: %d place / state files back as delivered, %d calibration / settings files kept, %d failed, %d prop values; the old ones in %s", w, kept, fail, pr, bk); }
static int caldef1290(AAssetManager* am, const char* root);
static void caldef1351(AAssetManager* am, const char* root);   /* MPVR_CALDEF_1351 */
static void extract(const char* root) {
    if (!g_app || !g_app->activity || !g_app->activity->assetManager || !root || !*root) return;
    AAssetManager* am = g_app->activity->assetManager; const double t0 = now_s(); int wrote = 0, kept = 0;
    dir(am, "ragnarock", std::string(root) + "/ragnarock", false, &wrote, &kept);
    { const std::string sp = std::string(root) + "/mpvr_cfg_stamp.txt"; char cur[96] = ""; if (FILE* f = fopen(sp.c_str(), "r")) { if (!fgets(cur, sizeof cur, f)) cur[0] = 0; fclose(f); } cur[strcspn(cur, "\r\n")] = 0;   /* MPVR_CFG_STAMP_DEV1396 */
      if (strcmp(cur, kCfgStamp) == 0) dir(am, "config", root, true, &wrote, &kept);
      else { std::string bk = std::string(root) + "/zaloha_cfg"; mkdir(bk.c_str(), 0775); bk += "/"; bk += cur[0] ? cur : "pred_" + std::string(kCfgStamp); mkdir(bk.c_str(), 0775); const int w0 = wrote;
          dir(am, "config", root, false, &wrote, &kept, bk);
          if (!s_fail1396) { if (FILE* f = fopen(sp.c_str(), "w")) { fprintf(f, "%s\n", kCfgStamp); fclose(f); } }
          LOG("MPVR_CFG_STAMP_DEV1396: config stamp '%s' -> '%s': %d files of the APK written over the Quest's, %d old ones kept in %s, %d failed", cur, kCfgStamp, wrote - w0, s_bk1396, bk.c_str(), s_fail1396); } }
    { const std::string mk = std::string(root) + "/mpvr_factory_reset1425.txt"; struct stat sm; if (stat(mk.c_str(), &sm) == 0) { remove(mk.c_str()); factory1425(am, root); } }   /* MPVR_FACTORY_RESET_DEV1425 */
    { AAsset* a = AAssetManager_open(am, "mpvr_bundle/config/mpvr_settings.txt", AASSET_MODE_BUFFER); if (a) { std::string t((const char*)AAsset_getBuffer(a), (size_t)AAsset_getLength(a)); AAsset_close(a); std::string o; size_t q = 0;
      while (q < t.size()) { size_t e = t.find((char)10, q); if (e == std::string::npos) e = t.size(); if (!t.compare(q, 2, "mb")) { o += t.substr(q, e - q); o += (char)10; } q = e + 1; }
      if (FILE* f = fopen((std::string(root) + "/mpvr_mbody_def1431.txt").c_str(), "w")) { fputs(o.c_str(), f); fclose(f); } } }   /* MPVR_MBODY_RESET_DEV1431 */
    { const std::string mk = std::string(root) + "/mpvr_restback1291.done"; if (FILE* t0 = fopen(mk.c_str(), "r")) fclose(t0); else { const bool ok = copy_asset(am, "mpvr_bundle/config/mpvr_restcal1281.txt", std::string(root) + "/mpvr_restcal1281.txt"); if (FILE* t1 = fopen(mk.c_str(), "w")) { fputs("done\n", t1); fclose(t1); } LOG("MPVR_REST_BACK_1291: the fixed rest table back (holsters, table, wall, cabinet straight again): %d", ok ? 1 : 0); } }
    { const std::string mk = std::string(root) + "/mpvr_caldef1290.done"; if (FILE* t0 = fopen(mk.c_str(), "r")) fclose(t0); else { const int w = caldef1290(am, root); if (FILE* t1 = fopen(mk.c_str(), "w")) { fputs("done\n", t1); fclose(t1); } LOG("MPVR_CALDEF_1290: the author's calibration of 17. 12. given to this player once: %d files (old ones in zaloha_caldef1290)", w); } }
    caldef1351(am, root);
    { AAsset* a = AAssetManager_open(am, "mpvr_bundle/config/mpvr_mbarm1279.txt", AASSET_MODE_BUFFER); if (a) { if (FILE* f = fopen((std::string(root) + "/mpvr_mbarm_def1279.txt").c_str(), "w")) { fwrite(AAsset_getBuffer(a), 1, (size_t)AAsset_getLength(a), f); fclose(f); } AAsset_close(a); } }   /* MPVR_MBODY_ARMS_1279 */
    LOG("MPVR_MOD_BUNDLE_DEV386: %d files written from the APK, %d already there (%.0f ms)", wrote, kept, (now_s() - t0) * 1000.0);
}
static bool cal1220(const char* n) { if (strncmp(n, "mpvr_", 5) || strstr(n, "restore_") || (strstr(n, "sword") && !strstr(n, "sword_fist"))) return false; if (strstr(n, "sword_fist")) return true;   /* MPVR_CAL_RESTORE_1226 */ static const char* const k[] = {"finger", "handcal", "foregrip", "grip", "palm", "_cal.", "_cal", "calref", "calibration", "vmuz", "spin", "magprof", "slide", "front_", "item_hand", "armreach", "armsets", "whud", "scope_default", "calprof"}; for (const char* x : k) if (strstr(n, x)) return true; return false; }   /* MPVR_CAL_RESTORE_1220 */
static int caldef1290(AAssetManager* am, const char* root) {   /* MPVR_CALDEF_1290: only the calibration files, no settings, nothing else */
    std::vector<std::string> apk; if (AAssetDir* d = AAssetManager_openDir(am, "mpvr_bundle/config")) { while (const char* n = AAssetDir_getNextFileName(d)) if (cal1220(n)) apk.push_back(n); AAssetDir_close(d); }
    const std::string bk = std::string(root) + "/zaloha_caldef1290"; mkdir(bk.c_str(), 0777); int w = 0;
    for (const std::string& n : apk) { rename((std::string(root) + "/" + n).c_str(), (bk + "/" + n).c_str()); if (copy_asset(am, "mpvr_bundle/config/" + n, std::string(root) + "/" + n)) w++; else rename((bk + "/" + n).c_str(), (std::string(root) + "/" + n).c_str()); }
    if (copy_asset(am, "mpvr_bundle/config/mpvr_restcal1281.txt", std::string(root) + "/mpvr_restcal1281.txt")) w++;   /* the rest calibration of the holsters, the table, the cabinet = the author's */
    return w; }
}   // namespace mod_bundle
extern bool g_classic936; bool classic_cal1344(const char*);
namespace mod_bundle {   /* MPVR_CALDEF_1351 (the author's order): his fingers, hands, palms, wrists, shoulders, weapons, aim lines over every player's, once; the settings only the calibration rows; the old ones in zaloha_caldef1351 */
static bool cal1351(const char* n) { const size_t l = strlen(n); if (l < 9 || (strcmp(n + l - 4, ".txt") && strcmp(n + l - 4, ".bin")) || strstr(n, "restore")) return false; if (cal1220(n)) return true; if (strncmp(n, "mpvr_", 5)) return false;
    static const char* const k[] = {"restcal", "mbarm", "wdhand", "ammorest", "ammo_radius", "ammomodels", "ammoicon", "wdmuz", "dblmuz", "msb_muz", "gmuz", "wacc_mount", "sword_sup"}; for (const char* x : k) if (strstr(n, x)) return true; return false; }
static bool calkey1351(const std::string& k) {
    static const char* const p[] = {"armx", "army", "armz", "armpitch", "armyaw", "armroll", "armsh", "armcurl", "mb", "coat", "sleeve", "rshould", "rhandw", "bodyhands", "fingthick", "finglen", "forethick", "forelen", "thumbnobase", "handfloorgap", "handwallgap", "pkhand", "pkholster", "repscale", "repwidth", "whlift", "whalong", "scopecorr", "gsscope", "shotlinestart"};
    if (k == "laser" || k == "reddot1204" || k == "nbx" || k == "nby" || k == "nbz") return true; for (const char* x : p) if (!k.compare(0, strlen(x), x)) return true;
    return !k.compare(0, 7, "holster") && k.size() > 11 && (k.back() == 'x' || k.back() == 'y' || k.back() == 'z'); }   /* the holsters' places */
static std::string slurp1351(const std::string& p) { std::string s; if (FILE* f = fopen(p.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f); } return s; }
static bool put1351(const std::string& p, const std::string& s) { const std::string t = p + ".tmp"; FILE* f = fopen(t.c_str(), "wb"); if (!f) return false; bool ok = fwrite(s.data(), 1, s.size(), f) == s.size(); ok = fclose(f) == 0 && ok; return ok && rename(t.c_str(), p.c_str()) == 0; }
static int merge1351(AAssetManager* am, const char* asset, const std::string& dst, const std::string& bk, char sep, bool (*is)(const std::string&)) {   /* the author's calibration lines into the player's file, every other line stays */
    const std::string cur = slurp1351(dst); if (cur.size() < 20) return 0; AAsset* a = AAssetManager_open(am, (std::string("mpvr_bundle/config/") + asset).c_str(), AASSET_MODE_BUFFER); if (!a) return -1; const std::string def((const char*)AAsset_getBuffer(a), (size_t)AAsset_getLength(a)); AAsset_close(a);
    auto each = [](const std::string& t, auto fn) { size_t q = 0; while (q < t.size()) { size_t e = t.find('\n', q); if (e == std::string::npos) e = t.size(); std::string l = t.substr(q, e - q); if (!l.empty() && l.back() == '\r') l.pop_back(); if (!l.empty()) fn(l); q = e + 1; } };
    std::string out; int n = 0; each(cur, [&](const std::string& l) { if (!is(l.substr(0, l.find(sep)))) out += l + "\n"; }); each(def, [&](const std::string& l) { if (is(l.substr(0, l.find(sep)))) { out += l + "\n"; n++; } });
    if (!n) return -1; if (!put1351(bk, cur)) return -1; return put1351(dst, out) ? n : -1; }
static bool armkey1351(const std::string& k) { return !k.compare(0, 3, "rep"); }
static void caldef1351(AAssetManager* am, const char* root) {
    const std::string R = root, mk = R + "/mpvr_cdef1351.done"; if (FILE* t = fopen(mk.c_str(), "r")) { fclose(t); return; }
    const bool cl = ::g_classic936; ::g_classic936 = false;   /* the real paths: both modes are written here */
    std::vector<std::string> apk; if (AAssetDir* d = AAssetManager_openDir(am, "mpvr_bundle/config")) { while (const char* n = AAssetDir_getNextFileName(d)) if (cal1351(n)) apk.push_back(n); AAssetDir_close(d); }
    if (apk.size() < 40) { ::g_classic936 = cl; LOG("MPVR_CALDEF_1351: only %d calibration files in the APK: nothing changed", (int)apk.size()); return; }
    int bad = 0; struct stat sc; for (int m = 0; m < 2; m++) {
        const std::string dir = m ? R + "/mpvr_classic1344" : R, bk = R + (m ? "/zaloha_caldef1351_classic" : "/zaloha_caldef1351"); if (m && stat((dir + "/copied.done").c_str(), &sc) != 0) break;   /* CLASSIC never started: it copies NIGHTMARE's then */
        mkdir(bk.c_str(), 0775); int w = 0, f = 0, gone = 0;
        for (const std::string& n : apk) { if (m && !::classic_cal1344(n.c_str())) continue; const std::string dst = dir + "/" + n, b = bk + "/" + n; const bool had = rename(dst.c_str(), b.c_str()) == 0;
            if (copy_asset(am, "mpvr_bundle/config/" + n, dst)) { w++; if (m) remove((dst + ".gone").c_str()); } else { f++; if (had) rename(b.c_str(), dst.c_str()); } }
        for (const char* n : {"mpvr_loggrip1196.txt", "mpvr_wdhand1596.txt"}) if (std::find(apk.begin(), apk.end(), n) == apk.end() && rename((dir + "/" + n).c_str(), (bk + "/" + n).c_str()) == 0) gone++;   /* the author has none: the built-in one */
        const char* sn = m ? "mpvr_settings_classic.txt" : "mpvr_settings.txt"; const int ns = merge1351(am, "mpvr_settings.txt", R + "/" + sn, bk + "/" + sn, '=', calkey1351), na = merge1351(am, "mpvr_armory.txt", dir + "/mpvr_armory.txt", bk + "/mpvr_armory.txt", ' ', armkey1351);
        if (f || ns < 0 || na < 0) bad++; LOG("MPVR_CALDEF_1351: %s: the author's calibration given once: %d files (%d failed, %d of the player's own out), %d settings rows, %d armory rows; the old ones in %s", m ? "CLASSIC" : "NIGHTMARE", w, f, gone, ns, na, bk.c_str()); }
    if (!bad) { if (FILE* t = fopen(mk.c_str(), "w")) { fputs("done\n", t); fclose(t); } } ::g_classic936 = cl; }
}   // namespace mod_bundle
extern bool g_classic936; bool classic_cal1344(const char*); void classic_restore1344();
namespace mod_bundle {
static int calrestore1220(AAssetManager* am, const char* root) { const bool cl1344 = ::g_classic936;   /* MPVR_CLASSIC_CAL_1344: only its own files */
    char bk[700]; snprintf(bk, sizeof bk, "%s/zaloha_calrestore", root); mkdir(bk, 0775); snprintf(bk, sizeof bk, "%s/zaloha_calrestore/%ld", root, (long)time(nullptr)); mkdir(bk, 0775); int w = 0, moved = 0, fail = 0; std::vector<std::string> apk;
    if (AAssetDir* d = AAssetManager_openDir(am, "mpvr_bundle/config")) { while (const char* n = AAssetDir_getNextFileName(d)) if (cal1220(n)) apk.push_back(n); AAssetDir_close(d); }
    if (apk.size() < 10) { LOG("MPVR_CAL_RESTORE_1220: only %d calibration files in the APK: nothing changed", (int)apk.size()); return -1; }
    if (DIR* d = opendir(root)) { std::vector<std::string> mine; while (dirent* e = readdir(d)) if (cal1220(e->d_name)) mine.push_back(e->d_name); closedir(d);
        for (const std::string& n : mine) { if (rename((std::string(root) + "/" + n).c_str(), (std::string(bk) + "/" + n).c_str()) == 0) moved++; } }
    for (const std::string& n : apk) { if (copy_asset(am, "mpvr_bundle/config/" + n, std::string(root) + "/" + n)) w++; else { fail++; rename((std::string(bk) + "/" + n).c_str(), (std::string(root) + "/" + n).c_str()); } }
    { int all = 0, gone = 0; std::vector<std::string> every; std::string chap;   /* MPVR_FRESH_RESTORE_1277: every delivered file, fresh as at the first start */
      if (FILE* f = fopen((std::string(root) + "/mpvr_settings.txt").c_str(), "r")) { char l[512]; while (fgets(l, sizeof l, f)) if (!strncmp(l, "chaptersopen=", 13)) chap = l; fclose(f); }
      if (AAssetDir* d = AAssetManager_openDir(am, "mpvr_bundle/config")) { while (const char* n = AAssetDir_getNextFileName(d)) if (!cal1220(n) && (!cl1344 || ::classic_cal1344(n)) && strcmp(n, "mpvr_encounters.txt") && strcmp(n, "mpvr_mirova_import.txt")) every.push_back(n); AAssetDir_close(d); }
      for (const std::string& n : every) { const std::string dst = std::string(root) + "/" + n; rename(dst.c_str(), (std::string(bk) + "/" + n).c_str()); if (copy_asset(am, "mpvr_bundle/config/" + n, dst)) all++; else { fail++; rename((std::string(bk) + "/" + n).c_str(), dst.c_str()); } }
      if (cl1344) ::classic_restore1344(); else if (!chap.empty()) { std::string t; if (FILE* f = fopen((std::string(root) + "/mpvr_settings.txt").c_str(), "r")) { char l[1024]; while (fgets(l, sizeof l, f)) if (strncmp(l, "chaptersopen=", 13)) t += l; fclose(f); } t += chap; if (FILE* f = fopen((std::string(root) + "/mpvr_settings.txt").c_str(), "w")) { fputs(t.c_str(), f); fclose(f); } }
      static const char* const pos[] = {"mpvr_case_back.txt", "mpvr_dmoff1273.txt", "mpvr_ammoicon.txt", "mpvr_discman.txt", "mpvr_whud1165.txt", "mpvr_wdhand1596.txt", "mpvr_loggrip1196.txt", "mpvr_mbody_def1431.txt"};
      for (const char* n : pos) { if (cl1344 && !::classic_cal1344(n)) continue; bool inApk = false; for (const std::string& a : every) if (a == n) inApk = true; for (const std::string& a : apk) if (a == n) inApk = true; if (inApk) continue; const std::string dst = std::string(root) + "/" + n; if (rename(dst.c_str(), (std::string(bk) + "/" + n).c_str()) == 0) gone++; }
      LOG("MPVR_FRESH_RESTORE_1277: %d more delivered files back from the APK (weapons, holsters, house, body, settings), %d position files of the player moved away, chapters switch %s", all, gone, chap.empty() ? "as delivered" : "kept"); }
    LOG("MPVR_CAL_RESTORE_1220: %d calibration files of the player kept in %s, %d written from the APK (the author's), %d failed", moved, bk, w, fail); return w; }
}   // namespace mod_bundle
bool bundle_asset1227(const char* name, std::string* out) { AAsset* a = AAssetManager_open(g_app->activity->assetManager, (std::string("mpvr_bundle/config/") + name).c_str(), AASSET_MODE_BUFFER); if (!a) return false;   /* MPVR_FINGER_WINDOW_1227 */
    out->assign((const char*)AAsset_getBuffer(a), (size_t)AAsset_getLength(a)); AAsset_close(a); return true; }
int bundle_calrestore1220(const char* root) { return mod_bundle::calrestore1220(g_app->activity->assetManager, root); }   /* MPVR_CAL_RESTORE_1220 */
void bundle_factory_now1430(const char* root) { mod_bundle::factory1425(g_app->activity->assetManager, root); LOG("MPVR_FACTORY_NOW_DEV1430: the files restored from the APK (in the running game)"); }
