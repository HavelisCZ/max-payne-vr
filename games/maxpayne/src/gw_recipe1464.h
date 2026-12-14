/* MPVR_GW_FROM_GAME_DEV1464: the game weapons (gb gd gi gc gs gq gz gy gj) are not in the APK any more. Each is made on the Quest
   from the player's own game (its model data/database/weapons/<w>/<w>_lod0.kf2 and its textures, read by the game's R_File from
   its own archive) and our recipe ragnarock/<tag>_recipe.bin (patch/gamewpn/make_recipe.py: our transform, our own vertices -
   magazine, well, bores - our alpha plane and rows, the part data). The result is cached in <root>/mpvr_fromgame/<tag>_512.mphair
   (made again when the recipe is newer). The loaders open the file gw_file1464 names: the made one, else an old copy in ragnarock.
   Log MPVR_GW_FROM_GAME_DEV1464. Included at the top of mpvr_gb.h. */
#pragma once
#include <sys/stat.h>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_TGA
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#include "stb_image1464.h"
namespace gw1464 {
static void* game_file(const std::string& rp, int& n) {   /* the game's own file through R_File (its archive or its loose file) */
    static void** inst = (void**)dlsym(g_lib, "File");
    static int (*f_size)(void*, const char*) = (int (*)(void*, const char*))dlsym(g_lib, "_ZN6R_File4sizeEPKc");
    static bool (*f_exists)(void*, const char*) = (bool (*)(void*, const char*))dlsym(g_lib, "_ZN6R_File6existsEPKc");
    static char* (*f_load)(void*, const char*, unsigned) = (char* (*)(void*, const char*, unsigned))dlsym(g_lib, "_ZN6R_File4loadEPKcj");
    n = 0; if (!inst || !*inst || !f_size || !f_exists || !f_load) return nullptr;
    std::string a = rp; for (char& c : a) if (c == '\\') c = '/';
    std::string lo = a; for (char& c : lo) c = (char)tolower((unsigned char)c);
    const std::string tries[6] = {a, lo, a.compare(0, 5, "data/") == 0 ? a.substr(5) : a, lo.compare(0, 5, "data/") == 0 ? lo.substr(5) : lo, rp, ""};
    for (int i = 0; i < 5; i++) { const char* p = tries[i].c_str(); if (!f_exists(*inst, p)) continue; const int s = f_size(*inst, p); if (s <= 0 || s > 32 * 1024 * 1024) continue;
        char* d = f_load(*inst, p, (unsigned)-1); if (!d) continue; n = s; static int told; if (told < 30) { told++; LOG("MPVR_GW_FROM_GAME_DEV1464: game file %s (%d bytes)", p, s); } return d; }
    LOG("MPVR_GW_FROM_GAME_DEV1464: game file %s NOT FOUND", a.c_str()); return nullptr; }
static void game_free(void* d) { static void** inst = (void**)dlsym(g_lib, "File"); static void (*f_free)(void*, char*) = (void (*)(void*, char*))dlsym(g_lib, "_ZN6R_File4freeEPc"); if (d && inst && *inst && f_free) f_free(*inst, (char*)d); }
/* ---- the kf2 model (ammo_model/kf2.py + bake.py) */
struct Mesh { std::string name; std::vector<float> pos, nrm, uv; };
struct Node { std::string par; float R[9], t[3]; };
struct Rd { const uint8_t* b; size_t o, n; bool bad = false;
    bool need(size_t k) { if (o + k > n) { bad = true; return false; } return true; }
    double tok(std::string* s = nullptr, float* m12 = nullptr) { if (!need(1)) return 0; const uint8_t t = b[o++];
        switch (t) { case 0x14: case 0x11: case 0x0e: if (!need(1)) return 0; return b[o++];
            case 0x12: case 0x10: { if (!need(2)) return 0; uint16_t v; memcpy(&v, b + o, 2); o += 2; return v; }
            case 0x09: { if (!need(4)) return 0; float v; memcpy(&v, b + o, 4); o += 4; return v; }
            case 0x0d: { const int k = (int)tok(); if (bad || !need((size_t)k)) return 0; if (s) s->assign((const char*)b + o, (size_t)k); o += (size_t)k; return k; }
            case 0x1a: { if (!need(48)) return 0; if (m12) memcpy(m12, b + o, 48); o += 48; return 12; }
            default: bad = true; return 0; } }
    void floats(std::vector<float>& v, size_t k) { if (!need(k * 4)) return; v.resize(k); memcpy(v.data(), b + o, k * 4); o += k * 4; } };
static bool kf2_load(const uint8_t* b, size_t n, std::vector<Mesh>& meshes, std::map<std::string, Node>& nodes) {
    std::vector<Mesh> all; int cur = -1;
    struct W { static void walk(const uint8_t* b, size_t off, size_t end, std::vector<std::pair<int, std::pair<size_t, size_t>>>& out) {
        while (off + 13 <= end) { if (b[off] != 0x0c) return; uint16_t t; uint32_t size; memcpy(&t, b + off + 1, 2); memcpy(&size, b + off + 9, 4); if (size < 13 || off + size > end) return;
            out.push_back({t, {off, off + size}}); if (t == 5) walk(b, off + 13, off + size, out); off += size; } } };
    std::vector<std::pair<int, std::pair<size_t, size_t>>> ch; W::walk(b, 0, n, ch);
    for (auto& c : ch) { Rd r{b, c.second.first + 13, c.second.second}; const int t = c.first;
        if (t == 0) { std::string name, par, dummy; Node nd; float m[12] = {}; r.tok(&name); r.tok(&par); r.tok(&dummy, m); if (r.bad) continue;
            memcpy(nd.R, m, 36); memcpy(nd.t, m + 9, 12); nd.par = par; nodes[name] = nd; all.push_back(Mesh()); all.back().name = name; cur = (int)all.size() - 1; }
        else if (cur < 0) continue;
        else if (t == 6) { const int k = (int)r.tok(); r.floats(all[cur].pos, (size_t)k * 3); r.floats(all[cur].nrm, (size_t)k * 3); }
        else if (t == 14) { r.tok(); const int k = (int)r.tok(); std::vector<float> u; r.floats(u, (size_t)k * 3); if (!r.bad) { all[cur].uv.resize((size_t)k * 2); for (int i = 0; i < k; i++) { all[cur].uv[i * 2] = u[i * 3]; all[cur].uv[i * 2 + 1] = u[i * 3 + 1]; } } } }
    for (auto& m : all) if (!m.pos.empty()) meshes.push_back(m);
    return !meshes.empty(); }
static void world(const std::map<std::string, Node>& nodes, const std::string& name, double M[12], int depth = 0) {   /* row: M3 = R^T, then parent @ M */
    auto it = nodes.find(name); double L[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
    if (it != nodes.end()) { const Node& n = it->second; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) L[i * 3 + j] = n.R[j * 3 + i]; L[9] = n.t[0]; L[10] = n.t[1]; L[11] = n.t[2]; }
    if (it != nodes.end() && depth < 32 && !it->second.par.empty() && nodes.count(it->second.par)) { double P[12]; world(nodes, it->second.par, P, depth + 1);
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) M[i * 3 + j] = P[i * 3] * L[j] + P[i * 3 + 1] * L[3 + j] + P[i * 3 + 2] * L[6 + j];
        for (int i = 0; i < 3; i++) M[9 + i] = P[i * 3] * L[9] + P[i * 3 + 1] * L[10] + P[i * 3 + 2] * L[11] + P[9 + i]; }
    else memcpy(M, L, sizeof L); }
/* ---- PIL's bicubic resize (a = -0.5, 22-bit fixed point, horizontal then vertical, 8 bits between) */
static double cubic(double x) { const double a = -0.5; x = fabs(x); if (x < 1.0) return ((a + 2.0) * x - (a + 3.0)) * x * x + 1; if (x < 2.0) return (((x - 5) * x + 8) * x - 4) * a; return 0.0; }
static void coeffs(int in, int out, std::vector<int>& bnd, std::vector<int>& kk, int& ksize) {
    const double scale = (double)in / out; const double fs = scale < 1.0 ? 1.0 : scale; const double support = 2.0 * fs; ksize = (int)ceil(support) * 2 + 1;
    bnd.assign((size_t)out * 2, 0); kk.assign((size_t)out * ksize, 0); std::vector<double> k((size_t)ksize);
    for (int xx = 0; xx < out; xx++) { const double center = (xx + 0.5) * scale; const double ss = 1.0 / fs; int xmin = (int)(center - support + 0.5); if (xmin < 0) xmin = 0;
        int xmax = (int)(center + support + 0.5); if (xmax > in) xmax = in; xmax -= xmin; double ww = 0.0;
        for (int x = 0; x < xmax; x++) { const double w = cubic((x + xmin - center + 0.5) * ss); k[x] = w; ww += w; }
        for (int x = 0; x < xmax; x++) { const double w = ww != 0.0 ? k[x] / ww : k[x]; kk[(size_t)xx * ksize + x] = (int)(w < 0 ? (-0.5 + w * (1 << 22)) : (0.5 + w * (1 << 22))); }
        bnd[xx * 2] = xmin; bnd[xx * 2 + 1] = xmax; } }
static inline uint8_t clip8(long v) { v = (v + (1 << 21)) >> 22; return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }
static void resize(const uint8_t* src, int w, int h, int ow, int oh, std::vector<uint8_t>& out) {   /* RGB */
    std::vector<uint8_t> mid; const uint8_t* s = src; int cw = w;
    if (ow != w) { std::vector<int> b, k; int ks; coeffs(w, ow, b, k, ks); mid.resize((size_t)ow * h * 3);
        for (int y = 0; y < h; y++) for (int x = 0; x < ow; x++) for (int c = 0; c < 3; c++) { long ss = 0; for (int i = 0; i < b[x * 2 + 1]; i++) ss += (long)src[((size_t)y * w + b[x * 2] + i) * 3 + c] * k[(size_t)x * ks + i]; mid[((size_t)y * ow + x) * 3 + c] = clip8(ss); }
        s = mid.data(); cw = ow; }
    out.resize((size_t)ow * oh * 3);
    if (oh == h) { memcpy(out.data(), s, out.size()); return; }
    std::vector<int> b, k; int ks; coeffs(h, oh, b, k, ks);
    for (int y = 0; y < oh; y++) for (int x = 0; x < cw; x++) for (int c = 0; c < 3; c++) { long ss = 0; for (int i = 0; i < b[y * 2 + 1]; i++) ss += (long)s[((size_t)(b[y * 2] + i) * cw + x) * 3 + c] * k[(size_t)y * ks + i]; out[((size_t)y * ow + x) * 3 + c] = clip8(ss); } }
/* ---- the recipe -> <tag>_512.mphair */
struct In { const uint8_t* b; size_t o, n; bool bad = false;
    template <class T> T get() { T v{}; if (o + sizeof(T) > n) { bad = true; return v; } memcpy(&v, b + o, sizeof(T)); o += sizeof(T); return v; }
    std::string str() { const uint16_t k = get<uint16_t>(); if (bad || o + k > n) { bad = true; return std::string(); } std::string s((const char*)b + o, k); o += k; return s; } };
static bool read_all(const char* p, std::vector<uint8_t>& d) { FILE* f = fopen(p, "rb"); if (!f) return false; fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > 64 * 1024 * 1024) { fclose(f); return false; } d.resize((size_t)n); const bool ok = fread(d.data(), 1, d.size(), f) == d.size(); fclose(f); return ok; }
static bool make(const char* tag, const char* recipe, const char* out) {
    std::vector<uint8_t> rb; if (!read_all(recipe, rb) || rb.size() < 64 || memcmp(rb.data(), "MPGWRCP1", 8)) { LOG("MPVR_GW_FROM_GAME_DEV1464: %s: no recipe %s", tag, recipe); return false; }
    In in{rb.data(), 8, rb.size()}; const uint32_t nv = in.get<uint32_t>(), TW = in.get<uint32_t>(), TH = in.get<uint32_t>(), kind = in.get<uint32_t>(); float f9[9]; for (float& f : f9) f = in.get<float>();
    if (in.bad || !nv || nv > 400000 || TW < 64 || TW > 4096 || TH < 64 || TH > 8192) return false;
    const std::string kras = in.str(); const uint32_t ntx = in.get<uint32_t>(); std::vector<std::string> texs; for (uint32_t i = 0; i < ntx && i < 16; i++) texs.push_back(in.str());
    const uint32_t nm = in.get<uint32_t>(); std::vector<std::string> mnames; for (uint32_t i = 0; i < nm && i < 256; i++) mnames.push_back(in.str()); if (in.bad) return false;
    int kn = 0; void* kd = game_file(kras, kn); if (!kd) return false;
    std::vector<Mesh> meshes; std::map<std::string, Node> nodes; const bool kok = kf2_load((const uint8_t*)kd, (size_t)kn, meshes, nodes); game_free(kd);
    if (!kok) { LOG("MPVR_GW_FROM_GAME_DEV1464: %s: the game model %s did not read", tag, kras.c_str()); return false; }
    struct G { std::vector<float> P, N; const std::vector<float>* uv; }; std::vector<G> g(mnames.size());
    for (size_t mi = 0; mi < mnames.size(); mi++) { const Mesh* m = nullptr; for (auto& x : meshes) if (x.name == mnames[mi]) { m = &x; break; }
        if (!m) { LOG("MPVR_GW_FROM_GAME_DEV1464: %s: the game model has no part %s", tag, mnames[mi].c_str()); return false; }
        double M[12]; world(nodes, m->name, M); const size_t k = m->pos.size() / 3; g[mi].P.resize(k * 3); g[mi].N.resize(k * 3); g[mi].uv = &m->uv;
        for (size_t i = 0; i < k; i++) { const float* p = &m->pos[i * 3]; const float* q = &m->nrm[i * 3]; double n3[3]; double l = 0;
            for (int r = 0; r < 3; r++) { const double w = M[r * 3] * p[0] + M[r * 3 + 1] * p[1] + M[r * 3 + 2] * p[2] + M[9 + r]; g[mi].P[i * 3 + r] = (float)(w * f9[r] + f9[3 + r]);
                n3[r] = (M[r * 3] * q[0] + M[r * 3 + 1] * q[1] + M[r * 3 + 2] * q[2]) * f9[6 + r]; l += n3[r] * n3[r]; }
            l = sqrt(l) + 1e-12; for (int r = 0; r < 3; r++) g[mi].N[i * 3 + r] = (float)(n3[r] / l); } }
    std::vector<float> V((size_t)nv * 8); int fromGame = 0;
    for (uint32_t i = 0; i < nv && !in.bad; i++) { float* v = &V[(size_t)i * 8]; const uint8_t t = in.get<uint8_t>();
        if (t == 1) { const uint8_t mi = in.get<uint8_t>(); const uint16_t j = in.get<uint16_t>(); const int8_t ku = in.get<int8_t>(), kv = in.get<int8_t>(); const uint8_t tl = in.get<uint8_t>();
            if (mi >= g.size() || (size_t)j * 3 + 2 >= g[mi].P.size() || (size_t)j * 2 + 1 >= g[mi].uv->size()) { LOG("MPVR_GW_FROM_GAME_DEV1464: %s: the game model differs (part %d vertex %d)", tag, mi, j); return false; }
            memcpy(v, &g[mi].P[(size_t)j * 3], 12); memcpy(v + 3, &g[mi].N[(size_t)j * 3], 12); const float u = (*g[mi].uv)[(size_t)j * 2], w = (*g[mi].uv)[(size_t)j * 2 + 1];
            auto cl = [](float x, float hi) { return x < 0.f ? 0.f : x > hi ? hi : x; };
            if (kind == 0) { v[6] = u; v[7] = cl(w - kv, 0.999f) * 512.f / (float)TH; }
            else { v[6] = cl(u - ku, 1.999f) * 0.5f; v[7] = ((float)tl * 512.f + cl(w - kv, 1.999f) * 0.5f * 512.f) / (float)TH; }
            fromGame++; }
        else for (int k = 0; k < 8; k++) v[k] = in.get<float>(); }
    std::vector<uint8_t> T((size_t)TW * TH * 4, 0); const uint32_t nr = in.get<uint32_t>();
    for (uint32_t r = 0; r < nr && r < 16 && !in.bad; r++) { uint32_t q[9]; for (auto& x : q) x = in.get<uint32_t>(); if (in.bad || q[4] >= texs.size() || q[0] + q[2] > TW || q[1] + q[3] > TH || !q[5] || !q[6] || q[5] > 4096 || q[6] > 4096) return false;
        int tn = 0; void* td = game_file(texs[q[4]], tn); if (!td) return false; int w = 0, h = 0, c = 0; uint8_t* px = stbi_load_from_memory((const stbi_uc*)td, tn, &w, &h, &c, 3); game_free(td);
        if (!px) { LOG("MPVR_GW_FROM_GAME_DEV1464: %s: the game texture %s did not decode", tag, texs[q[4]].c_str()); return false; }
        std::vector<uint8_t> rs; resize(px, w, h, (int)q[5], (int)q[6], rs); stbi_image_free(px); LOG("MPVR_GW_FROM_GAME_DEV1464: %s: texture %s %dx%d -> %ux%u", tag, texs[q[4]].c_str(), w, h, q[5], q[6]);
        for (uint32_t y = 0; y < q[3]; y++) for (uint32_t x = 0; x < q[2]; x++) { const uint8_t* s = &rs[((size_t)(y % q[6]) * q[5] + (x % q[5])) * 3]; uint8_t* d = &T[((size_t)(q[1] + y) * TW + q[0] + x) * 4]; d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; } }
    if (in.bad || in.o + (size_t)TW * TH > in.n) return false;
    for (size_t i = 0; i < (size_t)TW * TH; i++) T[i * 4 + 3] = rb[in.o + i]; in.o += (size_t)TW * TH;
    const uint32_t nrow = in.get<uint32_t>(); for (uint32_t r = 0; r < nrow && !in.bad; r++) { const uint32_t y = in.get<uint32_t>(); if (y >= TH || in.o + (size_t)TW * 3 > in.n) return false; for (uint32_t x = 0; x < TW; x++) memcpy(&T[((size_t)y * TW + x) * 4], &rb[in.o + x * 3], 3); in.o += (size_t)TW * 3; }
    const uint32_t npt = in.get<uint32_t>(); for (uint32_t r = 0; r < npt && !in.bad; r++) { const uint16_t y = in.get<uint16_t>(), x = in.get<uint16_t>(); uint8_t c[3]; for (auto& z : c) z = in.get<uint8_t>(); if (y < TH && x < TW) memcpy(&T[((size_t)y * TW + x) * 4], c, 3); }
    const uint32_t ntail = in.get<uint32_t>(); if (in.bad || in.o + ntail > in.n) return false;
    std::string tmp = std::string(out) + ".part"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false;
    const uint32_t h5[5] = {nv, nv, TW, TH, 0}; bool ok = fwrite("MPHAIR02", 1, 8, f) == 8 && fwrite(h5, 4, 5, f) == 5 && fwrite(V.data(), 4, V.size(), f) == V.size();
    for (uint32_t i = 0; ok && i < nv; i++) ok = fwrite(&i, 4, 1, f) == 1;
    ok = ok && fwrite(T.data(), 1, T.size(), f) == T.size() && (ntail == 0 || fwrite(&rb[in.o], 1, ntail, f) == ntail); ok = (fclose(f) == 0) && ok;
    if (!ok || rename(tmp.c_str(), out) != 0) { remove(tmp.c_str()); return false; }
    LOG("MPVR_GW_FROM_GAME_DEV1464: %s MADE from the game: %u vertices (%d from the game model, %u own), texture %ux%u", tag, nv, fromGame, nv - fromGame, TW, TH);
    return true; }
static void compare(const char* tag, const char* a, const char* b) {   /* the made file against the old shipped copy (once) */
    std::vector<uint8_t> x, y; if (!read_all(a, x) || !read_all(b, y)) return;
    if (x.size() != y.size() || x.size() < 28) { LOG("MPVR_GW_FROM_GAME_DEV1464: %s compare: size %zu vs old %zu", tag, x.size(), y.size()); return; }
    uint32_t h[5]; memcpy(h, &x[8], 20); float dp = 0, dn = 0, du = 0; const float* p = (const float*)&x[28]; const float* q = (const float*)&y[28];
    for (uint32_t i = 0; i < h[0]; i++) for (int k = 0; k < 8; k++) { const float d = fabsf(p[i * 8 + k] - q[i * 8 + k]); float& m = k < 3 ? dp : k < 6 ? dn : du; if (d > m) m = d; }
    const size_t t0 = 28 + (size_t)h[0] * 36; size_t dt = 0; int dmax = 0; for (size_t i = t0; i < t0 + (size_t)h[2] * h[3] * 4 && i < x.size(); i++) if (x[i] != y[i]) { dt++; const int d = abs((int)x[i] - (int)y[i]); if (d > dmax) dmax = d; }
    LOG("MPVR_GW_FROM_GAME_DEV1464: %s compare with the old copy: position %.6f m, normal %.5f, uv %.6f, texel bytes differing %zu (max %d)", tag, dp, dn, du, dt, dmax); }
}   // namespace gw1464
static const char* gw_file1464(const char* tag, char* p, size_t n) {
    char rc[700], mk[700], old[700]; snprintf(rc, sizeof rc, "%s/ragnarock/%s_recipe.bin", g_root, tag); snprintf(mk, sizeof mk, "%s/mpvr_fromgame/%s_512.mphair", g_root, tag);
    snprintf(old, sizeof old, "%s/ragnarock/%s_512.mphair", g_root, tag);
    struct stat sr, sm, so; const bool hasR = stat(rc, &sr) == 0, hasM = stat(mk, &sm) == 0, hasO = stat(old, &so) == 0;
    bool use = hasM && (!hasR || sm.st_mtime >= sr.st_mtime);
    if (!use && hasR) { char d[700]; snprintf(d, sizeof d, "%s/mpvr_fromgame", g_root); mkdir(d, 0775); use = gw1464::make(tag, rc, mk); if (use && hasO) gw1464::compare(tag, mk, old); }
    snprintf(p, n, "%s", use ? mk : old);
    LOG("MPVR_GW_FROM_GAME_DEV1464: %s uses %s", tag, use ? "the model made from the game" : hasO ? "the old copy in ragnarock" : "NOTHING (no game file, no old copy)");
    return p; }
