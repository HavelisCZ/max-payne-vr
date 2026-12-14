#pragma once
namespace pickup_bounds_dispatch {
using Getter=const float* (*)(void*);
struct Pair {Getter minimum,maximum;};
// Only an exact pair of inspected exports may be called. Unknown overrides fail closed.
inline bool read(void* object,Getter actualMin,Getter actualMax,const Pair* allowed,unsigned count,float lo[3],float hi[3]){
 if(!object||!actualMin||!actualMax)return false;
 for(unsigned i=0;i<count;i++)if(allowed[i].minimum==actualMin&&allowed[i].maximum==actualMax){
  const float* a=allowed[i].minimum(object);if(!a)return false;for(int k=0;k<3;k++)lo[k]=a[k];
  const float* z=allowed[i].maximum(object);if(!z)return false;for(int k=0;k<3;k++)hi[k]=z[k];return true;
 }
 return false;
}
}
