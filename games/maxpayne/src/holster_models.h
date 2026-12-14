// MPVR_HOLSTER_FROM_GAME_DEV1469: the game's weapon and ammo-box models of the holsters / the armory (once DEV11's generated arrays,
// game data in the APK) are made on the device from the player's own game: its x_data.ras (weapons/<w>/<w>_lod0.kf2, the ammo boxes
// level_items/ammo_*/ammo_*_l0.kf2 and their textures, read straight from the archive the game unpacked) and our recipe
// ragnarock/holster_recipe.bin (patch/holstermdl/make_hrecipe.py: which game model, our mirror / turn, for every vertex the game
// part + vertex it is and its atlas slot, our own 258 grip vertices of the sawed-off). The atlas: every slot = the game texture
// resized to 240 (PIL's Lanczos), wrapped 8 px. Made at the first use (ensure()); a copy for checking in mpvr_fromgame/. Log
// MPVR_HOLSTER_FROM_GAME_DEV1469. Without the game files: no models (count 0), nothing else changes.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <time.h>
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_TGA
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#include "stb_image1464.h"
namespace holster_models {
static const int kAtlasSize = 1024;
struct Vert { float p[3], n[3], uv[2]; unsigned char slot; };
struct Model { int first, count; };
static const float kSlot[14][3] = {{0.00781250f,0.00781250f,0.23437500f},{0.25781250f,0.00781250f,0.23437500f},{0.50781250f,0.00781250f,0.23437500f},{0.75781250f,0.00781250f,0.23437500f},{0.00781250f,0.25781250f,0.23437500f},{0.25781250f,0.25781250f,0.23437500f},{0.50781250f,0.25781250f,0.23437500f},{0.75781250f,0.25781250f,0.23437500f},{0.00781250f,0.50781250f,0.23437500f},{0.25781250f,0.50781250f,0.23437500f},{0.50781250f,0.50781250f,0.23437500f},{0.75781250f,0.50781250f,0.23437500f},{0.00781250f,0.75781250f,0.23437500f},{0.25781250f,0.75781250f,0.23437500f}};
static bool ensure();
struct ModelTab { Model m[14]; Model& operator[](int i) { ensure(); return m[i]; } Model& operator*() { return m[0]; } };
static ModelTab kModel;
static Model kAmmoBeretta = {0, 0}, kAmmoIngram = {0, 0};
static std::vector<Vert> s_v; static std::vector<uint8_t> s_at;
static const Vert* kVerts = nullptr; static const uint32_t* kAtlas = nullptr;
namespace mk {
static void ras_decrypt(uint8_t* d, size_t n, int32_t seed) {
    if (!seed) seed = 1;
    unsigned key = 18;
    for (size_t i = 0; i < n; i++) {
        int32_t q = seed / 177;   // truncation toward zero, as in the format
        seed = -2 * q + 171 * (seed - q * 177);
        const unsigned s = (unsigned)(i % 5);
        const unsigned v = d[i];
        d[i] = (uint8_t)(((((v << s) | (v >> (8 - s))) & 255) ^ key) + (unsigned)seed);
        key = (key + 6) & 255;
    }
}

static uint32_t rd32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
struct RasE { uint64_t off; uint32_t size, packed; };
static bool ras_index(FILE* f, std::map<std::string, RasE>& ix) {   /* the archive's file table (as cinemenu_ui::ras_read) */
    uint8_t h[44]; if (fread(h, 1, 44, f) != 44 || memcmp(h, "RAS", 4)) return false; const int32_t seed = (int32_t)rd32(h + 4); ras_decrypt(h + 8, 36, seed);
    const uint32_t count = rd32(h + 8), folders = rd32(h + 12), ftsize = rd32(h + 16), dtsize = rd32(h + 20);
    if (count > 200000 || folders > 100000 || ftsize > (64u << 20) || dtsize > (16u << 20)) return false;
    std::vector<uint8_t> ft(ftsize), dt(dtsize); if (fread(ft.data(), 1, ftsize, f) != ftsize || fread(dt.data(), 1, dtsize, f) != dtsize) return false;
    ras_decrypt(ft.data(), ftsize, seed); ras_decrypt(dt.data(), dtsize, seed);
    std::vector<std::string> dirs; size_t p = 0; for (uint32_t i = 0; i < folders && p < dt.size(); i++) { const size_t e = p; while (p < dt.size() && dt[p]) p++; dirs.emplace_back((const char*)dt.data() + e, p - e); p += 1 + 16; }
    if (dirs.size() != folders) return false; uint64_t off = 44ull + ftsize + dtsize; p = 0;
    for (uint32_t i = 0; i < count; i++) { const size_t e = p; while (p < ft.size() && ft[p]) p++; if (p + 1 + 40 > ft.size()) return false;
        std::string name((const char*)ft.data() + e, p - e); p++; const uint32_t size = rd32(&ft[p]), packed = rd32(&ft[p + 4]), folder = rd32(&ft[p + 12]); p += 40; if (folder >= dirs.size()) return false;
        std::string full = dirs[folder] + name; for (char& c : full) { if (c == '\\') c = '/'; else if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a'); } while (!full.empty() && full[0] == '/') full.erase(0, 1);
        ix[full] = RasE{off, size, packed}; off += packed; }
    return true; }
static bool ras_get(FILE* f, const std::map<std::string, RasE>& ix, std::string name, std::vector<uint8_t>& out) {
    for (char& c : name) { if (c == '\\') c = '/'; else if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a'); }
    auto it = ix.find(name); if (it == ix.end()) { LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: the game file %s is not in x_data.ras", name.c_str()); return false; }
    if (it->second.packed != it->second.size || it->second.size == 0 || it->second.size > (32u << 20)) { LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: the game file %s is packed (%u / %u)", name.c_str(), it->second.packed, it->second.size); return false; }
    out.resize(it->second.size); return fseeko(f, (off_t)it->second.off, SEEK_SET) == 0 && fread(out.data(), 1, out.size(), f) == out.size(); }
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

static double sinc(double x) { if (x == 0.0) return 1.0; x *= M_PI; return sin(x) / x; }
static double lanczos(double x) { return (-3.0 <= x && x < 3.0) ? sinc(x) * sinc(x / 3.0) : 0.0; }   /* PIL's LANCZOS */
static void coeffs(int in, int out, std::vector<int>& bnd, std::vector<int>& kk, int& ksize) {
    const double scale = (double)in / out; const double fs = scale < 1.0 ? 1.0 : scale; const double support = 3.0 * fs; ksize = (int)ceil(support) * 2 + 1;
    bnd.assign((size_t)out * 2, 0); kk.assign((size_t)out * ksize, 0); std::vector<double> k((size_t)ksize);
    for (int xx = 0; xx < out; xx++) { const double center = (xx + 0.5) * scale; const double ss = 1.0 / fs; int xmin = (int)(center - support + 0.5); if (xmin < 0) xmin = 0;
        int xmax = (int)(center + support + 0.5); if (xmax > in) xmax = in; xmax -= xmin; double ww = 0.0;
        for (int x = 0; x < xmax; x++) { const double w = lanczos((x + xmin - center + 0.5) * ss); k[x] = w; ww += w; }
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

struct In { const uint8_t* b; size_t o, n; bool bad = false;
    template <class T> T get() { T v{}; if (o + sizeof(T) > n) { bad = true; return v; } memcpy(&v, b + o, sizeof(T)); o += sizeof(T); return v; }
    std::string str() { const uint8_t k = get<uint8_t>(); if (bad || o + k > n) { bad = true; return std::string(); } std::string s((const char*)b + o, k); o += k; return s; } };
static bool make() {
    char rp[700]; snprintf(rp, sizeof rp, "%s/ragnarock/holster_recipe.bin", g_root); std::vector<uint8_t> rb;
    { FILE* f = fopen(rp, "rb"); if (!f) { LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: no recipe %s", rp); return false; } fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); rb.resize(n > 0 ? (size_t)n : 0); const bool ok = n > 16 && fread(rb.data(), 1, rb.size(), f) == rb.size(); fclose(f); if (!ok || memcmp(rb.data(), "MPHMRCP1", 8)) { LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: the recipe %s is bad", rp); return false; } }
    char ap[700]; snprintf(ap, sizeof ap, "%s/x_data.ras", g_root); FILE* rf = fopen(ap, "rb"); if (!rf) { LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: no game archive %s (yet)", ap); return false; }
    std::map<std::string, RasE> ix; if (!ras_index(rf, ix)) { fclose(rf); LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: %s: the file table did not read", ap); return false; }
    In in{rb.data(), 8, rb.size()}; struct Src { std::vector<std::vector<float>> P, N; std::vector<const std::vector<float>*> uv; std::vector<Mesh> meshes; };
    const uint32_t ns = in.get<uint32_t>(); if (ns > 64) { fclose(rf); return false; } std::vector<Src> src(ns);
    for (uint32_t s = 0; s < ns && !in.bad; s++) { const std::string kp = in.str(); float R[9]; for (int k = 0; k < 9; k++) R[k] = in.get<float>(); const uint8_t nm = in.get<uint8_t>(); std::vector<std::string> mn; for (int k = 0; k < nm; k++) mn.push_back(in.str());
        std::vector<uint8_t> kd; if (!ras_get(rf, ix, kp, kd)) { fclose(rf); return false; } std::map<std::string, Node> nodes; if (!kf2_load(kd.data(), kd.size(), src[s].meshes, nodes)) { fclose(rf); LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: %s did not read", kp.c_str()); return false; }
        src[s].P.resize(mn.size()); src[s].N.resize(mn.size()); src[s].uv.assign(mn.size(), nullptr);
        for (size_t mi = 0; mi < mn.size(); mi++) { const Mesh* m = nullptr; for (auto& x : src[s].meshes) if (x.name == mn[mi]) { m = &x; break; } if (!m) { fclose(rf); LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: %s has no part %s", kp.c_str(), mn[mi].c_str()); return false; }
            double M[12]; world(nodes, m->name, M); const size_t k = m->pos.size() / 3; auto& P = src[s].P[mi]; auto& N = src[s].N[mi]; P.resize(k * 3); N.resize(k * 3); src[s].uv[mi] = &m->uv;
            for (size_t i = 0; i < k; i++) { const float* p = &m->pos[i * 3]; const float* q = &m->nrm[i * 3]; double w[3], n3[3];
                for (int r = 0; r < 3; r++) { w[r] = M[r * 3] * p[0] + M[r * 3 + 1] * p[1] + M[r * 3 + 2] * p[2] + M[9 + r]; n3[r] = M[r * 3] * q[0] + M[r * 3 + 1] * q[1] + M[r * 3 + 2] * q[2]; }
                double l = 0; for (int r = 0; r < 3; r++) { P[i * 3 + r] = (float)(R[r * 3] * w[0] + R[r * 3 + 1] * w[1] + R[r * 3 + 2] * w[2]); const double nn = R[r * 3] * n3[0] + R[r * 3 + 1] * n3[1] + R[r * 3 + 2] * n3[2]; N[i * 3 + r] = (float)nn; l += nn * nn; }
                l = sqrt(l); if (l > 1e-12) for (int r = 0; r < 3; r++) N[i * 3 + r] = (float)(N[i * 3 + r] / l); } } }
    const uint32_t nsl = in.get<uint32_t>(); std::vector<std::string> slots; for (uint32_t i = 0; i < nsl && i < 16; i++) slots.push_back(in.str());
    const uint32_t nmod = in.get<uint32_t>(); std::vector<Model> mods(nmod < 32 ? nmod : 0); for (auto& m : mods) { m.first = in.get<int32_t>(); m.count = in.get<int32_t>(); }
    const uint32_t nv = in.get<uint32_t>(); if (in.bad || nv > 200000 || mods.size() != 16) { fclose(rf); LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: the recipe does not read"); return false; }
    std::vector<Vert> V(nv); int fromGame = 0;
    for (uint32_t i = 0; i < nv && !in.bad; i++) { Vert& v = V[i]; const uint8_t t = in.get<uint8_t>();
        if (t == 1) { const uint8_t s = in.get<uint8_t>(); const uint16_t mi = in.get<uint16_t>(), j = in.get<uint16_t>(); v.slot = in.get<uint8_t>();
            if (s >= src.size() || mi >= src[s].P.size() || (size_t)j * 3 + 2 >= src[s].P[mi].size() || (size_t)j * 2 + 1 >= src[s].uv[mi]->size()) { fclose(rf); LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: the game model differs (source %d part %d vertex %d)", s, mi, j); return false; }
            memcpy(v.p, &src[s].P[mi][(size_t)j * 3], 12); memcpy(v.n, &src[s].N[mi][(size_t)j * 3], 12); v.uv[0] = (*src[s].uv[mi])[(size_t)j * 2]; v.uv[1] = (*src[s].uv[mi])[(size_t)j * 2 + 1]; fromGame++; }
        else { for (int k = 0; k < 3; k++) v.p[k] = in.get<float>(); for (int k = 0; k < 3; k++) v.n[k] = in.get<float>(); v.uv[0] = in.get<float>(); v.uv[1] = in.get<float>(); v.slot = in.get<uint8_t>(); } }
    if (in.bad) { fclose(rf); LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: the recipe ends early"); return false; }
    std::vector<uint8_t> at((size_t)kAtlasSize * kAtlasSize * 3, 0);
    for (size_t si = 0; si < slots.size(); si++) { std::vector<uint8_t> td; if (!ras_get(rf, ix, slots[si], td)) { fclose(rf); return false; }
        int w = 0, h = 0, ch = 0; uint8_t* px = stbi_load_from_memory(td.data(), (int)td.size(), &w, &h, &ch, 3); if (!px) { fclose(rf); LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: the texture %s did not decode", slots[si].c_str()); return false; }
        std::vector<uint8_t> T; resize(px, w, h, 240, 240, T); stbi_image_free(px); const int x0 = (int)(si % 4) * 256, y0 = (int)(si / 4) * 256;
        for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) memcpy(&at[((size_t)(y0 + y) * kAtlasSize + x0 + x) * 3], &T[((size_t)((y + 232) % 240) * 240 + (x + 232) % 240) * 3], 3); }
    fclose(rf);
    for (int k = 0; k < 14; k++) kModel.m[k] = mods[k]; kAmmoBeretta = mods[14]; kAmmoIngram = mods[15];
    s_v.swap(V); s_at.swap(at); kVerts = s_v.data(); kAtlas = (const uint32_t*)s_at.data();
    LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: the holster / armory models MADE from the player's game: %u vertices (%d from the game models, %u our own), %zu textures into the %dx%d atlas", nv, fromGame, nv - fromGame, slots.size(), kAtlasSize, kAtlasSize);
    { char dp[700]; snprintf(dp, sizeof dp, "%s/mpvr_fromgame/holster_models.bin", g_root); struct stat st; if (stat(dp, &st) != 0) { char dd[700]; snprintf(dd, sizeof dd, "%s/mpvr_fromgame", g_root); mkdir(dd, 0777);
        if (FILE* f = fopen(dp, "wb")) { fwrite("MPHMDMP1", 1, 8, f); fwrite(&nv, 4, 1, f); for (auto& v : s_v) { fwrite(v.p, 4, 8, f); fwrite(&v.slot, 1, 1, f); } fwrite(s_at.data(), 1, s_at.size(), f); fclose(f); LOG("MPVR_HOLSTER_FROM_GAME_DEV1469: a copy for checking: %s", dp); } } }
    return true; }
}   // namespace mk
static bool ensure() {
    static int st = 0; static double next = 0; if (st == 1) return true;
    timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); const double now = ts.tv_sec + ts.tv_nsec * 1e-9; if (now < next) return false;
    if (mk::make()) { st = 1; return true; } next = now + 2.0; return false; }
}   // namespace holster_models
