extern bool g_classic936;   /* DEV940 */
#include "menu_extensions.h"
#include "menu_i18n.h"
#include "mission_catalog.h"
#include "options.h"
#ifdef MPVR_MISSION_DEV_BUILD
#include "mission_dev.h"
#endif
#include <cassert>
extern void settings_dev_rows(bool visible);
extern float g_recCutscenes;   // flashback_rec.h (MPVR_FLASHBACK_REC_DEV57)
#include <initializer_list>
bool g_devMenuVisible = false;   // MPVR_DEVMENU_0900: developer rows shown (not saved)
extern float g_propPos[4][3],g_propRot[4][3];   // painkillers.h (MPVR_PROPS_DEV56)
extern float g_scopeOffX,g_scopeOffY,g_scopeScale,g_scopeZoom,g_scopeOffZ; extern float g_gsScopeOff[3];   /* MPVR_GS_SCOPE_DEV1387 */
extern float g_scopeBaseX,g_scopeBaseY,g_scopeBaseZ,g_scopeBaseScale,g_scopeBaseZoom;
#include <cstring>
#include <cstdlib>   // vr_scope.h (MPVR_SCOPE_CAL_09550)
#include <cstdio>
#include "runtime.h"
namespace menu_extensions {
static PanelItem* items;
static int first,languageFirst,missionFirst,mapFirst,warning,start,cancelRow,returnRow,last;
static int selected=0;
static int scopeFirst=-1,scopeReset=-1;
static int recRow=-1;   // MPVR_FLASHBACK_REC_DEV58
static int ctFirst=-1,ctAll=-1,ctExport=-1;   // MPVR_CUTSCENE_TEST_DEV64
static int ssRow=-1;   // MPVR_SAVESTATE_DEV92: SAVE STATE, LOAD STATE (the next row)
static constexpr int P_CT=31;
static int propFirst[4]={-1,-1,-1,-1},propSave[4]={-1,-1,-1,-1},propReset[4]={-1,-1,-1,-1};
static constexpr int P_LANG=20,P_MISSIONS=21,P_PART1=22,P_CONFIRM=25,P_SCOPE=26,P_PROPS=27;
static const char* languages[]={"ENGLISH","DEUTSCH","ESPAÑOL","ČEŠTINA","ITALIANO","FRANÇAIS","Português (Portugal)","Português (Brasil)"};
void add_rows(PanelItem* list,const char** keys,int begin,int capacity){
    items=list;first=begin;int i=begin;
    for(int k=0;k<capacity;++k){items[begin+k]={};items[begin+k].page=-1;keys[begin+k]=nullptr;}
    auto row=[&](const char* label,PanelKind kind,int page,int target=0){items[i]={label,kind,nullptr,0,0,0,nullptr,0,nullptr,page,target};return i++;};
    // The one new persistent key is appended after every old key. Submenu
    // navigation never edits its value; explicit language actions do.
    int lang=row("MENU_MENU_LANGUAGE",PANEL_SUBMENU,0,P_LANG);items[lang].value=&menu_i18n::requested;keys[lang]="menulanguage";
    languageFirst=i;for(const char* name:languages)row(name,PANEL_ACTION,P_LANG);
    row("BACK",PANEL_SUBMENU,P_LANG,0);
    missionFirst=row("MENU_MISSION_SELECT",PANEL_SUBMENU,0,P_MISSIONS);
    row("MENU_PART_I_THE_AMERICAN_DREAM",PANEL_SUBMENU,P_MISSIONS,P_PART1);
    row("MENU_PART_II_A_COLD_DAY_IN_HELL",PANEL_SUBMENU,P_MISSIONS,P_PART1+1);
    row("MENU_PART_III_A_BIT_CLOSER_TO_HEAVEN",PANEL_SUBMENU,P_MISSIONS,P_PART1+2);
    returnRow=row("MENU_RETURN_TO_GAME_MENU",PANEL_ACTION,P_MISSIONS);
    row("BACK",PANEL_SUBMENU,P_MISSIONS,0);
    mapFirst=i;for(const auto& map:kMissions)row(map.label,PANEL_ACTION,P_PART1+map.part-1);
    for(int part=0;part<3;++part)row("BACK",PANEL_SUBMENU,P_PART1+part,P_MISSIONS);
    warning=row("MENU_UNSAVED_PROGRESS_WILL_BE_LOST",PANEL_ACTION,P_CONFIRM);
    start=row("MENU_START_MISSION",PANEL_ACTION,P_CONFIRM);
    cancelRow=row("MENU_CANCEL",PANEL_ACTION,P_CONFIRM);
    // MPVR_SCOPE_CAL_09550: temporary developer page; its keys are appended after every older key.
    scopeFirst=row("SNIPER SCOPE CALIBRATION",PANEL_SUBMENU,0,P_SCOPE);
    auto number=[&](const char* label,float* v,float lo,float hi,float step,const char* key){int r=row(label,PANEL_NUMBER,P_SCOPE);items[r].value=v;items[r].min=lo;items[r].max=hi;items[r].step=step;keys[r]=key;};
    number("HORIZONTAL OFFSET CM (+ RIGHT)",&g_scopeOffX,-10.f,10.f,.25f,"scopecorrx");
    number("VERTICAL OFFSET CM (+ UP)",&g_scopeOffY,-10.f,10.f,.25f,"scopecorry");
    number("SCOPE SCALE",&g_scopeScale,.5f,2.f,.05f,"scopecorrscale");
    number("ZOOM",&g_scopeZoom,.5f,3.f,.05f,"scopecorrzoom");
    number("FORWARD OFFSET CM (+ FORWARD)",&g_scopeOffZ,-10.f,10.f,.5f,"scopecorrz");
    number("GAME SNIPER: LEFT / RIGHT CM (+ RIGHT)",&g_gsScopeOff[0],-10.f,10.f,.25f,"gsscopex");   /* MPVR_GS_SCOPE_DEV1387: the original sniper's own */
    number("GAME SNIPER: DOWN / UP CM (+ UP)",&g_gsScopeOff[1],-10.f,10.f,.25f,"gsscopey");
    number("GAME SNIPER: BACK / FORWARD CM (+ FORWARD)",&g_gsScopeOff[2],-10.f,10.f,.25f,"gsscopez");
    scopeReset=row("RESET SCOPE CALIBRATION",PANEL_ACTION,P_SCOPE);
    row("BACK",PANEL_SUBMENU,P_SCOPE,0);
    recRow=row("REC CUTSCENES 3D (DEV)",PANEL_TOGGLE,0);items[recRow].value=&g_recCutscenes;keys[recRow]="reccutscenes3d";   // MPVR_FLASHBACK_REC_DEV58: saved
    // MPVR_PROPS_DEV56: rest pose per prop in Max's house (cm / degrees in house coordinates), saved like every setting.
    // The painkiller keys are those of DEV 0.55, so its calibration is kept.
    {
        static const char* const pages[4]={"PAINKILLER CALIBRATION","WHISKEY CALIBRATION","GLASS CALIBRATION","PHOTO CALIBRATION"};
        static const char* const labels[6]={"POSITION X CM (LEFT/RIGHT)","POSITION Y CM (UP/DOWN)","POSITION Z CM (FORWARD/BACK)","ROTATION X DEG","ROTATION Y DEG","ROTATION Z DEG"};
        static const char* const propKeys[4][6]={{"painkillerx","painkillery","painkillerz","painkillerrx","painkillerry","painkillerrz"},
            {"whiskeyx","whiskeyy","whiskeyz","whiskeyrx","whiskeyry","whiskeyrz"},{"glassx","glassy","glassz","glassrx","glassry","glassrz"},{"photox","photoy","photoz","photorx","photory","photorz"}};
        for(int p=0;p<4;p++){
            propFirst[p]=row(pages[p],PANEL_SUBMENU,0,P_PROPS+p);
            for(int k=0;k<6;k++){int r=row(labels[k],PANEL_NUMBER,P_PROPS+p);items[r].value=k<3?&g_propPos[p][k]:&g_propRot[p][k-3];
                items[r].min=k<3?-6000.f:-180.f;items[r].max=k<3?6000.f:180.f;   /* DEV446: anywhere in the house */ items[r].step=k<3?.5f:5.f;keys[r]=propKeys[p][k];}
            propSave[p]=row("SAVE POSITION",PANEL_ACTION,P_PROPS+p);
            propReset[p]=row("RESET POSITION",PANEL_ACTION,P_PROPS+p);
            row("BACK",PANEL_SUBMENU,P_PROPS+p,0);
        }
    }
#ifdef MPVR_DEV_PACKAGE
    ssRow=row("LOAD STATE (DEV)",PANEL_ACTION,0);items[ssRow].leading=true;
    const int saveRow=row("SAVE STATE (DEV)",PANEL_ACTION,0);items[saveRow].leading=true;
#ifdef MPVR_RELEASE
    { items[ssRow].page = items[saveRow].page = -1; }   /* MPVR_MENU_SLIM_DEV1503: LOAD / SAVE STATE gone from the VR menu */
#else
    { static bool l1517; if (!l1517) { l1517 = true; LOG("MPVR_SAVESTATE_BACK_DEV1517: LOAD STATE / SAVE STATE (DEV) in the VR menu again"); } }
#endif
      /* DEV940: not in CLASSIC */ // DEV192: first main-menu actions, existing IDs remain stable
    ctFirst=row("CUTSCENE TESTING",PANEL_SUBMENU,0,P_CT);   // MPVR_CUTSCENE_TEST_DEV64
    ctAll=row("RUN ALL CUTSCENES",PANEL_ACTION,P_CT);
    row("RUN CURRENT LEVEL CUTSCENES",PANEL_ACTION,P_CT);
    row("RUN FAILED CUTSCENES",PANEL_ACTION,P_CT);
    row("STOP AUTO-TEST",PANEL_ACTION,P_CT);
    {int r=row("CAMERA DEBUG",PANEL_TOGGLE,P_CT);items[r].value=mission_dev::cutscene_test_debug();}
    ctExport=row("EXPORT TEST REPORT",PANEL_ACTION,P_CT);
    row("BACK",PANEL_SUBMENU,P_CT,0);
#endif
    for(int r:{missionFirst,scopeFirst,recRow,ctFirst})if(r>=0)items[r].page=-1;   // MPVR_DEVMENU_0900: hidden until 10 x R3
    last=i;assert(i<=begin+capacity);
#ifndef MPVR_MISSION_DEV_BUILD
    items[missionFirst].label="MENU_MISSION_SELECT_SAVE_ISOLATION_PENDING";
    items[start].label="MENU_START_MISSION_BLOCKED";
#endif
}
bool handle(int item){
    if(item<first||item>=last)return false;
#ifdef MPVR_DEV_PACKAGE
    if(ssRow>=0&&(item==ssRow||item==ssRow+1)){   // MPVR_SAVESTATE_DEV92
        const bool load=item==ssRow;
        options_close();
        panel_set_title(mission_dev::dev_state(load)?(load?"STATE LOADING":"STATE SAVED"):"NO QUICK-SAVE SLOT");
        return true;
    }
    if(ctFirst>=0&&item>ctFirst&&item<=ctExport){   // MPVR_CUTSCENE_TEST_DEV64
        const int k=item-ctAll;
        if(k<=2){mission_dev::cutscene_test_request(k);panel_set_title("CUTSCENE AUTO-TEST STARTED");options_close();}
        else if(k==3){mission_dev::cutscene_test_request(9);panel_set_title("CUTSCENE AUTO-TEST STOPPED");}
        else if(k==4)panel_set_title(*mission_dev::cutscene_test_debug()>0.5f?"CAMERA DEBUG ON":"CAMERA DEBUG OFF");
        else{mission_dev::cutscene_test_export();panel_set_title("REPORT EXPORTED: MPVR_CUTSCENE_SUMMARY.TXT");}
        return true;
    }
#endif
    if(item==recRow){LOG("MPVR_FLASHBACK_REC_DEV58: REC CUTSCENES 3D %s",g_recCutscenes>0.5f?"ON":"OFF");panel_set_title(g_recCutscenes>0.5f?"3D RECORDING ON - PLAY A STORY SCENE":"3D RECORDING OFF");return true;}
    for(int p=0;p<4;p++)if(item>propFirst[p]&&item<=propReset[p]){   // MPVR_PROPS_DEV56 (the options code saves right after this)
        static const char* const names[4]={"PAINKILLER","WHISKEY","GLASS","PHOTO"};
        if(item==propReset[p]){for(int k=0;k<3;k++)g_propPos[p][k]=g_propRot[p][k]=0.f;}
        static char title[96];snprintf(title,sizeof title,"%s%s %.1f %.1f %.1f CM  %.0f %.0f %.0f DEG",item==propSave[p]?"SAVED: ":"",names[p],
            g_propPos[p][0],g_propPos[p][1],g_propPos[p][2],g_propRot[p][0],g_propRot[p][1],g_propRot[p][2]);
        panel_set_title(title);LOG("MPVR_PROPS_DEV56: calibration %s",title);
        return true;
    }
    if(item>scopeFirst&&item<=scopeReset){
        if(item==scopeReset){g_scopeOffX=g_scopeOffY=g_scopeOffZ=0.f;g_scopeScale=g_scopeZoom=1.f;g_gsScopeOff[0]=g_gsScopeOff[1]=g_gsScopeOff[2]=0.f;}
        static char title[112];snprintf(title,sizeof title,"SCOPE X %.2f  Y %.2f  Z %.1f  SCALE %.2f  ZOOM %.2f",g_scopeOffX,g_scopeOffY,g_scopeOffZ,g_scopeScale,g_scopeZoom);
        panel_set_title(title);LOG("MPVR_SCOPE_CAL_09550: offsetX=%.2fcm offsetY=%.2fcm offsetZ=%.1fcm scale=%.2f zoom=%.2f",g_scopeOffX,g_scopeOffY,g_scopeOffZ,g_scopeScale,g_scopeZoom);
        return true;
    }
    if(item>=languageFirst&&item<languageFirst+int(sizeof(languages)/sizeof(languages[0]))){menu_i18n::requested=float(item-languageFirst);panel_set_title("MAX PAYNE VR  OPTIONS");return true;}
    if(item>=mapFirst&&item<mapFirst+int(kMissionCount)){
        selected=item-mapFirst;panel_set_title(kMissions[selected].label);panel_show_page(P_CONFIRM);return true;
    }
    if(item==cancelRow){
#ifdef MPVR_MISSION_DEV_BUILD
        mission_dev::cancel();
#endif
        panel_set_title("MAX PAYNE VR  OPTIONS");panel_show_page(P_MISSIONS);return true;
    }
    if(item==start||item==returnRow){
#ifdef MPVR_MISSION_DEV_BUILD
        bool queued=item==start?mission_dev::request_start(selected):mission_dev::request_menu();
        if(queued){panel_set_title("MENU_LOADING_MISSION");options_close();}
#else
        // Production must not reuse the .dev sandbox guard or touch campaign
        // data. Browsing is allowed; loading remains fail-closed until a full
        // in-package save/profile/statistics isolation test has passed.
        panel_set_title("MENU_MISSION_SANDBOX_UNAVAILABLE_START_BLOCKED");
#endif
        return true;
    }
    return true;
}
// MPVR_SCOPE_DEFAULT_09556: the first start of this version takes the saved calibration (old keys in mpvr_settings.txt)
// as the optic's base position and keeps it in mpvr_scope_default.txt; the menu corrections start at 0 (scale/zoom 1.00).
void scope_defaults(){
    char path[600];snprintf(path,sizeof path,"%s/mpvr_scope_default.txt",g_root);
    float v[5]={0.f,0.f,0.f,1.f,1.f};
    static const char* const names[5]={"x","y","z","scale","zoom"};
    static const char* const oldKeys[5]={"scopeoffsetx","scopeoffsety","scopeoffsetz","scopescale","scopezoom"};
    auto parse=[&](const char* file,const char* const* keys)->bool{
        FILE* f=fopen(file,"r");if(!f)return false;char line[160];
        while(fgets(line,sizeof line,f)){char* eq=strchr(line,'=');if(!eq)continue;*eq=0;
            for(int k=0;k<5;k++)if(!strcmp(line,keys[k])){float x=(float)atof(eq+1);if(x==x&&x>-100.f&&x<100.f)v[k]=x;}}
        fclose(f);return true;};
    if(!parse(path,names)){
        char settings[600];snprintf(settings,sizeof settings,"%s/mpvr_settings.txt",g_root);parse(settings,oldKeys);
        if(v[3]<.1f)v[3]=1.f;if(v[4]<.1f)v[4]=1.f;
        char text[200];int n=snprintf(text,sizeof text,"x=%g\ny=%g\nz=%g\nscale=%g\nzoom=%g\n",v[0],v[1],v[2],v[3],v[4]);
        LOG("MPVR_SCOPE_DEFAULT_09556: calibration taken over as default (%s): %s",write_file_atomic(path,text,(size_t)n)?"saved":"NOT SAVED",text);
    }
    if(v[3]<.1f)v[3]=1.f;if(v[4]<.1f)v[4]=1.f;
    g_scopeBaseX=v[0];g_scopeBaseY=v[1];g_scopeBaseZ=v[2];g_scopeBaseScale=v[3];g_scopeBaseZoom=v[4];
    LOG("MPVR_SCOPE_DEFAULT_09556: base x=%.2fcm y=%.2fcm z=%.1fcm scale=%.2f zoom=%.2f; menu x=%.2f y=%.2f z=%.1f scale=%.2f zoom=%.2f",
        v[0],v[1],v[2],v[3],v[4],g_scopeOffX,g_scopeOffY,g_scopeOffZ,g_scopeScale,g_scopeZoom);
}
// MPVR_DEVMENU_0900: developer rows hidden in the release; 10 x R3 in VR OPTIONS shows / hides them (not saved).
void set_dev_visible(bool v){
#ifdef MPVR_RELEASE
    v=false;   /* MPVR_REL_MENU_1000: no developer rows in the release */
#endif
    g_devMenuVisible=v;
    const int keep=panel_selected_item();
    settings_dev_rows(v);
    for(int r:{missionFirst,scopeFirst,recRow,ctFirst})if(r>=0)items[r].page=v?0:-1;
    panel_select_item(keep);   // the highlighted row stays the same row
    panel_set_title(v?"DEVELOPER ITEMS SHOWN":"DEVELOPER ITEMS HIDDEN");
    LOG("MPVR_DEVMENU_0900: developer rows %s",v?"shown":"hidden");
}
void refresh(){
#ifdef MPVR_MISSION_DEV_BUILD
    for(unsigned n=0;n<kMissionCount;++n)items[mapFirst+n].page=mission_dev::map_available(n)?P_PART1+kMissions[n].part-1:-1;
#endif
}
void poll(){
#ifdef MPVR_MISSION_DEV_BUILD
    static int previous=0;int error=mission_dev::last_error();
    if(error&&error!=previous){
        static const char* reasons[]={"MENU_MISSION_REQUEST_FAILED_SEE_DIAGNOSTIC_LOG","MENU_MISSION_MAP_MISSING_CHECK_ORIGINAL_OBB","MENU_MISSION_API_UNAVAILABLE_SEE_LOG","MENU_ENGINE_REJECTED_MISSION_SEE_LOG","MENU_START_A_MISSION_FROM_THE_GAME_MAIN_MENU","MENU_RETURN_REQUIRES_ACTIVE_GAMEPLAY","MENU_SAFE_STATE_WAIT_TIMED_OUT","MENU_MISSION_LOADING_TIMED_OUT","MENU_INVALID_MISSION_SELECTION"};
        options_open();panel_set_title(reasons[error>=0&&error<9?error:0]);
    }
    previous=error;
#endif
}
}
