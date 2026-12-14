#include "menu_i18n.h"
#include "menu_catalog.h"
#include <algorithm>
#include <cstring>
#include <string>
namespace menu_i18n {
float requested=0.f;
int language(){return requested>=0.f&&requested<8.f?int(requested+.5f)%8:0;}
const char* text(const char* source){
    if(!source)return "";
    auto end=kMenuAliases+sizeof(kMenuAliases)/sizeof(kMenuAliases[0]);
    auto it=std::lower_bound(kMenuAliases,end,source,[](const MenuAlias& a,const char* b){return strcmp(a.source,b)<0;});
    if(it!=end&&!strcmp(it->source,source)){
        const auto& row=kMenuTranslations[it->index];const char* v=row.values[language()];
        return v&&v[0]?v:row.values[0];
    }
    // Choice lists are built by the protected holster implementation. Translate
    // their display suffix here without changing ownership, names or values.
    const size_t n=strlen(source);const char suffix[]=" (NOT OWNED)";
    if(n>=sizeof(suffix)-1&&!strcmp(source+n-(sizeof(suffix)-1),suffix)){
        const std::string base(source,n-(sizeof(suffix)-1));const std::string name=text(base.c_str());
        static thread_local std::string result;result=name+" ("+text("Not owned")+")";return result.c_str();
    }
    // Unknown strings are original English mission/proper names or a fallback.
    return source;
}
}
