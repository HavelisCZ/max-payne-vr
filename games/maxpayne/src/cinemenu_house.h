#include <android/asset_manager.h>
// MPVR_CINEMENU_ENV_DEV52: a 3D environment of the custom main menu read from the player's Quest folder (never from the APK):
//   env 0 Max's house  <root>/mpvr_menu_house.bin    ("MAX PAYNE house map REMAKE" by Neo_minigan, CC BY 4.0)
//   env 2 skyline      <root>/mpvr_menu_skyline.bin  ("city at night low poly skyscrapers", the player's own download)
// Converted on the PC: chunks (frustum-culled per eye), ETC1 textures with mipmaps, and a walk grid (floor height per cell, or blocked) for
// walking in the menu. Only one environment is held at a time: switching frees the GPU objects of the previous one. The file is read on a worker
// thread and uploaded once on the GL thread; it is drawn unlit (lighting is baked in its textures). The old MPVRHOUSE1 file still loads (no walking).
#pragma once
#include <GLES3/gl3.h>
extern float g_fireMenu1196; extern float g_fireBoost1195; float lamp_k1193(); float lamp_fl1193();   /* MPVR_HOUSE_LAMP_1193 (lamp1193.h) */
#include <algorithm>
#include <sys/stat.h>   // DEV391
bool settings_q2perf1397();   /* MPVR_Q2_HOUSE_DEV1413 (settings.cpp) */ extern float g_homePlant[3];   /* DEV792 */ extern float g_houseTex;   // DEV391: 0 LOW, 1 MEDIUM, 2 HIGH (settings.cpp)
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <thread>   /* MPVR_FIRE_DEV1425 */
#include <zlib.h>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace cinemenu_house {

struct Chunk { GLuint vao = 0, vbo[3] = {0, 0, 0}, ibo = 0; int tex = -1; bool blend = false; int count = 0; float bb[6]; };
static std::string s_root1425; static std::vector<uint32_t> s_fireCh1425; static int s_fireGone1425;   /* MPVR_FIRE_DEV1425 */
static bool fire_gone1425(const float* P, uint32_t nv, const uint32_t* t3) {   /* the old fire picture (z -8.5467) and the old low-poly logs in the firebox */
    float v[3][3]; for (int k = 0; k < 3; k++) { if (t3[k] >= nv) return false; for (int a = 0; a < 3; a++) v[k][a] = P[(size_t)t3[k] * 3 + a]; }
    bool card = true; for (int k = 0; k < 3 && card; k++) card = fabsf(v[k][2] + 8.5467f) < 0.002f && v[k][0] > 0.54f && v[k][0] < 1.74f && v[k][1] > -1.54f && v[k][1] < -0.80f; if (card) return true;
    for (int k = 0; k < 3; k++) if (v[k][0] <= 0.62f || v[k][0] >= 1.68f || v[k][1] <= -1.43f || v[k][1] >= -1.0f || v[k][2] <= -8.97f || v[k][2] >= -8.40f) return false;
    float a[3] = {v[1][0] - v[0][0], v[1][1] - v[0][1], v[1][2] - v[0][2]}, b[3] = {v[2][0] - v[0][0], v[2][1] - v[0][1], v[2][2] - v[0][2]}; const float cx = a[1] * b[2] - a[2] * b[1], cy = a[2] * b[0] - a[0] * b[2], cz = a[0] * b[1] - a[1] * b[0];
    return 0.5f * sqrtf(cx * cx + cy * cy + cz * cz) < 0.004f; }
static std::vector<Chunk> s_chunks;
static std::vector<GLuint> s_tex;
static GLuint s_prog;
static GLint u_vp, u_tex, u_flick, u_blend, u_gain, u_lvp, u_sh, u_ld, u_fk;   /* DEV952 */
static int s_state;      // 0 loading, 1 ready, -1 no file / failed
static int s_env = -1;   // the environment held (or being read)
static size_t s_tris;
// walk grid
static std::vector<int16_t> s_grid;
static std::vector<std::vector<int16_t>> s_layers;   // DEV245: further floors of cells that have more than one (upstairs)
static float s_gx0, s_gz0, s_gcell;
static uint32_t s_gnx, s_gnz;
// worker hand-off
static std::mutex s_mx;
static std::shared_ptr<std::vector<uint8_t>> s_file;
static std::atomic<int> s_read{0};   // 0 idle, 1 reading, 2 read, -1 failed
static std::atomic<int> s_gen{0};

static const char* kVS = R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec2 aUv; layout(location=2) in vec4 aCol; uniform mat4 uVP; uniform vec3 uPlantOff; uniform vec3 uZ; out vec2 vUv; out vec3 vW; out vec3 vC;
void main(){ vC=aCol.rgb; if(aPos.x>0.50&&aPos.x<1.80&&aPos.y<-0.74&&aPos.y>-1.62&&aPos.z>-9.02&&aPos.z<-8.32) vC*=vec3(0.16,0.13,0.11); /* MPVR_FIREBOX_SOOT_1156 */ vUv=aUv; vec3 q=aPos; if(q.x>-3.4&&q.x<-1.98&&q.y>-1.75&&q.y<-0.9&&q.z>0.65&&q.z<2.25) q+=uPlantOff; vW=q; gl_Position=uVP*vec4(q,1.0); if(uZ.x>0.0){ float w=gl_Position.w; float n=uZ.x*0.9; if(w>n){ float zn=uZ.y+uZ.z/n; gl_Position.z=w*(zn+(1.0-zn)*(1.0-1.0/(1.0+(w-n)/50.0))); } } })";
static const char* kFS = R"(#version 300 es
precision mediump float; in vec2 vUv; in vec3 vC; in highp vec3 vW; uniform sampler2D uTex; uniform float uFlick; uniform float uGain; uniform int uBlend; uniform float uFk;
uniform highp sampler2DShadow uSh; uniform highp mat4 uLVP; uniform highp vec3 uLd; out vec4 o;
uniform highp vec2 uDk1193;
vec3 dk1193(){ if(uDk1193.x<=0.0) return vec3(1.0); highp vec3 n=cross(dFdx(vW),dFdy(vW)); highp vec3 l=vec3(1.15,-1.15,-8.25)-vW; highp float d2=dot(l,l); float nl=abs(dot(n,l))*inversesqrt(max(dot(n,n)*d2,1e-30)); float f=(vW.x>3.70||vW.z>2.72)?0.0:(0.3+0.7*nl)/(1.0+d2*0.08333)*2.9*uDk1193.y; f=f/(1.0+0.28*f); return mix(vec3(1.0),min(vec3(0.20,0.22,0.28)+vec3(1.0,0.50,0.20)*f,vec3(1.7,0.92,0.50)),uDk1193.x); }   /* MPVR_HOUSE_LAMP_1193 */
void main(){ vec4 c=texture(uTex,vUv); vec3 k=c.rgb*vC*uFlick*uGain*dk1193();
 if(uFk>0.002&&uBlend!=2){ highp vec3 n=normalize(cross(dFdx(vW),dFdy(vW))); highp float d=dot(n,-uLd); highp vec3 p=vW+n*(d>0.0?1.0:-1.0)*0.04; highp vec4 lp=uLVP*vec4(p,1.0); highp vec3 sc=lp.xyz/lp.w*0.5+0.5; float sh=0.0;
  if(sc.x>0.0&&sc.x<1.0&&sc.y>0.0&&sc.y<1.0&&sc.z<1.0){ highp float z=sc.z-0.0012; highp float e=1.3/2048.0;
   sh=texture(uSh,vec3(sc.x,sc.y,z)); }
  k+=c.rgb*vec3(0.62,0.72,1.0)*uFk*(0.04+7.0*sh*abs(d)); }
 k=min(k,vec3(1.0));
 if(uBlend==2){ o=vec4(vec3(0.01,0.012,0.018)+vec3(0.55,0.68,1.0)*min(uFk*0.75,1.0),0.92); } else if(uBlend==0){ o=vec4(k,1.0); } else { if(c.a<0.02) discard; o=vec4(k,c.a); } })";

static const char* kVS0 = R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec2 aUv; layout(location=2) in vec4 aCol; uniform mat4 uVP; uniform vec3 uPlantOff; uniform vec3 uZ; out vec2 vUv; out vec3 vC;
void main(){ vC=aCol.rgb; if(aPos.x>0.50&&aPos.x<1.80&&aPos.y<-0.74&&aPos.y>-1.62&&aPos.z>-9.02&&aPos.z<-8.32) vC*=vec3(0.16,0.13,0.11); /* MPVR_FIREBOX_SOOT_1156 */ vUv=aUv; vec3 q=aPos; if(q.x>-3.4&&q.x<-1.98&&q.y>-1.75&&q.y<-0.9&&q.z>0.65&&q.z<2.25) q+=uPlantOff; gl_Position=uVP*vec4(q,1.0); if(uZ.x>0.0){ float w=gl_Position.w; float n=uZ.x*0.9; if(w>n){ float zn=uZ.y+uZ.z/n; gl_Position.z=w*(zn+(1.0-zn)*(1.0-1.0/(1.0+(w-n)/50.0))); } } })";
static const char* kFS0 = R"(#version 300 es
precision mediump float; in vec2 vUv; in vec3 vC; uniform sampler2D uTex; uniform float uFlick; uniform float uGain; uniform int uBlend; out vec4 o;
void main(){ vec4 c=texture(uTex,vUv); vec3 k=min(c.rgb*vC*uFlick*uGain,vec3(1.0)); if(uBlend==2){ o=vec4(0.01,0.012,0.018,0.92); } else if(uBlend==0){ o=vec4(k,1.0); } else { if(c.a<0.02) discard; o=vec4(k,c.a); } })";
static GLuint s_prog0; static GLint u0_vp, u0_tex, u0_flick, u0_blend, u0_gain;   /* DEV973: no flash on: the plain program */

static const char* kVSD1194 = R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec2 aUv; layout(location=2) in vec4 aCol; uniform mat4 uVP; uniform vec3 uPlantOff; uniform vec3 uZ; out vec2 vUv; out vec3 vC; out highp vec3 vW;
void main(){ vC=aCol.rgb; if(aPos.x>0.50&&aPos.x<1.80&&aPos.y<-0.74&&aPos.y>-1.62&&aPos.z>-9.02&&aPos.z<-8.32) vC*=vec3(0.16,0.13,0.11); /* MPVR_FIREBOX_SOOT_1156 */ vUv=aUv; vec3 q=aPos; if(q.x>-3.4&&q.x<-1.98&&q.y>-1.75&&q.y<-0.9&&q.z>0.65&&q.z<2.25) q+=uPlantOff; vW=q; gl_Position=uVP*vec4(q,1.0); if(uZ.x>0.0){ float w=gl_Position.w; float n=uZ.x*0.9; if(w>n){ float zn=uZ.y+uZ.z/n; gl_Position.z=w*(zn+(1.0-zn)*(1.0-1.0/(1.0+(w-n)/50.0))); } } })";
static const char* kFSD1194 = R"(#version 300 es
precision mediump float; in vec2 vUv; in vec3 vC; in highp vec3 vW; uniform sampler2D uTex; uniform float uFlick; uniform float uGain; uniform int uBlend; out vec4 o;
uniform highp vec2 uDk1193;
vec3 dk1193(){ if(uDk1193.x<=0.0) return vec3(1.0); highp vec3 n=cross(dFdx(vW),dFdy(vW)); highp vec3 l=vec3(1.15,-1.15,-8.25)-vW; highp float d2=dot(l,l); float nl=abs(dot(n,l))*inversesqrt(max(dot(n,n)*d2,1e-30)); float f=(vW.x>3.70||vW.z>2.72)?0.0:(0.3+0.7*nl)/(1.0+d2*0.08333)*2.9*uDk1193.y; f=f/(1.0+0.28*f); return mix(vec3(1.0),min(vec3(0.20,0.22,0.28)+vec3(1.0,0.50,0.20)*f,vec3(1.7,0.92,0.50)),uDk1193.x); }   /* MPVR_HOUSE_LAMP_1193 */
void main(){ vec4 c=texture(uTex,vUv); vec3 k=min(c.rgb*vC*uFlick*uGain*dk1193(),vec3(1.0)); if(uBlend==2){ o=vec4(0.01,0.012,0.018,0.92); } else if(uBlend==0){ o=vec4(k,1.0); } else { if(c.a<0.02) discard; o=vec4(k,c.a); } })";
static GLuint s_progLit1194, s_progD1194;   /* MPVR_HOUSE_LAMP_FAST_1194: the lit house with its own program as before, the dark one with the fire's light */
static void lamp_prog1194(bool dark) {
    static GLint L[2][5]; static bool made; if (!s_prog0) return;
    auto loc = [](GLuint p, GLint* u) { static const char* nm[5] = {"uVP", "uTex", "uFlick", "uBlend", "uGain"}; for (int k = 0; k < 5; k++) u[k] = glGetUniformLocation(p, nm[k]); };
    if (!made) { made = true; s_progLit1194 = s_prog0; loc(s_prog0, L[0]); const GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(v, 1, &kVSD1194, nullptr); glCompileShader(v); glShaderSource(f, 1, &kFSD1194, nullptr); glCompileShader(f);
        GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f); GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { glDeleteProgram(p); p = 0; } else loc(p, L[1]); s_progD1194 = p;
        LOG("MPVR_HOUSE_LAMP_FAST_1194: the program of the dark house %s", p ? "ready" : "FAILED (the house stays lit)"); }
    const int k = dark && s_progD1194 ? 1 : 0; s_prog0 = k ? s_progD1194 : s_progLit1194; u0_vp = L[k][0]; u0_tex = L[k][1]; u0_flick = L[k][2]; u0_blend = L[k][3]; u0_gain = L[k][4]; }

static const char* file_of(int env) { return env == 4 ? "mpvr_menu_roscoe.bin" : env == 3 ? "mpvr_menu_city.bin" : env == 2 ? "mpvr_menu_skyline.bin" : "mpvr_menu_house.bin"; }

static void unload() {
    for (Chunk& c : s_chunks) { glDeleteVertexArrays(1, &c.vao); glDeleteBuffers(c.vbo[2] ? 3 : 2, c.vbo); glDeleteBuffers(1, &c.ibo); }
    s_chunks.clear();
    if (!s_tex.empty()) glDeleteTextures((GLsizei)s_tex.size(), s_tex.data());
    s_tex.clear(); s_grid.clear(); s_layers.clear(); s_gnx = s_gnz = 0; s_tris = 0;
    s_state = 0; s_env = -1;
}

static void start_read(const std::string& path) {
    const int gen = ++s_gen;
    s_read.store(1);
    std::thread([path, gen] {
        auto d = std::make_shared<std::vector<uint8_t>>();
        bool ok = false;
        if (FILE* f = fopen(path.c_str(), "rb")) {
            fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET);
            if (n > 32) { d->resize((size_t)n); ok = fread(d->data(), 1, d->size(), f) == d->size(); }
            fclose(f);
        }
        // Uninstall removes external files. Ship the default house in the APK
        // and read it directly when the optional external environment is absent.
        if(!ok && g_app && g_app->activity && g_app->activity->assetManager){
            const size_t slash=path.find_last_of('/');
            const std::string asset="menu/"+path.substr(slash==std::string::npos?0:slash+1);
            if(AAsset* a=AAssetManager_open(g_app->activity->assetManager,asset.c_str(),AASSET_MODE_RANDOM)){
                const off_t n=AAsset_getLength(a);
                if(n>32 && n<1024*1024*1024){
                    d->resize((size_t)n);size_t done=0;
                    while(done<d->size()){
                        const int got=AAsset_read(a,d->data()+done,std::min((size_t)1048576,d->size()-done));
                        if(got<=0)break;
                        done+=(size_t)got;
                    }
                    ok=done==d->size();
                    if(ok)LOG("MPVR_HOUSE_0900: bundled environment loaded %s (%zu bytes)",asset.c_str(),done);
                }
                AAsset_close(a);
            }
        }
        ok = ok && (!memcmp(d->data(), "MPVRSCN2", 8) || !memcmp(d->data(), "MPVRHOUSE1", 10));
        std::lock_guard<std::mutex> g(s_mx);
        if (gen != s_gen.load()) return;   // another environment was asked for meanwhile
        if (ok) { s_file = d; s_read.store(2); } else s_read.store(-1);
    }).detach();
}

// GL thread: build the GPU objects from the read file.
// MPVR_HOUSE_SURFACES_DEV376: every horizontal face of the house mesh (tables, shelves, counters, the floor) on the walk grid's cells, up to 4 heights
// per cell (cm), built once while the house is uploaded: things let go in the house land on the furniture, not through it onto the floor.
static std::vector<int16_t> s_surf; static const int kSurfL = 4;
static void surf_put(size_t c, float y) { int16_t* s = &s_surf[c * kSurfL]; const int16_t v = (int16_t)std::max(-32000.f, std::min(32000.f, y * 100.f));
    int lo = 0; for (int k = 0; k < kSurfL; k++) { if (s[k] != -32768 && abs(s[k] - v) <= 2) { if (v > s[k]) s[k] = v; return; } if (s[k] == -32768) { s[k] = v; return; } if (s[k] < s[lo]) lo = k; }
    if (v > s[lo]) s[lo] = v; }
static void surf_add(const uint8_t* pos, uint32_t nv, const uint8_t* idx, uint32_t ni) {
    if (s_surf.empty()) return;
    for (uint32_t t = 0; t + 2 < ni; t += 3) {
        uint32_t i3[3]; memcpy(i3, idx + (size_t)t * 4, 12); if (i3[0] >= nv || i3[1] >= nv || i3[2] >= nv) continue; float a[3], b[3], c[3];
        memcpy(a, pos + (size_t)i3[0] * 12, 12); memcpy(b, pos + (size_t)i3[1] * 12, 12); memcpy(c, pos + (size_t)i3[2] * 12, 12);
        const float u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, w[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
        const float n[3] = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]}, l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        if (l < 1e-9f || fabsf(n[1]) < 0.85f * l) continue;   // horizontal faces only (either side up)
        const float x0 = fminf(a[0], fminf(b[0], c[0])), x1 = fmaxf(a[0], fmaxf(b[0], c[0])), z0 = fminf(a[2], fminf(b[2], c[2])), z1 = fmaxf(a[2], fmaxf(b[2], c[2]));
        const int ix0 = std::max(0, (int)floorf((x0 - s_gx0) / s_gcell)), ix1 = std::min((int)s_gnx - 1, (int)floorf((x1 - s_gx0) / s_gcell));
        const int iz0 = std::max(0, (int)floorf((z0 - s_gz0) / s_gcell)), iz1 = std::min((int)s_gnz - 1, (int)floorf((z1 - s_gz0) / s_gcell));
        if (ix1 < ix0 || iz1 < iz0 || ix1 - ix0 > 400 || iz1 - iz0 > 400) continue;
        const float d = u[0] * w[2] - u[2] * w[0]; if (fabsf(d) < 1e-9f) continue;
        { const int cx = (int)floorf(((a[0] + b[0] + c[0]) / 3.f - s_gx0) / s_gcell), cz = (int)floorf(((a[2] + b[2] + c[2]) / 3.f - s_gz0) / s_gcell);   // a face smaller than a cell
          if (cx >= 0 && cz >= 0 && cx < (int)s_gnx && cz < (int)s_gnz) surf_put((size_t)cz * s_gnx + cx, (a[1] + b[1] + c[1]) / 3.f); }
        for (int iz = iz0; iz <= iz1; iz++) for (int ix = ix0; ix <= ix1; ix++) {
            const float px = s_gx0 + (ix + 0.5f) * s_gcell - a[0], pz = s_gz0 + (iz + 0.5f) * s_gcell - a[2];
            const float s1 = (px * w[2] - pz * w[0]) / d, s2 = (u[0] * pz - u[2] * px) / d;
            if (s1 < -0.02f || s2 < -0.02f || s1 + s2 > 1.02f) continue;
            surf_put((size_t)iz * s_gnx + ix, a[1] + s1 * u[1] + s2 * w[1]);
        }
    }
}
// the highest house surface at x, z not above ref (scene metres)
static bool surface_at(float x, float z, float ref, float* y) {
    if (s_state != 1 || s_surf.empty()) return false;
    const int ix = (int)floorf((x - s_gx0) / s_gcell), iz = (int)floorf((z - s_gz0) / s_gcell);
    if (ix < 0 || iz < 0 || ix >= (int)s_gnx || iz >= (int)s_gnz) return false;
    const int16_t* s = &s_surf[((size_t)iz * s_gnx + ix) * kSurfL]; float best = -1e9f;
    for (int k = 0; k < kSurfL; k++) if (s[k] != -32768) { const float h = s[k] * 0.01f; if (h <= ref && h > best) best = h; }
    if (best < -1e8f) return false; *y = best; return true;
}
static int s_case1595;
static bool pic_gone1598(const float* P, uint32_t nv, const uint32_t* t) { for (int k = 0; k < 3; k++) { if (t[k] >= nv) return false; const float* q = P + (size_t)t[k] * 3; if (q[0] < -8.315f || q[0] > -8.28f || q[1] < -0.40f || q[1] > 0.06f || q[2] < -7.78f || q[2] > -6.47f) return false; }
    float lo = 9.f, hi = -9.f; for (int k = 0; k < 3; k++) { lo = fminf(lo, P[(size_t)t[k] * 3 + 2]); hi = fmaxf(hi, P[(size_t)t[k] * 3 + 2]); } static int n = 0; if (++n == 1) LOG("MPVR_POSTER_DEV1598: the two framed pictures over the low bookcase out of the house"); return hi < -7.26f || lo > -6.99f; }   /* MPVR_POSTER_DEV1598: the sailing boat and the astronauts */
static bool case_gone1595(const float* P, uint32_t nv, const uint32_t* t) { if (pic_gone1598(P, nv, t)) return true; for (int k = 0; k < 3; k++) { if (t[k] >= nv) return false; const float* q = P + (size_t)t[k] * 3; if (q[0] < -8.262f || q[0] > -7.86f || q[1] < -1.72f || q[1] > 0.20f || q[2] < 1.10f || q[2] > 2.30f) return false; } return true; }   /* MPVR_WARDROBE_PLACE_DEV1595: the bookcase by the curtain: the wardrobe stands there */
static bool upload(const std::vector<uint8_t>& file) {
    const uint8_t* p = file.data(); const uint8_t* end = p + file.size();
    const bool v2 = !memcmp(p, "MPVRSCN2", 8);
    auto u32 = [&](uint32_t& v) { if (end - p < 4) return false; memcpy(&v, p, 4); p += 4; return true; };
    p += 12;
    uint32_t nt, np;
    if (!u32(nt) || !u32(np) || nt > 256 || np > 65536) return false;
    if (v2) {
        if (end - p < 20) return false;
        memcpy(&s_gx0, p, 4); memcpy(&s_gz0, p + 4, 4); memcpy(&s_gcell, p + 8, 4); memcpy(&s_gnx, p + 12, 4); memcpy(&s_gnz, p + 16, 4); p += 20;
        const size_t cells = (size_t)s_gnx * s_gnz;
        if (s_gnx > 8192 || s_gnz > 8192 || (size_t)(end - p) < cells * 2 || !(s_gcell > 0.f)) return false;
        s_grid.resize(cells); memcpy(s_grid.data(), p, cells * 2); p += cells * 2;
        if (s_env <= 1) { int fx = 0; for (uint32_t iz = 0; iz < s_gnz; iz++) for (uint32_t ix = 0; ix < s_gnx; ix++) { const float x = s_gx0 + (ix + 0.5f) * s_gcell, z = s_gz0 + (iz + 0.5f) * s_gcell; int16_t& g = s_grid[(size_t)iz * s_gnx + ix]; if (x > -0.98f && x < 0.50f && z > -2.67f && z < -0.66f && g != -170) { g = -170; fx++; } } LOG("MPVR_TABLE_DEV1376: %d walk cells under the coffee table back to the floor", fx); }   /* MPVR_TABLE_DEV1376 */
        s_surf.assign(cells * kSurfL, (int16_t)-32768);   // DEV376
    }
    if (!s_prog) {
        GLuint vs = glCreateShader(GL_VERTEX_SHADER), fs = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(vs, 1, &kVS, nullptr); glCompileShader(vs); glShaderSource(fs, 1, &kFS, nullptr); glCompileShader(fs);
        s_prog = glCreateProgram(); glAttachShader(s_prog, vs); glAttachShader(s_prog, fs); glLinkProgram(s_prog); glDeleteShader(vs); glDeleteShader(fs);
        GLint linked = 0; glGetProgramiv(s_prog, GL_LINK_STATUS, &linked);
        if (!linked) { LOG("MPVR_CINEMENU_ENV_DEV52: shader link failed"); glDeleteProgram(s_prog); s_prog = 0; return false; }
        u_vp = glGetUniformLocation(s_prog, "uVP"); u_tex = glGetUniformLocation(s_prog, "uTex"); u_flick = glGetUniformLocation(s_prog, "uFlick");
        u_blend = glGetUniformLocation(s_prog, "uBlend"); u_gain = glGetUniformLocation(s_prog, "uGain");
        u_lvp = glGetUniformLocation(s_prog, "uLVP"); u_sh = glGetUniformLocation(s_prog, "uSh"); u_ld = glGetUniformLocation(s_prog, "uLd"); u_fk = glGetUniformLocation(s_prog, "uFk");
        { GLuint vs0 = glCreateShader(GL_VERTEX_SHADER), fs0 = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(vs0, 1, &kVS0, nullptr); glCompileShader(vs0); glShaderSource(fs0, 1, &kFS0, nullptr); glCompileShader(fs0);
          s_prog0 = glCreateProgram(); glAttachShader(s_prog0, vs0); glAttachShader(s_prog0, fs0); glLinkProgram(s_prog0); glDeleteShader(vs0); glDeleteShader(fs0); GLint ok0 = 0; glGetProgramiv(s_prog0, GL_LINK_STATUS, &ok0);
          if (!ok0) { LOG("MPVR_FLASH_DEV973: plain shader failed, the flash program stays"); glDeleteProgram(s_prog0); s_prog0 = 0; } else { u0_vp = glGetUniformLocation(s_prog0, "uVP"); u0_tex = glGetUniformLocation(s_prog0, "uTex"); u0_flick = glGetUniformLocation(s_prog0, "uFlick"); u0_blend = glGetUniformLocation(s_prog0, "uBlend"); u0_gain = glGetUniformLocation(s_prog0, "uGain"); } }
    }
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);   // the game may leave a pixel buffer bound
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); glPixelStorei(GL_UNPACK_SKIP_ROWS, 0); glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    while (glGetError() != GL_NO_ERROR) {}
    for (uint32_t t = 0; t < nt; t++) {
        uint32_t kind, w, h, levels;
        if (!u32(kind) || !u32(w) || !u32(h) || !u32(levels) || w > 4096 || h > 4096 || levels > 14) return false;
        GLuint id; glGenTextures(1, &id); glBindTexture(GL_TEXTURE_2D, id); s_tex.push_back(id);
        for (uint32_t l = 0; l < levels; l++) {
            uint32_t bytes; if (!u32(bytes) || (uint32_t)(end - p) < bytes) return false;
            const int lw = std::max(1, (int)(w >> l)), lh = std::max(1, (int)(h >> l));
            if (kind == 0) glCompressedTexImage2D(GL_TEXTURE_2D, l, GL_COMPRESSED_RGB8_ETC2, lw, lh, 0, bytes, p);   // ETC1 data is valid ETC2
            else glTexImage2D(GL_TEXTURE_2D, l, GL_RGBA8, lw, lh, 0, GL_RGBA, GL_UNSIGNED_BYTE, p);
            p += bytes;
        }
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)levels - 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameterf(GL_TEXTURE_2D, 0x84FE /* MAX_ANISOTROPY */, 4.f);
    }
    while (glGetError() != GL_NO_ERROR) {}   // (anisotropy is an extension: an error there is harmless)
    for (uint32_t i = 0; i < np; i++) {
        Chunk c; int32_t tex; uint32_t blend, nv, ni;
        if (end - p < 40) return false;
        memcpy(&tex, p, 4); memcpy(&blend, p + 4, 4); memcpy(c.bb, p + 8, 24); memcpy(&nv, p + 32, 4); memcpy(&ni, p + 36, 4); p += 40;
        const bool hasCol = (blend & 2u) != 0; const size_t need = (size_t)nv * 20 + (size_t)ni * 4 + (hasCol ? (size_t)nv * 4 : 0);   /* DEV1008: vertex light */
        if ((size_t)(end - p) < need || tex >= (int32_t)nt) return false;
        c.tex = tex; c.blend = (blend & 1u) != 0; c.count = (int)ni;
        glGenVertexArrays(1, &c.vao); glBindVertexArray(c.vao);
        glGenBuffers(2, c.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, c.vbo[0]); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)nv * 12, p, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, (void*)0);
        glBindBuffer(GL_ARRAY_BUFFER, c.vbo[1]); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)nv * 8, p + (size_t)nv * 12, GL_STATIC_DRAW);
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8, (void*)0);
        if (hasCol) { glGenBuffers(1, &c.vbo[2]); glBindBuffer(GL_ARRAY_BUFFER, c.vbo[2]); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)nv * 4, p + (size_t)nv * 20 + (size_t)ni * 4, GL_STATIC_DRAW); glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, 4, (void*)0); }
        const uint8_t* ixp = p + (size_t)nv * 20; uint32_t nik = ni; std::vector<uint32_t> keep1376;   /* MPVR_TABLE_DEV1376: the house's coffee table (+ the things on it) left out */
        if (s_env <= 1 && v2) { static const float b0[3] = {-0.98f, -1.695f, -2.67f}, b1[3] = {0.50f, -1.00f, -0.66f}; const float* P = (const float*)p; std::vector<uint32_t> ix(ni); memcpy(ix.data(), ixp, (size_t)ni * 4); keep1376.reserve(ni);
            for (uint32_t t = 0; t + 2 < ni; t += 3) { bool in = true; for (int k = 0; k < 3 && in; k++) { const uint32_t v = ix[t + k]; if (v >= nv) { in = false; break; } for (int a = 0; a < 3; a++) { const float x = P[(size_t)v * 3 + a]; if (x < b0[a] || x > b1[a]) { in = false; break; } } } if (!in && fire_gone1425(P, nv, &ix[t])) { in = true; s_fireGone1425++; if (s_fireCh1425.empty() || s_fireCh1425.back() != i) s_fireCh1425.push_back(i); }   /* MPVR_FIRE_DEV1425 */
                if (!in && case_gone1595(P, nv, &ix[t])) { in = true; s_case1595++; }
                if (!in) { keep1376.push_back(ix[t]); keep1376.push_back(ix[t + 1]); keep1376.push_back(ix[t + 2]); } }
            if (keep1376.size() < ni) { static int s_gone1376; s_gone1376 += (int)((ni - keep1376.size()) / 3); nik = (uint32_t)keep1376.size(); ixp = (const uint8_t*)keep1376.data(); c.count = (int)nik; LOG("MPVR_TABLE_DEV1376: the house's coffee table out of chunk %u: %u triangles (%d in all)", i, (ni - nik) / 3, s_gone1376); } }
        { static int s_fl1425 = -1; if (s_fireGone1425 != s_fl1425 && !s_fireCh1425.empty() && s_fireCh1425.back() == i) { s_fl1425 = s_fireGone1425; LOG("MPVR_FIRE_DEV1425: the old fire picture and logs out of the house: %d triangles so far (chunk %u)", s_fireGone1425, i); } }
        glGenBuffers(1, &c.ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, c.ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)nik * 4, ixp, GL_STATIC_DRAW);
        glBindVertexArray(0);
        if (v2) surf_add(p, nv, ixp, nik);   // DEV376   /* MPVR_TABLE_DEV1376: without the coffee table */
        p += need; s_tris += ni / 3;
        s_chunks.push_back(c);
    }
    s_layers.clear();
    if (v2 && end - p >= 12 && !memcmp(p, "MPVRLAY1", 8)) {   // DEV245: the further floor layers
        uint32_t nl; memcpy(&nl, p + 8, 4); p += 12; const size_t cells = (size_t)s_gnx * s_gnz;
        for (uint32_t l = 0; l < nl && l < 8 && (size_t)(end - p) >= cells * 2; l++) { std::vector<int16_t> g(cells); memcpy(g.data(), p, cells * 2); p += cells * 2; s_layers.push_back(std::move(g)); }
    }
    LOG("MPVR_WARDROBE_PLACE_DEV1595: the bookcase out of the house: %d triangles so far", s_case1595);
    { size_t n = 0; for (int16_t v : s_surf) n += v != -32768; LOG("MPVR_HOUSE_SURFACES_DEV376: %zu surface heights on %ux%u cells of %.2f m", n, s_gnx, s_gnz, s_gcell); }
    cam_diag("ENV %d ready: %u textures, %u chunks, %zu triangles, walk grid %ux%u, gl error %x", s_env, nt, np, s_tris, s_gnx, s_gnz, glGetError());
    return true;
}

// 1 = drawn this frame, 0 = still loading (black meanwhile), -1 = no file (the caller shows the night city)
static std::string s_pvsPath1418; static std::vector<uint8_t> s_pvs1418; static uint32_t s_pvsN1418[4]; static float s_pvsO1418[4]; static size_t s_pvsNB1418;   /* MPVR_HOUSE_PVS_DEV1418 */
static std::vector<size_t> s_pvsOff1418;
struct Lod1418 { int n = 0; float from[2] = {0.f, 0.f}; GLuint vao[2] = {0, 0}, vb[2][2] = {{0, 0}, {0, 0}}, ib[2] = {0, 0}; int cnt[2] = {0, 0}; };   /* MPVR_HOUSE_LOD_DEV1418 */
static std::vector<Lod1418> s_lod1418; static std::string s_lodPath1418;
static void lod_free1418() { for (auto& L : s_lod1418) for (int k = 0; k < L.n; k++) { glDeleteVertexArrays(1, &L.vao[k]); glDeleteBuffers(2, L.vb[k]); glDeleteBuffers(1, &L.ib[k]); } s_lod1418.clear(); }
static void lod_load1418() { lod_free1418(); if (s_lodPath1418.empty()) return; FILE* f = fopen(s_lodPath1418.c_str(), "rb"); if (!f) { LOG("MPVR_HOUSE_LOD_DEV1418: %s missing: the house without distance levels", s_lodPath1418.c_str()); return; }
    std::vector<uint8_t> d; fseek(f, 0, SEEK_END); d.resize((size_t)ftell(f)); fseek(f, 0, SEEK_SET); const bool rd = fread(d.data(), 1, d.size(), f) == d.size(); fclose(f); uint32_t nc = 0; if (d.size() >= 12) memcpy(&nc, &d[8], 4);
    if (!rd || d.size() < 12 || memcmp(d.data(), "MPVRLOD1", 8) || nc != s_chunks.size()) { LOG("MPVR_HOUSE_LOD_DEV1418: %s bad or for another house (%u chunks, the house %zu)", s_lodPath1418.c_str(), nc, s_chunks.size()); return; }
    std::vector<Lod1418> L(nc); size_t q = 12; long long t0 = 0, t1 = 0, t2 = 0; int skipped = 0, withL = 0; GLint pVao = 0, pArr = 0; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pVao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &pArr);
    for (uint32_t c = 0; c < nc; c++) { if (q + 4 > d.size()) { LOG("MPVR_HOUSE_LOD_DEV1418: short"); return; } uint32_t n; memcpy(&n, &d[q], 4); q += 4; if (n > 2) { LOG("MPVR_HOUSE_LOD_DEV1418: bad level count"); return; }
        const Chunk& ch = s_chunks[c]; const bool tbl = ch.bb[0] < 0.50f && ch.bb[3] > -0.98f && ch.bb[1] < -1.00f && ch.bb[4] > -1.695f && ch.bb[2] < -0.66f && ch.bb[5] > -2.67f || std::find(s_fireCh1425.begin(), s_fireCh1425.end(), (uint32_t)c) != s_fireCh1425.end();   /* MPVR_FIRE_DEV1425: no levels with the old fire */   /* MPVR_TABLE_DEV1376: its triangles are cut out of the chunk: no levels with them */
        t0 += ch.count / 3; long long last = ch.count / 3;
        for (uint32_t k = 0; k < n; k++) { if (q + 12 > d.size()) return; float fr; uint32_t nv, ni; memcpy(&fr, &d[q], 4); memcpy(&nv, &d[q + 4], 4); memcpy(&ni, &d[q + 8], 4); q += 12; const size_t need = (size_t)nv * 20 + (size_t)ni * 4; if (q + need > d.size()) { LOG("MPVR_HOUSE_LOD_DEV1418: short level"); return; }
            if (!tbl && !ch.blend) { uint32_t n5 = ni; if (s_env <= 1) { std::vector<float> P5((size_t)nv * 3); memcpy(P5.data(), &d[q], (size_t)nv * 12); std::vector<uint32_t> i5(ni); memcpy(i5.data(), &d[q + (size_t)nv * 20], (size_t)ni * 4); n5 = 0; for (uint32_t t = 0; t + 2 < ni; t += 3) if (!case_gone1595(P5.data(), nv, &i5[t])) { i5[n5] = i5[t]; i5[n5 + 1] = i5[t + 1]; i5[n5 + 2] = i5[t + 2]; n5 += 3; } if (n5 < ni) memcpy(&d[q + (size_t)nv * 20], i5.data(), (size_t)n5 * 4); }   /* DEV1595 */
                Lod1418& l = L[c]; const int j = l.n++; l.from[j] = fr; l.cnt[j] = (int)n5; glGenVertexArrays(1, &l.vao[j]); glBindVertexArray(l.vao[j]); glGenBuffers(2, l.vb[j]);
                glBindBuffer(GL_ARRAY_BUFFER, l.vb[j][0]); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)nv * 12, &d[q], GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, (void*)0);
                glBindBuffer(GL_ARRAY_BUFFER, l.vb[j][1]); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)nv * 8, &d[q + (size_t)nv * 12], GL_STATIC_DRAW); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8, (void*)0);
                glGenBuffers(1, &l.ib[j]); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, l.ib[j]); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)ni * 4, &d[q + (size_t)nv * 20], GL_STATIC_DRAW); last = ni / 3; if (j == 0) t1 += ni / 3; }
            else if (tbl && k == 0) skipped++;
            q += need; }
        if (!L[c].n) t1 += ch.count / 3; else withL++; t2 += last; }
    glBindVertexArray((GLuint)pVao); glBindBuffer(GL_ARRAY_BUFFER, (GLuint)pArr); s_lod1418.swap(L);
    LOG("MPVR_HOUSE_LOD_DEV1418: distance levels loaded: %d of %u chunks (%d by the old coffee table left full); %lldk triangles -> level 1 (from 6.8 m, 1 px) %lldk -> level 2 (from 20.4 m) %lldk", withL, nc, skipped, t0 / 1000, t1 / 1000, t2 / 1000); }
static void pvs_load1418() { s_pvs1418.clear(); s_pvsOff1418.clear(); if (s_pvsPath1418.empty()) return; FILE* f = fopen(s_pvsPath1418.c_str(), "rb"); if (!f) { LOG("MPVR_HOUSE_PVS_DEV1418: %s missing: the house without the visible set", s_pvsPath1418.c_str()); return; }
    std::vector<uint8_t> d; fseek(f, 0, SEEK_END); d.resize((size_t)ftell(f)); fseek(f, 0, SEEK_SET); const bool rd = fread(d.data(), 1, d.size(), f) == d.size(); fclose(f);
    uint32_t h[5]; if (!rd || d.size() < 44 || memcmp(d.data(), "MPVRPVS1", 8)) { LOG("MPVR_HOUSE_PVS_DEV1418: %s bad", s_pvsPath1418.c_str()); return; } memcpy(h, &d[8], 20); memcpy(s_pvsO1418, &d[28], 16);
    if (h[0] != s_chunks.size() || h[2] > 200 || h[3] > 50 || h[4] > 200) { LOG("MPVR_HOUSE_PVS_DEV1418: %s is for %u chunks, the house has %zu: not used", s_pvsPath1418.c_str(), h[0], s_chunks.size()); return; }
    s_pvsNB1418 = (h[0] + 7) / 8; const size_t nc = (size_t)h[2] * h[3] * h[4]; s_pvsOff1418.assign(nc, 0); size_t q = 44;
    for (size_t i = 0; i < nc; i++) { if (q >= d.size()) { LOG("MPVR_HOUSE_PVS_DEV1418: %s short", s_pvsPath1418.c_str()); s_pvsOff1418.clear(); return; } const uint8_t fl = d[q++]; if (fl) { if (q + s_pvsNB1418 > d.size()) { s_pvsOff1418.clear(); return; } s_pvsOff1418[i] = q; q += s_pvsNB1418; } }
    s_pvs1418.swap(d); for (int k = 0; k < 4; k++) s_pvsN1418[k] = h[k + 1];
    LOG("MPVR_HOUSE_PVS_DEV1418: the visible set loaded: %u chunks, cells %u x %u x %u of 1 m from %.1f %.1f %.1f (%s)", h[0], h[2], h[3], h[4], s_pvsO1418[0], s_pvsO1418[1], s_pvsO1418[2], s_pvsPath1418.c_str()); }
static bool eye_of1418(const float* vp, float* eye) {   /* the eye from the view-projection: clip x, y, w are 0 there */
    const float a[3][4] = {{vp[0], vp[4], vp[8], -vp[12]}, {vp[1], vp[5], vp[9], -vp[13]}, {vp[3], vp[7], vp[11], -vp[15]}};
    const float det = a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0]) + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]); if (fabsf(det) < 1e-12f) return false;
    for (int k = 0; k < 3; k++) { float m[3][3]; for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) m[r][c] = c == k ? a[r][3] : a[r][c];
        eye[k] = (m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0])) / det; }
    return true; }
static const uint8_t* pvs_bits1418(const float* eye) { if (s_pvsOff1418.empty() || s_env != 0) return nullptr;
    const int cx = (int)floorf(eye[0] - s_pvsO1418[0]), cy = (int)floorf(eye[1] - s_pvsO1418[1]), cz = (int)floorf(eye[2] - s_pvsO1418[2]);
    if (cx < 0 || cy < 0 || cz < 0 || cx >= (int)s_pvsN1418[1] || cy >= (int)s_pvsN1418[2] || cz >= (int)s_pvsN1418[3]) return nullptr;
    const size_t o = s_pvsOff1418[((size_t)cy * s_pvsN1418[3] + cz) * s_pvsN1418[1] + cx]; return o ? &s_pvs1418[o] : nullptr; }
static int prepare(const char* root, int env) {
    s_root1425 = root ? root : "";   /* MPVR_FIRE_DEV1425 */
    static int s_q = -1; const int q = std::max(0, std::min(3, (int)(::g_houseTex + 0.5f)));
    if (env != s_env || (env == 0 && q != s_q)) {   // another environment (or DEV391: another texture quality of the house): free this one, read the other
        unload();
        s_env = env; s_state = 0; s_q = q;
        std::string f = file_of(env);
        if (env == 0 && q != 1) { const std::string alt = q == 0 ? "mpvr_menu_house_low.bin" : q == 3 ? "mpvr_menu_house_ultra.bin" : "mpvr_menu_house_high.bin"; struct stat st; if (stat((std::string(root) + "/" + alt).c_str(), &st) == 0) f = alt; }
        if (env == 0 && q == 0 && ::settings_q2perf1397()) { struct stat st; const char* q2 = "mpvr_menu_house_q2.bin"; const bool has = stat((std::string(root) + "/" + q2).c_str(), &st) == 0; if (has) f = q2;   /* MPVR_Q2_HOUSE_DEV1413 */
            LOG("MPVR_Q2_HOUSE_DEV1413: Quest 2 performance mode: the house %s (%s)", has ? "LIGHT: 764k triangles in 720 chunks of 2.5 m (was 1000k in 85)" : "light file MISSING: the LOW house", f.c_str()); }
        if (env == 0 && q == 1 && !::settings_q2perf1397()) { struct stat st; const char* q3 = "mpvr_menu_house_q3.bin"; const bool has = stat((std::string(root) + "/" + q3).c_str(), &st) == 0; if (has) f = q3;   /* MPVR_Q3_HOUSE_DEV1419 */
            LOG("MPVR_Q3_HOUSE_DEV1419: Quest 3 (MEDIUM house): %s (%s)", has ? "the same house in 720 chunks of 2.5 m (998k triangles, not simplified) with its PVS and distance levels" : "the cell file MISSING: the old house of 85 chunks", f.c_str()); }
        { s_pvsPath1418.clear(); s_lodPath1418.clear(); if (f == "mpvr_menu_house_q2.bin" || f == "mpvr_menu_house_q3.bin" || f == "mpvr_menu_house_ultra.bin" || f == "mpvr_menu_house_high.bin" || f == "mpvr_menu_house_low.bin") { const std::string b = std::string(root) + "/" + (f == "mpvr_menu_house_q2.bin" ? std::string("mpvr_menu_house_q2") : std::string("mpvr_menu_house_q3")); s_pvsPath1418 = b + ".pvs"; s_lodPath1418 = b + ".lod"; } }   /* MPVR_Q3_HOUSE_TEX_DEV1491: LOW / HIGH / ULTRA are the same 720 cell house (other textures): the q3 visible set and distance levels (checked by the chunk count) */ LOG("MPVR_Q3_HOUSE_TEX_DEV1491: house %s: visible set %s", f.c_str(), s_pvsPath1418.empty() ? "none" : s_pvsPath1418.c_str());   /* MPVR_HOUSE_PVS_DEV1418 MPVR_Q3_HOUSE_DEV1419: the files of the loaded house */
        start_read(std::string(root) + "/" + f);
        cam_diag("ENV %d: reading %s (house textures %d)", env, f.c_str(), q);
    }
    if (s_state != 0) return s_state;
    const int r = s_read.load();
    if (r == 1) return 0;
    if (r < 0) { s_state = -1; cam_diag("ENV %d: %s/%s missing or bad", env, root, file_of(env)); return -1; }
    std::shared_ptr<std::vector<uint8_t>> f;
    { std::lock_guard<std::mutex> g(s_mx); f.swap(s_file); s_read.store(0); }
    if (!f) return 0;
    const double t0 = now_s();
    const bool ok = upload(*f);
    if (!ok) { const int keep = s_env; unload(); s_env = keep; s_state = -1; } else { s_state = 1; pvs_load1418(); lod_load1418(); }   /* MPVR_HOUSE_PVS_DEV1418 */
    cam_diag("ENV %d upload %s in %.0f ms", env, ok ? "ok" : "FAILED", (now_s() - t0) * 1000.0);
    return s_state;
}

// floor height (scene metres) at x, z; false = not walkable (or no walk grid). *y on entry: the level the user is on: a cell with more than one floor answers with the nearest one
static bool floor_at(float x, float z, float* y) {
    if (s_state != 1 || s_grid.empty()) return false;
    const int ix = (int)floorf((x - s_gx0) / s_gcell), iz = (int)floorf((z - s_gz0) / s_gcell);
    if (ix < 0 || iz < 0 || ix >= (int)s_gnx || iz >= (int)s_gnz) return false;
    const size_t c = (size_t)iz * s_gnx + ix; const float ref = *y; float best = 0.f; bool have = false;
    auto consider = [&](int16_t v) { if (v == -32768) return; const float f = v * 0.01f; if (!have || (std::isfinite(ref) ? fabsf(f - ref) < fabsf(best - ref) : f < best)) { best = f; have = true; } };
    consider(s_grid[c]); for (const auto& l : s_layers) consider(l[c]);
    if (!have) return false;
    *y = best;
    return true;
}


/* ===== DEV952: the shadow map of the lightning flash: the opaque house seen from an orthographic light outside (through the windows), once per flash ===== */
static GLuint s_shFbo, s_shTex, s_shProg; static GLint u_shLvp; static bool s_shFail; static float s_lvp[16], s_ld[3];
static const char* kDVS = R"(#version 300 es
layout(location=0) in vec3 aPos; uniform mat4 uLVP; void main(){ gl_Position=uLVP*vec4(aPos,1.0); })";
static const char* kDFS = R"(#version 300 es
precision mediump float; out vec4 o; void main(){ o=vec4(0.0); })";
static void shadow_pass(bool warm = false) {
    if (!warm) ::g_menuFlashNew = false;
    if (s_shFail) return;
    if (!s_shProg) {
        GLuint vs = glCreateShader(GL_VERTEX_SHADER), fs = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(vs, 1, &kDVS, nullptr); glCompileShader(vs); glShaderSource(fs, 1, &kDFS, nullptr); glCompileShader(fs);
        s_shProg = glCreateProgram(); glAttachShader(s_shProg, vs); glAttachShader(s_shProg, fs); glLinkProgram(s_shProg); glDeleteShader(vs); glDeleteShader(fs);
        GLint linked = 0; glGetProgramiv(s_shProg, GL_LINK_STATUS, &linked);
        if (!linked) { LOG("MPVR_FLASH_DEV952: shadow shader failed"); glDeleteProgram(s_shProg); s_shProg = 0; s_shFail = true; return; }
        u_shLvp = glGetUniformLocation(s_shProg, "uLVP");
    }
    GLint prevTex = 0, prevAct = 0; glGetIntegerv(GL_ACTIVE_TEXTURE, &prevAct);
    if (!s_shFbo) {
        glActiveTexture(GL_TEXTURE3); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
        glGenTextures(1, &s_shTex); glBindTexture(GL_TEXTURE_2D, s_shTex); glTexStorage2D(GL_TEXTURE_2D, 1, GL_DEPTH_COMPONENT24, 2048, 2048);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glBindTexture(GL_TEXTURE_2D, (GLuint)prevTex); glActiveTexture((GLenum)prevAct);
    }
    GLint fbo = 0, vp[4]; glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fbo); glGetIntegerv(GL_VIEWPORT, vp);
    if (!s_shFbo) {
        glGenFramebuffers(1, &s_shFbo); glBindFramebuffer(GL_FRAMEBUFFER, s_shFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, s_shTex, 0);
        const GLenum none = GL_NONE; glDrawBuffers(1, &none); glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { LOG("MPVR_FLASH_DEV952: shadow fbo incomplete"); glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fbo); glDeleteFramebuffers(1, &s_shFbo); s_shFbo = 0; s_shFail = true; return; }
    }
    /* the light: travels along d, looks at the head, 14 m behind it; an orthographic box 14 x 14 m */
    float d[3] = {::g_menuFlashDir[0], ::g_menuFlashDir[1], ::g_menuFlashDir[2]}; { const float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); for (int i = 0; i < 3; i++) d[i] /= l; }
    memcpy(s_ld, d, 12);
    const float ey[3] = {::g_menuFlashAim[0] - d[0] * 14.f, ::g_menuFlashAim[1] - d[1] * 14.f, ::g_menuFlashAim[2] - d[2] * 14.f};
    float r[3] = {d[1] * 0.f - d[2] * 1.f, d[2] * 0.f - d[0] * 0.f, d[0] * 1.f - d[1] * 0.f}; { const float l = sqrtf(r[0] * r[0] + r[2] * r[2]); r[0] /= l; r[1] = 0.f; r[2] /= l; }
    const float u[3] = {r[1] * d[2] - r[2] * d[1], r[2] * d[0] - r[0] * d[2], r[0] * d[1] - r[1] * d[0]};
    float V[16] = {r[0], u[0], -d[0], 0.f, r[1], u[1], -d[1], 0.f, r[2], u[2], -d[2], 0.f,
                   -(r[0] * ey[0] + r[1] * ey[1] + r[2] * ey[2]), -(u[0] * ey[0] + u[1] * ey[1] + u[2] * ey[2]), d[0] * ey[0] + d[1] * ey[1] + d[2] * ey[2], 1.f};
    const float px = 1.f / 10.f, pz = -2.f / (30.f - 0.5f), pt = -(30.f + 0.5f) / (30.f - 0.5f);
    for (int j = 0; j < 4; j++) { s_lvp[j * 4] = px * V[j * 4]; s_lvp[j * 4 + 1] = px * V[j * 4 + 1]; s_lvp[j * 4 + 2] = pz * V[j * 4 + 2] + (j == 3 ? pt : 0.f); s_lvp[j * 4 + 3] = V[j * 4 + 3]; }
    const GLboolean cull = glIsEnabled(GL_CULL_FACE), scis = glIsEnabled(GL_SCISSOR_TEST), dt = glIsEnabled(GL_DEPTH_TEST), bl = glIsEnabled(GL_BLEND);
    GLint dfn = GL_LESS, prog = 0; GLboolean dm = GL_TRUE; glGetIntegerv(GL_DEPTH_FUNC, &dfn); glGetBooleanv(GL_DEPTH_WRITEMASK, &dm); glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    glBindFramebuffer(GL_FRAMEBUFFER, s_shFbo); glViewport(0, 0, 2048, 2048);
    glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(GL_TRUE);
    glClear(GL_DEPTH_BUFFER_BIT);
    int nc = 0; glUseProgram(s_shProg); glUniformMatrix4fv(u_shLvp, 1, GL_FALSE, s_lvp);
    for (const Chunk& c : s_chunks) { if (c.blend || c.tex < 0) continue; nc++; glBindVertexArray(c.vao); glDrawElements(GL_TRIANGLES, c.count, GL_UNSIGNED_INT, nullptr); }   /* the glass lets the light in */
    if (!warm) LOG("MPVR_FLASH_DEV954: shadow pass chunks=%d of %d err=%x (MPVR_FLASH_PCF_DEV1370: the house reads it with one hardware PCF tap)", nc, (int)s_chunks.size(), (unsigned)glGetError());
    glBindVertexArray(0); glUseProgram((GLuint)prog);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fbo); glViewport(vp[0], vp[1], vp[2], vp[3]);
    if (cull) glEnable(GL_CULL_FACE); if (scis) glEnable(GL_SCISSOR_TEST); if (!dt) glDisable(GL_DEPTH_TEST); if (bl) glEnable(GL_BLEND); glDepthFunc((GLenum)dfn); glDepthMask(dm);
}

static int s_bolt1006; static bool s_blendLater; static float s_vpLater[16]; static double s_timeLater;   // DEV792
static float s_z1024[3];   /* DEV1024: the game camera far, its depth A and B: 0 off */
#include "fire1425.h"   /* MPVR_FIRE_DEV1425 */
static void draw(const float* vp, double time, int only = -1) {
    if (only < 0) { memcpy(s_vpLater, vp, 64); s_timeLater = time; }
    // frustum planes of this eye (scene space) for the chunk boxes
    float pl[6][4];
    for (int i = 0; i < 3; i++)
        for (int s = 0; s < 2; s++) {
            float* q = pl[i * 2 + s]; const float sg = s ? -1.f : 1.f;
            for (int k = 0; k < 4; k++) q[k] = vp[k * 4 + 3] + sg * vp[k * 4 + i];
        }
    { static float lf; if (lf <= 0.001f && ::g_menuFlash > 0.001f) s_bolt1006 = (s_bolt1006 + 1) % 4; lf = ::g_menuFlash; }   /* DEV1006 */
    const bool house = s_env == 0;
    const float fl = house ? 1.f + 0.035f * sinf((float)time * 7.3f) * sinf((float)time * 3.1f + 1.f) + 0.02f * sinf((float)time * 17.f) - 0.75f * ::g_menuFlash : 1.f + 2.2f * ::g_menuFlash;   // DEV951: the lightning flash
    { static int warmN = 0; if (house && warmN < 3 && ++warmN == 3) shadow_pass(true); }   /* DEV954: the shadow resources in the third frame */
    if (house && ::g_menuFlashNew) shadow_pass();
    const bool fk = house && ::g_menuFlash > 0.002f; GLint prev3 = 0;
    lamp_prog1194(house && ::lamp_k1193() > 0.f);   /* MPVR_HOUSE_LAMP_FAST_1194 */
    const bool pl973 = !fk && s_prog0 != 0; const GLuint pr973 = pl973 ? s_prog0 : s_prog; const GLint lb973 = pl973 ? u0_blend : u_blend;   /* DEV973 */
    glUseProgram(pr973); glUniform3fv(glGetUniformLocation(pr973, "uZ"), 1, s_z1024); glUniform2f(glGetUniformLocation(pr973, "uDk1193"), house ? ::lamp_k1193() : 0.f, ::lamp_fl1193());   /* MPVR_HOUSE_LAMP_1193 */ glUniformMatrix4fv(pl973 ? u0_vp : u_vp, 1, GL_FALSE, vp); glUniform1i(pl973 ? u0_tex : u_tex, 0); glUniform1f(pl973 ? u0_flick : u_flick, fl); glUniform1f(pl973 ? u0_gain : u_gain, house ? 1.6f : 1.f);
    if (!pl973) { glUniform1i(u_sh, 3); glUniform1f(u_fk, fk ? ::g_menuFlash : 0.f); }
    if (fk) { glUniformMatrix4fv(u_lvp, 1, GL_FALSE, s_lvp); glUniform3fv(u_ld, 1, s_ld); glActiveTexture(GL_TEXTURE3); glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev3); glBindTexture(GL_TEXTURE_2D, s_shTex); glBindSampler(3, 0); }
    glVertexAttrib4f(2, 1.f, 1.f, 1.f, 1.f);   /* DEV1008: no colour array: as before */
    glActiveTexture(GL_TEXTURE0); glBindSampler(0, 0);
    for (int pass = 0; pass < 2; pass++) {
        if (only >= 0 ? pass != only : pass == 1 && s_blendLater) continue;   // DEV792
        if (pass == 1) { glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); }
        else { glDisable(GL_BLEND); glDepthMask(GL_TRUE); }
        { static GLint uPl = -1; static GLuint plProg; if (plProg != pr973) { plProg = pr973; uPl = glGetUniformLocation(pr973, "uPlantOff"); } const float f = pass == 1 ? 0.01f : 0.f; glUniform3f(uPl, g_homePlant[0] * f, g_homePlant[1] * f, g_homePlant[2] * f); }   // DEV792: the plant is in the blend pass only
        glUniform1i(lb973, pass);
        static std::vector<std::pair<float, int>> s_ord1414; s_ord1414.clear();   /* MPVR_HOUSE_F2B_DEV1414: nearest first */
        for (int ci = 0; ci < (int)s_chunks.size(); ci++) { const Chunk& c = s_chunks[ci]; const float cx = (c.bb[0] + c.bb[3]) * 0.5f, cy = (c.bb[1] + c.bb[4]) * 0.5f, cz = (c.bb[2] + c.bb[5]) * 0.5f;
            s_ord1414.push_back({pass == 0 ? vp[3] * cx + vp[7] * cy + vp[11] * cz + vp[15] : (float)ci, ci}); }
        if (pass == 0) std::sort(s_ord1414.begin(), s_ord1414.end());
        static int s_nC1414, s_nT1414, s_nP1414; static double s_t1414;
        float eye1418[3] = {0.f, 0.f, 0.f}; const bool eyeOk1418 = s_env == 0 && eye_of1418(vp, eye1418); const uint8_t* pvs1418 = eyeOk1418 ? pvs_bits1418(eye1418) : nullptr; static long long s_pvC1418, s_pvT1418, s_pvP1418, s_pvNo1418, s_ldT1418[3];   /* MPVR_HOUSE_PVS_DEV1418 */
        if (pass == 0) { if (pvs1418) s_pvP1418++; else s_pvNo1418++; }
        for (const auto& oc1414 : s_ord1414) { const Chunk& c = s_chunks[oc1414.second];
            if (c.blend != (pass == 1)) continue;
            if (s_env == 3) { const int bi = (int)(&c - s_chunks.data()) - ((int)s_chunks.size() - 4); if (bi >= 0 && (bi != s_bolt1006 || ::g_menuFlash < 0.12f)) continue; }   /* DEV1006: the bolts: one at a flash */
            bool out = false;
            for (int k = 0; k < (s_z1024[0] > 0.f ? 5 : 6) && !out; k++) {
                const float* q = pl[k];
                const float px = q[0] > 0 ? c.bb[3] : c.bb[0], py = q[1] > 0 ? c.bb[4] : c.bb[1], pz = q[2] > 0 ? c.bb[5] : c.bb[2];
                out = q[0] * px + q[1] * py + q[2] * pz + q[3] < 0.f;
            }
            if (out) continue;
            if (pvs1418 && !(pvs1418[oc1414.second >> 3] & (1u << (oc1414.second & 7)))) { if (pass == 0) { s_pvC1418++; s_pvT1418 += c.count / 3; } continue; }   /* MPVR_HOUSE_PVS_DEV1418: not seen from this cell */
            glUniform1i(lb973, c.tex < 0 ? 2 : pass);   // DEV250: a pane without a texture is clear glass
            glBindTexture(GL_TEXTURE_2D, c.tex >= 0 ? s_tex[c.tex] : 0);
            glBindVertexArray(c.vao);
            { const int ci = oc1414.second; int lv = -1; if (eyeOk1418 && ci < (int)s_lod1418.size() && s_lod1418[ci].n) { float dd = 0.f; for (int a = 0; a < 3; a++) { const float qd = std::max(0.f, std::max(c.bb[a] - eye1418[a], eye1418[a] - c.bb[3 + a])); dd += qd * qd; } dd = sqrtf(dd); if (house && dd > 3.f && ::lamp_k1193() > 0.5f) dd *= 1.5f;   /* MPVR_HOUSE_LAMP_FAST_1194 */ for (int k = 0; k < s_lod1418[ci].n; k++) if (dd >= s_lod1418[ci].from[k]) lv = k; }   /* MPVR_HOUSE_LOD_DEV1418: the nearest point of the chunk's box */
              if (lv >= 0) { glBindVertexArray(s_lod1418[ci].vao[lv]); glDrawElements(GL_TRIANGLES, s_lod1418[ci].cnt[lv], GL_UNSIGNED_INT, nullptr); s_nC1414++; s_nT1414 += s_lod1418[ci].cnt[lv] / 3; if (pass == 0) s_ldT1418[lv + 1] += (c.count - s_lod1418[ci].cnt[lv]) / 3; }
              else { glDrawElements(GL_TRIANGLES, c.count, GL_UNSIGNED_INT, nullptr); s_nC1414++; s_nT1414 += c.count / 3; } }

        }
        if (pass == 0) { s_nP1414++; const double tn = now_s(); if (tn - s_t1414 > 5.0) { s_t1414 = tn; LOG("MPVR_HOUSE_F2B_DEV1414: the house drawn nearest first: %.0f of %d chunks, %.0fk triangles per eye pass", s_nC1414 / (double)s_nP1414, (int)s_chunks.size(), s_nT1414 / 1000.0 / s_nP1414); LOG("MPVR_HOUSE_PVS_DEV1418: eye passes with the visible set %lld, without %lld (%s); left out behind walls %.0f chunks, %.0fk triangles per eye pass; eye %.2f %.2f %.2f", s_pvP1418, s_pvNo1418, s_pvsOff1418.empty() ? "no set loaded" : "outside the cells / not the house", s_pvP1418 ? s_pvC1418 / (double)s_pvP1418 : 0.0, s_pvP1418 ? s_pvT1418 / 1000.0 / s_pvP1418 : 0.0, eye1418[0], eye1418[1], eye1418[2]); LOG("MPVR_HOUSE_LOD_DEV1418: far chunks drawn by their distance levels: %.0fk triangles less per eye pass (level 1 %.0fk, level 2 %.0fk)", s_pvP1418 + s_pvNo1418 ? (s_ldT1418[1] + s_ldT1418[2]) / 1000.0 / (s_pvP1418 + s_pvNo1418) : 0.0, s_pvP1418 + s_pvNo1418 ? s_ldT1418[1] / 1000.0 / (s_pvP1418 + s_pvNo1418) : 0.0, s_pvP1418 + s_pvNo1418 ? s_ldT1418[2] / 1000.0 / (s_pvP1418 + s_pvNo1418) : 0.0); s_ldT1418[1] = s_ldT1418[2] = 0; s_pvC1418 = s_pvT1418 = s_pvP1418 = s_pvNo1418 = 0; s_nC1414 = s_nT1414 = s_nP1414 = 0; } }
    }
    if (house && only < 0 && fire1425::g_glass1156 > 0.5f) { fire1425::s_dark1151 = 1; fire1425::draw(vp, time, s_root1425.c_str()); fire1425::s_dark1151 = 0; }   /* MPVR_FIRE_DARK_MENU_1151: the dark firebox before the menu */
    if (house && only < 0) { { static double l1161; if (now_s() - l1161 > 30.0) { l1161 = now_s(); LOG("MPVR_FIRE_IN_MENU_1161 / MPVR_FIRE_BEFORE_MENU_1159: the fire drawn in the house's first pass (before the menu, late pass %d)", (int)s_blendLater); } } fire1425::s_dark1151 = fire1425::g_glass1156 < 0.5f ? 2 : 0; fire1425::draw(vp, time, s_root1425.c_str()); fire1425::s_dark1151 = 0; }   /* MPVR_FIRE_DEV1425 */
    { static double lg1151; const double tn1151 = now_s(); if (house && only >= 0 && tn1151 - lg1151 > 30.0) { lg1151 = tn1151; LOG("MPVR_FIRE_DARK_MENU_1151 / MPVR_FIREBOX_SOOT_1156 (the firebox sooty in the house shader, no doors): house pass %d: %s", only, only == 0 ? "the dark firebox (before the menu)" : "the fire (after the menu)"); } }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    if (fk) { glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, (GLuint)prev3); glActiveTexture(GL_TEXTURE0); }
    glBindVertexArray(0);
}

}  // namespace cinemenu_house
