// Blood Neon: room-anchored main-menu title. One immutable SDF atlas and quad.
#pragma once
#include <GLES3/gl3.h>
#include <cmath>
#include <vector>
#include <zlib.h>
#include "nightmare_title_data.h"

namespace nightmare_title {
static GLuint program, texture, vao, vbo;
static bool failed, active;
static double started, age;
static bool menuAnnounced;
static bool introPlayed;
static GLint vpLocation, ageLocation;
static const char* vertex = R"(#version 300 es
layout(location=0) in vec2 aPos;
layout(location=1) in vec2 aUv;
uniform mat4 uVP;
out vec2 vUv;
void main() {
    vUv=aUv;
    // Scene coordinates measured against the actual Max's house geometry.
    // A floating sign just in front of the chimney, facing the living room.
    vec3 p=vec3(1.15+aPos.x*4.80, 0.45+aPos.y*1.40, -7.90);
    gl_Position=uVP*vec4(p,1.0);
})";
static const char* fragment = R"(#version 300 es
precision highp float;
in vec2 vUv;
uniform sampler2D uSdf;
uniform float uAge;
out vec4 o;
float hash(vec2 p) {return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
void main() {
    float d=(texture(uSdf,vUv).r-0.5)*64.0;
    float age=uAge;
    float sub=smoothstep(0.61,0.66,vUv.y);
    // Controlled ignition sweeps left to right; no camera motion or full-screen flashes.
    float ignition=vUv.x*2.3+0.35+sub*0.85;
    float reveal=smoothstep(ignition,ignition+0.42,age);
    float breathe=0.94+0.06*sin(age*1.15);
    float core=exp(-abs(d)*0.85);
    float halo=exp(-abs(d)*0.19);
    float fill=smoothstep(-0.7,0.9,d);
    float sweep=exp(-pow((vUv.x-fract(max(age-4.0,0.0)/12.0))*35.0,2.0));
    sweep*=smoothstep(4.0,5.0,age)*0.18;
    vec3 color=vec3(1.0,0.025,0.018)*(halo*0.65+fill*mix(0.14,0.40,sub));
    color+=vec3(1.0,0.23,0.16)*core*2.2;
    color+=vec3(1.0,0.34,0.22)*sweep*(core+fill*0.12);
    color*=reveal*breathe;
    // A thin red light stroke between the title and subtitle.
    float rule=exp(-abs(vUv.y-0.651)*750.0);
    rule*=smoothstep(0.08,0.12,vUv.x)*(1.0-smoothstep(0.88,0.92,vUv.x));
    rule*=smoothstep(vUv.x*1.4+1.9,vUv.x*1.4+2.4,age);
    // MPVR_MENU_VISUAL_09559: the stroke is not drawn
    // Sparse embers drift upward within the sign's bounds.
    vec2 cell=vec2(vUv.x*18.0,vUv.y*7.0+age*0.12);
    vec2 id=floor(cell), q=fract(cell);
    float seed=hash(id);
    vec2 dotAt=vec2(0.18+seed*0.64,0.2+hash(id+2.0)*0.6);
    float ember=exp(-length((q-dotAt)*vec2(1.0,0.7))*160.0);
    ember*=step(0.80,seed)*smoothstep(2.0,4.0,age)*0.65;
    color+=vec3(1.0,0.11,0.025)*ember;
    float energy=max(color.r,max(color.g,color.b));
    if(energy<0.002) discard;
    o=vec4(color,0.0); // additive emissive surface; no rectangular background
})";

static bool init() {
    GLuint vs=glCreateShader(GL_VERTEX_SHADER),fs=glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(vs,1,&vertex,nullptr);glCompileShader(vs);
    glShaderSource(fs,1,&fragment,nullptr);glCompileShader(fs);
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);
    GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok){char log[1024]={};glGetProgramInfoLog(program,sizeof log,nullptr,log);LOG("MPVR_NEON_09536: shader failed: %s",log);}
    glDeleteShader(vs);glDeleteShader(fs);
    if(!ok){glDeleteProgram(program);program=0;return false;}
    std::vector<unsigned char> pixels(1536*512);
    uLongf n=pixels.size();
    if(uncompress(pixels.data(),&n,kNightmareTitleSdf,sizeof kNightmareTitleSdf)!=Z_OK||n!=pixels.size()){
        LOG("MPVR_NEON_09536: title atlas decode failed");glDeleteProgram(program);program=0;return false;
    }
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
    glActiveTexture(GL_TEXTURE0);glBindSampler(0,0);
    glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,1536,512,0,GL_RED,GL_UNSIGNED_BYTE,pixels.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    const float quad[]={-.5f,-.5f,0,1, .5f,-.5f,1,1, -.5f,.5f,0,0, .5f,.5f,1,0};
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof quad,quad,GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,4*sizeof(float),(void*)(2*sizeof(float)));
    vpLocation=glGetUniformLocation(program,"uVP");ageLocation=glGetUniformLocation(program,"uAge");
    glUseProgram(program);glUniform1i(glGetUniformLocation(program,"uSdf"),0);
    glBindVertexArray(0);
    LOG("MPVR_NEON_09536: Blood Neon title ready above fireplace (1536x512 SDF)");
    return true;
}
// Gameplay never waits for a cinematic menu introduction, including a saved-game launch.
static void mark_gameplay(){introPlayed=true;}
// Play the introduction only once per process. Later pauses start fully revealed.
static void update(bool visible,double time) {
    if(visible&&!active){
        const bool instant=introPlayed;
        started=time-(instant?5.0:0.0);
        introPlayed=true;menuAnnounced=false;
        if(instant)LOG("MPVR_MENU_09538: instant pause menu; title and choices already visible");
        else LOG("MPVR_NEON_09536: intro started");
    }
    active=visible;
    age=visible?fmax(0.0,time-started):0.0;
    if(visible&&age>=4.8&&!menuAnnounced){menuAnnounced=true;LOG("MPVR_MENU_09537: intro complete; fireplace menu ready");}
}
// Full title ignition completes by 3.92 s; menu fades in only afterwards.
static float menu_alpha() {
    if(!active||failed)return 1.f;
    const float x=(float)fmax(0.0,fmin(1.0,(age-4.0)/0.8));
    return x*x*(3.f-2.f*x);
}
static void draw(const float* vp,double time) {
    if(!active||failed)return;
    if(!program&&!init()){failed=true;return;}
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);glBlendFunc(GL_ONE,GL_ONE);
    glUseProgram(program);glUniformMatrix4fv(vpLocation,1,GL_FALSE,vp);
    glUniform1f(ageLocation,(float)fmod(fmax(0.0,time-started),7200.0));
    glActiveTexture(GL_TEXTURE0);glBindSampler(0,0);glBindTexture(GL_TEXTURE_2D,texture);glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    glBindVertexArray(0);glDisable(GL_BLEND);glDepthMask(GL_TRUE);
}
}
