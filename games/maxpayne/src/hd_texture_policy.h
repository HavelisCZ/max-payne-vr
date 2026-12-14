#pragma once
#include <string>
#include <vector>

namespace hd_textures {
// Resolve only an exact database path. Never replace an unrelated same-named image.
inline std::string canonical_path(const char* input) {
    if (!input || !*input) return {};
    std::string path(input);
    for (char& c : path) {
        if (c == '\\') c = '/';
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    }
    std::vector<std::string> parts;
    size_t pos = 0;
    while (pos < path.size()) {
        size_t end = path.find('/', pos);
        if (end == std::string::npos) end = path.size();
        std::string part = path.substr(pos, end-pos);
        if (part == "..") { if (parts.empty()) return {}; parts.pop_back(); }
        else if (!part.empty() && part != ".") parts.push_back(part);
        pos = end + 1;
    }
    std::string result;
    for (const auto& part : parts) { if (!result.empty()) result += '/'; result += part; }
    return result;
}
inline int match_path(const std::string& path) {
    if (path == "data/database/weapons/beretta/textures/beretta.jpg") return 0;
    if (path == "data/database/weapons/deserteagle/textures/d_eagle01.jpg") return 1;
    return -1;
}
struct RestartState {
    bool started = false, applied = false, failed = false;
    void start(bool enabled, bool ready) {
        if (started) return;
        started = true; applied = enabled && ready; failed = enabled && !ready;
    }
    bool pending(float requested) const { return (requested > 0.5f) != applied; }
};
}
