#pragma once
int dyn_w1189(); int dyn_h1189();   /* MPVR_DYNRES_1189: the size of the 3D target now */

namespace cpu1271 {   /* MPVR_CPU_PARTS_1271 */
enum { kN = 8 };
static double acc[kN], lapT; static long nd; static int nf; static double tl;
static double ms() { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1e3 + ts.tv_nsec * 1e-6; }
static void add(int k, double d) { if (k >= 0 && k < kN) acc[k] += d; }
static void lap(int k) { const double t = ms(); if (k >= 0) add(k, t - lapT); lapT = t; }
static void frame() { nf++; const double t = ms(); if (tl <= 0.0) tl = t; if (t - tl < 5000.0) return;
    LOG("MPVR_CPU_PARTS_1271: CPU ms a frame (both eyes, 5 s): blood scene %.2f | street + dancer %.2f | hands %.2f | painkiller %.2f | weapons (rem_game_draw) %.2f | scope's enemy weapons %.2f | per-draw gore + outfit hooks %.2f | the game's GL draws %.2f (%.0f draws a frame)",
        acc[0] / nf, acc[1] / nf, acc[2] / nf, acc[3] / nf, acc[4] / nf, acc[7] / nf, acc[5] / nf, acc[6] / nf, (double)nd / nf);
    for (double& a : acc) a = 0.0; nd = 0; nf = 0; tl = t; }
}
// Included in game.cpp after its stereo state, before hk_gm_render.
// MPVR_CZ_V18_9_16_SCENE_SPACE_OCCLUSION_20261019
void rem_game_draw(const HostStereoEye& e, const HostHand* hands, float depthA, float depthB);   // armory.h (DEV366)
extern bool g_remEnemyOnly1270;   /* MPVR_SCOPE_ENEMY_GUNS_1270 (armory.h) */
/* MPVR_GORE_1183: the blood in the scene: the eye's camera as it is drawn (VR and cutscenes) */
void gore1183_eye(); void gore1183_fx(const float* R, const float* P, const void* room, float tx, float ty, float dA, float dB, int w, int h);
static struct { bool on; float R[9], P[3]; const void* room; const unsigned char* cam; } s_goreEye1183;
static void gore_eye_begin1183(const unsigned char* lrc, const unsigned char* cam) { auto& g = s_goreEye1183; gore1183_eye(); g.on = lrc && cam; if (!g.on) return; memcpy(g.R, lrc + 0x58, 36); memcpy(g.P, lrc + 0x7c, 12); memcpy(&g.room, lrc + 0x88, 8); g.cam = cam; }
static void gore_scene1183() {
    auto& g = s_goreEye1183; if (!g.on || !g_overrideOn) return; g.on = false; const float* p = (const float*)(g.cam + 0x154); const float w = p[11];
    if (std::isfinite(w) && w > 0.f && std::isfinite(p[10]) && std::isfinite(p[14]) && g_tanX > 0.f && g_tanY > 0.f) gore1183_fx(g.R, g.P, g.room, g_tanX, g_tanY, p[10] / w, p[14] / w, dyn_w1189(), dyn_h1189()); }   /* MPVR_DYNRES_1189 */
namespace vrhands_scene {
static void cpu1271_frame() { cpu1271::frame(); }   /* MPVR_CPU_PARTS_1271 */
struct Context {
    const HostStereoEye* eye=nullptr;
    const HostHand* hands=nullptr;
    const unsigned char* camera=nullptr;
    bool consumed=false;
};
static Context context;
static void (*original_stop_scene_fill)();
/* MPVR_SCENE_GPU_1244: GPU ms per frame of the game's eye render, in parts */
namespace gsc1244 { enum { kQ = 256, kN = 4 }; static GLuint q[kQ]; static signed char qk[kQ]; static unsigned head, tail; static bool ok; static int cur = -1;
static double acc[kN], tLog; static int nfr; static const char* const kName[kN] = {"game world + characters", "our layers (hands, weapons, blood)", "game after our layers", "scope's extra render"};
static void begin(int k) { if (cur >= 0) return; if (!ok) { glGenQueries(kQ, q); ok = true; } if (head - tail >= kQ - 1) return; const unsigned i = head % kQ; glBeginQuery(0x88BF, q[i]); qk[i] = (signed char)k; head++; cur = k; }
static void end() { if (cur < 0) return; glEndQuery(0x88BF); cur = -1; }
static void sw(int from, int to) { if (cur != from) return; end(); begin(to); }
static void frame() { if (cur >= 0) return; bool any = false; while (tail != head) { const unsigned i = tail % kQ; GLuint av = 0; glGetQueryObjectuiv(q[i], GL_QUERY_RESULT_AVAILABLE, &av); if (!av) break; GLuint ns = 0; glGetQueryObjectuiv(q[i], GL_QUERY_RESULT, &ns); if (qk[i] >= 0 && qk[i] < kN) acc[(int)qk[i]] += ns * 1e-6; tail++; any = true; } if (any) nfr++;
    const double t = now_s(); if (tLog <= 0.0) tLog = t; if (t - tLog > 5.0 && nfr > 0) { LOG("MPVR_SCENE_GPU_1244: GPU ms/frame (both eyes): %s %.2f | %s %.2f | %s %.2f | %s %.2f | total %.2f", kName[0], acc[0] / nfr, kName[1], acc[1] / nfr, kName[2], acc[2] / nfr, kName[3], acc[3] / nfr, (acc[0] + acc[1] + acc[2] + acc[3]) / nfr); for (double& a : acc) a = 0; nfr = 0; tLog = t; } } }
static void stop_scene_fill(){
    gsc1244::sw(0, 1);   /* MPVR_SCENE_GPU_1244 */
    { const double t1271 = cpu1271::ms(); gore_scene1183(); cpu1271::add(0, cpu1271::ms() - t1271); }   /* MPVR_GORE_1183: before the hands */   /* MPVR_CPU_PARTS_1271 */
    if(context.eye && !context.consumed && g_overrideOn && g_firstPerson>.5f){
        context.consumed=true;
        // P_Camera::prepare stores the LH projection row-major at +0x154.
        // Native GLSL uses WorldToView directly as clip coordinates (trace).
        // Express its z/w in metres without changing any hand/view transform.
        const float* p=reinterpret_cast<const float*>(context.camera+0x154);
        const float w=p[11];
        if(std::isfinite(w) && w>0.f && std::isfinite(p[10]) &&
           std::isfinite(p[14]) && g_worldScale>0.f){
            const float depthA=p[10]/w,depthB=p[14]/(w*g_worldScale);
            if(g_traceFrames>0){
                GLint fbo=0,vp[4];glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);glGetIntegerv(GL_VIEWPORT,vp);
                LOG("v18.9.16 hands before StopSceneFill: fbo=%d viewport=%d,%d,%d,%d depth=%g*z%+g eye=%p",fbo,vp[0],vp[1],vp[2],vp[3],depthA,depthB,(const void*)context.eye);
            }
            if(!context.hands){ const double t1271=cpu1271::ms(); ::g_remEnemyOnly1270=true; rem_game_draw(*context.eye,nullptr,depthA,depthB); ::g_remEnemyOnly1270=false; cpu1271::add(7,cpu1271::ms()-t1271); } else { cpu1271::lap(-1);   /* MPVR_CPU_PARTS_1271 */   /* MPVR_SCOPE_ENEMY_GUNS_1270 */
            roscoe_draw(*context.eye,depthA,depthB);   /* DEV1019: first: the street, behind everything of the scene */
            ragna_dancer_draw(*context.eye,depthA,depthB); cpu1271::lap(1);   /* MPVR_CPU_PARTS_1271 */   // DEV310: before the hands (opaque, against the scene depth)
            vrhands::draw(*context.eye,context.hands,grip_held(0),grip_held(1),
                          trigger_value(4),trigger_value(5),dyn_w1189(),dyn_h1189(),depthA,depthB);
            cpu1271::lap(2); painkiller_bottle_draw(*context.eye,depthA,depthB); cpu1271::lap(3);   // MPVR_PAINKILLER_0900   /* MPVR_CPU_PARTS_1271 */
            { HostHand hA844[2]={context.hands[0],context.hands[1]}; { if(::gun_kick_hands1537(hA844)){ static double lk; const double tk=now_s(); if(tk-lk>2.0){lk=tk;LOG("MPVR_GAME_RECOIL_GUN_1140: the weapons in the hands kick with the hands (the recoil)");} } } ::arms_cal_follow(hA844); rem_game_draw(*context.eye,hA844,depthA,depthB); }   // DEV366   // DEV844: the held things follow the hand calibration
            cpu1271::lap(4); rec_badge_draw(*context.eye);   // DEV308   /* MPVR_CPU_PARTS_1271 */
            }   /* MPVR_SCOPE_ENEMY_GUNS_1270 */
        }
    }
    gsc1244::sw(1, 2);   /* MPVR_SCENE_GPU_1244 */
    original_stop_scene_fill();
}
static bool install(){
    void* entry=dlsym(g_lib,"_Z13StopSceneFillv");
    bool ok=entry && hook_trampoline(entry,(void*)stop_scene_fill,(void**)&original_stop_scene_fill);
    LOG("MPVR_CZ_V18_9_16_SCENE_SPACE_OCCLUSION_20261019 hook=%d",int(ok));
    return ok;
}
} // namespace vrhands_scene
