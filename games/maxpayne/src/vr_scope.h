#pragma once
#include <atomic>
#include <cmath>
#include "gun.h"
bool armory_hand_full1610(int);   /* MPVR_SCOPE_KEEP_1239 */
bool host_thumbrest(int hand);   /* MPVR_SCOPE_TOUCH_1242 */
bool holster_sniper_usable();   // MPVR_SCOPE_USE_0910 (holsters.cpp)
extern int g_repHeld[2]; extern double g_repHeldT[2]; extern float g_heldM[2][16]; extern int g_heldRp[2]; extern float g_scopeM[16]; extern double g_scopeT;   /* DEV816 */ float host_grip_value(int hand);   /* DEV817 */ extern float g_puLens1347[3]; extern int g_scopeMn1347, g_heldMn1347[2];   /* MPVR_PU_DEV1347 */   // DEV805 (armory.h)

// MPVR_SCOPE_CAL_09550: temporary in-headset calibration, saved in mpvr_settings.txt (scopeoffsetx/y in cm, scopescale, scopezoom).
float g_scopeOffX=0.f,g_scopeOffY=0.f,g_scopeScale=1.f,g_scopeZoom=1.f;
float g_scopeOffZ=0.f;
float g_gsScopeOff[3]={0.f,0.f,0.f};   /* MPVR_GS_SCOPE_DEV1387: the game sniper's own (cm: right, up, forward) */ bool armory_gs_hand(int h); bool armory_gs_lens1387(const float* m, float* c);
// MPVR_SCOPE_DEFAULT_09556: the calibrated optic, taken over once from the saved calibration (mpvr_scope_default.txt).
float g_scopeBaseX=0.f,g_scopeBaseY=0.f,g_scopeBaseZ=0.f,g_scopeBaseScale=1.f,g_scopeBaseZoom=1.f;   // MPVR_SCOPE_FBO_09555: lens forward/back in cm (+ forward), lens only
// A rifle-mounted optic. Only its circular aperture receives the magnified
// render; the player's normal stereo camera and tracked hands never zoom.
extern float g_repOn[10]; extern bool g_repReady[10]; extern double g_heldT1257[2];   /* MPVR_SCOPE_PATH_1257 (armory.h) */
extern float g_heldHand1254[2][8], g_rawHand1255[2][8]; extern double g_rawT1255;   /* MPVR_SCOPE_FRESH_1254 / 1255 (armory.h) */
namespace vr_scope {
static std::atomic<bool> sniper{false},enabled{true};
static bool useDown,rendering,haveLens,imageReady,failed;
static const void* lastPlayer;
static int lastWeapon=-2;
static void (*originalCharacterZoom)(void*,bool);
static GLuint fbo,color,depth,program,vao;
static int width,height;
static float center[3],right[3],up[3],forward[3];
static HostStereoEye opticEye;
static float dot(const float* a,const float* b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static bool mnL;   // MPVR_PU_DEV1347: the lens is the Mosin's PU
static bool gsL;   /* MPVR_GS_SCOPE_DEV1387: the lens is the game sniper's */
static void gs_center1387(const float* m){armory_gs_lens1387(m,center);for(int k=0;k<3;k++)center[k]+=right[k]*(g_gsScopeOff[0]*.01f)+up[k]*(g_gsScopeOff[1]*.01f);static double tl;if(now_s()-tl>5.0){tl=now_s();LOG("MPVR_GS_SCOPE_DEV1387: the optic on THE GAME SNIPER: behind its own eyepiece, its own offsets %.2f %.2f %.2f cm (at %.3f %.3f %.3f)",g_gsScopeOff[0],g_gsScopeOff[1],g_gsScopeOff[2],center[0],center[1],center[2]);}}
static void mn_center1347(const float* m){float ax[3][3];for(int c=0;c<3;c++){const float l=fmaxf(sqrtf(dot(m+c*4,m+c*4)),1e-6f);for(int k=0;k<3;k++)ax[c][k]=m[c*4+k]/l;}for(int k=0;k<3;k++){const float a0=m[4+k]*.02f-m[8+k]*.03f+m[12+k];center[k]=a0+ax[0][k]*g_puLens1347[0]+ax[1][k]*(g_puLens1347[1]-.02f)+ax[2][k]*(g_puLens1347[2]+.03f);}}   // the Mosin is drawn 1:1 about its anchor (mn_fix {0, .02, -.03}): the same here
static void lens(float* c){for(int k=0;k<3;k++)c[k]=mnL?center[k]-forward[k]*.02f /* MPVR_SCOPE_KEEP_1240: the PU picture 2 cm nearer the eye */:gsL?center[k]+forward[k]*(g_gsScopeOff[2]*.01f):center[k]+forward[k]*((g_scopeBaseZ+g_scopeOffZ)*.01f);}
static bool playing(){return g_stereoOn&&g_firstPerson>.5f&&g_isInGame&&*g_isInGame&&!(g_isInMenu&&*g_isInMenu);}
static void refresh(const void* player){
    static auto arsenal=(const void*(*)(const void*))dlsym(g_lib,"_ZNK11X_Character16getWeaponArsenalEv");
    static auto byName=(int(*)(const void*,const char*))dlsym(g_lib,"_ZNK15X_WeaponArsenal17getWeaponIDByNameEPKc");
    static auto current=(int(*)(const void*))dlsym(g_lib,"_ZNK15X_WeaponArsenal17getActiveWeaponIDEv");
    const void* ar=player&&arsenal?arsenal(player):nullptr;
    const int id=ar&&current?current(ar):-1;
    const int sid=ar&&byName?byName(ar,"sniper"):-1;
    sniper=playing()&&sid>=0&&id==sid&&::holster_sniper_usable();   // MPVR_SCOPE_USE_0910: only while a hand holds it
    if(player!=lastPlayer||id!=lastWeapon){
        enabled=true;useDown=false;lastPlayer=player;lastWeapon=id;
        if(sniper&&originalCharacterZoom){originalCharacterZoom((void*)player,false);LOG("MPVR_SCOPE_09544: VR sniper equipped; legacy camera zoom cleared");}
    }
}

// Suppress legacy zoom in buttons(), without modifying engine code.
// The camera setter is only 8 bytes: a 16-byte trampoline there corrupts
// getFollowDistance(), which runs as soon as a level is started or loaded.
static void install(){
    originalCharacterZoom=(void(*)(void*,bool))dlsym(g_lib,"_ZN11X_Character15setSniperZoomOnEb");
    LOG("MPVR_SCOPE_09545: input zoom filtering; engine camera code untouched; reset=%d",int(originalCharacterZoom!=nullptr));
    LOG("MPVR_SCOPE_09548: rear lens +16cm forward; wide side view; rifle and shot axes unchanged");
}
static uint32_t buttons(uint32_t b,bool inPlay){
    const bool pressed=(b&4u)!=0;
    if(inPlay&&sniper){
        { static bool tw; static double tt; const bool th=::host_thumbrest(1); if(th&&!tw&&now_s()-tt>.3){tt=now_s();enabled=!enabled.load();LOG("MPVR_SCOPE_TOUCH_1242: the right touch: the optic %s",enabled?"ON":"OFF (nothing drawn)");} tw=th; }   /* MPVR_SCOPE_TOUCH_1242: not the use button */
        b&=~4u;
    }
    useDown=pressed;
    return b;
}
static void trackingVector(const float* world,const CamSave& base,float* out){
    float v[3]={dot(world,base.rot),dot(world,base.rot+3),-dot(world,base.rot+6)};
    const float c=cosf(g_refYaw),s=sinf(g_refYaw);
    out[0]=c*v[0]+s*v[2];out[1]=v[1];out[2]=-s*v[0]+c*v[2];
}
static void basisQuaternion(const float* r,const float* u,const float* f,float* q){
    // Columns are right, up, back in OpenXR tracking space.
    const float m[9]={r[0],u[0],-f[0],r[1],u[1],-f[1],r[2],u[2],-f[2]};
    const float t=m[0]+m[4]+m[8];
    if(t>0){float s=sqrtf(t+1)*2;q[3]=s*.25f;q[0]=(m[7]-m[5])/s;q[1]=(m[2]-m[6])/s;q[2]=(m[3]-m[1])/s;}
    else {int i=m[4]>m[0]?1:0;if(m[8]>m[i*3+i])i=2;int j=(i+1)%3,k=(i+2)%3;
        float s=sqrtf(1+m[i*3+i]-m[j*3+j]-m[k*3+k])*2;q[i]=s*.25f;q[j]=(m[j*3+i]+m[i*3+j])/s;q[k]=(m[k*3+i]+m[i*3+k])/s;q[3]=(m[k*3+j]-m[j*3+k])/s;}
}
static bool aligned(const HostStereoEye& eye){
    float L[3];lens(L);
    float d[3];for(int k=0;k<3;k++)d[k]=eye.pos[k]-L[k];
    const float relief=-dot(d,forward);
    const float radius2=dot(d,right)*dot(d,right)+dot(d,up)*dot(d,up);
    // Keep the image visible from an oblique rear view, not only inside
    // the original 6.5 cm cylinder. No extra render when the rifle is far away.
    const float viewRadius=.065f*g_scopeBaseScale*g_scopeScale+fmaxf(relief,0.f)*1.7320508f;
    (void)relief;(void)radius2;(void)viewRadius; const bool in=dot(d,d)<1.5f*1.5f;   /* MPVR_SCOPE_ALWAYS_1241: held = the picture from every angle */
    { static double tl; static bool was=true; if(was!=in&&now_s()-tl>1.0){tl=now_s();LOG("MPVR_SCOPE_ALWAYS_1241: the eye %.0f cm from the lens: the picture %s",sqrtf(dot(d,d))*100.f,in?"made":"NOT made (over 1.5 m)");} was=in; }
    return in;
}
// DEV805: the HD sniper: the lens on the rear of the model's scope (model space: 13.75 cm above the grip, 3.4 cm ahead of it), the drawn matrix of the hand that holds it
static bool hdLens,s_menu;static float s_menuDepth[2];
static HostHand s_now1254[2]; static bool s_nowOn1254;   /* MPVR_SCOPE_FRESH_1254: this frame's hands (begin), none while an eye draws (the matrix is this frame's then) */
static void fresh1254(int h, float* m) { const float* o = g_heldHand1254[h]; if (o[7] < .5f || g_rawHand1255[h][7] < .5f || now_s() - g_rawT1255 > .05) return;   /* MPVR_SCOPE_FRESH_1255: raw to raw */
    for (int k = 0; k < 3; k++) s_now1254[h].pos[k] = g_rawHand1255[h][k]; for (int k = 0; k < 4; k++) s_now1254[h].quat[k] = g_rawHand1255[h][3 + k];
    const Quat qo{-o[3], -o[4], -o[5], o[6]}; const Quat qn{s_now1254[h].quat[0], s_now1254[h].quat[1], s_now1254[h].quat[2], s_now1254[h].quat[3]};
    float a[3], b[3]; for (int c = 0; c < 3; c++) { qrot(qo, m + c * 4, a); qrot(qn, a, b); memcpy(m + c * 4, b, 12); }
    float p[3] = {m[12] - o[0], m[13] - o[1], m[14] - o[2]}; qrot(qo, p, a); qrot(qn, a, b); for (int k = 0; k < 3; k++) m[12 + k] = s_now1254[h].pos[k] + b[k];
    static double tl; if (now_s() - tl > 5.0) { tl = now_s(); LOG("MPVR_SCOPE_FRESH_1254: the rifle's matrix moved by the hand since its draw: %.1f cm", sqrtf((s_now1254[h].pos[0] - o[0]) * (s_now1254[h].pos[0] - o[0]) + (s_now1254[h].pos[1] - o[1]) * (s_now1254[h].pos[1] - o[1]) + (s_now1254[h].pos[2] - o[2]) * (s_now1254[h].pos[2] - o[2])) * 100.f); } }
static bool held_frame(){
    { static bool was; const bool gr=host_grip_value(0)>.3f||host_grip_value(1)>.3f||::armory_hand_full1610(0)||::armory_hand_full1610(1)||(g_repHeld[0]==8&&now_s()-g_repHeldT[0]<.25)||(g_repHeld[1]==8&&now_s()-g_repHeldT[1]<.25);   /* MPVR_SCOPE_KEEP_1240: the game says a hand holds the sniper */   /* MPVR_SCOPE_KEEP_1239: a hand that holds the rifle keeps the optic */ if(!gr){ if(was){was=false;LOG("MPVR_SCOPE_GONE_DEV817: no grip squeezed: the optic goes");} return false; } was=true; }   // DEV817: let go: gone at once
    for(int h=0;h<2;h++){
        { const bool any=(g_repHeld[0]==8&&now_s()-g_repHeldT[0]<.25)||(g_repHeld[1]==8&&now_s()-g_repHeldT[1]<.25);   /* MPVR_SCOPE_PATH_1257: the hand it was really drawn in */
          if(g_heldRp[h]!=8||!any||now_s()-g_heldT1257[h]>.1)continue; if(g_heldRp[1-h]==8&&g_heldT1257[1-h]>g_heldT1257[h])continue; }
        if(g_heldMn1347[h]<0)continue; mnL=g_heldMn1347[h]>0; { static double tl; const double late=now_s()-g_repHeldT[h]; if(late>=.08&&now_s()-tl>2.0){tl=now_s();LOG("MPVR_SCOPE_KEEP_1239: the hand's frame came %.0f ms late: the optic stays",late*1e3);} }   // MPVR_PU_DEV1347: a Mosin without its PU: iron sights
        float mF1254[16]; memcpy(mF1254, g_heldM[h], 64); fresh1254(h, mF1254); const float* m=mF1254;   /* MPVR_SCOPE_FRESH_1254 */
        const float lx=sqrtf(dot(m,m)),ly=sqrtf(dot(m+4,m+4)),lz=sqrtf(dot(m+8,m+8));
        if(lx<1e-4f||ly<1e-4f||lz<1e-4f)return false;
        for(int k=0;k<3;k++){right[k]=m[k]/lx;up[k]=m[4+k]/ly;forward[k]=-m[8+k]/lz;}
        gsL=!mnL&&armory_gs_hand(h);if(mnL)mn_center1347(m);else if(gsL)gs_center1387(m);else for(int k=0;k<3;k++)center[k]=m[12+k]+m[4+k]*.1375f-m[8+k]*.034f+right[k]*((g_scopeBaseX+g_scopeOffX)*.01f)+up[k]*((g_scopeBaseY+g_scopeOffY)*.01f);
        return true;
    }
    if(now_s()-g_scopeT<.25){   // DEV816: the front hand alone holds it
        mnL=g_scopeMn1347>0;   // MPVR_PU_DEV1347
        const float* m=g_scopeM; const float lx=sqrtf(dot(m,m)),ly=sqrtf(dot(m+4,m+4)),lz=sqrtf(dot(m+8,m+8)); if(lx<1e-4f||ly<1e-4f||lz<1e-4f)return false;
        for(int k=0;k<3;k++){right[k]=m[k]/lx;up[k]=m[4+k]/ly;forward[k]=-m[8+k]/lz;}
        gsL=!mnL&&(armory_gs_hand(0)||armory_gs_hand(1));if(mnL)mn_center1347(m);else if(gsL)gs_center1387(m);else for(int k=0;k<3;k++)center[k]=m[12+k]+m[4+k]*.1375f-m[8+k]*.034f+right[k]*((g_scopeBaseX+g_scopeOffX)*.01f)+up[k]*((g_scopeBaseY+g_scopeOffY)*.01f);
        static double tl; if(now_s()-tl>3.0){tl=now_s();LOG("MPVR_SCOPE_FRONT_DEV816: the optic on the sniper held by the front hand");}
        return true;
    }
    return false;
}
static void set_optic(const HostStereoEye& e){
    opticEye=e;for(int k=0;k<3;k++)opticEye.pos[k]=center[k]+forward[k]*.350f;
    basisQuaternion(right,up,forward,opticEye.quat);
    opticEye.tanX=opticEye.tanY=.12f/fmaxf(g_scopeBaseZoom*g_scopeZoom,.1f);   /* MPVR_PU_BIG_DEV1423: the PU as the other snipers */   // MPVR_PU_DEV1347: the PU 3.5x (6 deg)
    haveLens=true;hdLens=true;
    static double told;const double t=now_s();if(t-told>5.0){told=t;LOG("MPVR_SCOPE_DEV805: HD lens at %.3f %.3f %.3f, forward %.2f %.2f %.2f, eye %.3f %.3f %.3f, in the eye box %d, menu %d",center[0],center[1],center[2],forward[0],forward[1],forward[2],e.pos[0],e.pos[1],e.pos[2],(int)aligned(e),(int)s_menu);}
}
static void begin(const HostStereoFrame& sf,const CamSave& base,bool held){
    haveLens=false;imageReady=false;hdLens=false;s_menu=false;mnL=false;gsL=false;
    if(!sniper){
        if(fbo)glDeleteFramebuffers(1,&fbo);if(color)glDeleteTextures(1,&color);if(depth)glDeleteRenderbuffers(1,&depth);
        fbo=color=depth=0;width=height=0;return;
    }
    for(int h=0;h<2;h++){memcpy(g_rawHand1255[h],sf.hand[h].pos,12);memcpy(g_rawHand1255[h]+3,sf.hand[h].quat,16);g_rawHand1255[h][7]=sf.hand[h].valid?1.f:0.f;} g_rawT1255=now_s();   /* MPVR_SCOPE_FRESH_1255 */
    s_nowOn1254=true; const bool hf1254=held_frame(); s_nowOn1254=false;   /* MPVR_SCOPE_FRESH_1254 */
    if(hf1254){set_optic(sf.eye[0]);return;}   // DEV805
    { const bool hd=g_repOn[8]>.5f&&g_repReady[8];   /* MPVR_SCOPE_PATH_1257 */
      static double tl; if(held&&now_s()-tl>1.0){tl=now_s(); const double t=now_s(); LOG("MPVR_SCOPE_PATH_1257: no matrix of the held rifle (HD %d): hand 0: held %d drawn %d %.0f ms ago, Mosin %d | hand 1: held %d drawn %d %.0f ms ago, Mosin %d | front hand alone %.0f ms ago -> %s",
        (int)hd,g_repHeld[0],g_heldRp[0],(t-g_repHeldT[0])*1e3,g_heldMn1347[0],g_repHeld[1],g_heldRp[1],(t-g_repHeldT[1])*1e3,g_heldMn1347[1],(t-g_scopeT)*1e3,hd?"NO lens (the old camera lens never with the HD rifle)":"the old camera lens");}
      if(hd)return; }
    if(!held)return;
    const GunT* gun=g_gun[0].valid?g_gun:g_gun[1].valid?g_gun+1:nullptr;
    if(!gun)return;
    trackingVector(gun->ctrl,base,right);trackingVector(gun->ctrl+3,base,up);trackingVector(gun->ctrl+6,base,forward);
    float offset[3],p[3];for(int k=0;k<3;k++)offset[k]=(gun->to[k]-base.pos[k])/g_worldScale;
    trackingVector(offset,base,p);
    // Undo the shared, collision-corrected hand transform; this keeps the optic
    // rigidly attached to the same gun with one hand, two hands and either weapon hand.
    float correction[3]={g_leanCorr[0],g_leanCorr[1],-g_leanCorr[2]};
    const float c=cosf(g_refYaw),s=sinf(g_refYaw);
    const float ct[3]={c*correction[0]+s*correction[2],correction[1],-s*correction[0]+c*correction[2]};
    // Move the aperture 16 cm forward along the same rifle axis, from
    // above the stock to the rear of the model scope. Keep height and aim.
    for(int k=0;k<3;k++)center[k]=g_refPos[k]+p[k]-ct[k]+up[k]*.075f+forward[k]*.050f+right[k]*((g_scopeBaseX+g_scopeOffX)*.01f)+up[k]*((g_scopeBaseY+g_scopeOffY)*.01f);
    opticEye=sf.eye[0];for(int k=0;k<3;k++)opticEye.pos[k]=center[k]+forward[k]*.350f;
    basisQuaternion(right,up,forward,opticEye.quat);
    opticEye.tanX=opticEye.tanY=.12f/fmaxf(g_scopeBaseZoom*g_scopeZoom,.1f);
    haveLens=true;
}
static const char* vs=R"(#version 300 es
uniform vec3 uC,uR,uU;uniform vec2 uTan,uDepth;uniform float uS;out vec2 uv;
void main(){vec2 a=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.0:-1.0,(gl_VertexID>=2&&gl_VertexID<=4)?1.0:-1.0);uv=a*.5+.5;vec3 v=uC+(uR*a.x+uU*a.y)*uS;float z=-v.z;gl_Position=vec4(v.xy/uTan,uDepth.x*z+uDepth.y,z);})";
static const char* fs=R"(#version 300 es
precision highp float;uniform sampler2D uImage;uniform float uImageOn;in vec2 uv;out vec4 o;
void main(){vec2 p=(uv-.5)*2.;float r=length(p);if(r>1.)discard;
float rim=smoothstep(.83,.88,r);float line=1.-smoothstep(.004,.012,min(abs(p.x),abs(p.y)));
vec3 scene=texture(uImage,uv).rgb;scene*=1.-line*.92;
vec3 metal=vec3(.035,.04,.042)+vec3(.15)*pow(max(0.,dot(normalize(p+vec2(.001)),normalize(vec2(-1,1)))),8.);
float imageAlpha=uImageOn*(1.-smoothstep(.80,.86,r));
o=vec4(mix(scene,metal,rim),max(imageAlpha,rim));if(o.a<.02)discard;})";
static bool init(int w,int h){
    if(failed)return false;
    if(!program){
        GLuint a=glCreateShader(GL_VERTEX_SHADER),b=glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(a,1,&vs,nullptr);glCompileShader(a);glShaderSource(b,1,&fs,nullptr);glCompileShader(b);
        program=glCreateProgram();glAttachShader(program,a);glAttachShader(program,b);glLinkProgram(program);
        GLint ok;glGetProgramiv(program,GL_LINK_STATUS,&ok);glDeleteShader(a);glDeleteShader(b);
        if(!ok){LOG("MPVR_SCOPE_09544: optic shader failed");failed=true;return false;}
        glGenVertexArrays(1,&vao);
    }
    if(width!=w||height!=h){
        if(color)glDeleteTextures(1,&color);if(depth)glDeleteRenderbuffers(1,&depth);if(fbo)glDeleteFramebuffers(1,&fbo);
        glGenTextures(1,&color);glBindTexture(GL_TEXTURE_2D,color);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,w,h);
        glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,depth);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){LOG("MPVR_SCOPE_09544: optic framebuffer unavailable");failed=true;return false;}
        glClearColor(0,0,0,1);glDepthMask(GL_TRUE);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
        width=w;height=h;LOG("MPVR_SCOPE_09544: optic target ready %dx%d",w,h);
    }return true;
}
static void draw(const HostStereoEye& eye,const uint8_t* camera,int w,int h){
    if(!haveLens||failed)return;
    if(hdLens)held_frame();   // DEV805: the model of this frame
    GLint previous;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&previous);
    if(!init(w,h)){glBindFramebuffer(GL_FRAMEBUFFER,previous);return;}
    glBindFramebuffer(GL_FRAMEBUFFER,previous);glViewport(0,0,w,h);
    if(!enabled)return;   /* MPVR_SCOPE_TOUCH_1242: off = no lens at all */
    float L[3];lens(L);
    float c[3],r[3],u[3],d[3];for(int k=0;k<3;k++)d[k]=L[k]-eye.pos[k];
    if(dot(d,forward)<.02f){glBindFramebuffer(GL_FRAMEBUFFER,previous);return;}   // never a huge lens at or in front of the eye
    Quat q={-eye.quat[0],-eye.quat[1],-eye.quat[2],eye.quat[3]};qrot(q,d,c);qrot(q,right,r);qrot(q,up,u);
    glUseProgram(program);glUniform3fv(glGetUniformLocation(program,"uC"),1,c);glUniform3fv(glGetUniformLocation(program,"uR"),1,r);glUniform3fv(glGetUniformLocation(program,"uU"),1,u);
    glUniform2f(glGetUniformLocation(program,"uTan"),eye.tanX,eye.tanY);glUniform1f(glGetUniformLocation(program,"uS"),(hdLens?.03f:.052f)*g_scopeBaseScale*g_scopeScale);{static double t1423;if(mnL&&now_s()-t1423>5.0){t1423=now_s();LOG("MPVR_PU_BIG_DEV1423: the Mosin's PU drawn as big as the other snipers' scope (%.0f mm, tan %.3f)",(hdLens?30.f:52.f)*g_scopeBaseScale*g_scopeScale,eye.tanX);}}   // MPVR_PU_DEV1347: its eyepiece 25 mm
    if(s_menu)glUniform2f(glGetUniformLocation(program,"uDepth"),s_menuDepth[0],s_menuDepth[1]);else{   // DEV805
    const float* projection=(const float*)(camera+0x154);
    const float den=projection[11];
    if(!std::isfinite(den)||den<=0)return;
    glUniform2f(glGetUniformLocation(program,"uDepth"),projection[10]/den,projection[14]/(den*g_worldScale));}
    glUniform1f(glGetUniformLocation(program,"uImageOn"),enabled&&imageReady?1.f:0.f);
    glActiveTexture(GL_TEXTURE0);glBindSampler(0,0);glBindTexture(GL_TEXTURE_2D,color);glUniform1i(glGetUniformLocation(program,"uImage"),0);
    glEnable(GL_DEPTH_TEST);glDepthMask(s_menu?GL_TRUE:GL_FALSE);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,6);
    glBindVertexArray(0);glDisable(GL_BLEND);glDepthMask(GL_TRUE);
}
}
uint32_t vr_scope_filter_buttons(uint32_t b,bool inPlay){return vr_scope::buttons(b,inPlay);}
