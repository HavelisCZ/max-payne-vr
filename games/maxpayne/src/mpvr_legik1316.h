#pragma once
/* MPVR_LEG_IK_1316: the player crouches for real: Max bends his knees, his feet stay on the floor (house and game). Max hangs from the neck,
   so a crouch lowers his soles under the floor by 'lift': each leg (hip, knee, ankle, toe = bones 20..27, by side and height) gets a two-bone
   solve with the knee forward, the foot keeps its own orientation and goes up by 'lift'. A2 (the game's skin matrices) gets the same moves. */
#include <math.h>
#include <string.h>
static inline float lk_dot1316(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static inline void lk_rot1316(const float* a, const float* b, float* R) {
    const float c[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; const float s = sqrtf(lk_dot1316(c, c)), co = lk_dot1316(a, b);
    for (int i = 0; i < 9; i++) R[i] = (i % 4 == 0) ? 1.f : 0.f; if (s < 1e-6f) return;
    const float k[3] = {c[0] / s, c[1] / s, c[2] / s}, t = 1.f - co;
    R[0] = co + k[0] * k[0] * t; R[1] = k[0] * k[1] * t - k[2] * s; R[2] = k[0] * k[2] * t + k[1] * s;
    R[3] = k[1] * k[0] * t + k[2] * s; R[4] = co + k[1] * k[1] * t; R[5] = k[1] * k[2] * t - k[0] * s;
    R[6] = k[2] * k[0] * t - k[1] * s; R[7] = k[2] * k[1] * t + k[0] * s; R[8] = co + k[2] * k[2] * t; }
static inline void lk_apply1316(float* m, const float* R, const float* p) {
    for (int a = 0; a < 3; a++) { const float v[3] = {m[a * 3], m[a * 3 + 1], m[a * 3 + 2]}; for (int k = 0; k < 3; k++) m[a * 3 + k] = R[k * 3] * v[0] + R[k * 3 + 1] * v[1] + R[k * 3 + 2] * v[2]; }
    const float d[3] = {m[9] - p[0], m[10] - p[1], m[11] - p[2]}; for (int k = 0; k < 3; k++) m[9 + k] = p[k] + R[k * 3] * d[0] + R[k * 3 + 1] * d[1] + R[k * 3 + 2] * d[2]; }
static inline void lk_unit1316(float* v) { const float l = sqrtf(lk_dot1316(v, v)); if (l > 1e-9f) for (int k = 0; k < 3; k++) v[k] /= l; }
/* MPVR_LEG_CHAIN_1321: each leg's chain (hip, knee, ankle, toe) is learned only from a STANDING skeleton (who 0 house, 1 game) and kept: the game's own crouch
   animation lifts a knee above the hip, sorting it then by height twisted the legs */
static int s_lkId1321[2][2][4]; static bool s_lkOk1321[2];
static inline int legik1316(float* A, float* A2, const float* NL, const float* U, const float* F, const float* Rt, float lift, int who, bool learn) {
    if (who < 0 || who > 1) who = 0; if (!learn && !s_lkOk1321[who]) return 0; if (!(lift > 0.f) && !learn) return 0; int legs = 0; float* arr[2] = {A, A2}; bool okAll = true;
    for (int side = 0; side < 2; side++) {
        int id[4];
        if (learn) { int n = 0; for (int i = 20; i < 28; i++) { const float* p = A + i * 12 + 9; const float d[3] = {p[0] - NL[0], p[1] - NL[1], p[2] - NL[2]}; if ((lk_dot1316(d, Rt) < 0.f) == (side == 0)) { if (n < 4) id[n] = i; n++; } }
            if (n != 4) { okAll = false; continue; }
            for (int a = 0; a < 4; a++) for (int b = a + 1; b < 4; b++) if (lk_dot1316(A + id[b] * 12 + 9, U) > lk_dot1316(A + id[a] * 12 + 9, U)) { const int t = id[a]; id[a] = id[b]; id[b] = t; }
            memcpy(s_lkId1321[who][side], id, sizeof id); }
        else memcpy(id, s_lkId1321[who][side], sizeof id);
        if (!(lift > 0.f)) continue;
        float H[3], K[3], An[3]; memcpy(H, A + id[0] * 12 + 9, 12); memcpy(K, A + id[1] * 12 + 9, 12); memcpy(An, A + id[2] * 12 + 9, 12);
        const float hk[3] = {K[0] - H[0], K[1] - H[1], K[2] - H[2]}, ka[3] = {An[0] - K[0], An[1] - K[1], An[2] - K[2]}, ha[3] = {An[0] - H[0], An[1] - H[1], An[2] - H[2]};
        const float a = sqrtf(lk_dot1316(hk, hk)), b = sqrtf(lk_dot1316(ka, ka)), L = sqrtf(lk_dot1316(ha, ha)); if (L < 1e-4f || a < 0.15f * L || b < 0.15f * L) continue;
        const float lf = fminf(lift, 0.6f * L); const float T[3] = {An[0] + U[0] * lf, An[1] + U[1] * lf, An[2] + U[2] * lf};
        float dv[3] = {T[0] - H[0], T[1] - H[1], T[2] - H[2]}; float dist = sqrtf(lk_dot1316(dv, dv)); if (dist < 1e-4f) continue; for (int k = 0; k < 3; k++) dv[k] /= dist;
        dist = fminf(a + b - 1e-4f, fmaxf(fabsf(a - b) + 1e-4f, dist));
        float pf[3]; const float fd = lk_dot1316(F, dv); for (int k = 0; k < 3; k++) pf[k] = F[k] - fd * dv[k]; if (lk_dot1316(pf, pf) < 1e-10f) continue; lk_unit1316(pf);
        const float ca = fmaxf(-1.f, fminf(1.f, (a * a + dist * dist - b * b) / (2.f * a * dist))), sa = sqrtf(fmaxf(0.f, 1.f - ca * ca));
        float Kn[3], Tn[3]; for (int k = 0; k < 3; k++) { Kn[k] = H[k] + a * (ca * dv[k] + sa * pf[k]); Tn[k] = H[k] + dist * dv[k]; }
        float sv[2][2][12]; for (int r = 0; r < 2; r++) if (arr[r]) { memcpy(sv[r][0], arr[r] + id[2] * 12, 48); memcpy(sv[r][1], arr[r] + id[3] * 12, 48); }
        float o1[3] = {hk[0], hk[1], hk[2]}, n1[3] = {Kn[0] - H[0], Kn[1] - H[1], Kn[2] - H[2]}; lk_unit1316(o1); lk_unit1316(n1); float R1[9]; lk_rot1316(o1, n1, R1);
        for (int r = 0; r < 2; r++) if (arr[r]) for (int j = 0; j < 4; j++) lk_apply1316(arr[r] + id[j] * 12, R1, H);
        const float* Ar = A + id[2] * 12 + 9; float o2[3] = {Ar[0] - Kn[0], Ar[1] - Kn[1], Ar[2] - Kn[2]}, n2[3] = {Tn[0] - Kn[0], Tn[1] - Kn[1], Tn[2] - Kn[2]}; lk_unit1316(o2); lk_unit1316(n2); float R2[9]; lk_rot1316(o2, n2, R2);
        for (int r = 0; r < 2; r++) if (arr[r]) for (int j = 1; j < 4; j++) lk_apply1316(arr[r] + id[j] * 12, R2, Kn);
        const float mv[3] = {Tn[0] - An[0], Tn[1] - An[1], Tn[2] - An[2]};
        for (int r = 0; r < 2; r++) if (arr[r]) for (int j = 0; j < 2; j++) { float* m = arr[r] + id[2 + j] * 12; memcpy(m, sv[r][j], 48); for (int k = 0; k < 3; k++) m[9 + k] += mv[k]; }
        legs++; }
    if (learn && okAll) s_lkOk1321[who] = true;
    return legs; }

/* MPVR_SEAT_LEGS_1347: how much of a lowered head (metres) the trunk takes: all of it to 20 cm, less again in a deep crouch (35..60 cm -> 8 cm); the rest bends the knees */
static inline float trunk_part1347(float down) { if (!(down > 0.f)) return 0.f; const float t = fminf(down, 0.20f); if (down <= 0.35f) return t; const float k = fminf(1.f, (down - 0.35f) / 0.25f); return t + (0.08f - t) * k; }
/* the hips (bone 0), the legs (20..27) and everything low go up by 'up', the spine less and less to the upper chest; the neck, head and arms (13..19) stay */
static inline void trunk1347(float* A, float* A2, const float* NL, const float* U, float up) {
    if (!(up > 0.f)) return; const float hd[3] = {A[9] - NL[0], A[10] - NL[1], A[11] - NL[2]}; const float hh = lk_dot1316(hd, U); if (hh > -1e-3f) return; float f[28];
    for (int i = 0; i < 28; i++) { const float* p = A + i * 12 + 9; const float d[3] = {p[0] - NL[0], p[1] - NL[1], p[2] - NL[2]}; float x = (lk_dot1316(d, U) / hh - 0.3f) / 0.7f; x = x < 0.f ? 0.f : x > 1.f ? 1.f : x; f[i] = i >= 20 || i == 0 ? 1.f : i == 2 || i == 3 || (i >= 13 && i <= 19) ? 0.f : x * x * (3.f - 2.f * x); }
    for (int i = 0; i < 28; i++) for (int k = 0; k < 3; k++) { A[i * 12 + 9 + k] += U[k] * up * f[i]; if (A2) A2[i * 12 + 9 + k] += U[k] * up * f[i]; } }
