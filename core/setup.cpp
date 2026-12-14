// First-run setup inside the headset (see setup.h): a small zip reader (stored and deflated entries, no zip64: the Max Payne OBB is 1.4 GB), the search for the
// user's APK and OBB, and the job that checks the game library and unpacks the game data like tools/setup.sh does.

#include "identity.h"
#include "setup.h"

#include <dirent.h>
#include <errno.h>
#include <functional>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <zlib.h>

#include "sha256.h"

#ifdef __ANDROID__
#include <android/log.h>
#define SLOG(...) __android_log_print(ANDROID_LOG_INFO, WARVR_LOG_TAG, __VA_ARGS__)
#else
#define SLOG(...) do { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } while (0)
#endif

namespace {

struct ZipEntry { std::string name; uint16_t method = 0; uint32_t crc = 0, csize = 0, usize = 0; uint64_t offset = 0; };

uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }

class ZipFile {
public:
    ~ZipFile() { if (f_) fclose(f_); }
    bool open(const std::string& path, std::string* err) {
        f_ = fopen(path.c_str(), "rb");
        if (!f_) { *err = "cannot open " + path; return false; }
        if (fseeko(f_, 0, SEEK_END) != 0) { *err = "cannot seek in " + path; return false; }
        int64_t size = (int64_t)ftello(f_);
        int64_t tail = size < 65557 ? size : 65557;
        std::vector<uint8_t> buf((size_t)tail);
        if (fseeko(f_, (off_t)(size - tail), SEEK_SET) != 0 || fread(buf.data(), 1, buf.size(), f_) != buf.size()) { *err = "cannot read the end of " + path; return false; }
        int e = -1;
        for (int i = (int)buf.size() - 22; i >= 0; i--) if (rd32(&buf[i]) == 0x06054b50) { e = i; break; }
        if (e < 0) { *err = "not a zip file: " + path; return false; }
        uint32_t count = rd16(&buf[e + 10]), cdSize = rd32(&buf[e + 12]), cdOff = rd32(&buf[e + 16]);
        if (count == 0xFFFF || cdOff == 0xFFFFFFFFu || cdSize == 0xFFFFFFFFu) { *err = "zip64 files are not supported"; return false; }
        std::vector<uint8_t> cd(cdSize);
        if (fseeko(f_, (off_t)cdOff, SEEK_SET) != 0 || fread(cd.data(), 1, cd.size(), f_) != cd.size()) { *err = "cannot read the zip directory"; return false; }
        size_t p = 0;
        for (uint32_t i = 0; i < count; i++) {
            if (p + 46 > cd.size() || rd32(&cd[p]) != 0x02014b50) { *err = "damaged zip directory"; return false; }
            ZipEntry z;
            z.method = rd16(&cd[p + 10]);
            z.crc = rd32(&cd[p + 16]);
            z.csize = rd32(&cd[p + 20]);
            z.usize = rd32(&cd[p + 24]);
            uint32_t nlen = rd16(&cd[p + 28]), elen = rd16(&cd[p + 30]), clen = rd16(&cd[p + 32]);
            z.offset = rd32(&cd[p + 42]);
            if (p + 46 + nlen > cd.size()) { *err = "damaged zip directory"; return false; }
            z.name.assign((const char*)&cd[p + 46], nlen);
            e_.push_back(z);
            p += 46 + nlen + elen + clen;
        }
        return true;
    }
    const std::vector<ZipEntry>& entries() const { return e_; }
    const ZipEntry* find(const std::string& n) const { for (auto& z : e_) if (z.name == n) return &z; return nullptr; }

    // Feeds the entry's uncompressed bytes to `sink` (return false from it to stop) and checks the CRC-32.
    bool stream(const ZipEntry& z, const std::function<bool(const uint8_t*, size_t)>& sink, std::string* err) {
        uint8_t lh[30];
        if (fseeko(f_, (off_t)z.offset, SEEK_SET) != 0 || fread(lh, 1, 30, f_) != 30 || rd32(lh) != 0x04034b50) { *err = "damaged entry " + z.name; return false; }
        uint64_t data = z.offset + 30 + rd16(lh + 26) + rd16(lh + 28);
        if (fseeko(f_, (off_t)data, SEEK_SET) != 0) { *err = "cannot seek to " + z.name; return false; }
        std::vector<uint8_t> in(1 << 20), out(1 << 20);
        uint32_t crc = (uint32_t)crc32(0, nullptr, 0);
        uint64_t left = z.csize, produced = 0;
        if (z.method == 0) {
            while (left > 0) {
                size_t n = left < in.size() ? (size_t)left : in.size();
                if (fread(in.data(), 1, n, f_) != n) { *err = "short read in " + z.name; return false; }
                crc = (uint32_t)crc32(crc, in.data(), (uInt)n);
                produced += n;
                left -= n;
                if (!sink(in.data(), n)) { *err = "stopped"; return false; }
            }
        } else if (z.method == 8) {
            z_stream zs;
            memset(&zs, 0, sizeof zs);
            if (inflateInit2(&zs, -MAX_WBITS) != Z_OK) { *err = "zlib init failed"; return false; }
            int rc = Z_OK;
            while (rc != Z_STREAM_END) {
                if (zs.avail_in == 0) {
                    size_t n = left < in.size() ? (size_t)left : in.size();
                    if (n == 0 || fread(in.data(), 1, n, f_) != n) { inflateEnd(&zs); *err = "short read in " + z.name; return false; }
                    left -= n;
                    zs.next_in = in.data();
                    zs.avail_in = (uInt)n;
                }
                zs.next_out = out.data();
                zs.avail_out = (uInt)out.size();
                rc = inflate(&zs, Z_NO_FLUSH);
                if (rc != Z_OK && rc != Z_STREAM_END) { inflateEnd(&zs); *err = "cannot unpack " + z.name; return false; }
                size_t got = out.size() - zs.avail_out;
                if (got) {
                    crc = (uint32_t)crc32(crc, out.data(), (uInt)got);
                    produced += got;
                    if (!sink(out.data(), got)) { inflateEnd(&zs); *err = "stopped"; return false; }
                }
            }
            inflateEnd(&zs);
        } else {
            *err = "unsupported compression in " + z.name;
            return false;
        }
        if (produced != z.usize || crc != z.crc) { *err = "checksum mismatch in " + z.name + " (a damaged copy?)"; return false; }
        return true;
    }

    bool read(const ZipEntry& z, std::vector<uint8_t>* outv, std::string* err) {
        outv->clear();
        outv->reserve(z.usize);
        return stream(z, [&](const uint8_t* p, size_t n) { outv->insert(outv->end(), p, p + n); return true; }, err);
    }

private:
    FILE* f_ = nullptr;
    std::vector<ZipEntry> e_;
};

bool ends_with(const std::string& s, const char* suf) {
    size_t n = strlen(suf);
    if (s.size() < n) return false;
    for (size_t i = 0; i < n; i++) if (tolower((unsigned char)s[s.size() - n + i]) != suf[i]) return false;
    return true;
}

bool mkdirs(const std::string& path) {   // mkdir -p
    std::string cur;
    for (size_t i = 0; i <= path.size(); i++) {
        if (i == path.size() || path[i] == '/') {
            if (!cur.empty() && mkdir(cur.c_str(), 0777) != 0 && errno != EEXIST) return false;
        }
        if (i < path.size()) cur += path[i];
    }
    return true;
}

bool safe_name(const std::string& n) {   // a name from inside a zip: relative, no '..'
    if (n.empty() || n[0] == '/') return false;
    size_t p = 0;
    while (p <= n.size()) {
        size_t q = n.find('/', p);
        if (q == std::string::npos) q = n.size();
        if (n.compare(p, q - p, "..") == 0) return false;
        p = q + 1;
    }
    return true;
}

// The port says which top-level names are the other languages (for Max Payne about 600 MB); they are left out unless all languages are wanted.
bool keep_name(const std::string& rel, bool all, const SetupConfig& cfg) {
    if (all) return true;
    std::string top = rel.substr(0, rel.find('/'));
    for (const std::string& p : cfg.skipPrefixes) if (top.compare(0, p.size(), p) == 0) return false;
    for (const std::string& n : cfg.skipNames) if (top == n) return false;
    return true;
}

}  // namespace

bool setup_unfinished(const SetupConfig& cfg, const std::string& root) {
    struct stat st;
    return stat((root + "/" + cfg.markerPrefix + "setup_incomplete").c_str(), &st) == 0;
}

uint64_t setup_free_bytes(const char* path) {
    struct statvfs v;
    if (statvfs(path, &v) != 0) return 0;
    return (uint64_t)v.f_bavail * v.f_frsize;
}

SetupSources setup_scan(const std::vector<std::string>& dirs, const SetupConfig& cfg) {
    SetupSources r;
    bool sawApk = false, sawObb = false;
    for (const std::string& d : dirs) {
        DIR* dir = opendir(d.c_str());
        if (!dir) continue;
        std::vector<std::string> names;
        while (dirent* e = readdir(dir)) names.push_back(e->d_name);
        closedir(dir);
        for (const std::string& n : names) {
            std::string full = d + "/" + n;
            if (ends_with(n, ".obb") && r.obb.empty()) { sawObb = true; r.obb = full; }
            if (ends_with(n, ".apk") && r.apk.empty()) {
                sawApk = true;
                ZipFile z;
                std::string err;
                if (!z.open(full, &err)) { SLOG("setup: %s: %s", full.c_str(), err.c_str()); r.status = SETUP_BAD_APK; continue; }
                const ZipEntry* lib = z.find(cfg.apkLibEntry);
                if (!lib) { SLOG("setup: %s has no %s", full.c_str(), cfg.apkLibEntry); r.status = SETUP_BAD_APK; continue; }
                std::vector<uint8_t> data;
                if (!z.read(*lib, &data, &err)) { SLOG("setup: %s: %s", full.c_str(), err.c_str()); continue; }
                char sha[65];
                sha256_hex(data.data(), data.size(), sha);
                if (strcmp(sha, cfg.supportedLibSha256) != 0) { SLOG("setup: %s holds a different game library (%s)", full.c_str(), sha); r.badSha = sha; r.status = SETUP_BAD_APK; continue; }
                r.apk = full;
                SLOG("setup: found the game APK %s", full.c_str());
            }
        }
    }
    if (!r.apk.empty() && !r.obb.empty()) r.status = SETUP_FOUND;
    else if (!r.apk.empty()) r.status = SETUP_NO_OBB;
    else if (r.status == SETUP_BAD_APK) {}   // an APK was there, but not the supported one
    else r.status = sawObb ? SETUP_NO_APK : SETUP_NO_FILES;
    (void)sawApk;
    return r;
}

int SetupJob::percent() const {
    uint64_t t = total_.load();
    if (t == 0) return 0;
    uint64_t d = doneBytes_.load();
    return d >= t ? 100 : (int)(d * 100 / t);
}
std::string SetupJob::status() const { std::lock_guard<std::mutex> l(mu_); return status_; }
std::string SetupJob::error() const { std::lock_guard<std::mutex> l(mu_); return error_; }
void SetupJob::set_status(const std::string& s) { std::lock_guard<std::mutex> l(mu_); status_ = s; }
bool SetupJob::fail(const std::string& why) {
    { std::lock_guard<std::mutex> l(mu_); error_ = why; }
    SLOG("setup failed: %s", why.c_str());
    ok_ = false;
    done_ = true;
    return false;
}

void SetupJob::run() {
    std::string err;
    ZipFile apk, obb;
    if (!apk.open(src_.apk, &err)) { fail(err); return; }
    if (!obb.open(src_.obb, &err)) { fail(err); return; }
    const ZipEntry* lib = apk.find(cfg_.apkLibEntry);
    if (!lib) { fail("the APK has no game library"); return; }

    // What will be written, and how much.
    struct Item { ZipFile* zip; const ZipEntry* e; std::string rel; };
    std::vector<Item> items;
    uint64_t total = lib->usize;
    for (const ZipEntry& e : obb.entries()) {
        if (e.name.empty() || e.name.back() == '/' || !safe_name(e.name) || !keep_name(e.name, all_, cfg_)) continue;
        items.push_back({&obb, &e, e.name});
        total += e.usize;
    }
    for (const ZipEntry& e : apk.entries()) {
        size_t plen = strlen(cfg_.apkAssetsPrefix);
        if (e.name.compare(0, plen, cfg_.apkAssetsPrefix) != 0 || e.name.back() == '/') continue;
        std::string rel = e.name.substr(plen);
        if (!safe_name(rel) || !keep_name(rel, all_, cfg_)) continue;
        items.push_back({&apk, &e, rel});
        total += e.usize;
    }
    total_ = total;
    if (!mkdirs(root_)) { fail("cannot create " + root_); return; }
    uint64_t free = setup_free_bytes(root_.c_str());
    if (free != 0 && free < total + (200ull << 20)) {
        char b[160];
        snprintf(b, sizeof b, "NOT ENOUGH FREE SPACE: %llu MB NEEDED, %llu MB FREE", (unsigned long long)((total + (200ull << 20)) >> 20), (unsigned long long)(free >> 20));
        fail(b);
        return;
    }

    // While this file exists the data is not complete, even if some of it is already there.
    std::string incomplete = root_ + "/" + cfg_.markerPrefix + "setup_incomplete";
    if (FILE* f = fopen(incomplete.c_str(), "w")) fclose(f);

    auto write_to = [&](ZipFile& z, const ZipEntry& e, const std::string& rel, std::string* e2) {
        std::string dst = root_ + "/" + rel;
        size_t slash = dst.rfind('/');
        if (slash != std::string::npos && !mkdirs(dst.substr(0, slash))) { *e2 = "cannot create the folder for " + rel; return false; }
        FILE* out = fopen(dst.c_str(), "wb");
        if (!out) { *e2 = "cannot write " + rel + " (" + strerror(errno) + ")"; return false; }
        bool wrote = true;
        bool ok = z.stream(e, [&](const uint8_t* p, size_t n) {
            if (fwrite(p, 1, n, out) != n) { wrote = false; return false; }
            doneBytes_ += n;
            return true;
        }, e2);
        if (fclose(out) != 0) wrote = false;
        if (!wrote) { *e2 = "cannot write " + rel + " (is the headset out of storage?)"; return false; }
        return ok;
    };

    set_status("CHECKING THE GAME LIBRARY");
    if (!write_to(apk, *lib, cfg_.libFileName, &err)) { fail(err); return; }
    size_t i = 0;
    for (const Item& it : items) {
        i++;
        char b[120];
        snprintf(b, sizeof b, "UNPACKING THE GAME DATA (%zu OF %zu)", i, items.size());
        set_status(b);
        if (!write_to(*it.zip, *it.e, it.rel, &err)) { fail(err); return; }
    }
    struct stat st;
    if (stat((root_ + "/" + cfg_.sentinelFile).c_str(), &st) != 0) { fail(std::string("THE OBB DOES NOT BELONG TO THIS APK (NO ") + cfg_.sentinelFile + ")"); return; }
    if (FILE* f = fopen((root_ + "/" + cfg_.markerPrefix + "data_1").c_str(), "w")) { fputs(all_ ? "all\n" : "en\n", f); fclose(f); }
    unlink(incomplete.c_str());
    SLOG("setup finished: %zu files, %llu bytes", items.size() + 1, (unsigned long long)total);
    ok_ = true;
    done_ = true;
}
