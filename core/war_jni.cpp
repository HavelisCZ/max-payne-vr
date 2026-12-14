#include "war_jni.h"

#include <dlfcn.h>
#include <stdint.h>
#include <string.h>
#include <utility>

#include "runtime.h"
#include "war_platform.h"

static WarJniConfig g_cfg;

// What GetMethodID hands back: the name and signature, and the port's entry for it (if any).
struct Method { const char* name; const char* sig; const WarJniMethod* entry; };

// Every slot of the JNIEnv function table is a stub that logs (a few times) and returns 0; the ones that matter are replaced below.
template <int N> static intptr_t jni_stub(...) {
    static int logged;
    if (logged++ < 8) LOG("JNI call: slot %d", N);
    return 0;
}
template <int... I> static void fill_table(void** t, std::integer_sequence<int, I...>) { ((t[I] = (void*)&jni_stub<I>), ...); }

static const WarJniMethod* find_entry(const char* name) {
    for (int i = 0; i < g_cfg.methodCount; i++)
        if (!strcmp(g_cfg.methods[i].name, name)) return &g_cfg.methods[i];
    return nullptr;
}

static void* jni_get_method_id(void*, void*, const char* name, const char* sig) {
    static int logged;
    if (logged++ < 150) LOG("JNI GetMethodID '%s' %s", name ? name : "?", sig ? sig : "?");
    const char* n = name ? strdup(name) : "?";
    return new Method{n, sig ? strdup(sig) : "?", find_entry(n)};
}

static const char* name_of(void* mid) { return mid ? ((Method*)mid)->name : "(null)"; }
static const WarJniMethod* entry_of(void* mid) { return mid ? ((Method*)mid)->entry : nullptr; }

static void log_unanswered(const char* kind, void* mid) {
    static int logged;
    if (logged++ < 40) LOG("JNI %s '%s' (no answer)", kind, name_of(mid));
}

static int jni_call_int(void*, void*, void* mid, va_list ap) {
    if (const WarJniMethod* e = entry_of(mid); e && e->callInt) return e->callInt(ap);
    if (!strcmp(name_of(mid), "GetDeviceType")) return war_platform_device_type();   // the one query every War build makes at start-up
    log_unanswered("CallIntMethod", mid);
    return 0;
}
static float jni_call_float(void*, void*, void* mid, va_list ap) {
    if (const WarJniMethod* e = entry_of(mid); e && e->callFloat) return e->callFloat(ap);
    log_unanswered("CallFloatMethod", mid);
    return 0.f;
}
static int jni_call_bool(void*, void*, void* mid, va_list ap) {
    if (const WarJniMethod* e = entry_of(mid); e && e->callBool) return e->callBool(ap);
    log_unanswered("CallBooleanMethod", mid);
    return 0;
}
static void jni_call_void(void*, void*, void* mid, va_list ap) {
    if (const WarJniMethod* e = entry_of(mid); e && e->callVoid) { e->callVoid(ap); return; }
    log_unanswered("CallVoidMethod", mid);
}

static void* g_envTable[240];
static const void* g_fakeEnv;

void* war_jni_env() {
    if (!g_fakeEnv) {
        fill_table(g_envTable, std::make_integer_sequence<int, 240>{});
        g_envTable[33] = g_envTable[113] = (void*)jni_get_method_id;   // GetMethodID, GetStaticMethodID
        g_envTable[38] = (void*)jni_call_bool;                          // CallBooleanMethodV
        g_envTable[50] = (void*)jni_call_int;                           // CallIntMethodV (the C++ wrapper CallIntMethod forwards here)
        g_envTable[56] = (void*)jni_call_float;                         // CallFloatMethodV
        g_envTable[62] = (void*)jni_call_void;                          // CallVoidMethodV
        g_fakeEnv = g_envTable;
    }
    return (void*)&g_fakeEnv;
}

// A fake JavaVM: the game's NVThreadGetCurrentJNIEnv attaches the calling thread through it and keeps the result in thread-local storage.
static int vm_attach(void*, void** penv, void*) { *penv = war_jni_env(); return 0; }
static int vm_noop(void*) { return 0; }
static void* g_vmTable[8];
static const void* g_fakeVM;

void war_jni_install(const WarJniConfig& cfg) {
    g_cfg = cfg;
    g_vmTable[3] = (void*)vm_noop;     // DestroyJavaVM
    g_vmTable[4] = (void*)vm_attach;   // AttachCurrentThread
    g_vmTable[5] = (void*)vm_noop;     // DetachCurrentThread
    g_vmTable[6] = (void*)vm_attach;   // GetEnv (same shape: vm, void**, version)
    g_vmTable[7] = (void*)vm_attach;   // AttachCurrentThreadAsDaemon
    g_fakeVM = g_vmTable;
    if (auto init = (void (*)(const void*))sym("_Z12NVThreadInitP7_JavaVM")) init(&g_fakeVM);
    void* env = war_jni_env();
    for (int i = 0; i < cfg.initCount; i++) {
        if (auto f = (void (*)(void*))dlsym(g_lib, cfg.initFunctions[i])) { LOG("war_jni: running %s", cfg.initFunctions[i]); f(env); }
        else LOG("war_jni: no %s", cfg.initFunctions[i]);
    }
}
