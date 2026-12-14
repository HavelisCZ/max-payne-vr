// DEV49: engine data/actions behind the DEV47 custom panel. Never renders the native menu.
#pragma once
#include <cstdint>
namespace cinemenu_bridge {
enum Action { Select, Back, Left, Right };
struct Row { char label[160]; bool enabled; int native_index; uintptr_t line; };
struct Page { uintptr_t identity; int count; bool root, credits; char heading[160]; Row rows[128]; };
bool snapshot(Page* out);
bool request(const Page& page, int row, Action action);
void tick(void* mode, bool safe);
}

#ifdef CINEMENU_BRIDGE_IMPLEMENTATION
#include <mutex>
#include <cstring>
#include <cstdio>
#include <dlfcn.h>
#include <strings.h>
extern bool g_devMenuVisible;   // menu_extensions.cpp (MPVR_DEVMENU_0900)
namespace cinemenu_bridge {
static std::mutex lock;
static Page latest{};
struct Request { uintptr_t page, line; int index; Action action; bool pending; };
static Request pending{};
template<class T> static T field(const void* p, size_t off) { T x{}; if(p)memcpy(&x,(const char*)p+off,sizeof x);return x; }
// MPVR_MENU_CRASH_09550: a pointer worth dereferencing (top-byte tag ignored, canonical 48-bit, aligned).
static bool plausible(const void* p) { const uintptr_t v=(uintptr_t)p&0x00ffffffffffffffull;return v>=0x10000&&v<(1ull<<48)&&!(v&3); }
static bool menu_mode(void* mode) {
    static void* good;static void* rejected;
    void* vt=plausible(mode)?field<void*>(mode,0):nullptr;
    if(!plausible(vt))return false;
    if(vt==good)return true;
    Dl_info info{};const char* name=dladdr(vt,&info)&&info.dli_sname?info.dli_sname:nullptr;
    if(name&&!strstr(name,"MenuMode")){if(vt!=rejected){rejected=vt;LOG("MPVR_MENU_CRASH_09550: active mode %s is not a menu mode; bridge idle",name);}return false;}
    good=vt;LOG("MPVR_MENU_CRASH_09550: menu mode %s",name?name:"(no symbol)");return true;
}
static void text(void* object, char* out, size_t cap) {
    // P_Text::print, audited in the supported SHA-pinned engine: rs at +0x1d0.
    const char* s=field<const char*>(object,0x1d8);size_t n=field<size_t>(object,0x1e0);
    if(!s||n>8192){out[0]=0;return;}n=n<cap-1?n:cap-1;memcpy(out,s,n);out[n]=0;
}
static bool enabled(void* line) {
    void** vt=field<void**>(line,0);
    return vt && ((bool(*)(const void*))vt[8])(line); // X_MenuLine's virtual isEnabled (+0x40).
}
bool snapshot(Page* out) { std::lock_guard<std::mutex> guard(lock);*out=latest;return out->identity&&out->count>0; }
bool request(const Page& page,int row,Action action) {
    if(!page.identity||row<0||row>=page.count)return false;
    if(action!=Back&&!page.rows[row].enabled)return false;
    std::lock_guard<std::mutex> guard(lock);
    if(pending.pending)return false;
    pending={page.identity,page.rows[row].line,page.rows[row].native_index,action,true};return true;
}
void tick(void* mode,bool safe) {
    // All native reads, enabled checks, page changes, save/load operations stay on the native update thread.
    static auto select=(void(*)(void*))dlsym(g_lib,"_ZN10X_MenuPage10selectLineEv");
    static auto change=(void(*)(void*))dlsym(g_lib,"_ZN10X_MenuPage16selectionChangesEv");
    static auto input=(void(*)(void*,int,char))dlsym(g_lib,"_ZN10X_MenuPage6updateEic");
    Request q{};{std::lock_guard<std::mutex> guard(lock);q=pending;pending.pending=false;}
    Page next{};
    if(!safe||!mode||!select||!change||!input||!menu_mode(mode)){std::lock_guard<std::mutex> guard(lock);latest=next;return;}
    // X_MenuModeBase::changeActivePage / X_MenuPage::selectLine, verified against libMaxPayne.so.
    void* page=field<void*>(mode,0xf4);
    auto valid=[&](void* p){if(!plausible(p))return false;int n=field<int>(p,0x44);return n>0&&n<=128&&plausible(field<void**>(p,0x48));};
    if(!valid(page)){std::lock_guard<std::mutex> guard(lock);latest=next;return;}
    if(q.pending&&q.page==(uintptr_t)page) {
        int n=field<int>(page,0x44);void** lines=field<void**>(page,0x48);
        if(q.index>=0&&q.index<n&&plausible(lines[q.index])&&(uintptr_t)lines[q.index]==q.line&&(q.action==Back||enabled(lines[q.index]))) {
            if(q.action==Back) input(page,1,0); // Original page BACK path, including root behavior.
            else {
                memcpy((char*)page+0x58,&q.index,sizeof q.index);change(page);
                if(q.action==Select)select(page);else input(page,q.action==Left?203:205,0);
            }
            LOG("MPVR_CINEMENU_CUSTOM_DEV49: native action %d row %d",(int)q.action,q.index);
        }
        page=field<void*>(mode,0xf4);
        if(!valid(page)){std::lock_guard<std::mutex> guard(lock);latest=next;return;}
    }
    next.identity=(uintptr_t)page;next.root=!field<void*>(page,0x50);
    text(field<void*>(page,0x5c),next.heading,sizeof next.heading);
    void* bg=field<void*>(page,0x64);if(!plausible(bg))bg=nullptr;const char* name=field<const char*>(bg,0x20c);
    size_t namelen=field<size_t>(bg,0x214);
    next.credits=plausible(name)&&namelen<1024&&(strstr(name,"redits")||strstr(name,"REDITS"));
    int count=field<int>(page,0x44);void** lines=field<void**>(page,0x48);
    for(int i=0;i<count;i++) {
        void* line=lines[i];if(!plausible(line))continue;
        Row& r=next.rows[next.count];r.line=(uintptr_t)line;r.native_index=i;r.enabled=enabled(line);
        text(field<void*>(line,8),r.label,sizeof r.label);
        // Empty native Back labels (the credits page) still need a usable custom Back row.
        if(!r.label[0]){if(count==1&&!next.root)snprintf(r.label,sizeof r.label,"BACK");else continue;}
        if(!g_devMenuVisible&&!strcasecmp(r.label,"Cheats"))continue;   // MPVR_DEVMENU_0900: developer row, shown with 10 x R3
        // Read current original option values without changing them.
        Dl_info type{};void** vt=field<void**>(line,0);dladdr(vt,&type);
        const char* kind=type.dli_sname?type.dli_sname:"";int id=field<int>(line,0x18);
        char value[40]{};
        if(strstr(kind,"X_MenuSlider")) {
            static auto get=(float(*)(const void*,int))dlsym(g_lib,"_ZNK17MaxPayne_MenuMode9getSliderEi");
            if(get)snprintf(value,sizeof value,"  %.2f",get(mode,id));
        } else if(strstr(kind,"X_MenuToggle")) {
            static auto get=(bool(*)(const void*,int))dlsym(g_lib,"_ZNK17MaxPayne_MenuMode9getToggleEi");
            if(get)snprintf(value,sizeof value,"  %s",get(mode,id)?"ON":"OFF");
        }
        size_t len=strlen(r.label);snprintf(r.label+len,sizeof r.label-len,"%s",value);
        ++next.count;
    }
    static uintptr_t lastPage;
    if(lastPage!=next.identity){lastPage=next.identity;LOG("MPVR_CINEMENU_CUSTOM_DEV49: custom page %s (%d original rows)",next.root?"MAIN":next.heading,next.count);for(int i=0;i<next.count;i++)LOG("MPVR_CINEMENU_CUSTOM_DEV49: row %d %s enabled=%d",i,next.rows[i].label,(int)next.rows[i].enabled);}
    {std::lock_guard<std::mutex> guard(lock);latest=next;}
}
}
#endif
