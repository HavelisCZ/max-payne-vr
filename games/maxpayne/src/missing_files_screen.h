#pragma once
#include "missing_font.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

// CPU pixels use the host's existing stereo panel. No change to other error screens or the VR menu.
namespace missing_files_screen {
constexpr int W=1536,H=1536;
inline uint32_t color(int r,int g,int b){return 0xff000000u|(b<<16)|(g<<8)|r;}
inline const std::vector<unsigned char>& atlas(){
    static const auto data=[](){std::vector<unsigned char> a;a.reserve(kMissingFontW*kMissingFontH);
        for(size_t i=0;i<sizeof(kMissingRle);i+=2)a.insert(a.end(),kMissingRle[i],kMissingRle[i+1]);return a;}();return data;
}
inline int codepoint(const std::string& s,size_t& i){
    unsigned char c=s[i++];if(c<128)return c;int n=(c&0xe0)==0xc0?1:2,cp=c&((1<<(6-n))-1);
    while(n-- && i<s.size())cp=(cp<<6)|((unsigned char)s[i++]&63);return cp;
}
inline int glyph(int c){auto b=std::begin(kMissingCodepoints),e=std::end(kMissingCodepoints);auto p=std::lower_bound(b,e,c);return p!=e&&*p==c?int(p-b):int(std::lower_bound(b,e,'?')-b);}
inline float width(const std::string& s,float scale){float x=0;for(size_t i=0;i<s.size();)x+=kMissingAdvance[glyph(codepoint(s,i))]*scale;return x;}
inline void rect(std::vector<uint32_t>& p,int x,int y,int w,int h,uint32_t c){
    for(int j=std::max(y,0);j<std::min(y+h,H);++j)for(int i=std::max(x,0);i<std::min(x+w,W);++i)p[j*W+i]=c;
}
inline void text(std::vector<uint32_t>& p,int x,int y,const std::string& s,float scale,uint32_t c){
    const auto& a=atlas();float pen=x;
    for(size_t i=0;i<s.size();){int g=glyph(codepoint(s,i)),gx=(g%16)*72,gy=(g/16)*80;
        for(int yy=0;yy<int(80*scale);++yy)for(int xx=0;xx<int(72*scale);++xx){int px=int(pen)+xx,py=y+yy;if(px<0||px>=W||py<0||py>=H)continue;
            float sx=xx/scale,sy=yy/scale;int ix=int(sx),iy=int(sy);float dx=sx-ix,dy=sy-iy;
            auto at=[&](int u,int v){return a[(gy+std::min(v,79))*kMissingFontW+gx+std::min(u,71)];};
            int alpha=int((1-dy)*((1-dx)*at(ix,iy)+dx*at(ix+1,iy))+dy*((1-dx)*at(ix,iy+1)+dx*at(ix+1,iy+1)));
            if(!alpha)continue;uint32_t old=p[py*W+px],v=0xff000000u;
            for(int shift=0;shift<24;shift+=8)v|=((((old>>shift)&255)*(255-alpha)+((c>>shift)&255)*alpha)/255)<<shift;
            p[py*W+px]=v;
        }pen+=kMissingAdvance[g]*scale;
    }
}
inline int paragraph(std::vector<uint32_t>& p,int y,const std::string& s,float scale,uint32_t c,int lineHeight=49){
    std::string line,word;auto flush=[&](){if(!line.empty()){text(p,92,y,line,scale,c);y+=lineHeight;line.clear();}};
    for(size_t i=0;i<=s.size();++i){char ch=i<s.size()?s[i]:' ';if(ch!=' '&&ch!='\n'){word+=ch;continue;}
        if(!word.empty()){if(width(line.empty()?word:line+" "+word,scale)>1352)flush();if(!line.empty())line+=' ';line+=word;word.clear();}if(ch=='\n')flush();}flush();return y;
}
inline std::vector<uint32_t> render(const std::string& files,const std::string& obb,const std::string& detail){
    auto white=color(235,236,239),muted=color(180,184,193),red=color(204,48,54);
    std::vector<uint32_t> p(W*H,color(10,11,13));rect(p,0,0,W,9,red);rect(p,62,84,5,515,red);
    text(p,92,68,"MP:N / HAVELISKYWALKER EDITION",.55f,muted);
    text(p,92,139,"HERNÍ SOUBORY NENALEZENY",1.05f,white);
    paragraph(p,239,"MP:N vyžaduje vlastní kopii Max Payne Mobile 1.7.",.77f,white);
    paragraph(p,346,"Při prvním nastavení zkopírujte požadované soubory APK a OBB do headsetu. Po dokončení přípravy dat spusťte aplikaci znovu.",.77f,muted);
    rect(p,92,626,1352,2,color(58,59,65));rect(p,62,694,5,458,red);
    text(p,92,683,"GAME FILES NOT FOUND",1.05f,white);
    paragraph(p,789,"MP:N requires your own copy of Max Payne Mobile 1.7.",.77f,white);
    paragraph(p,896,"For the initial setup, copy the required APK and OBB files to your headset. Once game data preparation is complete, restart the application.",.77f,muted);
    rect(p,92,1179,1352,2,color(58,59,65));text(p,92,1205,"CÍLOVÉ ADRESÁŘE / SUPPORTED FOLDERS",.58f,white);
    paragraph(p,1260,files,.59f,muted,38);paragraph(p,1312,obb,.59f,muted,38);
    paragraph(p,1380,detail,.53f,color(225,139,141),35);
    return p;
}
}
