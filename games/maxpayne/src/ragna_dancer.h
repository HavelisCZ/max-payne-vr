// DEV310: RAGNA ROCK - TECHNO DANCER. Included in gun.cpp after encounters.h (uses world_to_track, floor_y, surf_room_id, vr_max_room, player_now,
// g_handWorldRot, holster_marker and the 3D sound hooks orig_r3d_play / orig_r3d_stopall). Active in the DEV package only.
// A decorative dancer on the club stage of part1_level5 (Ragna Rock) and a techno track in place of the club's own music.
// - The dancer is not a game object: no character, no AI, no collision, not an enemy, in no mission rule. A skinned mesh with a baked looping animation, drawn
//   in the VR scene pass (StopSceneFill) against the scene's depth: one draw call per eye, static GPU buffers, a 64-bone palette, no lights. Out of both eyes'
//   view nothing is drawn and no pose is computed; the dance clock keeps running (synchronised to the music).
// - Nothing is bundled; the user supplies the files: <root>/ragnarock/dancer.mpdancer (tools_ragnarock/mpdancer_export.py makes it from a .glb) and the first
//   .ogg / .mp3 / .m4a / .wav / .flac in <root>/ragnarock/. Without a model a placed dancer is shown as markers.
// - The club is recognised by its rooms (disco2, DISCO_way, backstage1 in one level). Settings: <root>/mpvr_ragnarock_dancer.txt (SAVE CONFIGURATION); the place is
//   kept in the stage room's own coordinates (room name hash), so it belongs to this scene only.
// - The club music is the 3D sound pair ragnarock_close / ragnarock_far that the level's FSM plays on ::disco2::music_do and stops with A_StopAll3DSounds. While the
//   techno is on, those plays are held back (each message is copied once) and the techno follows the club's own on / off. The original is stopped before the
//   techno fades in (1.5 s); the techno switched off fades out (1 s) and only then the copied messages are played to the same object, as the level sent them.
//   Never both at once. The positional techno has its own AAudio stream: distance gain, stereo pan from the head, a low-pass with distance.
#pragma once
#include <GLES3/gl3.h>
#include <aaudio/AAudio.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaExtractor.h>
#include <media/NdkMediaFormat.h>
#include <atomic>
#include <dirent.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include <algorithm>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

void holster_marker(const float p[3], bool red);   // holsters.cpp
bool discman_playing();   // holsters.cpp (DEV315)
// menu (settings.cpp, page RAGNA ROCK - TECHNO DANCER): values edited in place, saved only by SAVE CONFIGURATION
float g_rdDancer = 1.f, g_rdMusic = 1.f, g_rdAnim = 1.f, g_rdOff[3] = {0.f, 0.f, 0.f}, g_rdRot = 0.f, g_rdScale = 1.f, g_rdVol = 70.f, g_rdDist = 25.f,
      g_rdBpm = 0.f, g_rdBeat = 0.f, g_rdBright = 0.8f, g_rdClip = 0.f;   // DEV312: 0 DANCE, 1 DANCE FASTER, 2 VIKING POINT
float g_rdSpeed = 1.f, g_rdLoop = 1.f;   // DEV313: ANIMATION SPEED, LOOP ANIMATION
float g_rdBeard = 1.f, g_rdMoust = 1.f, g_rdHairCol = 0.f;   // DEV320: chosen beard / moustache (0 none, k the k-th part of the group), colour
const char* g_rdBeardNames[12] = {"NONE", "-", "-", "-", "-", "-", "-", "-", "-", "-", "-", "-"}; const char* g_rdMoustNames[12] = {"NONE", "-", "-", "-", "-", "-", "-", "-", "-", "-", "-", "-"};
int g_rdBeardN = 1, g_rdMoustN = 1;   // DEV320: menu choices (NONE + the parts the model has)
// DEV328: HAIR & BEARD EDITOR (ragna_hair.h): styles, lengths in cm (sides in mm), density %, colours of a 12-colour palette
float g_hbBeard = 2.f, g_hbBeardLen = 0.3f, g_hbMoustLen = 0.5f, g_hbSide = 1.5f, g_hbNeck = 0.f, g_hbDens = 100.f, g_hbBeardCol = 1.f, g_hbHair = 6.f, g_hbTop = 0.2f, g_hbSides = 4.f, g_hbBraid = 30.f, g_hbWrap = 1.f, g_hbHairCol = 5.f;   // DEV331: the saved look
float g_hbPtLen = 14.f, g_hbPtY = 0.f, g_hbPtX = 0.f, g_hbPtAng = 15.f, g_hbPtDroop = 35.f, g_hbPtThick = 2.4f, g_hbPtBraid = 0.f, g_hbBbLen = 14.f, g_hbBbY = 0.f, g_hbBbZ = 0.75f, g_hbBbThick = 2.f,
      g_hbImpX = -0.5f, g_hbImpY = 1.75f, g_hbImpZ = -3.5f, g_hbImpScale = 110.f, g_hbImpTilt = 0.f, g_hbImpFlip = 0.f;   // DEV329: ponytail, beard braid, imported beard
void ragna_hair_tv_preset() { g_hbHair = 7.f; g_hbTop = 3.f; g_hbSides = 4.f; g_hbHairCol = 0.f; g_hbPtLen = 14.f; g_hbPtY = 0.f; g_hbPtX = 0.f; g_hbPtAng = 15.f; g_hbPtDroop = 35.f; g_hbPtThick = 2.4f; g_hbPtBraid = 0.f; g_hbWrap = 1.f;
    g_hbBeard = 2.f; g_hbBeardLen = 5.f; g_hbMoustLen = 2.f; g_hbSide = 1.5f; g_hbNeck = 0.f; g_hbDens = 85.f; g_hbBeardCol = 1.f; g_hbBbLen = 14.f; g_hbBbY = 0.f; g_hbBbZ = 0.f; g_hbBbThick = 1.8f; }   // DEV329: the photos
float g_hbBAsset = 2.f, g_hbMAsset = 1.f, g_hbMDens = 90.f, g_hbMScale = 85.f, g_hbMY = 0.3f, g_hbEye = 3.f, g_hbEyeSize = 100.f, g_hbEyeDepth = -9.f, g_hbExpr = 4.f, g_hbLayers = 1.f,
      g_lkHair = 3.f, g_lkBeard = 5.f, g_lkMoust = 1.f;
float g_hbMZ = 0.f, g_hbHModel = 0.f, g_hbHScale = 100.f, g_hbHY = 0.f, g_hbHZ = 0.f;   // DEV331: moustache forward / back, the hair model   // DEV330: models, eyes, expression, the LOOK presets
void ragna_hair_look(int which) {   // DEV330: a LOOK preset row changed: it sets the detailed values below it (they stay editable)
    if (which == 0) {
        const int k = (int)(g_lkHair + 0.5f); g_hbPtLen = 0.f;
        if (k == 0) g_hbHair = 0.f; else if (k == 1) { g_hbHair = 1.f; g_hbSides = 3.f; } else if (k == 2) { g_hbHair = 2.f; g_hbTop = 2.f; }
        else { g_hbHair = 7.f; g_hbTop = 3.f; g_hbSides = 4.f; g_hbPtLen = 14.f; g_hbPtY = 0.f; g_hbPtX = 0.f; g_hbPtAng = 15.f; g_hbPtDroop = 35.f; g_hbPtThick = 2.4f; g_hbPtBraid = 0.f; g_hbWrap = 1.f; }
    } else if (which == 1) {
        const int k = (int)(g_lkBeard + 0.5f); g_hbBAsset = 0.f; g_hbBbLen = 0.f; g_hbImpX = g_hbImpY = g_hbImpZ = 0.f; g_hbImpScale = 100.f; g_hbImpTilt = 0.f; g_hbImpFlip = 0.f;
        g_hbBeard = k == 0 ? 0.f : 1.f; g_hbBeardLen = k == 1 ? 0.15f : k == 2 ? 0.35f : 0.2f; g_hbSide = 1.5f; g_hbNeck = 0.f; g_hbDens = k == 1 ? 55.f : 90.f;
        if (k == 3) g_hbBAsset = 4.f; else if (k == 4) g_hbBAsset = 3.f; else if (k == 5) { g_hbBAsset = 2.f; g_hbBbLen = 14.f; g_hbBbY = 0.f; g_hbBbZ = 0.f; g_hbBbThick = 1.8f; }
        else if (k == 6) g_hbBAsset = 1.f; else if (k == 7) g_hbBAsset = 5.f;
    } else {
        const int k = (int)(g_lkMoust + 0.5f); g_hbMoustLen = k == 1 ? 0.5f : 0.f; g_hbMAsset = k >= 2 ? 1.f : 0.f; g_hbMScale = k == 2 ? 85.f : 100.f; g_hbMY = 0.f; g_hbMDens = k == 2 ? 70.f : 95.f;
    }
}
void ragna_hair_preset() { g_hbBeard = 2.f; g_hbBeardLen = 9.f; g_hbMoustLen = 2.5f; g_hbSide = 2.5f; g_hbNeck = 0.f; g_hbDens = 85.f; g_hbBeardCol = 1.f; g_hbHair = 3.f; g_hbTop = 4.f; g_hbSides = 3.f; g_hbBraid = 35.f; g_hbWrap = 1.f; g_hbHairCol = 0.f; }
static const float kHairTint[8][3] = {{0.94f, 0.78f, 0.52f}, {1.10f, 0.95f, 0.66f}, {0.72f, 0.52f, 0.33f}, {0.40f, 0.27f, 0.16f}, {0.13f, 0.11f, 0.10f}, {0.95f, 0.50f, 0.22f}, {0.78f, 0.78f, 0.78f}, {1.20f, 1.20f, 1.16f}};
struct Part { char name[16]; uint32_t first, count, group; };
static Part g_parts[16]; static int g_nPart; static uint32_t g_baseIdx; static char g_partNames[16][16];
static bool g_rdHeld;   // DEV313: played once and holding the last frame
char g_rdStatus[96] = "STATUS: NOT CHECKED YET";

const std::vector<float>* level_geo_find1015(const void*); void level_geo_clear1015();   /* DEV1015 */
namespace ragna {
static const char* kTag = "MPVR_RAGNA_DANCER_DEV310";   // DEV312 builds add MPVR_TECHNO_VIKING_DEV312
static const char* kTag312 = "MPVR_TECHNO_VIKING_DEV312";
// ---- the scene: the club level, the stage room, the place ----
struct Cfg { bool placed = false; unsigned room = 0; float anchor[3] = {0.f, 0.f, 0.f}, yaw = 0.f, hand = 1.f; };
static Cfg g_cfg; static bool g_cfgLoaded;
static const void* g_levelKey; static const void* g_levelPlayer; static bool g_club; static const void* g_stageRoom;
static double g_lastFrameT, g_frameStamp;
// where the dancer is this frame (tracking space, metres): model matrix columns, position, up; whether it is drawn
static float g_model[16], g_pos[3], g_up[3], g_radius; static bool g_show, g_markers; static float g_markerP[3], g_markerF[3];
static float g_floorKey[6] = {1e30f}; static float g_floorY; static bool g_floorOk;

// ---- the asset (<root>/ragnarock/dancer.mpdancer) ----
struct Hdr { char magic[8]; uint32_t version, flags, nVerts, nIdx, nBones, nFrames; float fps, bpm, loopBeats, bmin[3], bmax[3]; uint32_t texW, texH; float ground; uint32_t reserved[8]; char name[32]; };
static_assert(sizeof(Hdr) == 144, "mpdancer header (tools_ragnarock/mpdancer_export.py writes the same 144 bytes)");
constexpr int kVert = 36, kMaxBones = 64;
static std::atomic<int> g_load{0};   // 0 not asked, 1 reading, 2 read, 3 on the GPU, -1 failed
static std::vector<uint8_t> g_file; static Hdr g_h; static const float* g_frames;
static char g_loadWhy[64] = "NOT LOADED";
static GLuint g_prog, g_vao, g_vbo, g_ibo, g_tex; static GLint u_vp, u_m, u_b, u_bright, u_tex, u_tint; static bool g_glFailed;
static float g_pal[kMaxBones * 12]; static double g_palStamp = -1.0;
static double g_animT; static float g_animLen = 1.f;
static unsigned g_dg[12]; static float g_dgDist; static const char* g_dgRoom;   // DEV318: 0 frames 1 shown 2 not club 3 not placed 4 no way 5 off 6 not loaded 7 draws 8 drawn 9 stale 10 behind/far 11 beside
static int g_clipStart, g_clipFrames = 2, g_clipShown = -1; static float g_clipSpeed = 1.f;   // DEV312
static bool g_ragnaSeen, g_forceScan;   // DEV312: the level played its own ragnarock sounds; rescan without losing the music state

static void root_path(char* b, size_t n, const char* f) { snprintf(b, n, "%s/%s", g_root, f); }
static unsigned room_key(const void* room) { return surf_room_id(room); }
static const char* room_name(const void* room) {
    static auto getName = (const void* (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom7getNameEv");
    const void* nm = room && getName ? getName(room) : nullptr; return nm ? *(const char* const*)((const uint8_t*)nm + 8) : nullptr;
}

// ---- music: one stream, one decoder, a worker thread (the Discman's player is separate and untouched) ----
namespace mus2 {
constexpr int kRate = 48000; constexpr uint32_t kRing = 1u << 15;
static int16_t g_ring[kRing * 2]; static std::atomic<uint32_t> g_wr{0}, g_rd{0};
static std::atomic<bool> g_run{false}, g_want{false}, g_started{false}, g_failed{false}, g_dead{false}, g_flush{false};
static std::atomic<float> g_gl{0.f}, g_gr{0.f}, g_lp{1.f}, g_level{0.f};
static std::atomic<int64_t> g_played{0}, g_trackFrames{0}, g_aliveMs{0};
static std::atomic<int> g_gen{0};
static char g_path[600]; static std::mutex g_mx;
static AAudioStream* g_stream;
static int64_t mono_ms() { timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return int64_t(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000; }
static aaudio_data_callback_result_t on_cb(AAudioStream*, void*, void* data, int32_t frames) {
    static float cur, gl, gr, yl, yr;   // callback thread only
    int16_t* out = (int16_t*)data;
    if (g_flush.load(std::memory_order_acquire)) { g_rd.store(g_wr.load(std::memory_order_acquire), std::memory_order_release); cur = 0.f; yl = yr = 0.f; g_flush.store(false, std::memory_order_release); }
    const bool alive = mono_ms() - g_aliveMs.load(std::memory_order_relaxed) < 400;   // the game draws frames (not in a menu, headset on)
    const float target = g_want.load(std::memory_order_relaxed) && alive ? 1.f : 0.f;
    if (target == 0.f && cur <= 1e-4f) { memset(out, 0, size_t(frames) * 4); g_level.store(0.f, std::memory_order_relaxed); return AAUDIO_CALLBACK_RESULT_CONTINUE; }
    const float up = 1.f / (1.5f * kRate), down = 1.f / (1.0f * kRate), sm = 1.f / (0.03f * kRate);
    const float tl = g_gl.load(std::memory_order_relaxed), tr = g_gr.load(std::memory_order_relaxed), a = g_lp.load(std::memory_order_relaxed);
    const uint32_t wr = g_wr.load(std::memory_order_acquire); uint32_t rd = g_rd.load(std::memory_order_relaxed);
    int i = 0; int64_t n = 0;
    for (; i < frames; i++) {
        const float d = target - cur; cur += d > up ? up : d < -down ? -down : d;
        gl += (tl - gl) * sm; gr += (tr - gr) * sm;
        float l = 0.f, r = 0.f;
        if (rd != wr) { const int16_t* s = &g_ring[(rd & (kRing - 1)) * 2]; l = s[0]; r = s[1]; rd++; n++; }
        yl += a * (l - yl); yr += a * (r - yr);
        const float ol = yl * cur * gl, orr = yr * cur * gr;
        out[i * 2] = (int16_t)(ol > 32767.f ? 32767.f : ol < -32768.f ? -32768.f : ol); out[i * 2 + 1] = (int16_t)(orr > 32767.f ? 32767.f : orr < -32768.f ? -32768.f : orr);
    }
    g_rd.store(rd, std::memory_order_release);
    const int64_t tf = g_trackFrames.load(std::memory_order_relaxed), p = g_played.load(std::memory_order_relaxed) + n;
    g_played.store(tf > 0 ? p % tf : p, std::memory_order_relaxed);
    g_level.store(cur, std::memory_order_relaxed);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void on_err(AAudioStream*, void*, aaudio_result_t) { g_dead.store(true); }
static void stream_close() { if (g_stream) { AAudioStream_requestStop(g_stream); AAudioStream_close(g_stream); g_stream = nullptr; } }
static bool stream_open() {
    stream_close(); g_dead.store(false);
    AAudioStreamBuilder* b = nullptr; if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return false;
    AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT); AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_POWER_SAVING);
    AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED); AAudioStreamBuilder_setSampleRate(b, kRate); AAudioStreamBuilder_setChannelCount(b, 2);
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16); AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME); AAudioStreamBuilder_setContentType(b, AAUDIO_CONTENT_TYPE_MUSIC);
    AAudioStreamBuilder_setDataCallback(b, on_cb, nullptr); AAudioStreamBuilder_setErrorCallback(b, on_err, nullptr);
    const aaudio_result_t r = AAudioStreamBuilder_openStream(b, &g_stream); AAudioStreamBuilder_delete(b);
    if (r != AAUDIO_OK) { g_stream = nullptr; LOG("%s: AAudio open failed %d", kTag, (int)r); return false; }
    AAudioStream_setBufferSizeInFrames(g_stream, AAudioStream_getFramesPerBurst(g_stream) * 4);
    return AAudioStream_requestStart(g_stream) == AAUDIO_OK;
}
struct Dec { AMediaExtractor* ex = nullptr; AMediaCodec* c = nullptr; int fd = -1, rate = kRate, ch = 2; bool inEos = false; double pos = 0; float pl = 0, pr = 0; bool haveRs = false, any = false; };
static void dec_close(Dec& d) { if (d.c) { AMediaCodec_stop(d.c); AMediaCodec_delete(d.c); } if (d.ex) AMediaExtractor_delete(d.ex); if (d.fd >= 0) close(d.fd); d = Dec(); }
static bool dec_open(Dec& d, const char* path) {
    dec_close(d);
    d.fd = open(path, O_RDONLY | O_CLOEXEC); if (d.fd < 0) return false;
    const off_t len = lseek(d.fd, 0, SEEK_END); if (len <= 0) { dec_close(d); return false; }
    d.ex = AMediaExtractor_new(); if (!d.ex || AMediaExtractor_setDataSourceFd(d.ex, d.fd, 0, len) != AMEDIA_OK) { dec_close(d); return false; }
    const size_t n = AMediaExtractor_getTrackCount(d.ex);
    for (size_t i = 0; i < n && !d.c; i++) {
        AMediaFormat* f = AMediaExtractor_getTrackFormat(d.ex, i); if (!f) continue;
        const char* mime = nullptr;
        if (AMediaFormat_getString(f, AMEDIAFORMAT_KEY_MIME, &mime) && mime && !strncmp(mime, "audio/", 6)) {
            int32_t r = 0, c = 0; int64_t dur = 0;
            AMediaFormat_getInt32(f, AMEDIAFORMAT_KEY_SAMPLE_RATE, &r); AMediaFormat_getInt32(f, AMEDIAFORMAT_KEY_CHANNEL_COUNT, &c); AMediaFormat_getInt64(f, AMEDIAFORMAT_KEY_DURATION, &dur);
            AMediaCodec* codec = AMediaCodec_createDecoderByType(mime);
            if (codec && AMediaExtractor_selectTrack(d.ex, i) == AMEDIA_OK && AMediaCodec_configure(codec, f, nullptr, nullptr, 0) == AMEDIA_OK && AMediaCodec_start(codec) == AMEDIA_OK) {
                d.c = codec; if (r > 0) d.rate = r; if (c > 0) d.ch = c;
                g_trackFrames.store(dur > 0 ? dur * kRate / 1000000 : 0);
            } else if (codec) AMediaCodec_delete(codec);
        }
        AMediaFormat_delete(f);
    }
    if (!d.c) { dec_close(d); return false; }
    return true;
}
static bool push(Dec& d, const int16_t* in, int frames, int gen) {   // 16-bit PCM, linear resampling to 48 kHz stereo
    if (frames <= 0 || d.ch <= 0) return true;
    static std::vector<float> x; x.resize(size_t(frames) * 2);   // grows to the codec's largest buffer once
    for (int i = 0; i < frames; i++) { const int16_t* s = in + size_t(i) * d.ch; x[i * 2] = s[0]; x[i * 2 + 1] = d.ch > 1 ? s[1] : s[0]; }
    if (!d.haveRs) { d.haveRs = true; d.pl = x[0]; d.pr = x[1]; d.pos = 0; }
    const double step = double(d.rate) / kRate;
    auto at = [&](int j, int c) { return j < 0 ? (c ? d.pr : d.pl) : x[size_t(j) * 2 + c]; };
    while (d.pos < frames - 1) {
        const uint32_t wr = g_wr.load(std::memory_order_relaxed), room = kRing - (wr - g_rd.load(std::memory_order_acquire));
        if (room < 64) { if (g_gen.load() != gen || !g_run.load()) return false; usleep(8000); continue; }
        uint32_t w = wr;
        for (uint32_t k = 0; k < 256 && k < room && d.pos < frames - 1; k++) {
            const int i = (int)d.pos; const float f = float(d.pos - i); int16_t* o = &g_ring[(w & (kRing - 1)) * 2];
            for (int c = 0; c < 2; c++) { const float a = at(i, c), b = at(i + 1, c), v = a + (b - a) * f; o[c] = (int16_t)(v > 32767.f ? 32767.f : v < -32768.f ? -32768.f : v); }
            w++; d.pos += step;
        }
        g_wr.store(w, std::memory_order_release);
    }
    d.pos -= frames; d.pl = x[size_t(frames - 1) * 2]; d.pr = x[size_t(frames - 1) * 2 + 1];
    return true;
}
static int dec_step(Dec& d, int gen) {   // 1 progress, 0 idle, -1 end of the track / error
    int progress = 0;
    if (!d.inEos) {
        const ssize_t idx = AMediaCodec_dequeueInputBuffer(d.c, 0);
        if (idx >= 0) {
            size_t cap = 0; uint8_t* buf = AMediaCodec_getInputBuffer(d.c, (size_t)idx, &cap);
            const ssize_t n = buf ? AMediaExtractor_readSampleData(d.ex, buf, cap) : -1;
            if (n < 0) { AMediaCodec_queueInputBuffer(d.c, (size_t)idx, 0, 0, 0, AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM); d.inEos = true; }
            else { AMediaCodec_queueInputBuffer(d.c, (size_t)idx, 0, (size_t)n, (uint64_t)AMediaExtractor_getSampleTime(d.ex), 0); AMediaExtractor_advance(d.ex); }
            progress = 1;
        }
    }
    AMediaCodecBufferInfo info{};
    const ssize_t o = AMediaCodec_dequeueOutputBuffer(d.c, &info, 10000);
    if (o >= 0) {
        size_t sz = 0; uint8_t* out = AMediaCodec_getOutputBuffer(d.c, (size_t)o, &sz);
        bool ok = true;
        if (out && info.size > 0 && (size_t)info.offset + (size_t)info.size <= sz) { ok = push(d, (const int16_t*)(out + info.offset), info.size / (2 * d.ch), gen); d.any = true; }
        AMediaCodec_releaseOutputBuffer(d.c, (size_t)o, false);
        if (!ok) return 0;
        if (info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) return -1;
        progress = 1;
    } else if (o == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
        if (AMediaFormat* f = AMediaCodec_getOutputFormat(d.c)) { int32_t r = 0, c = 0; if (AMediaFormat_getInt32(f, AMEDIAFORMAT_KEY_SAMPLE_RATE, &r) && r > 0) d.rate = r; if (AMediaFormat_getInt32(f, AMEDIAFORMAT_KEY_CHANNEL_COUNT, &c) && c > 0) d.ch = c; AMediaFormat_delete(f); }
        progress = 1;
    } else if (o < AMEDIACODEC_INFO_OUTPUT_BUFFERS_CHANGED) return -1;
    return progress;
}
static void* worker(void*) {
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10);
    Dec d; int gen = -1, idle = 0;
    for (;;) {
        if (!g_run.load()) { if (d.ex) dec_close(d); if (g_stream) { stream_close(); LOG("%s: music stream closed", kTag); } g_level.store(0.f); gen = -1; usleep(100000); continue; }
        if (!g_stream || g_dead.load()) { if (!stream_open()) { g_failed.store(true); usleep(500000); continue; } LOG("%s: music stream open", kTag); }
        if (gen != g_gen.load()) {
            gen = g_gen.load(); char p[600]; { std::lock_guard<std::mutex> l(g_mx); memcpy(p, g_path, sizeof p); }
            g_flush.store(true); for (int w = 0; w < 100 && g_flush.load(); w++) usleep(2000);
            g_played.store(0);
            if (!p[0] || !dec_open(d, p)) { LOG("%s: cannot decode %s", kTag, p); g_failed.store(true); dec_close(d); }
            else { g_failed.store(false); LOG("%s: playing %s (%.1f s)", kTag, p, g_trackFrames.load() / double(kRate)); }
            continue;
        }
        if (!d.c) { usleep(50000); continue; }
        if (g_wr.load() - g_rd.load() > kRing * 3 / 4) { usleep(15000); continue; }
        const int r = dec_step(d, gen);
        if (r < 0) {   // end of the track: from the start again (seamless loop of the stream); a file that gives no sound at all is given up
            if (!d.any) { LOG("%s: the music file gives no sound: the club's own music stays", kTag); g_failed.store(true); dec_close(d); continue; }
            AMediaExtractor_seekTo(d.ex, 0, AMEDIAEXTRACTOR_SEEK_CLOSEST_SYNC); AMediaCodec_flush(d.c); d.inEos = false; d.any = false; continue;
        }
        if (r == 0) { if (++idle > 400) { idle = 0; LOG("%s: decoder stalled, reopened", kTag); g_gen.fetch_add(1); } else usleep(5000); }
        else idle = 0;
    }
    return nullptr;
}
static void ensure_thread() {
    if (g_started.exchange(true)) return;
    pthread_t t; if (pthread_create(&t, nullptr, worker, nullptr) == 0) pthread_detach(t); else g_started.store(false);
}
}   // namespace mus2

static bool audio_ext(const char* n) {
    const size_t l = strlen(n); if (l < 5) return false; const char* e = strrchr(n, '.');
    return e && (!strcasecmp(e, ".ogg") || !strcasecmp(e, ".mp3") || !strcasecmp(e, ".m4a") || !strcasecmp(e, ".wav") || !strcasecmp(e, ".flac"));
}
static bool g_musicFound; static char g_musicName[48];
static void music_scan() {   // the first audio file (by name) in <root>/ragnarock/; at the club and when the menu checks
    char dir[560]; root_path(dir, sizeof dir, "ragnarock"); mkdir(dir, 0775);
    std::string best;
    if (DIR* d = opendir(dir)) { while (dirent* e = readdir(d)) { if (e->d_name[0] == '.' || !audio_ext(e->d_name)) continue; if (best.empty() || strcasecmp(e->d_name, best.c_str()) < 0) best = e->d_name; } closedir(d); }
    char p[600]; snprintf(p, sizeof p, "%s/%s", dir, best.c_str());
    g_musicFound = !best.empty(); snprintf(g_musicName, sizeof g_musicName, "%s", best.c_str());
    std::lock_guard<std::mutex> l(mus2::g_mx);
    if (strcmp(p, mus2::g_path) && g_musicFound) { memcpy(mus2::g_path, p, sizeof p); mus2::g_failed.store(false); mus2::g_gen.fetch_add(1); }
}

// ---- the club's own music (the level's 3D sounds): held back while the techno plays, played again after it ----
static void (*g_msgCopy)(void*, const void*);
static void (*g_stopCtor)(void*, const char*);
alignas(16) static uint8_t g_play[2][0xb0];   // copies of the level's ragnarock_close / ragnarock_far messages (native copies, never destructed, like the Ingram one)
alignas(16) static uint8_t g_stopMsg[0xb0];
static int g_kind[2];   // DEV316: 3 positional, 2 floating
static double g_ourStopT;   // DEV317: when this file stopped the song by a posted script line
static bool g_have[2], g_stopReady; static void* g_recv; static bool g_clubOn, g_origAudible; static double g_r3dT;
static bool techno_wanted() {   // the techno can stand in for the club music: switched on, a playable file, the dancer's place known (the sound comes from there)
    return g_rdMusic > 0.5f && g_musicFound && !mus2::g_failed.load() && g_cfg.placed && g_stageRoom && g_isInGame && *g_isInGame;
}
static bool r3d(void* self, const void* msg, int kind) {   // gun.cpp's X_Receiver3DSound hooks: 3 play, 2 floating, 0 stop all
#ifndef MPVR_DEV_PACKAGE
    return false;
#endif
    if ((kind == 3 || kind == 2) && msg) {   // DEV316: floating 3D sounds too
        const char* cat = (const char*)msg + 0x63; const char* eff = (const char*)msg + 0x77;
        if (g_club) {   // DEV316: every distinct sound of the club level, once
            static unsigned seen[96]; static int ns; unsigned hsh = 2166136261u; for (const char* c = cat; *c && c < cat + 20; c++) hsh = (hsh ^ (unsigned char)*c) * 16777619u; for (const char* c = eff; *c && c < eff + 31; c++) hsh = (hsh ^ (unsigned char)*c) * 16777619u; hsh ^= (unsigned)kind;
            bool known = false; for (int i = 0; i < ns; i++) if (seen[i] == hsh) known = true;
            if (!known && ns < 96) { seen[ns++] = hsh; LOG("MPVR_TECHNO_VIKING_DEV316: club sound %s / %s (%s) on %p", cat, eff, kind == 3 ? "3D" : "floating", self); }
        }
        if (!strncasecmp(cat, "ragnarock", 20) && !g_ragnaSeen) { g_ragnaSeen = true; if (!g_club) { g_forceScan = true; LOG("%s: the level plays its ragnarock sounds: Ragna Rock", kTag); } }   // DEV312
        if (strncasecmp(cat, "ragnarock", 20) || (strcasecmp(eff, "ragnarock_close") && strcasecmp(eff, "ragnarock_far"))) return false;
        const int k = (eff[10] == 'c' || eff[10] == 'C') ? 0 : 1;
        static void (*copyFloat)(void*, const void*) = (void (*)(void*, const void*))dlsym(g_lib, "_ZN34X_AudioMessage_PlayFloating3DSoundC1ERKS_");   // DEV316
        if (!g_msgCopy) g_msgCopy = (void (*)(void*, const void*))dlsym(g_lib, "_ZN26X_AudioMessage_Play3DSoundC1ERKS_");
        if (self != g_recv) { g_have[0] = g_have[1] = false; g_recv = self; }
        if (!g_have[k] && (kind == 3 ? (void*)g_msgCopy : (void*)copyFloat)) { (kind == 3 ? g_msgCopy : copyFloat)(g_play[k], msg); g_have[k] = true; g_kind[k] = kind; }   // DEV316
        g_clubOn = true; g_r3dT = now_s();
        if ((techno_wanted() || discman_playing()) && g_have[k]) { g_origAudible = false; LOG("%s: the club music %s held back: %s", kTag, eff, discman_playing() ? "the Discman plays" : "the techno plays"); return true; }   // DEV315
        g_origAudible = true; LOG("%s: the club music %s plays (original)", kTag, eff); return false;
    }
    if (kind == 0 && self && self == g_recv && now_s() - g_ourStopT > 2.0) { /* DEV317: not the stop this file posted */ if (g_clubOn) LOG("%s: the level stopped the club music", kTag); g_clubOn = false; g_origAudible = false; g_r3dT = now_s(); }
    return false;
}
static void post_script(const char* text) {   // DEV317: a line of the level's own script, into the engine's message queue (delivered in its own loop)
    static auto parse = (void* (*)(const char*, const char*))dlsym(g_lib, "_ZN9X_Message26parseMessageWithSenderNameEPKcS1_");
    static auto post = (void (*)(void*, const void*, const void*, const void*))dlsym(g_lib, "_ZN14X_MessageQueue4postER9X_MessageRK10X_ObjectIDPK23X_MessageLocalReceiversS7_");
    static auto release = (void (*)(void*))dlsym(g_lib, "_ZN9X_Message17freeParsedMessageEPS_");
    static auto idCtor = (void (*)(void*))dlsym(g_lib, "_ZN10X_ObjectIDC1Ev");
    if (!parse || !post || !release || !idCtor) { LOG("MPVR_TECHNO_VIKING_DEV317: script messages unavailable"); return; }
    void* m = parse(text, "MPVR_CLUB"); if (!m) { LOG("MPVR_TECHNO_VIKING_DEV317: cannot parse %s", text); return; }
    alignas(8) unsigned char sender[8]; idCtor(sender); post(m, sender, nullptr, nullptr); release(m);
    LOG("MPVR_TECHNO_VIKING_DEV317: posted %s", text);
}
static void stop_original(const char* why) {   // the level's club song stopped on its object (as its own A_StopAll3DSounds does)
    if (!g_origAudible) return;
    if (g_recv && orig_r3d_stopall) {
        if (!g_stopReady) { g_stopCtor = (void (*)(void*, const char*))dlsym(g_lib, "_ZN30X_AudioMessage_StopAll3DSoundsC1EPKc"); if (g_stopCtor) { g_stopCtor(g_stopMsg, ""); g_stopReady = true; } }
        if (g_stopReady) orig_r3d_stopall(g_recv, g_stopMsg);
    } else { post_script("::disco2::music_do->a_stopall3dsounds(\"\");"); g_ourStopT = now_s(); }   // DEV317: the song came from a saved game: no message was seen
    g_origAudible = false; LOG("%s: club music stopped: %s", kTag, why);
}
static void restore_original() {   // the song back, as the level plays it
    if (g_recv && (g_have[0] || g_have[1]) && orig_r3d_play) {
        for (int k = 0; k < 2; k++) if (g_have[k]) { if (g_kind[k] == 2) { if (orig_r3d_floating) orig_r3d_floating(g_recv, g_play[k]); } else orig_r3d_play(g_recv, g_play[k]); }
    } else {   // DEV317: the level's own script lines
        post_script("::disco2::music_do->A_Play3DSound(ragnarock, ragnarock_close, \"\");");
        post_script("::disco2::music_do->A_Play3DSound(ragnarock, ragnarock_far, \"\");");
    }
    g_origAudible = true; LOG("%s: the club's own music is back", kTag);
}
static void club_music_tick() {   // game thread, once a frame: who plays
    const bool dm = discman_playing();   // DEV315: the Discman silences the club song
    { static bool was; if (g_club && dm != was) LOG("%s: the Discman %s: the club song %s", kTag, dm ? "plays" : "stopped", dm ? "is silenced" : "comes back"); was = dm; }
    const bool tw = techno_wanted();
    mus2::g_run.store(g_club && g_musicFound && (tw || mus2::g_level.load() > 0.002f));   // kept open until a fade out has ended
    if (mus2::g_run.load()) mus2::ensure_thread();
    if (g_club && g_clubOn && (dm || tw)) {   // the club song silent: the Discman or the techno instead
        stop_original(dm ? "the Discman plays" : "the techno takes over");
        mus2::g_want.store(tw && !dm && !g_origAudible);
    } else {
        mus2::g_want.store(false);
        if (g_club && g_clubOn && !g_origAudible && mus2::g_level.load() < 0.002f) restore_original();
    }
}

// ---- configuration ----
static void cfg_defaults_values() { g_rdOff[0] = g_rdOff[1] = g_rdOff[2] = 0.f; g_rdRot = 0.f; g_rdScale = 1.f; g_rdVol = 70.f; g_rdDist = 25.f; g_rdBpm = 0.f; g_rdBeat = 0.f; g_rdBright = 0.8f; }
static void cfg_load() {
    g_cfgLoaded = true; char p[600]; root_path(p, sizeof p, "mpvr_ragnarock_dancer.txt");
    FILE* f = fopen(p, "r"); if (!f) { LOG("%s: no saved configuration (place the dancer in the club, then SAVE)", kTag); return; }
    char line[160]; int ver = 0; if (fgets(line, sizeof line, f)) sscanf(line, "MPVR_RAGNADANCER %d", &ver);
    if (ver != 1) { fclose(f); LOG("%s: unknown configuration version %d", kTag, ver); return; }
    while (fgets(line, sizeof line, f)) {
        unsigned r; float a, b, c, d, e;
        if (sscanf(line, "place %u %f %f %f %f %f", &r, &a, &b, &c, &d, &e) == 6) { g_cfg.placed = true; g_cfg.room = r; g_cfg.anchor[0] = a; g_cfg.anchor[1] = b; g_cfg.anchor[2] = c; g_cfg.yaw = d; g_cfg.hand = e < 0.f ? -1.f : 1.f; }
        else if (sscanf(line, "offset %f %f %f", &a, &b, &c) == 3) { g_rdOff[0] = a; g_rdOff[1] = b; g_rdOff[2] = c; }
        else if (sscanf(line, "rotation %f", &a) == 1) g_rdRot = a;
        else if (sscanf(line, "scale %f", &a) == 1) g_rdScale = a;
        else if (sscanf(line, "dancer %f", &a) == 1) g_rdDancer = a;
        else if (sscanf(line, "music %f", &a) == 1) g_rdMusic = a;
        else if (sscanf(line, "animation %f", &a) == 1) g_rdAnim = a;
        else if (sscanf(line, "volume %f", &a) == 1) g_rdVol = a;
        else if (sscanf(line, "distance %f", &a) == 1) g_rdDist = a;
        else if (sscanf(line, "bpm %f", &a) == 1) g_rdBpm = a;
        else if (sscanf(line, "beatoffset %f", &a) == 1) g_rdBeat = a;
        else if (sscanf(line, "brightness %f", &a) == 1) g_rdBright = a;
        else if (sscanf(line, "clip %f", &a) == 1) g_rdClip = a;   // DEV312
        else if (sscanf(line, "speed %f", &a) == 1) g_rdSpeed = a;   // DEV313
        else if (sscanf(line, "loop %f", &a) == 1) g_rdLoop = a;
        else if (sscanf(line, "beard %f", &a) == 1) g_rdBeard = a;   // DEV320
        else if (sscanf(line, "moustache %f", &a) == 1) g_rdMoust = a;
        else if (sscanf(line, "haircolour %f", &a) == 1) g_rdHairCol = a;
        else if (float w4[5]; sscanf(line, "hairbeard4 %f %f %f %f %f", &w4[0], &w4[1], &w4[2], &w4[3], &w4[4]) == 5) {   // DEV331
            float* d[5] = {&g_hbMZ, &g_hbHModel, &g_hbHScale, &g_hbHY, &g_hbHZ}; for (int k = 0; k < 5; k++) *d[k] = w4[k]; }
        else if (float w3[13]; sscanf(line, "hairbeard3 %f %f %f %f %f %f %f %f %f %f %f %f %f", &w3[0], &w3[1], &w3[2], &w3[3], &w3[4], &w3[5], &w3[6], &w3[7], &w3[8], &w3[9], &w3[10], &w3[11], &w3[12]) == 13) {   // DEV330
            float* d[13] = {&g_hbBAsset, &g_hbMAsset, &g_hbMDens, &g_hbMScale, &g_hbMY, &g_hbEye, &g_hbEyeSize, &g_hbEyeDepth, &g_hbExpr, &g_hbLayers, &g_lkHair, &g_lkBeard, &g_lkMoust}; for (int k = 0; k < 13; k++) *d[k] = w3[k]; }
        else if (float w[17]; sscanf(line, "hairbeard2 %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f", &w[0], &w[1], &w[2], &w[3], &w[4], &w[5], &w[6], &w[7], &w[8], &w[9], &w[10], &w[11], &w[12], &w[13], &w[14], &w[15], &w[16]) == 17) {   // DEV329
            float* d[17] = {&g_hbPtLen, &g_hbPtY, &g_hbPtX, &g_hbPtAng, &g_hbPtDroop, &g_hbPtThick, &g_hbPtBraid, &g_hbBbLen, &g_hbBbY, &g_hbBbZ, &g_hbBbThick, &g_hbImpX, &g_hbImpY, &g_hbImpZ, &g_hbImpScale, &g_hbImpTilt, &g_hbImpFlip}; for (int k = 0; k < 17; k++) *d[k] = w[k]; }
        else { float v[13]; if (sscanf(line, "hairbeard %f %f %f %f %f %f %f %f %f %f %f %f %f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11], &v[12]) == 13) {   // DEV328
            float* d[13] = {&g_hbBeard, &g_hbBeardLen, &g_hbMoustLen, &g_hbSide, &g_hbNeck, &g_hbDens, &g_hbBeardCol, &g_hbHair, &g_hbTop, &g_hbSides, &g_hbBraid, &g_hbWrap, &g_hbHairCol}; for (int k = 0; k < 13; k++) *d[k] = v[k]; } }
    }
    fclose(f); LOG("%s: configuration loaded (placed %d, room %u, animation %.0f)", kTag312, (int)g_cfg.placed, g_cfg.room, g_rdClip);
}
static bool cfg_save() {
    char p[600], t[610], b[610]; root_path(p, sizeof p, "mpvr_ragnarock_dancer.txt"); snprintf(t, sizeof t, "%s.tmp", p); snprintf(b, sizeof b, "%s.bak", p);
    FILE* f = fopen(t, "w"); if (!f) { LOG("%s: cannot write %s", kTag, t); return false; }
    fprintf(f, "MPVR_RAGNADANCER 1\n");
    if (g_cfg.placed) fprintf(f, "place %u %.4f %.4f %.4f %.5f %.0f\n", g_cfg.room, g_cfg.anchor[0], g_cfg.anchor[1], g_cfg.anchor[2], g_cfg.yaw, g_cfg.hand);
    fprintf(f, "offset %.3f %.3f %.3f\nrotation %.1f\nscale %.3f\ndancer %.0f\nmusic %.0f\nanimation %.0f\nvolume %.0f\ndistance %.1f\nbpm %.2f\nbeatoffset %.3f\nbrightness %.2f\nclip %.0f\nspeed %.2f\nloop %.0f\nbeard %.0f\nmoustache %.0f\nhaircolour %.0f\n",
            g_rdOff[0], g_rdOff[1], g_rdOff[2], g_rdRot, g_rdScale, g_rdDancer, g_rdMusic, g_rdAnim, g_rdVol, g_rdDist, g_rdBpm, g_rdBeat, g_rdBright, g_rdClip, g_rdSpeed, g_rdLoop, g_rdBeard, g_rdMoust, g_rdHairCol);
    fprintf(f, "hairbeard %.0f %.2f %.2f %.2f %.2f %.0f %.0f %.0f %.2f %.1f %.1f %.0f %.0f\n", g_hbBeard, g_hbBeardLen, g_hbMoustLen, g_hbSide, g_hbNeck, g_hbDens, g_hbBeardCol, g_hbHair, g_hbTop, g_hbSides, g_hbBraid, g_hbWrap, g_hbHairCol);   // DEV328
    fprintf(f, "hairbeard2 %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f\n", g_hbPtLen, g_hbPtY, g_hbPtX, g_hbPtAng, g_hbPtDroop, g_hbPtThick, g_hbPtBraid, g_hbBbLen, g_hbBbY, g_hbBbZ, g_hbBbThick, g_hbImpX, g_hbImpY, g_hbImpZ, g_hbImpScale, g_hbImpTilt, g_hbImpFlip);   // DEV329
    fprintf(f, "hairbeard3 %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f\n", g_hbBAsset, g_hbMAsset, g_hbMDens, g_hbMScale, g_hbMY, g_hbEye, g_hbEyeSize, g_hbEyeDepth, g_hbExpr, g_hbLayers, g_lkHair, g_lkBeard, g_lkMoust);   // DEV330
    fprintf(f, "hairbeard4 %.2f %.2f %.2f %.2f %.2f\n", g_hbMZ, g_hbHModel, g_hbHScale, g_hbHY, g_hbHZ);   // DEV331
    fflush(f); fclose(f); rename(p, b); const bool ok = rename(t, p) == 0;
    LOG("%s: configuration saved %s", kTag, ok ? "OK" : "FAILED"); return ok;
}

// ---- the asset: read on a thread, checked, uploaded once on the GL thread ----
static void load_start() {
    if (g_load.load() != 0) return;
    g_load.store(1);
    std::thread([] {
        char p[600]; root_path(p, sizeof p, "ragnarock/dancer.mpdancer");
        std::vector<uint8_t> buf; const char* why = nullptr;
        if (FILE* f = fopen(p, "rb")) {
            fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET);
            if (n > (long)sizeof(Hdr) && n < (300l << 20)) { buf.resize((size_t)n); if (fread(buf.data(), 1, (size_t)n, f) != (size_t)n) why = "READ ERROR"; } else why = "BAD FILE SIZE";
            fclose(f);
        } else why = "MODEL FILE MISSING";
        Hdr h{};
        if (!why) {
            memcpy(&h, buf.data(), sizeof h);
            const size_t idxSz = (h.flags & 1) ? 4 : 2;
            const size_t body = sizeof(Hdr) + size_t(h.nVerts) * kVert + size_t(h.nIdx) * idxSz + ((size_t(h.nIdx) * idxSz) & 2) + size_t(h.nFrames) * h.nBones * 48 + size_t(h.texW) * h.texH * 4;
            const size_t need = body + size_t(h.reserved[4] <= 16 ? h.reserved[4] : 0) * 28;   // DEV320: the facial hair parts table
            if (memcmp(h.magic, "MPDANCE1", 8) || h.version != 1) why = "NOT AN MPDANCER V1 FILE";
            else if (h.nBones < 1 || h.nBones > kMaxBones) why = "TOO MANY BONES (MAX 64)";
            else if (h.nVerts < 3 || h.nVerts > 200000 || h.nIdx < 3 || h.nIdx > 600000 || h.nIdx % 3) why = "BAD MESH SIZE";
            else if (h.nFrames < 2 || h.nFrames > 20000 || !(h.fps > 1.f && h.fps <= 120.f)) why = "BAD ANIMATION";
            else if (h.texW > 4096 || h.texH > 4096) why = "TEXTURE TOO BIG";
            else if (h.reserved[4] > 16) why = "TOO MANY PARTS (MAX 16)";
            else if (need != buf.size()) why = "FILE SIZE DOES NOT MATCH";
            else if (h.reserved[0] > 1) {   // DEV312: clip table: 2..4 clips, first frames rising inside the file
                if (h.reserved[0] > 4) why = "BAD CLIP TABLE";
                for (uint32_t k = 1; !why && k < h.reserved[0]; k++) if (h.reserved[k] <= (k > 1 ? h.reserved[k - 1] : 0u) + 1 || h.reserved[k] >= h.nFrames - 1) why = "BAD CLIP TABLE";
            }
        }
        if (!why) {   // DEV320: parts: whole triangles inside the index buffer, after the base, group 1 or 2
                g_nPart = 0; g_baseIdx = h.nIdx;
                for (uint32_t k = 0; !why && k < h.reserved[4]; k++) {
                    Part pt; memcpy(&pt, buf.data() + buf.size() - size_t(h.reserved[4] - k) * 28, 28); pt.name[15] = 0;
                    if (pt.count < 3 || pt.count % 3 || pt.first % 3 || pt.first > h.nIdx || pt.count > h.nIdx - pt.first || (pt.group != 1 && pt.group != 2)) why = "BAD PARTS TABLE";
                    else { g_parts[g_nPart++] = pt; g_baseIdx = std::min(g_baseIdx, pt.first); }
                }
                if (!why) {
                    int nb = 1, nm = 1;
                    for (int k = 0; k < g_nPart; k++) { snprintf(g_partNames[k], 16, "%s", g_parts[k].name); if (g_parts[k].group == 1 && nb < 12) g_rdBeardNames[nb++] = g_partNames[k]; else if (g_parts[k].group == 2 && nm < 12) g_rdMoustNames[nm++] = g_partNames[k]; }
                    g_rdBeardN = nb; g_rdMoustN = nm;
                    if (g_nPart) LOG("MPVR_FACIAL_HAIR_DEV320: %d parts (%d beards, %d moustaches), base %u triangles", g_nPart, nb - 1, nm - 1, g_baseIdx / 3);
                }
            }
        if (why) { snprintf(g_loadWhy, sizeof g_loadWhy, "%s", why); LOG("%s: model %s: %s", kTag, p, why); g_load.store(-1); return; }
        g_file.swap(buf); g_h = h; snprintf(g_loadWhy, sizeof g_loadWhy, "OK %u TRIS %u BONES", h.nIdx / 3, h.nBones);
        LOG("%s: model read: %u vertices, %u triangles, %u bones, %u frames at %.0f fps (%.1f s), %u x %u texture", kTag, h.nVerts, h.nIdx / 3, h.nBones, h.nFrames, h.fps, h.nFrames / h.fps, h.texW, h.texH);
        g_load.store(2);
    }).detach();
}
static GLuint compile(GLenum kind, const char* src) {
    GLuint s = glCreateShader(kind); glShaderSource(s, 1, &src, nullptr); glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char m[512] = {}; glGetShaderInfoLog(s, sizeof m, nullptr, m); LOG("%s: shader: %s", kTag, m); glDeleteShader(s); return 0; }
    return s;
}
#include "ragna_hair.h"   // DEV328
static bool gl_upload() {   // GL thread, once
    if (g_load.load() == 3) return true;
    if (g_load.load() != 2 || g_glFailed) return false;
    const char* vs = R"(#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aT; layout(location=3) in uvec4 aJ; layout(location=4) in vec4 aW;
uniform mat4 uVP, uM; uniform vec4 uB[192]; out vec2 vT; out vec3 vN;
vec3 sk(uint j, vec4 p){ int i=int(j)*3; return vec3(dot(uB[i],p),dot(uB[i+1],p),dot(uB[i+2],p)); }
void main(){ vec4 p=vec4(aP,1.0), n=vec4(aN.xyz,0.0);
  vec3 q=sk(aJ.x,p)*aW.x+sk(aJ.y,p)*aW.y+sk(aJ.z,p)*aW.z+sk(aJ.w,p)*aW.w;
  vec3 m=sk(aJ.x,n)*aW.x+sk(aJ.y,n)*aW.y+sk(aJ.z,n)*aW.z+sk(aJ.w,n)*aW.w;
  vT=aT; vN=normalize(mat3(uM)*m); gl_Position=uVP*(uM*vec4(q,1.0)); })";
    const char* fs = R"(#version 300 es
precision mediump float; in vec2 vT; in vec3 vN; uniform sampler2D uTex; uniform float uBright; uniform vec3 uTint; out vec4 o;
void main(){ vec3 n=normalize(vN); vec4 c=texture(uTex,vT); if(c.a<0.5) discard; float sh=0.55+0.45*clamp(n.y*0.5+0.5,0.0,1.0); o=vec4(min(c.rgb*uTint,vec3(1.0))*sh*uBright,1.0); })";
    GLuint a = compile(GL_VERTEX_SHADER, vs), b = compile(GL_FRAGMENT_SHADER, fs);
    if (!a || !b) { if (a) glDeleteShader(a); if (b) glDeleteShader(b); g_glFailed = true; snprintf(g_loadWhy, sizeof g_loadWhy, "SHADER FAILED"); return false; }
    GLuint p = glCreateProgram(); glAttachShader(p, a); glAttachShader(p, b); glLinkProgram(p); glDeleteShader(a); glDeleteShader(b);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { glDeleteProgram(p); g_glFailed = true; snprintf(g_loadWhy, sizeof g_loadWhy, "SHADER LINK FAILED"); return false; }
    g_prog = p; u_vp = glGetUniformLocation(p, "uVP"); u_m = glGetUniformLocation(p, "uM"); u_b = glGetUniformLocation(p, "uB"); u_bright = glGetUniformLocation(p, "uBright"); u_tex = glGetUniformLocation(p, "uTex"); u_tint = glGetUniformLocation(p, "uTint");   // DEV320
    const uint8_t* q = g_file.data() + sizeof(Hdr);
    const bool i32 = g_h.flags & 1; const size_t vb = size_t(g_h.nVerts) * kVert, ib = size_t(g_h.nIdx) * (i32 ? 4 : 2);
    GLint pVao, pArr, pTex, pAct, pUnpack, pPbo; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_ACTIVE_TEXTURE, &pAct);
    glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex); glGetIntegerv(GL_UNPACK_ALIGNMENT, &pUnpack); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pPbo);
    glGenVertexArrays(1, &g_vao); glBindVertexArray(g_vao);
    glGenBuffers(1, &g_vbo); glBindBuffer(GL_ARRAY_BUFFER, g_vbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)vb, q, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, kVert, (const void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 4, GL_SHORT, GL_TRUE, kVert, (const void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, kVert, (const void*)20);
    glEnableVertexAttribArray(3); glVertexAttribIPointer(3, 4, GL_UNSIGNED_BYTE, kVert, (const void*)28);
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_TRUE, kVert, (const void*)32);
    glGenBuffers(1, &g_ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)ib, q + vb, GL_STATIC_DRAW);
    glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr);
    const size_t fo = sizeof(Hdr) + vb + ib + (ib & 2);
    g_frames = (const float*)(g_file.data() + fo);
    glGenTextures(1, &g_tex); glBindTexture(GL_TEXTURE_2D, g_tex);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    if (g_h.texW && g_h.texH) { glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, g_h.texW, g_h.texH, 0, GL_RGBA, GL_UNSIGNED_BYTE, g_file.data() + fo + size_t(g_h.nFrames) * g_h.nBones * 48); }
    else { static const uint32_t grey = 0xff9a9a9au; glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &grey); }
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, pTex); glActiveTexture(pAct); glPixelStorei(GL_UNPACK_ALIGNMENT, pUnpack); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pPbo);
    // the vertices, indices and the texture now live on the GPU: only the animation stays in memory (no allocation from here on)
    hair::capture(q, i32);   // DEV328: the head, before the vertices leave the memory
    std::vector<uint8_t> keep(g_file.begin() + fo, g_file.begin() + fo + size_t(g_h.nFrames) * g_h.nBones * 48);
    g_file.swap(keep); g_frames = (const float*)g_file.data();
    g_animLen = g_h.nFrames / g_h.fps;
    g_load.store(3); LOG("%s: model on the GPU (1 draw call per eye)", kTag);
    return true;
}
static void clip_select() {   // DEV312: the chosen animation, as the CLEO script plays it (DANCE 1.2x, DANCE FASTER 1.7x, VIKING POINT 1x)
    const int n = g_h.reserved[0] > 1 ? (int)g_h.reserved[0] : 1, sel = std::max(0, std::min(2, (int)(g_rdClip + 0.5f)));
    const int c = sel == 2 && n > 1 ? 1 : 0; g_clipSpeed = n > 1 ? (sel == 0 ? 1.2f : sel == 1 ? 1.7f : 1.f) : 1.f;
    g_clipStart = c ? (int)g_h.reserved[c] : 0; const int end = c + 1 < n ? (int)g_h.reserved[c + 1] : (int)g_h.nFrames;
    g_clipFrames = std::max(2, end - g_clipStart); g_animLen = g_clipFrames / g_h.fps;
    if (sel != g_clipShown) { if (g_clipShown >= 0) g_animT = 0.0; g_clipShown = sel; LOG("%s: animation %d (clip %d of %d, %.1fx, %.2f s)", kTag, sel, c + 1, n, g_clipSpeed, g_animLen); }
}
static void eval_pose() {   // the bone palette at g_animT: two baked frames of the chosen clip blended (once a frame, only when seen)
    const int nb = (int)g_h.nBones, nf = g_clipFrames;
    double f = fmod(g_animT, (double)g_animLen); if (f < 0) f += g_animLen; f *= g_h.fps;
    const int a = g_clipStart + (int)f % nf, b = g_clipStart + ((int)f + 1) % nf; const float t = float(f - floor(f));
    const float* A = g_frames + size_t(a) * nb * 12; const float* B = g_frames + size_t(b) * nb * 12;
    for (int i = 0; i < nb * 12; i++) g_pal[i] = A[i] + (B[i] - A[i]) * t;
}

#ifdef MPVR_DEV_PACKAGE
/* DEV1010: the level's geometry for aligning a model with it */
static void level_dump1010(const void* room, int (*count)(const void*), const void* (*byIdx)(const void*, int)) {
    static auto getDB = (const void* (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom9getDBRoomEv"); static auto first = (const void* (*)(const void*))dlsym(g_lib, "_ZNK13X_LevelDBRoom18getFirstStaticMeshEv"); static auto next = (const void* (*)(const void*))dlsym(g_lib, "_ZNK13X_LevelDBRoom17getNextStaticMeshEv"); static auto nVerts = (int (*)(const void*))dlsym(g_lib, "_ZNK19X_LevelDBStaticMesh14getVertexCountEv"); static auto vert = (const float* (*)(const void*, int))dlsym(g_lib, "_ZNK19X_LevelDBStaticMesh9getVertexEi"); static auto matrix = (const float* (*)(const void*))dlsym(g_lib, "_ZNK19X_LevelDBStaticMesh9getMatrixEv"); static auto findT = (int (*)(const void*, const void*, float*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE"); static auto idx = (int (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom12getRoomIndexEv");
    if (!getDB || !first || !next || !nVerts || !vert || !matrix || !findT || !idx) { LOG("MPVR_LEVELDUMP_DEV1010: a symbol is missing %d %d %d %d %d %d %d %d", !!getDB, !!first, !!next, !!nVerts, !!vert, !!matrix, !!findT, !!idx); return; }
    const int n = count(room); if (n <= 0 || n > 4096) return; const char* r0 = room_name(byIdx(room, 0)); char nm[80]; snprintf(nm, sizeof nm, "%.40s", r0 ? r0 : "room"); for (char* c = nm; *c; c++) if (!((*c >= '0' && *c <= '9') || (*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z'))) *c = '_';
    char p[700], t[700], g[700]; snprintf(p, sizeof p, "%s/mpvr_levelgeo_%s_%d.bin", g_root, nm, n); snprintf(t, sizeof t, "%s.tmp", p); snprintf(g, sizeof g, "%s/mpvr_leveldump.try", g_root); if (FILE* f = fopen(p, "r")) { fclose(f); return; }
    if (FILE* f = fopen(g, "r")) { fclose(f); remove(g); LOG("MPVR_LEVELDUMP_DEV1010: the last dump did not finish: skipped once"); return; } if (FILE* o = fopen(g, "w")) fclose(o);
    FILE* f = fopen(t, "wb"); if (!f) { remove(g); return; } fwrite("MPVRDUMP", 1, 8, f); fwrite(&n, 4, 1, f); fwrite(&g_worldScale, 4, 1, f); long totalV = 0; int totalM = 0;
    for (int i = 0; i < n; i++) { const void* r = byIdx(room, i); char name[64] = {0}; float M[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}; int fnd = 0, ix = -1, nm2 = 0; const void* db = nullptr; if (r) { const char* rn = room_name(r); if (rn) snprintf(name, sizeof name, "%.63s", rn); fnd = findT(room, r, M); ix = idx(r); db = getDB(r); } fwrite(name, 1, 64, f); fwrite(&ix, 4, 1, f); fwrite(&fnd, 4, 1, f); fwrite(M, 4, 12, f); const long at = ftell(f); fwrite(&nm2, 4, 1, f);
        if (db) for (const void* m = first(db); m && nm2 < 20000; m = next(db)) { const std::vector<float>* gv = level_geo_find1015(m); int v = gv ? (int)(gv->size() / 3) : 0; fwrite(matrix(m), 4, 12, f); fwrite(&v, 4, 1, f); if (v) fwrite(gv->data(), 12, v, f); nm2++; totalV += v; }
        const long e = ftell(f); fseek(f, at, SEEK_SET); fwrite(&nm2, 4, 1, f); fseek(f, e, SEEK_SET); totalM += nm2; }
    fclose(f); rename(t, p); remove(g); level_geo_clear1015(); LOG("MPVR_LEVELDUMP_DEV1010: %s: %d rooms, %d meshes, %ld vertices", p, n, totalM, totalV); }
static void level_track1010(const void* room) { static double t; const double n = now_s(); if (n - t < 0.5) return; t = n; const uint8_t* pl = (const uint8_t*)player_now(); if (!pl || !room) return; const float* pp = (const float*)(pl + 0x34 + 0x7c); static FILE* f; if (!f) { char p[700]; snprintf(p, sizeof p, "%s/mpvr_leveltrack.txt", g_root); f = fopen(p, "a"); } if (!f) return; const char* rn = room_name(room); fprintf(f, "%.2f %s %.3f %.3f %.3f\n", n, rn ? rn : "?", pp[0], pp[1], pp[2]); fflush(f); }
#endif
// ---- once a frame (eye 0, game thread, after the hands are in the world) ----
static void level_scan(const void* room, double prevFrameT) {
    static auto count = (int (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom19getRuntimeRoomCountEv");
    static auto byIdx = (const void* (*)(const void*, int))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom25getRuntimeRoomByRoomIndexEi");
    if (!room) return;   // between rooms for a moment: the level is still the same
#ifdef MPVR_DEV_PACKAGE
    level_track1010(room);
#endif
    const void* key = *(const void* const*)((const uint8_t*)room + 8); const void* pl = player_now();
    if (key == g_levelKey && pl == g_levelPlayer && !g_forceScan) return;
    const bool forced = g_forceScan && key == g_levelKey && pl == g_levelPlayer; g_forceScan = false;   // DEV312: same level, scanned again
    g_levelKey = key; g_levelPlayer = pl; g_club = false; g_stageRoom = nullptr; g_floorKey[0] = 1e30f;
    // the club music state belongs to the new level only if its sound message came after the old level's last frame (the level's FSM plays it while loading)
    if (!forced && g_r3dT <= prevFrameT) { g_ragnaSeen = false; g_recv = nullptr; g_have[0] = g_have[1] = false; g_clubOn = false; g_origAudible = false; }
    if (!count || !byIdx) return;
#ifdef MPVR_DEV_PACKAGE
    level_dump1010(room, count, byIdx);
#endif
    const int n = count(room); int hits = 0; char names[900]; size_t nl = 0; names[0] = 0;
    for (int i = 0; i < n && i < 4096; i++) {
        const void* r = byIdx(room, i); if (!r) continue; const char* nm = room_name(r);
        if (nm && (strcasestr(nm, "disco") || strcasestr(nm, "ragna") || strcasestr(nm, "backstage"))) hits++;   // DEV311: any of the club's rooms
        if (nm && nl + 40 < sizeof names) nl += snprintf(names + nl, sizeof names - nl, "%s%.32s", nl ? "," : "", nm);
        if (g_cfg.placed && room_key(r) == g_cfg.room) g_stageRoom = r;
    }
    LOG("MPVR_RAGNA_DANCER_DEV311: %d rooms: %s", n, names[0] ? names : "(no names)");
    g_club = hits >= 1 || g_stageRoom || g_ragnaSeen;   // DEV311: or the level holds the saved stage room; DEV312: or plays its ragnarock sounds
    if (g_club && !g_clubOn && !forced) { g_clubOn = true; g_origAudible = true; LOG("MPVR_TECHNO_VIKING_DEV317: the club song counts as playing (a saved game brings it back without a message)"); }
    LOG("%s: level of %d rooms: %s%s", kTag, n, g_club ? "RAGNA ROCK" : "not the club", g_club ? (g_stageRoom ? ", stage room found" : g_cfg.placed ? ", stage room NOT found" : ", dancer not placed") : "");
    if (g_club) { music_scan(); if (g_rdDancer > 0.5f) load_start(); }
}
static void stage_place(float out[3], float fwd[3], float right[3]) {   // anchor + offsets, in the stage room's coordinates (game units)
    const float s = g_worldScale > 1e-6f ? g_worldScale : 1.f, yaw = g_cfg.yaw + g_rdRot * 0.01745329f;
    fwd[0] = sinf(yaw); fwd[1] = 0.f; fwd[2] = cosf(yaw);
    right[0] = cosf(yaw) * g_cfg.hand; right[1] = 0.f; right[2] = -sinf(yaw) * g_cfg.hand;
    const float fy = sinf(g_cfg.yaw), fz = cosf(g_cfg.yaw), rx = cosf(g_cfg.yaw) * g_cfg.hand, rz = -sinf(g_cfg.yaw) * g_cfg.hand;   // the offsets follow the placed facing
    out[0] = g_cfg.anchor[0] + (g_rdOff[0] * rx + g_rdOff[2] * fy) * s;
    out[1] = g_cfg.anchor[1] + g_rdOff[1] * s;
    out[2] = g_cfg.anchor[2] + (g_rdOff[0] * rz + g_rdOff[2] * fz) * s;
    const float key[6] = {out[0], out[1], out[2], (float)(uintptr_t)g_stageRoom, s, 0.f};
    if (memcmp(key, g_floorKey, sizeof key)) {   // stands on the floor under it (0.4 m up to 0.6 m down), never in the air
        memcpy(g_floorKey, key, sizeof key);
        const float fl = g_stageRoom ? floor_y(g_stageRoom, out[0], out[1], out[2], s) : NAN;
        g_floorOk = isfinite(fl); g_floorY = g_floorOk ? fl : out[1];
        LOG("%s: dancer at %.2f %.2f %.2f, floor %s %.2f", kTag, out[0], out[1], out[2], g_floorOk ? "found" : "NOT found (kept the placed height)", g_floorY);
    }
    out[1] = g_floorY;
}
static void frame(const HostStereoFrame& sf, const CamSave& base) {
#ifndef MPVR_DEV_PACKAGE
    return;
#endif
    const double now = now_s(), prevT = g_lastFrameT; const double dt = prevT > 0.0 ? std::min(0.1, now - prevT) : 0.0; g_lastFrameT = now; g_frameStamp = now;
    g_show = g_markers = false;
    mus2::g_aliveMs.store(mus2::mono_ms());
    if (!g_cfgLoaded) cfg_load();
    if (!(g_isInGame && *g_isInGame)) { mus2::g_want.store(false); mus2::g_run.store(false); return; }
    const void* maxRoom = vr_max_room();
    level_scan(maxRoom, prevT);
    club_music_tick();
    g_dg[0]++; g_dgRoom = maxRoom ? room_name(maxRoom) : nullptr;   // DEV318
    { static double tl; if (now - tl > 2.0) { tl = now; if (g_club) LOG("MPVR_TECHNO_VIKING_DEV318: frames %u shown %u | not club %u, not placed %u, no way %u, off %u, not loaded %u | draws %u drawn %u, stale %u, behind/far %u, beside %u | Max in %s, %.1f m",
        g_dg[0], g_dg[1], g_dg[2], g_dg[3], g_dg[4], g_dg[5], g_dg[6], g_dg[7], g_dg[8], g_dg[9], g_dg[10], g_dg[11], g_dgRoom ? g_dgRoom : "?", g_dgDist); memset(g_dg, 0, sizeof g_dg); } }
    if (!g_club || !maxRoom) { g_dg[2]++; return; }
    if (g_load.load() == 2) gl_upload();
    // the dance clock: free running at the model's tempo, pulled smoothly (at most 30 % faster / slower) onto the music's beat while the techno is heard
    if (g_load.load() == 3) clip_select();   // DEV312
    { static float wasAnim = 1.f, wasLoop = 1.f; if ((g_rdAnim > 0.5f && wasAnim < 0.5f) || (g_rdLoop > 0.5f && wasLoop < 0.5f)) { if (g_rdHeld) g_animT = 0.0; g_rdHeld = false; } wasAnim = g_rdAnim; wasLoop = g_rdLoop; }   // DEV313
    if (g_load.load() == 3 && g_rdAnim > 0.5f && !g_rdHeld) {
        const float ratio = (g_rdBpm > 1.f && g_h.bpm > 1.f ? g_rdBpm / g_h.bpm : 1.f) * g_clipSpeed * std::max(0.25f, std::min(2.f, g_rdSpeed)) * std::max(0.f, std::min(1.5f, g_vrTimeMul));   // DEV314: the game's time (bullet time)
        g_animT += dt * ratio;
        if (g_rdLoop < 0.5f && g_animT >= g_animLen) { g_animT = g_animLen * 0.9999; g_rdHeld = true; LOG("MPVR_TECHNO_VIKING_DEV313: played once, holding the last frame"); }   // DEV313
        { static bool slow; const bool s = g_vrTimeMul < 0.95f; if (s != slow) { slow = s; LOG("MPVR_TECHNO_VIKING_DEV314: slow motion %s: the dance at x%.2f", s ? "on" : "off", g_vrTimeMul); } }
        if (g_rdLoop > 0.5f && g_vrTimeMul > 0.95f && mus2::g_level.load() > 0.5f) {
            const double target = fmod(std::max(0.0, mus2::g_played.load() / double(mus2::kRate) - g_rdBeat) * ratio, (double)g_animLen);
            double err = fmod(target - fmod(g_animT, (double)g_animLen) + 1.5 * g_animLen, (double)g_animLen) - 0.5 * g_animLen;
            const double lim = 0.3 * dt * ratio; g_animT += std::max(-lim, std::min(lim, err * 2.0 * dt));
        }
        if (g_animT > 1e6) g_animT = fmod(g_animT, (double)g_animLen);
    }
    if (!g_cfg.placed || !g_stageRoom) { g_dg[3]++; return; }
    // the place in Max's room: the stage room's coordinates carried over (rooms have their own frames)
    float P[3], F[3], R[3]; stage_place(P, F, R);
    if (g_stageRoom != maxRoom) {
        static auto findT = (int (*)(const void*, const void*, float*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom13findTransformEPKS_P19M_Matrix4x3TemplateIfE");
        float M[12]; if (!findT || !findT(g_stageRoom, maxRoom, M)) { g_dg[4]++; return; }   // no way between the rooms: not drawn, the music keeps its last gains
        auto vec = [&](float* v) { const float o[3] = {v[0] * M[0] + v[1] * M[3] + v[2] * M[6], v[0] * M[1] + v[1] * M[4] + v[2] * M[7], v[0] * M[2] + v[1] * M[5] + v[2] * M[8]}; v[0] = o[0]; v[1] = o[1]; v[2] = o[2]; };
        vec(P); for (int k = 0; k < 3; k++) P[k] += M[9 + k]; vec(F); vec(R);
    }
    const float upW[3] = {0.f, 1.f, 0.f};
    float tp[3], tu[3], tf[3]; world_to_track(base, P, false, tp); world_to_track(base, upW, true, tu); world_to_track(base, F, true, tf);
    // a proper rotation in tracking space: X = Y x Z (the model is +Y up, +Z forward), every axis 1/s long: the dancer scales with the world
    float tx[3] = {tu[1] * tf[2] - tu[2] * tf[1], tu[2] * tf[0] - tu[0] * tf[2], tu[0] * tf[1] - tu[1] * tf[0]};
    const float lu = sqrtf(tu[0] * tu[0] + tu[1] * tu[1] + tu[2] * tu[2]), lx = sqrtf(tx[0] * tx[0] + tx[1] * tx[1] + tx[2] * tx[2]);
    if (lu < 1e-6f || lx < 1e-9f) return;
    const float sc = std::max(0.2f, std::min(3.f, g_rdScale));
    for (int k = 0; k < 3; k++) { tx[k] *= lu / lx * sc; tu[k] *= sc; tf[k] *= sc; }
    const float m[16] = {tx[0], tx[1], tx[2], 0.f, tu[0], tu[1], tu[2], 0.f, tf[0], tf[1], tf[2], 0.f, tp[0], tp[1], tp[2], 1.f};
    memcpy(g_model, m, sizeof m); memcpy(g_pos, tp, 12); memcpy(g_up, tu, 12);
    // positional music: the source at chest height of the dancer, heard from the middle of the eyes
    {
        const float src[3] = {tp[0] + tu[0] * 1.3f, tp[1] + tu[1] * 1.3f, tp[2] + tu[2] * 1.3f};
        float head[3]; for (int k = 0; k < 3; k++) head[k] = 0.5f * (sf.eye[0].pos[k] + sf.eye[1].pos[k]);
        const Quat q = {sf.eye[0].quat[0], sf.eye[0].quat[1], sf.eye[0].quat[2], sf.eye[0].quat[3]}; const float ax[3] = {1.f, 0.f, 0.f}; float hr[3]; qrot(q, ax, hr);
        const float d3[3] = {src[0] - head[0], src[1] - head[1], src[2] - head[2]}, d = sqrtf(d3[0] * d3[0] + d3[1] * d3[1] + d3[2] * d3[2]);
        const float D = std::max(5.f, g_rdDist), nearD = 3.f, v = std::max(0.f, std::min(1.f, g_rdVol / 100.f));
        float g = d < nearD ? 1.f : powf(nearD / d, 0.8f); const float u = std::max(0.f, std::min(1.f, (d - nearD) / std::max(1.f, D - nearD))); g *= 1.f - u * u;
        const float pan = d > 0.05f ? std::max(-1.f, std::min(1.f, (d3[0] * hr[0] + d3[1] * hr[1] + d3[2] * hr[2]) / d)) * 0.8f : 0.f;
        const float base_g = v * sqrtf(v) * g;
        mus2::g_gl.store(base_g * sqrtf(0.5f * (1.f - pan)) * 1.4142f); mus2::g_gr.store(base_g * sqrtf(0.5f * (1.f + pan)) * 1.4142f);
        const float fc = 16000.f * powf(1500.f / 16000.f, u); mus2::g_lp.store(1.f - expf(-6.2831853f * fc / 48000.f));
    }
    { const float dd[3] = {tp[0] - sf.eye[0].pos[0], tp[1] - sf.eye[0].pos[1], tp[2] - sf.eye[0].pos[2]}; g_dgDist = sqrtf(dd[0] * dd[0] + dd[1] * dd[1] + dd[2] * dd[2]); }   // DEV318
    if (g_rdDancer < 0.5f) { g_dg[5]++; return; }
    if (g_load.load() != 3) g_dg[6]++; else g_dg[1]++;
    if (g_load.load() == 3) {
        const float bmin[3] = {g_h.bmin[0], g_h.bmin[1], g_h.bmin[2]}, bmax[3] = {g_h.bmax[0], g_h.bmax[1], g_h.bmax[2]};
        float r2 = 0.f; for (int k = 0; k < 3; k++) { const float e = 0.5f * (bmax[k] - bmin[k]); r2 += e * e; }
        g_radius = sqrtf(r2) * lu * sc;
        g_show = true;
    } else { g_markers = true; memcpy(g_markerP, tp, 12); for (int k = 0; k < 3; k++) g_markerF[k] = tf[k] / (lu * sc); }
}
static void markers(const CamSave&) {   // no model yet: where the dancer stands and where it faces (per eye, with the other DEV markers)
    if (!g_markers) return;
    holster_marker(g_markerP, true);
    for (int k = 1; k <= 3; k++) { const float p[3] = {g_markerP[0] + g_markerF[0] * 0.25f * k, g_markerP[1] + 0.02f, g_markerP[2] + g_markerF[2] * 0.25f * k}; holster_marker(p, false); }
}
static void draw(const HostStereoEye& e, float depthA, float depthB) {
#ifndef MPVR_DEV_PACKAGE
    return;
#endif
    if (!g_show || g_load.load() != 3 || !g_prog || g_rdDancer < 0.5f) return;
    g_dg[7]++;   // DEV318
    if (now_s() - g_frameStamp > 0.25) { g_dg[9]++; return; }
    const Quat q = {e.quat[0], e.quat[1], e.quat[2], e.quat[3]};
    float r[3][3]; for (int a = 0; a < 3; a++) { const float ax[3] = {a == 0 ? 1.f : 0.f, a == 1 ? 1.f : 0.f, a == 2 ? 1.f : 0.f}; qrot(q, ax, r[a]); }
    // out of this eye's view (bounding sphere around the middle of the model): not drawn
    {
        const float hb[3] = {0.5f * (g_h.bmin[0] + g_h.bmax[0]), 0.5f * (g_h.bmin[1] + g_h.bmax[1]), 0.5f * (g_h.bmin[2] + g_h.bmax[2])};
        float c[3]; for (int k = 0; k < 3; k++) c[k] = g_model[12 + k] + g_model[k] * hb[0] + g_model[4 + k] * hb[1] + g_model[8 + k] * hb[2] - e.pos[k];
        const float x = c[0] * r[0][0] + c[1] * r[0][1] + c[2] * r[0][2], y = c[0] * r[1][0] + c[1] * r[1][1] + c[2] * r[1][2], z = -(c[0] * r[2][0] + c[1] * r[2][1] + c[2] * r[2][2]);
        const float rad = g_radius * 1.15f;
        if (z < -rad || z > 80.f) { g_dg[10]++; return; }
        if (fabsf(x) - rad * sqrtf(1.f + e.tanX * e.tanX) > z * e.tanX) { g_dg[11]++; return; }
        if (fabsf(y) - rad * sqrtf(1.f + e.tanY * e.tanY) > z * e.tanY) { g_dg[11]++; return; }
    }
    if (g_palStamp != g_frameStamp) { eval_pose(); g_palStamp = g_frameStamp; }
    float view[16] = {0}; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) view[j * 4 + i] = r[i][j];
    for (int i = 0; i < 3; i++) view[12 + i] = -(r[i][0] * e.pos[0] + r[i][1] * e.pos[1] + r[i][2] * e.pos[2]); view[15] = 1.f;
    float proj[16] = {0}; proj[0] = 1.f / e.tanX; proj[5] = 1.f / e.tanY; proj[10] = -depthA; proj[11] = -1.f; proj[14] = depthB;
    float vp[16]; for (int c = 0; c < 4; c++) for (int rr = 0; rr < 4; rr++) { float s = 0.f; for (int k = 0; k < 4; k++) s += proj[k * 4 + rr] * view[c * 4 + k]; vp[c * 4 + rr] = s; }
    GLint pProg, pVao, pTex, pAct, pSamp, pDf; GLboolean pDm; glGetIntegerv(GL_CURRENT_PROGRAM, &pProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ACTIVE_TEXTURE, &pAct);
    glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex); glGetIntegerv(GL_SAMPLER_BINDING, &pSamp); glGetIntegerv(GL_DEPTH_FUNC, &pDf); glGetBooleanv(GL_DEPTH_WRITEMASK, &pDm);
    const GLboolean cull = glIsEnabled(GL_CULL_FACE), blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE);
    glUseProgram(g_prog); glBindVertexArray(g_vao); glBindTexture(GL_TEXTURE_2D, g_tex); glBindSampler(0, 0);
    glUniformMatrix4fv(u_vp, 1, GL_FALSE, vp); glUniformMatrix4fv(u_m, 1, GL_FALSE, g_model); glUniform4fv(u_b, (GLsizei)g_h.nBones * 3, g_pal);
    glUniform1f(u_bright, std::max(0.1f, std::min(2.f, g_rdBright))); glUniform1i(u_tex, 0);
    g_dg[8]++;   // DEV318
    {   // DEV320: the base, then the chosen beard and moustache (tinted)
        const GLenum it = (g_h.flags & 1) ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT; const size_t isz = (g_h.flags & 1) ? 4 : 2;
        glUniform3f(u_tint, 1.f, 1.f, 1.f); glDrawElements(GL_TRIANGLES, (GLsizei)g_baseIdx, it, nullptr);
        const int want[3] = {0, (int)(g_rdBeard + 0.5f), (int)(g_rdMoust + 0.5f)}; int seen[3] = {0, 0, 0};
        const float* tc = kHairTint[std::max(0, std::min(7, (int)(g_rdHairCol + 0.5f)))];
        for (int k = 0; k < g_nPart; k++) {
            const Part& pt = g_parts[k]; if (++seen[pt.group] != want[pt.group]) continue;
            if ((pt.group == 1 && g_hbBeard > 0.5f) || (pt.group == 2 && g_hbMoustLen > 0.05f)) continue;   // DEV328: the editor's beard / moustache instead
            if (strcmp(pt.name, "ORIGINAL") == 0) glUniform3f(u_tint, 1.f, 1.f, 1.f); else glUniform3f(u_tint, tc[0], tc[1], tc[2]);
            glDrawElements(GL_TRIANGLES, (GLsizei)pt.count, it, (const void*)(size_t(pt.first) * isz));
        }
    }
    hair::draw(vp);   // DEV328
    glBindVertexArray(pVao); glUseProgram(pProg); glBindSampler(0, pSamp); glBindTexture(GL_TEXTURE_2D, pTex); glActiveTexture(pAct);
    glDepthFunc(pDf); glDepthMask(pDm); (cull ? glEnable : glDisable)(GL_CULL_FACE); (blend ? glEnable : glDisable)(GL_BLEND); (depth ? glEnable : glDisable)(GL_DEPTH_TEST);
}
static void status() {
    music_scan();
    if (g_load.load() == 0 || g_load.load() == -1) { char p[600]; root_path(p, sizeof p, "ragnarock/dancer.mpdancer"); struct stat st; if (stat(p, &st) == 0) { if (g_load.load() == -1) g_load.store(0); if (g_club) load_start(); } else snprintf(g_loadWhy, sizeof g_loadWhy, "MODEL MISSING"); }
    const int ls = g_load.load();
    snprintf(g_rdStatus, sizeof g_rdStatus, "%s | %s | %s%s", ls == 3 ? "MODEL OK" : ls == 1 || ls == 2 ? "MODEL LOADING" : g_loadWhy,
             !g_musicFound ? "MUSIC MISSING" : mus2::g_failed.load() ? "MUSIC CANNOT PLAY" : "MUSIC OK",
             g_club ? "IN THE CLUB" : "NOT IN THE CLUB", g_club && !g_cfg.placed ? " - PLACE IT" : g_club && !g_stageRoom ? " - STAGE ROOM?" : "");
    for (char* c = g_rdStatus; *c; c++) if (*c >= 'a' && *c <= 'z') *c -= 32;
}
}   // namespace ragna

// ---- API (settings.cpp, game.cpp) ----
void ragna_dancer_frame(const HostStereoFrame& sf, const CamSave& base) { ragna::frame(sf, base); }
bool ragna_in_club() {   // DEV316: the Ragna Rock level is being played (holsters.cpp keeps the game's music channel there for the Discman)
#ifdef MPVR_DEV_PACKAGE
    return ragna::g_club && g_isInGame && *g_isInGame;
#else
    return false;
#endif
}
bool ragna_level1267() { static int was = -1; const bool r = ragna::g_club && g_isInGame && *g_isInGame; if ((int)r != was) { was = (int)r; LOG("MPVR_DISCMAN_RAGNA_1267: %s: the Discman %s the game's background", r ? "RAGNA ROCK level" : "not the club", r ? "silences" : "does not silence"); } return r; }   // the Ragna Rock level
static const bool kDancerOff1272 = true;   /* MPVR_DANCER_OFF_1272: the dancer not drawn (the user adds him back later) */
void ragna_dancer_draw(const HostStereoEye& eye, float depthA, float depthB) { if (kDancerOff1272) { static bool lg; if (!lg) { lg = true; LOG("MPVR_DANCER_OFF_1272: the Ragna Rock dancer is switched off (not drawn)"); } return; } ragna::draw(eye, depthA, depthB); }
void ragna_dancer_action(int what) {   // 0 place here, 1 save, 2 reset to default, 3 status
    using namespace ragna;
    if (what == 0) {
        const void* room = vr_max_room(); const uint8_t* pl = player_now();
        if (!room || !pl) { snprintf(g_rdStatus, sizeof g_rdStatus, "PLACE: ONLY IN PLAY"); return; }
        if (!g_club) { const char* rn = room_name(room); LOG("%s: PLACE refused in room %s: not the Ragna Rock level", kTag, rn ? rn : "?"); snprintf(g_rdStatus, sizeof g_rdStatus, "PLACE: ONLY IN THE RAGNA ROCK CLUB"); return; }   // DEV312: the club level only
        const float* pp = (const float*)(pl + 0x34 + 0x7c); float yaw = 0.f, hand = 1.f;
        if (g_handWorldValid[1] && now_s() - g_handWorldT < 0.25) {   // facing where the right controller points; which side is right, from its own axes
            const float* Rr = g_handWorldRot[1]; const float* Ff = g_handWorldRot[1] + 6; const float l = sqrtf(Ff[0] * Ff[0] + Ff[2] * Ff[2]);
            if (l > 0.2f) { yaw = atan2f(Ff[0], Ff[2]); hand = (Rr[0] * cosf(yaw) - Rr[2] * sinf(yaw)) < 0.f ? -1.f : 1.f; }
        }
        g_cfg.placed = true; g_cfg.room = room_key(room); for (int k = 0; k < 3; k++) g_cfg.anchor[k] = pp[k]; g_cfg.yaw = yaw; g_cfg.hand = hand;
        g_rdOff[0] = g_rdOff[1] = g_rdOff[2] = 0.f; g_rdRot = 0.f; g_stageRoom = room; g_floorKey[0] = 1e30f;
        const char* nm = room_name(room);
        LOG("%s: placed in room %s (%u) at %.2f %.2f %.2f yaw %.1f (SAVE CONFIGURATION keeps it)", kTag, nm ? nm : "?", g_cfg.room, pp[0], pp[1], pp[2], yaw * 57.2958f);
        if (g_rdDancer > 0.5f) load_start();
        snprintf(g_rdStatus, sizeof g_rdStatus, "PLACED IN %s - SAVE TO KEEP", nm ? nm : "THIS ROOM"); for (char* c = g_rdStatus; *c; c++) if (*c >= 'a' && *c <= 'z') *c -= 32;
        return;
    }
    if (what == 1) { snprintf(g_rdStatus, sizeof g_rdStatus, cfg_save() ? "CONFIGURATION SAVED" : "SAVE FAILED"); return; }
    if (what == 2) { cfg_defaults_values(); g_rdDancer = g_rdMusic = g_rdAnim = 1.f; g_rdSpeed = 1.f; g_rdLoop = 1.f; g_rdHeld = false;   /* DEV313 */ g_rdBeard = 1.f; g_rdMoust = 1.f; g_rdHairCol = 0.f;   /* DEV320 */ g_floorKey[0] = 1e30f; snprintf(g_rdStatus, sizeof g_rdStatus, "DEFAULTS SET (PLACE KEPT) - SAVE TO KEEP"); return; }
    if (what == 4) { if (g_rdDancer > 0.5f && g_club) load_start(); return; }   // a toggle changed
    status();
}
static bool ragna_r3d(void* self, const void* msg, int kind) { return ragna::r3d(self, msg, kind); }
static void ragna_markers(const CamSave& base) { ragna::markers(base); }
