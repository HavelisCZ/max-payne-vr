// A fake Java environment for War-engine libraries that call Java directly from native code (JNIEnv calls after GetMethodID), not only
// through NVThreadGetCurrentJNIEnv. There is no JVM here: the game is given a fake JavaVM (through its own NVThreadInit) and a fake
// JNIEnv whose functions are stubs, except GetMethodID/GetStaticMethodID, which remember each method's name, and the Call<type>MethodV
// functions, which answer by that name through a table the port supplies. Every other JNIEnv function is a stub that returns 0 (FindClass gives a null
// class, the CallObject*/CallStatic*/non-V Call* functions do nothing): a game that needs one of them has to extend this file. A float argument of a Java call
// arrives promoted to double in the va_list (read it with va_arg(args, double)). The core holds the mechanism only: which Java method answers what is
// the port's business (a pad, a device query, a file operation, ...).
//
// Opt-in: a port that wants it passes WAR_JNI to warvr_add_game (core.cmake), sets WarPlatformConfig::keepJniEnv, and calls war_jni_install()
// after war_platform_install(). A port that does not use it is unchanged.
#pragma once
#include <stdarg.h>

// One Java method the port answers. The handler matching the call's return type is used; the others may be null. `args` is the
// va_list of the Java call's arguments (after the object and the method ID): read what the method takes with va_arg.
struct WarJniMethod {
    const char* name;                 // the method's name, as passed to GetMethodID
    int (*callInt)(va_list args);     // CallIntMethod*
    float (*callFloat)(va_list args); // CallFloatMethod*
    int (*callBool)(va_list args);    // CallBooleanMethod*
    void (*callVoid)(va_list args);   // CallVoidMethod*
};

struct WarJniConfig {
    const WarJniMethod* methods;      // the port's answers (a method that is not listed returns 0 / false / nothing; the first 40 such calls are logged)
    int methodCount;
    const char* const* initFunctions; // the game's own start-up routines that take the JNIEnv* and look up its Java methods (mangled names, void(JNIEnv*));
    int initCount;                    // run once, in order, so the method IDs the game stores exist before it calls them
};

// Creates the fake JavaVM/JNIEnv, hands the VM to the game's NVThreadInit and runs the init routines. Needs g_lib.
void war_jni_install(const WarJniConfig& cfg);

// The fake JNIEnv* (valid after war_jni_install).
void* war_jni_env();
