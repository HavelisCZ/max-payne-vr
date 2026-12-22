// Stand-in: this module is still in development and is not part of the public source. The entry points do nothing, so the rest builds and runs.
float g_ragdoll1599 = 0.f; float g_ragTune1601[6] = {100.f, 100.f, 100.f, 100.f, 100.f, 0.f};
bool rag1611_noshoot(const void*) { return false; }
void rag1611_install() {}
float rag1621_near(const void*, const float*) { return 0.f; }
bool rag1616_gun(const void*, const void*, float*, float*) { return false; }
void rag1599_seen(const void*) {}
void rag1601_placed(const void*, void*) {}
int rag1601_replay() { return 0; }
void rag1599_skin(void*) {}
void rag1607_pre(void*) {}
void rag1607_moved(const void*) {}
void rag1612_shot(const void*, const void*, const void*, const void*, const void*, bool) {}
void rag1612_done() {}
int rag1613_aim(const void*, const void*, const void*, const void*, const void*, float*, float*, float*) { return 0; }
float rag1612_damage(const void*, float f) { return f; }
void rag1599_kill(const void*) {}
void rag1599_tick(const void*) {}
void rag1599_reset() {}
void blade1209_swing(int, const char*, const float*, const float*, const float*) {}
bool blade1209_test() { return false; }
bool sword1210_game(int, const float[3][3], const float*) { return false; }
int sword1210_key(int) { return -1; }
void sword1210_nudge(int, bool, float, float, float, float, float) {}
void sword1210_save() {}
struct HostStereoFrame; void sword1210_house_tick(const HostStereoFrame&, bool) {}
void sword1210_frame(const HostStereoFrame&) {}
bool sword1210_hand_frame(int, const float*, const float*, const float*, const float*, float (*)[3]) { return false; }
void sword1210_nudge2(int, bool, float, float, float, float, float) {}
void sword1210_save2() {}
bool sword1226_claims(int) { return false; }
bool sword1228_hand_busy(int) { return false; }
bool sword1228_house_claims(int) { return false; }
void sword1227_fist_restore(const char*) {}
void sword1210_fist(int, const float*, const float (*)[3], const float* const*) {}
void sword1210_house_draw(const float*) {}
unsigned sword1210_buttons(unsigned) { return 0; }
void sword1210_text(const char*) {}
int fpsarms_hand_pts1303(int, float*, int); bool fpsarms_hand_mid1353(int, float*);
void rag1202_swing(int, int, int, float) {}
float g_melee1202 = 0.f;
namespace rag { struct V { float x, y, z; }; }
namespace ragg {
static bool man_near1353(const float*) { return false; }
static void hand_points1353(int, const rag::V*, int, const void*) {}
static void hand1352(int, const float*, const float*, const void*, const void*, bool, bool) {}
static void hold_palm1335(int, const float (*)[3], const float*, const void*, const void*, bool) {}
static bool hold_busy1335(int) { return false; }
static bool shield1335(const float*, const float*, const float*) { return false; }
}
float g_gore1183 = 0.f;
bool gore1183_draw(unsigned, int, unsigned, const void*) { return false; }
void gore1183_eye() {}
void gore1183_fx(const float*, const float*, const void*, float, float, float, float, int, int) {}
