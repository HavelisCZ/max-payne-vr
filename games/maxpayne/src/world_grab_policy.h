#pragma once
namespace world_grab {
struct Policy {
    bool initialized=false,previous[2]={false,false},ready[2]={false,false};
    double last=0;
    void frame(double now,bool active,const bool down[2],const bool tracked[2]){
        const bool resume=!initialized || now<last || now-last>.1;
        for(int h=0;h<2;h++){
            ready[h]=!resume && active && tracked[h] && down[h] && !previous[h];
            previous[h]=down[h];
        }
        initialized=true;last=now;
    }
    bool available(int hand,double now)const{
        return hand>=0 && hand<2 && ready[hand] && now>=last && now-last<.05;
    }
    void consume(int hand){if(hand>=0 && hand<2)ready[hand]=false;}
    void reset(){initialized=false;ready[0]=ready[1]=false;}
};
}
