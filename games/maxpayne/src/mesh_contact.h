#pragma once
namespace mesh_contact {
inline float dot(const float* a,const float* b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline bool segment(const float p[3],const float a[3],const float b[3],float r2){
 float e[3],v[3];for(int k=0;k<3;k++){e[k]=b[k]-a[k];v[k]=p[k]-a[k];}
 float l=dot(e,e),t=l>1.e-16f?dot(v,e)/l:0;t=t<0?0:t>1?1:t;
 float d=0;for(int k=0;k<3;k++){float q=v[k]-t*e[k];d+=q*q;}return d<=r2;
}
inline bool triangle(const float p[3],const float a[3],const float b[3],const float c[3],float radius){
 float r2=radius*radius;
 if(segment(p,a,b,r2)||segment(p,b,c,r2)||segment(p,c,a,r2))return true;
 float u[3],v[3],w[3];for(int k=0;k<3;k++){u[k]=b[k]-a[k];v[k]=c[k]-a[k];w[k]=p[k]-a[k];}
 float uu=dot(u,u),uv=dot(u,v),vv=dot(v,v),wu=dot(w,u),wv=dot(w,v),det=uu*vv-uv*uv;
 if(det<=1.e-16f)return false;
 float x=(wu*vv-wv*uv)/det,y=(wv*uu-wu*uv)/det;
 if(x<0||y<0||x+y>1)return false;
 float d=0;for(int k=0;k<3;k++){float q=w[k]-x*u[k]-y*v[k];d+=q*q;}return d<=r2;
}
}
