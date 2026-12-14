// Quaternion helpers for carrying head and hand poses into the game world (game.cpp, gun.cpp).
#pragma once
struct Quat { float x, y, z, w; };
static inline Quat qmul(const Quat& a, const Quat& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
static inline void qrot(const Quat& q, const float v[3], float out[3]) {
    // v' = q * v * q^-1
    Quat p = {v[0], v[1], v[2], 0.f}, qi = {-q.x, -q.y, -q.z, q.w};
    Quat r = qmul(qmul(q, p), qi);
    out[0] = r.x; out[1] = r.y; out[2] = r.z;
}

