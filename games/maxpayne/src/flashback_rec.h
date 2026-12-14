// MPVR_FLASHBACK_REC_DEV57: DEV recording of story scenes as stereo side-by-side video, for the painkiller flashback.
// VR menu > REC CUTSCENES 3D (DEV), saved (key reccutscenes3d), off by default. While it is on, every story scene / engine camera path the player sees in VR
// is written to <root>/flashback/rec_<time>_sbs.mp4: left eye | right eye, 960x1024 each, 30 fps, H.264 (Android hardware encoder),
// plus rec_<time>_cues.txt with the game's dialogue cues (seconds from the start). No sound is recorded (the engine's mixer is not
// reachable). Files stay on the Quest only; nothing goes into the APK.
// GL thread: each eye is scaled into one half of a capture texture (blit), the frame is read back through two pixel buffers (one frame
// late, no stall) and copied into a queue. Encoder thread: RGBA -> NV12, MediaCodec, MediaMuxer. A full queue drops the frame.
#pragma once
#include <GLES3/gl3.h>
#ifndef MPVR_KILLCAM_DIR
#define MPVR_KILLCAM_DIR
static std::string mpvr_killcam_dir() { std::string r = g_root; const size_t k = r.find("/files/"); return (k != std::string::npos ? r.substr(0, k) : r) + "/killcam"; }   // DEV556
#endif
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <deque>
#include <fcntl.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaFormat.h>
#include <media/NdkMediaMuxer.h>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>

float g_recCutscenes = 0.f;   // VR menu toggle, saved; MPVR_RELEASE_0900: off by default (developer row)

namespace flashback_rec {
static const int kW = 1920, kH = 1024, kEyeW = 960;
static const double kFrameDt = 1.0 / 30.0;
struct Frame { std::vector<uint8_t> rgba; int64_t us; };

// ---- encoder thread ----------------------------------------------------------------------------------------------
static std::mutex s_mx;
static std::condition_variable s_cv;
static std::deque<Frame> s_queue;
static std::vector<std::vector<uint8_t>> s_free;   // recycled frame buffers
static bool s_stop, s_threadOn;
static std::thread s_thread;
static std::atomic<int> s_written{0}, s_dropped{0};
static FILE* s_cues;
static double s_t0;
static std::string s_name;

static void rgba_to_nv12(const uint8_t* src, uint8_t* y, uint8_t* uv, int stride, int slice) {
    // GL rows are bottom-up: flip while converting. BT.601 limited range.
    for (int j = 0; j < kH; j++) {
        const uint8_t* s = src + (size_t)(kH - 1 - j) * kW * 4;
        uint8_t* d = y + (size_t)j * stride;
        for (int i = 0; i < kW; i++, s += 4) d[i] = (uint8_t)((66 * s[0] + 129 * s[1] + 25 * s[2] + 128) / 256 + 16);
    }
    uint8_t* uvp = uv;
    for (int j = 0; j < kH / 2; j++) {
        const uint8_t* s = src + (size_t)(kH - 1 - 2 * j) * kW * 4;
        uint8_t* d = uvp + (size_t)j * stride;
        for (int i = 0; i < kW / 2; i++, s += 8) {
            d[2 * i] = (uint8_t)((-38 * s[0] - 74 * s[1] + 112 * s[2] + 128) / 256 + 128);
            d[2 * i + 1] = (uint8_t)((112 * s[0] - 94 * s[1] - 18 * s[2] + 128) / 256 + 128);
        }
    }
    (void)slice;
}
static void encoder_main(std::string path) {
    int fd = open(path.c_str(), O_CREAT | O_TRUNC | O_RDWR, 0664);
    AMediaMuxer* mux = fd >= 0 ? AMediaMuxer_new(fd, AMEDIAMUXER_OUTPUT_FORMAT_MPEG_4) : nullptr;
    AMediaCodec* codec = AMediaCodec_createEncoderByType("video/avc");
    AMediaFormat* fmt = AMediaFormat_new();
    AMediaFormat_setString(fmt, AMEDIAFORMAT_KEY_MIME, "video/avc");
    AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_WIDTH, kW); AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_HEIGHT, kH);
    AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_COLOR_FORMAT, 21);   // COLOR_FormatYUV420SemiPlanar (NV12)
    AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_BIT_RATE, 16000000);
    AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_FRAME_RATE, 30); AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_I_FRAME_INTERVAL, 1);
    bool ok = mux && codec && AMediaCodec_configure(codec, fmt, nullptr, nullptr, AMEDIACODEC_CONFIGURE_FLAG_ENCODE) == AMEDIA_OK &&
              AMediaCodec_start(codec) == AMEDIA_OK;
    AMediaFormat_delete(fmt);
    int stride = kW, slice = kH;
    if (ok) {
        if (AMediaFormat* in = AMediaCodec_getInputFormat(codec)) {
            int32_t v;
            if (AMediaFormat_getInt32(in, "stride", &v) && v >= kW) stride = v;
            if (AMediaFormat_getInt32(in, "slice-height", &v) && v >= kH) slice = v;
            AMediaFormat_delete(in);
        }
    }
    LOG("MPVR_FLASHBACK_REC_DEV57: encoder %s for %s (%dx%d, stride %d, slice %d)", ok ? "started" : "FAILED", path.c_str(), kW, kH, stride, slice);
    ssize_t track = -1;
    bool muxing = false, eosSent = false, done = !ok;
    auto drain = [&](bool untilEos) {
        for (;;) {
            AMediaCodecBufferInfo info;
            const ssize_t o = AMediaCodec_dequeueOutputBuffer(codec, &info, untilEos ? 10000 : 0);
            if (o == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
                AMediaFormat* f = AMediaCodec_getOutputFormat(codec);
                track = AMediaMuxer_addTrack(mux, f); AMediaFormat_delete(f);
                muxing = track >= 0 && AMediaMuxer_start(mux) == AMEDIA_OK;
                continue;
            }
            if (o < 0) { if (untilEos && o == AMEDIACODEC_INFO_TRY_AGAIN_LATER) continue; return; }
            size_t cap = 0; uint8_t* buf = AMediaCodec_getOutputBuffer(codec, (size_t)o, &cap);
            if (buf && muxing && info.size > 0 && !(info.flags & AMEDIACODEC_BUFFER_FLAG_CODEC_CONFIG))
                AMediaMuxer_writeSampleData(mux, (size_t)track, buf, &info);
            AMediaCodec_releaseOutputBuffer(codec, (size_t)o, false);
            if (info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) { done = true; return; }
        }
    };
    for (;;) {
        Frame f;
        {
            std::unique_lock<std::mutex> lk(s_mx);
            s_cv.wait(lk, [] { return s_stop || !s_queue.empty(); });
            if (s_queue.empty() && s_stop) break;
            f = std::move(s_queue.front()); s_queue.pop_front();
        }
        if (ok) {
            const ssize_t i = AMediaCodec_dequeueInputBuffer(codec, 20000);
            if (i >= 0) {
                size_t cap = 0; uint8_t* in = AMediaCodec_getInputBuffer(codec, (size_t)i, &cap);
                const size_t need = (size_t)stride * slice + (size_t)stride * kH / 2;
                if (in && cap >= need) {
                    rgba_to_nv12(f.rgba.data(), in, in + (size_t)stride * slice, stride, slice);
                    AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, need, (uint64_t)f.us, 0);
                    s_written++;
                } else { AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, 0, (uint64_t)f.us, 0); s_dropped++; }
            } else s_dropped++;
            drain(false);
        }
        std::lock_guard<std::mutex> lk(s_mx);
        s_free.push_back(std::move(f.rgba));
    }
    if (ok) {
        const ssize_t i = AMediaCodec_dequeueInputBuffer(codec, 100000);
        if (i >= 0) { AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, 0, 0, AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM); eosSent = true; }
        for (int n = 0; eosSent && !done && n < 300; n++) drain(true);
        AMediaCodec_stop(codec);
    }
    if (codec) AMediaCodec_delete(codec);
    if (mux) { if (muxing) AMediaMuxer_stop(mux); AMediaMuxer_delete(mux); }
    if (fd >= 0) close(fd);
    LOG("MPVR_FLASHBACK_REC_DEV57: %s finished: %d frames written, %d dropped", path.c_str(), s_written.load(), s_dropped.load());
}

// ---- GL side -----------------------------------------------------------------------------------------------------
static GLuint s_fbo, s_tex, s_pbo[2];
static bool s_pboFull[2];
static int64_t s_pboUs[2];
static int s_pbi;
static bool s_active, s_takeFrame, s_failed;
static double s_lastShot;

// MPVR_FLASHBACK_REC_DEV62: the eye image is drawn (not blitted) into a plain RGBA8 target through a sampler that skips sRGB decoding,
// so the stored bytes of the eye image are copied unchanged. (DEV 0.59 blit recordings came out black / flat grey.)
static GLuint s_copyProg, s_copyVao, s_sampler;
static GLint u_copyTex;
static bool gl_ready() {
    if (s_fbo || s_failed) return s_fbo != 0;
    GLint prevFb, prevTex, prevPbo;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFb); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &prevPbo);
    glGenTextures(1, &s_tex); glBindTexture(GL_TEXTURE_2D, s_tex);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, kW, kH);
    glGenFramebuffers(1, &s_fbo); glBindFramebuffer(GL_FRAMEBUFFER, s_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_tex, 0);
    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glGenBuffers(2, s_pbo);
    for (int i = 0; i < 2; i++) { glBindBuffer(GL_PIXEL_PACK_BUFFER, s_pbo[i]); glBufferData(GL_PIXEL_PACK_BUFFER, (GLsizeiptr)kW * kH * 4, nullptr, GL_STREAM_READ); }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, prevPbo); glBindTexture(GL_TEXTURE_2D, prevTex); glBindFramebuffer(GL_FRAMEBUFFER, prevFb);
    const char* vs = "#version 300 es\nout vec2 vT; void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0); vT=a*0.5+0.5; gl_Position=vec4(a,0.0,1.0); }";
    const char* fs = "#version 300 es\nprecision mediump float; in vec2 vT; uniform sampler2D uT; out vec4 o; void main(){ o=vec4(texture(uT,vT).rgb,1.0); }";
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
    s_copyProg = glCreateProgram(); glAttachShader(s_copyProg, v); glAttachShader(s_copyProg, f); glLinkProgram(s_copyProg); glDeleteShader(v); glDeleteShader(f);
    GLint linked = 0; glGetProgramiv(s_copyProg, GL_LINK_STATUS, &linked);
    u_copyTex = glGetUniformLocation(s_copyProg, "uT");
    glGenVertexArrays(1, &s_copyVao);
    glGenSamplers(1, &s_sampler);
    glSamplerParameteri(s_sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glSamplerParameteri(s_sampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glSamplerParameteri(s_sampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glSamplerParameteri(s_sampler, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(s_sampler, 0x8A48 /* TEXTURE_SRGB_DECODE_EXT */, 0x8A4A /* SKIP_DECODE_EXT */);
    while (glGetError() != GL_NO_ERROR) {}   // (the decode parameter is an extension)
    if (!complete || !linked) { s_failed = true; LOG("MPVR_FLASHBACK_REC_DEV62: capture target %s, shader %s: recording disabled", complete ? "ok" : "INCOMPLETE", linked ? "ok" : "FAILED"); return false; }
    return true;
}
static void start() {
    mkdir(mpvr_killcam_dir().c_str(), 0775);   // DEV556
    char stamp[32]; time_t now = time(nullptr); strftime(stamp, sizeof stamp, "%Y%m%d_%H%M%S", localtime(&now));
    s_name = mpvr_killcam_dir() + "/rec_" + stamp;   // DEV556
    s_cues = fopen((s_name + "_cues.txt").c_str(), "w");
    s_t0 = now_s(); s_lastShot = -1.0; s_pboFull[0] = s_pboFull[1] = false;
    s_written = 0; s_dropped = 0;
    { std::lock_guard<std::mutex> lk(s_mx); s_stop = false; s_queue.clear(); }
    s_thread = std::thread(encoder_main, s_name + "_sbs.mp4"); s_threadOn = true;
    s_active = true;
    LOG("MPVR_FLASHBACK_REC_DEV57: RECORDING START %s_sbs.mp4", s_name.c_str());
}
static void stop() {
    s_active = false;
    { std::lock_guard<std::mutex> lk(s_mx); s_stop = true; }
    s_cv.notify_all();
    if (s_threadOn) { s_thread.join(); s_threadOn = false; }   // finishing the file takes well under a second
    if (s_cues) { fclose(s_cues); s_cues = nullptr; }
    LOG("MPVR_FLASHBACK_REC_DEV57: RECORDING STOP (%.1f s)", now_s() - s_t0);
}
// Once per game frame: record while `want` (toggle on and a story scene / camera path in VR).
static void update(bool want) {
    static double offSince = -1.0;
    static bool logged;   // MPVR_FLASHBACK_REC_DEV58: the switch as the first game frame sees it
    if (!logged) { logged = true; LOG("MPVR_FLASHBACK_REC_DEV58: REC CUTSCENES 3D is %s at the first game frame", g_recCutscenes > 0.5f ? "ON" : "OFF"); }
    if (want) { offSince = -1.0; if (!s_active && !s_failed) start(); return; }
    if (!s_active) return;
    if (offSince < 0.0) offSince = now_s();
    if (now_s() - offSince > 0.5) stop();   // short gaps (a cut, a camera switch) stay in one file
}
static void push(int pb) {   // the read-back of an earlier frame is complete: map it and queue it
    glBindBuffer(GL_PIXEL_PACK_BUFFER, s_pbo[pb]);
    const void* p = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, (GLsizeiptr)kW * kH * 4, GL_MAP_READ_BIT);
    if (p) {
        static int checks;
        if (checks < 3) {   // MPVR_FLASHBACK_REC_DEV62: is there a picture? (mean / min / max over a grid of pixels)
            checks++;
            const uint8_t* px = (const uint8_t*)p; double sum = 0; int lo = 255, hi = 0, n = 0;
            for (int y = 16; y < kH; y += 64) for (int x = 16; x < kW; x += 64) { const uint8_t* q = px + ((size_t)y * kW + x) * 4; const int v = (q[0] + q[1] + q[2]) / 3; sum += v; lo = v < lo ? v : lo; hi = v > hi ? v : hi; n++; }
            LOG("MPVR_FLASHBACK_REC_DEV62: captured frame brightness mean %.1f min %d max %d (%d samples)", sum / n, lo, hi, n);
        }
        std::vector<uint8_t> buf;
        bool room;
        {
            std::lock_guard<std::mutex> lk(s_mx);
            room = s_queue.size() < 4;
            if (!room) s_dropped++;
            else if (!s_free.empty()) { buf = std::move(s_free.back()); s_free.pop_back(); }
        }
        if (room) {
            buf.resize((size_t)kW * kH * 4); memcpy(buf.data(), p, buf.size());
            { std::lock_guard<std::mutex> lk(s_mx); s_queue.push_back({std::move(buf), s_pboUs[pb]}); }
            s_cv.notify_one();
        }
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
    }
    s_pboFull[pb] = false;
}
// After an eye is drawn, before its image goes to the headset: srcTex is that eye's image (the swapchain texture).
static void capture_eye(int e, GLuint srcTex) {
    if (!s_active || !srcTex || !gl_ready()) return;
    const double t = now_s();
    if (e == 0) s_takeFrame = s_lastShot < 0.0 || t - s_lastShot >= kFrameDt;
    if (!s_takeFrame) return;
    GLint prevRead, prevDraw, prevPbo, prevProg, prevVao, prevActive, prevTex, prevSampler, vp[4];
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevRead); glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prevDraw); glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &prevPbo);
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao); glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActive); glGetIntegerv(GL_VIEWPORT, vp);
    GLboolean mask[4]; glGetBooleanv(GL_COLOR_WRITEMASK, mask);
    const GLboolean srgb = glIsEnabled(0x8DB9), scissor = glIsEnabled(GL_SCISSOR_TEST), depth = glIsEnabled(GL_DEPTH_TEST), blend = glIsEnabled(GL_BLEND), cull = glIsEnabled(GL_CULL_FACE), stencil = glIsEnabled(GL_STENCIL_TEST);
    glDisable(0x8DB9); glDisable(GL_SCISSOR_TEST); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_SAMPLER_BINDING, &prevSampler);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s_fbo);
    glViewport(e * kEyeW, 0, kEyeW, kH);
    glUseProgram(s_copyProg); glBindVertexArray(s_copyVao);
    glBindTexture(GL_TEXTURE_2D, srcTex); glBindSampler(0, s_sampler); glUniform1i(u_copyTex, 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    static int errs;
    if (errs < 3) { const GLenum err = glGetError(); if (err != GL_NO_ERROR) { errs++; LOG("MPVR_FLASHBACK_REC_DEV62: GL error 0x%x while copying eye %d", err, e); } }
    if (e == 1) {
        if (s_pboFull[s_pbi]) push(s_pbi);   // the frame read into this buffer two frames ago
        glBindFramebuffer(GL_READ_FRAMEBUFFER, s_fbo);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, s_pbo[s_pbi]);
        glReadPixels(0, 0, kW, kH, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        s_pboFull[s_pbi] = true; s_pboUs[s_pbi] = (int64_t)((t - s_t0) * 1e6);
        s_pbi ^= 1;
        s_lastShot = t;
    }
    glBindSampler(0, prevSampler); glBindTexture(GL_TEXTURE_2D, prevTex); glActiveTexture(prevActive);
    glBindVertexArray(prevVao); glUseProgram(prevProg);
    glViewport(vp[0], vp[1], vp[2], vp[3]); glColorMask(mask[0], mask[1], mask[2], mask[3]);
    if (srgb) glEnable(0x8DB9);
    if (scissor) glEnable(GL_SCISSOR_TEST);
    if (depth) glEnable(GL_DEPTH_TEST);
    if (blend) glEnable(GL_BLEND);
    if (cull) glEnable(GL_CULL_FACE);
    if (stencil) glEnable(GL_STENCIL_TEST);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, prevPbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, prevRead); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, prevDraw);
}
static void cue(const char* key) {
    if (s_active && s_cues) { fprintf(s_cues, "%.3f %s\n", now_s() - s_t0, key); fflush(s_cues); }
}
}
void mpvr_flashback_cue(const char* key) { flashback_rec::cue(key); }   // subtitles.cpp: the game's dialogue cues
