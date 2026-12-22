extern "C" void gltag1520(const char* tag, int eye);   /* MPVR_GL_TRACE_DEV1520 */
// MPVR_CINEMENU_SCENE_DEV43/44: the Cinematic main menu's own 3D scene, independent of the game: a rooftop over a night New York in a snowstorm,
// drawn by this port alone (procedural geometry and procedural facade "textures" in the shader, no game assets, no level loaded, nothing of the
// game's state touched). Stereo: one draw set per eye into the host's eye images. Built once (one vertex buffer, 4 draws per eye, no per-frame
// allocation); detail (fire escapes, water towers, cornices, signs, roof clutter) only where it is seen from the roof.
#pragma once
#include <GLES3/gl3.h>
const char* lamp_fs1193(const char* fs); GLuint lamp_reg1193(GLuint p);   /* MPVR_HOUSE_LAMP_1193 (lamp1193.h) */
/* MPVR_TV_1338: the start stays at the fireplace (1339) */
void lamp_begin1193(const HostStereoFrame& sf, int eye); void lamp_end1193(); extern float g_fireMenu1196; void lamp_draw1193(const float* vp); void log_draw_g1195(const float* vp);
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "cinemenu_house.h"
#include "nightmare_title.h"
#include "cinemenu_rig.h"
extern int g_secretEnv;   /* DEV1008 */
extern float g_menuFlash;   /* DEV1011 */
extern float g_menuEnv;   // MPVR_CINEMENU_ENV_DEV52: VR menu MENU ENVIRONMENT: 0 Max's house, 1 night city, 2 skyline

extern bool g_creditsOn;   // DEV306: game.cpp
void gpt_begin1340(int k, int eye); void gpt_end1340(); bool q2ab_skip1412(int ph);   /* MPVR_Q2_AB_DEV1412 */   /* MPVR_HOUSE_GPU_DEV1340 (game.cpp) */
namespace cinemenu_scene {

static GLuint s_progCity, s_progSky, s_progPts, s_vaoCity, s_vboCity, s_vaoSky, s_vboSky, s_vaoLights, s_vboLights, s_vaoSnow, s_vboSnow, s_fbo, s_depth;
static int s_cityVerts, s_lightCount, s_snowCount, s_dw, s_dh;
static bool s_ready, s_failed;
static GLint u_cityVP, u_cityEye, u_cityTime, u_skyVP, u_skyEye, u_ptsVP, u_ptsEye, u_ptsTime, u_ptsMode, u_ptsScale;

// materials (attr.w): 0 facade, 1 roof / street (snow), 2 dark iron (fire escapes, tower legs), 3 water tower wood, 4 sign, 5 stone trim
static const char* kCityVS = R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec3 aNrm; layout(location=2) in vec4 aAttr; layout(location=3) in vec2 aExt;
uniform mat4 uVP; out vec3 vWorld; out vec3 vNrm; out vec4 vAttr; out vec2 vExt;
void main(){ vWorld=aPos; vNrm=aNrm; vAttr=aAttr; vExt=aExt; gl_Position=uVP*vec4(aPos,1.0); })";
static const char* kCityFS = R"(#version 300 es
precision highp float;
in vec3 vWorld; in vec3 vNrm; in vec4 vAttr; in vec2 vExt; uniform vec3 uEye; uniform float uTime; uniform float uFlash; out vec4 o;
float h(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }
vec3 fogc(vec3 d){ float t=clamp(d.y*1.8+0.25,0.0,1.0); return mix(vec3(0.16,0.15,0.17),vec3(0.03,0.035,0.05),t); }
float box2(vec2 f, vec2 a, vec2 b, vec2 w){ w=max(w,vec2(1e-4)); vec2 s=smoothstep(a-w,a+w,f)*(1.0-smoothstep(b-w,b+w,f)); return s.x*s.y; }
void main(){
  vec3 d=vWorld-uEye; float dist=length(d);
  float mat=vAttr.w, seed=vAttr.z;
  vec3 col;
  float up=clamp(vNrm.y,0.0,1.0);
  float side=0.6+0.4*abs(dot(vNrm,normalize(vec3(0.5,0.0,0.85))));
  if(mat<0.5){   // ---- facade
    float style=floor(fract(seed*0.137)*4.0);   // 0 brick tenement, 1 brownstone, 2 limestone, 3 dark office
    vec3 base = style<0.5? vec3(0.30,0.15,0.10) : style<1.5? vec3(0.27,0.19,0.14) : style<2.5? vec3(0.33,0.32,0.30) : vec3(0.13,0.14,0.16);
    base*=0.85+0.3*fract(seed*7.31);
    float cw = style>2.5? 1.9 : 2.5, fh = style>2.5? 3.6 : 3.3;
    float u=vAttr.x, v=vAttr.y;
    vec2 cell=vec2(u/cw, v/fh); vec2 id=floor(cell); vec2 f=fract(cell);
    vec2 fw=fwidth(cell); float aa=clamp(max(fw.x,fw.y)*2.5-0.4,0.0,1.0);   // far away: the cell's average instead of shimmering detail
    vec2 wa = style>2.5? vec2(0.08,0.22) : vec2(0.26,0.22), wb = style>2.5? vec2(0.92,0.90) : vec2(0.74,0.82);
    bool shop = style<2.5 && v<4.6;
    if(shop){ cell=vec2(u/4.0, v/4.6); id=floor(cell); f=fract(cell); fw=fwidth(cell); wa=vec2(0.08,0.14); wb=vec2(0.92,0.80); }
    float top = vExt.x - v;   // metres under the roof line
    bool attic = top<1.4;
    float win = attic? 0.0 : box2(f,wa,wb,fw*0.7);
    float frame = attic? 0.0 : box2(f,wa-vec2(0.05,0.04),wb+vec2(0.05,0.03),fw*0.7)-win;
    float sill = attic||shop? 0.0 : box2(f,vec2(wa.x-0.06,wa.y-0.09),vec2(wb.x+0.06,wa.y-0.03),fw*0.7);
    float r=h(id+seed*17.0), r2=h(id*1.7+seed);
    float lit = shop? step(0.45,r) : step(style>2.5?0.80:0.68,r);
    float tv = step(0.93,r2)*lit;
    vec3 wc = mix(vec3(1.0,0.66,0.32), vec3(1.0,0.82,0.55), r2) * (0.45+0.55*h(id+3.1));
    if(shop) wc = mix(vec3(1.0,0.75,0.45), vec3(0.75,0.85,1.0), step(0.75,r2)) * 0.9;
    wc = mix(wc, vec3(0.45,0.55,1.0)*(0.6+0.4*sin(uTime*7.0+r*40.0)*sin(uTime*2.3+r2*20.0)), tv);
    float blinds = (!shop && r2>0.55)? 0.65+0.35*step(0.5,fract(f.y*14.0)) : 1.0;
    float curtain = (!shop && r2<0.3)? smoothstep(0.0,0.12,abs(f.x-0.5)-0.12)*0.6+0.4 : 1.0;
    vec3 glass = mix(vec3(0.025,0.03,0.04), wc*blinds*curtain, lit);
    float mull = (!shop && style<2.5)? (1.0-box2(f,vec2(wa.x,0.5),vec2(wb.x,0.53),fw*0.7))*(1.0-box2(f,vec2(0.495,wa.y),vec2(0.505,wb.y),fw*0.7)) : 1.0;
    glass*=mix(0.35,1.0,mull);
    // the wall: bricks up close, grime streaks, darker low down, lighter trim bands
    float bf=clamp(1.0-fwidth(v*13.0)*1.5,0.0,1.0);
    vec2 bq=vec2(u*4.0+0.5*step(0.5,fract(v*6.5)), v*13.0);
    float mortar=(style<1.5)? bf*max(smoothstep(0.9,0.97,fract(bq.y)),smoothstep(0.92,0.98,fract(bq.x))) : 0.0;
    vec3 wall=base*(1.0-0.35*mortar);
    wall*=0.78+0.22*h(vec2(floor(u*1.3),seed));   // vertical grime
    wall*=0.65+0.35*smoothstep(0.0,25.0,v);
    float band = (style!=3.0)? box2(fract(vec2(0.5,v/fh)),vec2(0.0,0.0),vec2(1.0,0.06),vec2(0.0,fwidth(v/fh))) : 0.0;
    wall=mix(wall,base*1.35,band*0.6);
    if(attic) wall=mix(base*1.3,vec3(0.6,0.62,0.66),(1.0-smoothstep(0.0,0.25,top)));   // cornice with snow on its edge
    if(shop){ float fascia=box2(vec2(0.5,v),vec2(0.0,3.8),vec2(1.0,4.6),vec2(0.0,fwidth(v))); wall=mix(wall,vec3(0.05,0.045,0.04),fascia);
              float door=step(0.66,h(vec2(id.x,seed*3.0)))*box2(f,vec2(0.35,0.0),vec2(0.65,0.62),fw*0.7); glass=mix(glass,vec3(0.03,0.025,0.02),door); }
    vec3 lightAmb = vec3(0.30,0.32,0.38)*side;   // snowy night: cold ambient
    vec3 c = mix(wall*lightAmb, vec3(0.42,0.40,0.38)*lightAmb, frame);
    c = mix(c, vec3(0.75,0.78,0.85)*lightAmb, sill);   // snow on the sills
    c = mix(c, glass, win);
    c += vec3(0.20,0.22,0.28)*exp(-max(v,0.0)*0.12)*0.35;   // cold street light on the lowest floors
    float litFrac = shop? 0.55 : style>2.5? 0.2 : 0.32;
    vec3 avg = wall*lightAmb*(1.0-0.3) + vec3(0.9,0.62,0.32)*0.55*litFrac*0.35;
    col = mix(c, avg, aa);
  } else if(mat<1.5){   // ---- snowy roof / street
    float n=h(floor(vWorld.xz*0.7)+seed);
    float snow = vAttr.y<0.5 ? 0.55 : 0.7;
    col=mix(vec3(0.07,0.07,0.08),vec3(0.42,0.44,0.50),snow*(0.6+0.4*n))*0.55;
    if(vAttr.y<0.5){   // the street: cold lamp pools along the roads
      vec2 q=vWorld.xz/46.0; vec2 g=abs(fract(q)-0.5)*46.0;
      float road=step(16.0,max(g.x,g.y));
      vec2 lp=vec2(fract(vWorld.x/11.5)-0.5, fract(vWorld.z/11.5)-0.5)*11.5;
      col=mix(col*0.7,col,road)+vec3(0.35,0.42,0.55)*exp(-dot(lp,lp)*0.05)*road*0.5;
    }
  } else if(mat<2.5){ col=vec3(0.035,0.035,0.04)*side + vec3(0.25,0.26,0.30)*up*0.6;   // iron, with snow on top
  } else if(mat<3.5){ float slat=0.8+0.2*step(0.5,fract(vAttr.x*6.0)); col=vec3(0.11,0.075,0.05)*slat*side + vec3(0.3,0.31,0.35)*up*0.6;
  } else if(mat<4.5){ vec3 sc = fract(seed*3.7)<0.3? vec3(1.0,0.15,0.1) : fract(seed*3.7)<0.55? vec3(0.2,1.0,0.45) : fract(seed*3.7)<0.8? vec3(1.0,0.6,0.15) : vec3(0.3,0.5,1.0);
    float fl = fract(seed*9.1)<0.15? step(0.3,fract(sin(uTime*13.0+seed)*43758.0)) : 1.0;
    col = sc*(0.55+0.45*fl);
  } else { col=vec3(0.30,0.29,0.28)*0.33*side + vec3(0.32,0.33,0.38)*up*0.7; }
  float fog=1.0-exp(-dist*0.0040);
  o=vec4(mix(col,fogc(normalize(d)),fog),1.0); o.rgb=o.rgb*(1.0+2.2*uFlash)+vec3(0.07,0.08,0.12)*uFlash;
})";
static const char* kSkyVS = R"(#version 300 es
layout(location=0) in vec3 aPos; uniform mat4 uVP; uniform vec3 uEye; out vec3 vDir;
void main(){ vDir=aPos; vec4 p=uVP*vec4(uEye+aPos*1500.0,1.0); gl_Position=p.xyww; })";
static const char* kSkyFS = R"(#version 300 es
precision highp float; in vec3 vDir; uniform float uFlash; uniform vec2 uBolt; out vec4 o;
float h(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }
void main(){ vec3 d=normalize(vDir); float t=clamp(d.y*1.8+0.25,0.0,1.0);
  vec3 c=mix(vec3(0.16,0.15,0.17),vec3(0.03,0.035,0.05),t);
  float cl=h(floor(d.xz/(abs(d.y)+0.3)*6.0)); c+=vec3(0.02,0.02,0.025)*cl*t;   // a hint of low snow clouds
  c=c*(1.0+3.0*uFlash)+vec3(0.10,0.11,0.16)*uFlash; { float a=atan(d.x,-d.z)-uBolt.x; float x=a+0.035*sin(d.y*38.0+uBolt.y)+0.018*sin(d.y*91.0+uBolt.y*2.0)+0.008*sin(d.y*210.0+uBolt.y*3.0); float m=smoothstep(0.0055,0.0008,abs(x))*smoothstep(-0.02,0.03,d.y)*smoothstep(0.62,0.5,d.y); float x2=a-0.12*(0.34-d.y)+0.02*sin(d.y*60.0+uBolt.y); m=max(m,0.6*smoothstep(0.003,0.0005,abs(x2))*step(0.14,d.y)*step(d.y,0.34)); c+=vec3(0.9,0.95,1.0)*m*smoothstep(0.08,0.3,uFlash)*2.5; }
  o=vec4(c,1.0); })";
static const char* kPtsVS = R"(#version 300 es
layout(location=0) in vec4 aP; uniform mat4 uVP; uniform vec3 uEye; uniform float uTime; uniform int uMode; uniform float uScale;
out float vA; out vec3 vC;
void main(){
  vec3 p; float sz;
  if(uMode==0){   // street lamps (cold) and red aviation lights (w < 0)
    p=aP.xyz; float d=length(p-uEye); sz=abs(aP.w);
    if(aP.w<0.0){ vC=vec3(1.0,0.12,0.08); vA=exp(-d*0.0022)*(0.5+0.5*step(0.0,sin(uTime*2.5+p.x))); }
    else { vC=vec3(0.75,0.85,1.0); vA=exp(-d*0.0030); }
    vec4 c=uVP*vec4(p,1.0); gl_Position=c; gl_PointSize=clamp(sz*uScale/max(c.w,0.1),1.5,24.0);
  } else {         // snow: a 40 m box around the head, falling and drifting with the wind
    vec3 b=vec3(40.0,30.0,40.0);
    vec3 q=aP.xyz*b + vec3(1.4*uTime+0.6*sin(uTime*0.7+aP.w*6.0), -1.9*uTime*(0.7+0.6*aP.w), 0.5*uTime);
    q=mod(q-uEye+b*0.5, b)-b*0.5;
    p=uEye+q; float d=length(q); vA=(1.0-smoothstep(6.0,20.0,d))*smoothstep(0.25,0.8,d)*0.85; vC=vec3(0.85,0.88,0.95);
    vec4 c=uVP*vec4(p,1.0); gl_Position=c; gl_PointSize=clamp(0.035*uScale/max(c.w,0.05),1.0,40.0);
  }
}
)";
static const char* kPtsFS = R"(#version 300 es
precision mediump float; in float vA; in vec3 vC; out vec4 o;
void main(){ vec2 d=gl_PointCoord*2.0-1.0; float r=dot(d,d); if(r>1.0) discard; float a=vA*(1.0-r)*(1.0-r); o=vec4(vC*a,a); })";

static GLuint compile(GLenum t, const char* src) {
    GLuint s = glCreateShader(t); glShaderSource(s, 1, &src, nullptr); glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024] = {0}; glGetShaderInfoLog(s, sizeof log, nullptr, log); LOG("MPVR_CINEMENU_SCENE_DEV43: shader error %s", log); glDeleteShader(s); return 0; }
    return s;
}
static GLuint program(const char* vs, const char* fs) {
    GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
    if (!v || !f) return 0;
    GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { LOG("MPVR_CINEMENU_SCENE_DEV43: link error"); glDeleteProgram(p); return 0; }
    return p;
}
struct Rng { uint32_t s; float f() { s = s * 1664525u + 1013904223u; return (s >> 8) * (1.f / 16777216.f); } };

// vertex: pos 3, normal 3, attr 4 (u, v = height above the street, seed, material), ext 2 (building height, -)
struct Mesh {
    std::vector<float> v;
    float street = 0;
    void put(float x, float y, float z, float nx, float ny, float nz, float u, float vv, float seed, float mat, float bh) {
        const float a[12] = {x, y, z, nx, ny, nz, u, vv, seed, mat, bh, 0}; v.insert(v.end(), a, a + 12);
    }
    // any quad a b c d (counter-clockwise seen from the normal side; the scene draws both sides)
    void quad(const float* a, const float* b, const float* c, const float* d, const float* n, float seed, float mat, float bh, float ua = 0, float ub = 1) {
        put(a[0], a[1], a[2], n[0], n[1], n[2], ua, a[1] - street, seed, mat, bh); put(b[0], b[1], b[2], n[0], n[1], n[2], ub, b[1] - street, seed, mat, bh);
        put(c[0], c[1], c[2], n[0], n[1], n[2], ub, c[1] - street, seed, mat, bh);
        put(a[0], a[1], a[2], n[0], n[1], n[2], ua, a[1] - street, seed, mat, bh); put(c[0], c[1], c[2], n[0], n[1], n[2], ub, c[1] - street, seed, mat, bh);
        put(d[0], d[1], d[2], n[0], n[1], n[2], ua, d[1] - street, seed, mat, bh);
    }
    // an axis-aligned box; walls carry facade coordinates (u along the wall, metres)
    void box(float x0, float z0, float x1, float z1, float y0, float y1, float seed, float mat, float roofMat, float bh, bool bottom = false) {
        auto wall = [&](float ax, float az, float bx, float bz, float nx, float nz) {
            const float len = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
            const float A[3] = {ax, y0, az}, B[3] = {bx, y0, bz}, C[3] = {bx, y1, bz}, D[3] = {ax, y1, az}, N[3] = {nx, 0, nz};
            quad(A, B, C, D, N, seed, mat, bh, 0, len);
        };
        wall(x0, z1, x1, z1, 0, 1); wall(x1, z0, x0, z0, 0, -1); wall(x1, z1, x1, z0, 1, 0); wall(x0, z0, x0, z1, -1, 0);
        const float A[3] = {x0, y1, z1}, B[3] = {x1, y1, z1}, C[3] = {x1, y1, z0}, D[3] = {x0, y1, z0}, N[3] = {0, 1, 0};
        quad(A, B, C, D, N, seed, roofMat, bh);
        if (bottom) { const float E[3] = {x0, y0, z0}, F[3] = {x1, y0, z0}, G[3] = {x1, y0, z1}, H[3] = {x0, y0, z1}, M[3] = {0, -1, 0}; quad(E, F, G, H, M, seed, roofMat, bh); }
    }
    // a water tower: legs, an octagonal wooden tank, a cone roof
    void water_tower(float cx, float cz, float y, float seed) {
        const float r = 2.0f, legs = 2.6f, tank = 3.8f, cone = 1.5f;
        for (int k = 0; k < 4; k++) { const float lx = cx + ((k & 1) ? 1.3f : -1.3f), lz = cz + ((k & 2) ? 1.3f : -1.3f); box(lx - 0.12f, lz - 0.12f, lx + 0.12f, lz + 0.12f, y, y + legs, seed, 2, 2, 0); }
        box(cx - 1.7f, cz - 1.7f, cx + 1.7f, cz + 1.7f, y + legs - 0.15f, y + legs, seed, 2, 2, 0, true);
        for (int k = 0; k < 8; k++) {
            const float a0 = k * 0.785398f, a1 = (k + 1) * 0.785398f, am = (a0 + a1) * 0.5f;
            const float A[3] = {cx + r * cosf(a0), y + legs, cz + r * sinf(a0)}, B[3] = {cx + r * cosf(a1), y + legs, cz + r * sinf(a1)};
            const float C[3] = {B[0], y + legs + tank, B[2]}, D[3] = {A[0], y + legs + tank, A[2]}, N[3] = {cosf(am), 0, sinf(am)};
            quad(A, B, C, D, N, seed, 3, 0, k * 1.53f, (k + 1) * 1.53f);
            const float T[3] = {cx, y + legs + tank + cone, cz}, U[3] = {cosf(am) * 0.7f, 0.7f, sinf(am) * 0.7f};
            quad(D, C, T, T, U, seed, 2, 0);
        }
    }
    // a New York fire escape on a wall: landings every floor, railings, zig-zag stairs
    void fire_escape(float ax, float az, float dx, float dz, float nx, float nz, float width, float fromY, float toY, float seed) {
        const float fh = 3.3f, depth = 1.2f;
        bool flip = false;
        for (float y = fromY; y <= toY; y += fh, flip = !flip) {
            const float x0 = ax, z0 = az, x1 = ax + dx * width, z1 = az + dz * width, ox = nx * depth, oz = nz * depth;
            const float N[3] = {0, 1, 0};
            const float A[3] = {x0, y, z0}, B[3] = {x1, y, z1}, C[3] = {x1 + ox, y, z1 + oz}, D[3] = {x0 + ox, y, z0 + oz};
            quad(A, B, C, D, N, seed, 2, 0);
            const float R0[3] = {x0 + ox, y + 0.95f, z0 + oz}, R1[3] = {x1 + ox, y + 0.95f, z1 + oz}, R2[3] = {x1 + ox, y + 1.02f, z1 + oz}, R3[3] = {x0 + ox, y + 1.02f, z0 + oz};
            const float NO[3] = {nx, 0, nz};
            quad(R0, R1, R2, R3, NO, seed, 2, 0);
            for (int k = 0; k <= 4; k++) {   // railing posts
                const float t = k / 4.f, px = x0 + dx * width * t + ox, pz = z0 + dz * width * t + oz;
                const float P0[3] = {px, y, pz}, P1[3] = {px + dx * 0.05f, y, pz + dz * 0.05f}, P2[3] = {px + dx * 0.05f, y + 1.0f, pz + dz * 0.05f}, P3[3] = {px, y + 1.0f, pz};
                quad(P0, P1, P2, P3, NO, seed, 2, 0);
            }
            if (y + fh <= toY) {   // the stair to the next landing, half way out
                const float s0 = flip ? 0.15f : 0.55f, s1 = flip ? 0.55f : 0.15f, w = 0.45f;
                const float S0[3] = {ax + dx * width * s0 + nx * 0.2f, y, az + dz * width * s0 + nz * 0.2f};
                const float S1[3] = {S0[0] + nx * w * 1.6f, y, S0[2] + nz * w * 1.6f};
                const float S2[3] = {ax + dx * width * s1 + nx * (0.2f + w * 1.6f), y + fh, az + dz * width * s1 + nz * (0.2f + w * 1.6f)};
                const float S3[3] = {ax + dx * width * s1 + nx * 0.2f, y + fh, az + dz * width * s1 + nz * 0.2f};
                quad(S0, S1, S2, S3, N, seed, 2, 0);
            }
        }
        // the drop ladder under the lowest landing
        const float lx = ax + dx * width * 0.85f + nx * depth, lz = az + dz * width * 0.85f + nz * depth;
        const float L0[3] = {lx, fromY - 3.0f, lz}, L1[3] = {lx + dx * 0.5f, fromY - 3.0f, lz + dz * 0.5f}, L2[3] = {lx + dx * 0.5f, fromY, lz + dz * 0.5f}, L3[3] = {lx, fromY, lz};
        const float NO[3] = {nx, 0, nz};
        quad(L0, L1, L2, L3, NO, seed, 2, 0);
    }
};

static bool init() {
    s_progCity = program(kCityVS, kCityFS); s_progSky = program(kSkyVS, kSkyFS); s_progPts = program(kPtsVS, kPtsFS);
    if (!s_progCity || !s_progSky || !s_progPts) return false;
    u_cityVP = glGetUniformLocation(s_progCity, "uVP"); u_cityEye = glGetUniformLocation(s_progCity, "uEye"); u_cityTime = glGetUniformLocation(s_progCity, "uTime");
    u_skyVP = glGetUniformLocation(s_progSky, "uVP"); u_skyEye = glGetUniformLocation(s_progSky, "uEye");
    u_ptsVP = glGetUniformLocation(s_progPts, "uVP"); u_ptsEye = glGetUniformLocation(s_progPts, "uEye");
    u_ptsTime = glGetUniformLocation(s_progPts, "uTime"); u_ptsMode = glGetUniformLocation(s_progPts, "uMode"); u_ptsScale = glGetUniformLocation(s_progPts, "uScale");
    // the city: the user stands on a roof (floor 1.6 m under the start head height), 80 m above the streets
    const float street = -81.6f, floor = -1.6f;
    Mesh m; m.street = street;
    std::vector<float> lights;
    Rng r{12345u};
    // our own roof: parapet with a stone cap, a stair house, a water tower, vents and a chimney
    const float bh0 = floor - street;
    m.box(-14, -14, 14, 14, street, floor, 0.5f, 0, 1, bh0);
    m.box(-14, -14, 14, -13.6f, floor, floor + 1.05f, 0.6f, 5, 5, 0); m.box(-14, 13.6f, 14, 14, floor, floor + 1.05f, 0.6f, 5, 5, 0);
    m.box(-14, -13.6f, -13.6f, 13.6f, floor, floor + 1.05f, 0.6f, 5, 5, 0); m.box(13.6f, -13.6f, 14, 13.6f, floor, floor + 1.05f, 0.6f, 5, 5, 0);
    m.box(4, 5, 8, 9.5f, floor, floor + 2.7f, 0.71f, 0, 1, 2.7f);
    m.water_tower(-7.5f, 7.5f, floor, 0.3f);
    m.box(6, -9, 8.5f, -6.5f, floor, floor + 1.1f, 0.2f, 2, 2, 0); m.box(-3, -10, -1.5f, -8.5f, floor, floor + 0.9f, 0.2f, 2, 2, 0);
    m.box(-11, -3, -10, -2, floor, floor + 2.2f, 0.73f, 0, 1, 2.2f);
    m.box(9, 2, 10.2f, 3.4f, floor, floor + 4.5f, 0.2f, 2, 2, 0);   // an old antenna mast foot
    m.box(9.5f, 2.5f, 9.7f, 2.9f, floor, floor + 9.0f, 0.2f, 2, 2, 0);
    lights.insert(lights.end(), {9.6f, floor + 9.1f, 2.7f, -0.25f});
    m.box(-700, -700, 700, 700, street - 2.f, street, 0.3f, 1, 1, 0);   // the streets (snow)
    // blocks, nearest first (the depth test then skips most hidden pixels)
    const float cell = 46.f, road = 16.f;
    struct Block { int gx, gz; float d; };
    std::vector<Block> blocks;
    for (int gz = -11; gz <= 11; gz++) for (int gx = -11; gx <= 11; gx++) blocks.push_back({gx, gz, sqrtf((float)(gx * gx + gz * gz))});
    std::sort(blocks.begin(), blocks.end(), [](const Block& a, const Block& b) { return a.d < b.d; });
    for (const Block& bk : blocks) {
        const float cx = bk.gx * cell, cz = bk.gz * cell;
        for (int k = 0; k < 4; k++) lights.insert(lights.end(), {cx - cell * 0.5f + 2.f, street + 6.5f, cz - cell * 0.5f + k * cell * 0.25f, 1.6f});
        lights.insert(lights.end(), {cx - cell * 0.25f, street + 6.5f, cz - cell * 0.5f + 2.f, 1.6f});
        lights.insert(lights.end(), {cx + cell * 0.25f, street + 6.5f, cz - cell * 0.5f + 2.f, 1.6f});
        if (bk.gx == 0 && bk.gz == 0) continue;
        const float dist = bk.d * cell;
        const bool isNear = dist < 150.f, mid = dist < 260.f;
        const float half = (cell - road) * 0.5f;
        // a row of narrower buildings along the block (tenements), or one big one
        const int n = r.f() < 0.45f ? 3 : r.f() < 0.5f ? 2 : 1;
        for (int b = 0; b < n; b++) {
            float x0 = cx - half + (2 * half) * b / n, x1 = cx - half + (2 * half) * (b + 1) / n, z0 = cz - half, z1 = cz + half;
            if (n > 1) { x0 += 0.3f; x1 -= 0.3f; }
            const float inset = n > 1 ? 0.5f : 1.f + r.f() * 2.f;
            z0 += inset; z1 -= inset;
            float hgt = 22.f + r.f() * 55.f + (r.f() < 0.18f ? 50.f + r.f() * 150.f : 0.f);
            if (dist < 70.f) hgt = 30.f + r.f() * 32.f;   // the near ones stay under the roof we stand on
            const float top = street + hgt, seed = r.f() * 100.f;
            m.box(x0, z0, x1, z1, street, top, seed, 0, 1, hgt);
            const float style = floorf(fmodf(seed * 0.137f, 1.f) * 4.f);
            if (mid && style < 2.5f) {   // stone cornice and a parapet
                m.box(x0 - 0.5f, z0 - 0.5f, x1 + 0.5f, z1 + 0.5f, top - 0.6f, top, seed, 5, 5, 0);
                m.box(x0, z0, x1, z0 + 0.3f, top, top + 0.9f, seed, 5, 5, 0); m.box(x0, z1 - 0.3f, x1, z1, top, top + 0.9f, seed, 5, 5, 0);
            }
            if (isNear || (mid && r.f() < 0.5f)) {
                if (r.f() < 0.55f) m.water_tower(x0 + (x1 - x0) * (0.3f + 0.4f * r.f()), z0 + (z1 - z0) * (0.3f + 0.4f * r.f()), top, seed);
                if (r.f() < 0.7f) m.box(x0 + 2, z0 + 2, x0 + 4.5f, z0 + 4, top, top + 2.6f, seed, 0, 1, 2.6f);   // stair house
                if (r.f() < 0.6f) { const float ax = x1 - 4 - r.f() * 4, az = z1 - 4 - r.f() * 4; m.box(ax, az, ax + 2.2f, az + 1.4f, top, top + 1.2f, seed, 2, 2, 0); }
            }
            if (isNear && style < 2.5f && hgt < 110.f) {   // fire escape and shop signs on the wall that faces the roof we stand on
                const bool facesX = fabsf(cx) > fabsf(cz);
                float ax, az, dx, dz, nx, nz, len;
                if (facesX) { nx = cx > 0 ? -1.f : 1.f; nz = 0; ax = cx > 0 ? x0 : x1; dx = 0; dz = 1; az = z0 + (z1 - z0) * 0.3f; len = (z1 - z0); }
                else { nz = cz > 0 ? -1.f : 1.f; nx = 0; az = cz > 0 ? z0 : z1; dz = 0; dx = 1; ax = x0 + (x1 - x0) * 0.3f; len = (x1 - x0); }
                const float w = std::min(6.5f, len * 0.4f);
                m.fire_escape(ax + nx * 0.02f, az + nz * 0.02f, dx, dz, nx, nz, w, street + 6.6f, top - 3.5f, seed);
                if (r.f() < 0.7f) {
                    const float sx = ax - dx * len * 0.25f + nx * 0.06f, sz = az - dz * len * 0.25f + nz * 0.06f, sw = 3.f + r.f() * 2.f, sy = street + 3.9f;
                    const float A[3] = {sx, sy, sz}, B[3] = {sx + dx * sw, sy, sz + dz * sw}, C[3] = {sx + dx * sw, sy + 0.7f, sz + dz * sw}, D[3] = {sx, sy + 0.7f, sz}, N[3] = {nx, 0, nz};
                    m.quad(A, B, C, D, N, r.f() * 100.f, 4, 0);
                }
            }
            if (hgt > 120.f && r.f() < 0.6f) {   // a setback tower and its red light
                const float sx = (x1 - x0) * 0.2f, sz = (z1 - z0) * 0.2f, th = 20.f + r.f() * 40.f;
                m.box(x0 + sx, z0 + sz, x1 - sx, z1 - sz, top, top + th, seed + 1.f, 0, 1, hgt + th);
                lights.insert(lights.end(), {(x0 + x1) * 0.5f, top + th + 1.f, (z0 + z1) * 0.5f, -1.2f});
            } else if (hgt > 70.f && r.f() < 0.3f) lights.insert(lights.end(), {(x0 + x1) * 0.5f, top + 1.f, (z0 + z1) * 0.5f, -1.0f});
        }
    }
    s_cityVerts = (int)(m.v.size() / 12);
    glGenVertexArrays(1, &s_vaoCity); glBindVertexArray(s_vaoCity);
    glGenBuffers(1, &s_vboCity); glBindBuffer(GL_ARRAY_BUFFER, s_vboCity);
    glBufferData(GL_ARRAY_BUFFER, m.v.size() * 4, m.v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 48, (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 48, (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 48, (void*)24);
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 48, (void*)40);
    static const float sky[] = {-1,-1,-1, 1,-1,-1, 1,1,-1, -1,-1,-1, 1,1,-1, -1,1,-1,  -1,-1,1, 1,1,1, 1,-1,1, -1,-1,1, -1,1,1, 1,1,1,
                                -1,-1,-1, -1,1,1, -1,-1,1, -1,-1,-1, -1,1,-1, -1,1,1,  1,-1,-1, 1,-1,1, 1,1,1, 1,-1,-1, 1,1,1, 1,1,-1,
                                -1,1,-1, 1,1,-1, 1,1,1, -1,1,-1, 1,1,1, -1,1,1,  -1,-1,-1, 1,-1,1, 1,-1,-1, -1,-1,-1, -1,-1,1, 1,-1,1};
    glGenVertexArrays(1, &s_vaoSky); glBindVertexArray(s_vaoSky);
    glGenBuffers(1, &s_vboSky); glBindBuffer(GL_ARRAY_BUFFER, s_vboSky);
    glBufferData(GL_ARRAY_BUFFER, sizeof sky, sky, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, (void*)0);
    s_lightCount = (int)(lights.size() / 4);
    glGenVertexArrays(1, &s_vaoLights); glBindVertexArray(s_vaoLights);
    glGenBuffers(1, &s_vboLights); glBindBuffer(GL_ARRAY_BUFFER, s_vboLights);
    glBufferData(GL_ARRAY_BUFFER, lights.size() * 4, lights.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 16, (void*)0);
    std::vector<float> snow; s_snowCount = 3500;
    for (int i = 0; i < s_snowCount; i++) { snow.push_back(r.f()); snow.push_back(r.f()); snow.push_back(r.f()); snow.push_back(r.f()); }
    glGenVertexArrays(1, &s_vaoSnow); glBindVertexArray(s_vaoSnow);
    glGenBuffers(1, &s_vboSnow); glBindBuffer(GL_ARRAY_BUFFER, s_vboSnow);
    glBufferData(GL_ARRAY_BUFFER, snow.size() * 4, snow.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 16, (void*)0);
    glBindVertexArray(0);
    glGenFramebuffers(1, &s_fbo);
    LOG("MPVR_CINEMENU_SCENE_DEV43: scene ready: %d city vertices, %d lights, %d snowflakes", s_cityVerts, s_lightCount, s_snowCount);
    return true;
}

// column-major 4x4: P * V for one eye (OpenXR pose, symmetric frustum)
static void eye_matrix(const HostStereoEye& e, float* out) {
    const float x = e.quat[0], y = e.quat[1], z = e.quat[2], w = e.quat[3];
    const float R[9] = {1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w),     // column 0 (right)
                        2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w),     // column 1 (up)
                        2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)};   // column 2 (back)
    float V[16] = {0};
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) V[j * 4 + i] = R[i * 3 + j];   // R transposed
    for (int i = 0; i < 3; i++) V[12 + i] = -(V[i] * e.pos[0] + V[4 + i] * e.pos[1] + V[8 + i] * e.pos[2]);
    V[15] = 1;
    const float n = 0.05f, f = 3000.f;
    float P[16] = {0};
    P[0] = 1.f / e.tanX; P[5] = 1.f / e.tanY; P[10] = -(f + n) / (f - n); P[11] = -1.f; P[14] = -2.f * f * n / (f - n);
    for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) {
        float s = 0; for (int k = 0; k < 4; k++) s += P[k * 4 + r] * V[c * 4 + k];
        out[c * 4 + r] = s;
    }
}

// MPVR_CINEMENU_ENV_DEV52: the environment of this frame: 0 Max's house, 1 the night city (procedural), 2 the skyline. A missing file shows the
// night city. The user's place in it is cinemenu_rig (walking, turning, the fixed panel).
static int s_envShown = -1;
static int env_now_real();
static int env_now() { return ::g_secretEnv ? ::g_secretEnv : env_now_real(); }   /* DEV1008: never saved as the menu's own */
static int env_now_real() { const int e = (int)(g_menuEnv + 0.5f); return e <= 0 ? 0 : 1; }   /* DEV1009: the house or the night city (the model) */
// the night city's roof: inside the parapet, around the stair house, the water tower, the vents and the mast
static bool night_walk(float x, float z, float* y) {
    *y = -1.6f;
    if (fabsf(x) > 13.2f || fabsf(z) > 13.2f) return false;
    static const float box[][4] = {{3.6f, 4.6f, 8.4f, 9.9f}, {-9.8f, 5.2f, -5.2f, 9.8f}, {5.6f, -9.4f, 8.9f, -6.1f}, {-3.4f, -10.4f, -1.1f, -8.1f},
                                   {-11.4f, -3.4f, -9.6f, -1.6f}, {8.6f, 1.6f, 10.6f, 3.8f}};
    for (const auto& b : box) if (x > b[0] && x < b[2] && z > b[1] && z < b[3]) return false;
    return true;
}
static float s_cityY;   /* DEV1006: the city has no walk grid: free, at the height set */
static bool walk_now(float x, float z, float* y) { if (s_envShown == 1) { const bool roof = fabsf(s_cityY) < 0.5f && fabsf(cinemenu_rig::r.P[0]) < 14.f && fabsf(cinemenu_rig::r.P[2]) < 14.f; if (!roof) { *y = cinemenu_rig::r.floor0 + s_cityY; return true; } const bool ok = night_walk(x, z, y); *y += s_cityY; return ok; } return cinemenu_house::floor_at(x, z, y); }   /* DEV1011 */

// Draws both eyes. The caller saves and restores the game's GL state around this.
// actors(sf, eye, w, h, vpScene) draws what belongs to the user (panel, pointer, hands, Discman) after the environment.
static float s_lastM[16];   // DEV805: tracking -> scene of this frame
extern "C" void pause_at_board1594(const HostStereoFrame* sf, float floor0);   /* wardrobe1594.h */
static bool render(const HostStereoFrame& sf, int w, int h, double time, const char* root, void (*actors)(const HostStereoFrame&,int,int,int,const float*)=nullptr) {
    int env = env_now();
    int asset = env == 1 ? -1 : cinemenu_house::prepare(root, env);
    if (env != 1 && asset < 0) env = 1;   // no file: the night city
    if ((env == 1 || env == 4) && !s_ready) { if (s_failed) return false; s_ready = init(); if (!s_ready) { s_failed = true; LOG("MPVR_CINEMENU_SCENE_DEV43: scene FAILED"); return false; } }
    const bool envChanged = env != s_envShown && (env == 1 || asset > 0);
    if (envChanged) s_envShown = env;
    if (envChanged || !cinemenu_rig::r.placed) {   // a new environment, or the menu opened again: the user starts at its spawn
        float f0 = -1.6f;
        if (env != 1 && !cinemenu_house::floor_at(env >= 4 ? 30.f : 0.f, 0.f, &f0)) f0 = -1.6f;
        cinemenu_rig::place(sf, f0); if (env == 0) pause_at_board1594(&sf, f0); if (env >= 4) cinemenu_rig::r.P[0] = 30.f;   /* DEV1008: the house's things lie far from here */
        cam_diag("ENV shown %d, floor %.2f", env, f0);
    }
    cinemenu_rig::set_panel_docked(env == 0 && asset > 0, sf);
    if (env == 0 && asset > 0) { float hh[3]; cinemenu_rig::head_scene(sf, hh); ::menu_rain_tick(hh, cinemenu_rig::head_yaw(sf.eye[0].quat) - cinemenu_rig::r.theta, root); }   // DEV950
    float M[16]; cinemenu_rig::matrix(M); memcpy(s_lastM, M, 64);
    if (!s_fbo) glGenFramebuffers(1, &s_fbo);   // MPVR_CINEMENU_HOUSE_DEV47: the house path does not run the city's init()
    const bool noMs1168 = msaa_n1483() > 1; static int msWas1168 = -1;   /* MPVR_HOUSE_NO_MSAA_1168: the user: no MSAA in the house on any headset, only in the game (on a 3S the frame finished in parts + MSAA = 30 fps) */
    if (msWas1168 != (int)noMs1168) { msWas1168 = noMs1168; s_dw = 0; LOG("MPVR_HOUSE_NO_MSAA_1168: the house drawn %s", noMs1168 ? "WITHOUT MSAA; the game keeps it" : "without MSAA (off in the settings too)"); }
    if (s_dw != w || s_dh != h) {
        if (!s_depth) glGenRenderbuffers(1, &s_depth);
        glBindRenderbuffer(GL_RENDERBUFFER, s_depth); if (noMs1168) glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h); else msaa_storage1483(w, h);   /* MPVR_GFX_EXTRA_DEV1483 */
        s_dw = w; s_dh = h;
    }
    glDisable(GL_SCISSOR_TEST); glDisable(GL_STENCIL_TEST); glDisable(GL_CULL_FACE); glDisable(0x8DB9);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    const float t = (float)fmod(time, 10000.0);
    bool ok = true;
    nightmare_title::update(env == 0 && asset > 0, time);
    for (int e = 0; e < 2; e++) {
        GLuint tex = host_stereo_acquire(e);
        if (!tex) { ok = false; break; }
        glBindFramebuffer(GL_FRAMEBUFFER, s_fbo);
        if (noMs1168) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0); else msaa_attach1483(tex);   /* MPVR_GFX_EXTRA_DEV1483 */
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, s_depth);
        glViewport(0, 0, w, h);
        glDepthMask(GL_TRUE); glClearDepthf(1.f); glClearColor(0.03f, 0.035f, 0.05f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        MENU_FINISH928();   /* DEV928: after the clear */ if (e == 0) { perf_hud_begin1483(); g_hostRefresh1483 = 72; host_stereo_rect1485(w, h); }   /* MPVR_GAME_RES_SLIDER_DEV1484: the house always 72 Hz */
        float ev[16]; eye_matrix(sf.eye[e], ev);
        float vp[16];   // scene -> clip
        for (int c = 0; c < 4; c++) for (int r2 = 0; r2 < 4; r2++) { float sum = 0; for (int k = 0; k < 4; k++) sum += ev[k * 4 + r2] * M[c * 4 + k]; vp[c * 4 + r2] = sum; }
        float eye[3]; cinemenu_rig::to_scene(sf.eye[e].pos, eye);
        if (env != 1) {   // a file environment (black for the moment it loads)
            ::lamp_begin1193(sf, e); if (env == 0 && asset > 0) ::log_draw_g1195(vp);   /* MPVR_FIRE_LOGS_1195: before the house: the flames go over them */   /* MPVR_HOUSE_LAMP_1193 */
            if (asset > 0) { glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); ::gpt_begin1340(0, e); if (!::q2ab_skip1412(2)) cinemenu_house::draw(vp, time); ::gpt_end1340();   /* MPVR_Q2_AB_DEV1412 */   /* MPVR_HOUSE_GPU_DEV1340 */
                if (env == 4 && s_ready) { glDepthMask(GL_FALSE); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); glUseProgram(s_progPts); glUniformMatrix4fv(u_ptsVP, 1, GL_FALSE, vp); glUniform3fv(u_ptsEye, 1, eye); glUniform1f(u_ptsTime, t); glUniform1f(u_ptsScale, h * 0.5f / sf.eye[e].tanY); glUniform1i(u_ptsMode, 1); glBindVertexArray(s_vaoSnow); glDrawArrays(GL_POINTS, 0, s_snowCount); glDisable(GL_BLEND); glDepthMask(GL_TRUE); } }   /* DEV1008: the snow */
        } else {
            glDisable(GL_BLEND);
            glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
            glUseProgram(s_progCity); glUniformMatrix4fv(u_cityVP, 1, GL_FALSE, vp); glUniform3fv(u_cityEye, 1, eye); glUniform1f(u_cityTime, t); { static GLint uf = -1; if (uf < 0) uf = glGetUniformLocation(s_progCity, "uFlash"); glUniform1f(uf, ::g_menuFlash); }
            glBindVertexArray(s_vaoCity); glDrawArrays(GL_TRIANGLES, 0, s_cityVerts);
            glDepthMask(GL_FALSE);
            glUseProgram(s_progSky); glUniformMatrix4fv(u_skyVP, 1, GL_FALSE, vp); glUniform3fv(u_skyEye, 1, eye); { static GLint uf = -1, ub = -1; if (uf < 0) { uf = glGetUniformLocation(s_progSky, "uFlash"); ub = glGetUniformLocation(s_progSky, "uBolt"); } static float lf, ba, bs; if (e == 0) { if (lf <= 0.001f && ::g_menuFlash > 0.001f) { ba = -0.8f + 1.6f * (float)(rand() % 100) * 0.01f; bs = (float)(rand() % 628) * 0.01f; } lf = ::g_menuFlash; } glUniform1f(uf, ::g_menuFlash); glUniform2f(ub, ba, bs); }
            glBindVertexArray(s_vaoSky); glDrawArrays(GL_TRIANGLES, 0, 36);
            glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            glUseProgram(s_progPts); glUniformMatrix4fv(u_ptsVP, 1, GL_FALSE, vp); glUniform3fv(u_ptsEye, 1, eye);
            glUniform1f(u_ptsTime, t); glUniform1f(u_ptsScale, h * 0.5f / sf.eye[e].tanY);
            glUniform1i(u_ptsMode, 0); glBindVertexArray(s_vaoLights); glDrawArrays(GL_POINTS, 0, s_lightCount);
            glUniform1i(u_ptsMode, 1); glBindVertexArray(s_vaoSnow); glDrawArrays(GL_POINTS, 0, s_snowCount);
            glDisable(GL_BLEND); glDepthMask(GL_TRUE);
        }
        if (env == 0 && asset > 0) ::lamp_draw1193(vp);   /* MPVR_HOUSE_LAMP_1193 */
        if (env == 0 && asset > 0 && !g_creditsOn) nightmare_title::draw(vp, time);   // DEV306: the credits screen takes its place
        MENU_FINISH928();   /* DEV928: environment and title */
        if (actors) actors(sf, e, w, h, vp);
        glBindFramebuffer(GL_FRAMEBUFFER, s_fbo); perf_hud_eye1483(e, w, h);   /* MPVR_PERF_HUD_DEV1483 */
        { gltag1520("end of the menu eye (depth discard)", -1); glBindFramebuffer(GL_FRAMEBUFFER, s_fbo); const GLenum dsa1415 = GL_DEPTH_STENCIL_ATTACHMENT; glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, &dsa1415);   /* MPVR_EYE_INVALIDATE_DEV1415 */
          static bool lg1415; if (!lg1415) { lg1415 = true; LOG("MPVR_EYE_INVALIDATE_DEV1415: the menu eye's depth + stencil discarded after each eye (not stored by the tiler), gl error %x", (unsigned)glGetError()); } }
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
        host_stereo_release(e);
    }
    ::lamp_end1193();   /* MPVR_HOUSE_LAMP_1193 */
    glBindVertexArray(0);
    return ok;
}

}  // namespace cinemenu_scene
