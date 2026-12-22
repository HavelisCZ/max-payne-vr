extern "C" void gltag1520(const char* tag, int eye);   /* MPVR_GL_TRACE_DEV1520 */
#pragma once
bool gun_kick_hands1537(HostHand*);   /* MPVR_GAME_RECOIL_DEV1537 */
static HostHand s_raw1530[2];   /* MPVR_SLIDE_RACK_AIM_DEV1530: the controllers before any hand is pinned */
bool magsys_pin_hands_mv(HostHand* hh);   /* DEV1088 (mirova_magsys.h) */ bool armory_case_lid_pin(HostHand* hv);   /* DEV1280 (armory.h) */
#include <algorithm>
#include <cmath>
#include "vr_hands_calibration.h"
#include "vr_hands_data.h"
#include "vr_watch_face.h"
bool holster_adjusting1503();   /* MPVR_HOLSTER_SHOW_1275 */
#include "vr_watch_model_data.h"
#include "holsters.h"             // MPVR_HOLSTERS_0954: holstered weapons, drawn with the hands
#include "gun.h"                 // read active weapon, never change weapon physics
#include "wrist_hud.h"           // MPVR_WRIST_HUD_DEV23
#include "mp_editor_win_stub.h"
#include "vr_fpsarms.h"          // MPVR_FPS_ARMS_DEV399
extern float g_handVisibility;   // MPVR_HAND_VISIBILITY_DEV9: COMFORT > HAND VISIBILITY (settings.cpp), 1 = ON (default)
int gun_editor_batch(int idx, int* model, int* lod, const float** verts, int* vcount, const float** inst, int* icount); const float* gun_editor_w2t(float t[3]); int gun_editor_model_count(); int gun_editor_liquid(int idx, const float** verts, int* vcount, float* y0); unsigned gun_editor_serial(); float gun_editor_model_height(int m);   // DEV239 (gun.cpp): the level editor's instanced props
namespace vrhands {
// Keep the v18.9.10 watch marker: the checked watch optimization is preserved.
static const char kVersion[]="MPVR_CZ_V18_9_10_WATCH_ONLY_PERFORMANCE_20261018";
static const char kGripMarker[]="MPVR_CZ_V18_9_13_REAL_TWO_HAND_AIM_20261019";
struct V3 {float x,y,z;};
struct Vert {V3 p,normal,color;float u,v,material;};
static Vert v[150000];
static int n=0;
static GLuint prog=0,vao=0,vbo=0,watchTex=0,depthBuffer=0;
static GLuint dmVao=0,dmVbo=0,dmEbo=0;static GLsizei dmCount=0;static GLint dmLoc=-1,dmRLoc=-1,dmTLoc=-1;   // MPVR_DISCMAN_DEV17: static Discman buffers
static GLuint discTex=0;   // MPVR_DISCMAN_DEV16: Sony Discman texture (material 6, texture unit 2)
static GLuint atlasTex=0;   // MPVR_HOLSTER_MODELS_DEV11: textures of the weapon models in the holsters
static int depthW=0,depthH=0;
static bool failed=false;
static HostStereoEye currentEye;
static HostHand currentHand;
static Quat qEye,qHand;
static float tanX=1,tanY=1;
static int handSide=0;
// MPVR_PERF_09543 (see draw()): build state
static bool localSpace=false;           // eye_transform: build in LOCAL space (no eye rotation, no eye offset)
static GLuint wVao=0,wVbo=0,wEbo=0;     // static watch buffers
static GLsizei wOpaque=0,wGlass=0;
static bool wTried=false;
static uint64_t builtFrame=~0ull;
static bool builtMenu=false,builtWatch=false,builtGlass=false;
static int builtOpaque=0; static int s_hud1139a=-1, s_hud1139b=-1;   /* MPVR_WRIST_ONTOP_1139: the wrist HUD vertices */
static GLint uNativeDepth=-1,uFov=-1,uPhoto=-1,uAtlas=-1,uDisc=-1,uHud=-1;
static double g_perfHandsMs=0;   // MPVR_PERF_09543: milliseconds spent in vrhands::draw since the last perf log line
static constexpr float pi=3.14159265358979323846f;
static V3 add(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static V3 sub(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 mul(V3 a,float k){return {a.x*k,a.y*k,a.z*k};}
static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V3 unit(V3 a){float d=sqrtf(dot(a,a));return d>1.e-7f?mul(a,1/d):V3{0,1,0};}
static V3 neutral_pose(V3 p,int side){
    float a=(side==0?vrhands_calibration::LEFT_ROLL_DEG:vrhands_calibration::RIGHT_ROLL_DEG)*pi/180;
    float c=cosf(a),s=sinf(a);return {c*p.x-s*p.y,s*p.x+c*p.y,p.z};
}
// Hand aim and eye are both OpenXR LOCAL poses. Only mesh axes are calibrated.
// v18.9.5: final gentle placement tweak from passthrough comparison.
// Move both hands a little forward, slightly down, and slightly away from
// each other. Apply this as a LOCAL controller-space offset to all geometry
// (hands + sleeves + watch together), without changing any rotations.
static V3 hand_position_offset(){
    constexpr float kSide = 0.020f;      // 2 cm away from center
    constexpr float kDown = -0.010f;     // 1 cm down
    constexpr float kForward = 0.030f;   // 3 cm forward
    return {handSide==0 ? -kSide : kSide, kDown, kForward};
}
// v18.9.12: optional, weapon-only visual placement. Default ZERO ensures
// that BOTH hands keep the exact v18.9.11 pose whenever no gun is present.
// The gun model, muzzle, sights and physics are completely untouched.
static V3 gunLocalOffset[2]={{0,0,0},{0,0,0}};
static V3 gunWorldOffset[2]={{0,0,0},{0,0,0}};
static void update_gun_visuals(const HostHand hands[2],bool leftGrip,bool rightGrip){
    gunLocalOffset[0]=gunLocalOffset[1]={0,0,0};
    gunWorldOffset[0]=gunWorldOffset[1]={0,0,0};
    // The game knows which controller owns the weapon. Don't guess based
    // on the current scene/eye or move free hands when they hold nothing.
    const GunT* active=nullptr;
    int count=0;
    bool rightWeapon=false;
    for(int i=0;i<2;++i)if(g_gun[i].valid && g_gun[i].ws){
        active=&g_gun[i];++count;
        if(!g_gun[i].left)rightWeapon=true;
    }
    // The screenshot shows the right hand offset even with DUAL Berettas.
    // Correct that hand when its own pistol is present, also for dual wield.
    if(rightWeapon && hands[1].valid && !holster_hand_free(1) && !(g_handVisibility>.5f && fpsarms::active()))gunLocalOffset[1]={-.022f,.006f,-.012f};   // DEV281: only when the right hand holds the gun
    // Native place_gun() now determines whether the offhand really holds the
    // weapon and calculates its fore-end position from the TWO controller poses.
    // The native gun direction, muzzle flashes and projectile orientation follow
    // that same two-handed pose. Draw the supporting hand at this shared target.
    if(count!=1 || !active || !g_vrTwoHandAttached)return;
    const int support=g_vrTwoHandSupport;
    if(support<0 || support>1 || !hands[support].valid)return;
    const V3 goal={g_vrTwoHandTargetPos[0],g_vrTwoHandTargetPos[1],g_vrTwoHandTargetPos[2]};
    const V3 origin={hands[support].pos[0],hands[support].pos[1],hands[support].pos[2]};
    gunWorldOffset[support]=sub(goal,origin);
}
static V3 eye_transform(V3 p,bool direction){
    p=neutral_pose(p,handSide);
    if(g_handsModel<0.5f){float q[3]={p.x,p.y,p.z};fpsarms::hc_apply(handSide,q,direction);p={q[0],q[1],q[2]};}   /* DEV406: the hand on this weapon */
    if(!direction) p=add(add(p,hand_position_offset()),gunLocalOffset[handSide]);
    float a[3]={p.x,p.y,p.z},b[3],e[3];qrot(qHand,a,b);
    if(!direction){
        const V3 shift=gunWorldOffset[handSide];
        const float extra[3]={shift.x,shift.y,shift.z};
        for(int j=0;j<3;++j)b[j]+=currentHand.pos[j]-(localSpace?0.f:currentEye.pos[j])+extra[j];
    }
    if(localSpace)return {b[0],b[1],b[2]};   // MPVR_PERF_09543: LOCAL space, the eye transform is applied on the GPU
    qrot(qEye,b,e);return {e[0],e[1],e[2]};
}
static void emit(V3 p,V3 normal,V3 color,float material,float u=0,float t=0){
    if(n<int(sizeof(v)/sizeof(*v)))v[n++]={eye_transform(p,false),eye_transform(normal,true),color,u,t,material};
}
// RAII restores renderer state even if shader creation or depth allocation fails.
struct State {
    GLint program,vertexArray,buffer,viewport[4],active,texture,sampler,renderbuffer,depthFunc;
    GLint srcRGB,dstRGB,srcA,dstA,eqRGB,eqA;
    GLint unpack,unpackRow,unpackSkipRows,unpackSkipPixels,unpackBuffer;
    GLfloat depthRange[2],clearDepth;
    GLboolean depthMask,colorMask[4],enabled[9];
    static GLenum cap(int i){static const GLenum c[]={GL_DEPTH_TEST,GL_BLEND,GL_CULL_FACE,GL_SCISSOR_TEST,GL_STENCIL_TEST,GL_RASTERIZER_DISCARD,GL_POLYGON_OFFSET_FILL,GL_SAMPLE_ALPHA_TO_COVERAGE,GL_SAMPLE_COVERAGE};return c[i];}
    State(){
        glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vertexArray);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);glGetIntegerv(GL_VIEWPORT,viewport);
        glGetIntegerv(GL_ACTIVE_TEXTURE,&active);glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
        glGetIntegerv(GL_SAMPLER_BINDING,&sampler);glBindSampler(0,0);
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&renderbuffer);glGetIntegerv(GL_DEPTH_FUNC,&depthFunc);
        glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);glGetBooleanv(GL_COLOR_WRITEMASK,colorMask);
        glGetFloatv(GL_DEPTH_RANGE,depthRange);glGetFloatv(GL_DEPTH_CLEAR_VALUE,&clearDepth);
        glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB);glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);
        glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
        glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRGB);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqA);
        glGetIntegerv(GL_UNPACK_ALIGNMENT,&unpack);glGetIntegerv(GL_UNPACK_ROW_LENGTH,&unpackRow);
        glGetIntegerv(GL_UNPACK_SKIP_ROWS,&unpackSkipRows);glGetIntegerv(GL_UNPACK_SKIP_PIXELS,&unpackSkipPixels);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpackBuffer);
        for(int i=0;i<9;++i)enabled[i]=glIsEnabled(cap(i));
    }
    ~State(){
        glBindVertexArray(vertexArray);glBindBuffer(GL_ARRAY_BUFFER,buffer);glUseProgram(program);
        glBindTexture(GL_TEXTURE_2D,texture);glBindSampler(0,sampler);glActiveTexture(active);glBindRenderbuffer(GL_RENDERBUFFER,renderbuffer);
        glDepthFunc(depthFunc);glDepthMask(depthMask);glDepthRangef(depthRange[0],depthRange[1]);glClearDepthf(clearDepth);
        glColorMask(colorMask[0],colorMask[1],colorMask[2],colorMask[3]);
        glBlendFuncSeparate(srcRGB,dstRGB,srcA,dstA);glBlendEquationSeparate(eqRGB,eqA);
        glPixelStorei(GL_UNPACK_ALIGNMENT,unpack);glPixelStorei(GL_UNPACK_ROW_LENGTH,unpackRow);
        glPixelStorei(GL_UNPACK_SKIP_ROWS,unpackSkipRows);glPixelStorei(GL_UNPACK_SKIP_PIXELS,unpackSkipPixels);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpackBuffer);
        for(int i=0;i<9;++i)(enabled[i]?glEnable:glDisable)(cap(i));
        glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
    }
};
// The current native scene depth is used BEFORE StopSceneFill composites color.
// Projection coefficients are passed from the exact camera used for this eye.
static GLuint shader(GLenum kind,const char* src){
    GLuint s=glCreateShader(kind);glShaderSource(s,1,&src,nullptr);glCompileShader(s);
    GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){char msg[1024]={};glGetShaderInfoLog(s,sizeof(msg),nullptr,msg);LOG("vrhands shader: %s",msg);glDeleteShader(s);return 0;}return s;
}
static void init(){
    if(prog||failed)return;
    const char* vs=R"(#version 300 es
layout(location=0) in vec3 p;layout(location=1) in vec3 normal;
layout(location=2) in vec3 rgb;layout(location=3) in vec3 uvMaterial;
uniform vec2 fov;uniform vec2 nativeDepth;uniform float dm;uniform mat3 dmR;uniform vec3 dmT;out vec3 pos,N,col;out vec2 uv;flat out float material;
void main(){vec3 q=p;vec3 nn=normal;if(dm>.5){q=dmR*p+dmT;nn=dmR*normal;}pos=q;N=nn;col=rgb;uv=uvMaterial.xy;material=uvMaterial.z;
gl_Position=vec4(q.xy/fov,-nativeDepth.x*q.z+nativeDepth.y,-q.z);})";
    const char* fs=R"(#version 300 es
precision highp float;in vec3 pos,N,col;in vec2 uv;flat in float material;
uniform sampler2D photo,atlas,disc,hud;out vec4 color;
void main(){
if(material<.5){color=vec4(col,1);return;}
if(material>6.5){color=texture(hud,uv);return;}
vec3 n=normalize(N),view=normalize(-pos),light=normalize(vec3(-.4,.7,.6));
float diffuse=max(dot(n,light),0.);
if(material>5.5){vec3 t=texture(disc,uv).rgb;float s=pow(max(dot(n,normalize(light+view)),0.),24.);color=vec4(t*(.62+.38*diffuse)+vec3(s*.1),1);return;}
if(material>4.5){vec2 g=fract(uv);vec3 t=textureGrad(atlas,col.xy+g*col.z,dFdx(uv)*col.z,dFdy(uv)*col.z).rgb;
float s=pow(max(dot(n,normalize(light+view)),0.),32.);color=vec4(t*(.42+.58*diffuse)+vec3(s*.18),1);return;}
if(material>2.5&&material<3.5){color=vec4(texture(photo,uv).rgb*(.88+.12*diffuse),1);return;}
float spec=pow(max(dot(n,normalize(light+view)),0.),material<1.5?64.:20.);
if(material>3.5){float f=pow(1.-max(dot(n,view),0.),5.);color=vec4(.65,.77,.88,.025+.14*f+.17*spec);return;}
color=vec4(col*(.45+.55*diffuse)+vec3(spec*(material<1.5?.55:.035)),1);
})";
    GLuint a=shader(GL_VERTEX_SHADER,vs),b=shader(GL_FRAGMENT_SHADER,fs);
    if(!a||!b){if(a)glDeleteShader(a);if(b)glDeleteShader(b);failed=true;return;}
    GLuint p=glCreateProgram();glAttachShader(p,a);glAttachShader(p,b);glLinkProgram(p);glDeleteShader(a);glDeleteShader(b);
    GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){glDeleteProgram(p);failed=true;LOG("vrhands link failed");return;}
    prog=p;glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(v),nullptr,GL_STREAM_DRAW);
    for(int i=0;i<4;++i){glEnableVertexAttribArray(i);glVertexAttribPointer(i,3,GL_FLOAT,GL_FALSE,sizeof(Vert),(const void*)(size_t(i)*3*sizeof(float)));}
    glGenTextures(1,&watchTex);glBindTexture(GL_TEXTURE_2D,watchTex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,vrwatch_photo::width,vrwatch_photo::height,0,GL_RGB,GL_UNSIGNED_BYTE,vrwatch_photo::rgb);
    glGenerateMipmap(GL_TEXTURE_2D);LOG("MPVR_CZ_V18_9_16_SCENE_SPACE_OCCLUSION_20261019; vrhands ready: %s / %s",kVersion,kGripMarker);
    {   // MPVR_HOLSTER_MODELS_DEV11: weapon model atlas (8 px wrapped borders: mip levels up to 3 never mix two textures)
        int as=0;const uint32_t* px=holster_atlas(&as);
        if(px&&as>0){
            glGenTextures(1,&atlasTex);glBindTexture(GL_TEXTURE_2D,atlasTex);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,3);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,as,as,0,GL_RGB,GL_UNSIGNED_BYTE,px);glGenerateMipmap(GL_TEXTURE_2D);
            LOG("MPVR_HOLSTER_MODELS_DEV11: weapon model atlas %dx%d ready",as,as);
        }
    }
    {   // MPVR_DISCMAN_DEV16: Sony Discman texture (1024x1024, rows bottom first, mipmapped)
        int ds=0;const uint32_t* dp=discman_texture(&ds);
        if(dp&&ds>0){
            glGenTextures(1,&discTex);glBindTexture(GL_TEXTURE_2D,discTex);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,ds,ds,0,GL_RGB,GL_UNSIGNED_BYTE,dp);glGenerateMipmap(GL_TEXTURE_2D);
            LOG("MPVR_DISCMAN_DEV16: Discman texture %dx%d ready",ds,ds);
        }
        // MPVR_DISCMAN_DEV17: the Discman geometry goes to the GPU once (static buffers); each frame only a pose is passed to the shader
        int nv=0,ni=0;const uint16_t* ix=nullptr;const float* gv=discman_geometry(&nv,&ix,&ni);
        if(gv&&ix&&nv>0&&ni>0){
            static Vert dv[6500];
            if(nv<=int(sizeof(dv)/sizeof(*dv))){
                for(int i=0;i<nv;++i){const float* s=gv+8*i;dv[i]={{s[0],s[1],s[2]},{s[3],s[4],s[5]},{0,0,0},s[6],s[7],6.f};}
                glGenVertexArrays(1,&dmVao);glGenBuffers(1,&dmVbo);glGenBuffers(1,&dmEbo);
                glBindVertexArray(dmVao);glBindBuffer(GL_ARRAY_BUFFER,dmVbo);glBufferData(GL_ARRAY_BUFFER,sizeof(Vert)*size_t(nv),dv,GL_STATIC_DRAW);
                for(int i=0;i<4;++i){glEnableVertexAttribArray(i);glVertexAttribPointer(i,3,GL_FLOAT,GL_FALSE,sizeof(Vert),(const void*)(size_t(i)*3*sizeof(float)));}
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,dmEbo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(uint16_t)*size_t(ni),ix,GL_STATIC_DRAW);
                dmCount=ni;
                glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
                LOG("MPVR_DISCMAN_DEV17: Discman static buffers %d vertices, %d triangles",nv,ni/3);
            }
        }
    }
}
// Performance: the original v18.8 transformed each indexed triangle vertex
// separately for both eyes. A detailed case has many repeated indices.
// Cache eye-space positions/normals once per UNIQUE model vertex and preserve
// the exact same triangle order, surface materials, normals and photograph UVs.
// No geometric decimation: identical visible watch, far fewer qrot() calls.
// v18.9.10 -- OPTIMIZE ONLY WATCH GEOMETRY. The original v18.9.6
// eye_transform() remains used, byte-for-byte unchanged, for both hands,
// fingers and sleeves. Weapon grip and calibration are also untouched.
// A rigid controller->eye transform is reused for all watch vertices.
// This avoids two quaternion rotations per watch vertex and normal.
// Same watch geometry, triangle order, materials, glass and photo UVs.
static V3 watchAxisX, watchAxisY, watchAxisZ, watchOrigin;
static void prepare_watch_transform(){
    watchAxisX=eye_transform({1.f,0.f,0.f},true);
    watchAxisY=eye_transform({0.f,1.f,0.f},true);
    watchAxisZ=eye_transform({0.f,0.f,1.f},true);
    watchOrigin=eye_transform({0.f,0.f,0.f},false);
}
static V3 watch_transform(V3 p,bool direction){
    V3 r=add(add(mul(watchAxisX,p.x),mul(watchAxisY,p.y)),mul(watchAxisZ,p.z));
    return direction?r:add(r,watchOrigin);
}

template<std::size_t NV, std::size_t NI>
static void watch_part(const vrwatch_model::Vertex (&vertices)[NV],
                       const unsigned short (&indices)[NI],
                       unsigned count,float material,V3 color){
    // Separate specialization = separate cache for case, strap and glass.
    // Prepare the faster rigid transform ONLY inside the watch render path.
    prepare_watch_transform();
    static Vert cached[NV];
    const float inverseDiameter=.5f/vrwatch_model::dialRadius;
    for(std::size_t i=0;i<NV;++i){
        const auto& a=vertices[i];
        V3 p={a.p[0],a.p[1],a.p[2]},normal={a.n[0],a.n[1],a.n[2]};
        // Rotate ONLY the photographic dial 90 degrees COUNTERCLOCKWISE relative to v18.9.2.
        // This is 180 degrees relative to the upside-down v18.9.3 result.
        // Model case, strap, glass geometry, normals and render path remain unchanged.
        const float rawU=.5f+(p.x-vrwatch_model::dialCenter[0])*inverseDiameter;
        const float rawT=.5f+(p.z-vrwatch_model::dialCenter[2])*inverseDiameter;
        const float u=(material>2.5f && material<3.5f) ? 1.f-rawT : rawU;
        const float t=(material>2.5f && material<3.5f) ? rawU : rawT;
        if(material>3.5f)p=add(p,mul(normal,.00025f));
        cached[i]={watch_transform(p,false),watch_transform(normal,true),color,u,t,material};
    }
    const unsigned limit=std::min(count,(unsigned)NI);
    for(unsigned i=0;i<limit && n<(int)(sizeof(v)/sizeof(*v));++i){
        const unsigned index=indices[i];
        if(index<NV)v[n++]=cached[index];
    }
}
static void watch_opaque(){
    using namespace vrwatch_model;
    watch_part(caseVertices,caseIndices,caseIndexCount,1,{.46f,.49f,.52f});
    watch_part(strapVertices,strapIndices,strapIndexCount,2,{.085f,.064f,.048f});
    watch_part(glassVertices,glassIndices,glassIndexCount,3,{1,1,1});
}
static void ellipse_strip(float z0,float z1,float rx0,float ry0,float rx1,float ry1,V3 color){
    constexpr int segments=48;
    for(int j=0;j<segments;++j){
        float a=2*pi*j/segments,b=2*pi*(j+1)/segments;
        V3 na=unit({cosf(a)/rx0,sinf(a)/ry0,0}),nb=unit({cosf(b)/rx0,sinf(b)/ry0,0});
        float cx=vrwatch_model::wristCenter[0],cy=vrwatch_model::wristCenter[1];
        V3 p[4]={{cx+rx0*cosf(a),cy+ry0*sinf(a),z0},{cx+rx0*cosf(b),cy+ry0*sinf(b),z0},
                 {cx+rx1*cosf(a),cy+ry1*sinf(a),z1},{cx+rx1*cosf(b),cy+ry1*sinf(b),z1}};
        const int ix[]={0,2,1,1,2,3};
        for(int k:ix){V3 nn=(k%2)?nb:na;float l=.67f+.32f*fabsf(dot(nn,unit({-.43f,.77f,-.48f})));emit(p[k],nn,mul(color,l),0);}
    }
}
static void wrist_accessories(int side,bool arms=true){
    float start=side==0?vrwatch_model::sleeveStart:.080f;
    float rx=vrwatch_model::wristRadii[0],ry=vrwatch_model::wristRadii[1];
    if(arms){   // MPVR_HAND_VISIBILITY_DEV9: wrist skin and sleeve belong to the hand; the watch below always stays
    ellipse_strip(.067f,start+.001f,rx,ry,rx,ry,{.79f,.60f,.50f});
    ellipse_strip(start,start+.006f,rx+.001f,ry+.001f,rx+.003f,ry+.003f,{.64f,.64f,.63f});
    ellipse_strip(start+.006f,.19f,rx+.003f,ry+.003f,.040f,.032f,{.12f,.13f,.16f});
    ellipse_strip(.19f,.22f,.040f,.032f,.043f,.035f,{.10f,.11f,.14f});
    }
    if(side==0&&arms){if(wVao)builtWatch=true;else watch_opaque();}   // MPVR_PERF_09543: the static watch buffers when available   // MPVR_WATCH_WITH_HANDS_DEV25: HAND VISIBILITY OFF hides the watch with the hands (no watch floating in the air)
}

static bool add_mesh(int side, bool grip, float trigger){
    const auto* vertices= side==0 ? realhand_data::leftVertices : realhand_data::rightVertices;
    const auto* indices= side==0 ? realhand_data::leftIndices : realhand_data::rightIndices;
    const unsigned count=side==0 ? realhand_data::leftIndexCount : realhand_data::rightIndexCount;
    // While holding grip, rest the index finger halfway around the weapon.
    // The analogue fire trigger then smoothly closes it the remaining distance.
    // Without grip, trigger continues to animate the index finger normally.
    const float g=std::max(0.f,std::min(1.f,host_grip_value(side)));(void)grip;   /* DEV400: the fingers follow how far the grip is squeezed */
    const float fire=std::max(0.f,std::min(1.f,trigger));
    const float t=fire+(1.f-fire)*g*.50f;
    const float weights[4]={(1.f-g)*(1.f-t),g*(1.f-t),(1.f-g)*t,g*t};
    // Sample all animated vertices once. UltimateXR fingers run along +X;
    // MPVR procedural hands originally extend along local controller -Z.
    static V3 poses[2][5000];
    static_assert(realhand_data::leftVertexCount<5000 && realhand_data::rightVertexCount<5000,"mesh capacity");
    unsigned vcount=side==0?realhand_data::leftVertexCount:realhand_data::rightVertexCount;
    for(unsigned i=0;i<vcount;i++){
        float p[3]={0,0,0};
        for(int k=0;k<4;k++)for(int axis=0;axis<3;axis++) p[axis]+=weights[k]*vertices[i].position[k][axis]*.0001f;
        // Correct anatomies are already authored in two distinct meshes.
        // Palm +Y maps to local controller -Y as in Vice City VR;
        // inherited v17.5 independent wrist roll is applied during project().
        // UltimateXR right-hand mesh imported with opposite transverse handedness
        // for this MPVR mapping. Mirror its *lateral* axis only, not the
        // controller tracking or wrist rotation. Preserve left-hand anatomy.
        const float lateral = side==1 ? -p[2] : p[2];
        // v18.2 calibration: 2.5 cm further towards the controller relative
        // to v18.1 (+0.045 -> +0.070 metres in local +Z). No tracking changes.
        poses[side][i]={lateral,-p[1],.070f-p[0]};
    }
    int rendered=0;
    for(unsigned i=0;i<count;i+=3){
        unsigned a=indices[i],b=indices[i+1],c=indices[i+2];
        V3 pa=poses[side][a],pb=poses[side][b],pc=poses[side][c];
        if(n+3>(int)(sizeof(v)/sizeof(v[0])))break;
        V3 nn=unit(cross(sub(pb,pa),sub(pc,pa)));
        float l=.67f+.32f*fabsf(dot(nn,unit({-.43f,.77f,-.48f})));
        const auto& ca=vertices[a].color;
        const auto& cb=vertices[b].color;
        const auto& cc=vertices[c].color;
        emit(pa,nn,{ca[0]/255.f*l,ca[1]/255.f*l,ca[2]/255.f*l},0);
        emit(pb,nn,{cb[0]/255.f*l,cb[1]/255.f*l,cb[2]/255.f*l},0);
        emit(pc,nn,{cc[0]/255.f*l,cc[1]/255.f*l,cc[2]/255.f*l},0);
        rendered++;
    }
    return rendered>0;
}

// ---- MPVR_PERF_09543: hands, watch, holsters and wrist HUD without per-eye CPU geometry ------------------------------------------------------
// Before: for EACH EYE the whole hand / sleeve / watch / holster geometry was rebuilt on the CPU in that eye's space (about 110 000 vertices: the watch
// case and strap alone 76 000, the two hands 26 000, the holstered weapon models 6 000) and uploaded again with glBufferSubData (about 5 MB per eye,
// 10 MB per frame) into the buffer the other eye's draw was still using. Now:
//  - the watch (rigid) lives in static GPU buffers in its own model space, built once; each eye only passes its pose (the same dm path as the Discman);
//  - the rest is built ONCE per frame in the headset's LOCAL tracking space and uploaded once (orphaned stream buffer); each eye only passes its
//    LOCAL -> eye rotation and translation (p_eye = R (p - eye)). The same triangles, order, normals, colours, UVs and materials as before.
static void build_watch_buffers(){
    wTried=true;
    { static bool told; if (!told) { told = true; LOG("MPVR_NO_WATCH_DEV1470: the wristwatch is out of mpvr: not built, not drawn"); } return; }
    using namespace vrwatch_model;
    std::vector<Vert> vv;std::vector<uint32_t> ii;
    const float inverseDiameter=.5f/dialRadius;
    auto part=[&](const auto& vertices,const auto& indices,unsigned count,float material,V3 color){
        const std::size_t NV=sizeof(vertices)/sizeof(*vertices),NI=sizeof(indices)/sizeof(*indices);
        const uint32_t base=(uint32_t)vv.size();
        for(std::size_t i=0;i<NV;++i){   // as watch_part(), in watch model space
            const auto& a=vertices[i];
            V3 p={a.p[0],a.p[1],a.p[2]},normal={a.n[0],a.n[1],a.n[2]};
            const float rawU=.5f+(p.x-dialCenter[0])*inverseDiameter;
            const float rawT=.5f+(p.z-dialCenter[2])*inverseDiameter;
            const float u=(material>2.5f && material<3.5f) ? 1.f-rawT : rawU;
            const float t=(material>2.5f && material<3.5f) ? rawU : rawT;
            if(material>3.5f)p=add(p,mul(normal,.00025f));
            vv.push_back({p,normal,color,u,t,material});
        }
        const unsigned limit=std::min(count,(unsigned)NI);
        for(unsigned i=0;i<limit;++i){const unsigned index=indices[i];if(index<NV)ii.push_back(base+index);}
    };
    part(caseVertices,caseIndices,caseIndexCount,1,{.46f,.49f,.52f});
    part(strapVertices,strapIndices,strapIndexCount,2,{.085f,.064f,.048f});
    part(glassVertices,glassIndices,glassIndexCount,3,{1,1,1});
    wOpaque=(GLsizei)ii.size();
    part(glassVertices,glassIndices,glassIndexCount,4,{1,1,1});
    wGlass=(GLsizei)ii.size()-wOpaque;
    glGenVertexArrays(1,&wVao);glGenBuffers(1,&wVbo);glGenBuffers(1,&wEbo);
    glBindVertexArray(wVao);glBindBuffer(GL_ARRAY_BUFFER,wVbo);glBufferData(GL_ARRAY_BUFFER,sizeof(Vert)*vv.size(),vv.data(),GL_STATIC_DRAW);
    for(int i=0;i<4;++i){glEnableVertexAttribArray(i);glVertexAttribPointer(i,3,GL_FLOAT,GL_FALSE,sizeof(Vert),(const void*)(size_t(i)*3*sizeof(float)));}
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,wEbo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(uint32_t)*ii.size(),ii.data(),GL_STATIC_DRAW);
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    LOG("MPVR_PERF_09543: static watch buffers %zu vertices, %d + %d indices",vv.size(),(int)wOpaque,(int)wGlass);
}
// LOCAL -> this eye (column-major 3x3 and translation), for the stream geometry.
static void eye_matrix(float m[9],float t[3]){
    const float ex[3]={1,0,0},ey[3]={0,1,0},ez[3]={0,0,1};
    qrot(qEye,ex,m);qrot(qEye,ey,m+3);qrot(qEye,ez,m+6);
    for(int r=0;r<3;r++)t[r]=-(m[r]*currentEye.pos[0]+m[3+r]*currentEye.pos[1]+m[6+r]*currentEye.pos[2]);
}
static void set_pose(const float m[9],const float t[3]){glUniform1f(dmLoc,1.f);glUniformMatrix3fv(dmRLoc,1,GL_FALSE,m);glUniform3fv(dmTLoc,1,t);}
// The watch model -> this eye (the same rigid transform watch_part() used).
static void watch_pose(const HostHand& left){
    handSide=0;currentHand=left;qHand={left.quat[0],left.quat[1],left.quat[2],left.quat[3]};
    prepare_watch_transform();
    const float m[9]={watchAxisX.x,watchAxisX.y,watchAxisX.z,watchAxisY.x,watchAxisY.y,watchAxisY.z,watchAxisZ.x,watchAxisZ.y,watchAxisZ.z};
    const float t[3]={watchOrigin.x,watchOrigin.y,watchOrigin.z};
    set_pose(m,t);
}
// DEV239/244: the level editor's glass props, GPU-instanced: one buffer of instances (world x y z yaw / scale, world scale, drink, fill) per model and level of detail, kept on the GPU
// and sent again only when the list changed (not every frame); the vertex shader puts each one into the world, the world into tracking space (this eye's affine map from gun.cpp) and
// that into the eye. Drinks first, then the glass over them, far levels first; blended, no depth writes. Everything is created on the first frame, before a prop is in sight.
static GLuint iProg=0,iVao[64]={},iLVao[64]={},iMeshV[64]={},iMeshL[64]={},iInst[64]={};static unsigned iSerial[64]={};static int iCount[64]={};
static GLint iFov=-1,iDepth=-1,iR=-1,iT=-1,iW=-1,iWT=-1,iMode=-1,iY0=-1,iH=-1;static bool iFailed=false;
static void inst_init(){
    const char* vs=R"(#version 300 es
layout(location=0) in vec3 p;layout(location=1) in vec3 nrm;layout(location=4) in vec4 a;layout(location=5) in vec4 b;
uniform vec2 fov;uniform vec2 nativeDepth;uniform mat3 dmR;uniform mat3 w2t;uniform vec3 dmT;uniform vec3 w2tT;uniform float mode;uniform float y0;out vec3 pos,N;out float vy;flat out float lt;
void main(){float c=cos(a.w),s=sin(a.w);vec3 pp=p;lt=0.;vy=p.y;
if(mode>.5){pp.y=y0+(p.y-y0)*b.w;lt=b.z;}
vec3 pr=vec3(c*pp.x+s*pp.z,pp.y,-s*pp.x+c*pp.z),nr=vec3(c*nrm.x+s*nrm.z,nrm.y,-s*nrm.x+c*nrm.z);
vec3 w=pr*(b.x*b.y)+a.xyz;vec3 q=dmR*(w2t*w+w2tT)+dmT;pos=q;N=dmR*(w2t*nr);
gl_Position=(mode>.5&&b.z<.5)?vec4(0.,0.,2.,1.):vec4(q.xy/fov,-nativeDepth.x*q.z+nativeDepth.y,-q.z);})";
    const char* fs=R"(#version 300 es
precision highp float;in vec3 pos,N;in float vy;flat in float lt;uniform float mode;uniform float hgt;out vec4 color;
void main(){vec3 n=normalize(N),v=normalize(-pos),L=normalize(vec3(-.4,.7,.6)),L2=normalize(vec3(.6,.3,-.5));
if(dot(n,v)<0.)n=-n;float ndv=max(dot(n,v),0.),g=1.-ndv,f=g*g;f=f*f*g;
float sp=max(dot(n,normalize(L+v)),0.);sp*=sp;sp*=sp;sp*=sp;sp*=sp;float sp2=max(dot(n,normalize(L2+v)),0.);sp2*=sp2;sp2*=sp2;sp2*=sp2;
float d=max(dot(n,L),0.);
if(mode>.5){vec3 c0=lt<1.5?vec3(.78,.42,.07):lt<2.5?vec3(.82,.92,.96):lt<3.5?vec3(.50,.22,.06):vec3(.36,.02,.07);
float al=lt<1.5?.66:lt<2.5?.20:lt<3.5?.78:.86;
vec3 c=c0*(.40+.55*d)*(.62+.38*ndv)+vec3(sp*.30+sp2*.12+f*.06);color=vec4(c,al);return;}
float base=1.-smoothstep(.004,.014,vy),rim=smoothstep(hgt-.004,hgt-.0008,vy);
vec3 tint=vec3(.78,.90,.88)*(.55+.45*d);
vec3 c=mix(tint,vec3(1.),clamp(sp*1.2+sp2*.5+rim*.6,0.,1.));
float al=.05+.20*f+.28*sp+.12*sp2+.30*base+.25*rim;color=vec4(c,clamp(al,0.,.85));})";
    GLuint a=shader(GL_VERTEX_SHADER,vs),b=shader(GL_FRAGMENT_SHADER,fs);
    if(!a||!b){if(a)glDeleteShader(a);if(b)glDeleteShader(b);iFailed=true;return;}
    GLuint p=glCreateProgram();glAttachShader(p,a);glAttachShader(p,b);glLinkProgram(p);glDeleteShader(a);glDeleteShader(b);
    GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){glDeleteProgram(p);iFailed=true;LOG("vrhands instanced link failed");return;}
    iProg=p;iFov=glGetUniformLocation(p,"fov");iDepth=glGetUniformLocation(p,"nativeDepth");iR=glGetUniformLocation(p,"dmR");iT=glGetUniformLocation(p,"dmT");iW=glGetUniformLocation(p,"w2t");iWT=glGetUniformLocation(p,"w2tT");
    iMode=glGetUniformLocation(p,"mode");iY0=glGetUniformLocation(p,"y0");iH=glGetUniformLocation(p,"hgt");
}
static void inst_vao(GLuint& vao,GLuint& vbo,int idx,const float* vp,int vc){   // a model's mesh (static) with this batch's instance buffer
    glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(float)*6*size_t(vc),vp,GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,24,(const void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,24,(const void*)12);
    glBindBuffer(GL_ARRAY_BUFFER,iInst[idx]);
    glEnableVertexAttribArray(4);glVertexAttribPointer(4,4,GL_FLOAT,GL_FALSE,32,(const void*)0);glVertexAttribDivisor(4,1);
    glEnableVertexAttribArray(5);glVertexAttribPointer(5,4,GL_FLOAT,GL_FALSE,32,(const void*)16);glVertexAttribDivisor(5,1);
}
static void inst_draw(const float em[9],const float et[3],float tanX,float tanY,float depthA,float depthB){
    if(iFailed)return;
    const int models=gun_editor_model_count();if(models<=0||models*4>64)return;
    if(!iProg){inst_init();if(!iProg)return;}
    // resources first (once): the meshes, the instance buffers, the vertex arrays
    for(int idx=0;idx<models*4;++idx){
        if(iVao[idx])continue;int mo,lo,vc,ic;const float *vp,*ip,*lp;int lc;float y0;
        if(!gun_editor_batch(idx,&mo,&lo,&vp,&vc,&ip,&ic)||vc<=0)continue;
        glGenBuffers(1,&iInst[idx]);inst_vao(iVao[idx],iMeshV[idx],idx,vp,vc);
        if(gun_editor_liquid(idx,&lp,&lc,&y0)&&lc>0)inst_vao(iLVao[idx],iMeshL[idx],idx,lp,lc);
    }
    float wt[3];const float* wm=gun_editor_w2t(wt);if(!wm)return;
    const unsigned serial=gun_editor_serial();bool any=false;
    for(int idx=0;idx<models*4;++idx){
        if(!iVao[idx])continue;int mo,lo,vc,ic;const float *vp,*ip;
        if(!gun_editor_batch(idx,&mo,&lo,&vp,&vc,&ip,&ic))continue;
        if(iSerial[idx]!=serial){glBindBuffer(GL_ARRAY_BUFFER,iInst[idx]);if(ic>0)glBufferData(GL_ARRAY_BUFFER,sizeof(float)*8*size_t(ic),ip,GL_STATIC_DRAW);iSerial[idx]=serial;iCount[idx]=ic;}   // sent only when the list changed
        if(iCount[idx]>0)any=true;
    }
    if(!any)return;
    glUseProgram(iProg);glUniform2f(iFov,tanX,tanY);glUniform2f(iDepth,depthA,depthB);glUniformMatrix3fv(iR,1,GL_FALSE,em);glUniform3fv(iT,1,et);glUniformMatrix3fv(iW,1,GL_FALSE,wm);glUniform3fv(iWT,1,wt);
    glEnable(GL_BLEND);glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);glDepthMask(GL_FALSE);
    glUniform1f(iMode,1.f);   // the drink inside the glasses first (the glass is drawn over it)
    for(int l=2;l>=0;--l)for(int m=0;m<models;++m){
        const int idx=m*4+l;if(!iLVao[idx]||iCount[idx]<=0)continue;int mo,lo,vc,ic;const float *vp,*ip,*lp;int lc;float y0;
        if(!gun_editor_liquid(idx,&lp,&lc,&y0))continue;
        glUniform1f(iY0,y0);glBindVertexArray(iLVao[idx]);glDrawArraysInstanced(GL_TRIANGLES,0,lc,iCount[idx]);
    }
    glUniform1f(iMode,0.f);
    for(int l=3;l>=0;--l)for(int m=0;m<models;++m){
        const int idx=m*4+l;if(!iVao[idx]||iCount[idx]<=0)continue;int mo,lo,vc,ic;const float *vp,*ip;
        if(!gun_editor_batch(idx,&mo,&lo,&vp,&vc,&ip,&ic))continue;
        glUniform1f(iH,gun_editor_model_height(m));glBindVertexArray(iVao[idx]);glDrawArraysInstanced(GL_TRIANGLES,0,vc,iCount[idx]);
    }
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glUseProgram(prog);
}
static void draw(const HostStereoEye& eye,const HostHand hands[2],bool leftGrip,bool rightGrip,float leftTrigger,float rightTrigger,int w,int h,float depthA,float depthB,bool menuOnly=false){
    if((!hands[0].valid&&!hands[1].valid)||eye.tanX<=.01f||eye.tanY<=.01f||w<=0||h<=0)return;
    struct PerfScope{double t0;~PerfScope(){g_perfHandsMs+=(now_s()-t0)*1000.0;}} perfScope{now_s()};
    State state;init();if(!prog)return;
    if(dmLoc<0){dmLoc=glGetUniformLocation(prog,"dm");dmRLoc=glGetUniformLocation(prog,"dmR");dmTLoc=glGetUniformLocation(prog,"dmT");}
    if(uFov<0){uNativeDepth=glGetUniformLocation(prog,"nativeDepth");uFov=glGetUniformLocation(prog,"fov");uPhoto=glGetUniformLocation(prog,"photo");
        uAtlas=glGetUniformLocation(prog,"atlas");uDisc=glGetUniformLocation(prog,"disc");uHud=glGetUniformLocation(prog,"hud");}
    if(!wTried)build_watch_buffers();
    currentEye=eye;qEye={-eye.quat[0],-eye.quat[1],-eye.quat[2],eye.quat[3]};tanX=eye.tanX;tanY=eye.tanY;
    { s_raw1530[0]=hands[0]; s_raw1530[1]=hands[1]; static HostHand pin775[2]; pin775[0]=hands[0]; pin775[1]=hands[1]; const bool mp=::magsys_pin_hands_mv(pin775); const bool lp=::armory_case_lid_pin(pin775); if(mp||lp) hands=pin775; } { static HostHand k1537[2]; k1537[0]=hands[0]; k1537[1]=hands[1]; if(::gun_kick_hands1537(k1537)) hands=k1537; }   /* MPVR_GAME_RECOIL_DEV1537 */   /* DEV1280: + the hand on the case lid */   /* DEV1088: the hand on the magazine it puts in */
    if(builtFrame!=g_frame||builtMenu!=menuOnly){   // once per frame (the second eye reuses it)
        builtFrame=g_frame;builtMenu=menuOnly;builtWatch=builtGlass=false;
        n=0;localSpace=true;
        if(menuOnly){gunLocalOffset[0]=gunLocalOffset[1]={0,0,0};gunWorldOffset[0]=gunWorldOffset[1]={0,0,0};}
        else update_gun_visuals(hands,leftGrip,rightGrip);
        if(g_handsModel<.5f){g_handsModel=1.f;LOG("MPVR_NO_LOWPOLY_HANDS_DEV1471: HANDS MODEL ORIGINAL (the low-poly hands) is gone: FPS ARMS");}
        fpsarms::set_raw(hands); fpsarms::set_menu(menuOnly);   // DEV475   /* DEV487 */
        for(int s=0;s<2;++s){   /* DEV483: DEV466 order undone */   // DEV466: the gun hand first (the foregrip hand reads it)
            fpsarms::hide(s);   // DEV399: drawn only when posed below
            if(!hands[s].valid)continue;
            handSide=s;currentHand=hands[s];qHand={hands[s].quat[0],hands[s].quat[1],hands[s].quat[2],hands[s].quat[3]};
            // MPVR_HAND_VISIBILITY_DEV9: OFF skips only the hand/sleeve geometry; tracking, grip, fingers state, guns, holsters and the watch are unchanged.
            const bool showHand=g_handVisibility>.5f;
            const bool fps=showHand&&fpsarms::active();   // MPVR_FPS_ARMS_DEV399: the FPS arms instead of this hand and its sleeve (the watch stays)
            if(false&&showHand&&!fps)add_mesh(s,s==0?leftGrip:rightGrip,s==0?leftTrigger:rightTrigger);   /* MPVR_NO_LOWPOLY_HANDS_DEV1471 */
            wrist_accessories(s,showHand&&!fps);
            if(fps&&s==0&&wVao)builtWatch=true;   // DEV433: the watch with the FPS arms too
            if(fps){const V3 O=eye_transform({0,0,0},false),X=eye_transform({1,0,0},true),Y=eye_transform({0,1,0},true),Z=eye_transform({0,0,1},true);
                if(s_raw1530[s].valid){const HostHand kh=currentHand;const auto kq=qHand;currentHand=s_raw1530[s];qHand={s_raw1530[s].quat[0],s_raw1530[s].quat[1],s_raw1530[s].quat[2],s_raw1530[s].quat[3]};const V3 Or=eye_transform({0,0,0},false),Zr=eye_transform({0,0,1},true);currentHand=kh;qHand=kq;fpsarms::raw_aim1530(s,&Or.x,&Zr.x);}   /* MPVR_SLIDE_RACK_AIM_DEV1530 */
                fpsarms::pose(s,&O.x,&X.x,&Y.x,&Z.x,currentEye.pos,currentEye.quat,s==0?leftGrip:rightGrip,s==0?leftTrigger:rightTrigger);}
        }
        {   // MPVR_HOLSTERS_0954: holster stand-ins and markers, already in LOCAL space
            int hc=0;const HolsterVert* hv=(menuOnly&&!::holster_adjusting1503())?nullptr:holster_mesh(&hc);   /* MPVR_HOLSTER_SHOW_1275 */
            for(int i=0;i<hc && n<int(sizeof(v)/sizeof(*v));++i){
                const HolsterVert& q=hv[i];
                v[n++]={{q.p[0],q.p[1],q.p[2]},{q.n[0],q.n[1],q.n[2]},{q.c[0],q.c[1],q.c[2]},q.uv[0],q.uv[1],q.material};   // MPVR_HOLSTER_MODELS_DEV11: + texture coordinates
            }
        }
        builtOpaque=n;
        {   // DEV235: the level editor's glass props (material 4 = the see-through glass, drawn after the opaque part)
            int gc=0;const HolsterVert* gv=menuOnly?nullptr:holster_glass_mesh(&gc);
            for(int i=0;i<gc && n<int(sizeof(v)/sizeof(*v));++i){const HolsterVert& q=gv[i];v[n++]={{q.p[0],q.p[1],q.p[2]},{q.n[0],q.n[1],q.n[2]},{q.c[0],q.c[1],q.c[2]},q.uv[0],q.uv[1],q.material};}
        }
        if(hands[0].valid&&g_handVisibility>.5f){   // MPVR_WATCH_WITH_HANDS_DEV25: the watch glass follows the watch
            if(wVao)builtGlass=true;
            else{handSide=0;currentHand=hands[0];qHand={hands[0].quat[0],hands[0].quat[1],hands[0].quat[2],hands[0].quat[3]};
                watch_part(vrwatch_model::glassVertices,vrwatch_model::glassIndices,vrwatch_model::glassIndexCount,4,{1,1,1});}
        }
        {   // MPVR_WRIST_HUD_DEV23: the wrist panel next to the watch (left) or at the same place on the right wrist; drawn see-through after the glass
            const int hs=g_wristHudHand>.5f?1:0;
            static bool glance[2];
            s_hud1139a=s_hud1139b=-1;
            static bool hide1167=false;   /* MPVR_HUD_PLACE_1167 */
            g_whPreview1140=menuOnly||(g_isInMenu&&*g_isInMenu);   /* MPVR_WRIST_ANCHOR_1140: seen in the menu too */
            if(g_wristHudMode<.5f&&hands[hs].valid&&wristhud::update()){
                handSide=hs;currentHand=hands[hs];qHand={hands[hs].quat[0],hands[hs].quat[1],hands[hs].quat[2],hands[hs].quat[3]};
                {   /* MPVR_WRIST_ANCHOR_1140: the panel's "hand" is held on the forearm (not the wrist), placed by the other hand, saved */
                    hide1167=false; static bool ld=false,have[4]={false,false,false,false},grab[2]={false,false}; static float rq[4][4],rp[4][3],gq[2][4],gp[2][3]; int pi1165=hs; float kk1165=1.f;   /* MPVR_HUD_PATCH_1165: the place per sleeve */
                    auto qm=[](const float*a,const float*b,float*o){const float r[4]={a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0],a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3],a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]};memcpy(o,r,16);};
                    auto qc=[](const float*a,float*o){o[0]=-a[0];o[1]=-a[1];o[2]=-a[2];o[3]=a[3];};
                    auto qv=[&](const float*q,const float*v,float*o){float p4[4]={v[0],v[1],v[2],0.f},c[4],t[4],r[4];qc(q,c);qm(q,p4,t);qm(t,c,r);o[0]=r[0];o[1]=r[1];o[2]=r[2];};
                    char fp1140[700];snprintf(fp1140,sizeof fp1140,"%s/mpvr_whud1165.txt",g_root);
                    if(!ld){ld=true;if(FILE*f=fopen(fp1140,"r")){int sd;float a[7];while(fscanf(f,"%d %f %f %f %f %f %f %f",&sd,a,a+1,a+2,a+3,a+4,a+5,a+6)==8)if(sd>=0&&sd<4){memcpy(rq[sd],a,16);memcpy(rp[sd],a+4,12);have[sd]=true;}fclose(f);}LOG("MPVR_WRIST_ANCHOR_1140: places loaded: FPS sleeve left %d, right %d, Max's sleeve left %d, right %d (mpvr_whud1165.txt)",(int)have[0],(int)have[1],(int)have[2],(int)have[3]);}
                    float E[3],Wp[3],Np[3];
                    bool fa1144=fpsarms::forearm1140(hs,E,Wp,Np);   /* MPVR_SLEEVE_ANCHOR_1144 */
                    if(fa1144){const float dx=Wp[0]-currentHand.pos[0],dy=Wp[1]-currentHand.pos[1],dz=Wp[2]-currentHand.pos[2];if(dx*dx+dy*dy+dz*dz>.15f*.15f)fa1144=false;}
                    if(!fa1144){const V3 d0=neutral_pose(V3{0.f,0.f,1.f},hs);const float a3[3]={d0.x,d0.y,d0.z};float b3[3];qrot(qHand,a3,b3);for(int k=0;k<3;k++){Wp[k]=currentHand.pos[k];E[k]=Wp[k]+.25f*b3[k];}Np[0]=0.f;Np[1]=1.f;Np[2]=0.f;
                        static double lg3;const double t3=now_s();if(t3-lg3>20.0){lg3=t3;LOG("MPVR_SLEEVE_ANCHOR_1144: the HUD on the sleeve frame from the controller (hand %d, %s): the wrist roll does not turn it",hs,g_whPreview1140?"menu":"game");}}
                    if(true){Np[0]=0.f;Np[1]=1.f;Np[2]=0.f;   /* MPVR_HUD_UPRIGHT_1148: up = the world up: no roll, no tilt */
                        float z[3]={E[0]-Wp[0],0.f,E[2]-Wp[2]};float zl=sqrtf(z[0]*z[0]+z[2]*z[2]);   /* MPVR_HUD_UPRIGHT_1148: only the heading of the forearm */
                        {static float zk[2][3]={{0.f,0.f,1.f},{0.f,0.f,1.f}};if(zl>.03f){for(int k=0;k<3;k++)zk[hs][k]=z[k]/zl;}for(int k=0;k<3;k++)z[k]=zk[hs][k];zl=1.f;}
                        if(zl>1e-4f){for(int k=0;k<3;k++)z[k]/=zl;float d=Np[0]*z[0]+Np[1]*z[1]+Np[2]*z[2];float x[3]={Np[0]-d*z[0],Np[1]-d*z[1],Np[2]-d*z[2]};float xl=sqrtf(x[0]*x[0]+x[1]*x[1]+x[2]*x[2]);
                        if(xl>1e-4f){for(int k=0;k<3;k++)x[k]/=xl;const float y[3]={z[1]*x[2]-z[2]*x[1],z[2]*x[0]-z[0]*x[2],z[0]*x[1]-z[1]*x[0]};
                            float F[4];{const float m00=x[0],m11=y[1],m22=z[2],tr=m00+m11+m22;   /* columns x y z */
                                if(tr>0.f){float S=sqrtf(tr+1.f)*2.f;F[3]=.25f*S;F[0]=(y[2]-z[1])/S;F[1]=(z[0]-x[2])/S;F[2]=(x[1]-y[0])/S;}
                                else if(m00>m11&&m00>m22){float S=sqrtf(1.f+m00-m11-m22)*2.f;F[3]=(y[2]-z[1])/S;F[0]=.25f*S;F[1]=(y[0]+x[1])/S;F[2]=(z[0]+x[2])/S;}
                                else if(m11>m22){float S=sqrtf(1.f+m11-m00-m22)*2.f;F[3]=(z[0]-x[2])/S;F[0]=(y[0]+x[1])/S;F[1]=.25f*S;F[2]=(z[1]+y[2])/S;}
                                else{float S=sqrtf(1.f+m22-m00-m11)*2.f;F[3]=(x[1]-y[0])/S;F[0]=(z[0]+x[2])/S;F[1]=(z[1]+y[2])/S;F[2]=.25f*S;}}
                            {   /* MPVR_HUD_FOREARM_1157: the forearm's frame */
                                float zz[3],uu[3];const V3 dz=neutral_pose(V3{0.f,0.f,1.f},hs),du=neutral_pose(V3{0.f,1.f,0.f},hs);const float az[3]={dz.x,dz.y,dz.z},au[3]={du.x,du.y,du.z};qrot(qHand,az,zz);qrot(qHand,au,uu);
                                float E2[3],W2[3],N2[3];bool arm=false;if(fpsarms::forearm1140(hs,E2,W2,N2)){float d[3]={E2[0]-W2[0],E2[1]-W2[1],E2[2]-W2[2]};float l=sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);if(l>.05f){for(int k=0;k<3;k++)zz[k]=d[k]/l;arm=true;}}
                                float zl2=sqrtf(zz[0]*zz[0]+zz[1]*zz[1]+zz[2]*zz[2]);for(int k=0;k<3;k++)zz[k]/=zl2;
                                float dd=uu[0]*zz[0]+uu[1]*zz[1]+uu[2]*zz[2];float yy[3]={uu[0]-dd*zz[0],uu[1]-dd*zz[1],uu[2]-dd*zz[2]};float yl=sqrtf(yy[0]*yy[0]+yy[1]*yy[1]+yy[2]*yy[2]);
                                if(yl>1e-3f){for(int k=0;k<3;k++)yy[k]/=yl;const float xx[3]={yy[1]*zz[2]-yy[2]*zz[1],yy[2]*zz[0]-yy[0]*zz[2],yy[0]*zz[1]-yy[1]*zz[0]};
                                    const float m00=xx[0],m11=yy[1],m22=zz[2],tr=m00+m11+m22;
                                    if(tr>0.f){float S=sqrtf(tr+1.f)*2.f;F[3]=.25f*S;F[0]=(yy[2]-zz[1])/S;F[1]=(zz[0]-xx[2])/S;F[2]=(xx[1]-yy[0])/S;}
                                    else if(m00>m11&&m00>m22){float S=sqrtf(1.f+m00-m11-m22)*2.f;F[3]=(yy[2]-zz[1])/S;F[0]=.25f*S;F[1]=(yy[0]+xx[1])/S;F[2]=(zz[0]+xx[2])/S;}
                                    else if(m11>m22){float S=sqrtf(1.f+m11-m00-m22)*2.f;F[3]=(zz[0]-xx[2])/S;F[0]=(yy[0]+xx[1])/S;F[1]=.25f*S;F[2]=(zz[1]+yy[2])/S;}
                                    else{float S=sqrtf(1.f+m22-m00-m11)*2.f;F[3]=(xx[1]-yy[0])/S;F[0]=(zz[0]+xx[2])/S;F[1]=(zz[1]+yy[2])/S;F[2]=.25f*S;}}
                                for(int k=0;k<3;k++)Wp[k]=arm?W2[k]:currentHand.pos[k];   /* MPVR_HUD_ARMPOINT_1158: the wrist JOINT, not the controller in the palm */
                                { static double lt; static float lw[2][3]; const double tt=now_s(); if(tt-lt>1.0){ lt=tt; const float cb=zz[0]*0.f; (void)cb; float hz[3]; qrot(qHand,az,hz); const float c=fmaxf(-1.f,fminf(1.f,-(hz[0]*zz[0]+hz[1]*zz[1]+hz[2]*zz[2]))); const float mv=sqrtf((Wp[0]-lw[hs][0])*(Wp[0]-lw[hs][0])+(Wp[1]-lw[hs][1])*(Wp[1]-lw[hs][1])+(Wp[2]-lw[hs][2])*(Wp[2]-lw[hs][2]));
                                    LOG("MPVR_HUD_ARMPOINT_1158: hand %d: HUD on %s, hand vs arm %.0f deg, anchor moved %.1f cm in 1 s, controller %.1f cm from the joint",hs,arm?"the wrist JOINT":"the controller (no arm)",acosf(c)*57.3f,mv*100.f,sqrtf((currentHand.pos[0]-Wp[0])*(currentHand.pos[0]-Wp[0])+(currentHand.pos[1]-Wp[1])*(currentHand.pos[1]-Wp[1])+(currentHand.pos[2]-Wp[2])*(currentHand.pos[2]-Wp[2]))*100.f); memcpy(lw[hs],Wp,12);} }
                                static double lf;const double tf=now_s();if(tf-lf>20.0){lf=tf;LOG("MPVR_HUD_FOREARM_1157: the HUD on the forearm (hand %d, axis from %s, roll from the forearm's turn, the wrist's bend ignored)",hs,arm?"the arm's elbow":"the controller");} }
                            {   /* MPVR_HUD_NO_WRIST_1161: the HUD's frame from the wrist's pivot and the shoulder only */
                                float Pv[3];{const V3 pm=neutral_pose(V3{0.f,vrwatch_model::dialCenter[1]-.025f,vrwatch_model::dialCenter[2]},hs);const float pa[3]={pm.x,pm.y,pm.z};float pb[3];qrot(qHand,pa,pb);for(int k=0;k<3;k++)Pv[k]=currentHand.pos[k]+pb[k];}
                                float ax[3];bool ok=false;{float Sv[3],hf[3],L[2];if(fpsarms::armbase1161(hs,Sv,hf,L)){float d[3]={Pv[0]-Sv[0],Pv[1]-Sv[1],Pv[2]-Sv[2]};const float dl=sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
                                    if(dl>.05f){const float dn[3]={d[0]/dl,d[1]/dl,d[2]/dl};float a=(L[0]*L[0]+dl*dl-L[1]*L[1])/(2.f*L[0]*dl);a=fmaxf(-1.f,fminf(1.f,a));
                                        const float hr[3]={-hf[2],0.f,hf[0]};const float so=hs==0?-.7f:.7f;float pole[3]={hr[0]*so-hf[0]*.3f,-1.f,hr[2]*so-hf[2]*.3f};float pd=pole[0]*dn[0]+pole[1]*dn[1]+pole[2]*dn[2];for(int k=0;k<3;k++)pole[k]-=pd*dn[k];
                                        float pl=sqrtf(pole[0]*pole[0]+pole[1]*pole[1]+pole[2]*pole[2]);if(pl<.2f){const float dh=dn[0]*hr[0]+dn[2]*hr[2];for(int k=0;k<3;k++)pole[k]=hr[k]*so-hf[k]*.5f-dh*so*dn[k];pl=sqrtf(pole[0]*pole[0]+pole[1]*pole[1]+pole[2]*pole[2]);}
                                        if(pl>1e-4f){float Ev[3];const float b=sqrtf(fmaxf(0.f,1.f-a*a));for(int k=0;k<3;k++)Ev[k]=Sv[k]+dn[k]*L[0]*a+pole[k]/pl*L[0]*b;
                                            for(int k=0;k<3;k++)ax[k]=Ev[k]-Pv[k];const float al=sqrtf(ax[0]*ax[0]+ax[1]*ax[1]+ax[2]*ax[2]);if(al>.03f){for(int k=0;k<3;k++)ax[k]/=al;ok=true;}}}}}
                                if(ok){const V3 du=neutral_pose(V3{0.f,1.f,0.f},hs);const float au[3]={du.x,du.y,du.z};float uu[3];qrot(qHand,au,uu);
                                    const float dd=uu[0]*ax[0]+uu[1]*ax[1]+uu[2]*ax[2];float yy[3]={uu[0]-dd*ax[0],uu[1]-dd*ax[1],uu[2]-dd*ax[2]};const float yl=sqrtf(yy[0]*yy[0]+yy[1]*yy[1]+yy[2]*yy[2]);
                                    if(yl>.05f){for(int k=0;k<3;k++)yy[k]/=yl;const float*zz=ax;const float xx[3]={yy[1]*zz[2]-yy[2]*zz[1],yy[2]*zz[0]-yy[0]*zz[2],yy[0]*zz[1]-yy[1]*zz[0]};
                                        const float m00=xx[0],m11=yy[1],m22=zz[2],tr=m00+m11+m22;
                                        if(tr>0.f){float S=sqrtf(tr+1.f)*2.f;F[3]=.25f*S;F[0]=(yy[2]-zz[1])/S;F[1]=(zz[0]-xx[2])/S;F[2]=(xx[1]-yy[0])/S;}
                                        else if(m00>m11&&m00>m22){float S=sqrtf(1.f+m00-m11-m22)*2.f;F[3]=(yy[2]-zz[1])/S;F[0]=.25f*S;F[1]=(yy[0]+xx[1])/S;F[2]=(zz[0]+xx[2])/S;}
                                        else if(m11>m22){float S=sqrtf(1.f+m11-m00-m22)*2.f;F[3]=(zz[0]-xx[2])/S;F[0]=(yy[0]+xx[1])/S;F[1]=.25f*S;F[2]=(zz[1]+yy[2])/S;}
                                        else{float S=sqrtf(1.f+m22-m00-m11)*2.f;F[3]=(xx[1]-yy[0])/S;F[0]=(zz[0]+xx[2])/S;F[1]=(zz[1]+yy[2])/S;F[2]=.25f*S;}
                                        for(int k=0;k<3;k++)Wp[k]=Pv[k];}}
                                {static double lt;static float lp[2][3],lq[2][4];const double tt=now_s();if(tt-lt>1.0){lt=tt;const float mv=sqrtf((Wp[0]-lp[hs][0])*(Wp[0]-lp[hs][0])+(Wp[1]-lp[hs][1])*(Wp[1]-lp[hs][1])+(Wp[2]-lp[hs][2])*(Wp[2]-lp[hs][2]));
                                    const float qd=fabsf(qHand.x*lq[hs][0]+qHand.y*lq[hs][1]+qHand.z*lq[hs][2]+qHand.w*lq[hs][3]);
                                    LOG("MPVR_HUD_NO_WRIST_1161: hand %d: HUD frame %s, anchor moved %.1f cm in 1 s, the controller turned %.0f deg",hs,ok?"from the shoulder + the wrist's pivot (no wrist)":"NO ARM: as before",mv*100.f,2.f*acosf(fminf(1.f,qd))*57.3f);
                                    memcpy(lp[hs],Wp,12);lq[hs][0]=qHand.x;lq[hs][1]=qHand.y;lq[hs][2]=qHand.z;lq[hs][3]=qHand.w;}}
                            }
                            F[0]=qHand.x;F[1]=qHand.y;F[2]=qHand.z;F[3]=qHand.w;for(int k=0;k<3;k++)Wp[k]=currentHand.pos[k];   /* MPVR_HUD_ON_HAND_1162: rigid on the back of the hand */
                            {   /* MPVR_HUD_ON_SLEEVE_1164: the frame of the drawn forearm sleeve (wrist cW, elbow cE, bend normal cN: as coat_seg draws it) */
                                float E3[3],W3[3],N3[3];bool sl=false;int kd1165=0;
                                const bool sv1167=fpsarms::sleeve1165(hs,E3,W3,N3,&kk1165,&kd1165);hide1167=kd1165<0;if(hide1167){kd1165=1;pi1165=hs+2;static double th;if(now_s()-th>1.0){th=now_s();LOG("MPVR_HUD_PLACE_1167: Max's arm is not posed (a load / a scene): the HUD hidden meanwhile");}}
                                if(sv1167){float zz[3]={E3[0]-W3[0],E3[1]-W3[1],E3[2]-W3[2]};const float zl=sqrtf(zz[0]*zz[0]+zz[1]*zz[1]+zz[2]*zz[2]);
                                    if(zl>.05f){for(int k=0;k<3;k++)zz[k]/=zl;const float dn=N3[0]*zz[0]+N3[1]*zz[1]+N3[2]*zz[2];float yy[3]={N3[0]-dn*zz[0],N3[1]-dn*zz[1],N3[2]-dn*zz[2]};const float yl=sqrtf(yy[0]*yy[0]+yy[1]*yy[1]+yy[2]*yy[2]);
                                        if(yl>.05f){for(int k=0;k<3;k++)yy[k]/=yl;const float xx[3]={yy[1]*zz[2]-yy[2]*zz[1],yy[2]*zz[0]-yy[0]*zz[2],yy[0]*zz[1]-yy[1]*zz[0]};
                                            const float m00=xx[0],m11=yy[1],m22=zz[2],tr=m00+m11+m22;
                                            if(tr>0.f){float S=sqrtf(tr+1.f)*2.f;F[3]=.25f*S;F[0]=(yy[2]-zz[1])/S;F[1]=(zz[0]-xx[2])/S;F[2]=(xx[1]-yy[0])/S;}
                                            else if(m00>m11&&m00>m22){float S=sqrtf(1.f+m00-m11-m22)*2.f;F[3]=(yy[2]-zz[1])/S;F[0]=.25f*S;F[1]=(yy[0]+xx[1])/S;F[2]=(zz[0]+xx[2])/S;}
                                            else if(m11>m22){float S=sqrtf(1.f+m11-m00-m22)*2.f;F[3]=(zz[0]-xx[2])/S;F[0]=(yy[0]+xx[1])/S;F[1]=.25f*S;F[2]=(zz[1]+yy[2])/S;}
                                            else{float S=sqrtf(1.f+m22-m00-m11)*2.f;F[3]=(xx[1]-yy[0])/S;F[0]=(zz[0]+xx[2])/S;F[1]=(zz[1]+yy[2])/S;F[2]=.25f*S;}
                                            for(int k=0;k<3;k++)Wp[k]=W3[k];sl=true;pi1165=hs+2*kd1165;}}}
                                {static double t5;if(now_s()-t5>3.0){t5=now_s();LOG("MPVR_HUD_PATCH_1165: hand %d: the HUD sewn on %s, stretch %.2f",hs,!sl?"NO SLEEVE":kd1165?"Max's drawn sleeve":"the FPS sleeve",kk1165);}}
                                static double l1164;const double t1164=now_s();if(t1164-l1164>10.0){l1164=t1164;LOG("MPVR_HUD_ON_SLEEVE_1164: hand %d: the HUD on %s",hs,sl?"the drawn sleeve (its wrist, elbow and bend normal)":"the back of the hand (no sleeve drawn)");}
                            }
                            {static double l1162;const double t1162=now_s();if(t1162-l1162>20.0){l1162=t1162;LOG("MPVR_HUD_ON_HAND_1162: the HUD fixed on the back of hand %d (it moves with the hand, never slides on it)",hs);}}
                            float Fc[4];qc(F,Fc);const float hq[4]={qHand.x,qHand.y,qHand.z,qHand.w};
                            /* MPVR_HUD_PATCH_1165: the panel's own centre in the watch frame (as built below); along the sleeve it goes with the cloth when the arm stretches */
                            float cC[3];{const bool sv=::g_handsModel>1.5f||::g_bodyCoat>.5f;const int of=(::g_outfit1594<.5f)?0:1;cC[0]=0.f;cC[1]=vrwatch_model::dialCenter[1]+.0055f+(sv?::g_whLift1138[of]*.005f:0.f);cC[2]=vrwatch_model::dialCenter[2]+vrwatch_model::dialRadius+.006f+.032f+(sv?::g_whAlong1138[of]*.005f:0.f);}
                            (void)hq;
                            auto onSleeve1167=[&](int i){float cr[3];qv(rq[i],cC,cr);const float x=rp[i][0]+cr[0],y=rp[i][1]+cr[1],z=rp[i][2]+cr[2];return x*x+y*y<.15f*.15f&&z>-.08f&&z<.45f;};   /* MPVR_HUD_PLACE_1167 */
                            static float oq1167[4],op1167[3];static bool gPrev1167[2];
                            if(have[pi1165]&&!grab[hs]&&!onSleeve1167(pi1165)){have[pi1165]=false;LOG("MPVR_HUD_PLACE_1167: the saved place is off the sleeve: the standard place on it");}
                            if(g_whPlace1140>.5f&&!g_whPreview1140&&!::g_classic936){g_whPlace1140=0.f;LOG("MPVR_HUD_PLACE_1167: the game goes on: PLACE WRIST HUD off by itself");}
                            if(!have[pi1165]){const float h2=.70710678f;rq[pi1165][0]=0.f;rq[pi1165][1]=0.f;rq[pi1165][2]=h2;rq[pi1165][3]=h2;float cr[3];qv(rq[pi1165],cC,cr);rp[pi1165][0]=-.062f-cr[0];rp[pi1165][1]=-cr[1];rp[pi1165][2]=.10f-cr[2];have[pi1165]=true;}   /* on the outer side of the sleeve, 10 cm from the cuff */
                            float vq[4],vp[3];qm(F,rq[pi1165],vq);{float cr[3],rr[3];qv(rq[pi1165],cC,cr);memcpy(rr,rp[pi1165],12);rr[2]+=(kk1165-1.f)*(rr[2]+cr[2]);qv(F,rr,vp);}for(int k=0;k<3;k++)vp[k]+=Wp[k];
                            const HostHand& oh=hands[1-hs];const bool og=hs==0?rightGrip:leftGrip;
                            const bool ne1167=og&&!gPrev1167[hs];gPrev1167[hs]=og;const bool em1167=::armory_held_type(1-hs)<0&&::gun_hand_key(1-hs)<=0;   /* MPVR_HUD_PLACE_1167: a new grip of an empty hand */
                            if(g_whPlace1140>.5f&&oh.valid&&og){const float dd[3]={oh.pos[0]-vp[0],oh.pos[1]-vp[1],oh.pos[2]-vp[2]};
                                float pc[3];qv(vq,cC,pc);const float ds[3]={dd[0]-pc[0],dd[1]-pc[1],dd[2]-pc[2]};   /* MPVR_HUD_PATCH_1165: taken by the panel itself */
                                if(!grab[hs]&&ne1167&&em1167&&ds[0]*ds[0]+ds[1]*ds[1]+ds[2]*ds[2]<.22f*.22f){float oc[4];qc(oh.quat,oc);qm(oc,vq,gq[hs]);const float r3[3]={-dd[0],-dd[1],-dd[2]};qv(oc,r3,gp[hs]);grab[hs]=true;memcpy(oq1167,rq[pi1165],16);memcpy(op1167,rp[pi1165],12);LOG("MPVR_WRIST_ANCHOR_1140: the HUD taken by the other hand");}
                                if(grab[hs]){qm(oh.quat,gq[hs],vq);qv(oh.quat,gp[hs],vp);for(int k=0;k<3;k++)vp[k]+=oh.pos[k];qm(Fc,vq,rq[pi1165]);const float dp[3]={vp[0]-Wp[0],vp[1]-Wp[1],vp[2]-Wp[2]};qv(Fc,dp,rp[pi1165]);{float cr[3];qv(rq[pi1165],cC,cr);rp[pi1165][2]-=(rp[pi1165][2]+cr[2])*(1.f-1.f/fmaxf(1.f,kk1165));}}}
                            else if(grab[hs]){grab[hs]=false;if(!onSleeve1167(pi1165)){memcpy(rq[pi1165],oq1167,16);memcpy(rp[pi1165],op1167,12);LOG("MPVR_HUD_PLACE_1167: let go off the sleeve: back where it was");}if(FILE*f=fopen(fp1140,"w")){for(int sd=0;sd<4;sd++)if(have[sd])fprintf(f,"%d %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",sd,rq[sd][0],rq[sd][1],rq[sd][2],rq[sd][3],rp[sd][0],rp[sd][1],rp[sd][2]);fclose(f);}
                                LOG("MPVR_WRIST_ANCHOR_1140: the HUD placed and saved (hand %d, %.1f cm from the wrist JOINT of the arm, MPVR_HUD_NEW_1160)",hs,100.f*sqrtf(rp[pi1165][0]*rp[pi1165][0]+rp[pi1165][1]*rp[pi1165][1]+rp[pi1165][2]*rp[pi1165][2]));}
                            memcpy(currentHand.pos,vp,12);currentHand.quat[0]=vq[0];currentHand.quat[1]=vq[1];currentHand.quat[2]=vq[2];currentHand.quat[3]=vq[3];qHand={vq[0],vq[1],vq[2],vq[3]};
                            static double lg;const double tn=now_s();if(tn-lg>20.0){lg=tn;LOG("MPVR_HUD_LOCKED_1151: the HUD locked to the hand where it was put (hand %d, %s)",hs,g_whPreview1140?"menu":"game");}}}}
                    else{static double lg2;const double tn=now_s();if(tn-lg2>20.0){lg2=tn;LOG("MPVR_WRIST_ANCHOR_1140: no forearm of the arms (hand %d): the HUD on the controller as before",hs);}}
                }
                // watch-model frame: +Y = back of the wrist, +Z = towards the elbow; text reads towards the hand on the left, towards the elbow on the right
                const float W=.064f,H=.032f;
                const bool sleeve1138=::g_handsModel>1.5f||::g_bodyCoat>.5f; const int of1138=(::g_outfit1594<.5f)?0:1;   /* MPVR_WRIST_SLEEVE_1138: 2 = as in the story = the jacket */
                const float lift1138=sleeve1138?::g_whLift1138[of1138]*.005f:0.f, along1138=sleeve1138?::g_whAlong1138[of1138]*.005f:0.f;
                { static float ll=-1.f,la=-1.f; if(ll!=lift1138||la!=along1138){ll=lift1138;la=along1138;LOG("MPVR_WRIST_SLEEVE_1138: the wrist HUD %s: %s, %.1f cm over the dial, %.1f cm along the forearm",sleeve1138?"on the sleeve":"on the bare wrist (no sleeve)",of1138?"leather jacket":"suit",lift1138*100.f,along1138*100.f);} }
                const V3 C={0.f,vrwatch_model::dialCenter[1]+.0055f+lift1138,vrwatch_model::dialCenter[2]+vrwatch_model::dialRadius+.006f+W*.5f+along1138};
                const V3 R=hs==0?V3{0,0,-1}:V3{0,0,1},U=hs==0?V3{-1,0,0}:V3{1,0,0},N={0,1,0};
                const V3 ce=eye_transform(C,false),ne=eye_transform(N,true);   // LOCAL: the direction to the eye is (eye - C)
                const V3 toEye={currentEye.pos[0]-ce.x,currentEye.pos[1]-ce.y,currentEye.pos[2]-ce.z};
                const float facing=dot(unit(ne),unit(toEye));
                if(facing>.6f)glance[hs]=true;else if(facing<.45f)glance[hs]=false;
                if((g_wristHudVis<.5f||glance[hs])&&!hide1167){s_hud1139a=n;
                    const V3 tl=add(sub(C,mul(R,W*.5f)),mul(U,H*.5f)),tr=add(add(C,mul(R,W*.5f)),mul(U,H*.5f));
                    const V3 bl=sub(sub(C,mul(R,W*.5f)),mul(U,H*.5f)),br=sub(add(C,mul(R,W*.5f)),mul(U,H*.5f));
                    emit(tl,N,{1,1,1},7,0,0);emit(bl,N,{1,1,1},7,0,1);emit(tr,N,{1,1,1},7,1,0);
                    emit(tr,N,{1,1,1},7,1,0);emit(bl,N,{1,1,1},7,0,1);emit(br,N,{1,1,1},7,1,1);
                    s_hud1139b=n;
                }
            }
        }
        localSpace=false;
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        if(n>0)glBufferData(GL_ARRAY_BUFFER,sizeof(Vert)*size_t(n),v,GL_STREAM_DRAW);   // new storage each frame: the last frame's draws keep their own copy
    }
    const int opaqueCount=builtOpaque;
    for(int i=1;i<9;++i)glDisable(State::cap(i));glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);glDepthRangef(0,1);
    // Reuse the native scene depth before its color-only postprocess copy.
    // Hand self-occlusion still uses normal depth writes for opaque mesh.
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,w,h);
    glUseProgram(prog);glUniform2f(uNativeDepth,depthA,depthB);glUniform2f(uFov,tanX,tanY);glUniform1i(uPhoto,0);
    // MPVR_HOLSTER_MODELS_DEV11: the weapon atlas on texture unit 1 (its previous texture and sampler are put back below)
    GLint prevTex1=0,prevSampler1=0;
    glActiveTexture(GL_TEXTURE1);glGetIntegerv(GL_TEXTURE_BINDING_2D,&prevTex1);glGetIntegerv(GL_SAMPLER_BINDING,&prevSampler1);
    glBindSampler(1,0);glBindTexture(GL_TEXTURE_2D,atlasTex);glActiveTexture(GL_TEXTURE0);glUniform1i(uAtlas,1);
    // MPVR_DISCMAN_DEV16: the Discman texture on texture unit 2 (restored below)
    GLint prevTex2=0,prevSampler2=0;
    glActiveTexture(GL_TEXTURE2);glGetIntegerv(GL_TEXTURE_BINDING_2D,&prevTex2);glGetIntegerv(GL_SAMPLER_BINDING,&prevSampler2);
    glBindSampler(2,0);glBindTexture(GL_TEXTURE_2D,discTex);glActiveTexture(GL_TEXTURE0);glUniform1i(uDisc,2);
    GLint prevTex3=0,prevSampler3=0;   // MPVR_WRIST_HUD_DEV23: the wrist HUD on texture unit 3 (restored below)
    glActiveTexture(GL_TEXTURE3);glGetIntegerv(GL_TEXTURE_BINDING_2D,&prevTex3);glGetIntegerv(GL_SAMPLER_BINDING,&prevSampler3);
    glBindSampler(3,0);glBindTexture(GL_TEXTURE_2D,wristhud::tex);glActiveTexture(GL_TEXTURE0);glUniform1i(uHud,3);
    glBindTexture(GL_TEXTURE_2D,watchTex);
    float em[9],et[3];eye_matrix(em,et);
    set_pose(em,et);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    if(opaqueCount>0)glDrawArrays(GL_TRIANGLES,0,opaqueCount);
    if(builtWatch&&wOpaque>0&&[&]{watch_pose(hands[0]);if(!fpsarms::active())return true;float m[9],t[3];if(!fpsarms::watch_place(&watchAxisX.x,&watchAxisY.x,&watchAxisZ.x,&watchOrigin.x,m,t))return false;set_pose(m,t);return true;}()){glBindVertexArray(wVao);glDrawElements(GL_TRIANGLES,wOpaque,GL_UNSIGNED_INT,nullptr);}
    fpsarms::cubes1041(eye,hands,depthA,depthB);   /* DEV1041 */
    gltag1520("FPS arms, coat (fpsarms::draw)", -1); fpsarms::draw(eye,depthA,depthB); gltag1520("after the FPS arms", -1);   /* MPVR_FPS_ARMS_DEV399: its own program; the program and buffers are put back */
    if(dmVao&&dmCount>0){   // MPVR_DISCMAN_DEV17: static Discman: only its pose (this eye's rotation/translation) is sent
        DiscmanDraw dd;
        if(menuOnly?holster_menu_discman_pose(&dd):holster_discman_pose(&dd)){
            const float rel[3]={dd.c[0]-currentEye.pos[0],dd.c[1]-currentEye.pos[1],dd.c[2]-currentEye.pos[2]};
            float t[3],a[3],b[3],c3[3];qrot(qEye,rel,t);qrot(qEye,dd.ax,a);qrot(qEye,dd.ay,b);qrot(qEye,dd.az,c3);
            const float m[9]={a[0],a[1],a[2],b[0],b[1],b[2],c3[0],c3[1],c3[2]};
            glUniform1f(dmLoc,1.f);glUniformMatrix3fv(dmRLoc,1,GL_FALSE,m);glUniform3fv(dmTLoc,1,t);
            glBindVertexArray(dmVao);glDrawElements(GL_TRIANGLES,dmCount,GL_UNSIGNED_SHORT,nullptr);
        }
    }
    gltag1520("the middle holster (belt1342)", -1); belt_draw1342(eye,depthA,depthB,menuOnly); gltag1520("after the middle holster", -1);   /* MPVR_BELT_1342 */
    if((builtGlass&&wGlass>0)||n>opaqueCount){glEnable(GL_BLEND);glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);
        glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);glDepthMask(GL_FALSE);
        if(builtGlass&&wGlass>0&&(!fpsarms::active()||builtWatch)&&[&]{watch_pose(hands[0]);if(!fpsarms::active())return true;float m[9],t[3];if(!fpsarms::watch_place(&watchAxisX.x,&watchAxisY.x,&watchAxisZ.x,&watchOrigin.x,m,t))return false;set_pose(m,t);return true;}()){glBindVertexArray(wVao);glDrawElements(GL_TRIANGLES,wGlass,GL_UNSIGNED_INT,(const void*)(size_t(wOpaque)*sizeof(uint32_t)));}
        if(n>opaqueCount){set_pose(em,et);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
            const bool hud1139=s_hud1139a>=opaqueCount&&s_hud1139b>s_hud1139a&&s_hud1139b<=n;
            if(!hud1139)glDrawArrays(GL_TRIANGLES,opaqueCount,n-opaqueCount);
            else{if(s_hud1139a>opaqueCount)glDrawArrays(GL_TRIANGLES,opaqueCount,s_hud1139a-opaqueCount);if(n>s_hud1139b)glDrawArrays(GL_TRIANGLES,s_hud1139b,n-s_hud1139b);
                glDisable(GL_DEPTH_TEST);glDrawArrays(GL_TRIANGLES,s_hud1139a,s_hud1139b-s_hud1139a);glEnable(GL_DEPTH_TEST);   /* MPVR_WRIST_ONTOP_1139: over the sleeve, never hidden */
                static int lg1139=0;if(lg1139++%2000==0)LOG("MPVR_WRIST_ONTOP_1139: the wrist HUD drawn over everything of the arm (%d vertices)",s_hud1139b-s_hud1139a);}}
    }
    inst_draw(em,et,tanX,tanY,depthA,depthB);   // DEV239: the editor's instanced props
    glUniform1f(dmLoc,0.f);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,GLuint(prevTex1));glBindSampler(1,GLuint(prevSampler1));glActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,GLuint(prevTex2));glBindSampler(2,GLuint(prevSampler2));glActiveTexture(GL_TEXTURE0);   // MPVR_DISCMAN_DEV16
    glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,GLuint(prevTex3));glBindSampler(3,GLuint(prevSampler3));glActiveTexture(GL_TEXTURE0);   // MPVR_WRIST_HUD_DEV23
}
} // namespace vrhands
