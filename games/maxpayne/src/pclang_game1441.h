// MPVR_PCLANG_DEV1441 (included by game.cpp after the language tables): the launcher step that converts the player's PC language pack in the
// headset, and the decoder shim that plays the converted voices ("MPVRAD01" entries of a language bank) through the engine's own mpg123 calls.
#include "pclang1441.h"
#include <dirent.h>
#include "options.h"
#include <mutex>

// ==== the decoder shim: only handles whose first fed bytes are "MPVRAD01"; everything else goes to mpg123 untouched ====
namespace pcl_shim {
struct St { void* mh = nullptr; int rate = 0, ch = 0; uint32_t samples = 0, bytes = 0, fed = 0, outS = 0; std::vector<uint8_t> in; size_t used = 0; std::vector<int16_t> blk; size_t bpos = 0; };
static St s_st[64]; static std::mutex s_mu; static long s_streams, s_reads;
static int (*o_open_feed)(void*); static int (*o_feed)(void*, const unsigned char*, size_t); static int (*o_read)(void*, void*, size_t, size_t*);
static int (*o_getformat)(void*, long*, int*, int*); static int (*o_info)(void*, void*); static long (*o_feedseek)(void*, long, int, long*); static void (*o_delete)(void*);
static St* find(void* mh) { for (St& s : s_st) if (s.mh == mh) return &s; return nullptr; }
static void drop(void* mh) { std::lock_guard<std::mutex> l(s_mu); if (St* s = find(mh)) *s = St(); }
static void restart(St* s) { s->fed = 0; s->outS = 0; s->in.clear(); s->used = 0; s->blk.clear(); s->bpos = 0; }
static void take(St* s, const unsigned char* p, size_t n) {   // bytes of the entry from offset s->fed on; the header is skipped
    size_t skip = s->fed < (uint32_t)pclang::kAdHdr ? std::min<size_t>(n, pclang::kAdHdr - s->fed) : 0; s->fed += (uint32_t)n;
    if (s->used > (64u << 10)) { s->in.erase(s->in.begin(), s->in.begin() + s->used); s->used = 0; }
    s->in.insert(s->in.end(), p + skip, p + n);
}
static int hk_open_feed(void* mh) { drop(mh); return o_open_feed(mh); }
static void hk_delete(void* mh) { drop(mh); o_delete(mh); }
static int hk_feed(void* mh, const unsigned char* p, size_t n) {
    { std::lock_guard<std::mutex> l(s_mu); St* s = find(mh); int rate, ch; uint32_t smp, by;
        if (!s && p && pclang::ad_header(p, n, &rate, &ch, &smp, &by)) { for (St& f : s_st) if (!f.mh) { s = &f; break; }
            if (s) { *s = St(); s->mh = mh; s->rate = rate; s->ch = ch; s->samples = smp; s->bytes = by; s_streams++; } }
        if (s) { take(s, p, n); return 0; } }
    return o_feed(mh, p, n);
}
static int hk_read(void* mh, void* out, size_t size, size_t* done) {
    std::unique_lock<std::mutex> l(s_mu); St* s = find(mh); if (!s) { l.unlock(); return o_read(mh, out, size, done); }
    s_reads++; const int bb = pclang::ad_block_bytes(s->ch), fr = s->ch * 2; const bool fin = s->fed >= s->bytes;
    const uint64_t left = uint64_t(s->samples - std::min(s->samples, s->outS)) * fr, inBlk = (s->blk.size() - s->bpos) * 2;
    const uint64_t avail = std::min<uint64_t>(inBlk + uint64_t((s->in.size() - s->used) / bb) * pclang::kAdBlock * fr, inBlk + left);
    if (!fin && avail < size) { if (done) *done = 0; return -10; }   // MPG123_NEED_MORE: nothing taken
    uint8_t* o = (uint8_t*)out; size_t got = 0;
    while (got + 1 < size) {
        if (s->bpos >= s->blk.size()) {
            if (s->outS >= s->samples || s->in.size() - s->used < (size_t)bb) break;
            s->blk.resize((size_t)pclang::kAdBlock * s->ch); pclang::ad_decode_block(&s->in[s->used], s->ch, s->blk.data()); s->used += bb;
            const uint32_t keep = std::min<uint32_t>(pclang::kAdBlock, s->samples - s->outS); s->blk.resize((size_t)keep * s->ch); s->outS += keep; s->bpos = 0; }
        const size_t n = std::min((s->blk.size() - s->bpos) * 2, (size - got) & ~size_t(1)); if (!n) break;
        memcpy(o + got, &s->blk[s->bpos], n); s->bpos += n / 2; got += n; }
    if (done) *done = got; return got == size ? 0 : -10;
}
static int hk_getformat(void* mh, long* rate, int* ch, int* enc) {
    { std::lock_guard<std::mutex> l(s_mu); if (St* s = find(mh)) { if (rate) *rate = s->rate; if (ch) *ch = s->ch; if (enc) *enc = 0xd0; return 0; } }   // MPG123_ENC_SIGNED_16
    return o_getformat(mh, rate, ch, enc);
}
static int hk_info(void* mh, void* mi) {
    { std::lock_guard<std::mutex> l(s_mu); if (St* s = find(mh)) { if (mi) { memset(mi, 0, 48); uint8_t* m = (uint8_t*)mi; const long r = s->rate; memcpy(m + 8, &r, 8);
            const uint64_t ms = std::max<uint64_t>(1, uint64_t(s->samples) * 1000 / std::max(1, s->rate)); const int kbps = (int)std::max<uint64_t>(1, uint64_t(s->bytes) * 8 / ms); memcpy(m + 0x24, &kbps, 4); memcpy(m + 4, "\3\0\0\0", 4); } return 0; } }
    return o_info(mh, mi);
}
static long hk_feedseek(void* mh, long off, int whence, long* inoff) {
    { std::lock_guard<std::mutex> l(s_mu); if (St* s = find(mh)) { restart(s); if (inoff) *inoff = 0; return 0; } }   // the engine rewinds its file and feeds from the start
    return o_feedseek(mh, off, whence, inoff);
}
static bool s_on;
static void install(void* lib, const char* libName) {
    struct H { const char* sym; void* hk; void** orig; } hs[] = {{"mpg123_open_feed", (void*)hk_open_feed, (void**)&o_open_feed}, {"mpg123_delete", (void*)hk_delete, (void**)&o_delete},
        {"mpg123_feed", (void*)hk_feed, (void**)&o_feed}, {"mpg123_read", (void*)hk_read, (void**)&o_read}, {"mpg123_getformat", (void*)hk_getformat, (void**)&o_getformat},
        {"mpg123_info", (void*)hk_info, (void**)&o_info}, {"mpg123_feedseek", (void*)hk_feedseek, (void**)&o_feedseek}};
    for (auto& h : hs) { void* t = dlsym(lib, h.sym); if (!t || hook_symbol_size(libName, h.sym) < 16) { LOG("MPVR_PCLANG_DEV1441: decoder shim: %s missing; converted voices unavailable", h.sym); return; } }
    for (auto& h : hs) if (!hook_trampoline(dlsym(lib, h.sym), h.hk, h.orig)) { LOG("MPVR_PCLANG_DEV1441: decoder shim: hook %s FAILED", h.sym); return; }
    s_on = true; LOG("MPVR_PCLANG_DEV1441: decoder shim installed (7 mpg123 calls; only MPVRAD01 bank entries are ours)");
}
}  // namespace pcl_shim
void mpvr_pclang_shim_stats(long* streams, long* reads) { *streams = pcl_shim::s_streams; *reads = pcl_shim::s_reads; }

// ==== the launcher step ====
static int s_pclAuto = -1;   // a language converted this start: chosen once the settings are loaded (mpvr_pclang_apply_auto)
static void pcl_log(const char* s) { LOG("%s", s); }   /* MPVR_PCLANG_RS_DEV1443 */ /* MPVR_MENU_LANG_DEV1447 */
static int pcl_lang_of(const std::string& code) { for (int l = 1; l <= 6; l++) if (code == kGameLangCode[l]) return l; if (code == "cs-CZ") return 9; return -1; }   /* DEV1451: + Czech */
static std::string pcl_marker(const std::string& code) { return std::string(g_root) + "/localization/.mpvr_converted_" + code + ".txt"; }
static void pcl_panel_wait(double sec) {
    for (double until = now_s() + sec; now_s() < until;) { if (!host_game_frame_begin()) { g_exit = true; return; } int w = 0, h = 0; bool ch = false; const uint32_t* px = panel_pixels(&w, &h, &ch); host_panel(true, px, w, h, ch); static GLuint tex = 0; if (!tex) { glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex); const uint8_t k[4] = {6, 6, 10, 255}; glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, k); } host_game_frame_end(tex, false); }
}
static void pclang_launcher() {
    const std::string loc = std::string(g_root) + "/localization"; mkdir(loc.c_str(), 0775);
    { const std::string rd = loc + "/HOW_TO_ADD_A_LANGUAGE.txt"; struct stat rs; if (stat(rd.c_str(), &rs)) if (FILE* f = fopen(rd.c_str(), "w")) { fputs("Put your PC language pack of Max Payne here, e.g. 'MP1 - Russian Localization.7z' (Nexus Mods), its MP1_Full_<code>.mpm or x_<language>.ras.", f); fputc(10, f);
        fputs("At the next start the game converts it once (about a minute) and switches GAME LANGUAGE to it (texts, comics and voices).", f); fputc(10, f);
        fputs("Languages: French, Spanish, Italian, Russian, Japanese, German. Switch: house book SETTINGS > AUDIO > GAME LANGUAGE (after a restart).", f); fputc(10, f);
        fputs("Nothing of a language is included with this app. The pack can be deleted after the conversion.", f); fputc(10, f); fclose(f); } }
    struct Cand { std::string path, code; int lang; long long size; long mtime; };
    std::vector<Cand> cands; std::vector<std::string> ciExe; long long ciSize = 0; long ciTime = 0;   // MPVR_CZ_INSTALLER_DEV1451: the Czech installers, one job
    auto scan = [&](const std::string& dir, const std::string& folderCode) {
        DIR* d = opendir(dir.c_str()); if (!d) return; while (dirent* e = readdir(d)) {
            std::string n = e->d_name; if (n.empty() || n[0] == '.') continue; std::string p = dir + "/" + n; struct stat st; if (stat(p.c_str(), &st) || !S_ISREG(st.st_mode)) continue;
            std::string ln = n; for (char& c : ln) c = (char)tolower((unsigned char)c);
            const bool arc = (ln.size() > 3 && !ln.compare(ln.size() - 3, 3, ".7z")) || (ln.size() > 4 && (!ln.compare(ln.size() - 4, 4, ".mpm") || !ln.compare(ln.size() - 4, 4, ".ras")));
            if (ln.size() > 4 && !ln.compare(ln.size() - 4, 4, ".exe") && pclang::is_ci_pack(p)) { ciExe.push_back(p); ciSize += st.st_size; ciTime = std::max(ciTime, (long)st.st_mtime); continue; }
            if (!arc || ln.find("textonly") != std::string::npos) continue;
            std::string code = pclang::code_from_name(n); if (code.empty()) code = folderCode;
            if (!pclang::is_pc_pack(p)) continue;
            cands.push_back({p, code, pcl_lang_of(code), (long long)st.st_size, (long)st.st_mtime}); }
        closedir(d); };
    scan(loc, "");
    for (int l = 0; l < 10; l++) scan(loc + "/" + kGameLangCode[l], kGameLangCode[l]);
    if (!ciExe.empty()) { std::sort(ciExe.begin(), ciExe.end()); std::string j; for (auto& e : ciExe) j += (j.empty() ? "" : "|") + e; cands.push_back({j, "cs-CZ", 9, ciSize, ciTime});
        LOG("MPVR_CZ_INSTALLER_DEV1451: %zu Czech installer(s) in %s", ciExe.size(), loc.c_str()); }
    { const std::string sf = loc + "/.mpvr_select.txt"; if (FILE* f = fopen(sf.c_str(), "r")) { char c[32] = {0}; if (!fgets(c, sizeof c, f)) c[0] = 0; fclose(f); remove(sf.c_str());   // MPVR_LAUNCHER_DEV1442: the language chosen in the launcher
            std::string code(c); while (!code.empty() && (code.back() == 10 || code.back() == 13 || code.back() == 32)) code.pop_back(); const int l = code == "en-US" ? 0 : pcl_lang_of(code); struct stat ls;
            if (l == 0 || l == 9   /* MPVR_CZECH_1117: the subtitles are built in */ || (l > 0 && l <= 6 && !stat((std::string(g_root) + "/" + kGameLangRas[l]).c_str(), &ls) && !stat((std::string(g_root) + "/" + kGameLangMsf[l]).c_str(), &ls))) { s_pclAuto = l; LOG("MPVR_LAUNCHER_DEV1442: the launcher chose GAME LANGUAGE %d (%s)", l, code.c_str()); }
            else LOG("MPVR_LAUNCHER_DEV1442: the launcher chose %s, but its files are missing: ignored", code.c_str()); } }
    if (cands.empty()) { LOG("MPVR_PCLANG_DEV1441: no PC language pack in %s (put e.g. 'MP1 - Russian Localization.7z' there)", loc.c_str()); return; }
    for (const Cand& c : cands) {
        if (c.lang < 0) { LOG("MPVR_PCLANG_DEV1441: %s: language %s is not one of the game's own (FR ES IT RU JA DE): not converted (yet)", c.path.c_str(), c.code.empty() ? "?" : c.code.c_str()); continue; }
        if (c.lang == 9) mkdir((loc + "/cs-CZ").c_str(), 0775);   /* DEV1451: the English slot pack, no voices */
        const std::string outRas = c.lang == 9 ? loc + "/cs-CZ/x_english.ras" : std::string(g_root) + "/" + kGameLangRas[c.lang], outMsf = c.lang == 9 ? std::string() : std::string(g_root) + "/" + kGameLangMsf[c.lang];
        char want[160]; snprintf(want, sizeof want, "v4 %lld %ld", c.size, c.mtime); struct stat st;
        { FILE* f = fopen(pcl_marker(c.code).c_str(), "r"); char have[160] = {0}; if (f) { if (!fgets(have, sizeof have, f)) have[0] = 0; fclose(f); }
            if (!strncmp(have, want, strlen(want)) && !stat(outRas.c_str(), &st) && (outMsf.empty() || !stat(outMsf.c_str(), &st))) { LOG("MPVR_PCLANG_DEV1441: %s already converted (%s)", c.code.c_str(), c.path.c_str()); continue; } }
        const uint64_t freeB = setup_free_bytes(g_root);
        if (freeB && freeB < (uint64_t)c.size * 2 + (600ull << 20)) { LOG("MPVR_PCLANG_DEV1441: %s: not enough free space (%llu MB)", c.code.c_str(), (unsigned long long)(freeB >> 20));
            const char* ln[] = {"NOT ENOUGH FREE SPACE IN THE HEADSET", "TO CONVERT THE LANGUAGE PACK:", c.path.c_str(), "", "THE GAME STARTS IN ENGLISH."}; panel_show_message("LANGUAGE PACK", ln, 5); pcl_panel_wait(6.0); continue; }
        LOG("MPVR_PCLANG_DEV1441: converting %s (%s, %lld bytes) -> %s + %s", c.path.c_str(), c.code.c_str(), c.size, outRas.c_str(), outMsf.c_str());
        pclang::Job job{c.path, std::string(g_root) + "/x_english.ras", std::string(g_root) + "/MaxPayneSoundsv2.msf", outRas, outMsf, loc};
        pclang::Progress pr; std::string err; std::atomic<bool> fin{false}; bool ok = false; const double t0 = now_s();
        std::thread th([&] { ok = pclang::convert(job, &pr, &err, pcl_log); fin = true; });
        std::string shown = c.lang == 9 ? std::string("MAX PAYNE CZ 1.00 (CESTINA)") : c.path.substr(c.path.rfind('/') + 1); if (shown.size() > 46) shown = shown.substr(0, 43) + "...";
        while (!fin) {
            if (g_xr) { char pct[48]; snprintf(pct, sizeof pct, "%d PERCENT DONE", pr.pct.load()); const std::string st2 = pr.get();
                const char* ln[] = {"YOUR LANGUAGE PACK IS CONVERTED FOR THE GAME.", "THIS HAPPENS ONLY ONCE AND TAKES ABOUT A MINUTE.", "", shown.c_str(), st2.c_str(), pct, "", "KEEP THE HEADSET ON AND THE APP OPEN."};
                panel_show_message("LANGUAGE PACK", ln, 8); pcl_panel_wait(0.25); if (g_exit) { th.join(); return; } }
            else usleep(100000); }
        th.join();
        if (ok) { FILE* f = fopen(pcl_marker(c.code).c_str(), "w"); if (f) { fprintf(f, "%s\n", want); fclose(f); } s_pclAuto = c.lang;
            LOG("MPVR_PCLANG_DEV1441: %s converted in %.1f s; the game will use it (GAME LANGUAGE %d)", c.code.c_str(), now_s() - t0, c.lang);
            if (g_xr) { const char* ln[] = {"THE LANGUAGE PACK IS READY:", shown.c_str(), "", "TEXTS AND VOICES ARE NOW IN THIS LANGUAGE.", "SWITCH BACK: SETTINGS > AUDIO > GAME LANGUAGE."}; panel_show_message("LANGUAGE PACK", ln, 5); pcl_panel_wait(2.5); } }
        else { LOG("MPVR_PCLANG_DEV1441: %s FAILED: %s", c.code.c_str(), err.c_str()); remove(outRas.c_str()); if (!outMsf.empty()) remove(outMsf.c_str());
            const std::string e46 = err.substr(0, 46);
            if (g_xr) { const char* ln[] = {"THE LANGUAGE PACK COULD NOT BE CONVERTED:", shown.c_str(), e46.c_str(), "", "THE GAME STARTS IN ENGLISH."}; panel_show_message("LANGUAGE PACK", ln, 5); pcl_panel_wait(6.0); } }
    }
}
void mpvr_pclang_apply_auto() {   // settings.cpp settings_init, after the settings file: a pack converted at this start becomes the game language
    if (s_pclAuto < 0) return;   /* DEV1442: 0 = English chosen in the launcher */ g_gameLanguage = (float)s_pclAuto; options_save_now(); LOG("MPVR_PCLANG_DEV1441: GAME LANGUAGE set to %d (%s), saved", s_pclAuto, kGameLangCode[s_pclAuto]); s_pclAuto = -1; extern void subtitles_apply_language(); subtitles_apply_language();   /* MPVR_CZECH_1117 */
}
