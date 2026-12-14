// The "War" platform layer: replacements for what the Android builds of Rockstar's War-engine games get from their Java side (see war_platform.cpp).
#pragma once

struct WarPlatformConfig {
    int deviceForm, deviceChip, definedDevice;   // what AND_SystemInitialize reports (a plain phone, not a Tegra, keeps a mobile-only bloom path off)
    int memoryMB;                                // device memory reported by AND_DeviceType (below 256 the game assumes a low-memory device)
    bool keepJniEnv = false;                     // true when the port installs war_jni.h: the game then runs its own NVThreadGetCurrentJNIEnv against the fake JavaVM
};

// Hooks the Java-backed functions (OS_*, AND_*, NV*, WarGameService_*). Call once the game library is loaded and g_lib/g_libName are set.
void war_platform_install(const WarPlatformConfig& cfg);

// What AND_DeviceType reports (device type bits and memory), for the fake Java layer's GetDeviceType.
int war_platform_device_type();
