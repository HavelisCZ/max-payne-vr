// MPVR_PCLANG_DEV1441: see pclang1441.h.
#include "pclang1441.h"

#include <algorithm>
#include <cstdarg>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <sys/stat.h>
#include <vector>

extern "C" {
#include "lzma/7z.h"
#include "lzma/7zAlloc.h"
#include "lzma/7zCrc.h"
#include "lzma/7zFile.h"
#include "lzma/Lzma2Dec.h"
#include "lzma/LzmaDec.h"
}

namespace pclang {
static LogFn s_log;
static void logf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void logf(const char* fmt, ...) { char b[700]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (s_log) s_log(b); }
static std::string lower(std::string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }
static uint32_t rd32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static void wr32(uint8_t* p, uint32_t v) { memcpy(p, &v, 4); }
static uint32_t be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
static void wbe32(std::vector<uint8_t>& o, uint32_t v) { o.push_back(v >> 24); o.push_back(v >> 16); o.push_back(v >> 8); o.push_back(v); }

// ---- CRC-32 (as the RAS header) ----
static uint32_t crc(const uint8_t* p, size_t n, uint32_t c = 0) {
    static uint32_t t[256]; static bool ready;
    if (!ready) { for (unsigned i = 0; i < 256; i++) { uint32_t v = i; for (int k = 0; k < 8; k++) v = (v >> 1) ^ ((v & 1) ? 0xedb88320u : 0); t[i] = v; } ready = true; }
    c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ p[i]) & 255] ^ (c >> 8); return ~c;
}

// ---- RAS 1.2 / format 3 (the same cipher as language_pack_0911.h) ----
static void ras_cipher(std::vector<uint8_t>& b, int32_t seed, bool encrypt) {
    if (!seed) seed = 1; unsigned key = 18;
    for (size_t i = 0; i < b.size(); i++) {
        int64_t q = int64_t(seed) / 177; seed = int32_t(-2 * q + 171 * (int64_t(seed) - q * 177)); const unsigned n = i % 5;
        if (!encrypt) { const unsigned v = b[i]; b[i] = uint8_t((((v << n) | (v >> (8 - n))) ^ key) + seed); }
        else { const unsigned t = (uint8_t(b[i] - uint8_t(seed))) ^ key; b[i] = uint8_t((t >> n) | (t << (8 - n))); }
        key = (key + 6) & 255;
    }
}
struct RasFile { std::string name, key; uint32_t size, packed; uint64_t off; size_t meta; };
struct Ras {
    FILE* f = nullptr; uint8_t prefix[8]; std::vector<uint8_t> h, ft, dt; std::vector<RasFile> files; std::map<std::string, size_t> byKey; int32_t seed = 0;
    ~Ras() { if (f) fclose(f); }
    bool open(const std::string& path, std::string* err) {
        f = fopen(path.c_str(), "rb"); if (!f) { *err = "cannot open " + path; return false; }
        h.resize(36); if (fread(prefix, 1, 8, f) != 8 || memcmp(prefix, "RAS\0", 4) || fread(h.data(), 1, 36, f) != 36) { *err = path + " is not a RAS archive"; return false; }
        memcpy(&seed, prefix + 4, 4); ras_cipher(h, seed, false);
        const uint32_t cnt = rd32(&h[0]), fol = rd32(&h[4]), fs = rd32(&h[8]), ds = rd32(&h[12]); float ver; memcpy(&ver, &h[16], 4);
        if (!(ver > 1.199f && ver < 1.201f) || rd32(&h[32]) != 3 || fs > (64u << 20) || ds > (64u << 20)) { *err = path + ": unsupported RAS version"; return false; }
        ft.resize(fs); dt.resize(ds); if (fread(ft.data(), 1, fs, f) != fs || fread(dt.data(), 1, ds, f) != ds) { *err = path + ": truncated"; return false; }
        ras_cipher(ft, seed, false); ras_cipher(dt, seed, false);
        std::vector<std::string> folders; size_t p = 0;
        for (uint32_t i = 0; i < fol; i++) { size_t e = p; while (e < dt.size() && dt[e]) e++; if (e + 18 > dt.size() + 1) { *err = "bad folder table"; return false; } folders.push_back(std::string((const char*)&dt[p], e - p)); p = e + 18; }
        p = 0; uint64_t off = 44ull + fs + ds;
        for (uint32_t i = 0; i < cnt; i++) {
            size_t e = p; while (e < ft.size() && ft[e]) e++; if (e + 41 > ft.size()) { *err = "bad file table"; return false; }
            RasFile r; r.name = std::string((const char*)&ft[p], e - p); r.meta = e + 1; r.size = rd32(&ft[e + 1]); r.packed = rd32(&ft[e + 5]); const uint32_t fo = rd32(&ft[e + 13]);
            if (fo >= folders.size()) { *err = "bad folder index"; return false; }
            std::string full = folders[fo] + r.name; for (char& c : full) if (c == '\\') c = '/'; size_t d; while ((d = full.find("//")) != std::string::npos) full.erase(d, 1);
            r.name = full; r.key = lower(full); r.off = off; off += r.packed; byKey[r.key] = files.size(); files.push_back(r); p = e + 41;
        }
        return true;
    }
    bool read(const RasFile& r, std::vector<uint8_t>* out) {
        std::vector<uint8_t> b(r.packed); fseeko(f, (off_t)r.off, SEEK_SET); if (fread(b.data(), 1, b.size(), f) != b.size()) return false;
        if (r.packed == r.size) { out->swap(b); return true; }
        if (b.size() < 12 || memcmp(b.data(), "RA->", 4)) return false;
        out->assign(r.size, 0); uint8_t ring[4096] = {}; size_t rp = 4096 - 18, at = 12, o = 0;
        while (at < b.size() && o < r.size) { const unsigned fl = b[at++];
            for (int bit = 0; bit < 8 && o < r.size; bit++) {
                if (fl & (1u << bit)) { if (at >= b.size()) return false; const uint8_t v = b[at++]; ring[rp] = v; rp = (rp + 1) & 4095; (*out)[o++] = v; }
                else { if (b.size() - at < 2) return false; const unsigned a = b[at++], z = b[at++], idx = a | ((z & 240) << 4), n = (z & 15) + 3;
                    for (unsigned j = 0; j < n && o < r.size; j++) { const uint8_t v = ring[(idx + j) & 4095]; ring[rp] = v; rp = (rp + 1) & 4095; (*out)[o++] = v; } } } }
        return o == r.size;
    }
};
static bool ras_has_wav(const std::string& path) { Ras r; std::string e; if (!r.open(path, &e)) return false; for (auto& f : r.files) if (f.key.size() > 4 && f.key.compare(f.key.size() - 4, 4, ".wav") == 0) return true; return false; }

// ---- images ----
static bool img_size(const std::string& key, const std::vector<uint8_t>& b, int* w, int* h) {
    if (key.size() > 4 && !key.compare(key.size() - 4, 4, ".tga") && b.size() >= 18) { *w = rd16(&b[12]); *h = rd16(&b[14]); return true; }
    if (key.size() > 4 && !key.compare(key.size() - 4, 4, ".pcx") && b.size() >= 12) { *w = rd16(&b[8]) - rd16(&b[4]) + 1; *h = rd16(&b[10]) - rd16(&b[6]) + 1; return true; }
    if (key.size() > 4 && !key.compare(key.size() - 4, 4, ".jpg")) {
        for (size_t p = 2; p + 9 < b.size();) { if (b[p] != 0xff) return false; const uint8_t m = b[p + 1]; const size_t L = (b[p + 2] << 8) | b[p + 3];
            if (m >= 0xc0 && m <= 0xcf && m != 0xc4 && m != 0xc8 && m != 0xcc) { *h = (b[p + 5] << 8) | b[p + 6]; *w = (b[p + 7] << 8) | b[p + 8]; return true; } p += 2 + L; }
    }
    return false;
}
static bool tga_read(const std::vector<uint8_t>& b, int* w, int* h, std::vector<uint8_t>* rgb) {   // top-down RGB
    if (b.size() < 18) return false; const int type = b[2], bpp = b[16], idl = b[0]; *w = rd16(&b[12]); *h = rd16(&b[14]); const int bp = bpp / 8;
    if ((type != 2 && type != 10) || (bpp != 24 && bpp != 32) || b[1]) return false;
    const size_t n = size_t(*w) * *h; std::vector<uint8_t> px(n * bp); size_t p = 18 + idl, o = 0;
    if (type == 2) { if (b.size() < p + px.size()) return false; memcpy(px.data(), &b[p], px.size()); }
    else while (o < n) { if (p >= b.size()) return false; const int c = b[p++]; const int cnt = (c & 127) + 1;
        if (c & 128) { if (p + bp > b.size()) return false; for (int k = 0; k < cnt && o < n; k++, o++) memcpy(&px[o * bp], &b[p], bp); p += bp; }
        else { for (int k = 0; k < cnt && o < n; k++, o++) { if (p + bp > b.size()) return false; memcpy(&px[o * bp], &b[p], bp); p += bp; } } }
    const bool top = b[17] & 0x20; rgb->resize(n * 3);
    for (int y = 0; y < *h; y++) { const int sy = top ? y : *h - 1 - y; for (int x = 0; x < *w; x++) { const uint8_t* s = &px[(size_t(sy) * *w + x) * bp]; uint8_t* d = &(*rgb)[(size_t(y) * *w + x) * 3]; d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; } }
    return true;
}
static std::vector<uint8_t> tga_write(int w, int h, const std::vector<uint8_t>& rgb, const std::vector<uint8_t>& like) {
    std::vector<uint8_t> o(18, 0); o[2] = 2; o[12] = w & 255; o[13] = w >> 8; o[14] = h & 255; o[15] = h >> 8; o[16] = 24; o[17] = like.size() >= 18 ? (like[17] & 0x20) : 0;
    const bool top = o[17] & 0x20; o.resize(18 + size_t(w) * h * 3);
    for (int y = 0; y < h; y++) { const int sy = top ? y : h - 1 - y; for (int x = 0; x < w; x++) { const uint8_t* s = &rgb[(size_t(sy) * w + x) * 3]; uint8_t* d = &o[18 + (size_t(y) * w + x) * 3]; d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; } }
    return o;
}
// a menu font: row 0 marks the glyphs (white), the rest are the glyphs: scaled by f (the mobile one is twice the PC one)
static std::vector<uint8_t> font_scale(int w, int h, const std::vector<uint8_t>& rgb, int f, int* W, int* H) {
    *W = w * f; *H = h * f; std::vector<uint8_t> o(size_t(*W) * *H * 3);
    for (int X = 0; X < *W; X++) memcpy(&o[size_t(X) * 3], &rgb[size_t(X / f) * 3], 3);
    for (int Y = 1; Y < *H; Y++) { float sy = 1.f + (Y - 1 + 0.5f) * (h - 1) / float(*H - 1) - 0.5f; sy = std::max(1.f, std::min(float(h - 1), sy)); const int y0 = (int)sy, y1 = std::min(h - 1, y0 + 1); const float fy = sy - y0;
        for (int X = 0; X < *W; X++) { float sx = (X + 0.5f) * w / float(*W) - 0.5f; sx = std::max(0.f, std::min(float(w - 1), sx)); const int x0 = (int)sx, x1 = std::min(w - 1, x0 + 1); const float fx = sx - x0;
            for (int c = 0; c < 3; c++) { auto P = [&](int x, int y) { return float(rgb[(size_t(y) * w + x) * 3 + c]); };
                const float v = (P(x0, y0) * (1 - fx) + P(x1, y0) * fx) * (1 - fy) + (P(x0, y1) * (1 - fx) + P(x1, y1) * fx) * fy; o[(size_t(Y) * *W + X) * 3 + c] = (uint8_t)std::min(255.f, v + 0.5f); } } }
    return o;
}

// ---- WAV (PCM 8/16, MS ADPCM, IMA ADPCM) -> 16-bit ----
static const int kImaStep[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int kImaIdx[16] = {-1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8};
static int ima_nib(int nib, int* pred, int* idx) {
    const int st = kImaStep[*idx]; int d = st >> 3; if (nib & 1) d += st >> 2; if (nib & 2) d += st >> 1; if (nib & 4) d += st; if (nib & 8) d = -d;
    *pred = std::max(-32768, std::min(32767, *pred + d)); *idx = std::max(0, std::min(88, *idx + kImaIdx[nib])); return *pred;
}
static bool wav_decode(const std::vector<uint8_t>& b, int* rate, int* ch, std::vector<int16_t>* pcm, std::string* why) {
    if (b.size() < 12 || memcmp(&b[0], "RIFF", 4) || memcmp(&b[8], "WAVE", 4)) { *why = "not RIFF/WAVE"; return false; }
    size_t p = 12, fmtAt = 0, fmtLen = 0, dataAt = 0, dataLen = 0;
    while (p + 8 <= b.size()) { const uint32_t L = rd32(&b[p + 4]); if (!memcmp(&b[p], "fmt ", 4)) { fmtAt = p + 8; fmtLen = L; } else if (!memcmp(&b[p], "data", 4)) { dataAt = p + 8; dataLen = std::min<size_t>(L, b.size() - dataAt); } p += 8 + L + (L & 1); }
    if (!fmtAt || !dataAt || fmtLen < 16) { *why = "no fmt/data"; return false; }
    const int tag = rd16(&b[fmtAt]); *ch = rd16(&b[fmtAt + 2]); *rate = (int)rd32(&b[fmtAt + 4]); const int align = rd16(&b[fmtAt + 12]), bits = rd16(&b[fmtAt + 14]);
    if (*ch < 1 || *ch > 2 || *rate < 4000 || *rate > 96000) { *why = "channels/rate"; return false; }
    const uint8_t* d = &b[dataAt]; const int C = *ch; pcm->clear();
    if (tag == 1 && bits == 8) { pcm->resize(dataLen); for (size_t i = 0; i < dataLen; i++) (*pcm)[i] = int16_t((int(d[i]) - 128) << 8); return true; }
    if (tag == 1 && bits == 16) { pcm->resize(dataLen / 2); memcpy(pcm->data(), d, pcm->size() * 2); return true; }
    if (tag == 2 && align > 7 * C) {   // MS ADPCM
        int16_t coef[32][2] = {{256, 0}, {512, -256}, {0, 0}, {192, 64}, {240, 0}, {460, -208}, {392, -232}}; int nc = 7;
        if (fmtLen >= 22) { const int n = rd16(&b[fmtAt + 20]); if (n > 0 && n <= 32 && fmtLen >= 22u + 4u * n) { nc = n; for (int i = 0; i < n; i++) { coef[i][0] = (int16_t)rd16(&b[fmtAt + 22 + 4 * i]); coef[i][1] = (int16_t)rd16(&b[fmtAt + 24 + 4 * i]); } } }
        static const int adapt[16] = {230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230};
        for (size_t at = 0; at + 7 * C <= dataLen; at += align) {
            const uint8_t* q = d + at; const size_t blen = std::min<size_t>(align, dataLen - at); int pi[2], delta[2], s1[2], s2[2];
            for (int c = 0; c < C; c++) pi[c] = std::min(q[c], uint8_t(nc - 1)); q += C;
            for (int c = 0; c < C; c++) { delta[c] = (int16_t)rd16(q); q += 2; } for (int c = 0; c < C; c++) { s1[c] = (int16_t)rd16(q); q += 2; } for (int c = 0; c < C; c++) { s2[c] = (int16_t)rd16(q); q += 2; }
            for (int c = 0; c < C; c++) pcm->push_back((int16_t)s2[c]); for (int c = 0; c < C; c++) pcm->push_back((int16_t)s1[c]);
            int c = 0; for (const uint8_t* e = d + at + blen; q < e; q++) for (int hi = 1; hi >= 0; hi--) {
                const int nib = hi ? (*q >> 4) : (*q & 15); const int sn = nib >= 8 ? nib - 16 : nib;
                int pr = (s1[c] * coef[pi[c]][0] + s2[c] * coef[pi[c]][1]) / 256 + sn * delta[c]; pr = std::max(-32768, std::min(32767, pr));
                s2[c] = s1[c]; s1[c] = pr; delta[c] = std::max(16, (adapt[nib] * delta[c]) / 256); pcm->push_back((int16_t)pr); c = (c + 1) % C; }
        }
        return true;
    }
    if (tag == 0x11 && align > 4 * C) {   // IMA ADPCM
        for (size_t at = 0; at + 4 * C <= dataLen; at += align) {
            const uint8_t* q = d + at; const size_t blen = std::min<size_t>(align, dataLen - at); int pred[2], idx[2];
            for (int c = 0; c < C; c++) { pred[c] = (int16_t)rd16(q); idx[c] = std::min(88, (int)q[2]); q += 4; }
            const size_t base = pcm->size(); for (int c = 0; c < C; c++) pcm->push_back((int16_t)pred[c]);
            const size_t nb = (blen - 4 * C) / (4 * C); std::vector<int16_t> fr(nb * 8 * C);
            for (size_t k = 0; k < nb; k++) for (int c = 0; c < C; c++) for (int j = 0; j < 4; j++) { const uint8_t v = *q++; fr[(k * 8 + j * 2) * C + c] = (int16_t)ima_nib(v & 15, &pred[c], &idx[c]); fr[(k * 8 + j * 2 + 1) * C + c] = (int16_t)ima_nib(v >> 4, &pred[c], &idx[c]); }
            pcm->insert(pcm->end(), fr.begin(), fr.end()); (void)base;
        }
        return true;
    }
    char t[64]; snprintf(t, sizeof t, "format %d / %d bits not supported", tag, bits); *why = t; return false;
}
static void resample22(std::vector<int16_t>* pcm, int ch, int* rate) {   // anything above 22050 Hz down to 22050 (box average)
    if (*rate <= 22050) return; const size_t n = pcm->size() / ch; const double r = double(*rate) / 22050.0; const size_t m = size_t(n / r);
    std::vector<int16_t> o(m * ch);
    for (size_t i = 0; i < m; i++) { const size_t a = size_t(i * r), b = std::max(a + 1, std::min(n, size_t((i + 1) * r)));
        for (int c = 0; c < ch; c++) { long acc = 0; for (size_t k = a; k < b; k++) acc += (*pcm)[k * ch + c]; o[i * ch + c] = (int16_t)(acc / long(b - a)); } }
    pcm->swap(o); *rate = 22050;
}
static std::vector<uint8_t> ad_encode(const std::vector<int16_t>& pcm, int ch, int rate) {
    const uint32_t n = uint32_t(pcm.size() / ch), blocks = (n + kAdBlock - 1) / kAdBlock; std::vector<uint8_t> o(kAdHdr + size_t(blocks) * ad_block_bytes(ch), 0);
    memcpy(&o[0], "MPVRAD01", 8); wr32(&o[8], (uint32_t)rate); o[12] = (uint8_t)ch; o[14] = kAdBlock & 255; o[15] = kAdBlock >> 8; wr32(&o[16], n); wr32(&o[20], (uint32_t)o.size());
    int pred[2] = {0, 0}, idx[2] = {0, 0};
    for (uint32_t bl = 0; bl < blocks; bl++) {
        uint8_t* B = &o[kAdHdr + size_t(bl) * ad_block_bytes(ch)];
        for (int c = 0; c < ch; c++) { uint8_t* H = B + c * (4 + kAdBlock / 2); const uint32_t s0 = bl * kAdBlock; pred[c] = s0 < n ? pcm[size_t(s0) * ch + c] : 0;
            H[0] = pred[c] & 255; H[1] = (pred[c] >> 8) & 255; H[2] = (uint8_t)idx[c]; H[3] = 0; uint8_t* D = H + 4;
            for (int i = 0; i < kAdBlock; i++) { const uint32_t s = bl * kAdBlock + i; const int x = s < n ? pcm[size_t(s) * ch + c] : pred[c];
                const int st = kImaStep[idx[c]]; int diff = x - pred[c], nib = 0; if (diff < 0) { nib = 8; diff = -diff; }
                if (diff >= st) { nib |= 4; diff -= st; } if (diff >= st >> 1) { nib |= 2; diff -= st >> 1; } if (diff >= st >> 2) nib |= 1;
                ima_nib(nib, &pred[c], &idx[c]); if (i & 1) D[i >> 1] |= uint8_t(nib << 4); else D[i >> 1] = uint8_t(nib); } }
    }
    return o;
}
bool ad_header(const uint8_t* p, size_t n, int* rate, int* ch, uint32_t* samples, uint32_t* bytes) {
    if (n < (size_t)kAdHdr || memcmp(p, "MPVRAD01", 8)) return false; *rate = (int)rd32(p + 8); *ch = p[12]; *samples = rd32(p + 16); *bytes = rd32(p + 20);
    return *ch >= 1 && *ch <= 2 && *rate >= 4000 && *rate <= 96000 && rd16(p + 14) == kAdBlock;
}
void ad_decode_block(const uint8_t* blk, int ch, int16_t* out) {
    for (int c = 0; c < ch; c++) { const uint8_t* H = blk + c * (4 + kAdBlock / 2); int pred = (int16_t)rd16(H), idx = std::min(88, (int)H[2]); const uint8_t* D = H + 4;
        for (int i = 0; i < kAdBlock; i++) { const int nib = (i & 1) ? (D[i >> 1] >> 4) : (D[i >> 1] & 15); out[i * ch + c] = (int16_t)ima_nib(nib, &pred, &idx); } }
}

// ---- .7z (LZMA SDK, public domain): the pack's Full .mpm streamed out of its folder ----
static void* sz_alloc(ISzAllocPtr, size_t n) { return n ? malloc(n) : nullptr; }
static void sz_free(ISzAllocPtr, void* p) { free(p); }
static const ISzAlloc kAlloc = {sz_alloc, sz_free};
static bool unpack_7z(const std::string& path, const std::string& out, Progress* pr, std::string* err) {
    CFileInStream fs; CLookToRead2 look; CSzArEx db; bool ok = false;
    if (InFile_Open(&fs.file, path.c_str())) { *err = "cannot open " + path; return false; }
    FileInStream_CreateVTable(&fs); LookToRead2_CreateVTable(&look, False); std::vector<Byte> lb(1 << 18); look.buf = lb.data(); look.bufSize = lb.size(); look.realStream = &fs.vt; LookToRead2_INIT(&look);
    CrcGenerateTable(); SzArEx_Init(&db);
    SRes r = SzArEx_Open(&db, &look.vt, &kAlloc, &kAlloc);
    if (r != SZ_OK) { *err = "7z: cannot read the archive (" + std::to_string(r) + ")"; File_Close(&fs.file); return false; }
    int pick = -1, score = -1; std::vector<UInt16> nm(1024);
    for (UInt32 i = 0; i < db.NumFiles; i++) { if (SzArEx_IsDir(&db, i)) continue; const size_t L = SzArEx_GetFileNameUtf16(&db, i, nullptr); if (L > nm.size()) nm.resize(L); SzArEx_GetFileNameUtf16(&db, i, nm.data());
        std::string s; for (size_t k = 0; k + 1 < L; k++) s += nm[k] < 128 ? (char)nm[k] : '_'; s = lower(s);
        const bool arc = s.size() > 4 && (!s.compare(s.size() - 4, 4, ".mpm") || !s.compare(s.size() - 4, 4, ".ras"));
        const int sc = !arc ? -1 : s.find("full") != std::string::npos ? 3 : s.find("textonly") != std::string::npos ? 1 : 2;
        logf("MPVR_PCLANG_DEV1441: 7z entry %s (%llu bytes)%s", s.c_str(), (unsigned long long)SzArEx_GetFileSize(&db, i), sc > 0 ? "" : " (skipped)");
        if (sc > score) { score = sc; pick = (int)i; } }
    if (pick < 0 || score <= 0) { *err = "7z: no .mpm / .ras inside"; goto done; }
    {
        const UInt32 fo = db.FileToFolder[pick]; if (fo == (UInt32)-1) { *err = "7z: empty file"; goto done; }
        CSzFolder folder; CSzData sd; const Byte* cd = db.db.CodersData + db.db.FoCodersOffsets[fo]; sd.Data = cd; sd.Size = db.db.FoCodersOffsets[fo + 1] - db.db.FoCodersOffsets[fo];
        if (SzGetNextFolderItem(&folder, &sd) != SZ_OK || folder.NumCoders != 1 || folder.NumPackStreams != 1) { *err = "7z: unsupported coders (needs one LZMA / LZMA2)"; goto done; }
        const UInt32 mid = folder.Coders[0].MethodID; const Byte* props = cd + folder.Coders[0].PropsOffset; const int ps = folder.Coders[0].PropsSize;
        if (!((mid == 0x21 && ps == 1) || (mid == 0x30101 && ps == 5))) { *err = "7z: method not LZMA / LZMA2"; goto done; }
        const UInt64 packPos = db.dataPos + db.db.PackPositions[db.db.FoStartPackStreamIndex[fo]], first = db.UnpackPositions[db.FolderToFile[fo]];
        const UInt64 from = db.UnpackPositions[pick] - first, size = SzArEx_GetFileSize(&db, pick), to = from + size;
        FILE* in = fopen(path.c_str(), "rb"); FILE* o = fopen((out + ".part").c_str(), "wb");
        if (!in || !o) { if (in) fclose(in); if (o) fclose(o); *err = "cannot write " + out; goto done; }
        fseeko(in, (off_t)packPos, SEEK_SET);
        CLzma2Dec d2; CLzmaDec d1; bool two = mid == 0x21; Lzma2Dec_CONSTRUCT(&d2); LzmaDec_CONSTRUCT(&d1);
        SRes ar = two ? Lzma2Dec_Allocate(&d2, props[0], &kAlloc) : LzmaDec_Allocate(&d1, props, 5, &kAlloc);
        if (ar != SZ_OK) { fclose(in); fclose(o); *err = "7z: no memory for the decoder"; goto done; }
        if (two) Lzma2Dec_Init(&d2); else LzmaDec_Init(&d1);
        std::vector<Byte> ib(1 << 20), ob(1 << 20); size_t inPos = 0, inLen = 0; UInt64 at = 0; bool fine = true;
        while (at < to) {
            if (inPos == inLen) { inLen = fread(ib.data(), 1, ib.size(), in); inPos = 0; if (!inLen) { fine = false; break; } }
            SizeT ol = ob.size(), il = inLen - inPos; ELzmaStatus st; const UInt64 want = to - at; if (ol > want) ol = (SizeT)want;
            const SRes dr = two ? Lzma2Dec_DecodeToBuf(&d2, ob.data(), &ol, ib.data() + inPos, &il, LZMA_FINISH_ANY, &st) : LzmaDec_DecodeToBuf(&d1, ob.data(), &ol, ib.data() + inPos, &il, LZMA_FINISH_ANY, &st);
            inPos += il; if (dr != SZ_OK) { fine = false; break; }
            if (at + ol > from) { const UInt64 s = at < from ? from - at : 0; if (fwrite(ob.data() + s, 1, ol - s, o) != ol - s) { fine = false; break; } }
            at += ol; if (pr) pr->pct = int(5 + 30.0 * at / to);
            if (!ol && !il) { fine = false; break; }
        }
        if (two) Lzma2Dec_Free(&d2, &kAlloc); else LzmaDec_Free(&d1, &kAlloc);
        fclose(in); if (fclose(o) != 0) fine = false;
        if (!fine || at < to) { remove((out + ".part").c_str()); *err = "7z: decoding failed"; goto done; }
        rename((out + ".part").c_str(), out.c_str()); ok = true;
        logf("MPVR_PCLANG_DEV1441: 7z: %llu bytes unpacked", (unsigned long long)size);
    }
done:
    SzArEx_Free(&db, &kAlloc); File_Close(&fs.file); return ok;
}

// ---- MPVR_CZ_INSTALLER_DEV1451: CreateInstall installers (Max Payne CZ 1.00, M.i.D. & Ajantis 2001: MaxPayneCZ-GUI / Part1..3.exe) ----
// Nothing is run: the files are read out of the .exe. Layout (from the installer's own stub and instcrin.dll): file size at 0xa278, then the
// header (0x4b bytes, +4 = the size of its string block), the string block, then records at 0xa278 + strings + 0x4f: 1 file / 2 folder in /
// 3 folder out / 4 end; 17 bytes (type, ?, attributes, FILETIME, stored flag, name length), the name, for a file u32 size + data: stored as it
// is, or blocks of the installer's LZ + adaptive Huffman code (629 symbols, 16-bit counts halved at 2000) until the size is reached.
struct PackFile { std::string name, key; std::vector<uint8_t> data; };
namespace ci {
static const int NL = 0x275, NN = 2 * NL; static const int kBits[6] = {4, 6, 8, 10, 12, 14};
struct Dec {
    int16_t P[NN + 1], L[NN + 1], R[NN + 1]; uint16_t F[NN + 1]; int base[6], W;
    const uint8_t* b; size_t n, pos; int left = 0; unsigned sh = 0; bool bad = false;
    int bit() { unsigned c; if (left == 0) { if (pos >= n) { bad = true; return 0; } c = b[pos++]; left = 7; } else { left--; c = sh; } sh = (c << 1) & 0xffffffffu; return (c >> 7) & 1; }
    int bits(int k) { int v = 0; for (int i = 0; i < k; i++) if (bit()) v |= 1 << i; return v; }
    static int s16(uint16_t v) { return (int16_t)v; }
    void upf(int a, int s) { for (;;) { const int e = P[a]; F[e] = uint16_t(F[s] + F[a]); a = e; if (e == 1) break; const int g = P[e]; s = L[g] == e ? R[g] : L[g]; }
        if (F[1] == 2000) for (int i = 1; i < NN; i++) F[i] = uint16_t(s16(F[i]) >> 1); }
    void upd(int sym) { int a = sym + NL; F[a]++; int e = P[a]; if (e == 1) return; upf(a, L[e] == a ? R[e] : L[e]);
        for (;;) { const int d = P[e]; const int u = L[d] == e ? R[d] : L[d];
            if (s16(F[a]) > s16(F[u])) { if (L[d] == e) R[d] = a; else L[d] = a; int sb; if (L[e] == a) { sb = R[e]; L[e] = u; } else { sb = L[e]; R[e] = u; }
                P[u] = e; P[a] = d; upf(u, sb); a = u; }
            a = P[a]; e = P[a]; if (e == 1) break; } }
    bool block(std::vector<uint8_t>* out, size_t cap) {   // one stream up to its end symbol, from a byte boundary
        memset(F, 0, sizeof F); for (int i = 2; i < NN; i++) { F[i] = 1; P[i] = int16_t(i / 2); } for (int j = 1; j < NL; j++) { L[j] = int16_t(2 * j); R[j] = int16_t(2 * j + 1); }
        int s = 0; for (int k = 0; k < 6; k++) { base[k] = s; s += 1 << kBits[k]; } W = s - 1 + 0x40; left = 0; sh = 0;
        std::vector<uint8_t> win(W); int wp = 0;
        for (;;) { int nd = 1; while (nd < NL) { nd = bit() ? R[nd] : L[nd]; if (bad) return false; } const int sym = nd - NL; upd(sym);
            if (sym == 0x100) return true;
            if (sym < 0x100) { out->push_back((uint8_t)sym); win[wp] = (uint8_t)sym; if (++wp == W) wp = 0; }
            else { const int q = sym - 0x101, k = q / 62, ln = q % 62 + 3; const int d = base[k] + bits(kBits[k]) + ln; if (bad) return false; int rp = wp - d; if (rp < 0) rp += W; int o = wp;
                for (int i = 0; i < ln; i++) { const uint8_t c = win[rp]; out->push_back(c); win[o] = c; if (++o == W) o = 0; if (++rp == W) rp = 0; }
                wp += ln; if (wp >= W) wp -= W; }
            if (out->size() > cap) return false; } }
};
}  // namespace ci
static bool is_ci_installer(const std::vector<uint8_t>& b) {
    return b.size() > 0xa2c7 && b[0] == 'M' && b[1] == 'Z' && !memcmp(&b[0x1010], "CreateInstall", 13) && rd32(&b[0xa278]) == b.size();
}
static bool ci_read(const std::string& path, std::vector<PackFile>* files, std::string* err) {
    std::vector<uint8_t> b; { FILE* f = fopen(path.c_str(), "rb"); if (!f) { *err = "cannot open " + path; return false; } fseeko(f, 0, SEEK_END); b.resize((size_t)ftello(f)); fseeko(f, 0, SEEK_SET);
        const bool ok = fread(b.data(), 1, b.size(), f) == b.size(); fclose(f); if (!ok) { *err = "cannot read " + path; return false; } }
    if (!is_ci_installer(b)) { *err = path + " is not a CreateInstall installer"; return false; }
    size_t p = 0xa278 + rd32(&b[0xa280]) + 0x4f; std::vector<std::string> dirs; std::unique_ptr<ci::Dec> dec(new ci::Dec); int n = 0;
    while (p < b.size()) {
        const int t = b[p];
        if (t == 4) break;
        if (p + 17 > b.size()) { *err = path + ": truncated record"; return false; }
        if (t == 3) { if (!dirs.empty()) dirs.pop_back(); p += 17; continue; }
        if (t != 1 && t != 2) { *err = path + ": unknown record"; return false; }
        const size_t nl = rd16(&b[p + 15]); const bool stored = b[p + 14] == 1; if (p + 17 + nl > b.size()) { *err = path + ": bad name"; return false; }
        std::string name((const char*)&b[p + 17], nl); name.erase(std::remove(name.begin(), name.end(), '"'), name.end()); for (char& c : name) if (c == '\\') c = '/';
        if (t == 2) { dirs.push_back(name); p += 17 + nl; continue; }
        if (p + 21 + nl > b.size()) { *err = path + ": bad size"; return false; }
        const uint32_t sz = rd32(&b[p + 17 + nl]); size_t q = p + 21 + nl; PackFile pf;
        if (stored) { if (q + sz > b.size()) { *err = path + ": truncated data"; return false; } pf.data.assign(b.begin() + q, b.begin() + q + sz); q += sz; }
        else { pf.data.reserve(sz); while (pf.data.size() < sz) { dec->b = b.data(); dec->n = b.size(); dec->pos = q; dec->bad = false;
                if (!dec->block(&pf.data, sz) || dec->pos == q) { *err = path + ": cannot unpack " + name; return false; } q = dec->pos; }
            if (pf.data.size() != sz) { *err = path + ": wrong size of " + name; return false; } }
        std::string full; for (auto& d : dirs) full += d + "/"; full += name; static const char* ip = "%installpath%/"; if (!lower(full).compare(0, strlen(ip), ip)) full = full.substr(strlen(ip));
        pf.name = full; pf.key = lower(full); files->push_back(std::move(pf)); n++; p = q;
    }
    logf("MPVR_CZ_INSTALLER_DEV1451: %s: %d files read (nothing run)", path.c_str(), n); return n > 0;
}
static std::vector<std::string> split_src(const std::string& s) { std::vector<std::string> v; size_t a = 0; for (;;) { const size_t e = s.find('|', a); v.push_back(s.substr(a, e == std::string::npos ? e : e - a)); if (e == std::string::npos) break; a = e + 1; } return v; }
bool is_ci_pack(const std::string& path) {
    for (const std::string& p : split_src(path)) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; std::vector<uint8_t> b(0xa2d0); const size_t r = fread(b.data(), 1, b.size(), f);
        fseeko(f, 0, SEEK_END); const uint64_t len = (uint64_t)ftello(f); fclose(f); if (r != b.size() || b[0] != 'M' || b[1] != 'Z' || memcmp(&b[0x1010], "CreateInstall", 13) || rd32(&b[0xa278]) != len) return false; }
    return true;
}

std::string code_from_name(const std::string& name) {
    const std::string s = lower(name);
    if (s.find("maxpaynecz") != std::string::npos || s.find("max-payne-cz") != std::string::npos) return "cs-CZ";   // MPVR_CZ_INSTALLER_DEV1451
    static const char* const codes[] = {"fr-fr", "es-es", "it-it", "ru-ru", "ja-jp", "de-de", "pl-pl", "cs-cz", "pt-br", "pt-pt"};
    static const char* const out[] = {"fr-FR", "es-ES", "it-IT", "ru-RU", "ja-JP", "de-DE", "pl-PL", "cs-CZ", "pt-BR", "pt-PT"};
    for (int i = 0; i < 10; i++) if (s.find(codes[i]) != std::string::npos) return out[i];
    static const char* const words[] = {"french", "spanish", "italian", "russian", "japanese", "german", "polish", "czech"};
    for (int i = 0; i < 8; i++) if (s.find(words[i]) != std::string::npos) return out[i];
    return "";
}
bool is_pc_pack(const std::string& path) {
    const std::string s = lower(path);
    if (s.size() > 3 && !s.compare(s.size() - 3, 3, ".7z")) return true;
    if (s.size() > 4 && !s.compare(s.size() - 4, 4, ".mpm")) return true;
    return ras_has_wav(path);
}

// ---- the sound bank (names from the main bank: 3 big-endian ints, then offset, size, name length byte, name) ----
static bool msf_names(const std::string& path, std::vector<uint8_t>* head8, std::vector<std::string>* names) {
    FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; std::vector<uint8_t> b(4 << 20); b.resize(fread(b.data(), 1, b.size(), f)); fclose(f);
    if (b.size() < 12) return false; head8->assign(b.begin(), b.begin() + 8); const uint32_t n = be32(&b[8]); size_t p = 12;
    for (uint32_t i = 0; i < n; i++) { if (p + 9 > b.size()) return false; const int L = b[p + 8]; if (p + 9 + L > b.size()) return false; names->push_back(std::string((const char*)&b[p + 9], L)); p += 9 + L; }
    return true;
}

bool convert(const Job& j, Progress* pr, std::string* err, LogFn log) {
    s_log = log; Progress dummy; if (!pr) pr = &dummy;
    std::string src = j.src, tmp; const std::string ls = lower(src);
    if (ls.size() > 3 && !ls.compare(ls.size() - 3, 3, ".7z")) {
        pr->set("UNPACKING THE LANGUAGE PACK"); tmp = j.tmpDir + "/.mpvr_pack.mpm";
        if (!unpack_7z(src, tmp, pr, err)) return false; src = tmp;
    }
    auto cleanup = [&] { if (!tmp.empty()) remove(tmp.c_str()); };
    const bool ciPack = is_ci_pack(src);   // MPVR_CZ_INSTALLER_DEV1451: the Czech installers (one or more .exe, '|' between them): texts, fonts, HUD, comics; no voices
    std::vector<PackFile> ciFiles;
    if (ciPack) { pr->set("READING THE CZECH INSTALLERS"); pr->pct = 10; for (const std::string& e : split_src(src)) if (!ci_read(e, &ciFiles, err)) return false; }
    Ras pc, base; if ((!ciPack && !pc.open(src, err)) || !base.open(j.baseRas, err)) { cleanup(); return false; }
    logf("MPVR_PCLANG_DEV1441: pack %s: %zu files; base %s: %zu files", src.c_str(), ciPack ? ciFiles.size() : pc.files.size(), j.baseRas.c_str(), base.files.size());
    // 1) the text archive
    pr->set("CONVERTING TEXTS, COMICS AND FONTS"); pr->pct = 40;
    std::map<std::string, std::vector<uint8_t>> repl; int fonts = 0, kept = 0, notMobile = 0;
    std::vector<const RasFile*> ord; for (const RasFile& e : pc.files) ord.push_back(&e);
    for (size_t k = 0; k < (ciPack ? ciFiles.size() : ord.size()); k++) {
        const std::string& ekey = ciPack ? ciFiles[k].key : ord[k]->key; const std::string& ename = ciPack ? ciFiles[k].name : ord[k]->name;
        struct { const std::string& key; const std::string& name; } e{ekey, ename};
        if (e.key.size() > 4 && !e.key.compare(e.key.size() - 4, 4, ".wav")) continue;
        auto it = base.byKey.find(e.key); if (it == base.byKey.end()) { if (ciPack && notMobile++ < 12) logf("MPVR_CZ_INSTALLER_DEV1451: %s is not in the mobile text archive: not used", e.name.c_str()); continue; }
        std::vector<uint8_t> b, mb; if (ciPack) b.swap(ciFiles[k].data); else if (!pc.read(*ord[k], &b)) { *err = "pack: cannot read " + e.name; cleanup(); return false; }
        const bool tga = !e.key.compare(e.key.size() - 4, 4, ".tga"), jpg = !e.key.compare(e.key.size() - 4, 4, ".jpg"), pcx = !e.key.compare(e.key.size() - 4, 4, ".pcx");
        if (tga || pcx) {
            if (!base.read(base.files[it->second], &mb)) { *err = "base: cannot read " + e.name; cleanup(); return false; }
            int w, h, mw, mh; if (!img_size(e.key, b, &w, &h) || !img_size(e.key, mb, &mw, &mh)) { kept++; continue; }
            if (w != mw || h != mh) {
                const bool font = e.key.find("font") != std::string::npos;
                if (tga && font && h * 2 == mh) { std::vector<uint8_t> rgb; int W, H; if (!tga_read(b, &w, &h, &rgb)) { kept++; continue; } auto s = font_scale(w, h, rgb, 2, &W, &H); b = tga_write(W, H, s, mb); fonts++;
                    logf("MPVR_PCLANG_DEV1441: font %s %dx%d -> %dx%d", e.name.c_str(), w, h, W, H); }
                else if (tga && font && h == mh) logf("MPVR_PCLANG_DEV1441: font %s as it is (%dx%d, mobile %dx%d)", e.name.c_str(), w, h, mw, mh);
                else { kept++; logf("MPVR_PCLANG_DEV1441: %s %dx%d, mobile %dx%d: the mobile one kept", e.name.c_str(), w, h, mw, mh); continue; }
            }
        }
        (void)jpg; repl[e.key].swap(b);
    }
    // DEV1443: the mobile engine's menu in Russian reads its own font files (X_MenuModeBase::constructionCode: menu_font_univers_RS / _alpha_RS
    // for the normal and the selected font, _bright_2 / _alpha_2 for the bright one), which no archive has: made from the pack's fonts, added at the end
    struct Extra { std::string name; std::vector<uint8_t> data; size_t like; }; std::vector<Extra> extra;
    if (!ciPack) { const char* const ex[4][2] = {{"menu_font_univers_RS.tga", "menu_font_univers.tga"}, {"menu_font_univers_alpha_RS.tga", "menu_font_univers_alpha.tga"},
                                    {"menu_font_univers_bright_2.tga", "menu_font_univers_bright.tga"}, {"menu_font_univers_alpha_2.tga", "menu_font_univers_alpha.tga"}};
      const std::string dir = "data/menu/bitmaps/";
      for (auto& x : ex) { const std::string k = dir + x[0], from = dir + x[1]; if (base.byKey.count(k)) continue; auto r = repl.find(from); auto b = base.byKey.find(from);
          if (r == repl.end() || b == base.byKey.end()) continue; extra.push_back({x[0], r->second, b->second});
          logf("MPVR_PCLANG_DEV1441: font %s%s added (the mobile menu's Russian font, from %s)", dir.c_str(), x[0], x[1]); } }
    {   // write: the base's folders, names and order, the data of the replaced files, all stored
        std::vector<uint8_t> ft = base.ft, h = base.h; const std::string part = j.outRas + ".part"; FILE* o = fopen(part.c_str(), "wb");
        if (!o) { *err = "cannot write " + j.outRas; cleanup(); return false; }
        uint64_t total = 0; std::vector<uint32_t> sz(base.files.size());
        for (size_t i = 0; i < base.files.size(); i++) { auto it = repl.find(base.files[i].key); sz[i] = it != repl.end() ? (uint32_t)it->second.size() : base.files[i].size; const size_t m = base.files[i].meta; wr32(&ft[m], sz[i]); wr32(&ft[m + 4], sz[i]); wr32(&ft[m + 8], 0); total += sz[i]; }
        for (const Extra& x : extra) { const size_t m = base.files[x.like].meta; std::vector<uint8_t> meta(ft.begin() + m, ft.begin() + m + 40); wr32(&meta[0], (uint32_t)x.data.size()); wr32(&meta[4], (uint32_t)x.data.size()); wr32(&meta[8], 0);
            ft.insert(ft.end(), x.name.begin(), x.name.end()); ft.push_back(0); ft.insert(ft.end(), meta.begin(), meta.end()); total += x.data.size(); }
        wr32(&h[0], (uint32_t)(base.files.size() + extra.size())); wr32(&h[8], (uint32_t)ft.size());
        wr32(&h[24], crc(ft.data(), ft.size())); wr32(&h[28], crc(base.dt.data(), base.dt.size()));
        uint8_t hdr[44]; memcpy(hdr, base.prefix, 8); memcpy(hdr + 8, h.data(), 36); memset(hdr + 28, 0, 4); wr32(&h[20], crc(hdr, 44));
        std::vector<uint8_t> eh = h, eft = ft, edt = base.dt; ras_cipher(eh, base.seed, true); ras_cipher(eft, base.seed, true); ras_cipher(edt, base.seed, true);
        bool ok = fwrite(base.prefix, 1, 8, o) == 8 && fwrite(eh.data(), 1, 36, o) == 36 && fwrite(eft.data(), 1, eft.size(), o) == eft.size() && fwrite(edt.data(), 1, edt.size(), o) == edt.size();
        for (size_t i = 0; ok && i < base.files.size(); i++) { auto it = repl.find(base.files[i].key); std::vector<uint8_t> b; const std::vector<uint8_t>* d = &b;
            if (it != repl.end()) d = &it->second; else if (!base.read(base.files[i], &b)) ok = false; if (ok) ok = fwrite(d->data(), 1, d->size(), o) == d->size(); }
        for (size_t i = 0; ok && i < extra.size(); i++) ok = fwrite(extra[i].data.data(), 1, extra[i].data.size(), o) == extra[i].data.size();
        if (fclose(o) != 0) ok = false;
        if (!ok) { remove(part.c_str()); *err = "cannot write " + j.outRas; cleanup(); return false; }
        Ras chk; std::string ce; bool good = chk.open(part, &ce) && chk.files.size() == base.files.size() + extra.size();
        if (good) { uint8_t hd[44]; memcpy(hd, chk.prefix, 8); memcpy(hd + 8, chk.h.data(), 36); memset(hd + 28, 0, 4); good = crc(hd, 44) == rd32(&chk.h[20]) && crc(chk.ft.data(), chk.ft.size()) == rd32(&chk.h[24]); }
        if (!good) { remove(part.c_str()); *err = "the written text archive failed its check " + ce; cleanup(); return false; }
        rename(part.c_str(), j.outRas.c_str());
        logf("MPVR_PCLANG_DEV1441: text archive %s: %zu files, %zu from the pack (%d fonts scaled, %d kept mobile, %zu added), %llu bytes", j.outRas.c_str(), base.files.size() + extra.size(), repl.size(), fonts, kept, extra.size(), (unsigned long long)(total + 44 + ft.size() + base.dt.size()));
    }
    repl.clear();
    if (ciPack) { cleanup(); pr->pct = 100; logf("MPVR_CZ_INSTALLER_DEV1451: Czech text archive ready (%d installer files not in the mobile archive); voices stay English", notMobile); return true; }   // no dub in the Czech installers
    // 2) the voices
    pr->set("CONVERTING THE VOICES"); pr->pct = 50;
    std::vector<uint8_t> head8; std::vector<std::string> names;
    if (!msf_names(j.mainMsf, &head8, &names)) { *err = "cannot read the sound names of " + j.mainMsf; cleanup(); return false; }
    std::map<std::string, std::string> bank; for (auto& n : names) { std::string k = lower(n); for (char& c : k) if (c == '\\') c = '/'; bank[k] = n; }
    struct It { std::string name; const RasFile* e; }; std::vector<It> items; int miss = 0;
    for (const RasFile& e : pc.files) {
        if (e.key.size() <= 4 || e.key.compare(e.key.size() - 4, 4, ".wav")) continue;
        std::string k = e.key; static const char* pre = "data/database/sounds/"; if (!k.compare(0, strlen(pre), pre)) k = k.substr(strlen(pre)); k = k.substr(0, k.size() - 4) + ".mp3";
        auto it = bank.find(k); if (it == bank.end()) { miss++; continue; } items.push_back({it->second, &e});
    }
    std::sort(items.begin(), items.end(), [](const It& a, const It& b) { return a.name < b.name; });
    items.erase(std::unique(items.begin(), items.end(), [](const It& a, const It& b) { return a.name == b.name; }), items.end());
    const std::string part = j.outMsf + ".part", dpart = j.outMsf + ".data"; FILE* o = fopen(dpart.c_str(), "wb"); if (!o) { *err = "cannot write " + j.outMsf; cleanup(); return false; }
    bool ok = true; std::vector<uint32_t> sizes; uint64_t pos = 0; int bad = 0; size_t done = 0; std::vector<It> written;
    for (auto& i : items) {
        std::vector<uint8_t> w; std::vector<int16_t> pcm; int rate, ch; std::string why;
        if (!pc.read(*i.e, &w) || !wav_decode(w, &rate, &ch, &pcm, &why)) { if (bad++ < 8) logf("MPVR_PCLANG_DEV1441: voice %s skipped: %s", i.e->name.c_str(), why.c_str()); continue; }
        resample22(&pcm, ch, &rate); const std::vector<uint8_t> a = ad_encode(pcm, ch, rate);
        if (!(ok = fwrite(a.data(), 1, a.size(), o) == a.size())) break;
        sizes.push_back((uint32_t)a.size()); pos += a.size(); written.push_back(i);
        if ((++done & 31) == 0) pr->pct = int(50 + 45.0 * done / items.size());
    }
    if (fclose(o) != 0) ok = false;
    size_t tab = 12; for (auto& i : written) tab += 9 + i.name.size();
    if (ok && tab + pos > 0xffffffffull) ok = false;
    std::vector<uint8_t> t(head8); wbe32(t, (uint32_t)written.size()); uint64_t off = tab;
    for (size_t k = 0; k < written.size(); k++) { wbe32(t, (uint32_t)off); wbe32(t, sizes[k]); off += sizes[k]; t.push_back((uint8_t)written[k].name.size()); t.insert(t.end(), written[k].name.begin(), written[k].name.end()); }
    if (ok) { FILE* f = fopen(part.c_str(), "wb"), *d = fopen(dpart.c_str(), "rb"); ok = f && d && fwrite(t.data(), 1, t.size(), f) == t.size();
        std::vector<uint8_t> buf(1 << 20); size_t n; while (ok && d && (n = fread(buf.data(), 1, buf.size(), d)) > 0) ok = fwrite(buf.data(), 1, n, f) == n;
        if (d) fclose(d); if (f && fclose(f) != 0) ok = false; }
    remove(dpart.c_str()); cleanup();
    if (!ok) { remove(part.c_str()); *err = "cannot write " + j.outMsf; return false; }
    rename(part.c_str(), j.outMsf.c_str()); pr->pct = 100;
    logf("MPVR_PCLANG_DEV1441: sound bank %s: %zu voices (%d without a game sound, %d unreadable), %llu bytes", j.outMsf.c_str(), written.size(), miss, bad, (unsigned long long)(pos + tab));
    return !written.empty();
}
}  // namespace pclang
