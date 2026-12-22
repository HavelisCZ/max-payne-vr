#pragma once
/* MPVR_STRAIGHT_LEGS_1324: in the game, while Max stands still, each leg (chain learned standing, MPVR_LEG_CHAIN_1321) is straightened straight down
   under its hip (weight w 0..1, the walk animation untouched while he moves); the foot keeps its own orientation. A2 (skin matrices) gets the same. */
static inline int legstr1324(float* A, float* A2, const float* U, const float* F, float w, int who) {
    if (who < 0 || who > 1 || !s_lkOk1321[who] || !(w > 0.f)) return 0; if (w > 1.f) w = 1.f; int legs = 0; float* arr[2] = {A, A2};
    for (int side = 0; side < 2; side++) {
        int id[4]; memcpy(id, s_lkId1321[who][side], sizeof id);
        float H[3], K[3], An[3]; memcpy(H, A + id[0] * 12 + 9, 12); memcpy(K, A + id[1] * 12 + 9, 12); memcpy(An, A + id[2] * 12 + 9, 12);
        const float hk[3] = {K[0] - H[0], K[1] - H[1], K[2] - H[2]}, ka[3] = {An[0] - K[0], An[1] - K[1], An[2] - K[2]}, ha[3] = {An[0] - H[0], An[1] - H[1], An[2] - H[2]};
        const float a = sqrtf(lk_dot1316(hk, hk)), b = sqrtf(lk_dot1316(ka, ka)), L = sqrtf(lk_dot1316(ha, ha)); if (L < 1e-4f || a < 0.15f * L || b < 0.15f * L) continue;
        if (!(lk_dot1316(H, U) > lk_dot1316(K, U) && lk_dot1316(K, U) > lk_dot1316(An, U)) || L < 0.8f * (a + b) || L > 1.001f * (a + b)) continue;   /* MPVR_STRAIGHT_AFTER_1328: only a sane chain */
        const float ab = (a + b) * 0.9995f; float T[3]; for (int k = 0; k < 3; k++) T[k] = An[k] * (1.f - w) + (H[k] - U[k] * ab) * w;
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
    return legs; }
