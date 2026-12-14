// DEV328 MPVR_HAIR_DEV328: HAIR & BEARD EDITOR for the dancer (included inside namespace ragna, before gl_upload).
// The head's own triangles (the base triangles skinned to the head joint) are copied once when the model goes to the GPU. From them, at run time,
// shells of hair are made (strands cut out of each shell by a small noise texture), so beard and hair sit on this face, keep its skin weights and move
// with the dance. Zones are measured on the mesh (nose, mouth, chin from the face's middle line, as tools_ragnarock/facial_hair.py does):
// - the beard grows from the chin and the jaw upwards to the sideburns, never on the neck (UNDER THE JAW = 0); a long beard hangs down from the chin
// - the moustache between the nose and the upper lip; the lips stay free
// - the hair above the hairline; sides / back and the top strip have their own length (the undercut); a braid with leather wraps hangs from the crown
// Lengths are centimetres in the menu. The geometry is rebuilt only when a length / style changes (colours and density are uniforms).
// DEV329 MPVR_HAIR_DEV329: simple hair (a combed cap + a few strand shells), TECHNO VIKING style (slicked top, shaved sides), a ponytail at the back and a
// braid on the beard (both moved, angled, shortened in the menu), and an imported hair-card beard (<root>/ragnarock/beard.mphair, tools_ragnarock/beard_import.py)
// hung at the chin, moved / scaled / tilted in the menu and tinted with the beard colour.
// DEV330 MPVR_LOOK_DEV330: simple LOOK presets (hair 0-3, beard 0-7, moustache 0-3, eye colour, expression 0-4) over the same parts; beards and the moustache
// from the supplied MakeHuman models (<root>/ragnarock/*.mphair, anchored on the upper lip, pushed out of the face where they would sink in), drawn in two
// layers for volume; simple eyes in the empty sockets; angry expressions by moving the brow / lid / mouth vertices of the dancer's own mesh (once per change).
namespace hair {
struct HV { float p[3], n[3]; uint8_t j[4], w[4]; float a, as, dx; uint32_t vi; };
static std::vector<HV> s_v; static std::vector<uint32_t> s_t;
static struct { bool ok; uint8_t head; float x0, cz, noseY, mouthY, chinY, chinZ, lipZ, eyeY, eyeX, eyeZ, yMin, yMax, zMid, headW; float back[64]; } s_lm;
static std::vector<uint8_t> s_orig; static float s_exprShown = 0.f;
static std::vector<int> s_gridHead, s_gridNext; static float s_g0[3]; static int s_gn[3];   // DEV330: the dancer's own vertices (for the expressions)
static GLuint s_prog, s_vao, s_vbo, s_noise, s_impTex; static GLint h_vp, h_m, h_b, h_bright, h_noise, h_tint, h_dens, h_imp; static bool s_glFailed;
static int s_nHair, s_nBeard; static float s_key[40] = {-1.f};
struct IV { float p[3], n[3], uv[2]; }; static std::vector<IV> s_imp; static std::vector<uint32_t> s_impIdx; static bool s_impTried;
static const float kTint[12][3] = {{0.95f, 0.85f, 0.66f}, {0.80f, 0.55f, 0.34f}, {0.85f, 0.70f, 0.48f}, {1.05f, 0.88f, 0.55f}, {1.15f, 1.12f, 1.02f}, {0.62f, 0.45f, 0.30f},
                                   {0.36f, 0.25f, 0.16f}, {0.12f, 0.11f, 0.10f}, {0.95f, 0.48f, 0.20f}, {0.62f, 0.28f, 0.16f}, {0.70f, 0.70f, 0.70f}, {1.10f, 1.10f, 1.08f}};
static inline float ss(float e0, float e1, float x) { float t = (x - e0) / (e1 - e0); t = t < 0.f ? 0.f : t > 1.f ? 1.f : t; return t * t * (3.f - 2.f * t); }

static void capture(const uint8_t* q, bool i32) {   // GL thread, once (the model data is still in memory)
    s_v.clear(); s_t.clear(); s_lm.ok = false; s_exprShown = 0.f; s_gridHead.clear(); s_key[0] = -1.f;   // DEV330: a new upload: fresh vertices
    const uint32_t nV = g_h.nVerts; const uint8_t* ib = q + size_t(nV) * kVert;
    auto idx = [&](uint32_t k) -> uint32_t { if (i32) { uint32_t v; memcpy(&v, ib + size_t(k) * 4, 4); return v; } uint16_t v; memcpy(&v, ib + size_t(k) * 2, 2); return v; };
    auto dom = [&](uint32_t v) { const uint8_t* b = q + size_t(v) * kVert; int m = 0; for (int k = 1; k < 4; k++) if (b[32 + k] > b[32 + m]) m = k; return b[28 + m]; };
    float top = -1e30f; uint32_t tv = 0;
    for (uint32_t k = 0; k < g_baseIdx; k++) { const uint32_t v = idx(k); if (v >= nV) return; float p[3]; memcpy(p, q + size_t(v) * kVert, 12); if (p[1] > top) { top = p[1]; tv = v; } }
    const uint8_t H = dom(tv);
    std::vector<int32_t> map(nV, -1);
    for (uint32_t k = 0; k + 2 < g_baseIdx; k += 3) {
        const uint32_t t3[3] = {idx(k), idx(k + 1), idx(k + 2)};
        if (dom(t3[0]) != H || dom(t3[1]) != H || dom(t3[2]) != H) continue;
        for (uint32_t v : t3) {
            if (map[v] < 0) {
                map[v] = (int32_t)s_v.size(); HV h{}; h.vi = v; const uint8_t* s = q + size_t(v) * kVert; memcpy(h.p, s, 12);
                int16_t n[4]; memcpy(n, s + 12, 8); for (int i = 0; i < 3; i++) h.n[i] = n[i] / 32767.f;
                memcpy(h.j, s + 28, 4); memcpy(h.w, s + 32, 4); s_v.push_back(h);
            }
            s_t.push_back((uint32_t)map[v]);
        }
    }
    if (s_v.size() < 100) { LOG("MPVR_HAIR_DEV328: no head found (joint %d, %zu vertices): the editor is off", H, s_v.size()); return; }
    float xmin = 1e9f, xmax = -1e9f, ymin = 1e9f, ymax = -1e9f;
    for (auto& v : s_v) { xmin = fminf(xmin, v.p[0]); xmax = fmaxf(xmax, v.p[0]); ymin = fminf(ymin, v.p[1]); ymax = fmaxf(ymax, v.p[1]); }
    const float x0 = 0.5f * (xmin + xmax), hg = ymax - ymin;
    float nz = -1e9f, ny = 0.f;   // the nose tip: the most forward point of the middle line in the middle of the head
    for (auto& v : s_v) if (fabsf(v.p[0] - x0) < 0.012f && v.p[1] > ymin + 0.35f * hg && v.p[1] < ymin + 0.75f * hg && v.p[2] > nz) { nz = v.p[2]; ny = v.p[1]; }
    if (nz < -1e8f) { LOG("MPVR_HAIR_DEV328: no face found: the editor is off"); return; }
    float tz = -1e9f, ty = 0.f;   // the chin: the most forward point below the mouth, then its lower edge
    for (auto& v : s_v) if (fabsf(v.p[0] - x0) < 0.012f && v.p[1] > ny - 0.12f && v.p[1] < ny - 0.05f && v.p[2] > tz) { tz = v.p[2]; ty = v.p[1]; }
    float chin = ny - 0.09f;
    if (tz > -1e8f) { chin = ty - 0.015f; float lo = 1e9f; for (auto& v : s_v) if (fabsf(v.p[0] - x0) < 0.012f && v.p[1] < ty && v.p[2] > tz - 0.022f) lo = fminf(lo, v.p[1]); if (lo < 1e8f) chin = lo; }
    const float mouth = ny - 0.034f;
    float zf = -1e9f, zb = 1e9f; for (auto& v : s_v) if (fabsf(v.p[0] - x0) < 0.012f && fabsf(v.p[1] - mouth) < 0.012f) { zf = fmaxf(zf, v.p[2]); zb = fminf(zb, v.p[2]); }
    const float cz = zf > zb ? 0.5f * (zf + zb) : 0.f;
    for (int k = 0; k < 64; k++) {   // the back of the head along the middle line (where the braid lies)
        const float y = ymin + hg * k / 63.f; float b = 1e9f;
        for (auto& v : s_v) if (fabsf(v.p[0] - x0) < 0.03f && fabsf(v.p[1] - y) < hg / 100.f + 0.002f) b = fminf(b, v.p[2]);
        s_lm.back[k] = b < 1e8f ? b : NAN;
    }
    for (auto& v : s_v) { v.dx = v.p[0] - x0; v.as = atan2f(v.dx, v.p[2] - cz); v.a = fabsf(v.as) * 57.2958f; }
    s_lm.chinZ = tz > -1e8f ? tz : nz - 0.03f;
    {   // DEV330: the upper lip's front, the eye sockets (their surface in front of the eye)
        float lz = -1e9f; for (auto& v : s_v) if (fabsf(v.p[0] - x0) < 0.012f && v.p[1] > mouth + 0.004f && v.p[1] < mouth + 0.02f) lz = fmaxf(lz, v.p[2]);
        s_lm.lipZ = lz > -1e8f ? lz : nz - 0.02f;
        s_lm.eyeY = ny + 0.032f; s_lm.eyeX = 0.35f * (xmax - x0); float ez = -1e9f;
        for (auto& v : s_v) if (fabsf(fabsf(v.p[0] - x0) - s_lm.eyeX) < 0.004f && fabsf(v.p[1] - s_lm.eyeY) < 0.004f) ez = fmaxf(ez, v.p[2]);
        s_lm.eyeZ = ez > -1e8f ? ez : nz - 0.035f;
        s_orig.assign(q, q + size_t(nV) * kVert);
        float zlo = 1e9f, zhi = -1e9f; for (auto& v : s_v) { zlo = fminf(zlo, v.p[2]); zhi = fmaxf(zhi, v.p[2]); } s_lm.zMid = 0.5f * (zlo + zhi); s_lm.headW = xmax - xmin;   // DEV331
    }
    s_lm.head = H; s_lm.x0 = x0; s_lm.cz = cz; s_lm.noseY = ny; s_lm.mouthY = mouth; s_lm.chinY = chin; s_lm.yMin = ymin; s_lm.yMax = ymax; s_lm.ok = true;
    LOG("MPVR_HAIR_DEV328: head joint %d, %zu vertices, %zu triangles; nose %.3f, mouth %.3f, chin %.3f, head %.3f..%.3f m", H, s_v.size(), s_t.size() / 3, ny, mouth, chin, ymin, ymax);
}

static float beard_w(const HV& v, int style, float side, float neck, float* lm) {
    const auto& m = s_lm; const float y = v.p[1], a = v.a, ad = fabsf(v.dx);
    *lm = 1.f; if (a > 108.f) return 0.f;
    { const float rx = v.dx, rz = v.p[2] - m.cz, rl = sqrtf(rx * rx + rz * rz) + 1e-6f; if ((v.n[0] * rx + v.n[2] * rz) / rl < -0.2f) return 0.f; }   // inner faces (the mouth)
    const float T = (m.mouthY - 0.011f) + ((m.noseY + 0.004f + side * 0.01f) - (m.mouthY - 0.011f)) * ss(22.f, 88.f, a);
    const float B = m.chinY - 0.004f + 0.045f * ss(30.f, 95.f, a) - neck * 0.01f;
    float w = ss(B - 0.006f, B + 0.004f, y) * (1.f - ss(T - 0.004f, T + 0.006f, y)) * (1.f - ss(96.f, 108.f, a));
    if (ad < 0.034f && y > m.mouthY - 0.014f && y < m.mouthY + 0.009f) w = 0.f;   // the lips stay free
    switch (style) {
        case 2: *lm = 0.4f + 0.6f * (1.f - ss(15.f, 75.f, a)); break;   // VIKING: long at the chin, shorter on the cheeks
        case 3: w *= 1.f - ss(0.030f, 0.042f, ad); break;   // GOATEE
        case 4: w *= 1.f - ss(B + 0.012f, B + 0.022f, y); *lm = 0.6f; break;   // CHIN STRAP: along the jaw
        case 5: w *= ss(62.f, 75.f, a) * ss(m.mouthY, m.mouthY + 0.01f, y); *lm = 0.5f; break;   // SIDEBURNS ONLY
        default: break;
    }
    return w;
}
static float moust_w(const HV& v) {
    const auto& m = s_lm; if (v.a > 50.f) return 0.f; const float ad = fabsf(v.dx), y = v.p[1];
    return (1.f - ss(0.030f, 0.040f, ad)) * ss(m.mouthY + 0.005f, m.mouthY + 0.010f, y) * (1.f - ss(m.noseY - 0.018f, m.noseY - 0.011f, y));
}
static float hair_line(float a) {
    const auto& m = s_lm;
    if (a < 60.f) return m.noseY + 0.095f - 0.02f * ss(20.f, 60.f, a);
    if (a < 115.f) return m.noseY + 0.075f - 0.03f * ss(60.f, 100.f, a);
    return m.noseY + 0.045f + (m.chinY - 0.01f - (m.noseY + 0.045f)) * ss(115.f, 165.f, a);
}
static void put(std::vector<uint8_t>& out, const float p[3], const float n[3], float h, float u, float t, const uint8_t j[4], const uint8_t w[4]) {
    uint8_t b[36]; memcpy(b, p, 12);
    int16_t nn[4]; for (int i = 0; i < 3; i++) nn[i] = (int16_t)lrintf(fmaxf(-1.f, fminf(1.f, n[i])) * 32767.f); nn[3] = (int16_t)lrintf(fmaxf(-1.f, fminf(1.f, h)) * 32767.f);
    memcpy(b + 12, nn, 8); const float uv[2] = {u, t}; memcpy(b + 20, uv, 8); memcpy(b + 28, j, 4); memcpy(b + 32, w, 4);
    out.insert(out.end(), b, b + 36);
}
// shells over the triangles where W > 0: disp(v, i, f, p) moves vertex v of shell f (0 = the layer on the skin) to p; strands in cells of 1 / D metres
template <class F> static void shells(std::vector<uint8_t>& out, const std::vector<float>& W, int ns, float D, F disp) {
    for (int s = 0; s <= ns; s++) {
        const float f = (float)s / ns;
        for (size_t t = 0; t + 2 < s_t.size(); t += 3) {
            const uint32_t i3[3] = {s_t[t], s_t[t + 1], s_t[t + 2]};
            if (W[i3[0]] < 0.02f && W[i3[1]] < 0.02f && W[i3[2]] < 0.02f) continue;
            for (uint32_t i : i3) {
                const HV& v = s_v[i]; float p[3]; const float h = disp(v, i, f, p);   // DEV329: the shell value (f), or -0.5 = the solid combed cap
                const bool top = fabsf(v.n[1]) > 0.65f;
                const float u = top ? v.dx * D : v.as * 0.09f * D, tt = top ? v.p[2] * D * (h < -0.25f ? 0.05f : 0.3f) : v.p[1] * D * (h < -0.25f ? 0.08f : 0.35f);
                put(out, p, v.n, h, u, tt, v.j, v.w);
            }
        }
    }
}
static float back_z(float y) {   // the back of the head at height y (NAN outside the head)
    const auto& m = s_lm; const float k = (y - m.yMin) / (m.yMax - m.yMin) * 63.f; if (k < 0.f || k > 63.f) return NAN;
    const int a = (int)k, b = std::min(63, a + 1); const float t = k - a, za = m.back[a], zb = m.back[b];
    return std::isfinite(za) && std::isfinite(zb) ? za + (zb - za) * t : std::isfinite(za) ? za : zb;
}
static void braid(std::vector<uint8_t>& out, float L, bool wrap) {   // L metres: beads of a three-strand braid from the crown down the back
    const auto& m = s_lm; const uint8_t J[4] = {m.head, 0, 0, 0}, Wt[4] = {255, 0, 0, 0};
    std::vector<float> py, pz; float y = m.noseY + 0.085f, lastZ = NAN, len = 0.f;
    while (len < L && py.size() < 400) {
        const float r = 0.013f - 0.005f * (len / fmaxf(L, 0.01f)), bz = back_z(y);
        float z = std::isfinite(bz) ? bz - (r + 0.006f) : lastZ; if (!std::isfinite(z)) z = m.cz - 0.12f;
        if (std::isfinite(lastZ)) z = fminf(z, lastZ + 0.004f);   // never back into the head's hollow at the nape
        if (!py.empty()) { const float dy = py.back() - y, dz = pz.back() - z; len += sqrtf(dy * dy + dz * dz); }
        py.push_back(y); pz.push_back(z); lastZ = z; y -= 0.005f;
    }
    if (py.size() < 3) return;
    const int nb = (int)(L / 0.018f) + 1; float acc = 0.f; size_t seg = 0;
    std::vector<float> cum(py.size(), 0.f); for (size_t i = 1; i < py.size(); i++) { const float dy = py[i - 1] - py[i], dz = pz[i - 1] - pz[i]; cum[i] = cum[i - 1] + sqrtf(dy * dy + dz * dz); }
    for (int b = 0; b < nb; b++) {
        const float s = std::min(cum.back(), b * 0.018f); while (seg + 2 < cum.size() && cum[seg + 1] < s) seg++;
        const float tt = (s - cum[seg]) / fmaxf(1e-5f, cum[seg + 1] - cum[seg]);
        const float c[3] = {m.x0 + ((b & 1) ? 0.004f : -0.004f), py[seg] + (py[seg + 1] - py[seg]) * tt, pz[seg] + (pz[seg + 1] - pz[seg]) * tt};
        float T[3] = {0.f, py[seg + 1] - py[seg], pz[seg + 1] - pz[seg]}; { const float l = sqrtf(T[1] * T[1] + T[2] * T[2]) + 1e-6f; T[1] /= l; T[2] /= l; }
        const float X[3] = {1.f, 0.f, 0.f}, Y[3] = {0.f, -T[2], T[1]};   // the bead's cross axes
        const float r = 0.013f - 0.005f * (s / fmaxf(L, 0.01f)); (void)acc;
        const bool leather = wrap && (b < 2 || b >= nb * 35 / 100);
        const float rr = leather ? r * 1.06f : r, hl = leather ? 0.0095f : 0.011f; const int R = 8, S = leather ? 2 : 5;
        auto pt = [&](int i, int k, float* p, float* n) {   // ring i (0..S), segment k
            const float ang = 6.2831853f * k / R, sv = (float)i / S, along = (sv - 0.5f) * 2.f * hl;
            const float bulge = leather ? 1.f : sinf(3.14159f * fmaxf(0.08f, fminf(0.92f, sv)));
            const float ca = cosf(ang), sa = sinf(ang);
            for (int q = 0; q < 3; q++) { n[q] = X[q] * ca + Y[q] * sa; p[q] = c[q] + T[q] * along + n[q] * rr * bulge * (q == 0 ? 1.15f : 1.f); }
        };
        for (int i = 0; i < S; i++) for (int k = 0; k < R; k++) {
            float p[4][3], n[4][3]; pt(i, k, p[0], n[0]); pt(i + 1, k, p[1], n[1]); pt(i + 1, k + 1, p[2], n[2]); pt(i, k + 1, p[3], n[3]);
            const float h = leather ? -1.f : -0.5f; const int o[6] = {0, 1, 2, 0, 2, 3};
            for (int e : o) put(out, p[e], n[e], h, (k + (e == 2 || e == 3)) * 1.f, (b * S + i + (e == 1 || e == 2)) * 3.f, J, Wt);
        }
    }
}
// DEV329: a tail of hair along a path from S in direction D (bending down by `droop` per metre): a tapered tube (combed strands) or a braid of beads.
// ties: 0 none, 1 a leather band at the root, 2 three hair ties along it. avoid: kept behind the back of the head.
static void tail(std::vector<uint8_t>& out, const float S[3], const float D0[3], float L, float r0, float droop, bool braided, int ties, bool avoid) {
    if (L < 0.005f || r0 < 0.001f) return;
    const auto& m = s_lm; const uint8_t J[4] = {m.head, 0, 0, 0}, Wt[4] = {255, 0, 0, 0};
    std::vector<float> P, C; float p[3] = {S[0], S[1], S[2]}, d[3] = {D0[0], D0[1], D0[2]}, s = 0.f; const float st = 0.004f;
    for (int k = 0; k < 3; k++) P.push_back(p[k]); C.push_back(0.f);
    while (s < L && C.size() < 600) {
        d[1] -= droop * st; const float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) + 1e-6f; for (float& c : d) c /= l;
        for (int k = 0; k < 3; k++) p[k] += d[k] * st; s += st;
        if (avoid) { const float r = r0 * (1.f - 0.5f * s / L), bz = back_z(p[1]); if (std::isfinite(bz) && p[2] > bz - r) p[2] = bz - r; }
        for (int k = 0; k < 3; k++) P.push_back(p[k]); C.push_back(s);
    }
    const int n = (int)C.size(); if (n < 3) return;
    auto at = [&](float sv, float* c, float* T) {   // the point and tangent at length sv
        int i = 0; while (i + 2 < n && C[i + 1] < sv) i++;
        const float t = fminf(1.f, fmaxf(0.f, (sv - C[i]) / fmaxf(1e-6f, C[i + 1] - C[i]))); float l = 0.f;
        for (int k = 0; k < 3; k++) { c[k] = P[i * 3 + k] + (P[(i + 1) * 3 + k] - P[i * 3 + k]) * t; T[k] = P[(i + 1) * 3 + k] - P[i * 3 + k]; l += T[k] * T[k]; }
        l = sqrtf(l) + 1e-6f; for (int k = 0; k < 3; k++) T[k] /= l;
    };
    auto frame = [](const float* T, float* X, float* Y) {   // cross axes: X across (the head's side), Y = T x X
        X[0] = 1.f; X[1] = X[2] = 0.f; const float dt = T[0]; for (int k = 0; k < 3; k++) X[k] -= dt * T[k];
        const float l = sqrtf(X[0] * X[0] + X[1] * X[1] + X[2] * X[2]) + 1e-6f; for (int k = 0; k < 3; k++) X[k] /= l;
        Y[0] = T[1] * X[2] - T[2] * X[1]; Y[1] = T[2] * X[0] - T[0] * X[2]; Y[2] = T[0] * X[1] - T[1] * X[0];
    };
    const float Lr = C.back(); const int R = 8;
    auto radius = [&](float sv) { return r0 * (1.f - 0.55f * sv / Lr) * (sv > Lr - 0.012f ? fmaxf(0.25f, (Lr - sv) / 0.012f) : 1.f); };
    auto tied = [&](float sv) { if (ties == 1) return sv < 0.012f; if (ties == 2) { for (float q : {0.05f, 0.45f, 0.85f}) if (fabsf(sv - q * Lr) < 0.006f) return true; } return false; };
    if (!braided) {   // a tube in rings every 6 mm, combed strands along it
        const int rings = std::max(2, (int)(Lr / 0.006f) + 1);
        for (int i = 0; i + 1 < rings; i++) {
            float c0[3], T0[3], c1[3], T1[3], X0[3], Y0[3], X1[3], Y1[3]; const float s0 = Lr * i / (rings - 1), s1 = Lr * (i + 1) / (rings - 1);
            at(s0, c0, T0); at(s1, c1, T1); frame(T0, X0, Y0); frame(T1, X1, Y1);
            const bool band = tied(0.5f * (s0 + s1)); const float r0s = radius(s0) * (band ? 1.08f : 1.f), r1s = radius(s1) * (band ? 1.08f : 1.f), h = band ? -1.f : -0.5f;
            for (int k = 0; k < R; k++) {
                const float a0 = 6.2831853f * k / R, a1 = 6.2831853f * (k + 1) / R; float q[4][3], nn[4][3];
                const float A[4] = {a0, a0, a1, a1}; const float* cc[4] = {c0, c1, c1, c0}; const float* XX[4] = {X0, X1, X1, X0}; const float* YY[4] = {Y0, Y1, Y1, Y0}; const float rr[4] = {r0s, r1s, r1s, r0s};
                for (int e = 0; e < 4; e++) for (int k2 = 0; k2 < 3; k2++) { nn[e][k2] = XX[e][k2] * cosf(A[e]) + YY[e][k2] * sinf(A[e]); q[e][k2] = cc[e][k2] + nn[e][k2] * rr[e]; }
                const int o[6] = {0, 1, 2, 0, 2, 3}; const float sv[4] = {s0, s1, s1, s0};
                for (int e : o) put(out, q[e], nn[e], h, (k + (e >= 2)) * 4.f, sv[e] * 60.f, J, Wt);
            }
        }
        return;
    }
    const float step = 1.5f * r0; const int nb = std::max(1, (int)(Lr / step));   // a three-strand braid: beads turning left / right
    for (int b = 0; b < nb; b++) {
        const float sv = (b + 0.5f) * step; float c[3], T[3], X[3], Y[3]; at(sv, c, T); frame(T, X, Y);
        const float r = radius(sv), sideOff = ((b % 3) - 1) * 0.3f * r; for (int k = 0; k < 3; k++) c[k] += X[k] * sideOff;
        const bool band = tied(sv); const float hl = band ? 0.45f * step : 0.62f * step; const int Sg = band ? 2 : 5;
        auto pt = [&](int i, int k, float* q, float* nn) {
            const float ang = 6.2831853f * k / R, f = (float)i / Sg, along = (f - 0.5f) * 2.f * hl, bulge = band ? 1.08f : sinf(3.14159f * fmaxf(0.1f, fminf(0.9f, f)));
            for (int q2 = 0; q2 < 3; q2++) { nn[q2] = X[q2] * cosf(ang) + Y[q2] * sinf(ang); q[q2] = c[q2] + T[q2] * along + nn[q2] * r * bulge; }
        };
        for (int i = 0; i < Sg; i++) for (int k = 0; k < R; k++) {
            float q[4][3], nn[4][3]; pt(i, k, q[0], nn[0]); pt(i + 1, k, q[1], nn[1]); pt(i + 1, k + 1, q[2], nn[2]); pt(i, k + 1, q[3], nn[3]);
            const int o[6] = {0, 1, 2, 0, 2, 3};
            for (int e : o) put(out, q[e], nn[e], band ? -1.f : -0.5f, (k + (e >= 2)) * 3.f, (b * Sg + i + (e == 1 || e == 2)) * 2.f, J, Wt);
        }
    }
}
// DEV330: hair-card / MakeHuman models: 0 none, 1 the long card beard, 2 viking beard, 3 Sigmund, 4 scruffy, 5 faun, 6 viking moustache
static const char* const kAssetFile[21] = {nullptr, "beard.mphair", "beard_viking.mphair", "beard_sigmund.mphair", "beard_scruffy.mphair", "beard_faun.mphair", "moustache_viking.mphair",
    "hair_fashion_1.mphair", "hair_fashion_2.mphair", "hair_fashion_3.mphair", "hair_fashion_4.mphair", "hair_fashion_5.mphair", "hair_fashion_6.mphair", "hair_fashion_7.mphair",
    "hair_fashion_8.mphair", "hair_fashion_9.mphair", "hair_fashion_10.mphair", "hair_fashion_11.mphair", "hair_fashion_12.mphair", "hair_fashion_13.mphair", "hair_fashion_14.mphair"};   // DEV331: 7.. the hair models
struct Asset { bool tried; uint32_t anchor; std::vector<IV> v; std::vector<uint32_t> idx; GLuint tex; };
static Asset s_as[21];
static Asset* asset(int k) {   // loaded once (GL thread: the texture is uploaded here); nullptr when missing
    if (k <= 0 || k > 20) return nullptr; Asset& a = s_as[k]; if (a.tried) return a.v.empty() ? nullptr : &a; a.tried = true;
    char p[600], n[96]; snprintf(n, sizeof n, "ragnarock/%s", kAssetFile[k]); root_path(p, sizeof p, n); FILE* f = fopen(p, "rb");
    if (!f) { LOG("MPVR_LOOK_DEV330: model %s missing", p); return nullptr; }
    char mg[8]; uint32_t h[5] = {0, 0, 0, 0, 0}; bool ok = fread(mg, 1, 8, f) == 8 && (!memcmp(mg, "MPHAIR01", 8) || !memcmp(mg, "MPHAIR02", 8));
    const size_t nh = ok && mg[7] == '2' ? 5 : 4;
    if (ok) ok = fread(h, 4, nh, f) == nh;
    ok = ok && h[0] && h[0] < 200000 && h[1] && h[1] < 600000 && h[1] % 3 == 0 && h[2] && h[2] <= 2048 && h[3] && h[3] <= 2048;
    std::vector<uint8_t> tex;
    if (ok) { a.v.resize(h[0]); a.idx.resize(h[1]); tex.resize(size_t(h[2]) * h[3] * 4);
        ok = fread(a.v.data(), sizeof(IV), h[0], f) == h[0] && fread(a.idx.data(), 4, h[1], f) == h[1] && fread(tex.data(), 1, tex.size(), f) == tex.size(); }
    fclose(f);
    if (ok) for (uint32_t i : a.idx) if (i >= h[0]) ok = false;
    if (!ok) { a.v.clear(); a.idx.clear(); LOG("MPVR_LOOK_DEV330: model %s is damaged", p); return nullptr; }
    a.anchor = nh == 5 ? h[4] : 0;
    GLint pTex, pAct, pUnpack, pPbo; glGetIntegerv(GL_ACTIVE_TEXTURE, &pAct); glActiveTexture(GL_TEXTURE1); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &pUnpack); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pPbo); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGenTextures(1, &a.tex); glBindTexture(GL_TEXTURE_2D, a.tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h[2], h[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, pTex); glActiveTexture(pAct); glPixelStorei(GL_UNPACK_ALIGNMENT, pUnpack); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pPbo);
    LOG("MPVR_LOOK_DEV330: model %s: %u triangles, %u x %u texture, anchor %s", kAssetFile[k], h[1] / 3, h[2], h[3], a.anchor == 2 ? "head top" : a.anchor ? "upper lip" : "chin");
    return &a;
}
// the head's vertices in 1 cm cells (pushing a model out of the face)
static void grid_build() {
    if (!s_gridHead.empty() || s_v.empty()) return;
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f}; for (auto& v : s_v) for (int k = 0; k < 3; k++) { lo[k] = fminf(lo[k], v.p[k]); hi[k] = fmaxf(hi[k], v.p[k]); }
    for (int k = 0; k < 3; k++) { s_g0[k] = lo[k] - 0.03f; s_gn[k] = (int)((hi[k] - lo[k] + 0.06f) / 0.01f) + 1; }
    s_gridHead.assign(size_t(s_gn[0]) * s_gn[1] * s_gn[2], -1); s_gridNext.assign(s_v.size(), -1);
    for (size_t i = 0; i < s_v.size(); i++) { int c[3]; for (int k = 0; k < 3; k++) c[k] = std::max(0, std::min(s_gn[k] - 1, (int)((s_v[i].p[k] - s_g0[k]) / 0.01f)));
        const size_t id = (size_t(c[2]) * s_gn[1] + c[1]) * s_gn[0] + c[0]; s_gridNext[i] = s_gridHead[id]; s_gridHead[id] = (int)i; }
}
static void push_out(float p[3], float gap) {   // nearest head vertex within 2 cm: never closer to the skin than gap along its normal
    int c[3]; for (int k = 0; k < 3; k++) c[k] = (int)floorf((p[k] - s_g0[k]) / 0.01f);
    int best = -1; float bd = 0.02f * 0.02f;
    for (int dz = -2; dz <= 2; dz++) for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) {
        const int x = c[0] + dx, y = c[1] + dy, z = c[2] + dz; if (x < 0 || y < 0 || z < 0 || x >= s_gn[0] || y >= s_gn[1] || z >= s_gn[2]) continue;
        for (int i = s_gridHead[(size_t(z) * s_gn[1] + y) * s_gn[0] + x]; i >= 0; i = s_gridNext[i]) {
            float d2 = 0.f; for (int k = 0; k < 3; k++) { const float d = p[k] - s_v[i].p[k]; d2 += d * d; } if (d2 < bd) { bd = d2; best = i; }
        }
    }
    if (best < 0) return; const HV& v = s_v[best];
    const float d = (p[0] - v.p[0]) * v.n[0] + (p[1] - v.p[1]) * v.n[1] + (p[2] - v.p[2]) * v.n[2];
    if (d < gap) for (int k = 0; k < 3; k++) p[k] += v.n[k] * (gap - d);
}
// a model placed: anchor (chin / upper lip) + offset, size, tilt (+ = the tip forward), turned 180; layer 1 = 2.5 mm further out (volume)
static void place_asset(std::vector<uint8_t>& out, const Asset& a, const float off[3], float sc, float tiltDeg, bool flip, int layers, float gap = 0.0015f) {
    const auto& m = s_lm; const uint8_t J[4] = {m.head, 0, 0, 0}, Wt[4] = {255, 0, 0, 0}; const float t = tiltDeg * 0.0174533f, ct = cosf(t), st = sinf(t);
    const float A[3] = {m.x0 + off[0], (a.anchor == 2 ? m.yMax : a.anchor ? m.mouthY + 0.012f : m.chinY + 0.012f) + off[1], (a.anchor == 2 ? m.zMid : a.anchor ? m.lipZ + 0.014f : m.chinZ - 0.004f) + off[2]};
    if (a.anchor == 2) sc *= m.headW;   // DEV331: hair models are in head widths
    grid_build();
    std::vector<float> P(a.v.size() * 3);
    for (size_t i = 0; i < a.v.size(); i++) {
        const IV& v = a.v[i]; const float x = flip ? -v.p[0] : v.p[0], z = flip ? -v.p[2] : v.p[2];
        float* p = &P[i * 3]; p[0] = A[0] + x * sc; p[1] = A[1] + (v.p[1] * ct - z * st) * sc; p[2] = A[2] + (v.p[1] * st + z * ct) * sc;
        push_out(p, gap);   // DEV334: the moustache may go back into the lip
    }
    for (int L = 0; L < layers; L++) for (uint32_t i : a.idx) {
        const IV& v = a.v[i]; float p[3] = {P[i * 3], P[i * 3 + 1], P[i * 3 + 2]}, n[3];
        const float nx = flip ? -v.n[0] : v.n[0], nz = flip ? -v.n[2] : v.n[2]; n[0] = nx; n[1] = v.n[1] * ct - nz * st; n[2] = v.n[1] * st + nz * ct;
        if (L) { const float r[3] = {p[0] - m.x0, 0.f, p[2] - m.cz}; const float l = sqrtf(r[0] * r[0] + r[2] * r[2]) + 1e-6f; p[0] += r[0] / l * 0.0025f; p[2] += r[2] / l * 0.0025f; p[1] -= 0.001f; }
        put(out, p, n, L ? -0.18f : -0.2f, v.uv[0], v.uv[1], J, Wt);
    }
}
static void eyes(std::vector<uint8_t>& out) {   // DEV330: two simple eyeballs in the sockets, looking forward (+Z); the iris colour is a uniform
    const auto& m = s_lm; const uint8_t J[4] = {m.head, 0, 0, 0}, Wt[4] = {255, 0, 0, 0};
    const float r = 0.0125f * g_hbEyeSize * 0.01f; const int R = 14, S = 10;
    for (int side = -1; side <= 1; side += 2) {
        const float rz = 0.6f * r, C[3] = {m.x0 + side * m.eyeX, m.eyeY, m.eyeZ - 0.001f - rz + g_hbEyeDepth * 0.001f};   // DEV332: flattened, its front never past the socket
        auto pt = [&](int i, int k, float* p, float* n, float* d) {
            const float th = 3.14159265f * i / S, ph = 6.2831853f * k / R;   // th from the front (+Z)
            n[0] = sinf(th) * cosf(ph); n[1] = sinf(th) * sinf(ph); n[2] = cosf(th); for (int q = 0; q < 3; q++) p[q] = C[q] + n[q] * (q == 2 ? rz : r); *d = th / 1.5707963f;
        };
        for (int i = 0; i < S; i++) for (int k = 0; k < R; k++) {
            float p[4][3], n[4][3], d[4]; pt(i, k, p[0], n[0], &d[0]); pt(i + 1, k, p[1], n[1], &d[1]); pt(i + 1, k + 1, p[2], n[2], &d[2]); pt(i, k + 1, p[3], n[3], &d[3]);
            const int o[6] = {0, 1, 2, 0, 2, 3}; for (int e : o) put(out, p[e], n[e], -0.06f, d[e], 0.f, J, Wt);
        }
    }
}
static void expression() {   // DEV330: brows down and together, lids lowered, nose scrunched, mouth corners down (rage: the lips apart); the dancer's own VBO
    const int ex = std::max(0, std::min(4, (int)(g_hbExpr + 0.5f))); if ((float)ex == s_exprShown || s_orig.empty() || !g_vbo) return;
    static const float kK[5] = {0.f, 0.4f, 0.65f, 0.85f, 1.f}; const float k = kK[ex]; const auto& m = s_lm; const float browC = m.eyeY + 0.019f;
    GLint pArr; glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glBindBuffer(GL_ARRAY_BUFFER, g_vbo); int moved = 0;
    for (const HV& v : s_v) {
        if (v.p[2] < m.cz + 0.035f) continue;
        const float u = fabsf(v.dx), y = v.p[1], sg = v.dx < 0.f ? -1.f : 1.f; float d[3] = {0.f, 0.f, 0.f};
        const float wb = (1.f - ss(0.004f, 0.05f, u)) * (1.f - ss(0.f, 0.017f, fabsf(y - browC)));
        d[1] -= k * 0.0055f * wb; d[0] -= sg * k * 0.0028f * wb; d[2] += k * 0.0015f * wb;
        const float wn = (1.f - ss(0.f, 0.012f, u)) * (1.f - ss(0.f, 0.012f, fabsf(y - (m.eyeY - 0.008f)))); d[1] += k * 0.0012f * wn;
        const float wl = (1.f - ss(0.012f, 0.022f, fabsf(u - m.eyeX))) * (1.f - ss(0.f, 0.006f, fabsf(y - (m.eyeY + 0.008f)))); d[1] -= k * 0.0018f * wl;
        const float wc = ss(0.012f, 0.024f, u) * (1.f - ss(0.03f, 0.04f, u)) * (1.f - ss(0.f, 0.01f, fabsf(y - m.mouthY))); d[1] -= k * 0.003f * wc;
        if (ex == 4) { const float wo = (1.f - ss(0.f, 0.025f, u)) * (1.f - ss(0.f, 0.008f, fabsf(y - (m.mouthY - 0.008f)))); d[1] -= 0.003f * wo;
                       const float wu = (1.f - ss(0.f, 0.02f, u)) * (1.f - ss(0.f, 0.005f, fabsf(y - (m.mouthY + 0.006f)))); d[1] += 0.0015f * wu; }
        if (fabsf(d[0]) + fabsf(d[1]) + fabsf(d[2]) < 1e-6f && s_exprShown == 0.f) continue;
        float p[3]; memcpy(p, s_orig.data() + size_t(v.vi) * kVert, 12); for (int q = 0; q < 3; q++) p[q] += d[q];
        glBufferSubData(GL_ARRAY_BUFFER, (GLintptr)(size_t(v.vi) * kVert), 12, p); moved++;
    }
    glBindBuffer(GL_ARRAY_BUFFER, pArr); s_exprShown = (float)ex;
    LOG("MPVR_LOOK_DEV330: expression %d (%d face vertices moved)", ex, moved);
}
struct DrawR { int first, count, tint, dens; GLuint tex; };   // tint 0 hair, 1 beard, 2 eyes; dens 0 hair, 1 beard, 2 moustache
static std::vector<DrawR> s_draws;
static void mark(std::vector<uint8_t>& out, int& from, int tint, int dens, GLuint tex) { const int n = (int)(out.size() / 36); if (n > from) s_draws.push_back({from, n - from, tint, dens, tex}); from = n; }
static void build() {
    std::vector<uint8_t> out; out.reserve(4u << 20); s_draws.clear(); int from = 0;
    const int hs = (int)(g_hbHair + 0.5f), bs = (int)(g_hbBeard + 0.5f); const auto& m = s_lm;
    // ---- hair ----
    if (hs > 0 || g_hbBraid > 0.5f) {   // DEV332: the braid with any hair (or none)
        const float topW = hs == 4 ? 0.028f : hs == 7 ? 0.06f : 0.045f, top = g_hbTop * 0.01f, side = g_hbSides * 0.001f;
        std::vector<float> W(s_v.size(), 0.f), Lh(s_v.size(), 0.f); std::vector<uint8_t> isTop(s_v.size(), 0); float lmax = 0.f;
        for (size_t i = 0; i < s_v.size(); i++) {
            const HV& v = s_v[i]; const float hl = hair_line(v.a); W[i] = ss(hl - 0.004f, hl + 0.006f, v.p[1]);
            isTop[i] = fabsf(v.dx) < topW && v.a < 150.f && v.p[1] > m.noseY + 0.06f;
            const float strip = isTop[i] ? 1.f - ss(topW * 0.6f, topW, fabsf(v.dx)) : 0.f;
            float L = side;
            if (hs == 2 || hs == 5) L = top;   // SHORT, LONG: all of it
            else if (hs == 3 || hs == 4 || hs == 7) L = side + (top - side) * strip;   // RAGNAR, MOHAWK, TECHNO VIKING: the top strip
            if (hs == 3) L *= 1.f - 0.35f * (fabsf(v.dx) / topW) * strip;   // the braided ridge is fullest in the middle
            Lh[i] = L * W[i]; lmax = fmaxf(lmax, L);
        }
        // DEV329: simple hair: the layer on the skin is a solid combed cap where the hair is 6 mm or longer (stubble elsewhere), then few strand shells
        const int ns = std::max(2, std::min(6, 2 + (int)(lmax * 60.f)));
        if (hs > 0) shells(out, W, ns, hs == 1 || hs == 6 ? 900.f : 700.f, [&](const HV& v, uint32_t i, float f, float* p) {
            const float L = Lh[i], cap = hs == 4 && isTop[i] ? L : hs == 7 ? 0.012f : 0.025f, o = fminf(L, cap) * (f > 0.f ? f : fminf(0.6f, 0.004f / fmaxf(L, 0.004f))), ex = fmaxf(0.f, L - cap) * powf(f, 1.2f);
            for (int k = 0; k < 3; k++) p[k] = v.p[k] + v.n[k] * (0.0006f + o);
            if (isTop[i] && hs != 5) { p[2] -= ex * 0.8f; p[1] -= ex * 0.2f; }   // combed back
            else if (hs == 5 && isTop[i]) { p[2] -= ex * 0.6f; p[1] -= ex * 0.4f; }
            else p[1] -= ex;   // hangs down
            return f > 0.f ? f : L >= 0.006f ? -0.5f : 0.f;
        });
        if (g_hbBraid > 0.5f) braid(out, g_hbBraid * 0.01f, g_hbWrap > 0.5f);
    }
    if (g_hbPtLen > 0.5f) {   // DEV329: the ponytail from the back of the head (any hair style)
        const float y = m.noseY + 0.05f + g_hbPtY * 0.01f, bz = back_z(y), a = g_hbPtAng * 0.0174533f;
        const float S[3] = {m.x0 + g_hbPtX * 0.01f, y, (std::isfinite(bz) ? bz : m.cz - 0.1f) + 0.004f}, D[3] = {0.f, sinf(a), -cosf(a)};
        tail(out, S, D, g_hbPtLen * 0.01f, g_hbPtThick * 0.005f, g_hbPtDroop * 0.3f, g_hbPtBraid > 0.5f, g_hbWrap > 0.5f ? 1 : 0, true);
    }
    if (const Asset* a = asset(g_hbHModel > 0.5f ? 6 + (int)(g_hbHModel + 0.5f) : 0)) { const float off[3] = {0.f, g_hbHY * 0.01f, g_hbHZ * 0.01f}; place_asset(out, *a, off, g_hbHScale * 0.01f, 0.f, false, 1); }   // DEV331: a hair model
    mark(out, from, 0, 0, s_as[g_hbHModel > 0.5f ? 6 + (int)(g_hbHModel + 0.5f) : 0].tex);
    // ---- beard and moustache ----
    if (bs > 0 && bs != 6) {
        std::vector<float> W(s_v.size(), 0.f), Lb(s_v.size(), 0.f);
        for (size_t i = 0; i < s_v.size(); i++) { float lm; W[i] = beard_w(s_v[i], bs, g_hbSide, g_hbNeck, &lm); Lb[i] = g_hbBeardLen * 0.01f * lm * W[i]; }
        const int ns = std::max(2, std::min(18, 2 + (int)(g_hbBeardLen * 1.2f)));
        shells(out, W, ns, 900.f, [&](const HV& v, uint32_t i, float f, float* p) {
            const float L = Lb[i], o = fminf(L, 0.012f) * f, hang = fmaxf(0.f, L - 0.012f) * powf(f, 1.25f) * (0.35f + 0.65f * (1.f - ss(m.chinY + 0.015f, m.mouthY, v.p[1])));
            for (int k = 0; k < 3; k++) p[k] = v.p[k] + v.n[k] * (0.0006f + o);
            p[1] -= hang; p[2] += hang * 0.18f * (1.f - ss(30.f, 80.f, v.a));   // it falls from the chin, in front of the neck
            return f;
        });
    }
    if (g_hbBbLen > 0.5f) {   // DEV329: the braid on the beard, from the chin down (hair ties along it)
        const float S[3] = {m.x0, m.chinY + 0.004f + g_hbBbY * 0.01f, m.chinZ - 0.006f + g_hbBbZ * 0.01f}, D[3] = {0.f, -0.99f, 0.12f};
        tail(out, S, D, g_hbBbLen * 0.01f, g_hbBbThick * 0.005f, 0.f, true, 2, false);
    }
    mark(out, from, 1, 1, 0);
    if (g_hbMoustLen > 0.05f) {
        std::vector<float> W(s_v.size(), 0.f); for (size_t i = 0; i < s_v.size(); i++) W[i] = moust_w(s_v[i]);
        const float L = g_hbMoustLen * 0.01f; const int ns = std::max(3, std::min(10, 3 + (int)(g_hbMoustLen * 2.f)));
        shells(out, W, ns, 900.f, [&](const HV& v, uint32_t i, float f, float* p) {
            const float l = L * W[i], o = fminf(l, 0.006f) * f, d = fmaxf(0.f, l - 0.006f) * f * 0.9f;
            for (int k = 0; k < 3; k++) p[k] = v.p[k] + v.n[k] * (0.0006f + o);
            p[1] -= d;
            return f;
        });
    }
    mark(out, from, 1, 2, 0);
    {   // DEV330: the beard model (style 6 = the card beard of DEV329) and the moustache model
        const int ba = g_hbBAsset > 0.5f ? (int)(g_hbBAsset + 0.5f) : bs == 6 ? 1 : 0;
        if (const Asset* a = asset(ba)) { const float off[3] = {g_hbImpX * 0.01f, g_hbImpY * 0.01f, g_hbImpZ * 0.01f}; place_asset(out, *a, off, g_hbImpScale * 0.01f, g_hbImpTilt, g_hbImpFlip > 0.5f, g_hbLayers > 0.5f ? 2 : 1); mark(out, from, 1, 1, a->tex); }
        if (const Asset* a = asset(g_hbMAsset > 0.5f ? 6 : 0)) { const float off[3] = {0.f, g_hbMY * 0.01f, g_hbMZ * 0.01f}; place_asset(out, *a, off, g_hbMScale * 0.01f, 0.f, false, g_hbLayers > 0.5f ? 2 : 1, fminf(0.0015f, 0.0015f + g_hbMZ * 0.01f)); mark(out, from, 1, 2, a->tex); }
    }
    if (g_hbEye > 0.5f) { eyes(out); mark(out, from, 2, 0, 0); }
    s_nHair = s_nBeard = 0; for (auto& d : s_draws) s_nHair += d.count;
    glBindVertexArray(s_vao); glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)std::max<size_t>(36, out.size()), out.empty() ? nullptr : out.data(), GL_STATIC_DRAW);
    LOG("MPVR_LOOK_DEV330 / MPVR_HAIRMODEL_DEV331 %.0f: rebuilt:", g_hbHModel); LOG("MPVR_LOOK_DEV330: rebuilt: hair %d, beard %d (model %.0f), moustache %.1f cm (model %.0f), eyes %.0f: %d triangles in %zu draws", hs, bs, g_hbBAsset, g_hbMoustLen, g_hbMAsset, g_hbEye, s_nHair / 3, s_draws.size());
}
static bool gl_init() {
    if (s_prog) return true; if (s_glFailed || !s_lm.ok) return false;
    const char* vs = R"(#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aT; layout(location=3) in uvec4 aJ; layout(location=4) in vec4 aW;
uniform mat4 uVP, uM; uniform vec4 uB[192]; out vec2 vT; out vec3 vN; out float vH;
vec3 sk(uint j, vec4 p){ int i=int(j)*3; return vec3(dot(uB[i],p),dot(uB[i+1],p),dot(uB[i+2],p)); }
void main(){ vec4 p=vec4(aP,1.0), n=vec4(aN.xyz,0.0);
  vec3 q=sk(aJ.x,p)*aW.x+sk(aJ.y,p)*aW.y+sk(aJ.z,p)*aW.z+sk(aJ.w,p)*aW.w;
  vec3 m=sk(aJ.x,n)*aW.x+sk(aJ.y,n)*aW.y+sk(aJ.z,n)*aW.z+sk(aJ.w,n)*aW.w;
  vT=aT; vH=aN.w; vN=normalize(mat3(uM)*m); gl_Position=uVP*(uM*vec4(q,1.0)); })";
    const char* fs = R"(#version 300 es
precision highp float; in vec2 vT; in vec3 vN; in float vH; uniform sampler2D uNoise, uImp; uniform float uBright, uDens; uniform vec3 uTint; out vec4 o;
void main(){ vec3 n=normalize(vN); float sh=0.55+0.45*clamp(n.y*0.5+0.5,0.0,1.0); vec3 c=uTint;
  if(vH>-0.1 && vH<-0.03){ float d=vT.x; if(d<0.12) c=vec3(0.02); else if(d<0.30) c=uTint*(0.55+0.45*(d-0.12)/0.18)*(d>0.27?0.6:1.0); else c=vec3(0.86,0.84,0.80); o=vec4(c*sh*uBright,1.0); return; }
  if(vH>-0.3 && vH<-0.1){ vec4 t=texture(uImp,vT); if(t.a<0.22+(1.0-uDens)*0.5) discard; o=vec4(min(uTint*clamp(dot(t.rgb,vec3(0.333))*2.6,0.3,1.3),vec3(1.0))*sh*uBright,1.0); return; }
  vec2 nz=texelFetch(uNoise, ivec2(floor(vT)) & 63, 0).rg;
  if(vH<-0.75){ c=vec3(0.11,0.085,0.07)*(0.8+0.2*nz.r); }
  else if(vH<-0.25){ c*=0.6+0.4*nz.r; }
  else { vec2 q=fract(vT)-0.5;
    if(vH<0.02){ if(nz.g>0.55*uDens) discard; c*=0.5; }
    else { if(nz.g>uDens || nz.r<vH) discard; float rad=0.5*(1.0-vH/max(nz.r,0.05))+0.1; if(dot(q,q)>rad*rad) discard; c*=0.55+0.45*vH; } }
  o=vec4(min(c,vec3(1.0))*sh*uBright,1.0); })";
    GLuint a = compile(GL_VERTEX_SHADER, vs), b = compile(GL_FRAGMENT_SHADER, fs);
    if (!a || !b) { if (a) glDeleteShader(a); if (b) glDeleteShader(b); s_glFailed = true; LOG("MPVR_HAIR_DEV328: shader failed"); return false; }
    GLuint p = glCreateProgram(); glAttachShader(p, a); glAttachShader(p, b); glLinkProgram(p); glDeleteShader(a); glDeleteShader(b);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { glDeleteProgram(p); s_glFailed = true; LOG("MPVR_HAIR_DEV328: shader link failed"); return false; }
    s_prog = p; h_vp = glGetUniformLocation(p, "uVP"); h_m = glGetUniformLocation(p, "uM"); h_b = glGetUniformLocation(p, "uB"); h_bright = glGetUniformLocation(p, "uBright");
    h_noise = glGetUniformLocation(p, "uNoise"); h_tint = glGetUniformLocation(p, "uTint"); h_dens = glGetUniformLocation(p, "uDens"); h_imp = glGetUniformLocation(p, "uImp");
    GLint pVao, pArr, pTex, pUnpack, pPbo; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr); glGetIntegerv(GL_TEXTURE_BINDING_2D, &pTex);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &pUnpack); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pPbo);
    glGenVertexArrays(1, &s_vao); glBindVertexArray(s_vao); glGenBuffers(1, &s_vbo); glBindBuffer(GL_ARRAY_BUFFER, s_vbo); glBufferData(GL_ARRAY_BUFFER, 36, nullptr, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, kVert, (const void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 4, GL_SHORT, GL_TRUE, kVert, (const void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, kVert, (const void*)20);
    glEnableVertexAttribArray(3); glVertexAttribIPointer(3, 4, GL_UNSIGNED_BYTE, kVert, (const void*)28);
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_TRUE, kVert, (const void*)32);
    uint8_t nzb[64 * 64 * 2]; uint32_t sd = 0x2468aceu; for (auto& c : nzb) { sd = sd * 1664525u + 1013904223u; c = (uint8_t)(sd >> 24); }   // strand height (r), density pick (g)
    glGenTextures(1, &s_noise); glBindTexture(GL_TEXTURE_2D, s_noise); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG8, 64, 64, 0, GL_RG, GL_UNSIGNED_BYTE, nzb);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, pTex); glPixelStorei(GL_UNPACK_ALIGNMENT, pUnpack); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pPbo); glBindVertexArray(pVao); glBindBuffer(GL_ARRAY_BUFFER, pArr);
    LOG("MPVR_HAIR_DEV328: editor ready (MPVR_HAIR_DEV329 tails, MPVR_LOOK_DEV330 looks)");
    return true;
}
static const float kEyeTint[6][3] = {{0.f, 0.f, 0.f}, {0.25f, 0.45f, 0.75f}, {0.30f, 0.55f, 0.30f}, {0.38f, 0.22f, 0.10f}, {0.50f, 0.55f, 0.58f}, {0.12f, 0.08f, 0.05f}};
static void draw(const float* vp) {   // after the dancer's own draw, same pose palette; texture unit 0 is put back by the caller
    if (!gl_init()) return;
    expression();   // DEV330
    const float key[40] = {g_hbBeard, g_hbBeardLen, g_hbMoustLen, g_hbSide, g_hbNeck, g_hbHair, g_hbTop, g_hbSides, g_hbBraid, g_hbWrap,
                           g_hbPtLen, g_hbPtY, g_hbPtX, g_hbPtAng, g_hbPtDroop, g_hbPtThick, g_hbPtBraid, g_hbBbLen, g_hbBbY, g_hbBbZ, g_hbBbThick,
                           g_hbImpX, g_hbImpY, g_hbImpZ, g_hbImpScale, g_hbImpTilt, g_hbImpFlip, g_hbBAsset, g_hbMAsset, g_hbMScale, g_hbMY, g_hbEye > 0.5f ? 1.f : 0.f,
                           g_hbEyeSize, g_hbEyeDepth, g_hbLayers, g_hbMZ, g_hbHModel, g_hbHScale, g_hbHY, g_hbHZ};
    if (memcmp(key, s_key, sizeof key)) { memcpy(s_key, key, sizeof key); build(); }
    if (s_draws.empty()) return;
    glUseProgram(s_prog); glBindVertexArray(s_vao); glBindTexture(GL_TEXTURE_2D, s_noise);
    glUniformMatrix4fv(h_vp, 1, GL_FALSE, vp); glUniformMatrix4fv(h_m, 1, GL_FALSE, g_model); glUniform4fv(h_b, (GLsizei)g_h.nBones * 3, g_pal);
    glUniform1f(h_bright, std::max(0.1f, std::min(2.f, g_rdBright))); glUniform1i(h_noise, 0); glUniform1i(h_imp, 1);
    const float* tc[3] = {kTint[std::max(0, std::min(11, (int)(g_hbHairCol + 0.5f)))], kTint[std::max(0, std::min(11, (int)(g_hbBeardCol + 0.5f)))], kEyeTint[std::max(0, std::min(5, (int)(g_hbEye + 0.5f)))]};
    const float dn[3] = {0.9f, g_hbDens * 0.01f, g_hbMDens * 0.01f};
    GLint pAct, p1; glGetIntegerv(GL_ACTIVE_TEXTURE, &pAct); glActiveTexture(GL_TEXTURE1); glGetIntegerv(GL_TEXTURE_BINDING_2D, &p1); glActiveTexture(pAct);
    for (const auto& d : s_draws) {
        if (d.tex) { glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, d.tex); glActiveTexture(pAct); }
        glUniform3f(h_tint, tc[d.tint][0], tc[d.tint][1], tc[d.tint][2]); glUniform1f(h_dens, std::max(0.1f, std::min(1.f, dn[d.dens])));
        glDrawArrays(GL_TRIANGLES, d.first, d.count);
    }
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, p1); glActiveTexture(pAct);
}
}   // namespace hair
