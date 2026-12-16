// MPVR_CHAPVIDEO_DEV256: 2D videos of the marked firefights (phase D of the chapter books), recorded and played on the headset.
// Recording: encounters.h (gun.cpp) reports START / STOP / CANCEL of a marked firefight through chapvid_event(); between START and STOP the LEFT eye image of the
// normal game render is scaled into a 640x400 target (a shader draw, as in flashback_rec.h), read back through two pixel buffers (one frame late, no stall) at 20 fps
// and encoded by an own thread (MediaCodec H.264, 2 Mbit/s, MediaMuxer) to <root>/flashback/chap_<mission id>_<encounter>.mp4.part; a finished recording (STOP + 1.5 s
// tail) is renamed to chap_<mission id>_<encounter>.mp4 (replaces the older one: one file per encounter), a cancelled one (level change, death, exit) is deleted.
// Playing: the open book decodes the file of the shown chapter on a worker thread (MediaExtractor + MediaCodec to byte buffers, NV12 / I420 as in flashback_play.h),
// the GL thread uploads the newest frame as two small textures (Y, UV) and menu_books.h draws it on the left page, looping. The flashback system is not touched.
// Log phases (tag MPVR_CHAPVIDEO_DEV256): RECORDING STARTED, RECORDING STOPPED, VIDEO SAVED, VIDEO ASSIGNED TO CHAPTER, VIDEO LOADED, VIDEO PLAYING, VIDEO ERROR <reason>.
#pragma once
#include <GLES3/gl3.h>
#ifndef MPVR_KILLCAM_DIR
#define MPVR_KILLCAM_DIR
static std::string mpvr_killcam_dir() { std::string r = g_root; const size_t k = r.find("/files/"); return (k != std::string::npos ? r.substr(0, k) : r) + "/killcam"; }   // DEV556
#endif
#include <atomic>
#include <cerrno>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaExtractor.h>
#include <media/NdkMediaFormat.h>
#include <media/NdkMediaMuxer.h>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>
#include "mission_catalog.h"

bool gun_enc_all_dead();   // gun.cpp (encounters.h): every marked enemy of the running encounter is dead (DEV291)
extern float g_killcam1594; extern float g_recFps; extern float g_recZoom;   // DEV459: settings.cpp RECORDING ZOOM (%)
extern float g_vrTimeMul;   // gun.cpp: the game's time (bullet time < 1)   // encounters.h: 20 / 30 / 60 (RECORDING FPS in the ENCOUNTERS menu)
namespace chapvid {
static const int kW = 640, kH = 400;
static int s_fps = 20; static double s_nextShot;
static const double kTail = 0.5;   // DEV260: the stop already waits for the last body to lie still
static std::string file_for(const char* id, int idx) { char b[700]; snprintf(b, sizeof b, "%s/chap_%s_%d.mp4", mpvr_killcam_dir().c_str(), id, idx); return b; }   // DEV556
static bool file_ok_any929(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0; }
static bool file_ok(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 && st.st_size > 2000; }

// ======================= recording =======================
struct Frame { std::vector<uint8_t> rgba; int64_t us; };
static std::mutex s_mx;
static std::condition_variable s_cv;
static std::deque<Frame> s_queue;
static std::vector<std::vector<uint8_t>> s_free;
static bool s_stop, s_threadOn;
static std::thread s_thread;
static std::atomic<int> s_written{0}, s_dropped{0};
static std::atomic<bool> s_encOk{false};
static std::string s_final, s_tmp, s_id;
static int s_idx;
static int s_resKind, s_resIdx; static double s_resT; static const char* s_resWhy;   // DEV308: how the last recording ended (1 saved, 2 not), for the strip
static bool s_active, s_failed, s_encOn;
static std::deque<Frame> s_ring;   // DEV258: the last 1.5 s before the first kill
static int64_t s_baseUs;
static const double kPre = 1.5;
static double s_t0, s_stopAt = -1.0, s_lastShot;

static void rgba_to_nv12(const uint8_t* src, uint8_t* y, uint8_t* uv, int stride) {   // GL rows are bottom-up: flip while converting; BT.601 limited range
    for (int j = 0; j < kH; j++) {
        const uint8_t* s = src + (size_t)(kH - 1 - j) * kW * 4; uint8_t* d = y + (size_t)j * stride;
        for (int i = 0; i < kW; i++, s += 4) d[i] = (uint8_t)((66 * s[0] + 129 * s[1] + 25 * s[2] + 128) / 256 + 16);
    }
    for (int j = 0; j < kH / 2; j++) {
        const uint8_t* s = src + (size_t)(kH - 1 - 2 * j) * kW * 4; uint8_t* d = uv + (size_t)j * stride;
        for (int i = 0; i < kW / 2; i++, s += 8) {
            d[2 * i] = (uint8_t)((-38 * s[0] - 74 * s[1] + 112 * s[2] + 128) / 256 + 128);
            d[2 * i + 1] = (uint8_t)((112 * s[0] - 94 * s[1] - 18 * s[2] + 128) / 256 + 128);
        }
    }
}
static void encoder_main(std::string path) {
    int fd = open(path.c_str(), O_CREAT | O_TRUNC | O_RDWR, 0664);
    AMediaMuxer* mux = fd >= 0 ? AMediaMuxer_new(fd, AMEDIAMUXER_OUTPUT_FORMAT_MPEG_4) : nullptr;
    AMediaCodec* codec = AMediaCodec_createEncoderByType("video/avc");
    AMediaFormat* fmt = AMediaFormat_new();
    AMediaFormat_setString(fmt, AMEDIAFORMAT_KEY_MIME, "video/avc");
    AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_WIDTH, kW); AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_HEIGHT, kH);
    AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_COLOR_FORMAT, 21);   // COLOR_FormatYUV420SemiPlanar (NV12)
    AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_BIT_RATE, 2000000 * s_fps / 20);
    AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_FRAME_RATE, s_fps); AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_I_FRAME_INTERVAL, 1);
    bool ok = mux && codec && AMediaCodec_configure(codec, fmt, nullptr, nullptr, AMEDIACODEC_CONFIGURE_FLAG_ENCODE) == AMEDIA_OK && AMediaCodec_start(codec) == AMEDIA_OK;
    AMediaFormat_delete(fmt);
    int stride = kW, slice = kH;
    if (ok) if (AMediaFormat* in = AMediaCodec_getInputFormat(codec)) {
        int32_t v;
        if (AMediaFormat_getInt32(in, "stride", &v) && v >= kW) stride = v;
        if (AMediaFormat_getInt32(in, "slice-height", &v) && v >= kH) slice = v;
        AMediaFormat_delete(in);
    }
    if (!ok) LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ERROR encoder cannot start (%s%s%s)", fd < 0 ? "file not writable " : "", !mux ? "muxer " : "", !codec ? "no H.264 encoder" : "configure/start failed");
    ssize_t track = -1; bool muxing = false, eosSent = false, done = !ok;
    auto drain = [&](bool untilEos) {
        for (;;) {
            AMediaCodecBufferInfo info;
            const ssize_t o = AMediaCodec_dequeueOutputBuffer(codec, &info, untilEos ? 10000 : 0);
            if (o == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
                AMediaFormat* f = AMediaCodec_getOutputFormat(codec); track = AMediaMuxer_addTrack(mux, f); AMediaFormat_delete(f);
                muxing = track >= 0 && AMediaMuxer_start(mux) == AMEDIA_OK; continue;
            }
            if (o < 0) { if (untilEos && o == AMEDIACODEC_INFO_TRY_AGAIN_LATER) continue; return; }
            size_t cap = 0; uint8_t* buf = AMediaCodec_getOutputBuffer(codec, (size_t)o, &cap);
            if (buf && muxing && info.size > 0 && !(info.flags & AMEDIACODEC_BUFFER_FLAG_CODEC_CONFIG)) AMediaMuxer_writeSampleData(mux, (size_t)track, buf, &info);
            AMediaCodec_releaseOutputBuffer(codec, (size_t)o, false);
            if (info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) { done = true; return; }
        }
    };
    for (;;) {
        Frame f;
        { std::unique_lock<std::mutex> lk(s_mx); s_cv.wait(lk, [] { return s_stop || !s_queue.empty(); }); if (s_queue.empty() && s_stop) break; f = std::move(s_queue.front()); s_queue.pop_front(); }
        if (ok) {
            const ssize_t i = AMediaCodec_dequeueInputBuffer(codec, 20000);
            if (i >= 0) {
                size_t cap = 0; uint8_t* in = AMediaCodec_getInputBuffer(codec, (size_t)i, &cap);
                const size_t need = (size_t)stride * slice + (size_t)stride * kH / 2;
                if (in && cap >= need) { rgba_to_nv12(f.rgba.data(), in, in + (size_t)stride * slice, stride); AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, need, (uint64_t)f.us, 0); s_written++; }
                else { AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, 0, (uint64_t)f.us, 0); s_dropped++; }
            } else s_dropped++;
            drain(false);
        }
        std::lock_guard<std::mutex> lk(s_mx); s_free.push_back(std::move(f.rgba));
    }
    if (ok) {
        const ssize_t i = AMediaCodec_dequeueInputBuffer(codec, 100000);
        if (i >= 0) { AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, 0, 0, AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM); eosSent = true; }
        for (int n = 0; eosSent && !done && n < 300; n++) drain(true);
        AMediaCodec_stop(codec);
    }
    s_encOk = ok && muxing;
    if (codec) AMediaCodec_delete(codec);
    if (mux) { if (muxing) AMediaMuxer_stop(mux); AMediaMuxer_delete(mux); }
    if (fd >= 0) close(fd);
}

static GLuint s_fbo, s_tex, s_pbo[2], s_prog, s_vao, s_sampler;
static GLint u_tex, u_rect;
static bool s_pboFull[2];
static int64_t s_pboUs[2];
static int s_pbi;
static bool gl_ready() {
    if (s_fbo || s_failed) return s_fbo != 0;
    GLint prevFb, prevTex, prevPbo;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFb); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &prevPbo);
    glGenTextures(1, &s_tex); glBindTexture(GL_TEXTURE_2D, s_tex); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, kW, kH);
    glGenFramebuffers(1, &s_fbo); glBindFramebuffer(GL_FRAMEBUFFER, s_fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_tex, 0);
    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glGenBuffers(2, s_pbo);
    for (int i = 0; i < 2; i++) { glBindBuffer(GL_PIXEL_PACK_BUFFER, s_pbo[i]); glBufferData(GL_PIXEL_PACK_BUFFER, (GLsizeiptr)kW * kH * 4, nullptr, GL_STREAM_READ); }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, prevPbo); glBindTexture(GL_TEXTURE_2D, prevTex); glBindFramebuffer(GL_FRAMEBUFFER, prevFb);
    const char* vs = "#version 300 es\nuniform vec4 uRect; out vec2 vT; void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0); vT=mix(uRect.xy,uRect.zw,a*0.5+0.5); gl_Position=vec4(a,0.0,1.0); }";
    const char* fs = "#version 300 es\nprecision mediump float; in vec2 vT; uniform sampler2D uT; out vec4 o; void main(){ o=vec4(texture(uT,vT).rgb,1.0); }";
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
    s_prog = glCreateProgram(); glAttachShader(s_prog, v); glAttachShader(s_prog, f); glLinkProgram(s_prog); glDeleteShader(v); glDeleteShader(f);
    GLint linked = 0; glGetProgramiv(s_prog, GL_LINK_STATUS, &linked);
    u_tex = glGetUniformLocation(s_prog, "uT"); u_rect = glGetUniformLocation(s_prog, "uRect");
    glGenVertexArrays(1, &s_vao); glGenSamplers(1, &s_sampler);
    glSamplerParameteri(s_sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glSamplerParameteri(s_sampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glSamplerParameteri(s_sampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glSamplerParameteri(s_sampler, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(s_sampler, 0x8A48 /* TEXTURE_SRGB_DECODE_EXT */, 0x8A4A /* SKIP_DECODE_EXT */);   // the stored bytes of the eye image are copied unchanged
    while (glGetError() != GL_NO_ERROR) {}
    if (!complete || !linked) { s_failed = true; LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ERROR capture target %s, shader %s", complete ? "ok" : "INCOMPLETE", linked ? "ok" : "FAILED"); return false; }
    return true;
}

static int64_t s_killUs929 = -1;   /* DEV929: the time of the last marked kill in the video (us) */
static bool s_partial929;          /* DEV929: this finish keeps only the part up to the last kill */
static std::string partial_mark929(const std::string& f) { return f + ".partial"; }
static bool trim929(const std::string& src, const std::string& dst, int64_t cutUs, int* nOut) {   /* copy the samples up to cutUs into a new MP4 */
    *nOut = 0; const int fd = open(src.c_str(), O_RDONLY | O_CLOEXEC); if (fd < 0) return false;
    struct stat st{}; fstat(fd, &st);
    AMediaExtractor* ex = AMediaExtractor_new(); bool ok = ex && AMediaExtractor_setDataSourceFd(ex, fd, 0, st.st_size) == AMEDIA_OK && AMediaExtractor_getTrackCount(ex) > 0;
    const int ofd = ok ? open(dst.c_str(), O_CREAT | O_TRUNC | O_RDWR | O_CLOEXEC, 0664) : -1;
    AMediaMuxer* mx = ofd >= 0 ? AMediaMuxer_new(ofd, AMEDIAMUXER_OUTPUT_FORMAT_MPEG_4) : nullptr;
    ssize_t tr = -1;
    if (mx) { AMediaFormat* f = AMediaExtractor_getTrackFormat(ex, 0); tr = AMediaMuxer_addTrack(mx, f); AMediaFormat_delete(f); AMediaExtractor_selectTrack(ex, 0); }
    if (tr >= 0 && AMediaMuxer_start(mx) == AMEDIA_OK) {
        std::vector<uint8_t> buf(4 << 20);
        for (;;) {
            const ssize_t sz = AMediaExtractor_readSampleData(ex, buf.data(), buf.size()); if (sz < 0) break;
            const int64_t t = AMediaExtractor_getSampleTime(ex); if (t > cutUs) break;
            AMediaCodecBufferInfo info{0, (int32_t)sz, t, (uint32_t)((AMediaExtractor_getSampleFlags(ex) & AMEDIAEXTRACTOR_SAMPLE_FLAG_SYNC) ? 1 : 0)};
            AMediaMuxer_writeSampleData(mx, (size_t)tr, buf.data(), &info); (*nOut)++;
            if (!AMediaExtractor_advance(ex)) break;
        }
        AMediaMuxer_stop(mx);
    } else ok = false;
    if (mx) AMediaMuxer_delete(mx); if (ofd >= 0) close(ofd); if (ex) AMediaExtractor_delete(ex); close(fd);
    return ok && *nOut >= 10;
}
static void finish(bool keep, const char* why);
static void begin(const char* id, int idx) { if (::g_killcam1594 < 0.5f) { LOG("MPVR_KILLCAM_SET_DEV1594: KILLCAM RECORDING is OFF: scene %d of %s is not recorded", idx, id); return; }   // START of a marked firefight
    if (s_active && s_stopAt > 0.0) finish(true, "the next firefight starts");   // the tail of the last one is over
    { struct stat st1266; if (!s_active && stat(file_for(id, idx).c_str(), &st1266) == 0 && st1266.st_size > 0) { LOG("MPVR_KC_SKIP_1266: scene %d of %s is already recorded (%lld bytes): not recorded again, no event log (delete it in the book to record it again)", idx, id, (long long)st1266.st_size); return; } }   /* MPVR_KC_SKIP_1266 */
    if (s_active) { LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ERROR a recording is already running (%s %d), new START ignored", s_id.c_str(), s_idx); return; }
    if (s_failed) { LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ERROR recording disabled (capture target failed earlier)"); return; }
    mkdir(mpvr_killcam_dir().c_str(), 0775);   // DEV556
    s_fps = g_recFps > 45.f ? 60 : g_recFps > 27.f ? 30 : 24; s_nextShot = 0.0;
    s_id = id; s_idx = idx; s_final = file_for(id, idx); s_tmp = s_final + ".part";
    s_killUs929 = -1; s_partial929 = false;   /* DEV929 */
    s_t0 = now_s(); s_lastShot = -1.0; s_stopAt = -1.0; s_pboFull[0] = s_pboFull[1] = false; s_pbi = 0; s_written = 0; s_dropped = 0; s_encOk = false;
    { std::lock_guard<std::mutex> lk(s_mx); s_stop = false; s_queue.clear(); }
    s_encOn = false; s_ring.clear(); s_baseUs = 0; s_active = true;
    LOG("MPVR_CHAPVIDEO_DEV256: RECORDING STARTED chapter %s encounter %d -> %s (%dx%d, %d fps, waiting for the first kill, pre-roll %.1f s)", id, idx, s_tmp.c_str(), kW, kH, s_fps, kPre);
}
static void finish(bool keep, const char* why) {   // keep: a finished firefight (renamed to the final file); else the part file is deleted
    if (!s_active) return;
    s_active = false; s_stopAt = -1.0;
    s_resT = now_s(); s_resIdx = s_idx; s_resKind = 2; s_resWhy = why;   // DEV308
    { std::lock_guard<std::mutex> lk(s_mx); s_stop = true; }
    s_cv.notify_all();
    const bool started1234 = s_threadOn;   /* MPVR_REC_UNMARKED_1234: the encoder runs only after the first counted kill */
    if (s_threadOn) { s_thread.join(); s_threadOn = false; }   // finishing the file takes well under a second
    s_ring.clear(); s_encOn = false;
    const int frames = s_written.load(); const double sec = now_s() - s_t0;
    LOG("MPVR_CHAPVIDEO_DEV256: RECORDING STOPPED chapter %s encounter %d (%s): %.1f s, %d frames written, %d dropped", s_id.c_str(), s_idx, why, sec, frames, s_dropped.load());
    const bool partial929 = s_partial929; s_partial929 = false;
    if (keep && partial929 && s_encOk && frames >= 10) {   /* DEV929: cut after the last marked kill */
        int n929 = 0; const std::string cut = s_final + ".cut";
        if (trim929(s_tmp, cut, s_killUs929 + 500000, &n929) && rename(cut.c_str(), s_final.c_str()) == 0) {
            remove(s_tmp.c_str()); if (FILE* pm = fopen(partial_mark929(s_final).c_str(), "w")) { fputs("partial", pm); fclose(pm); }
            s_resKind = 1; s_resWhy = "saved up to the last kill";
            LOG("MPVR_REC_PARTIAL_DEV929: %s: the recording did not finish (%s): saved up to the last marked kill (%.1f s, %d frames), PARTIAL: a full recording replaces it", s_final.c_str(), why, s_killUs929 / 1e6, n929);
        } else { remove(cut.c_str()); remove(s_tmp.c_str()); LOG("MPVR_REC_PARTIAL_DEV929: cutting the unfinished recording failed (%d frames): nothing saved", n929); }
        return;
    }
    if (keep && s_encOk && frames >= 10) {
        remove(partial_mark929(s_final).c_str());   /* DEV929: a full video */
        if (rename(s_tmp.c_str(), s_final.c_str()) == 0) {
            struct stat st{}; stat(s_final.c_str(), &st);
            LOG("MPVR_CHAPVIDEO_DEV256: VIDEO SAVED %s (%lld bytes, %.1f s)", s_final.c_str(), (long long)st.st_size, frames / (double)s_fps);
            LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ASSIGNED TO CHAPTER %s (encounter %d) -> book page of that chapter", s_id.c_str(), s_idx);
            s_resKind = 1;   // DEV308
        } else LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ERROR cannot rename %s to %s (errno %d)", s_tmp.c_str(), s_final.c_str(), errno);
    } else {
        remove(s_tmp.c_str());
        if (keep) s_resWhy = !started1234 ? "no counted kill: the video never started" : s_encOk ? "the recording was too short" : "the video encoder failed";   // DEV308 / MPVR_REC_UNMARKED_1234
        if (keep) LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ERROR nothing saved: %s (%d frames)", !started1234 ? "no counted kill, the encoder never started" : s_encOk ? "recording too short" : "encoder or muxer failed", frames);
        else LOG("MPVR_CHAPVIDEO_DEV256: recording discarded (%s)", why);
    }
}
static void first_kill() {   // the encoder starts now; the ring (up to 1.5 s before this kill) goes first
    if (!s_active || s_encOn) return;
    s_baseUs = s_ring.empty() ? 0 : s_ring.front().us;
    { std::lock_guard<std::mutex> lk(s_mx); for (auto& f : s_ring) { f.us -= s_baseUs; s_queue.push_back(std::move(f)); } }
    LOG("MPVR_CHAPVIDEO_DEV256: first kill: video starts with %zu frames of pre-roll", s_ring.size());
    s_ring.clear(); s_encOn = true;
    s_killUs929 = (int64_t)((now_s() - s_t0) * 1e6) - s_baseUs; LOG("MPVR_REC_KILL_DEV929: marked kill 1 at %.1f s of the video", s_killUs929 / 1e6);   /* DEV929 */
    s_thread = std::thread(encoder_main, s_tmp); s_threadOn = true; s_cv.notify_one();
}
static void housekeeping() {   // the house scene runs: the main menu (game left) or the pause menu
    if (!s_active) return;
    if (s_encOn && (s_stopAt > 0.0 || gun_enc_all_dead())) finish(true, "menu after the firefight: saved for the book at once");   // DEV291 / DEV292: never discarded here (the pause menu is not "in game" either)
}   // the book scene calls it each frame
static void push(int pb) {   // the read-back of an earlier frame is complete: map it and queue it
    glBindBuffer(GL_PIXEL_PACK_BUFFER, s_pbo[pb]);
    const void* p = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, (GLsizeiptr)kW * kH * 4, GL_MAP_READ_BIT);
    if (p) {
        static int checks;
        if (checks < 2) {   // is there a picture? (mean / min / max over a grid of pixels)
            checks++; const uint8_t* px = (const uint8_t*)p; double sum = 0; int lo = 255, hi = 0, n = 0;
            for (int y = 16; y < kH; y += 48) for (int x = 16; x < kW; x += 64) { const uint8_t* q = px + ((size_t)y * kW + x) * 4; const int v = (q[0] + q[1] + q[2]) / 3; sum += v; lo = v < lo ? v : lo; hi = v > hi ? v : hi; n++; }
            LOG("MPVR_CHAPVIDEO_DEV256: first captured frames brightness mean %.1f min %d max %d", sum / n, lo, hi);
        }
        if (!s_encOn) {   // DEV258: waiting for the first kill: keep only the last 1.5 s
            std::vector<uint8_t> b; { std::lock_guard<std::mutex> lk(s_mx); if (!s_free.empty()) { b = std::move(s_free.back()); s_free.pop_back(); } }
            b.resize((size_t)kW * kH * 4); memcpy(b.data(), p, b.size()); s_ring.push_back({std::move(b), s_pboUs[pb]});
            while (s_ring.size() > (size_t)fminf(kPre * s_fps, 60.f)) { std::lock_guard<std::mutex> lk(s_mx); s_free.push_back(std::move(s_ring.front().rgba)); s_ring.pop_front(); }
        } else {
        std::vector<uint8_t> buf; bool room;
        { std::lock_guard<std::mutex> lk(s_mx); room = s_queue.size() < 8; if (!room) s_dropped++; else if (!s_free.empty()) { buf = std::move(s_free.back()); s_free.pop_back(); } }
        if (room) { buf.resize((size_t)kW * kH * 4); memcpy(buf.data(), p, buf.size()); { std::lock_guard<std::mutex> lk(s_mx); s_queue.push_back({std::move(buf), s_pboUs[pb] - s_baseUs}); } s_cv.notify_one(); }
        }
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
    }
    s_pboFull[pb] = false;
}
// After the LEFT eye of the game is drawn, before it goes to the headset: srcTex is that eye's image. Nothing unless a firefight is being recorded.
static void capture_eye(int e, GLuint srcTex) {
    if (!s_active || e != 0 || !srcTex) return;
    const double t = now_s();
    if (s_stopAt > 0.0 && t >= s_stopAt) { finish(true, "the last marked enemy is dead"); return; }
    if (t + 0.004 < s_nextShot) return;   // paced on a running schedule, so 60 fps works on a 72 / 90 Hz display
    s_nextShot = fmax(s_nextShot + 1.0 / s_fps, t - 1.0 / s_fps);
    if (!gl_ready()) { finish(false, "capture target failed"); return; }
    GLint prevRead, prevDraw, prevPbo, prevProg, prevVao, prevActive, prevTex, prevSampler, vp[4];
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevRead); glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prevDraw); glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &prevPbo);
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao); glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActive); glGetIntegerv(GL_VIEWPORT, vp);
    GLboolean mask[4]; glGetBooleanv(GL_COLOR_WRITEMASK, mask);
    const GLboolean srgb = glIsEnabled(0x8DB9), scissor = glIsEnabled(GL_SCISSOR_TEST), depth = glIsEnabled(GL_DEPTH_TEST), blend = glIsEnabled(GL_BLEND), cull = glIsEnabled(GL_CULL_FACE), stencil = glIsEnabled(GL_STENCIL_TEST);
    glDisable(0x8DB9); glDisable(GL_SCISSOR_TEST); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_SAMPLER_BINDING, &prevSampler);
    // the part of the eye image that has the screen's 8:5 shape (centred), so the picture is not stretched
    const float sa = (g_h > 0 ? (float)g_w / (float)g_h : 1.f), want = (float)kW / kH;
    float u0 = 0.f, u1 = 1.f, v0 = 0.f, v1 = 1.f;
    if (sa < want) { const float h = sa / want; v0 = 0.5f - h * 0.5f; v1 = 0.5f + h * 0.5f; } else { const float w = want / sa; u0 = 0.5f - w * 0.5f; u1 = 0.5f + w * 0.5f; }
    { const float z = 100.f / fmaxf(100.f, fminf(400.f, g_recZoom)); const float cu = 0.5f * (u0 + u1), cv = 0.5f * (v0 + v1), hu = 0.5f * (u1 - u0) * z, hv = 0.5f * (v1 - v0) * z; u0 = cu - hu; u1 = cu + hu; v0 = cv - hv; v1 = cv + hv; }   // DEV459: the zoom
    /* DEV562: the line that set the width again (past the edges) removed */
    { const float sh = fminf(0.10f, fmaxf(0.f, v0)); v0 -= sh; v1 -= sh;   /* MPVR_KILLCAM_FRAME_1114: lower: the body and the hands as the player has them are in the picture */
      static double tl; if (t - tl > 10.0) { tl = t; LOG("MPVR_KILLCAM_FRAME_1114: the video takes %.2f..%.2f x %.2f..%.2f of the eye picture (zoom %.0f %%)", u0, u1, v0, v1, g_recZoom); } }
    {   // DEV283: hand-held camera: walking bob (in game time), a little sway
        static double ph, sw, lastT; const double dt = lastT > 0.0 ? fmin(0.1, t - lastT) : 0.0; lastT = t;
        const float tm = g_vrTimeMul > 0.05f && g_vrTimeMul < 1.5f ? g_vrTimeMul : 1.f;
        const float spd = now_s() - g_stickMagT < 0.3 ? fminf(1.f, g_stickMagNow) : 0.f;
        ph += dt * 6.2832 * 1.9 * spd * tm; sw += dt * 6.2832 * 0.35 * tm;
        const float amp = 0.012f * spd, dx = amp * 0.6f * sinf((float)ph) + 0.002f * sinf((float)sw), dy = amp * sinf(2.f * (float)ph) + 0.0015f * sinf((float)sw * 1.3f);
        const float cu = 0.5f * (u0 + u1) + dx, cv = 0.5f * (v0 + v1) + dy, hu = 0.46f * (u1 - u0), hv = 0.46f * (v1 - v0);
        u0 = cu - hu; u1 = cu + hu; v0 = cv - hv; v1 = cv + hv;
    }
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s_fbo); glViewport(0, 0, kW, kH);
    glUseProgram(s_prog); glBindVertexArray(s_vao); glUniform4f(u_rect, u0, v0, u1, v1);
    glBindTexture(GL_TEXTURE_2D, srcTex); glBindSampler(0, s_sampler); glUniform1i(u_tex, 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    if (s_pboFull[s_pbi]) push(s_pbi);   // the frame read into this buffer two frames ago
    glBindFramebuffer(GL_READ_FRAMEBUFFER, s_fbo); glBindBuffer(GL_PIXEL_PACK_BUFFER, s_pbo[s_pbi]);
    glReadPixels(0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    s_pboFull[s_pbi] = true; s_pboUs[s_pbi] = (int64_t)((t - s_t0) * 1e6); s_pbi ^= 1; s_lastShot = t;
    glBindSampler(0, prevSampler); glBindTexture(GL_TEXTURE_2D, prevTex); glActiveTexture(prevActive);
    glBindVertexArray(prevVao); glUseProgram(prevProg);
    glViewport(vp[0], vp[1], vp[2], vp[3]); glColorMask(mask[0], mask[1], mask[2], mask[3]);
    if (srgb) glEnable(0x8DB9);
    if (scissor) glEnable(GL_SCISSOR_TEST);
    if (depth) glEnable(GL_DEPTH_TEST);
    if (blend) glEnable(GL_BLEND);
    if (cull) glEnable(GL_CULL_FACE);
    if (stencil) glEnable(GL_STENCIL_TEST);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, prevPbo); glBindFramebuffer(GL_READ_FRAMEBUFFER, prevRead); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, prevDraw);
}

// ======================= playing (the open book) =======================
static std::thread s_pth;
static std::atomic<bool> s_pStop{false}, s_pEnded{false};
static std::mutex s_pmx;
static std::vector<uint8_t> s_py, s_puv;
static int s_pw, s_ph;
static bool s_pnew, s_pOn, s_pThreadOn, s_pFrame;
static std::string s_pPath, s_pErr;   // s_pErr: set by the decoder thread under s_pmx
static double s_pEndedAt = -1.0;
static GLuint s_ptexY, s_ptexUV, s_pprog, s_pvao;
static GLint pu_vp, pu_m, pu_rect, pu_y, pu_texY, pu_texUV, pu_fx;
static double s_pShowT;   // DEV300: when the first picture of this playback appeared
static float s_pFadeMul = 1.f;   // DEV305: the journey credits fade the picture through black (the books leave it at 1)
static int s_ptexW, s_ptexH;
static bool s_pfailed;

static void play_error(const char* path, const char* why) {
    LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ERROR %s: %s", why, path);
    std::lock_guard<std::mutex> lk(s_pmx); s_pErr = why;
}
static void decode_main(std::string path, int fd) {   // fd: owned here
    AMediaExtractor* ex = AMediaExtractor_new(); AMediaCodec* codec = nullptr;
    struct stat st{}; const off64_t length = fd >= 0 && fstat(fd, &st) == 0 ? st.st_size : 0;
    bool ok = false; int w = 0, h = 0; const char* why = nullptr;
    if (fd < 0 || length <= 0) why = "cannot open the file";
    else if (AMediaExtractor_setDataSourceFd(ex, fd, 0, length) != AMEDIA_OK) why = "not a readable MP4";
    else {
        why = "no video track";
        for (size_t t = 0; t < AMediaExtractor_getTrackCount(ex); t++) {
            AMediaFormat* f = AMediaExtractor_getTrackFormat(ex, t); const char* mime = nullptr;
            if (AMediaFormat_getString(f, AMEDIAFORMAT_KEY_MIME, &mime) && mime && !strncmp(mime, "video/", 6)) {
                int32_t fw = 0, fh = 0; AMediaFormat_getInt32(f, AMEDIAFORMAT_KEY_WIDTH, &fw); AMediaFormat_getInt32(f, AMEDIAFORMAT_KEY_HEIGHT, &fh); w = fw; h = fh;
                AMediaExtractor_selectTrack(ex, t);
                if (w <= 0 || h <= 0 || (w & 1) || (h & 1)) why = "invalid video size";
                else if (!(codec = AMediaCodec_createDecoderByType(mime))) why = "no decoder for this video";
                else if (AMediaCodec_configure(codec, f, nullptr, nullptr, 0) != AMEDIA_OK) why = "decoder rejected the video";
                else if (AMediaCodec_start(codec) != AMEDIA_OK) why = "decoder did not start";
                else { ok = true; why = nullptr; }
                AMediaFormat_delete(f); break;
            }
            AMediaFormat_delete(f);
        }
    }
    if (ok) LOG("MPVR_CHAPVIDEO_DEV256: VIDEO LOADED %s (%dx%d, %lld bytes)", path.c_str(), w, h, (long long)length);
    else play_error(path.c_str(), why);
    const double t0 = now_s(); bool inputDone = false; int frames = 0; int32_t stride = w, slice = h, colorFormat = 21;
    auto read_format = [&]() {
        AMediaFormat* of = AMediaCodec_getOutputFormat(codec); int32_t v;
        if (AMediaFormat_getInt32(of, "stride", &v) && v >= w) stride = v;
        if (AMediaFormat_getInt32(of, "slice-height", &v) && v >= h) slice = v;
        if (AMediaFormat_getInt32(of, AMEDIAFORMAT_KEY_COLOR_FORMAT, &v)) colorFormat = v;
        AMediaFormat_delete(of);
    };
    while (ok && !s_pStop) {
        if (!inputDone) {
            const ssize_t i = AMediaCodec_dequeueInputBuffer(codec, 2000);
            if (i >= 0) {
                size_t cap = 0; uint8_t* buf = AMediaCodec_getInputBuffer(codec, (size_t)i, &cap);
                const ssize_t n = buf ? AMediaExtractor_readSampleData(ex, buf, cap) : -1;
                if (n < 0) { AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, 0, 0, AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM); inputDone = true; }
                else { AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, (size_t)n, (uint64_t)AMediaExtractor_getSampleTime(ex), 0); AMediaExtractor_advance(ex); }
            }
        }
        AMediaCodecBufferInfo info; const ssize_t o = AMediaCodec_dequeueOutputBuffer(codec, &info, 5000);
        if (o == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) { read_format(); continue; }
        if (o < 0) continue;
        if (info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) { AMediaCodec_releaseOutputBuffer(codec, (size_t)o, false); break; }
        const double due = t0 + info.presentationTimeUs * 1e-6;
        while (!s_pStop && now_s() < due) usleep(2000);
        size_t cap = 0; const uint8_t* buf = AMediaCodec_getOutputBuffer(codec, (size_t)o, &cap);
        const size_t ySize = (size_t)stride * slice;
        if (buf && info.size > 0 && cap >= (size_t)info.offset + ySize + (size_t)stride * (h / 2)) {
            const uint8_t* py = buf + info.offset; const uint8_t* pc = py + ySize; const bool planar = colorFormat == 19;   // I420; everything else here is NV12
            std::lock_guard<std::mutex> lk(s_pmx);
            s_pw = w; s_ph = h; s_py.resize((size_t)w * h); s_puv.resize((size_t)w * h / 2);
            for (int j = 0; j < h; j++) memcpy(&s_py[(size_t)j * w], py + (size_t)j * stride, w);
            for (int j = 0; j < h / 2; j++) {
                uint8_t* d = &s_puv[(size_t)j * w];
                if (!planar) memcpy(d, pc + (size_t)j * stride, w);
                else { const uint8_t* su = pc + (size_t)j * (stride / 2); const uint8_t* sv = pc + (size_t)(stride / 2) * (slice / 2) + (size_t)j * (stride / 2); for (int i = 0; i < w / 2; i++) { d[2 * i] = su[i]; d[2 * i + 1] = sv[i]; } }
            }
            s_pnew = true; frames++;
        }
        AMediaCodec_releaseOutputBuffer(codec, (size_t)o, false);
    }
    if (ok && frames == 0 && !s_pStop) play_error(path.c_str(), "decoder gave no picture");
    if (codec) { AMediaCodec_stop(codec); AMediaCodec_delete(codec); }
    AMediaExtractor_delete(ex);
    if (fd >= 0) close(fd);
    s_pEnded = true;
}
static void play_stop() {
    if (!s_pOn) return;
    s_pStop = true;
    if (s_pThreadOn) { s_pth.join(); s_pThreadOn = false; }
    s_pOn = false; s_pFrame = false; s_pPath.clear();
    LOG("MPVR_CHAPVIDEO_DEV256: playback closed");
}
static void play_start(const std::string& path) {
    if (s_pOn) { s_pStop = true; if (s_pThreadOn) { s_pth.join(); s_pThreadOn = false; } s_pOn = false; }
    { std::lock_guard<std::mutex> lk(s_pmx); s_pnew = false; s_pErr.clear(); }
    s_pFrame = false; s_pPath = path; s_pEndedAt = -1.0;
    const int fd = open(path.c_str(), O_RDONLY);
    if (fd < 0) { play_error(path.c_str(), "cannot open the file"); s_pOn = true; s_pEnded = true; return; }
    s_pStop = false; s_pEnded = false;
    s_pth = std::thread(decode_main, path, fd); s_pThreadOn = true; s_pOn = true;
}
static std::string play_err() { std::lock_guard<std::mutex> lk(s_pmx); return s_pErr; }
// Once per frame (the book): want = the file to show ("" none); restart = REPLAY pressed. Loops at the end. Returns true when the shown state changed (error appeared).
static bool play_tick(const std::string& want, bool restart) {
    if (want.empty()) { play_stop(); return false; }
    const bool hadErr = !play_err().empty();
    if (!s_pOn || want != s_pPath || restart) play_start(want);
    else if (s_pEnded && !hadErr) {
        if (s_pEndedAt < 0.0) s_pEndedAt = now_s();
        else if (now_s() - s_pEndedAt > 1.0) play_start(want);   // loop
    }
    return !hadErr && !play_err().empty();
}
static bool play_has_picture() { return s_pFrame && s_ptexY; }
static bool pgl_init() {
    if (s_pprog || s_pfailed) return s_pprog != 0;
    const char* vs = R"(#version 300 es
uniform mat4 uVP, uM; uniform vec4 uRect; uniform float uY; out vec2 vT;
const vec2 C[6] = vec2[6](vec2(0.,0.),vec2(1.,0.),vec2(1.,1.),vec2(0.,0.),vec2(1.,1.),vec2(0.,1.));
void main(){ vec2 c=C[gl_VertexID]; vT=c; gl_Position=uVP*uM*vec4(mix(uRect.x,uRect.y,c.x),uY,mix(uRect.z,uRect.w,c.y),1.0); })";
    const char* fs = R"(#version 300 es
precision mediump float; in vec2 vT; uniform sampler2D uTY, uTUV; uniform vec4 uFx; out vec4 o;
void main(){ vec2 t=vec2(0.5)+(vT-vec2(0.5))*uFx.z; float y=1.164*(texture(uTY,t).r-0.0625); vec2 c=texture(uTUV,t).rg-0.5;
  vec3 col=clamp(vec3(y+1.596*c.y, y-0.392*c.x-0.813*c.y, y+2.017*c.x),0.0,1.0); col=mix(vec3(dot(col,vec3(0.3,0.59,0.11))),col,uFx.w);
  o=vec4(clamp(col*uFx.x+vec3(uFx.y),0.0,1.0),1.0); })";
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
    GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { glDeleteProgram(p); s_pfailed = true; LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ERROR video shader failed, the book shows no video"); return false; }
    s_pprog = p; pu_vp = glGetUniformLocation(p, "uVP"); pu_m = glGetUniformLocation(p, "uM"); pu_rect = glGetUniformLocation(p, "uRect"); pu_y = glGetUniformLocation(p, "uY");
    pu_fx = glGetUniformLocation(p, "uFx");
    pu_texY = glGetUniformLocation(p, "uTY"); pu_texUV = glGetUniformLocation(p, "uTUV");
    glGenVertexArrays(1, &s_pvao);
    return true;
}
static void upload() {   // GL thread, once a frame: the newest decoded picture into the two textures (reused, never reallocated for the same size)
    if (!s_pOn || !pgl_init()) return;
    std::lock_guard<std::mutex> lk(s_pmx);
    if (!s_pnew || s_pw <= 0) return;
    GLint prevTex, prevAlign, prevPbo, prevAct;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevAct); glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevAlign); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &prevPbo);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    auto mk = [&](GLuint& t, GLenum fmt, int w, int h) {
        glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexStorage2D(GL_TEXTURE_2D, 1, fmt, w, h);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    };
    if (s_ptexW != s_pw || s_ptexH != s_ph) {
        if (s_ptexY) { glDeleteTextures(1, &s_ptexY); glDeleteTextures(1, &s_ptexUV); }
        mk(s_ptexY, GL_R8, s_pw, s_ph); mk(s_ptexUV, GL_RG8, s_pw / 2, s_ph / 2); s_ptexW = s_pw; s_ptexH = s_ph;
    }
    glBindTexture(GL_TEXTURE_2D, s_ptexY); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s_pw, s_ph, GL_RED, GL_UNSIGNED_BYTE, s_py.data());
    glBindTexture(GL_TEXTURE_2D, s_ptexUV); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s_pw / 2, s_ph / 2, GL_RG, GL_UNSIGNED_BYTE, s_puv.data());
    s_pnew = false;
    if (!s_pFrame) { s_pShowT = now_s(); s_pFrame = true; LOG("MPVR_CHAPVIDEO_DEV256: VIDEO PLAYING %s (%dx%d)", s_pPath.c_str(), s_pw, s_ph); }
    glPixelStorei(GL_UNPACK_ALIGNMENT, prevAlign); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, prevPbo); glBindTexture(GL_TEXTURE_2D, prevTex); glActiveTexture(prevAct);
}
// The picture as a quad on the page plane y (model space of the book): rect = x0, x1, z0 (top), z1.
static void draw_picture(const float* vp, const float* m, const float rect[4], float y) {
    if (!play_has_picture() || !pgl_init()) return;
    GLint prevProg, prevVao, prevTex0, prevTex1, prevAct; glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao); glGetIntegerv(GL_ACTIVE_TEXTURE, &prevAct);
    glUseProgram(s_pprog); glBindVertexArray(s_pvao);
    glUniformMatrix4fv(pu_vp, 1, GL_FALSE, vp); glUniformMatrix4fv(pu_m, 1, GL_FALSE, m); glUniform4fv(pu_rect, 1, rect); glUniform1f(pu_y, y);
    glActiveTexture(GL_TEXTURE1); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex1); glBindSampler(1, 0); glBindTexture(GL_TEXTURE_2D, s_ptexUV);
    glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex0); glBindSampler(0, 0); glBindTexture(GL_TEXTURE_2D, s_ptexY);
    {   // DEV300: the entrance: from black and white, a white flash at 0.1 s, a pull-out zoom (0.8 -> 1) in 0.6 s, colour by 0.9 s
        const float tt = (float)(now_s() - s_pShowT), fade = fminf(1.f, tt / 0.35f) * s_pFadeMul, flash = 0.6f * expf(-(tt - 0.1f) * (tt - 0.1f) / 0.002f);
        const float k = fminf(1.f, tt / 0.6f), zoom = 0.8f + 0.2f * (1.f - (1.f - k) * (1.f - k)), sat = fminf(1.f, fmaxf(0.f, (tt - 0.3f) / 0.6f));
        glUniform4f(pu_fx, fade, flash, zoom, sat);
    }
    glUniform1i(pu_texY, 0); glUniform1i(pu_texUV, 1);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, prevTex1); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, prevTex0); glActiveTexture(prevAct);
    glBindVertexArray(prevVao); glUseProgram(prevProg);
}
}  // namespace chapvid

bool chapvid_has(int chapter, int idx) { return chapter >= 0 && chapter < (int)kMissionCount && chapvid::file_ok(chapvid::file_for(kMissions[chapter].id, idx)) && !chapvid::file_ok_any929(chapvid::partial_mark929(chapvid::file_for(kMissions[chapter].id, idx))); }   /* DEV929: a partial video is recorded over */
void chapvid_test_first_kill() { LOG("MPVR_PCTEST_DEV1048: test kill marked"); chapvid::first_kill(); }   // MPVR_PCTEST_DEV1048 (mp_pc_test.h)
void chapvid_cancel929(const char* why) {   /* DEV929: after its first kill an unfinished recording is kept up to the last kill */
    using namespace chapvid;
    if (s_active && s_encOn && s_killUs929 >= 0) {
        const bool fullThere = file_ok(s_final) && !file_ok_any929(partial_mark929(s_final));
        if (fullThere) { LOG("MPVR_REC_PARTIAL_DEV929: %s already has a full video: the unfinished one is not kept", s_final.c_str()); finish(false, why); return; }
        s_partial929 = true; finish(true, why); return;
    }
    finish(false, why);
}   // encounters.h: a recorded video is not recorded over
// gun.cpp (encounters.h): 0 START, 1 STOP (the firefight is won), 2 CANCEL (level change, death, new mission)
extern bool g_classic936;
void kclog_event(int kind, const char* id, int idx, bool video);   /* MPVR_KCLOG_DEV1055: gun.cpp killcam_log.h */
void chapvid_event(int kind, int chapter, int idx) {
    if (g_classic936) { if (chapvid::s_active) chapvid::finish(false, "classic mode"); static bool told; if (!told) { told = true; LOG("MPVR_CLASSIC_REC_DEV944: CLASSIC: no firefight recording"); } return; }   /* DEV944 */
    if (kind == 0) {
        if (chapter < 0 || chapter >= (int)kMissionCount) { LOG("MPVR_CHAPVIDEO_DEV256: VIDEO ERROR START for an unknown chapter %d", chapter); return; }
        chapvid::begin(kMissions[chapter].id, idx);
        kclog_event(0, kMissions[chapter].id, idx, chapvid::s_active);   /* MPVR_KCLOG_DEV1055 */
    } else if (kind == 3) { kclog_event(3, nullptr, idx, chapvid::s_active);   /* MPVR_KCLOG_DEV1055 */ if (chapvid::s_active && chapvid::s_encOn) { chapvid::s_killUs929 = (int64_t)((now_s() - chapvid::s_t0) * 1e6) - chapvid::s_baseUs; LOG("MPVR_REC_KILL_DEV929: marked kill at %.1f s of the video", chapvid::s_killUs929 / 1e6); } else chapvid::first_kill(); }   /* DEV929 */
    else if (kind == 4) { if (chapter >= 0 && chapter < (int)kMissionCount) kclog_event(4, kMissions[chapter].id, idx, chapvid::s_active);   /* MPVR_KCLOG_DEV1055 */   // DEV296: before the first kill the recording may change to another encounter of the chapter
        if (chapvid::s_active && !chapvid::s_encOn && chapter >= 0 && chapter < (int)kMissionCount) { chapvid::s_idx = idx; chapvid::s_final = chapvid::file_for(kMissions[chapter].id, idx); chapvid::s_tmp = chapvid::s_final + ".part"; LOG("MPVR_CHAPVIDEO_DEV296: the recording now belongs to encounter %d", idx); }
    }
    else if (kind == 1) { kclog_event(1, nullptr, idx, chapvid::s_active); /* MPVR_KCLOG_DEV1055 */ if (chapvid::s_active && chapvid::s_stopAt < 0.0) chapvid::s_stopAt = now_s() + chapvid::kTail; }   // the tail keeps the last kill in the picture
    else { kclog_event(2, nullptr, idx, false);   /* MPVR_KCLOG_DEV1055 */ chapvid_cancel929("cancelled: level change, death or exit"); }
}
