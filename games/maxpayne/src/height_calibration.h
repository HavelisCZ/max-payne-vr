#pragma once
namespace height_calibration {
// Finite, bounded, one-metre-per-second transition. No camera jump on toggle.
inline float advance(float current,float target,float dt){
    if(!(target>=0.f))target=0.f;if(target>.35f)target=.35f;
    if(!(dt>=0.f))dt=0.f;if(dt>.05f)dt=.05f;
    float d=target-current;if(d>dt)d=dt;if(d<-dt)d=-dt;
    return current+d;
}
}
