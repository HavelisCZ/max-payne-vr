#pragma once
#include "menu_font_data.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
namespace menu_font {
inline unsigned next(const char*& p){
    unsigned char c=*p++;if(c<128)return c;
    unsigned cp=c&31;int count=1;
    if((c&0xf0)==0xe0){cp=c&15;count=2;}else if((c&0xf8)==0xf0){cp=c&7;count=3;}
    else if((c&0xe0)!=0xc0)return '?';
    while(count--){unsigned char b=*p;if(!b||(b&0xc0)!=0x80)return '?';++p;cp=(cp<<6)|(b&63);}
    return cp;
}
inline int glyph(unsigned cp){
    auto b=std::begin(kMenuCodepoints),e=std::end(kMenuCodepoints);auto it=std::lower_bound(b,e,cp);
    if(it==e||*it!=cp)it=std::lower_bound(b,e,unsigned('?'));return int(it-b);
}
inline bool supports(unsigned cp){auto e=std::end(kMenuCodepoints);auto p=std::lower_bound(std::begin(kMenuCodepoints),e,cp);return p!=e&&*p==cp;}
inline float width(const char* text,float scale){float w=0;for(const char* p=text;*p;)w+=kMenuAdvances[glyph(next(p))]*scale;return w;}
inline const std::vector<unsigned char>& atlas(){
    static const auto data=[](){std::vector<unsigned char> a;a.reserve(kMenuAtlasW*kMenuAtlasH);for(unsigned i=0;i<sizeof(kMenuFontRle);i+=2)a.insert(a.end(),kMenuFontRle[i],kMenuFontRle[i+1]);return a;}();return data;
}
inline void draw(std::vector<uint32_t>& out,int W,int H,int x,int y,float scale,uint32_t color,const char* text){
    const auto& a=atlas();float pen=x;
    for(const char* p=text;*p;){
        int g=glyph(next(p)),gx=(g%16)*32,gy=(g/16)*36;
        for(int dy=0;dy<int(36*scale);++dy)for(int dx=0;dx<int(32*scale);++dx){
            int px=int(pen)+dx,py=y+dy;if(px<0||py<0||px>=W||py>=H)continue;
            int sx=std::min(31,int(dx/scale)),sy=std::min(35,int(dy/scale));
            unsigned alpha=a[(gy+sy)*kMenuAtlasW+gx+sx];if(!alpha)continue;
            uint32_t old=out[py*W+px],value=0xff000000u;
            for(int shift=0;shift<24;shift+=8)value|=(((((old>>shift)&255)*(255-alpha)+((color>>shift)&255)*alpha)/255)<<shift);
            out[py*W+px]=value;
        }
        pen+=kMenuAdvances[g]*scale;
    }
}
}
