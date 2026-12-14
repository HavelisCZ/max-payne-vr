// First-run setup inside the headset (shared by the game ports): finds the user's own game APK and OBB in the app's folders (copied there from a computer
// with a plain file copy), checks the game library and unpacks the game data into the data folder, the same result as tools/setup.sh. Everything that
// belongs to one game (which library build, its names, the languages to skip) is in a SetupConfig that the port provides.
// No Android headers here, so the code also builds and runs on a desktop for testing.
#pragma once
#include <atomic>
#include <mutex>
#include <stdint.h>
#include <string>
#include <thread>
#include <vector>

struct SetupConfig {
    const char* supportedLibSha256;   // SHA-256 of the one game library build the port supports
    const char* apkLibEntry;          // where that library is inside the APK, e.g. "lib/arm64-v8a/libMaxPayne.so"
    const char* libFileName;          // what it is called in the data folder, e.g. "libMaxPayne.so"
    const char* sentinelFile;         // a file that must exist once everything is unpacked (it shows the OBB and the APK belong together), e.g. "x_data.ras"
    const char* markerPrefix;         // ".mpvr_": the files "<prefix>data_1" (which languages were copied) and "<prefix>setup_incomplete" in the data folder
    const char* apkAssetsPrefix;      // APK entries below this are unpacked into the data folder, without it, after the OBB's files, e.g. "assets/"
    std::vector<std::string> skipPrefixes;   // unless all languages are wanted: top-level names starting with one of these are not unpacked
    std::vector<std::string> skipNames;      // ... or equal to one of these
};

enum SetupFind { SETUP_FOUND, SETUP_NO_FILES, SETUP_NO_APK, SETUP_NO_OBB, SETUP_BAD_APK };

struct SetupSources {
    SetupFind status = SETUP_NO_FILES;
    std::string apk, obb;
    std::string badSha;   // SETUP_BAD_APK: the SHA-256 of the library in the APK that was found
};

// Looks for *.apk and *.obb files in the given folders. An APK counts when it holds cfg.apkLibEntry with the supported SHA-256.
SetupSources setup_scan(const std::vector<std::string>& dirs, const SetupConfig& cfg);

// True when an unpacking was started in `root` and did not finish.
bool setup_unfinished(const SetupConfig& cfg, const std::string& root);

class SetupJob {
public:
    // root = the game data folder (for example <files>/maxpayne).
    SetupJob(const SetupSources& src, const std::string& root, bool allLanguages, const SetupConfig& cfg) : src_(src), root_(root), all_(allLanguages), cfg_(cfg) {}
    ~SetupJob() { if (th_.joinable()) th_.join(); }
    void start() { th_ = std::thread([this] { run(); }); }
    void run();                       // synchronous (what the thread runs)
    bool finished() const { return done_.load(); }
    bool ok() const { return ok_.load(); }
    int percent() const;              // 0..100
    std::string status() const;       // what is happening, one short line
    std::string error() const;        // when !ok(): why
private:
    bool fail(const std::string& why);
    void set_status(const std::string& s);
    SetupSources src_;
    std::string root_;
    bool all_;
    SetupConfig cfg_;
    std::thread th_;
    std::atomic<bool> done_{false}, ok_{false};
    std::atomic<uint64_t> total_{0}, doneBytes_{0};
    mutable std::mutex mu_;
    std::string status_, error_;
};

// The free space (bytes) of the volume holding `path`, or 0 when unknown.
uint64_t setup_free_bytes(const char* path);
