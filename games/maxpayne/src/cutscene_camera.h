// DEV50: scripted camera orientation, with head tracking relative to the scene anchor.
#pragma once
#include <cmath>
#include "quat.h"
namespace cutscene_camera {
// Preserve the saved DEV49 indices: 0 free-look VR, 1 cinema screen. Append 2.
inline bool original(float mode) { return mode >= 1.5f && mode < 2.5f; }
inline bool immersive(float mode) { return mode < .5f || original(mode); }
inline float next_mode(float mode) { return mode < .5f ? 1.f : mode < 1.5f ? 2.f : 0.f; }
inline bool finite_rows(const float rows[9]) {
    for(int i=0;i<9;i++)if(!std::isfinite(rows[i]))return false;
    return true;
}
inline void head_rows(const Quat& head, float rows[9]) {
    // Exactly the handedness conversion used by cine_place_eye: XR right-handed -> game left-handed.
    const float axes[3][3]={{1,0,0},{0,1,0},{0,0,-1}};
    for(int i=0;i<3;i++) {
        qrot(head,axes[i],rows+3*i);
        rows[3*i+2]=-rows[3*i+2];
    }
}
inline void follow_rows(const float film[9],const Quat& anchor,float rows[9]) {
    float h[9];head_rows(anchor,h);
    // base = inverse(anchor head) * current FILM rotation, including yaw, pitch and roll.
    // The existing eye renderer applies the live head rotation afterwards. At the anchored pose
    // the result is exactly the film's rotation; subsequent head motion remains relative to it.
    for(int i=0;i<3;i++)for(int k=0;k<3;k++) {
        rows[i*3+k]=0;
        for(int j=0;j<3;j++)rows[i*3+k]+=h[j*3+i]*film[j*3+k];
    }
}
}
