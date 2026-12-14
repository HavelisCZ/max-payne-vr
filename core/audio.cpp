#include "identity.h"
#include "audio.h"

#include <aaudio/AAudio.h>
#include <android/log.h>
#include <atomic>
#include <dlfcn.h>
#include <mutex>
#include <string.h>
#include <thread>

#include "hook.h"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, WARVR_LOG_TAG, __VA_ARGS__)

// ALC_SOFT_loopback
static const int ALC_FORMAT_CHANNELS_SOFT = 0x1990;
static const int ALC_FORMAT_TYPE_SOFT = 0x1991;
static const int ALC_STEREO_SOFT = 0x1501;
static const int ALC_SHORT_SOFT = 0x1402;
static const int ALC_FREQUENCY = 0x1007;

static const int kRate = 48000;

typedef void* (*alcLoopbackOpenDeviceSOFT_t)(const char*);
typedef void (*alcRenderSamplesSOFT_t)(void* device, void* buffer, int samples);
typedef void* (*alcCreateContext_t)(void* device, const int* attrs);
typedef void (*alcDestroyContext_t)(void* ctx);
typedef int (*alcCloseDevice_t)(void* device);

static alcLoopbackOpenDeviceSOFT_t g_openLoopback;
static alcRenderSamplesSOFT_t g_render;
static alcCreateContext_t g_origCreateContext;
static alcDestroyContext_t g_origDestroyContext;
static alcCloseDevice_t g_origCloseDevice;

static std::atomic<void*> g_device{nullptr};
static std::atomic<bool> g_contextReady{false};
static AAudioStream* g_stream;
static bool g_paused;
static std::mutex g_streamLock;   // g_stream, g_paused: the game thread, the reopen thread
static std::mutex g_renderLock;   // the audio callback renders only while the game's device and context exist
static std::atomic<bool> g_reopening{false};

void music_game_mute_tick() __attribute__((weak));   // DEV245: the Discman silences the game's own music (holsters.cpp)
static aaudio_data_callback_result_t on_audio(AAudioStream*, void*, void* data, int32_t frames) {
    if (music_game_mute_tick) music_game_mute_tick();
    std::lock_guard<std::mutex> lk(g_renderLock);
    void* dev = g_device.load();
    if (dev && g_contextReady.load()) g_render(dev, data, frames);
    else memset(data, 0, (size_t)frames * 2 * sizeof(int16_t));
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static void start_stream_locked();

// The output route changed (headphones, Bluetooth, casting) and AAudio disconnected the stream. It cannot be reopened from inside its own
// callbacks, so a short-lived thread does it.
static void on_stream_error(AAudioStream*, void*, aaudio_result_t error) {
    LOG("audio: stream error %s", AAudio_convertResultToText(error));
    if (error != AAUDIO_ERROR_DISCONNECTED) return;
    if (g_reopening.exchange(true)) return;
    std::thread([] {
        {
            std::lock_guard<std::mutex> lk(g_streamLock);
            if (g_stream) { AAudioStream_close(g_stream); g_stream = nullptr; }
            start_stream_locked();
            if (g_stream && g_paused) AAudioStream_requestPause(g_stream);
        }
        g_reopening = false;
    }).detach();
}

static void start_stream() {
    std::lock_guard<std::mutex> lk(g_streamLock);
    start_stream_locked();
}

static void start_stream_locked() {
    if (g_stream) return;
    AAudioStreamBuilder* b = nullptr;
    if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) { LOG("audio: createStreamBuilder failed"); return; }
    AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setSampleRate(b, kRate);
    AAudioStreamBuilder_setChannelCount(b, 2);
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setDataCallback(b, on_audio, nullptr);
    AAudioStreamBuilder_setErrorCallback(b, on_stream_error, nullptr);
    aaudio_result_t r = AAudioStreamBuilder_openStream(b, &g_stream);
    AAudioStreamBuilder_delete(b);
    if (r != AAUDIO_OK) { LOG("audio: openStream failed: %s", AAudio_convertResultToText(r)); g_stream = nullptr; return; }
    // Keep ~2 bursts buffered: small enough for low latency, big enough not to underrun under game load.
    int32_t burst = AAudioStream_getFramesPerBurst(g_stream);
    AAudioStream_setBufferSizeInFrames(g_stream, burst * 2);
    r = g_paused ? AAUDIO_OK : AAudioStream_requestStart(g_stream);
    LOG("audio: stream %d Hz, %d ch, burst %d frames, start=%s", AAudioStream_getSampleRate(g_stream),
        AAudioStream_getChannelCount(g_stream), burst, AAudio_convertResultToText(r));
}

// Replacement for alcOpenDevice: whatever the game asks for, give it a loopback device we can pull from.
static void* hk_alcOpenDevice(const char* name) {
    void* dev = g_openLoopback(nullptr);
    LOG("audio: alcOpenDevice('%s') -> loopback device %p", name ? name : "(default)", dev);
    g_device.store(dev);
    return dev;
}

// The game tearing its audio down must not leave the callback rendering into a freed device.
static void hk_alcDestroyContext(void* ctx) {
    { std::lock_guard<std::mutex> lk(g_renderLock); g_contextReady.store(false); }
    g_origDestroyContext(ctx);
}

static int hk_alcCloseDevice(void* dev) {
    { std::lock_guard<std::mutex> lk(g_renderLock); g_contextReady.store(false); if (g_device.load() == dev) g_device.store(nullptr); }
    return g_origCloseDevice(dev);
}

// Loopback contexts must be created with an explicit render format.
static void* hk_alcCreateContext(void* device, const int* /*game attrs*/) {
    const int attrs[] = {ALC_FORMAT_CHANNELS_SOFT, ALC_STEREO_SOFT, ALC_FORMAT_TYPE_SOFT, ALC_SHORT_SOFT,
                         ALC_FREQUENCY, kRate, 0};
    void* ctx = g_origCreateContext(device, attrs);
    LOG("audio: alcCreateContext -> %p", ctx);
    if (ctx) {
        g_contextReady.store(true);
        start_stream();
    }
    return ctx;
}

bool audio_install(void* lib, const char* lib_name) {
    g_openLoopback = (alcLoopbackOpenDeviceSOFT_t)dlsym(lib, "alcLoopbackOpenDeviceSOFT");
    g_render = (alcRenderSamplesSOFT_t)dlsym(lib, "alcRenderSamplesSOFT");
    void* open = dlsym(lib, "alcOpenDevice");
    void* create = dlsym(lib, "alcCreateContext");
    if (!g_openLoopback || !g_render || !open || !create) { LOG("audio: missing OpenAL symbols"); return false; }
    if (!hook_trampoline(create, (void*)hk_alcCreateContext, (void**)&g_origCreateContext)) {
        LOG("audio: could not hook alcCreateContext");
        return false;
    }
    if (!hook_inline(open, (void*)hk_alcOpenDevice)) { LOG("audio: could not hook alcOpenDevice"); return false; }
    // Hardening only: the game does not close its device while it runs. Both are whole functions (> 100 bytes).
    bool teardown = true;
    if (void* destroy = dlsym(lib, "alcDestroyContext"); destroy && hook_symbol_size(lib_name, "alcDestroyContext") >= 32)
        teardown &= hook_trampoline(destroy, (void*)hk_alcDestroyContext, (void**)&g_origDestroyContext);
    else teardown = false;
    if (void* close = dlsym(lib, "alcCloseDevice"); close && hook_symbol_size(lib_name, "alcCloseDevice") >= 32)
        teardown &= hook_trampoline(close, (void*)hk_alcCloseDevice, (void**)&g_origCloseDevice);
    else teardown = false;
    LOG("audio: device teardown hooks %s", teardown ? "installed" : "not (all) installed");
    LOG("audio: loopback hooks installed");
    return true;
}

void music_set_paused(bool paused) __attribute__((weak));   // MPVR_MUSIC_DEV19: the game port's own music player, if it has one
void audio_set_paused(bool paused) {
    if (music_set_paused) music_set_paused(paused);
    std::lock_guard<std::mutex> lk(g_streamLock);
    g_paused = paused;
    if (!g_stream) return;
    if (paused) AAudioStream_requestPause(g_stream);
    else AAudioStream_requestStart(g_stream);
}
