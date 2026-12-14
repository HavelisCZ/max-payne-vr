#pragma once
// Included in game.cpp after its stereo state, before hk_gm_render.
// MPVR_CZ_V18_9_16_SCENE_SPACE_OCCLUSION_20261019
void rem_game_draw(const HostStereoEye& e, const HostHand* hands, float depthA, float depthB);   // armory.h (DEV366)
namespace vrhands_scene {
struct Context {
    const HostStereoEye* eye=nullptr;
    const HostHand* hands=nullptr;
    const unsigned char* camera=nullptr;
    bool consumed=false;
};
static Context context;
static void (*original_stop_scene_fill)();
static void stop_scene_fill(){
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
            roscoe_draw(*context.eye,depthA,depthB);   /* DEV1019: first: the street, behind everything of the scene */
            ragna_dancer_draw(*context.eye,depthA,depthB);   // DEV310: before the hands (opaque, against the scene depth)
            vrhands::draw(*context.eye,context.hands,grip_held(0),grip_held(1),
                          trigger_value(4),trigger_value(5),g_w,g_h,depthA,depthB);
            painkiller_bottle_draw(*context.eye,depthA,depthB);   // MPVR_PAINKILLER_0900
            { HostHand hA844[2]={context.hands[0],context.hands[1]}; { if(::gun_kick_hands1537(hA844)){ static double lk; const double tk=now_s(); if(tk-lk>2.0){lk=tk;LOG("MPVR_GAME_RECOIL_GUN_1140: the weapons in the hands kick with the hands (the recoil)");} } } ::arms_cal_follow(hA844); rem_game_draw(*context.eye,hA844,depthA,depthB); }   // DEV366   // DEV844: the held things follow the hand calibration
            rec_badge_draw(*context.eye);   // DEV308
        }
    }
    original_stop_scene_fill();
}
static bool install(){
    void* entry=dlsym(g_lib,"_Z13StopSceneFillv");
    bool ok=entry && hook_trampoline(entry,(void*)stop_scene_fill,(void**)&original_stop_scene_fill);
    LOG("MPVR_CZ_V18_9_16_SCENE_SPACE_OCCLUSION_20261019 hook=%d",int(ok));
    return ok;
}
} // namespace vrhands_scene
