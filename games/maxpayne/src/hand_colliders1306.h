// Stand-in: this module is still in development and is not part of the public source. The entry points do nothing, so the rest builds and runs.
#pragma once
#include <cstddef>
#include <cstdint>
namespace hc1306 {
struct V { float p[3]; float n[3]; uint8_t j[4]; float w[4]; }; struct Sph { float p[3], n[3]; uint8_t j[4]; float w[4]; };
inline void capsules(const V*, size_t, float (*)[7]) {}
inline int palm_spheres(const V*, size_t, int, float*, int) { return 0; }
inline int pose_caps(int, const float (*)[16], const float (*)[7], float*) { return -1; }
inline int hand_sph(const V*, size_t, int, Sph*, int) { return 0; }
inline void body_frame(const float*, float*, float*) {}
inline void skin_sph(const Sph*, int, const float (*)[16], const float*, float, float*, float*) {}
}
