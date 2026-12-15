// MPVR_HANDLING_SOUND_0900: the ENHANCED weapon handling sounds (holster draw / put back, dry fire, Uzi reload). Included only by holsters.cpp.
// Clips: assets/handling_sounds/*.pcm (16-bit mono 48 kHz, made by patch_0900_hsnd/make_pcm.py from the user's files), loaded once on a worker thread
// that also opens a small AAudio stream of its own (low latency, shared). The game thread only claims a free voice and sets its two gains; the
// callback mixes. No game sound, OpenAL source, sound bank or the Discman's music stream is touched.
#pragma once
#include <aaudio/AAudio.h>
#include <android/asset_manager.h>
#include <atomic>
#include <pthread.h>
#include <string.h>
#include <vector>
#include <algorithm>
#include <dlfcn.h>
#include <sys/stat.h>
#include <unistd.h>

extern float g_vrTimeMul;   // DEV623: gun.cpp: the game's time (bullet time < 1)
bool ws_orig_sound1463(const char* base, int* off, int* size);   /* MPVR_FROM_GAME_SOUNDS_DEV1463: weapon_sounds.cpp */
bool ws_orig_any1509(const char* path, int* off, int* size);   /* MPVR_SLOMO_MENU_DEV1509 */
namespace hsnd {
enum { DRAW, HOLSTER, DRYFIRE, UZIRELOAD, SILSHOT = 33, MAGOUT, RACKB, RACKD, RVSHOT, RVSPIN, CASEOPEN = 4 + 19 + 10 + 6 + 2, CASECLOSE, SLOSTART, SLOHEART, SLOEND, STEPL, STEPR, NSHELL, NSHLAST, NPOUT, NPIN, NPSLIDE, NUOUT, NUIN, NURACK, NRCLOSE, NRCOCK, NROPEN, NSOPEN, NSCLOSE, HGF1567, HGB1567 = HGF1567 + 8, HGI1567 = HGB1567 + 5, HGO1567 = HGI1567 + 3, PMB1197 = HGO1567 + 2, PMF1197 = PMB1197 + 6, PMC1197 = PMF1197 + 6, SWO1210 = PMC1197 + 3, SWI1210, CLIPS }   /* MPVR_SWORD_1210: the spikes out / in */   /* MPVR_CASE_DEV1266: + the case lid */;   /* DEV1246: + the revolver's shot, its cylinder */   /* DEV1240: + the suppressed shot, the magazine out, the two slides */   /* DEV660: the grenade: the last two */   /* DEV655: + the NEW bank's shots */   // DEV370: + the game's shots / reloads (armory.h fire::)
static const char* const kClip[CLIPS] = {"handling_sounds/draw.pcm", "handling_sounds/holster.pcm", "handling_sounds/dryfire.pcm", "handling_sounds/uzireload.pcm",
    "handling_sounds/shoot_beretta.pcm", "handling_sounds/shoot_deserteagle.pcm", "handling_sounds/shoot_sawedshotgun.pcm", "handling_sounds/shoot_pumpshotgun.pcm", "handling_sounds/shoot_pumpshotgun_cock.pcm", "handling_sounds/shoot_jackhammer.pcm", "handling_sounds/shoot_ingram.pcm", "handling_sounds/shoot_colt.pcm", "handling_sounds/shoot_sniper.pcm", "handling_sounds/shoot_m79.pcm", "handling_sounds/reload_beretta.pcm", "handling_sounds/reload_deserteagle.pcm", "handling_sounds/reload_sawedshotgun.pcm", "handling_sounds/reload_pumpshotgun01.pcm", "handling_sounds/reload_jackhammer.pcm", "handling_sounds/reload_ingram.pcm", "handling_sounds/reload_colt.pcm", "handling_sounds/reload_sniper.pcm", "handling_sounds/reload_m79.pcm", "mpvr_bundle/ragnarock/ws_shoot_beretta.pcm", "mpvr_bundle/ragnarock/ws_shoot_deserteagle.pcm", "mpvr_bundle/ragnarock/ws_shoot_sawedshotgun.pcm", "mpvr_bundle/ragnarock/ws_shoot_pumpshotgun.pcm", "mpvr_bundle/ragnarock/ws_shoot_pumpshotgun_cock.pcm", "mpvr_bundle/ragnarock/ws_shoot_jackhammer.pcm", "mpvr_bundle/ragnarock/ws_shoot_ingram.pcm", "mpvr_bundle/ragnarock/ws_shoot_colt.pcm", "mpvr_bundle/ragnarock/ws_shoot_sniper.pcm", "mpvr_bundle/ragnarock/ws_shoot_m79.pcm", "mpvr_bundle/ragnarock/sil_shot.pcm", "mpvr_bundle/ragnarock/mag_out.pcm", "mpvr_bundle/ragnarock/rack_beretta.pcm", "mpvr_bundle/ragnarock/rack_deagle.pcm", "mpvr_bundle/ragnarock/rv_shot.pcm", "mpvr_bundle/ragnarock/rv_spin.pcm", "mpvr_bundle/ragnarock/grenade_pin.pcm", "mpvr_bundle/ragnarock/grenade_boom.pcm", "mpvr_bundle/ragnarock/case_open.pcm", "mpvr_bundle/ragnarock/case_close.pcm", "fromgame/slomo_start.pcm", "fromgame/slomo_heartbeat.pcm", "fromgame/slomo_end.pcm", "fromgame/default_left_01.pcm", "fromgame/default_right_01.pcm", "mpvr_bundle/ragnarock/new_shell.pcm", "mpvr_bundle/ragnarock/new_shell_last.pcm", "mpvr_bundle/ragnarock/new_pist_out.pcm", "mpvr_bundle/ragnarock/new_pist_in.pcm", "mpvr_bundle/ragnarock/new_pist_slide.pcm", "mpvr_bundle/ragnarock/new_uzi_out.pcm", "mpvr_bundle/ragnarock/new_uzi_in.pcm", "mpvr_bundle/ragnarock/new_uzi_rack.pcm", "mpvr_bundle/ragnarock/new_rev_close.pcm", "mpvr_bundle/ragnarock/new_rev_cock.pcm", "mpvr_bundle/ragnarock/new_rev_open.pcm", "mpvr_bundle/ragnarock/new_saw_open.pcm", "mpvr_bundle/ragnarock/new_saw_close.pcm", "mpvr_bundle/ragnarock/hg_fwd_1.pcm", "mpvr_bundle/ragnarock/hg_fwd_2.pcm", "mpvr_bundle/ragnarock/hg_fwd_3.pcm", "mpvr_bundle/ragnarock/hg_fwd_4.pcm", "mpvr_bundle/ragnarock/hg_fwd_5.pcm", "mpvr_bundle/ragnarock/hg_fwd_6.pcm", "mpvr_bundle/ragnarock/hg_fwd_7.pcm", "mpvr_bundle/ragnarock/hg_fwd_8.pcm", "mpvr_bundle/ragnarock/hg_back_1.pcm", "mpvr_bundle/ragnarock/hg_back_2.pcm", "mpvr_bundle/ragnarock/hg_back_3.pcm", "mpvr_bundle/ragnarock/hg_back_4.pcm", "mpvr_bundle/ragnarock/hg_back_5.pcm", "mpvr_bundle/ragnarock/hg_in_1.pcm", "mpvr_bundle/ragnarock/hg_in_2.pcm", "mpvr_bundle/ragnarock/hg_in_3.pcm", "mpvr_bundle/ragnarock/hg_out_1.pcm", "mpvr_bundle/ragnarock/hg_out_2.pcm", "mpvr_bundle/ragnarock/pump_back_1.pcm", "mpvr_bundle/ragnarock/pump_back_2.pcm", "mpvr_bundle/ragnarock/pump_back_3.pcm", "mpvr_bundle/ragnarock/pump_back_4.pcm", "mpvr_bundle/ragnarock/pump_back_5.pcm", "mpvr_bundle/ragnarock/pump_back_6.pcm", "mpvr_bundle/ragnarock/pump_fwd_1.pcm", "mpvr_bundle/ragnarock/pump_fwd_2.pcm", "mpvr_bundle/ragnarock/pump_fwd_3.pcm", "mpvr_bundle/ragnarock/pump_fwd_4.pcm", "mpvr_bundle/ragnarock/pump_fwd_5.pcm", "mpvr_bundle/ragnarock/pump_fwd_6.pcm", "mpvr_bundle/ragnarock/pump_full_1.pcm", "mpvr_bundle/ragnarock/pump_full_2.pcm", "mpvr_bundle/ragnarock/pump_full_3.pcm", "mpvr_bundle/ragnarock/sword_out.pcm", "mpvr_bundle/ragnarock/sword_in.pcm"};   /* MPVR_HANDGUN_SND_DEV1567 */   /* MPVR_NEW_SOUNDS_DEV1522 (CC BY 4.0) */   /* MPVR_NEW_SOUNDS_DEV1521 (CC0) */
static const int kRate = 48000, kVoices = 24;   // DEV370: automatic fire
static std::vector<int16_t> g_pcm[CLIPS];
struct Voice { std::atomic<int> state{0}; const int16_t* data; int len, pos; float gl, gr; float fr = 0.f; bool sp = false, fix = false; float pan = 0.f, back = 0.f, lp = 0.f, bl = 0.f, br = 0.f; };   /* DEV655: where it is */   // state: 0 free, 1 being set, 2 playing
static Voice g_voice[kVoices];
static AAudioStream* g_stream;
static std::atomic<bool> g_ready{false}, g_busy{false}, g_dead{false};

static float knee(float x) { const float a = fabsf(x); if (a <= 20000.f) return x; const float y = 20000.f + 12767.f * (1.f - expf(-(a - 20000.f) / 12767.f)); return x < 0.f ? -y : y; }   // DEV656: a loud shot saturates softly
static aaudio_data_callback_result_t on_cb(AAudioStream*, void*, void* data, int32_t frames) {
    int16_t* out = (int16_t*)data;
    memset(out, 0, size_t(frames) * 4);
    static float rate = 1.f; const float tm = g_vrTimeMul, rt = tm > 0.02f && tm < 1.f ? (sqrtf(tm) < 0.4f ? 0.4f : sqrtf(tm)) : 1.f; rate += (rt - rate) * 0.15f;   // DEV623: deeper and slower in bullet time
    for (Voice& v : g_voice) {
        if (v.state.load(std::memory_order_acquire) != 2) continue;
        for (int i = 0; i < frames; i++) {
            if (v.pos >= v.len) break;
            const int nx = v.pos + 1 < v.len ? v.pos + 1 : v.pos; const float s = v.data[v.pos] + (v.data[nx] - v.data[v.pos]) * v.fr; v.fr += v.fix ? 1.f : rate; while (v.fr >= 1.f) { v.fr -= 1.f; v.pos++; }
            float ol = s, or_ = s; if (v.sp) { const float ap = fabsf(v.pan), bk = fmaxf(0.f, (float)v.pos + v.fr - ap * 28.f); const int i0 = (int)bk < v.len - 1 ? (int)bk : v.len - 1, i1 = i0 + 1 < v.len ? i0 + 1 : i0; const float ff = bk - floorf(bk), sf = v.data[i0] + (v.data[i1] - v.data[i0]) * ff; v.lp += (sf - v.lp) * (1.f - 0.6f * ap); const float sl = v.pan > 0.f ? v.lp : s, sr = v.pan < 0.f ? v.lp : s, kb = 1.f - 0.55f * v.back, lv = 1.f - 0.25f * v.back; v.bl += (sl - v.bl) * kb; v.br += (sr - v.br) * kb; ol = v.bl * lv; or_ = v.br * lv; }   /* DEV655: as the items (molotov_audio.h) */ int l = out[i * 2] + (int)(v.sp ? knee(ol * v.gl) : ol * v.gl), r = out[i * 2 + 1] + (int)(v.sp ? knee(or_ * v.gr) : or_ * v.gr);
            out[i * 2] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
            out[i * 2 + 1] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
        }
        if (v.pos >= v.len) { v.fr = 0.f; v.state.store(0, std::memory_order_release); }
    }
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void on_err(AAudioStream*, void*, aaudio_result_t) { g_ready.store(false); g_dead.store(true); }

// MPVR_FROM_GAME_SOUNDS_DEV1463: clips 4..22 from the player's own game (see patch_dev1463_apply.py)
static bool fg_read1463(const char* p, std::vector<int16_t>& o) { FILE* f = fopen(p, "rb"); if (!f) return false; fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > 4 * 1024 * 1024) { fclose(f); return false; } std::vector<int16_t> v(size_t(n) / 2); const bool ok = fread(v.data(), 2, v.size(), f) == v.size(); fclose(f); if (ok) o.swap(v); return ok; }
static bool fg_decode1463(const std::vector<uint8_t>& mp3, std::vector<int16_t>& out) {
    typedef void* MH; auto p_init = (int (*)())dlsym(g_lib, "mpg123_init"); auto p_new = (MH (*)(const char*, int*))dlsym(g_lib, "mpg123_new"); auto p_open = (int (*)(MH))dlsym(g_lib, "mpg123_open_feed");
    auto p_dec = (int (*)(MH, const unsigned char*, size_t, unsigned char*, size_t, size_t*))dlsym(g_lib, "mpg123_decode"); auto p_fmt = (int (*)(MH, long*, int*, int*))dlsym(g_lib, "mpg123_getformat"); auto p_del = (void (*)(MH))dlsym(g_lib, "mpg123_delete");
    if (!p_init || !p_new || !p_open || !p_dec || !p_fmt || !p_del) return false; p_init(); int err = 0; MH h = p_new(nullptr, &err); if (!h) return false; if (p_open(h) != 0) { p_del(h); return false; }
    std::vector<int16_t> raw; std::vector<unsigned char> buf(1 << 16); long rate = 0; int ch = 0, enc = 0; size_t done = 0; int r = p_dec(h, mp3.data(), mp3.size(), buf.data(), buf.size(), &done);
    for (int guard = 0; guard < 100000; guard++) { if (r == -11) p_fmt(h, &rate, &ch, &enc); if (done) { const size_t k = raw.size(); raw.resize(k + done / 2); memcpy(raw.data() + k, buf.data(), done / 2 * 2); }
        if (r != 0 && r != -11) break; r = p_dec(h, nullptr, 0, buf.data(), buf.size(), &done); }
    p_del(h); if (rate <= 0 || ch <= 0 || raw.empty()) return false;
    const size_t frames = raw.size() / (size_t)ch; std::vector<float> mono(frames); for (size_t i = 0; i < frames; i++) { float s = 0.f; for (int c = 0; c < ch; c++) s += raw[i * ch + c]; mono[i] = s / ch; }
    const size_t n = (size_t)((double)frames * kRate / rate); out.resize(n); for (size_t i = 0; i < n; i++) { const double x = (double)i * rate / kRate; const size_t a = (size_t)x; const double t = x - a; const float v0 = mono[std::min(a, frames - 1)], v1 = mono[std::min(a + 1, frames - 1)];
        const float v = (float)(v0 + (v1 - v0) * t); out[i] = (int16_t)std::max(-32768.f, std::min(32767.f, v)); }
    return true; }
static void* fg_worker1463(void*) {
    char dir[600]; snprintf(dir, sizeof dir, "%s/mpvr_fromgame", g_root); mkdir(dir, 0777); int made = 0, cached = 0, fromApk = 0, failed = 0;
    for (int c = 4; c <= 22; c++) { if (!g_pcm[c].empty()) { fromApk++; continue; }
        const char* nm = strrchr(kClip[c], '/'); nm = nm ? nm + 1 : kClip[c]; char base[96]; snprintf(base, sizeof base, "%s", nm); if (char* d = strrchr(base, '.')) *d = 0;
        char path[700]; snprintf(path, sizeof path, "%s/%s.pcm", dir, base); std::vector<int16_t> v;
        if (fg_read1463(path, v)) { g_pcm[c].swap(v); cached++; continue; }
        int off = 0, size = 0; bool found = false; for (int w = 0; w < 1800 && !(found = ws_orig_sound1463(base, &off, &size)); w++) usleep(100000);   /* the game builds its table at its start */
        if (!found || size <= 0 || size > 8 * 1024 * 1024) { LOG("MPVR_FROM_GAME_SOUNDS_DEV1463: %s: not in the game's sound table", base); failed++; continue; }
        char bank[600]; snprintf(bank, sizeof bank, "%s/MaxPayneSoundsv2.msf", g_root); std::vector<uint8_t> mp3(size_t(size), 0); bool rd = false;
        if (FILE* f = fopen(bank, "rb")) { rd = fseek(f, off, SEEK_SET) == 0 && fread(mp3.data(), 1, mp3.size(), f) == mp3.size(); fclose(f); }
        if (!rd || !fg_decode1463(mp3, v)) { LOG("MPVR_FROM_GAME_SOUNDS_DEV1463: %s: %s", base, rd ? "the game's MP3 decoder failed" : "the player's sound bank not readable"); failed++; continue; }
        if (FILE* f = fopen(path, "wb")) { fwrite(v.data(), 2, v.size(), f); fclose(f); }
        LOG("MPVR_FROM_GAME_SOUNDS_DEV1463: %s made from the player's game (%d bytes MP3 -> %zu samples at 48 kHz)", base, size, v.size()); g_pcm[c].swap(v); made++; }
    { int own = 0, game = 0, none = 0; for (int c = 23; c <= 32; c++) { if (!g_pcm[c].empty()) { own++; continue; } if (!g_pcm[c - 19].empty()) { g_pcm[c] = g_pcm[c - 19]; game++; } else none++; }   /* MPVR_NO_GAME_SOUNDS_DEV1467 */
      LOG("MPVR_NO_GAME_SOUNDS_DEV1467: the NEW bank's shots: %d from the player's folder, %d the shots made from the player's game, %d none", own, game, none); }
    { static const char* const kSlo[5] = {"characters\\slow_motion\\slomo_start", "menu\\slomo_heartbeat", "characters\\slow_motion\\slomo_end", "characters\\footsteps\\default_left_01", "characters\\footsteps\\default_right_01"};   /* MPVR_SLOMO_MENU_DEV1509 */
      for (int q = 0; q < 5; q++) { const int c = SLOSTART + q; if (!g_pcm[c].empty()) continue; const char* nm = strrchr(kSlo[q], '\\') + 1; char path[700]; snprintf(path, sizeof path, "%s/%s.pcm", dir, nm); std::vector<int16_t> v;
        if (fg_read1463(path, v)) { g_pcm[c].swap(v); LOG("MPVR_SLOMO_MENU_DEV1509: %s from its saved copy", nm); continue; }
        int off = 0, size = 0; bool found = false; for (int w = 0; w < 600 && !(found = ws_orig_any1509(kSlo[q], &off, &size)); w++) usleep(100000);
        if (!found || size <= 0 || size > 8 * 1024 * 1024) { LOG("MPVR_SLOMO_MENU_DEV1509: %s: not in the game's sound table", kSlo[q]); continue; }
        char bank[600]; snprintf(bank, sizeof bank, "%s/MaxPayneSoundsv2.msf", g_root); std::vector<uint8_t> mp3(size_t(size), 0); bool rd = false;
        if (FILE* f = fopen(bank, "rb")) { rd = fseek(f, off, SEEK_SET) == 0 && fread(mp3.data(), 1, mp3.size(), f) == mp3.size(); fclose(f); }
        if (!rd || !fg_decode1463(mp3, v)) { LOG("MPVR_SLOMO_MENU_DEV1509: %s: %s", nm, rd ? "the game's MP3 decoder failed" : "the player's sound bank not readable"); continue; }
        if (FILE* f = fopen(path, "wb")) { fwrite(v.data(), 2, v.size(), f); fclose(f); }
        LOG("MPVR_SLOMO_MENU_DEV1509: %s made from the player's game (%zu samples)", nm, v.size()); g_pcm[c].swap(v); } }
    LOG("MPVR_FROM_GAME_SOUNDS_DEV1463: shot / reload sounds: %d made from the player's game now, %d from its saved copy, %d still in the APK, %d failed", made, cached, fromApk, failed); return nullptr; }
static void* worker(void*) {
    if (g_pcm[0].empty() && g_app && g_app->activity && g_app->activity->assetManager) {
        for (int c = 0; c < CLIPS; c++) {
            AAsset* a = AAssetManager_open(g_app->activity->assetManager, kClip[c], AASSET_MODE_BUFFER);
            if (!a) { if (!strncmp(kClip[c], "mpvr_bundle/ragnarock/", 22)) { char rp[700]; snprintf(rp, sizeof rp, "%s/ragnarock/%s", g_root, kClip[c] + 22); std::vector<int16_t> v; if (fg_read1463(rp, v)) g_pcm[c].swap(v); } continue; }   /* MPVR_NO_GAME_SOUNDS_DEV1467: not in the APK: the copy the bundle placed */
            const off_t n = AAsset_getLength(a);
            if (n > 0 && n < 2 * 1024 * 1024) { g_pcm[c].resize(size_t(n) / 2); memcpy(g_pcm[c].data(), AAsset_getBuffer(a), g_pcm[c].size() * 2); }
            AAsset_close(a);
        }
    }
    { static bool fg; if (!fg) { fg = true; pthread_t t; if (pthread_create(&t, nullptr, fg_worker1463, nullptr) == 0) pthread_detach(t); } }   /* MPVR_FROM_GAME_SOUNDS_DEV1463 */
    if (g_stream) { AAudioStream_close(g_stream); g_stream = nullptr; }
    g_dead.store(false);
    AAudioStreamBuilder* b = nullptr;
    if (AAudio_createStreamBuilder(&b) == AAUDIO_OK) {
        AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
        AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
        AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
        AAudioStreamBuilder_setSampleRate(b, kRate);
        AAudioStreamBuilder_setChannelCount(b, 2);
        AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
        AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME);
        AAudioStreamBuilder_setContentType(b, AAUDIO_CONTENT_TYPE_SONIFICATION);
        AAudioStreamBuilder_setDataCallback(b, on_cb, nullptr);
        AAudioStreamBuilder_setErrorCallback(b, on_err, nullptr);
        const aaudio_result_t r = AAudioStreamBuilder_openStream(b, &g_stream);
        AAudioStreamBuilder_delete(b);
        if (r == AAUDIO_OK && AAudioStream_requestStart(g_stream) == AAUDIO_OK) g_ready.store(true);
        else if (r == AAUDIO_OK) { AAudioStream_close(g_stream); g_stream = nullptr; }
        LOG("MPVR_HANDLING_SOUND_0900: enhanced clips %d/%d/%d/%d samples, stream %s", (int)g_pcm[0].size(), (int)g_pcm[1].size(),
            (int)g_pcm[2].size(), (int)g_pcm[3].size(), g_ready.load() ? "open" : "FAILED");
    }
    g_busy.store(false);
    return nullptr;
}
// Loads the clips and opens the stream off the game thread (first call, and again after the audio device was lost).
static void prepare() {
    if (g_ready.load() || g_busy.exchange(true)) return;
    pthread_t t;
    if (pthread_create(&t, nullptr, worker, nullptr) == 0) pthread_detach(t);
    else g_busy.store(false);
}
static void play(int clip, float gl, float gr) {
    if (!g_ready.load()) { prepare(); return; }
    if (clip < 0 || clip >= CLIPS || g_pcm[clip].empty()) return;
    for (Voice& v : g_voice) {
        int expect = 0;
        if (!v.state.compare_exchange_strong(expect, 1, std::memory_order_acquire)) continue;
        v.data = g_pcm[clip].data(); v.len = (int)g_pcm[clip].size(); v.pos = 0; v.gl = gl; v.gr = gr; v.sp = false; v.fix = false;
        v.state.store(2, std::memory_order_release);
        return;
    }
}
static bool ready() { return g_ready.load(); }
static bool has(int clip) { return clip >= 0 && clip < CLIPS && !g_pcm[clip].empty(); }
static void play_at(int clip, float gl, float gr, float pan, float back) {   // DEV655
    if (!has(clip) || !g_ready.load()) return;
    for (Voice& v : g_voice) {
        int expect = 0;
        if (!v.state.compare_exchange_strong(expect, 1, std::memory_order_acquire)) continue;
        v.data = g_pcm[clip].data(); v.len = (int)g_pcm[clip].size(); v.pos = 0; v.fr = 0.f; v.gl = gl; v.gr = gr; v.sp = true; v.fix = false; v.pan = pan; v.back = back; v.lp = v.bl = v.br = 0.f;
        v.state.store(2, std::memory_order_release);
        return;
    }
}
static int play_fix(int clip, float g) {   /* MPVR_SLOMO_MENU_DEV1509: not slowed by the bullet time; returns the voice */
    if (!g_ready.load()) { prepare(); return -1; } if (!has(clip)) return -1;
    for (int i = 0; i < kVoices; i++) { Voice& v = g_voice[i]; int e = 0; if (!v.state.compare_exchange_strong(e, 1, std::memory_order_acquire)) continue;
        v.data = g_pcm[clip].data(); v.len = (int)g_pcm[clip].size(); v.pos = 0; v.fr = 0.f; v.gl = g; v.gr = g; v.sp = false; v.fix = true; v.state.store(2, std::memory_order_release); return i; }
    return -1; }
}   // namespace hsnd
