// MPVR_MUSIC_DEV19: the Discman's own MP3 / OGG player. Included only by holsters.cpp (one translation unit).
// Files: <g_root>/music/*.mp3, *.ogg (sorted by file name, scanned at start and when the VR menu opens, never per frame).
// Decoding: the system's MediaExtractor / MediaCodec (libmediandk, loaded with dlopen) on a low-priority worker thread, streamed in small chunks into a
// 64k-frame ring; output: its own AAudio stream (power saving mode). Nothing here touches the game's OpenAL weapon sources or the render thread's frame:
// the render / game thread only sets atomic flags (play, pause, next, previous). The game's time scale (Bullet Time) does not reach this thread.
#pragma once
#include <aaudio/AAudio.h>
#include <algorithm>
#include <atomic>
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <math.h>
#include <string.h>
#include <mutex>
#include <pthread.h>
#include <string>
#include <strings.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <vector>

bool g_musicHouse;   /* DEV671: in the house MUSIC OFF does not count */ float g_musicOn = 1.f, g_musicVolume = 50.f, g_musicTrack = 0.f;   // menu: MUSIC, MUSIC VOLUME (0..100), CURRENT TRACK (index)
const char* g_musicChoiceNames[130];
int g_musicChoiceCount = 1;

namespace mus {
constexpr int kRate = 48000;
constexpr uint32_t kRing = 1u << 16;   // frames
constexpr int kMaxTracks = 128;

struct CodecInfo { int32_t offset; int32_t size; int64_t presentationTimeUs; uint32_t flags; };
struct Api {
    bool ok = false;
    void* (*exNew)();
    int (*exDelete)(void*);
    int (*exSetFd)(void*, int, long, long);
    size_t (*exTracks)(void*);
    void* (*exFormat)(void*, size_t);
    int (*exSelect)(void*, size_t);
    long (*exRead)(void*, uint8_t*, size_t);
    int64_t (*exTime)(void*);
    bool (*exAdvance)(void*);
    bool (*fmtStr)(void*, const char*, const char**);
    bool (*fmtI32)(void*, const char*, int32_t*);
    int (*fmtDelete)(void*);
    void* (*cCreate)(const char*);
    int (*cConfigure)(void*, const void*, void*, void*, uint32_t);
    int (*cStart)(void*);
    int (*cStop)(void*);
    int (*cDelete)(void*);
    long (*cDequeueIn)(void*, int64_t);
    uint8_t* (*cGetIn)(void*, size_t, size_t*);
    int (*cQueueIn)(void*, size_t, long, size_t, uint64_t, uint32_t);
    long (*cDequeueOut)(void*, CodecInfo*, int64_t);
    uint8_t* (*cGetOut)(void*, size_t, size_t*);
    int (*cRelease)(void*, size_t, bool);
    void* (*cOutFormat)(void*);
};
static Api A;

static std::mutex g_mx;
static std::vector<std::string> g_files;
static std::string g_dir;
static bool g_scanned;
static std::atomic<int> g_cur{0};
static std::atomic<int> g_gen{1};
static std::atomic<bool> g_play{false}, g_appPause{false}, g_started{false}, g_decOpen{false}, g_flushReq{false}, g_streamDead{false};
static AAudioStream* g_stream;
static int16_t g_ring[kRing * 2];
static std::atomic<uint32_t> g_wr{0}, g_rd{0};
static char g_names[kMaxTracks + 1][40]; static std::atomic<uint32_t> g_playedFrames{0};   // DEV649: only read for the display's time

static float gain() { float v = g_musicVolume / 100.f; v = v < 0.f ? 0.f : v > 1.f ? 1.f : v; return v * sqrtf(v); }

static aaudio_data_callback_result_t on_cb(AAudioStream*, void*, void* data, int32_t frames) {
    static float cur;   // callback thread only
    int16_t* out = (int16_t*)data;
    if (g_flushReq.load(std::memory_order_acquire)) { g_rd.store(g_wr.load(std::memory_order_acquire), std::memory_order_release); cur = 0.f; g_flushReq.store(false, std::memory_order_release); g_playedFrames.store(0, std::memory_order_relaxed); }
    const bool stopped = !g_play.load(std::memory_order_relaxed) || g_appPause.load(std::memory_order_relaxed) || (g_musicOn < 0.5f && !g_musicHouse);
    const float target = stopped ? 0.f : gain();
    if (stopped && cur <= 1e-4f) { memset(out, 0, size_t(frames) * 4); return AAUDIO_CALLBACK_RESULT_CONTINUE; }   // paused: nothing is consumed
    const uint32_t wr = g_wr.load(std::memory_order_acquire);
    uint32_t rd = g_rd.load(std::memory_order_relaxed);
    const float step = 1.f / (0.03f * kRate);   // 30 ms fades: no clicks on pause / resume / volume
    int i = 0;
    for (; i < frames && rd != wr; i++, rd++) {
        const float d = target - cur;
        cur += d > step ? step : d < -step ? -step : d;
        const int16_t* s = &g_ring[(rd & (kRing - 1)) * 2];
        out[i * 2] = (int16_t)(s[0] * cur); out[i * 2 + 1] = (int16_t)(s[1] * cur);
    }
    if (i > 0) g_playedFrames.fetch_add((uint32_t)i, std::memory_order_relaxed);   // DEV649
    if (i < frames) memset(out + i * 2, 0, size_t(frames - i) * 4);
    g_rd.store(rd, std::memory_order_release);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void on_err(AAudioStream*, void*, aaudio_result_t) { g_streamDead.store(true); }

static bool stream_open() {   // worker thread only
    if (g_stream) { AAudioStream_close(g_stream); g_stream = nullptr; }
    g_streamDead.store(false);
    AAudioStreamBuilder* b = nullptr;
    if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return false;
    AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_POWER_SAVING);
    AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setSampleRate(b, kRate);
    AAudioStreamBuilder_setChannelCount(b, 2);
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME);
    AAudioStreamBuilder_setContentType(b, AAUDIO_CONTENT_TYPE_MUSIC);
    AAudioStreamBuilder_setDataCallback(b, on_cb, nullptr);
    AAudioStreamBuilder_setErrorCallback(b, on_err, nullptr);
    aaudio_result_t r = AAudioStreamBuilder_openStream(b, &g_stream);
    AAudioStreamBuilder_delete(b);
    if (r != AAUDIO_OK) { g_stream = nullptr; LOG("MPVR_MUSIC_DEV19: AAudio open failed %d", (int)r); return false; }
    AAudioStream_setBufferSizeInFrames(g_stream, AAudioStream_getFramesPerBurst(g_stream) * 4);
    r = AAudioStream_requestStart(g_stream);
    LOG("MPVR_MUSIC_DEV19: music stream %d Hz start=%d", (int)AAudioStream_getSampleRate(g_stream), (int)r);
    return r == AAUDIO_OK;
}

static bool load_api() {
    void* h = dlopen("libmediandk.so", RTLD_NOW);
    if (!h) return false;
#define L(f, n) *(void**)&A.f = dlsym(h, n); if (!A.f) return false;
    L(exNew, "AMediaExtractor_new") L(exDelete, "AMediaExtractor_delete") L(exSetFd, "AMediaExtractor_setDataSourceFd")
    L(exTracks, "AMediaExtractor_getTrackCount") L(exFormat, "AMediaExtractor_getTrackFormat") L(exSelect, "AMediaExtractor_selectTrack")
    L(exRead, "AMediaExtractor_readSampleData") L(exTime, "AMediaExtractor_getSampleTime") L(exAdvance, "AMediaExtractor_advance")
    L(fmtStr, "AMediaFormat_getString") L(fmtI32, "AMediaFormat_getInt32") L(fmtDelete, "AMediaFormat_delete")
    L(cCreate, "AMediaCodec_createDecoderByType") L(cConfigure, "AMediaCodec_configure") L(cStart, "AMediaCodec_start")
    L(cStop, "AMediaCodec_stop") L(cDelete, "AMediaCodec_delete") L(cDequeueIn, "AMediaCodec_dequeueInputBuffer")
    L(cGetIn, "AMediaCodec_getInputBuffer") L(cQueueIn, "AMediaCodec_queueInputBuffer") L(cDequeueOut, "AMediaCodec_dequeueOutputBuffer")
    L(cGetOut, "AMediaCodec_getOutputBuffer") L(cRelease, "AMediaCodec_releaseOutputBuffer") L(cOutFormat, "AMediaCodec_getOutputFormat")
#undef L
    return true;
}

struct Dec {
    void* ex = nullptr; void* c = nullptr; int fd = -1;
    int rate = kRate, ch = 2;
    bool inEos = false, outEos = false, open = false, haveRs = false;
    double pos = 0; float pl = 0, pr = 0;
};
static void dec_close(Dec& d) {
    if (d.c) { A.cStop(d.c); A.cDelete(d.c); d.c = nullptr; }
    if (d.ex) { A.exDelete(d.ex); d.ex = nullptr; }
    if (d.fd >= 0) { close(d.fd); d.fd = -1; }
    d.open = false; g_decOpen.store(false);
}
static bool dec_open(Dec& d, const std::string& path) {
    dec_close(d);
    d = Dec();
    d.fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (d.fd < 0) return false;
    const off_t len = lseek(d.fd, 0, SEEK_END);
    if (len <= 0) { dec_close(d); return false; }
    d.ex = A.exNew();
    if (!d.ex || A.exSetFd(d.ex, d.fd, 0, (long)len) != 0) { dec_close(d); return false; }
    const size_t n = A.exTracks(d.ex);
    for (size_t i = 0; i < n && !d.c; i++) {
        void* f = A.exFormat(d.ex, i);
        if (!f) continue;
        const char* mime = nullptr;
        if (A.fmtStr(f, "mime", &mime) && mime && !strncmp(mime, "audio/", 6)) {
            int32_t r = 0, c = 0;
            A.fmtI32(f, "sample-rate", &r); A.fmtI32(f, "channel-count", &c);
            void* codec = A.cCreate(mime);
            if (codec && A.exSelect(d.ex, i) == 0 && A.cConfigure(codec, f, nullptr, nullptr, 0) == 0 && A.cStart(codec) == 0) {
                d.c = codec; if (r > 0) d.rate = r; if (c > 0) d.ch = c;
            } else if (codec) A.cDelete(codec);
        }
        A.fmtDelete(f);
    }
    if (!d.c) { dec_close(d); return false; }
    d.open = true; g_decOpen.store(true);
    return true;
}

// Pushes decoded 16-bit PCM into the ring, resampled (linear) to 48 kHz stereo. Returns false when the track changed meanwhile.
static bool push(Dec& d, const int16_t* in, int frames, int myGen) {
    if (frames <= 0 || d.ch <= 0) return true;
    static std::vector<float> x;
    x.resize(size_t(frames) * 2);
    for (int i = 0; i < frames; i++) {
        const int16_t* s = in + size_t(i) * d.ch;
        x[i * 2] = s[0]; x[i * 2 + 1] = d.ch > 1 ? s[1] : s[0];
    }
    if (!d.haveRs) { d.haveRs = true; d.pl = x[0]; d.pr = x[1]; d.pos = 0; }
    const double step = double(d.rate) / kRate;
    auto at = [&](int j, int c) { return j < 0 ? (c ? d.pr : d.pl) : x[size_t(j) * 2 + c]; };
    while (d.pos < frames - 1) {
        uint32_t wr = g_wr.load(std::memory_order_relaxed);
        if (kRing - (wr - g_rd.load(std::memory_order_acquire)) < 64) {   // ring full: wait for the audio thread
            if (g_gen.load() != myGen) return false;
            usleep(8000);
            continue;
        }
        const int room = int(kRing - (wr - g_rd.load(std::memory_order_acquire)));
        for (int k = 0; k < 256 && k < room && d.pos < frames - 1; k++) {
            const int i = (int)d.pos; const float f = float(d.pos - i);
            int16_t* o = &g_ring[(wr & (kRing - 1)) * 2];
            for (int c = 0; c < 2; c++) { const float a = at(i, c), b = at(i + 1, c); const float v = a + (b - a) * f; o[c] = (int16_t)(v > 32767.f ? 32767.f : v < -32768.f ? -32768.f : v); }
            wr++; d.pos += step;
        }
        g_wr.store(wr, std::memory_order_release);
    }
    d.pos -= frames; d.pl = x[size_t(frames - 1) * 2]; d.pr = x[size_t(frames - 1) * 2 + 1];
    return true;
}

// one decode step: 1 = progress, 0 = idle, -1 = end of track / error
static int dec_step(Dec& d, int myGen) {
    int progress = 0;
    if (!d.inEos) {
        const long idx = A.cDequeueIn(d.c, 0);
        if (idx >= 0) {
            size_t cap = 0; uint8_t* buf = A.cGetIn(d.c, (size_t)idx, &cap);
            long n = buf ? A.exRead(d.ex, buf, cap) : -1;
            if (n < 0) { A.cQueueIn(d.c, (size_t)idx, 0, 0, 0, 4); d.inEos = true; }
            else { A.cQueueIn(d.c, (size_t)idx, 0, (size_t)n, (uint64_t)A.exTime(d.ex), 0); A.exAdvance(d.ex); }
            progress = 1;
        }
    }
    CodecInfo info{};
    const long o = A.cDequeueOut(d.c, &info, 10000);
    if (o >= 0) {
        size_t sz = 0; uint8_t* out = A.cGetOut(d.c, (size_t)o, &sz);
        if (out && info.size > 0 && (size_t)info.offset + (size_t)info.size <= sz)
            if (!push(d, (const int16_t*)(out + info.offset), info.size / (2 * d.ch), myGen)) { A.cRelease(d.c, (size_t)o, false); return 0; }
        A.cRelease(d.c, (size_t)o, false);
        if (info.flags & 4) return -1;
        progress = 1;
    } else if (o == -2) {
        void* f = A.cOutFormat(d.c);
        if (f) { int32_t r = 0, c = 0; if (A.fmtI32(f, "sample-rate", &r) && r > 0) d.rate = r; if (A.fmtI32(f, "channel-count", &c) && c > 0) d.ch = c; A.fmtDelete(f); }
        progress = 1;
    } else if (o < -3) return -1;
    return progress;
}

static int count() { std::lock_guard<std::mutex> l(g_mx); return (int)g_files.size(); }
static void advance_auto() {   // end of a track: the next one (after the last the first)
    std::lock_guard<std::mutex> l(g_mx);
    const int n = (int)g_files.size();
    if (n <= 0) return;
    const int i = (g_cur.load() + 1) % n;
    g_cur.store(i); g_musicTrack = (float)i; g_gen.fetch_add(1);
}

static void* worker(void*) {
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10);
    if (!A.ok) { LOG("MPVR_MUSIC_DEV19: MediaCodec API not available, music off"); g_started.store(false); return nullptr; }
    stream_open();
    Dec d;
    int myGen = 0, fails = 0, idleMs = 0;
    for (;;) {
        if (g_streamDead.load()) { stream_open(); }
        if (myGen != g_gen.load()) {
            myGen = g_gen.load();
            std::string path;
            { std::lock_guard<std::mutex> l(g_mx); const int i = g_cur.load(); if (i >= 0 && i < (int)g_files.size()) path = g_dir + "/" + g_files[i]; }
            dec_close(d);
            g_flushReq.store(true);
            for (int w = 0; w < 100 && g_flushReq.load() && g_gen.load() == myGen; w++) usleep(2000);
            if (!path.empty() && dec_open(d, path)) { LOG("MPVR_MUSIC_DEV19: playing %s", path.c_str()); }
            else {
                LOG("MPVR_MUSIC_DEV19: cannot open %s", path.c_str());
                if (!path.empty() && ++fails < count()) advance_auto();   // a bad file is skipped (once around the list at most)
                else { fails = 0; g_play.store(false); }
            }
            continue;
        }
        if (!d.open) { usleep(30000); continue; }
        const uint32_t used = g_wr.load() - g_rd.load();
        if (used > kRing * 3 / 4) { usleep(15000); continue; }   // enough buffered (also while paused)
        const int r = dec_step(d, myGen);
        if (r < 0) { advance_auto(); fails = 0; continue; }   // end of the track: the next one (the reopen closes this one)
        if (r == 0) { if (++idleMs > 400) { idleMs = 0; dec_close(d); if (++fails < count()) advance_auto(); else { fails = 0; g_play.store(false); } } else usleep(5000); }
        else { idleMs = 0; fails = 0; }
    }
    return nullptr;
}

static void ensure_started() {
    if (g_started.exchange(true)) return;
    if (!A.ok) A.ok = load_api();
    pthread_t t;
    if (pthread_create(&t, nullptr, worker, nullptr) == 0) pthread_detach(t);
    else g_started.store(false);
}

static bool audio_name(const char* n, size_t len) {
    return len > 4 && (!strcasecmp(n + len - 4, ".mp3") || !strcasecmp(n + len - 4, ".ogg"));
}
}   // namespace mus

// ---- API used by the menu, the input and the host (all non-blocking; the scan is one directory read) ----
int music_track_count() { return mus::count(); }

void music_refresh() {   // at start and whenever the VR menu opens
    std::string dir = std::string(g_root) + "/music";
    mkdir(dir.c_str(), 0775);   // the folder players copy their songs into
    std::vector<std::string> files;
    if (DIR* d = opendir(dir.c_str())) {
        while (dirent* e = readdir(d)) {
            const size_t len = strlen(e->d_name);
            if (e->d_name[0] == '.' || !mus::audio_name(e->d_name, len) || (int)files.size() >= mus::kMaxTracks) continue;
            struct stat st;
            if (stat((dir + "/" + e->d_name).c_str(), &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) files.push_back(e->d_name);
        }
        closedir(d);
    }
    std::sort(files.begin(), files.end(), [](const std::string& a, const std::string& b) { int c = strcasecmp(a.c_str(), b.c_str()); return c ? c < 0 : a < b; });
    std::lock_guard<std::mutex> l(mus::g_mx);
    std::string curName;
    const int oldCur = mus::g_cur.load();
    if (mus::g_scanned && oldCur >= 0 && oldCur < (int)mus::g_files.size()) curName = mus::g_files[oldCur];
    const bool changed = files != mus::g_files;
    mus::g_dir = dir; mus::g_files = files;
    int cur = 0;
    if (!mus::g_scanned) cur = (int)(g_musicTrack + 0.5f);
    else if (!curName.empty()) { auto it = std::find(files.begin(), files.end(), curName); cur = it != files.end() ? (int)(it - files.begin()) : 0; }
    if (cur < 0 || cur >= (int)files.size()) cur = 0;
    const bool sameTrack = mus::g_scanned && !curName.empty() && cur < (int)files.size() && files[cur] == curName;
    mus::g_scanned = true;
    mus::g_cur.store(cur); g_musicTrack = (float)cur;
    if (changed && !sameTrack && mus::g_started.load()) mus::g_gen.fetch_add(1);
    const int n = (int)files.size();
    for (int i = 0; i < n; i++) {
        char* o = mus::g_names[i]; int k = 0;
        const std::string& fn = files[i];
        for (size_t q = 0; q + 4 < fn.size() && k < 36; q++) o[k++] = (fn[q] >= 32 && fn[q] < 127) ? fn[q] : '?';
        o[k] = 0; g_musicChoiceNames[i] = o;
    }
    if (n == 0) { g_musicChoiceNames[0] = "NO MP3/OGG IN MUSIC FOLDER"; g_musicChoiceCount = 1; }
    else g_musicChoiceCount = n;
    LOG("MPVR_MUSIC_DEV19: %d tracks in %s", n, dir.c_str());
}

bool music_playing_now() { return mus::g_play.load(); } float music_seconds() { return (float)mus::g_playedFrames.load(std::memory_order_relaxed) / (float)mus::kRate; } int music_current() { return mus::g_cur.load(); }   // DEV649
void music_select(int index) {
    const int n = mus::count();
    if (n <= 0 || index < 0 || index >= n || index == mus::g_cur.load()) return;
    mus::g_cur.store(index); g_musicTrack = (float)index;
    if (mus::g_started.load()) mus::g_gen.fetch_add(1);   // while paused the new track is only prepared
}
void music_step(int dir) {   // X = -1, Y = +1; after the last track the first and back
    const int n = mus::count();
    if (n <= 0) return;
    const int i = ((mus::g_cur.load() + dir) % n + n) % n;
    if (n == 1) { if (mus::g_started.load()) mus::g_gen.fetch_add(1); return; }
    music_select(i);
}
void music_toggle() {   // L3
    if (mus::count() <= 0) return;
    if (mus::g_play.load()) { mus::g_play.store(false); return; }
    mus::g_play.store(true);
    if (!mus::g_started.load()) mus::ensure_started();
    else if (!mus::g_decOpen.load()) mus::g_gen.fetch_add(1);   // retry after a failure
}
void music_on_settings() { if (g_musicOn < 0.5f && !g_musicHouse) mus::g_play.store(false); }
void music_set_paused(bool p) { mus::g_appPause.store(p); }   // headset off / app paused (called from the audio host)
