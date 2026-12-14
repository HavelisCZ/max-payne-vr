#pragma once
// Shared by the development runtime and the executable WASM policy tests.
namespace mission_dev {
enum class Action { None, Start, Menu, ObservedGameplay, ObservedMenu, Rejected };
enum class Phase { Idle, WaitStart, SentStart, Gameplay, WaitMenu, SentMenu, Failed };
enum class Rejection { None, NotMainMenu, NotGameplay, TransitionPending, StateChanged, WaitTimeout, LoadTimeout };
// ApplicationTick handles startup phases 0..4 without running mode updates.
// MovieCount is that phase counter; normal menu/game updates use values >4.
inline bool startup_complete(int moviePhase){return moviePhase>4;}
struct Policy {
    Phase phase=Phase::Idle;
    int stable=0;
    double deadline=0;
    Rejection rejection=Rejection::None;
    void fail(){phase=Phase::Failed;stable=0;}
    Action tick(int command,bool mainMenu,bool gameplay,bool quiet,double now){
        rejection=Rejection::None;
        if(command==3 && (phase==Phase::WaitStart || phase==Phase::WaitMenu)){
            phase=Phase::Idle;stable=0;return Action::None;
        }
        if(command==1){
            if(!mainMenu){rejection=Rejection::NotMainMenu;return Action::Rejected;}
            if(phase==Phase::SentStart || phase==Phase::SentMenu){rejection=Rejection::TransitionPending;return Action::Rejected;}
            phase=Phase::WaitStart;stable=0;deadline=now+60;
        }
        if(command==2){
            if(!gameplay){rejection=Rejection::NotGameplay;return Action::Rejected;}
            if(phase==Phase::SentStart || phase==Phase::SentMenu){rejection=Rejection::TransitionPending;return Action::Rejected;}
            phase=Phase::WaitMenu;stable=0;deadline=now+60;
        }
        if(phase==Phase::WaitStart || phase==Phase::WaitMenu){
            bool correct=phase==Phase::WaitStart?mainMenu:gameplay;
            if(!correct || now>deadline){rejection=correct?Rejection::WaitTimeout:Rejection::StateChanged;fail();return Action::Rejected;}
            stable=quiet?stable+1:0;
            if(stable>=30){
                Action result=phase==Phase::WaitStart?Action::Start:Action::Menu;
                phase=phase==Phase::WaitStart?Phase::SentStart:Phase::SentMenu;
                stable=0;deadline=now+120;return result;
            }
        }else if(phase==Phase::SentStart || phase==Phase::SentMenu){
            if(now>deadline){rejection=Rejection::LoadTimeout;fail();return Action::Rejected;}
            bool arrived=phase==Phase::SentStart?gameplay:mainMenu;
            stable=arrived&&quiet?stable+1:0;
            if(stable>=30){
                bool play=phase==Phase::SentStart;phase=play?Phase::Gameplay:Phase::Idle;
                return play?Action::ObservedGameplay:Action::ObservedMenu;
            }
        }
        return Action::None;
    }
};
inline bool dev_path(const char* path){
    if(!path)return false;
#if defined(MPVR_DEV_PACKAGE) && !defined(MPVR_RELEASE)   /* MPVR_REL_PKG_1000 */
    const char suffix[]="/com.MPQ.HaveliSkywalker.dev/files";   // MPVR_CUTSCENE_TEST_DEV64: the DEV package's own storage
#else
    const char suffix[]="/com.MPQ.HaveliSkywalker/files";
#endif
    unsigned n=0,k=0;while(path[n])++n;while(suffix[k])++k;
    if(n<k)return false;
    for(unsigned i=0;i<k;++i)if(path[n-k+i]!=suffix[i])return false;
    return path[0]=='/';
}
}
