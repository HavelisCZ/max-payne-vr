// MPVR_NAV_DEV1056 (AI STUDIO, 19. 11. 2026): the AI movement network of the level (database/levels/*.ai, X_MovementNode / X_MovementNodeArray of the engine)
// for the PC editor, read from the running game instead of guessing the file's frames. Included in gun.cpp before char_editor.h.
// Only when the PC editor's mailbox <root>/pc_inbox exists (a DEV machine), one hook is installed: X_MovementNode's constructor from the level file
// (X_MovementNode::X_MovementNode(R_MemoryFile*, X_MovementNodeArray*)); it calls the engine's own constructor first and then only remembers the node and its
// array (construction order = the order of the .ai file). Nothing of the engine is changed. NAVDUMP (mp_pc_link.h) writes <root>/mpvr_pc_nav_<level>.txt:
//   MPVR_PCNAV 1 / LEVEL|<name> / SCALE|<world scale>
//   A <array> <room index> <room id>                       an array of nodes and its room (X_MovementNodeArray::getRoom)
//   N <k> <array> <24 x 32-bit words of the node object>   the k-th node built, in hex (the editor finds which words are its position)
#include <sys/stat.h>
#include <thread>
#include <algorithm>
namespace navcap {
static std::vector<std::pair<void*, void*>> s_nodes; static double s_lastCtor; static bool s_hooked; static int s_batches;
static void (*orig_ctor)(void*, void*, void*);
static void hk_ctor(void* self, void* mf, void* arr) {
    orig_ctor(self, mf, arr);
    const double t = now_s(); if (t - s_lastCtor > 2.0) { s_nodes.clear(); s_batches++; } s_lastCtor = t;   // a new level is being loaded: the old nodes are gone
    if (s_nodes.size() < 60000) s_nodes.push_back({self, arr});
}
static void install() {
    struct stat st; const std::string inbox = std::string(g_root) + "/pc_inbox"; if (stat(inbox.c_str(), &st) != 0) { LOG("MPVR_NAV_DEV1056: no PC editor mailbox: the AI network is not watched"); return; }
    const char* sym = "_ZN14X_MovementNodeC1EP12R_MemoryFileP19X_MovementNodeArray"; void* f = dlsym(g_lib, sym);
    s_hooked = f && hook_symbol_size(g_libName, sym) >= 32 && hook_trampoline(f, (void*)hk_ctor, (void**)&orig_ctor);
    LOG("MPVR_NAV_DEV1056: AI network watch %s (constructor %p, %u bytes)", s_hooked ? "ON" : "OFF", f, f ? (unsigned)hook_symbol_size(g_libName, sym) : 0u);
}
static unsigned room_index(const void* room) { static auto getIdx = (int (*)(const void*))dlsym(g_lib, "_ZNK18X_LevelRuntimeRoom12getRoomIndexEv"); return room && getIdx ? (unsigned)getIdx(room) : 0xffffffffu; }
// on the main thread while the level is drawn (mp_pc_link.h checks live()); the file is written by a worker thread
static bool dump(const char* level, float scale, char* res, size_t rn) {
    if (!s_hooked) { snprintf(res, rn, "NAVDUMP: AI NETWORK NOT WATCHED (NO HOOK)"); return false; }
    if (s_nodes.empty()) { snprintf(res, rn, "NAVDUMP: NO NODES (RESTART THE MISSION ONCE)"); return false; }
    static auto getRoom = (void* (*)(void*))dlsym(g_lib, "_ZN19X_MovementNodeArray7getRoomEv"); std::vector<void*> arrs; std::string o; char b[400];
    snprintf(b, sizeof b, "MPVR_PCNAV 1\nLEVEL|%s\nSCALE|%.5f\nBATCH|%d\n", level, scale, s_batches); o += b;
    for (auto& n : s_nodes) if (std::find(arrs.begin(), arrs.end(), n.second) == arrs.end()) arrs.push_back(n.second);
    for (size_t i = 0; i < arrs.size(); i++) { void* r = getRoom ? getRoom(arrs[i]) : nullptr; snprintf(b, sizeof b, "A %zu %d %u\n", i, (int)room_index(r), surf_room_id(r)); o += b; }
    for (size_t k = 0; k < s_nodes.size(); k++) { const size_t ai = std::find(arrs.begin(), arrs.end(), s_nodes[k].second) - arrs.begin(); const uint32_t* w = (const uint32_t*)s_nodes[k].first; int l = snprintf(b, sizeof b, "N %zu %zu", k, ai);
        for (int j = 0; j < 24 && l < (int)sizeof b - 12; j++) l += snprintf(b + l, sizeof b - l, " %08x", w[j]); o += b; o += '\n'; }
    const std::string path = std::string(g_root) + "/mpvr_pc_nav_" + level + ".txt"; const size_t nn = s_nodes.size(), na = arrs.size();
    std::thread([o, path, nn, na] { const std::string part = path + ".part"; FILE* f = fopen(part.c_str(), "w"); if (!f) return; fwrite(o.data(), 1, o.size(), f); fclose(f); rename(part.c_str(), path.c_str()); LOG("MPVR_NAV_DEV1056: wrote %zu nodes in %zu arrays to %s", nn, na, path.c_str()); }).detach();
    snprintf(res, rn, "NAVDUMP: %zu NODES, %zu ARRAYS", nn, na); return true;
}
}  // namespace navcap
