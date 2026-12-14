/* MPVR_FAR_1113: the far copy of a lying weapon (2.4 m and more): one point per cell of a grid (the best point of the surfaces in it: corners stay sharp), shared by every
   texture island = no cracks; each corner keeps the texture coordinates of its own island and its own side = the weapon's own texture. Separate moving parts are not mixed. */
static void far_build1113(const uint8_t* D, int S, int op, int on, int ou, int first, int count, float diag, float cells, std::vector<uint8_t>& O) {
    struct Q { double a[6], b[3], p[3], f[3]; int c; }; struct W { double n[3], u[2]; int c, v0, q; };
    const float cell = diag / cells, ic = 1.f / cell; std::unordered_map<long long, int> pm; std::unordered_map<OwnKey1322, int, OwnKeyH1322> wm; std::vector<Q> P; std::vector<W> A; std::vector<int> id((size_t)count); pm.reserve(8192); wm.reserve(16384);
    auto F = [&](int v, int o) { return (const float*)(D + (size_t)v * S + o); };
    for (int t = 0; t + 2 < count; t += 3) { const float* p[3] = {F(first + t, op), F(first + t + 1, op), F(first + t + 2, op)}; double e1[3], e2[3], g[3]; for (int k = 0; k < 3; k++) { e1[k] = p[1][k] - p[0][k]; e2[k] = p[2][k] - p[0][k]; }
        g[0] = e1[1] * e2[2] - e1[2] * e2[1]; g[1] = e1[2] * e2[0] - e1[0] * e2[2]; g[2] = e1[0] * e2[1] - e1[1] * e2[0]; const double ar = sqrt(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
        for (int c = 0; c < 3; c++) { const int v = first + t + c; unsigned fl = 0; if (S >= 44) { const unsigned* w = (const unsigned*)(D + (size_t)v * S + 32); fl = (w[0] * 31u + w[1]) * 31u + w[2]; fl ^= fl >> 13; }
            const long long pk = ((((long long)floorf(p[c][0] * ic)) & 0x3FFFF) << 46) | ((((long long)floorf(p[c][1] * ic)) & 0x3FFFF) << 28) | ((((long long)floorf(p[c][2] * ic)) & 0x3FFFF) << 10) | (fl & 0x3FF);
            auto it = pm.find(pk); int q; if (it == pm.end()) { q = (int)P.size(); pm.emplace(pk, q); P.push_back(Q{}); } else q = it->second;
            Q& a = P[q]; a.c++; for (int k = 0; k < 3; k++) a.p[k] += p[c][k]; if (ar > 1e-14) { const double n[3] = {g[0] / ar, g[1] / ar, g[2] / ar}, d = n[0] * p[c][0] + n[1] * p[c][1] + n[2] * p[c][2]; const int I[6] = {0, 0, 0, 1, 1, 2}, J[6] = {0, 1, 2, 1, 2, 2}; for (int k = 0; k < 6; k++) a.a[k] += ar * n[I[k]] * n[J[k]]; for (int k = 0; k < 3; k++) a.b[k] += ar * n[k] * d; }
            OwnKey1322 k; k.p = q; k.q = 0; const float* n = on >= 0 ? F(v, on) : nullptr; const float* u = ou >= 0 ? F(v, ou) : nullptr;
            if (n) { const float ax = fabsf(n[0]), ay = fabsf(n[1]), az = fabsf(n[2]); const int m = ax >= ay && ax >= az ? 0 : ay >= az ? 1 : 2; k.q = m * 2 + (n[m] < 0.f); }
            if (u) k.q |= (((int)floorf(u[0] * 48.f) & 0xFFF) << 3) | (((int)floorf(u[1] * 48.f) & 0xFFF) << 15);
            auto iw = wm.find(k); int w; if (iw == wm.end()) { w = (int)A.size(); wm.emplace(k, w); W z{}; z.v0 = v; z.q = q; A.push_back(z); } else w = iw->second;
            W& z = A[w]; z.c++; for (int r = 0; r < 3; r++) if (n) z.n[r] += n[r]; if (u) { z.u[0] += u[0]; z.u[1] += u[1]; } id[t + c] = w; } }
    for (Q& q : P) { double m[3]; for (int k = 0; k < 3; k++) m[k] = q.p[k] / q.c; const double tr = q.a[0] + q.a[3] + q.a[5], l = tr * 0.02 + 1e-18, a = q.a[0] + l, b = q.a[1], c = q.a[2], d = q.a[3] + l, e = q.a[4], f = q.a[5] + l, r0 = q.b[0] + l * m[0], r1 = q.b[1] + l * m[1], r2 = q.b[2] + l * m[2];
        const double det = a * (d * f - e * e) - b * (b * f - c * e) + c * (b * e - c * d); q.f[0] = m[0]; q.f[1] = m[1]; q.f[2] = m[2];
        if (fabs(det) > 1e-30) { const double x[3] = {(r0 * (d * f - e * e) - b * (r1 * f - e * r2) + c * (r1 * e - d * r2)) / det, (a * (r1 * f - e * r2) - r0 * (b * f - c * e) + c * (b * r2 - r1 * c)) / det, (a * (d * r2 - r1 * e) - b * (b * r2 - r1 * c) + r0 * (b * e - c * d)) / det};
            for (int k = 0; k < 3; k++) q.f[k] = m[k] + fmax(-0.6 * cell, fmin(0.6 * cell, x[k] - m[k])); } }
    struct T3 { int a, b, c; bool operator==(const T3& o) const { return a == o.a && b == o.b && c == o.c; } }; struct TH { size_t operator()(const T3& t) const { return (size_t)t.a * 73856093u ^ (size_t)t.b * 19349663u ^ (size_t)t.c * 83492791u; } }; std::unordered_set<T3, TH> seen; O.clear();
    for (int t = 0; t + 2 < count; t += 3) { const int w[3] = {id[t], id[t + 1], id[t + 2]}; const int a = A[w[0]].q, b = A[w[1]].q, c = A[w[2]].q; if (a == b || b == c || a == c) continue;
        T3 k = a < b && a < c ? T3{a, b, c} : b < c ? T3{b, c, a} : T3{c, a, b}; if (!seen.insert(k).second) continue;   /* the same triangle (same side) once */
        for (int i : w) { const W& z = A[i]; const Q& q = P[z.q]; const size_t o = O.size(); O.insert(O.end(), D + (size_t)z.v0 * S, D + (size_t)(z.v0 + 1) * S); float* X = (float*)(O.data() + o + op); for (int r = 0; r < 3; r++) X[r] = (float)q.f[r];
            if (on >= 0) { const double l = sqrt(z.n[0] * z.n[0] + z.n[1] * z.n[1] + z.n[2] * z.n[2]); if (l > 1e-9) { float* N = (float*)(O.data() + o + on); for (int r = 0; r < 3; r++) N[r] = (float)(z.n[r] / l); } } if (ou >= 0) { float* U = (float*)(O.data() + o + ou); U[0] = (float)(z.u[0] / z.c); U[1] = (float)(z.u[1] / z.c); } } }
}
