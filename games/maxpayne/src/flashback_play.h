// MPVR_FLASHBACK_PLAY_DEV60: the painkiller flashback. Taking a prop plays its recorded story scene (side-by-side stereo MP4 made with
// REC CUTSCENES 3D) around the player: the house goes dark and each eye sees its own half of the video on a large panel fixed in the
// room, placed for that eye's position when the scene started (so the recorded depth is reproduced and the head stays free).
// Files on the Quest only: <root>/flashback/scene_painkillers_sbs.mp4, scene_whiskey_sbs.mp4, scene_glass_sbs.mp4.
// Decoding: MediaExtractor + MediaCodec (byte-buffer output, NV12 or I420 read with the codec's stride) on a worker thread, paced by the video's own timestamps; the GL thread
// uploads the newest frame as two small textures (Y and UV) and converts in the shader. No sound yet (the recordings have none).
// While a flashback runs, the menu's own input (pointer, A/B, walking) is held so nothing in the menu can be chosen unseen.
#pragma once
#include <GLES3/gl3.h>
#include <atomic>
#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaExtractor.h>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>
#include <android/asset_manager.h>   // MPVR_FLASHBACK_APK_0900

extern bool g_flashbackOn;   // game.cpp: holds the menu's input while a flashback runs
float trigger_value(int axis);   // controls.cpp (MPVR_FLASHBACK_SKIP_0910)

namespace flashback_play {
static const float kDist = 3.0f, kTanX = 1.10f, kTanY = 1.15f;   // panel distance and the recorded eye's half field of view
static const double kFade = 0.6;
static std::thread s_thread;
static std::atomic<bool> s_stopReq{false}, s_ended{false};
static std::mutex s_mx;
static std::vector<uint8_t> s_y, s_uv;   // newest decoded frame (NV12 planes, tightly packed)
static int s_w, s_h;
static bool s_new;
static bool s_on, s_threadOn;
static double s_start, s_endAt;
static float s_eyePos[2][3], s_fwd[3], s_right[3];
static GLuint s_texY, s_texUV, s_prog, s_progBlack, s_vao;
static GLint u_ev, u_center, u_right, u_up, u_eye, u_alpha, u_texY, u_texUV, u_blackAlpha;
static int s_texW, s_texH;
static bool s_failed;

static void decode_main(std::string path, int fd, off64_t start, off64_t length) {   // fd: the asset's (or the file's) descriptor, owned here
    struct stat st{};
    AMediaExtractor* ex = AMediaExtractor_new();
    AMediaCodec* codec = nullptr;
    if (fd >= 0 && length <= 0 && fstat(fd, &st) == 0) length = st.st_size;
    bool ok = fd >= 0 && length > 0 && AMediaExtractor_setDataSourceFd(ex, fd, start, length) == AMEDIA_OK;
    int w = 0, h = 0;
    if (ok) {
        ok = false;
        for (size_t t = 0; t < AMediaExtractor_getTrackCount(ex); t++) {
            AMediaFormat* f = AMediaExtractor_getTrackFormat(ex, t);
            const char* mime = nullptr;
            if (AMediaFormat_getString(f, AMEDIAFORMAT_KEY_MIME, &mime) && mime && !strncmp(mime, "video/", 6)) {
                int32_t fw = 0, fh = 0; AMediaFormat_getInt32(f, AMEDIAFORMAT_KEY_WIDTH, &fw); AMediaFormat_getInt32(f, AMEDIAFORMAT_KEY_HEIGHT, &fh);
                w = fw; h = fh;
                AMediaExtractor_selectTrack(ex, t);
                // MPVR_FLASHBACK_PLAY_DEV61: no surface. An image reader got a vendor-only (UBWC) format on Quest 3 and no frame was readable.
                if (w > 0 && h > 0) {
                    codec = AMediaCodec_createDecoderByType(mime);
                    ok = codec && AMediaCodec_configure(codec, f, nullptr, nullptr, 0) == AMEDIA_OK && AMediaCodec_start(codec) == AMEDIA_OK;
                }
                AMediaFormat_delete(f);
                break;
            }
            AMediaFormat_delete(f);
        }
    }
    LOG("MPVR_FLASHBACK_PLAY_DEV60: %s %s (%dx%d)", ok ? "playing" : "CANNOT PLAY", path.c_str(), w, h);
    const double t0 = now_s();
    bool inputDone = false;
    int frames = 0;
    int32_t stride = w, slice = h, colorFormat = 21;   // updated from the codec's output format
    auto read_format = [&]() {
        AMediaFormat* of = AMediaCodec_getOutputFormat(codec);
        int32_t v;
        if (AMediaFormat_getInt32(of, "stride", &v) && v >= w) stride = v;
        if (AMediaFormat_getInt32(of, "slice-height", &v) && v >= h) slice = v;
        if (AMediaFormat_getInt32(of, AMEDIAFORMAT_KEY_COLOR_FORMAT, &v)) colorFormat = v;
        AMediaFormat_delete(of);
        LOG("MPVR_FLASHBACK_PLAY_DEV61: decoder output colour format 0x%x, stride %d, slice height %d", colorFormat, stride, slice);
    };
    while (ok && !s_stopReq) {
        if (!inputDone) {
            const ssize_t i = AMediaCodec_dequeueInputBuffer(codec, 2000);
            if (i >= 0) {
                size_t cap = 0; uint8_t* buf = AMediaCodec_getInputBuffer(codec, (size_t)i, &cap);
                const ssize_t n = buf ? AMediaExtractor_readSampleData(ex, buf, cap) : -1;
                if (n < 0) { AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, 0, 0, AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM); inputDone = true; }
                else { AMediaCodec_queueInputBuffer(codec, (size_t)i, 0, (size_t)n, (uint64_t)AMediaExtractor_getSampleTime(ex), 0); AMediaExtractor_advance(ex); }
            }
        }
        AMediaCodecBufferInfo info;
        const ssize_t o = AMediaCodec_dequeueOutputBuffer(codec, &info, 5000);
        if (o == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) { read_format(); continue; }
        if (o < 0) continue;
        if (info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) { AMediaCodec_releaseOutputBuffer(codec, (size_t)o, false); break; }
        const double due = t0 + info.presentationTimeUs * 1e-6;   // the recording's own timing
        while (!s_stopReq && now_s() < due) usleep(2000);
        size_t cap = 0; const uint8_t* buf = AMediaCodec_getOutputBuffer(codec, (size_t)o, &cap);
        const size_t ySize = (size_t)stride * slice;
        if (buf && info.size > 0 && cap >= (size_t)info.offset + ySize + (size_t)stride * (h / 2)) {
            const uint8_t* py = buf + info.offset;
            const uint8_t* pc = py + ySize;
            const bool planar = colorFormat == 19;   // I420: U plane, then V plane (half stride); everything else here is NV12
            std::lock_guard<std::mutex> lk(s_mx);
            s_w = w; s_h = h;
            s_y.resize((size_t)w * h); s_uv.resize((size_t)w * h / 2);
            for (int j = 0; j < h; j++) memcpy(&s_y[(size_t)j * w], py + (size_t)j * stride, w);
            for (int j = 0; j < h / 2; j++) {
                uint8_t* d = &s_uv[(size_t)j * w];
                if (!planar) memcpy(d, pc + (size_t)j * stride, w);
                else {
                    const uint8_t* su = pc + (size_t)j * (stride / 2);
                    const uint8_t* sv = pc + (size_t)(stride / 2) * (slice / 2) + (size_t)j * (stride / 2);
                    for (int i = 0; i < w / 2; i++) { d[2 * i] = su[i]; d[2 * i + 1] = sv[i]; }
                }
            }
            s_new = true; frames++;
        } else if (frames == 0) {
            static int warned; if (warned++ < 3) LOG("MPVR_FLASHBACK_PLAY_DEV61: output buffer too small (%zu for stride %d, slice %d)", cap, stride, slice);
        }
        AMediaCodec_releaseOutputBuffer(codec, (size_t)o, false);
    }
    if (codec) { AMediaCodec_stop(codec); AMediaCodec_delete(codec); }
    AMediaExtractor_delete(ex);
    if (fd >= 0) close(fd);
    LOG("MPVR_FLASHBACK_PLAY_DEV60: %s ended after %d frames (%.1f s)", path.c_str(), frames, now_s() - t0);
    s_ended = true;
}
static bool file_exists(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 && st.st_size > 0; }
// Start the scene of prop p (0 painkillers, 1 whiskey, 2 glass) for the head pose now. False when no file.
static bool start(int p, const HostStereoFrame& sf) {
    static const char* const names[4] = {"painkillers", "whiskey", "glass", "photo"};
    if (s_on || p < 0 || p > 3) return false;
    const std::string assetName = std::string("flashback/scene_") + names[p] + "_sbs.mp4";
    std::string path = "apk:" + assetName;
    int fd = -1; off64_t fdStart = 0, fdLength = 0;
    if (g_app && g_app->activity && g_app->activity->assetManager)
        if (AAsset* a = AAssetManager_open(g_app->activity->assetManager, assetName.c_str(), AASSET_MODE_RANDOM)) {
            fd = AAsset_openFileDescriptor64(a, &fdStart, &fdLength);   // stored (uncompressed) entry: a plain file range of the APK
            AAsset_close(a);
        }
    if (fd < 0) {   // not in the APK: the data folder (DEV builds, own recordings)
        path = std::string(g_root) + "/flashback/scene_" + names[p] + "_sbs.mp4";
        if (file_exists(path)) { fd = open(path.c_str(), O_RDONLY); fdStart = 0; fdLength = 0; }
    }
    if (fd < 0) { LOG("MPVR_FLASHBACK_APK_0900: no scene for %s (not in the APK, %s missing)", names[p], path.c_str()); return false; }
    LOG("MPVR_FLASHBACK_APK_0900: scene for %s from %s (offset %lld, %lld bytes)", names[p], path.c_str(), (long long)fdStart, (long long)fdLength);
    for (int e = 0; e < 2; e++) memcpy(s_eyePos[e], sf.eye[e].pos, 12);
    const float* q = sf.eye[0].quat;   // the head's levelled forward and right at the start
    float fx = -(2 * (q[0] * q[2] + q[1] * q[3])), fz = -(1 - 2 * (q[0] * q[0] + q[1] * q[1]));
    const float l = sqrtf(fx * fx + fz * fz); if (l < 1e-4f) { fx = 0; fz = -1; } else { fx /= l; fz /= l; }
    s_fwd[0] = fx; s_fwd[1] = 0; s_fwd[2] = fz; s_right[0] = -fz; s_right[1] = 0; s_right[2] = fx;
    if (s_threadOn) { s_thread.join(); s_threadOn = false; }
    { std::lock_guard<std::mutex> lk(s_mx); s_new = false; s_y.clear(); s_uv.clear(); }
    s_stopReq = false; s_ended = false;
    s_thread = std::thread(decode_main, path, fd, fdStart, fdLength); s_threadOn = true;
    s_on = true; g_flashbackOn = true; s_start = now_s(); s_endAt = -1.0;
    LOG("MPVR_FLASHBACK_PLAY_DEV60: FLASHBACK START %s", names[p]);
    return true;
}
static float alpha_now(double t) {
    float a = (float)fmin(1.0, (t - s_start) / kFade);
    if (s_endAt > 0.0) a = fminf(a, (float)fmax(0.0, 1.0 - (t - s_endAt) / kFade));
    return a;
}
// Once per frame: notices the end of the video and finishes the fade-out.
static void update() {
    if (!s_on) return;
    const double t = now_s();
    {   // MPVR_FLASHBACK_SKIP_0910: a new trigger pull (either hand) ends it with its fade-out
        static bool prev = true;
        const bool pull = trigger_value(4) > 0.6f || trigger_value(5) > 0.6f;
        if (pull && !prev && t - s_start > 0.5 && s_endAt < 0.0) { s_endAt = t; LOG("MPVR_FLASHBACK_SKIP_0910: skipped with the trigger"); }
        prev = pull;
    }
    if (s_ended && s_endAt < 0.0) s_endAt = t;
    if (s_endAt > 0.0 && t - s_endAt > kFade) {
        s_stopReq = true;
        if (s_threadOn) { s_thread.join(); s_threadOn = false; }
        s_on = false; g_flashbackOn = false;
        LOG("MPVR_FLASHBACK_PLAY_DEV60: FLASHBACK END, back in Max's house");
    }
}
static bool gl_init() {
    if (s_prog || s_failed) return s_prog != 0;
    auto prog = [](const char* vs, const char* fs) {
        GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(v, 1, &vs, nullptr); glCompileShader(v); glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
        GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f);
        GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { glDeleteProgram(p); p = 0; } return p;
    };
    s_prog = prog(R"(#version 300 es
uniform mat4 uEV; uniform vec3 uC,uR,uU; uniform float uEye; out vec2 vT;
void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0);
  vT=vec2(uEye*0.5+(a.x*0.5+0.5)*0.5, 0.5-a.y*0.5); gl_Position=uEV*vec4(uC+uR*a.x+uU*a.y,1.0); })",
        R"(#version 300 es
precision mediump float; in vec2 vT; uniform sampler2D uY,uUV; uniform float uAlpha; out vec4 o;
void main(){ float y=1.164*(texture(uY,vT).r-0.0625); vec2 c=texture(uUV,vT).rg-0.5;
  vec3 rgb=clamp(vec3(y+1.596*c.y, y-0.392*c.x-0.813*c.y, y+2.017*c.x),0.0,1.0); o=vec4(rgb*uAlpha,1.0); })");
    s_progBlack = prog(R"(#version 300 es
void main(){ vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0); gl_Position=vec4(a,0.0,1.0); })",
        R"(#version 300 es
precision mediump float; uniform float uA; out vec4 o; void main(){ o=vec4(0.0,0.0,0.0,uA); })");
    if (!s_prog || !s_progBlack) { s_failed = true; LOG("MPVR_FLASHBACK_PLAY_DEV60: shader failed, flashback disabled"); return false; }
    u_ev = glGetUniformLocation(s_prog, "uEV"); u_center = glGetUniformLocation(s_prog, "uC"); u_right = glGetUniformLocation(s_prog, "uR");
    u_up = glGetUniformLocation(s_prog, "uU"); u_eye = glGetUniformLocation(s_prog, "uEye"); u_alpha = glGetUniformLocation(s_prog, "uAlpha");
    u_texY = glGetUniformLocation(s_prog, "uY"); u_texUV = glGetUniformLocation(s_prog, "uUV"); u_blackAlpha = glGetUniformLocation(s_progBlack, "uA");
    glGenVertexArrays(1, &s_vao);
    return true;
}
static void upload() {
    std::lock_guard<std::mutex> lk(s_mx);
    if (!s_new || s_w <= 0) return;
    GLint prevTex, prevAlign, prevPbo;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex); glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevAlign); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &prevPbo);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (s_texW != s_w || s_texH != s_h) {
        if (s_texY) { glDeleteTextures(1, &s_texY); glDeleteTextures(1, &s_texUV); }
        glGenTextures(1, &s_texY); glBindTexture(GL_TEXTURE_2D, s_texY); glTexStorage2D(GL_TEXTURE_2D, 1, GL_R8, s_w, s_h);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenTextures(1, &s_texUV); glBindTexture(GL_TEXTURE_2D, s_texUV); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RG8, s_w / 2, s_h / 2);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        s_texW = s_w; s_texH = s_h;
    }
    glBindTexture(GL_TEXTURE_2D, s_texY); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s_w, s_h, GL_RED, GL_UNSIGNED_BYTE, s_y.data());
    glBindTexture(GL_TEXTURE_2D, s_texUV); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s_w / 2, s_h / 2, GL_RG, GL_UNSIGNED_BYTE, s_uv.data());
    s_new = false;
    glPixelStorei(GL_UNPACK_ALIGNMENT, prevAlign); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, prevPbo); glBindTexture(GL_TEXTURE_2D, prevTex);
}
// Per eye, after the house and the menu panel: dark room, then this eye's half of the scene on its panel.
static void draw(const HostStereoFrame& sf, int eye) {
    if (!s_on || !gl_init()) return;
    if (eye == 0) upload();
    const float a = alpha_now(now_s());
    GLint prevProg, prevVao, prevTex0, prevTex1, prevActive;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao); glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActive);
    const GLboolean depth = glIsEnabled(GL_DEPTH_TEST), blend = glIsEnabled(GL_BLEND), cull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDepthMask(GL_FALSE);
    glBindVertexArray(s_vao);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(s_progBlack); glUniform1f(u_blackAlpha, a); glDrawArrays(GL_TRIANGLES, 0, 6);
    if (s_texY) {
        glDisable(GL_BLEND);
        float c[3]; for (int k = 0; k < 3; k++) c[k] = s_eyePos[eye][k] + s_fwd[k] * kDist;
        float r[3], u[3] = {0.f, kDist * kTanY, 0.f}; for (int k = 0; k < 3; k++) r[k] = s_right[k] * kDist * kTanX;
        float ev[16]; cinemenu_scene::eye_matrix(sf.eye[eye], ev);
        glUseProgram(s_prog); glUniformMatrix4fv(u_ev, 1, GL_FALSE, ev);
        glUniform3fv(u_center, 1, c); glUniform3fv(u_right, 1, r); glUniform3fv(u_up, 1, u); glUniform1f(u_eye, (float)eye); glUniform1f(u_alpha, a);
        glActiveTexture(GL_TEXTURE1); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex1); glBindSampler(1, 0); glBindTexture(GL_TEXTURE_2D, s_texUV);
        glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex0); glBindSampler(0, 0); glBindTexture(GL_TEXTURE_2D, s_texY);
        glUniform1i(u_texY, 0); glUniform1i(u_texUV, 1);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, prevTex1); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, prevTex0);
    }
    glActiveTexture(prevActive);
    (depth ? glEnable : glDisable)(GL_DEPTH_TEST); (blend ? glEnable : glDisable)(GL_BLEND); (cull ? glEnable : glDisable)(GL_CULL_FACE); glDepthMask(GL_TRUE);
    glBindVertexArray(prevVao); glUseProgram(prevProg);
}
}
