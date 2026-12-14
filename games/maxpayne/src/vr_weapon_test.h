#pragma once
// MPVR_CZ_V18_9_14_TEST_WEAPON_MENU_20261019
// MPVR_CZ_V18_9_15_DEFERRED_WEAPON_SELECTION_20261019
// Optional TEST ZBRANI page. Uses the exact, exported 64-bit Max Payne
// inventory functions verified against the user's own libMaxPayne.so.
// Does NOT alter the game library, hands, watches, aiming, or controls.
#include <dlfcn.h>
#include <stdint.h>
#include "internal.h"
void holster_reset_slots();   // MPVR_CHEAT_SLOTS_0910 (holsters.cpp)
namespace vr_weapon_test {
struct Weapon {const char* name; const char* label;};
static constexpr Weapon weapons[] = {
    {"beretta",       "BERETTA"},
    {"berettadual",   "DUAL BERETTAS"},
    {"deserteagle",   "DESERT EAGLE"},
    {"sawedshotgun",  "SAWED-OFF SHOTGUN"},
    {"pumpshotgun",  "PUMP SHOTGUN"},
    {"jackhammer",    "JACKHAMMER"},
    {"ingram",        "INGRAM"},
    {"ingramdual",    "DUAL INGRAMS"},
    {"mp5",           "COLT COMMANDO"},
    {"sniper",        "SNIPER RIFLE"},
    {"m79",           "M79"},
    {"grenade",       "GRENADES"},
    {"molotov",       "MOLOTOVS"},
};

// The options panel opens the original game's PAUSE menu, which means
// direct inventory changes at select-time can be ignored or reset.
// Queue the selected weapon and apply it only after returning to gameplay.
struct Api {
    void* (*characterArsenal)(const void*)=nullptr;
    int (*weaponId)(const void*,const char*)=nullptr;
    void* (*weaponInventory)(void*,int)=nullptr;
    void (*gunAvailable)(void*,int,bool)=nullptr;
    void (*addAmmo)(void*,int,int)=nullptr;
    void (*charEquip)(void*,int)=nullptr;
    void* (*characterProps)(void*)=nullptr;
    void (*propCurrent)(void*,int)=nullptr;
    void (*propNext)(void*,int)=nullptr;
    void (*propSelected)(void*,int)=nullptr;
    void (*propChanged)(void*,bool)=nullptr;
    void (*refreshWeaponProperties)(void*)=nullptr;
    bool initialized=false;
};
static Api& api(){
    static Api a;
    if(a.initialized || !g_lib)return a;
    a.initialized=true;
    a.characterArsenal=(void*(*)(const void*))dlsym(g_lib,"_ZNK11X_Character16getWeaponArsenalEv");
    a.weaponId=(int(*)(const void*,const char*))dlsym(g_lib,"_ZNK15X_WeaponArsenal17getWeaponIDByNameEPKc");
    a.weaponInventory=(void*(*)(void*,int))dlsym(g_lib,"_ZN15X_WeaponArsenal21accessWeaponInventoryEi");
    a.gunAvailable=(void(*)(void*,int,bool))dlsym(g_lib,"_ZN17X_WeaponInventory15setGunAvailableEib");
    a.addAmmo=(void(*)(void*,int,int))dlsym(g_lib,"_ZN15X_WeaponArsenal7addAmmoEii");
    a.charEquip=(void(*)(void*,int))dlsym(g_lib,"_ZN11X_Character15setActiveWeaponEi");
    a.characterProps=(void*(*)(void*))dlsym(g_lib,"_ZN11X_Character25accessCharacterPropertiesEv");
    a.propCurrent=(void(*)(void*,int))dlsym(g_lib,"_ZN21X_CharacterProperties16setCurrentWeaponEi");
    a.propNext=(void(*)(void*,int))dlsym(g_lib,"_ZN21X_CharacterProperties13setNextWeaponEi");
    a.propSelected=(void(*)(void*,int))dlsym(g_lib,"_ZN21X_CharacterProperties19setSelectedWeaponIDEi");
    a.propChanged=(void(*)(void*,bool))dlsym(g_lib,"_ZN21X_CharacterProperties16setWeaponChangedEb");
    a.refreshWeaponProperties=(void(*)(void*))dlsym(g_lib,"_ZN11X_Character40updateCharacterWeaponDependentPropertiesEv");
    LOG("MPVR_CZ_V18_9_14_TEST_WEAPON_MENU_20261019: inventory API %s",
        (a.characterArsenal && a.weaponId && a.weaponInventory && a.gunAvailable && a.addAmmo) ? "OK" : "MISSING");
    return a;
}
static bool grant_one(Api& a,void* arsenal,const char* name,int* grantedId){
    int id=a.weaponId(arsenal,name);
    if(id<0 || id>128){LOG("Weapon test: unknown weapon '%s' (id=%d)",name,id);return false;}
    void* inventory=a.weaponInventory(arsenal,id);
    if(!inventory){LOG("Weapon test: unavailable inventory for %s id=%d",name,id);return false;}
    // Exact sequence used by X_Character::receive(PickupWeapon):
    // accessWeaponInventory(id); setGunAvailable(id,true).
    a.gunAvailable(inventory,id,true);
    a.addAmmo(arsenal,id,180);
    if(grantedId)*grantedId=id;
    LOG("Weapon test: granted %s (weapon ID %d)",name,id);
    return true;
}
static void equip(Api& a,void* character,int id){
    // Equivalent to the game's normal character weapon-switch workflow.
    // If its full API is not exported, leave inventory intact and let the
    // game's own weapon selector handle equipment.
    if(!a.charEquip || !a.characterProps || !a.propCurrent || !a.propNext ||
       !a.propSelected || !a.propChanged || !a.refreshWeaponProperties)return;
    a.charEquip(character,id);
    void* props=a.characterProps(character);
    if(!props)return;
    a.propCurrent(props,id);
    a.propNext(props,id);
    a.propSelected(props,id);
    a.propChanged(props,true);
    a.refreshWeaponProperties(character);
}
// choice == 0: all; choice == 1..13: a single selected weapon.
static bool grant(int choice){
    if(!g_lib || !g_isInGame || !*g_isInGame){
        LOG("Weapon test: requires a loaded level");return false;
    }
    void* player=(void*)player_now();
    if(!player){LOG("Weapon test: no live player character");return false;}
    Api& a=api();
    if(!a.characterArsenal || !a.weaponId || !a.weaponInventory ||
       !a.gunAvailable || !a.addAmmo)return false;
    void* arsenal=a.characterArsenal(player);
    if(!arsenal)return false;
    constexpr int COUNT=sizeof(weapons)/sizeof(weapons[0]);
    if(choice<0 || choice>COUNT)return false;
    int equipId=-1;bool success=false;
    if(choice==0){
        for(int i=0;i<COUNT;++i){
            int id=-1;
            if(grant_one(a,arsenal,weapons[i].name,&id)){
                success=true;
                if(i==4)equipId=id; // Pump Shotgun for 2-hand grip testing
            }
        }
    }else{
        success=grant_one(a,arsenal,weapons[choice-1].name,&equipId);
    }
    if(success && equipId>=0)equip(a,player,equipId);
    return success;
}
// A selection is acknowledged immediately; only the latest choice is kept.
// The player's inventory is never modified on a menu callback.
extern int pending_choice;  // one shared instance, defined by the game.cpp patch
static void request(int choice){
    constexpr int COUNT=int(sizeof(weapons)/sizeof(weapons[0]));
    if(choice<0 || choice>COUNT)return;
    pending_choice=choice;
    LOG("MPVR_CZ_V18_9_15_DEFERRED_WEAPON_SELECTION_20261019: queued choice=%d",choice);
}
// Called from the regular game render callback, never from panel_input.
static void process_pending(){
    const int choice=pending_choice;
    if(choice<0 || !g_lib || !g_isInGame || !*g_isInGame ||
       (g_isInMenu && *g_isInMenu) || !player_now()) return;
    pending_choice=-1; // do not repeatedly add ammo if the grant fails
    const bool ok=grant(choice);
    LOG("MPVR weapon test: deferred choice %d %s",choice,ok?"GRANTED":"FAILED");
    if(ok){::holster_reset_slots();}   // MPVR_CHEAT_SLOTS_0910
}
} // namespace vr_weapon_test
