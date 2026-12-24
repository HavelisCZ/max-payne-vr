#include "mission_dev.h"
extern bool g_ceFresh;   // DEV352 (char_editor.h)
void gun_items_fresh();   // DEV780 (gun.cpp)
#include <atomic>
static std::atomic<bool> s_wantMenu{false}; extern bool g_ceLoadPending; extern bool g_cmChapterDone; void holster_state_forget();   // DEV356
void armory_mission_start();   // DEV355 (armory.h)
#include "mission_policy.h"
#include "mission_abi.h"
#include "mission_catalog.h"
#include "menu_i18n.h"
#include "options.h"
#include <string>
#include "internal.h"
#include "hook.h"
#include <atomic>
#include <cstring>
#include <cstdlib>
#include <limits.h>
#ifdef MPVR_DEV_PACKAGE
#include <cmath>
#include <cstdio>
#include <mutex>
#include <vector>
#include <sys/system_properties.h>
#include "identity.h"
#include "cutscene_registry.h"   // MPVR_CUTSCENE_TEST_DEV64
#endif
#include <jni.h>
#include <dlfcn.h>
#define CINEMENU_BRIDGE_IMPLEMENTATION
#include "cinemenu_bridge.h"
#ifndef MPVR_MISSION_DEV_BUILD
#error This prototype must never be linked into a production build.
#endif

double g_reloadBack1294 = -99.0;   /* MPVR_DEATH_LOAD_1294 */
bool g_fresh1357 = false;   /* MPVR_FRESH_ALIVE_1357: a level is being started new (not a save): a death from before does not count */
static double s_freshRun1357 = 0.0;
static void max_alive1357(const char* when) {   /* the game's own way back to life: setCharacterDead( false ), then the full health */
    void* pl = (void*)player_now(); if (!pl) return;
    static auto norm = (float (*)(const void*))dlsym(g_lib, "_ZNK11X_Character19getNormalizedHealthEv");
    static auto props = (const void* (*)(const void*))dlsym(g_lib, "_ZNK11X_Character22getCharacterPropertiesEv");
    static auto dying = (bool (*)(const void*))dlsym(g_lib, "_ZNK21X_CharacterProperties7isDyingEv");
    static auto dead = (void (*)(void*, bool))dlsym(g_lib, "_ZN11X_Character16setCharacterDeadEb");
    static auto full = (float (*)(const void*))dlsym(g_lib, "_ZNK11X_Character16getMaximumHealthEv");
    static auto setH = (void (*)(void*, float, int, bool))dlsym(g_lib, "_ZN11X_Character9setHealthEfNS_9DeathAnimEb");
    if (!norm || !props || !dying || !dead || !full || !setH) { static bool said; if (!said) { said = true; LOG("MPVR_FRESH_ALIVE_1357: the game's functions were not found: off"); } return; }
    const float h = norm(pl); const void* pr = props(pl); const bool d = pr && dying(pr); if (h > 0.01f && !d) return;
    dead(pl, false); setH(pl, full(pl), 0, false);
    LOG("MPVR_FRESH_ALIVE_1357: %s: Max was dead from before (health %.2f, dying %d): alive again, health %.2f", when, h, (int)d, norm(pl));
}
namespace mission_dev {
static std::atomic<int> command{0};
static std::atomic<bool> ready{false};
static Policy policy;
static std::atomic<int> selected_map{0}, error_code{0};
// MPVR_CINEMENU_DEV31 (test): the front-end level with the night city (levels.txt [startup_level]) for a cinematic main menu
static const MissionEntry kCineEntry={"startup_level","Startup","data/database/levels/front_end/startup_level.ldb",0};
static std::atomic<int> cine_phase{0};   // 0 off, 1 start queued, 2 level running (waiting), 3 menu queued, 4 menu over the level
static double cine_t0=0;
static bool cine_tried=false;
}
float g_mainMenuStyle=1.f;   // MPVR_CINEMENU_DEV31: VR menu MAIN MENU STYLE: 0 CLASSIC, 1 CINEMATIC VR (TEST)
namespace mission_dev {
static std::atomic<bool> available_maps[kMissionCount];
bool map_available(unsigned i){return i<kMissionCount&&available_maps[i].load();}
int last_error(){return error_code.load();}
static bool isolated=false;
// These static message APIs and register arguments were checked against the
// native console/save-HUD call sites. No std::rs or X_Message layout is used.
static void* (*parse)(const char*,const char*);
static void (*send)(void*,const void*,const void*,const void*);
static void (*release)(void*);
static void (*id_ctor)(void*);
static void* (*active)(const void*);
static void* (*next)(const void*);
static void* (*focus)(const void*);
static bool (*exists)(void*,const char*);
static void** file;
static void (*original_update)(void*,const void*,float);
static void (*original_init_receive)(void*,const void*);
static void (*original_switch_receive)(void*,const void*);
static thread_local bool sending_init=false,sending_switch=false;
static thread_local bool init_received=false,switch_received=false;
static void receive_init(void* self,const void* message){
    max_alive1357("a new level starts"); g_fresh1357 = true; s_freshRun1357 = 0.0;   /* MPVR_FRESH_ALIVE_1357: also from the game's own menu */
    original_init_receive(self,message);
    if(sending_init){init_received=true;LOG("MISSION DEV DISPATCH ACCEPTED: GM_Init receiver returned normally");}
}
static void receive_switch(void* self,const void* message){
    original_switch_receive(self,message);
    if(sending_switch){switch_received=true;LOG("MISSION DEV DISPATCH ACCEPTED: S_ModeSwitch receiver returned normally; transition still pending");}
}

bool storage_ok(android_app* app){
    if(!app || !app->activity)return false;
    auto a=app->activity;
    char external[PATH_MAX],internal[PATH_MAX];
    if(!a->externalDataPath || !a->internalDataPath ||
       !realpath(a->externalDataPath,external) || !realpath(a->internalDataPath,internal) ||
       !dev_path(external) || !dev_path(internal)){
        LOG("MPVR PRODUCTION REFUSED: storage package mismatch");return false;
    }
    JNIEnv* env=nullptr;bool attached=false;
    if(a->vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK){
        if(a->vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return false;attached=true;
    }
    jclass cls=env->GetObjectClass(a->clazz);
    jmethodID method=cls?env->GetMethodID(cls,"getPackageName","()Ljava/lang/String;"):nullptr;
    jstring name=method?static_cast<jstring>(env->CallObjectMethod(a->clazz,method)):nullptr;
    if(!env->ExceptionCheck() && name){
        const char* value=env->GetStringUTFChars(name,nullptr);
#if defined(MPVR_DEV_PACKAGE) && !defined(MPVR_RELEASE)   /* MPVR_REL_PKG_1000 */
        isolated=value&&!strcmp(value,"com.MPQ.HaveliSkywalker.dev");   // MPVR_CUTSCENE_TEST_DEV64
#else
        isolated=value&&!strcmp(value,"com.MPQ.HaveliSkywalker");
#endif
        if(value)env->ReleaseStringUTFChars(name,value);
    }
    if(env->ExceptionCheck())env->ExceptionClear();
    if(name)env->DeleteLocalRef(name);if(cls)env->DeleteLocalRef(cls);
    if(attached)a->vm->DetachCurrentThread();
    LOG("MPVR PRODUCTION storage guard: %s",isolated?"PRODUCTION OK":"REFUSED");return isolated;
}

// Android IPC only supplies an index; dispatch remains on the existing native update hook.
static int java_command(const char* methodName){
    auto a=g_app?g_app->activity:nullptr;if(!a)return -1;
    JNIEnv* env=nullptr;bool attached=false;
    if(a->vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK){
        if(a->vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return -1;attached=true;
    }
    jclass cls=env->GetObjectClass(a->clazz);jmethodID method=cls?env->GetMethodID(cls,methodName,"()I"):nullptr;
    int result=method&&!env->ExceptionCheck()?env->CallIntMethod(a->clazz,method):-1;
    if(env->ExceptionCheck()){env->ExceptionClear();result=-1;}
    if(cls)env->DeleteLocalRef(cls);if(attached)a->vm->DetachCurrentThread();return result;
}
#ifdef MPVR_DEV_PACKAGE
static void cutscene_tick(bool mainMenu,bool gameplay,bool quiet);   // MPVR_CUTSCENE_TEST_DEV64 (below)
#endif
static int bridge_pending=-1;
static std::atomic<int> s_reload863{-1}; static std::atomic<double> s_reloadT1357{0.0}; static bool s_reloadMenu863;   // DEV863: a save to load again from the main menu
static double bridge_deadline=0;

template<class T>static T checked(const char* name){
    void* p=dlsym(g_lib,name);
    for(const auto& s:kMissionABI)if(!strcmp(name,s.name)){
        if(p&&!memcmp(p,s.bytes,s.length))return reinterpret_cast<T>(p);
        break;
    }
    LOG("MISSION DEV ABI unavailable: %s",name);return nullptr;
}
static bool dispatch(bool start){
    void *init=nullptr,*switcher=nullptr;
    int selected=selected_map.load();if(selected!=-2&&(selected<0||selected>=int(kMissionCount))){error_code.store(8);return false;}
    const auto& map=selected==-2?kCineEntry:kMissions[selected];std::string path=map.path;for(char& c:path)if(c=='/')c='\\';
    if(start&&(!file||!*file||(!exists(*file,("\\"+path).c_str())&&!exists(*file,path.c_str())))){
        error_code.store(1);LOG("MISSION DEV MAP VALIDATION FAILED: %s",map.path);return false;
    }
    if(start)LOG("MISSION DEV MAP VALIDATION PASSED: %s",map.id);
    try{
        // Parse both before changing engine state. The original mobile menu
        // script uses this same GM_Init / S_ModeSwitch(game) message sequence.
        std::string init_text=std::string("MaxPayne_GameMode->GM_Init( ")+map.id+" );";
        if(start)init=parse(init_text.c_str(),"MISSION_DEV");
        switcher=parse(start?"X_ModeSwitch->S_ModeSwitch( game );":"X_ModeSwitch->S_ModeSwitch( menu );","MISSION_DEV");
        if(!switcher || (start&&!init)){LOG("MISSION DEV DISPATCH REJECTED: parser returned a null message");throw 0;}
        // Native X_ObjectID::reset stores exactly two 32-bit words (verified).
        alignas(8) unsigned char sender[8];id_ctor(sender);
        LOG("MISSION DEV DISPATCH ATTEMPTED: %s",start?"GM_Init -> S_ModeSwitch(game)":"S_ModeSwitch(menu)");
        if(init){
            init_received=false;sending_init=true;send(init,sender,nullptr,nullptr);sending_init=false;
            if(!init_received){LOG("MISSION DEV DISPATCH REJECTED: GM_Init receiver was not invoked; mode switch withheld");throw 0;}
        }
        switch_received=false;sending_switch=true;send(switcher,sender,nullptr,nullptr);sending_switch=false;
        if(!switch_received){LOG("MISSION DEV DISPATCH REJECTED: S_ModeSwitch receiver was not invoked");throw 0;}
        if(init){release(init);init=nullptr;}release(switcher);switcher=nullptr;
        LOG("MPVR_MISSION_DEV_DISPATCH: %s",start?map.id:"S_ModeSwitch(menu)");return true;
    }catch(...){
        sending_init=false;sending_switch=false;
        if(init)release(init);if(switcher)release(switcher);
        error_code.store(3);LOG("MISSION DEV DISPATCH REJECTED: dispatch incomplete or native exception; no automatic retry");return false;
    }
}
static std::atomic<bool> menu_ready{false};
static double cine_loaded_t=0;
static bool new_game_sent=false;
static bool load_menu_scene(){   // MPVR_CINEMENU_SCENE_DEV42: GM_Init( startup_level ) alone, while the game stays in its main menu: the level is loaded
    // for its night city, but the game is never switched to play (no S_ModeSwitch, no new-game resets): no scripts, AI, cutscene or save run.
    std::string path=kCineEntry.path;for(char& c:path)if(c=='/')c='\\';
    if(!file||!*file||(!exists(*file,("\\"+path).c_str())&&!exists(*file,path.c_str()))){LOG("MPVR_CINEMENU_SCENE_DEV42: startup_level.ldb not found");return false;}
    void* init=parse("MaxPayne_GameMode->GM_Init( startup_level );","MISSION_DEV");
    if(!init){LOG("MPVR_CINEMENU_SCENE_DEV42: GM_Init not parsed");return false;}
    alignas(8) unsigned char sender[8];id_ctor(sender);
    bool ok=false;
    try{init_received=false;sending_init=true;const double t=now_s();send(init,sender,nullptr,nullptr);sending_init=false;ok=init_received;
        LOG("MPVR_CINEMENU_SCENE_DEV42: menu scene GM_Init %s in %.0f ms, mainMenu=%d gameplay=%d",ok?"accepted":"NOT received",(now_s()-t)*1000.0,g_isInMenu?(int)*g_isInMenu:-1,g_isInGame?(int)*g_isInGame:-1);}
    catch(...){sending_init=false;LOG("MPVR_CINEMENU_SCENE_DEV42: native exception");}
    release(init);return ok;
}
static bool run_script(const char* const* lines,int n,const char* what){   // MPVR_CINEMENU_UI_DEV41: the menu script's own messages, in order
    void* msgs[16];int got=0;
    for(int i=0;i<n&&i<16;i++){void* m=parse(lines[i],"MISSION_DEV");if(!m){LOG("MPVR_CINEMENU_DEV44: %s: cannot parse %s (skipped)",what,lines[i]);continue;}msgs[got++]=m;}
    if(!got){LOG("MPVR_CINEMENU_DEV44: %s rejected: nothing parsed",what);return false;}
    alignas(8) unsigned char sender[8];id_ctor(sender);
    try{for(int i=0;i<got;i++)send(msgs[i],sender,nullptr,nullptr);}catch(...){LOG("MPVR_CINEMENU_UI_DEV41: %s: native exception",what);}
    for(int i=0;i<got;i++)release(msgs[i]);
    LOG("MPVR_CINEMENU_UI_DEV41: %s sent (%d messages)",what,got);return true;
}
static const char* const kNewGame[]={"maxpayne_graphicnovelmode->mpgnm_removeallnotes();","maxpayne_gamemode->gm_ResetShootDodgeBulletTimeCounters();",
    "maxpayne_gamemode->gm_resetlevelitems();","maxpayne_gamemode->gm_setgamelevel( \"normal\" );","maxpayne_gamemode->gm_resetperformancemeasurements();",
    "maxpayne_gamemode->gm_init( startup_level );","x_modeswitch->s_modeswitch( game );"};
static const char* const kQuit[]={"X_ModeSwitch->S_Quit();"};
static const char* const kNewReset[]={"maxpayne_graphicnovelmode->mpgnm_removeallnotes();","maxpayne_gamemode->gm_ResetShootDodgeBulletTimeCounters();",
    "maxpayne_gamemode->gm_resetlevelitems();","maxpayne_gamemode->gm_setgamelevel( \"normal\" );","maxpayne_gamemode->gm_resetperformancemeasurements();"};
static std::atomic<int> load_slot{-1};
static const char* const kResume[]={"X_ModeSwitch->S_ModeSwitch( game );"};
static void update(void* self,const void* time,float dt){
    original_update(self,time,dt);
    static bool first=true;
    if(first){first=false;LOG("MISSION DEV NATIVE UPDATE RECEIVED: hook is executing on the native mode-update path");}
    // This is the native mode-update thread, after its regular update, not a
    // GL/swap/render callback. UI callbacks only store an atomic request.
    void* current=active(self);void* upcoming=next(self);
    void* focused=focus(self);
    bool stable=current && current==focused && (!upcoming || upcoming==current);
    bool mainMenu=g_isInMenu&&*g_isInMenu&&g_isInGame&&!*g_isInGame;
    bool gameplay=g_isInGame&&*g_isInGame;
    int moviePhase=g_MovieCount?*g_MovieCount:-1;
    bool startupReady=g_MovieCount&&startup_complete(moviePhase);
    bool quiet=stable&&!g_panelOpen&&startupReady;
    cinemenu_bridge::tick(current,mainMenu&&quiet&&g_mainMenuStyle>0.5f);
    menu_ready.store(mainMenu&&startupReady);   // MPVR_CINEMENU_DEV43
#ifdef MPVR_DEV_PACKAGE
    cutscene_tick(mainMenu,gameplay,quiet);   // MPVR_CUTSCENE_TEST_DEV64
#endif
    static bool catalog_done=false;
    if(!catalog_done&&stable&&startupReady&&file&&*file){
        unsigned count=0;
        for(unsigned i=0;i<kMissionCount;++i){std::string path=kMissions[i].path;for(char& c:path)if(c=='/')c='\\';bool found=exists(*file,("\\"+path).c_str())||exists(*file,path.c_str());available_maps[i].store(found);count+=found;}
        catalog_done=true;LOG("MISSION DEV CATALOG: %u/%u campaign LDBs verified by native R_File",count,kMissionCount);
    }
    // Poll once per 30 updates and once immediately at startup; no per-frame logs.
    static unsigned bridge_tick=0;
    if((bridge_tick++%30)==0){
        int received=java_command("consumeMissionRequest");
        if(received>=0 && received%32<int(kMissionCount) && received/32<6){
            bridge_pending=received%32;bridge_deadline=now_s()+60;menu_i18n::requested=float(received/32);options_close();
            LOG("MISSION BRIDGE REQUEST RECEIVED: %s",kMissions[bridge_pending].id);
        }
    }
    if(bridge_pending>=0 && now_s()>bridge_deadline){
        bridge_pending=-1;error_code.store(6);LOG("MISSION BRIDGE REJECTED: helper could not prepare a safe main menu within 60 seconds");
    }
    if(bridge_pending>=0 && gameplay && policy.phase!=Phase::SentStart &&
       policy.phase!=Phase::SentMenu && policy.phase!=Phase::WaitMenu)request_menu();
    if(bridge_pending>=0 && catalog_done && mainMenu && quiet &&
       policy.phase!=Phase::SentStart && policy.phase!=Phase::SentMenu && policy.phase!=Phase::WaitMenu){
        int map=bridge_pending;bridge_pending=-1;request_start(map);
    }
    if (g_fresh1357 && gameplay && !(g_isInMenu && *g_isInMenu)) { max_alive1357("the first second of the new level"); s_freshRun1357 += dt > 0.f && dt < 0.05f ? dt : 0.05; if (s_freshRun1357 > 1.0) g_fresh1357 = false; }   /* MPVR_FRESH_ALIVE_1357 */
    if (s_reload863.load() < 0) s_reloadMenu863 = false; else if (now_s() - s_reloadT1357.load() > 15.0) { LOG("MPVR_FRESH_ALIVE_1357: the load of slot %d after death waited over 15 s: dropped", s_reload863.load()); s_reload863.store(-1); s_reloadMenu863 = false; }
    if(s_reload863.load()>=0&&gameplay&&!s_reloadMenu863&&policy.phase!=Phase::SentMenu&&policy.phase!=Phase::WaitMenu){s_reloadMenu863=true;LOG("MPVR_RELOAD_DEV863: back to the main menu");request_menu();}
    if(s_reload863.load()>=0&&s_reloadMenu863&&mainMenu&&quiet&&policy.phase!=Phase::SentStart&&policy.phase!=Phase::SentMenu&&policy.phase!=Phase::WaitMenu){
        const int sl=s_reload863.exchange(-1);s_reloadMenu863=false;const bool ok=request_load(sl);if(ok)::g_reloadBack1294=now_s();LOG("MPVR_RELOAD_DEV863: main menu: load slot %d again %s",sl,ok?"queued":"FAILED");
    }
    if(cine_phase.load()==2&&gameplay&&now_s()-cine_t0>0.5){cine_phase.store(3);request_menu();}   // MPVR_CINEMENU_DEV31
    if((cine_phase.load()==1||cine_phase.load()==3)&&policy.phase==Phase::Failed&&!command.load()){cine_phase.store(0);LOG("MPVR_CINEMENU_DEV31: transition rejected, Classic menu stays");}
    {   // MPVR_CINEMENU_DEV31: MAIN MENU STYLE = CINEMATIC VR (TEST): once per run, from the quiet main menu
        if(cine_phase.load()==4&&gameplay&&(new_game_sent||now_s()-cine_loaded_t>=5.0)){cine_phase.store(0);LOG("MPVR_CINEMENU_DEV31: a game started from the city menu; the city is loaded only once per run (no reload loop)");}
        // MPVR_CINEMENU_DEV43: the Cinematic menu is the port's own scene now: no level is loaded for it, nothing is sent to the game
    }
    if(s_wantMenu.load()&&gameplay&&policy.phase!=Phase::SentMenu&&policy.phase!=Phase::WaitMenu){s_wantMenu.store(false);LOG("MPVR_CHAPTER_DONE_DEV356: chapter finished: back to the main menu");request_menu();}
    int requested=command.exchange(0);
    if(requested==6){   // MPVR_CINEMENU_SCENE_DEV42
        if(mainMenu&&load_menu_scene()){cine_phase.store(4);cine_loaded_t=now_s();LOG("MPVR_CINEMENU_SCENE_DEV42: menu scene loaded, the game stays in the main menu");}
        else{cine_phase.store(0);LOG("MPVR_CINEMENU_SCENE_DEV42: menu scene not loaded, Classic menu");}
        requested=0;
    }
    if(cine_phase.load()==4&&gameplay&&!new_game_sent&&now_s()-cine_loaded_t<5.0){   // the engine started play by itself: back to the menu, Classic
        cine_phase.store(7);LOG("MPVR_CINEMENU_SCENE_DEV42: GM_Init alone started play; back to the menu, Classic menu for this run");request_menu();
    }
    if(requested==7){   // MPVR_CINEMENU_DEV43: RESUME GAME = back to the level in memory
        if(mainMenu)run_script(kResume,1,"RESUME GAME");else LOG("MPVR_CINEMENU_DEV43: resume ignored: not in the main menu");
        requested=0;
    }
    if(requested==8){   // MPVR_CINEMENU_DEV44: LOAD GAME = the game's own load message for that save slot
        char msg[96];snprintf(msg,sizeof msg,"X_ModeSwitch->S_LoadGame( %d );",load_slot.load());
        ::g_ceLoadPending=true;   // DEV356: a load, not a finished chapter
        const char* one[]={msg};
        if(mainMenu)run_script(one,1,"LOAD GAME");else LOG("MPVR_CINEMENU_DEV44: load ignored: not in the main menu");
        requested=0;
    }
    if(requested==4&&mainMenu){   // MPVR_CINEMENU_DEV44: NEW GAME = the menu script's resets, then the checked GM_Init( startup_level ) + S_ModeSwitch( game ) start
        new_game_sent=true;run_script(kNewReset,5,"NEW GAME resets");selected_map.store(-2);error_code.store(0);requested=1;
        LOG("MPVR_CINEMENU_DEV44: NEW GAME: startup_level start queued");
    }
    if(requested==4||requested==5){   // MPVR_CINEMENU_UI_DEV41
        if(mainMenu)run_script(kQuit,1,"EXIT");
        else LOG("MPVR_CINEMENU_UI_DEV41: request %d ignored: not in the main menu",requested);
        requested=0;
    }
    unsigned blockers=(!current?1u:0u)|(current!=focused?2u:0u)|
        ((upcoming&&upcoming!=current)?4u:0u)|(g_panelOpen?8u:0u)|(!startupReady?16u:0u);
    static unsigned lastBlockers=~0u;
    static bool panelWasOpen=true;
    bool waiting=requested==1||requested==2||policy.phase==Phase::WaitStart||policy.phase==Phase::WaitMenu;
    if(requested){LOG("MISSION DEV NATIVE UPDATE RECEIVED: command=%d mainMenu=%d gameplay=%d",requested,mainMenu,gameplay);lastBlockers=~0u;panelWasOpen=true;}
    if(waiting){
        if(panelWasOpen&&!g_panelOpen)LOG("MISSION DEV VR MENU CLOSED: g_panelOpen=0");
        panelWasOpen=g_panelOpen;
        if(blockers!=lastBlockers){
            LOG("MISSION DEV WAITING FOR SAFE STATE: mask=%u [no_current=1 focus_mismatch=2 next_transition=4 panel_open=8 startup_incomplete=16] MovieCount_phase=%d mainMenu=%d gameplay=%d stableUpdates=%d/30",blockers,moviePhase,mainMenu,gameplay,policy.stable);
            lastBlockers=blockers;
        }
    }
    Action action=policy.tick(requested,mainMenu,gameplay,quiet,now_s());
    if(waiting&&policy.stable==1)LOG("MISSION DEV SAFE STATE: first stable update 1/30");
    if(action==Action::Start || action==Action::Menu){
        LOG("MISSION DEV SAFE STATE: 30/30 stable updates; dispatch allowed");
        if(!dispatch(action==Action::Start))policy.fail();
    }else if(action==Action::ObservedGameplay){
        LOG("MPVR_MISSION_DEV_GAMEPLAY_OBSERVED: verify map, camera, controls and scripts in headset; this is not a test PASS");
        if(cine_phase.load()==1){cine_phase.store(2);cine_t0=now_s();LOG("MPVR_CINEMENU_DEV31: startup_level running; back to the menu in 0.5 s");}
    }else if(action==Action::ObservedMenu){
        LOG("MPVR_MISSION_DEV_MENU_OBSERVED");
        if(cine_phase.load()==3){cine_phase.store(4);LOG("MPVR_CINEMENU_DEV31: main menu over the loaded startup_level");}
        else if(cine_phase.load()==7){cine_phase.store(0);LOG("MPVR_CINEMENU_SCENE_DEV42: back in the main menu (Classic)");}
        else if(bridge_pending<0){int result=java_command("returnToProduction");LOG("MISSION BRIDGE RETURN: %d [0=standalone 1=production resumed -1=failed]",result);}
    }else if(action==Action::Rejected){
        const char* reason="unknown";
        switch(policy.rejection){
            case Rejection::NotMainMenu:reason="not in game main menu";break;
            case Rejection::NotGameplay:reason="not in gameplay for RETURN";break;
            case Rejection::TransitionPending:reason="previous dispatch still pending";break;
            case Rejection::StateChanged:reason="required menu/game state changed while waiting";break;
            case Rejection::WaitTimeout:reason="safe-state wait exceeded 60 seconds";break;
            case Rejection::LoadTimeout:reason="expected native transition not observed within 120 seconds";break;
            default:break;
        }
        error_code.store(policy.rejection==Rejection::NotMainMenu?4:policy.rejection==Rejection::NotGameplay?5:policy.rejection==Rejection::WaitTimeout?6:policy.rejection==Rejection::LoadTimeout?7:3);LOG("MISSION DEV REQUEST REJECTED: %s; blockers=%u MovieCount_phase=%d panelOpen=%d stableUpdates=%d",reason,blockers,moviePhase,g_panelOpen,policy.stable);
    }
}
}   // namespace mission_dev
/* MPVR_NEXT_CHAPTER_1339: the chapter RESUME starts after a finished one (-1: none). A file per mode, so it survives a restart of the app. */
extern const char* mpvr_mode_sfx943(); static int s_nx1339 = -1; static char s_nxM1339[24] = "?";
static void nx_path1339(char* p, size_t n) { snprintf(p, n, "%s/mpvr_next1339%s.txt", g_root, mpvr_mode_sfx943()); }
int next1339() { if (strcmp(s_nxM1339, mpvr_mode_sfx943())) { snprintf(s_nxM1339, sizeof s_nxM1339, "%s", mpvr_mode_sfx943()); s_nx1339 = -1; char p[700], l[96] = ""; nx_path1339(p, sizeof p);
        if (FILE* f = fopen(p, "r")) { if (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; for (int i = 0; i < (int)kMissionCount; i++) if (!strcmp(l, kMissions[i].id)) s_nx1339 = i; } fclose(f); } if (s_nx1339 >= 0) LOG("MPVR_NEXT_CHAPTER_1339: RESUME = %s (kept from the last run)", kMissions[s_nx1339].id); } return s_nx1339; }
void next1339_set(int m) { if (next1339() == m) return; s_nx1339 = m >= 0 && m < (int)kMissionCount ? m : -1; char p[700]; nx_path1339(p, sizeof p); if (s_nx1339 < 0) remove(p); else if (FILE* f = fopen(p, "w")) { fprintf(f, "%s\n", kMissions[m].id); fclose(f); }
    LOG("MPVR_NEXT_CHAPTER_1339: RESUME = %s", s_nx1339 < 0 ? "the game itself (a game runs)" : kMissions[m].id); }
bool next1339_go(const char* who) { const int m = next1339(); if (m < 0) return false; extern bool g_roscoeMode; g_roscoeMode = false; const bool ok = mission_dev::map_available((unsigned)m) && mission_dev::request_start(m); LOG("MPVR_NEXT_CHAPTER_1339: RESUME (%s) after a finished chapter: START %s %s", who, kMissions[m].id, ok ? "requested" : "NOT available"); if (ok) ::armory_mission_start(); return ok; }
namespace mission_dev {
void return_to_menu(){ g_cmChapterDone = true; s_wantMenu.store(true); }   // DEV356
bool request_start(int index){
    if(!ready.load()){error_code.store(2);panel_set_title("MENU_MISSION_API_UNAVAILABLE_SEE_LOG");return false;}
    if(!g_isInGame||*g_isInGame){panel_set_title("MENU_START_A_MISSION_FROM_THE_GAME_MAIN_MENU");return false;}
    if(index<0||index>=int(kMissionCount)){error_code.store(8);panel_set_title("MENU_INVALID_MISSION_SELECTION");return false;}
    ::g_ceFresh=true; ::holster_state_forget(); ::gun_items_fresh();   // DEV352: a fresh start (no save)
    ::armory_mission_start();   // DEV355: any mission start takes the armory loadout
    if(!map_available(index)){error_code.store(1);panel_set_title("MENU_MISSION_MAP_MISSING_CHECK_ORIGINAL_OBB");return false;}
    { const int old = s_reload863.exchange(-1); ::g_reloadBack1294 = -99.0; if (old >= 0) LOG("MPVR_FRESH_ALIVE_1357: another level is chosen: the waiting load of slot %d is dropped", old); }
    selected_map.store(index);error_code.store(0);command.store(1);LOG("MISSION DEV REQUEST QUEUED: START %s",kMissions[index].id);return true;
}
bool request_menu(){
    if(!ready.load()){error_code.store(2);return false;}
    error_code.store(0);command.store(2);LOG("MISSION DEV REQUEST QUEUED: RETURN TO MENU");return true;
}
int cinematic_phase(){return cine_phase.load();}
bool request_cinematic_menu(){   // MPVR_CINEMENU_DEV31: from the game's main menu only, once per run
    if(!ready.load()||cine_phase.load()!=0)return false;
    if(!g_isInGame||*g_isInGame)return false;
    error_code.store(0);cine_phase.store(1);cine_t0=now_s();command.store(6);LOG("MPVR_CINEMENU_SCENE_DEV42: menu scene queued (no game start)");return true;
}
bool request_new_game(){ { extern bool g_ceFresh; g_ceFresh=true; ::holster_state_forget(); ::gun_items_fresh(); }   // DEV352
if(!ready.load()||!g_isInGame||*g_isInGame)return false;command.store(4);LOG("MPVR_CINEMENU_UI_DEV41: NEW GAME queued");return true;}
bool main_menu_ready(){return menu_ready.load();}
bool request_resume(){if(!ready.load()||!g_isInGame||*g_isInGame)return false;command.store(7);LOG("MPVR_CINEMENU_DEV43: RESUME queued");return true;}
bool request_load(int slot){if(!ready.load()||!g_isInGame||*g_isInGame||slot<0||slot>99)return false;load_slot.store(slot);command.store(8);LOG("MPVR_CINEMENU_DEV44: LOAD slot %d queued",slot);return true;}
bool request_quit(){if(!ready.load())return false;command.store(5);LOG("MPVR_CINEMENU_UI_DEV41: EXIT queued");return true;}
void cancel(){command.store(3);LOG("MISSION DEV REQUEST QUEUED: CANCEL pending request");panel_set_title("MENU_CANCEL");}
#ifdef MPVR_DEV_PACKAGE
// ==== MPVR_CUTSCENE_TEST_DEV64: CUTSCENE AUTO-TEST (compiled into the .dev package only) ==========================================
// Runs the cutscenes of cutscene_registry.h one after another: loads the scene's level with the mission start above (main menu ->
// GM_Init + S_ModeSwitch), lets it settle, sends the message the game itself uses to start the scene (else its FSM state), waits for the
// letterboxed cinema mode (game.cpp: cutscene_cinema) and records, until it ends, how far the VR camera rig (the base the eyes are placed
// from) is from the game's own film camera (cutscene_camera_sample). One line per scene in <files>/maxpayne/mpvr_cutscene_report.txt;
// EXPORT writes the summary. It never changes the cutscene camera: a deviation is reported, not "fixed" by guesswork.
namespace ct {
enum St { Idle, NextScene, ToMenu, ToStart, Loading, Settle, WaitCine, Running };
static std::atomic<int> want{-1};            // 0 all, 1 current level, 2 failed, 3 one mission (wantMission), 9 stop
static std::atomic<int> wantMission{-1}, wantSkip{0};   // mode 3: that mission's scenes, the first wantSkip of them left out (resume after a crash)
static std::atomic<bool> cine{false};
static std::atomic<unsigned> frames{0};       // rendered game frames (game.cpp calls cutscene_cinema once per frame)
static unsigned settleFrames = 0;
float camDebug = 0.f;                        // CAMERA DEBUG (menu toggle): 5 Hz camera lines in the log
static St st = Idle;
static int cur = -1, lastMission = -1;
static double t0 = 0, quietSince = 0;
static bool usedAlt = false, sameLevel = false;
static std::vector<int> queue;
static size_t qi = 0;
static int status[kCutsceneCount];           // 0 untested, 1 ran, 2 camera deviation, 3 did not start, 4 timeout, 5 level not loaded, 6 camera path ran but VR stayed first person
static const char* const kStatus[] = {"UNTESTED", "RAN", "CAMERA_DEVIATION", "DID_NOT_START", "TIMEOUT", "LEVEL_NOT_LOADED", "PATH_NOT_SHOWN_IN_VR"};
static std::atomic<bool> path{false};      // the engine runs a camera path (game.cpp g_cutPathOn), cinema mode or not
static bool sawCinema = false;
static std::mutex mx;
struct Acc { int n = 0, cuts = 0, shots = 0, mode = -1; double sumD = 0, maxD = 0, sumA = 0, maxA = 0, maxShotYaw = 0; float last[3] = {0, 0, 0}; bool have = false, shotStart = true; } acc;
static int attempts = 0;
static double menuSince = 0;
static double runStart = 0;
static int runMode = 0;
static void report_line(const char* text) {
    char path[600]; snprintf(path, sizeof path, "%s/mpvr_cutscene_report.txt", g_root);
    if (FILE* f = fopen(path, "a")) { fputs(text, f); fputc('\n', f); fclose(f); }
    LOG("MPVR_CUTSCENE_TEST_DEV64: %s", text);
}
static void finish_scene(int s) {
    status[cur] = s;
    Acc a; { std::lock_guard<std::mutex> g(mx); a = acc; }
    char line[600];
    static const char* const kMode[] = {"FLAT", "FLAT", "VR_ORIGINAL", "VR_FREE_LOOK"};
    snprintf(line, sizeof line, "%-62s | %-16s | mode %d %s | samples %4d | shots %2d | rig-film dist avg %.2f max %.2f | shot-start yaw diff max %.0f deg | angle avg %.0f max %.0f | %.0f s",
             kCutscenes[cur].id, kStatus[s], a.mode, a.mode >= 0 && a.mode < 4 ? kMode[a.mode] : "?", a.n, a.shots, a.n ? a.sumD / a.n : 0.0, a.maxD, a.maxShotYaw, a.n ? a.sumA / a.n : 0.0, a.maxA, now_s() - t0);
    report_line(line);
    ++qi; st = NextScene;
}
static void export_report() {
    int n[7] = {0, 0, 0, 0, 0, 0, 0};
    for (int i = 0; i < kCutsceneCount; i++) n[status[i]]++;
    char path[600]; snprintf(path, sizeof path, "%s/mpvr_cutscene_summary.txt", g_root);
    FILE* f = fopen(path, "w");
    if (!f) { LOG("MPVR_CUTSCENE_TEST_DEV64: summary not written"); return; }
    fprintf(f, "MPVR CUTSCENE AUTO-TEST SUMMARY\nregistry: %d scenes the game starts with its own message (309 camera scripts found in the level data; the rest: see registry_status.json)\n"
               "ran: %d\ncamera deviation (rig vs game film camera > 0.6 m, or shot-start heading > 35 deg): %d\ndid not start: %d\ntimeout: %d\nlevel not loaded: %d\nuntested: %d\n"
               "camera fixes made automatically: 0 (deviations are reported only)\n\nNEEDS CHECK (status, scene):\n",
            kCutsceneCount, n[1] + n[2], n[2], n[3], n[4], n[5], n[0]);
    fprintf(f, "camera path ran but not shown in VR (first person kept): %d\n", n[6]);
    for (int i = 0; i < kCutsceneCount; i++) if (status[i] != 1) fprintf(f, "%-16s %s\n", kStatus[status[i]], kCutscenes[i].id);
    fclose(f);
    LOG("MPVR_CUTSCENE_TEST_DEV64: summary written: ran %d, deviation %d, not started %d, timeout %d, not loaded %d, untested %d", n[1] + n[2], n[2], n[3], n[4], n[5], n[0]);
}
}   // namespace ct
bool cutscene_test_request(int mode) { ct::want.store(mode); LOG("MPVR_CUTSCENE_TEST_DEV64: request %d", mode); return true; }
void cutscene_test_export() { ct::export_report(); }
float* cutscene_test_debug() { return &ct::camDebug; }
void cutscene_cinema(bool cinema, bool camPath) { ct::cine.store(cinema); ct::path.store(camPath); ct::frames.fetch_add(1); }
void cutscene_camera_sample(const float filmPos[3], const float filmRot[9], const float rigPos[3], const float rigRot[9], float mode) {
    if (ct::st != ct::Running && ct::camDebug < 0.5f) return;
    const float dx = rigPos[0] - filmPos[0], dy = rigPos[1] - filmPos[1], dz = rigPos[2] - filmPos[2];
    const double d = sqrt(dx * dx + dy * dy + dz * dz);
    double c = filmRot[6] * rigRot[6] + filmRot[7] * rigRot[7] + filmRot[8] * rigRot[8];   // rows 2 (both point backwards): the forward cosine
    if (c > 1) c = 1; if (c < -1) c = -1;
    const double a = acos(c) * 57.2958;
    if (ct::st == ct::Running) {
        std::lock_guard<std::mutex> g(ct::mx);
        ct::Acc& s = ct::acc;
        if (s.have) { const float jx = filmPos[0] - s.last[0], jy = filmPos[1] - s.last[1], jz = filmPos[2] - s.last[2]; if (jx * jx + jy * jy + jz * jz > 1.0f) { s.cuts++; s.shotStart = true; } }
        s.mode = (int)(mode + 0.5f);
        if (s.shotStart) {   // a new shot: how far the VR rig's heading starts from the film camera's (rows 2 point backwards)
            s.shotStart = false; s.shots++;
            double y = atan2(-filmRot[6], -filmRot[8]) - atan2(-rigRot[6], -rigRot[8]);
            while (y > M_PI) y -= 2 * M_PI; while (y < -M_PI) y += 2 * M_PI;
            y = fabs(y) * 57.2958; if (y > s.maxShotYaw) s.maxShotYaw = y;
        }
        memcpy(s.last, filmPos, 12); s.have = true;
        s.n++; s.sumD += d; s.sumA += a; if (d > s.maxD) s.maxD = d; if (a > s.maxA) s.maxA = a;
    }
    static double tl;
    if (ct::camDebug > 0.5f && now_s() - tl > 0.2) {
        tl = now_s();
        LOG("MPVR_CUTSCENE_TEST_DEV64: CAM film %.2f %.2f %.2f fwd %.2f %.2f %.2f | rig %.2f %.2f %.2f fwd %.2f %.2f %.2f | dist %.2f angle %.0f",
            filmPos[0], filmPos[1], filmPos[2], -filmRot[6], -filmRot[7], -filmRot[8], rigPos[0], rigPos[1], rigPos[2], -rigRot[6], -rigRot[7], -rigRot[8], d, a);
    }
}
// The scene's start message goes into the engine's own message queue (X_MessageQueue::post): the engine delivers it in its own loop, so a script
// error it raises is handled by the engine and never unwinds through this library (an engine exception crossing our frames ends the process).
static void post_script(const char* text, const char* what) {
    static auto post = (void (*)(void*, const void*, const void*, const void*))dlsym(g_lib, "_ZN14X_MessageQueue4postER9X_MessageRK10X_ObjectIDPK23X_MessageLocalReceiversS7_");
    void* m = parse(text, "MISSION_DEV");
    if (!m || !post) { LOG("MPVR_CUTSCENE_TEST_DEV64: %s: cannot %s %s", what, m ? "post" : "parse", text); if (m) release(m); return; }
    alignas(8) unsigned char sender[8]; id_ctor(sender);
    post(m, sender, nullptr, nullptr);
    release(m);
    LOG("MPVR_CUTSCENE_TEST_DEV64: %s: posted %s", what, text);
}
static void cutscene_tick(bool mainMenu, bool gameplay, bool quiet) {
    using namespace ct;
    const double now = now_s();
    {   // adb: setprop debug.mpvr.cutscenetest <mode>,<any new tag>  (0 all, 1 current level, 2 failed, 9 stop); a value seen at start is ignored
        static double tp; static bool primed; static char last[PROP_VALUE_MAX];
        if (now - tp > 1.0) {
            tp = now; char p[PROP_VALUE_MAX] = {0};
            __system_property_get(WARVR_PROP("cutscenetest"), p);
            if (!primed) { primed = true; strcpy(last, p); }
            else if (p[0] && strcmp(p, last)) {
                strcpy(last, p); const int m = atoi(p);
                LOG("MPVR_CUTSCENE_TEST_DEV64: adb request '%s'", p);
                if (m == 3) { const char* c = strchr(p, ','); wantMission.store(c ? atoi(c + 1) : -1); const char* d = c ? strchr(c + 1, ',') : nullptr; wantSkip.store(d ? atoi(d + 1) : 0); }
                if (m == 0 || m == 1 || m == 2 || m == 3 || m == 9) want.store(m);
            }
        }
    }
    const int w = want.exchange(-1);
    if (w == 9) { if (st != Idle) { report_line("STOPPED by the user"); export_report(); } st = Idle; return; }
    if (w >= 0 && st == Idle) {
        queue.clear(); qi = 0; int skipped = 0;
        const int curMission = selected_map.load();
        for (int i = 0; i < kCutsceneCount; i++) {
            if (w == 1 && kCutscenes[i].mission != curMission) continue;
            if (w == 2 && status[i] == 1) continue;
            if (w == 3 && kCutscenes[i].mission != wantMission.load()) continue;
            if (w == 3 && skipped < wantSkip.load()) { ++skipped; continue; }
            queue.push_back(i);
        }
        char line[200]; snprintf(line, sizeof line, "==== RUN %s %d: %d scenes ====", w == 0 ? "ALL" : w == 1 ? "CURRENT LEVEL" : w == 3 ? "MISSION" : "FAILED", w == 3 ? wantMission.load() : -1, (int)queue.size());
        report_line(line);
        if (queue.empty()) return;
        sameLevel = false; runMode = w; runStart = now; st = NextScene;
    }
    switch (st) {
    case Idle: return;
    case NextScene:
        if (qi >= queue.size()) { char line[120]; snprintf(line, sizeof line, "==== RUN DONE in %.0f min ====", (now - runStart) / 60.0); report_line(line); export_report(); st = Idle; return; }
        cur = queue[qi]; t0 = now; usedAlt = false; attempts = 0; menuSince = 0;
        { std::lock_guard<std::mutex> g(mx); acc = Acc(); }
        // the next scene of the level already running starts without a reload (except for re-runs of failed scenes)
        if (gameplay && sameLevel && kCutscenes[cur].mission == lastMission) { st = Settle; quietSince = now; settleFrames = frames.load(); return; }
        st = gameplay ? ToMenu : ToStart;
        if (gameplay) request_menu();
        return;
    case ToMenu:   // the return to the menu must be over (its dispatch no longer pending) before the next start
        if (!(mainMenu && quiet)) menuSince = 0; else if (!menuSince) menuSince = now;
        if (menuSince && now - menuSince > 3.0) st = ToStart;
        else if (now - t0 > 90) finish_scene(5);
        return;
    case ToStart:
        if (!(mainMenu && quiet)) { if (now - t0 > 90) finish_scene(5); return; }
        if (request_start(kCutscenes[cur].mission)) { st = Loading; t0 = now; lastMission = kCutscenes[cur].mission; ++attempts; }
        else finish_scene(5);
        return;
    case Loading:
        if (gameplay) { st = Settle; quietSince = now; settleFrames = frames.load(); sameLevel = runMode != 2; }
        else if (error_code.load() && now - t0 > 3.0 && attempts < 4) { st = ToMenu; menuSince = now; t0 = now; }   // the start was rejected: settle, try again
        else if (now - t0 > 150) finish_scene(5);
        return;
    case Settle:   // the level must really be running (300 rendered frames, the load is over) and its own intro scene over: no cinema for 4 s
        if (cine.load() || frames.load() - settleFrames < 300) quietSince = now;
        if (now - quietSince > 4.0) { post_script(kCutscenes[cur].start, kCutscenes[cur].id); st = WaitCine; t0 = now; }
        else if (now - t0 > 180) finish_scene(4);
        return;
    case WaitCine:
        if (cine.load() || path.load()) { st = Running; t0 = now; quietSince = now; sawCinema = false; return; }
        if (now - t0 > 6.0 && !usedAlt && kCutscenes[cur].alt) { usedAlt = true; post_script(kCutscenes[cur].alt, kCutscenes[cur].id); t0 = now; }
        else if (now - t0 > 6.0) finish_scene(3);
        return;
    case Running: {
        if (cine.load()) sawCinema = true;
        if (cine.load() || path.load()) quietSince = now;
        Acc a; { std::lock_guard<std::mutex> g(mx); a = acc; }
        const bool deviation = a.maxD > 0.6 || a.maxShotYaw > 35.0;
        if (now - quietSince > 1.5) finish_scene(!sawCinema ? 6 : deviation ? 2 : 1);
        else if (now - t0 > 150) finish_scene(4);
        return;
    }
    default: return;
    }
}
#endif
#ifdef MPVR_DEV_PACKAGE
// MPVR_SAVESTATE_DEV92: the game's quick-save slot, saved / loaded with the game's own messages
static int quick_slot() {
    static void** inst = (void**)dlsym(g_lib, "_ZN26MaxPayne_SaveGameInterface11m_pInstanceE");
    static auto slot = (int (*)(const void*))dlsym(g_lib, "_ZNK26MaxPayne_SaveGameInterface16getQuickSaveSlotEv");
    return inst && *inst && slot ? slot(*inst) : -1;
}
bool dev_state(bool load) {
    const int q = quick_slot();
    if (q < 0) { LOG("MPVR_SAVESTATE_DEV92: no quick-save slot"); return false; }
    char msg[64]; snprintf(msg, sizeof msg, "X_ModeSwitch->S_%sGame( %d );", load ? "Load" : "Save", q);
    post_script(msg, load ? "LOAD STATE" : "SAVE STATE");
    LOG("MPVR_SAVESTATE_DEV92: %s slot %d", load ? "load" : "save", q);
    return true;
}
#endif
void install(){
    if(!isolated)return;
    parse=checked<decltype(parse)>("_ZN9X_Message26parseMessageWithSenderNameEPKcS1_");
    send=checked<decltype(send)>("_ZN14X_MessageQueue4sendER9X_MessageRK10X_ObjectIDPK23X_MessageLocalReceiversS7_");
    release=checked<decltype(release)>("_ZN9X_Message17freeParsedMessageEPS_");
    id_ctor=checked<decltype(id_ctor)>("_ZN10X_ObjectIDC1Ev");
    active=checked<decltype(active)>("_ZNK12X_ModeSwitch18getActiveBasicModeEv");
    next=checked<decltype(next)>("_ZNK12X_ModeSwitch16getNextBasicModeEv");
    focus=checked<decltype(focus)>("_ZNK12X_ModeSwitch21getModeWithInputFocusEv");
    exists=checked<decltype(exists)>("_ZN6R_File6existsEPKc");
    file=reinterpret_cast<void**>(dlsym(g_lib,"File"));
    const char* name="_ZN19MaxPayne_ModeSwitch6updateERK12X_TimeUpdatef";
    auto target=checked<void*>(name);
    const char* init_name="_ZN17MaxPayne_GameMode7receiveEPK29MaxPayne_GameModeMessage_Init";
    const char* switch_name="_ZN12X_ModeSwitch7receiveEPK26X_SystemMessage_ModeSwitch";
    void* init_target=checked<void*>(init_name);
    void* switch_target=checked<void*>(switch_name);
    bool ok=parse&&send&&release&&id_ctor&&active&&next&&focus&&exists&&file&&target&&
        hook_symbol_size(SO_NAME,name)>=16 && init_target && switch_target &&
        hook_symbol_size(SO_NAME,init_name)>=16 && hook_symbol_size(SO_NAME,switch_name)>=16 &&
        g_MovieCount && g_isInMenu && g_isInGame;
    if(ok)ok=hook_trampoline(init_target,reinterpret_cast<void*>(receive_init),reinterpret_cast<void**>(&original_init_receive));
    if(ok)ok=hook_trampoline(switch_target,reinterpret_cast<void*>(receive_switch),reinterpret_cast<void**>(&original_switch_receive));
    if(ok)ok=hook_trampoline(target,reinterpret_cast<void*>(update),reinterpret_cast<void**>(&original_update));
    ready.store(ok);LOG("MPVR_MISSION_DEV_002: native mode-update prototype %s; startup guard requires MovieCount_phase>4",ok?"READY FOR TEST":"UNAVAILABLE (API/prologue/state symbol/hook failure)");
}
}

namespace mission_dev { int current_index() { return selected_map.load(); } }   // DEV251
void mission_reload_slot(int slot){ mission_dev::s_reloadT1357.store(now_s()); mission_dev::s_reload863.store(slot); }   // DEV863 (char_editor.h)
