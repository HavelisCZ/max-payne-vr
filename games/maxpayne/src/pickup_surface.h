#pragma once
namespace pickup_surface {
inline bool finite(float x){return x==x && x<1.e15f && x>-1.e15f;}
// Row-vector object-to-room matrix, local mesh bounds, and a world-space grip.
// Test the oriented/scaled model box plus a small real-metre contact margin.
inline bool near(const float m[12],const float lo[3],const float hi[3],const float p[3],float margin,float* closest=nullptr){
    for(int i=0;i<12;i++)if(!finite(m[i]))return false;
    for(int i=0;i<3;i++)if(!finite(p[i])||!finite(lo[i])||!finite(hi[i])||hi[i]<lo[i])return false;
    const float cof[3][3]={
        {m[4]*m[8]-m[5]*m[7],m[5]*m[6]-m[3]*m[8],m[3]*m[7]-m[4]*m[6]},
        {m[7]*m[2]-m[8]*m[1],m[8]*m[0]-m[6]*m[2],m[6]*m[1]-m[7]*m[0]},
        {m[1]*m[5]-m[2]*m[4],m[2]*m[3]-m[0]*m[5],m[0]*m[4]-m[1]*m[3]}};
    const float det=m[0]*cof[0][0]+m[1]*cof[0][1]+m[2]*cof[0][2];
    if(!finite(det)||(det<1.e-10f && det>-1.e-10f)||!finite(margin)||margin<0)return false;
    float local[3],q[3]={m[9],m[10],m[11]};
    for(int a=0;a<3;a++){
        local[a]=0;for(int k=0;k<3;k++)local[a]+=(p[k]-m[9+k])*cof[a][k]/det;
        if(local[a]<lo[a])local[a]=lo[a];if(local[a]>hi[a])local[a]=hi[a];
        for(int k=0;k<3;k++)q[k]+=local[a]*m[a*3+k];
    }
    float d2=0;for(int k=0;k<3;k++){float d=p[k]-q[k];d2+=d*d;if(closest)closest[k]=q[k];}
    return finite(d2)&&d2<=margin*margin;
}
}
