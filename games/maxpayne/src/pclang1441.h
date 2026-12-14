// MPVR_PCLANG_DEV1441: a PC language pack of Max Payne (Nexus "MP1 - <Language> Localization": .7z holding MP1_Full_<code>.mpm, or the
// .mpm / x_<language>.ras itself: a RAS archive with the dub as WAV) converted IN THE HEADSET into what Max Payne Mobile 1.7 reads for a
// language: a text archive in the English archive's place (the player's own x_english.ras with every file the pack also has replaced:
// stringtable, comics, HUD, fonts; menu fonts scaled to the mobile size) and a language sound bank (.msf) whose entries carry the voices as
// IMA ADPCM ("MPVRAD01"), played through the engine's mpg123 calls by the decoder shim in game.cpp. Nothing of a pack is in the APK.
// No Android headers: the same code runs in a test binary.
#pragma once
#include <atomic>
#include <mutex>
#include <stdint.h>
#include <string>

namespace pclang {
struct Progress {
    std::atomic<int> pct{0};
    std::mutex mu; std::string status;
    void set(const std::string& s) { std::lock_guard<std::mutex> l(mu); status = s; }
    std::string get() { std::lock_guard<std::mutex> l(mu); return status; }
};
struct Job {
    std::string src;       // .7z / .mpm / .ras
    std::string baseRas;   // the player's mobile x_english.ras
    std::string mainMsf;   // the player's MaxPayneSoundsv2.msf (names of the sounds)
    std::string outRas, outMsf, tmpDir;
};
typedef void (*LogFn)(const char*);
bool convert(const Job& j, Progress* pr, std::string* err, LogFn log);
// "ru-RU", "fr-FR" ... from a file name ("MP1_Full_ru-RU.mpm", "MP1 - Russian Localization-24-1-0.7z", "x_russian.ras"); "" when unknown
std::string code_from_name(const std::string& name);
// a RAS archive that carries WAV files (a PC pack), or a .7z / .mpm
bool is_pc_pack(const std::string& path);
// MPVR_CZ_INSTALLER_DEV1451: the Czech CreateInstall installers (MaxPayneCZ-*.exe; several joined by '|'): convert() then writes only the
// text archive (Job.outRas: the English slot, localization/cs-CZ/x_english.ras); Job.mainMsf / outMsf are not used
bool is_ci_pack(const std::string& path);

// The bank payload: "MPVRAD01", u32 rate, u16 channels, u16 block samples (1024), u32 samples per channel, u32 bytes of the entry,
// then blocks: per channel s16 predictor, u8 step index, u8 0, 512 bytes of nibbles (low first).
static const int kAdHdr = 24, kAdBlock = 1024;
inline int ad_block_bytes(int ch) { return ch * (4 + kAdBlock / 2); }
bool ad_header(const uint8_t* p, size_t n, int* rate, int* ch, uint32_t* samples, uint32_t* bytes);
void ad_decode_block(const uint8_t* blk, int ch, int16_t* out);   // kAdBlock * ch interleaved samples
}
