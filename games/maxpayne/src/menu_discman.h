// DEV51: grip state for the Discman in menus; independent of weapon inventory/holding.
#pragma once
namespace menu_discman {
struct State {
    int hand=-1, releaseFrames=0;
    bool active=false, previous[2]={false,false}, trackedBefore[2]={false,false};
    // Return +1 on take, -1 on return, 0 otherwise. Never takes a grip already down on menu entry.
    int update(bool tracking,bool enabled,bool allowTake,const bool valid[2],const bool grip[2],const bool near[2]) {
        int change=0;
        if(!active){active=true;previous[0]=grip[0];previous[1]=grip[1];trackedBefore[0]=valid[0];trackedBefore[1]=valid[1];}
        if(!tracking||!enabled){if(hand>=0)change=-1;hand=-1;releaseFrames=0;}
        else if(hand>=0) {
            releaseFrames=grip[hand]?0:releaseFrames+1;
            if(!valid[hand]||releaseFrames>=2){hand=-1;releaseFrames=0;change=-1;}
        } else if(allowTake) {
            for(int h=0;h<2;h++)if(valid[h]&&trackedBefore[h]&&grip[h]&&!previous[h]&&near[h]){hand=h;releaseFrames=0;change=1;break;}
        }
        previous[0]=grip[0];previous[1]=grip[1];trackedBefore[0]=valid[0];trackedBefore[1]=valid[1];return change;
    }
};
}
