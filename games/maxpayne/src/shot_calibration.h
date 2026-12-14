// DEV564: per-weapon / hand angular calibration of the player's real projectiles.
#pragma once
#include <math.h>
namespace shot_cal {
constexpr int count = 9;
constexpr int ids[count] = {3,5,6,7,8,10,11,14,15};
inline int slot(int id) { for (int i=0;i<count;++i) if(ids[i]==id)return i; return -1; }
inline bool angles_valid(float pitch,float yaw) { return isfinite(pitch)&&isfinite(yaw)&&fabsf(pitch)<=45.f&&fabsf(yaw)<=45.f; }
// Rows are controller right/up/forward. Positive yaw moves the shot RIGHT;
// positive pitch moves it UP. Rotate the complete basis; spread stays native.
inline bool rotate(float* basis,float pitch,float yaw) {
    if(!angles_valid(pitch,yaw)||(pitch==0.f&&yaw==0.f))return false;
    const float a=yaw*0.017453292519943295f,b=pitch*0.017453292519943295f;
    const float ca=cosf(a),sa=sinf(a),cb=cosf(b),sb=sinf(b);
    float out[9];
    for(int k=0;k<3;++k){
        const float right=basis[k]*ca-basis[6+k]*sa;
        const float forward=basis[6+k]*ca+basis[k]*sa;
        out[k]=right;out[3+k]=basis[3+k]*cb-forward*sb;
        out[6+k]=forward*cb+basis[3+k]*sb;
    }
    for(int k=0;k<9;++k)basis[k]=out[k];
    return true;
}
}
extern float g_shotWeapon,g_shotHand,g_shotPitch,g_shotYaw,g_shotLineStart;
extern const char* const kShotWeaponNames[shot_cal::count];
extern const char* const kShotHandNames[2];
const char* shot_calibration_action(int action); // 0 select/open, 1 edit, 2 save, 3 reset selected hand
void shot_calibration_apply(int weaponIndex,int hand,float* basis);
#ifdef MPVR_SHOT_CAL_IMPLEMENTATION
float g_shotWeapon,g_shotHand,g_shotPitch,g_shotYaw,g_shotLineStart=50.f;
extern const char* const kShotWeaponNames[shot_cal::count]={"BERETTA","DESERT EAGLE","SAWED-OFF","PUMP SHOTGUN","INGRAM / MICRO UZI","MP5","JACKHAMMER / M1014","M79","SNIPER"};
extern const char* const kShotHandNames[2]={"RIGHT HAND","LEFT HAND"};
namespace shot_cal {
static float values[count][2][2]; // weapon, native hand (0 left / 1 right), pitch/yaw
static bool loaded;
static int selected(){return g_shotWeapon>=0.f&&g_shotWeapon<count?(int)g_shotWeapon:0;}
static int hand(){return g_shotHand>.5f?0:1;}
static void load(){
    if(loaded||!g_root[0])return;loaded=true;
    char path[600];snprintf(path,sizeof path,"%s/mpvr_shot_calibration.txt",g_root);
    FILE* f=fopen(path,"r");if(!f)return;
    char line[160];int version=0;
    if(!fgets(line,sizeof line,f)||sscanf(line,"MPVR_SHOT_CALIBRATION %d",&version)!=1||version!=1){fclose(f);return;}
    while(fgets(line,sizeof line,f)){
        int id,h;float p,y;
        if(sscanf(line,"%d %d %f %f",&id,&h,&p,&y)!=4)continue;
        const int n=slot(id);if(n<0||h<0||h>1||!angles_valid(p,y))continue;
        values[n][h][0]=p;values[n][h][1]=y;
    }
    fclose(f);
}
static bool save(){
    if(!g_root[0])return false;
    char path[600],temp[610];snprintf(path,sizeof path,"%s/mpvr_shot_calibration.txt",g_root);snprintf(temp,sizeof temp,"%s.tmp",path);
    FILE* f=fopen(temp,"w");if(!f)return false;
    fprintf(f,"MPVR_SHOT_CALIBRATION 1\n");
    for(int n=0;n<count;++n)for(int h=0;h<2;++h)fprintf(f,"%d %d %.3f %.3f\n",ids[n],h,values[n][h][0],values[n][h][1]);
    const bool ok=fflush(f)==0&&!ferror(f);const int closed=fclose(f);
    return ok&&closed==0&&rename(temp,path)==0;
}
}
const char* shot_calibration_action(int action){
    shot_cal::load();const int n=shot_cal::selected(),h=0;   /* DEV998: one for both hands */
    if(action==1){if(shot_cal::angles_valid(g_shotPitch,g_shotYaw)){for(int q=0;q<2;q++){shot_cal::values[n][q][0]=g_shotPitch;shot_cal::values[n][q][1]=g_shotYaw;}shot_cal::save();}return "SHOT ANGLE SAVED";}
    if(action==2)return shot_cal::save()?"SHOT ANGLES SAVED":"SHOT ANGLE SAVE FAILED";
    if(action==3){for(int q=0;q<2;q++)shot_cal::values[n][q][0]=shot_cal::values[n][q][1]=0.f;shot_cal::save();}
    g_shotPitch=shot_cal::values[n][h][0];g_shotYaw=shot_cal::values[n][h][1];
    return action==3?"SELECTED WEAPON / HAND RESET":"SHOT DIRECTION: DEGREES, + UP / RIGHT";
}
void shot_calibration_apply(int weaponIndex,int hand,float* basis){
    const int n=shot_cal::slot(weaponIndex==4?3:weaponIndex==9?8:weaponIndex);if(n<0||hand<0||hand>1)return;
    shot_cal::load();shot_cal::rotate(basis,shot_cal::values[n][hand][0],shot_cal::values[n][hand][1]);
}
#endif
