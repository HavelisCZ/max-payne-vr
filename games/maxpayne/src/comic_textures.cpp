#include "comic_textures.h"
#include "comic_manifest.h"
#include "runtime.h"
#include "sha256.h"
#include <android/asset_manager.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace comic_textures {
float requested=0.f;
static bool started=false,enabled=false,failed=false;
static const ComicAsset* find(const std::string& path){
    auto end=kComicAssets+sizeof(kComicAssets)/sizeof(kComicAssets[0]);
    auto p=std::lower_bound(kComicAssets,end,path,[](const ComicAsset& a,const std::string& b){return a.path<b;});
    return p!=end&&path==p->path?p:nullptr;
}
// MPVR_CZ_PACKS_DEV1450: the Czech comics are not in the APK: read from the pack the player put in (the launcher unpacks
// MaxPayneVR_Czech_Comics.zip into <game data>/localization/cs-CZ/mpvr_comic_cz/), every image still checked by its SHA-256.
static bool read_asset(const ComicAsset& a,std::vector<char>& bytes){
    const std::string name=std::string(g_root)+"/localization/cs-CZ/mpvr_comic_cz/"+a.path;
    FILE* f=fopen(name.c_str(),"rb");
    if(!f)return false;
    bytes.resize(a.size);
    const bool ok=fread(bytes.data(),1,a.size,f)==a.size&&fgetc(f)==EOF;
    fclose(f);
    if(!ok)return false;
    char hash[65];sha256_hex(reinterpret_cast<const uint8_t*>(bytes.data()),bytes.size(),hash);
    return !strcmp(hash,a.sha);
}
void start(){
    if(started)return;started=true;enabled=requested>.5f;
    // Called by settings_init only after load_game_library has finished data setup.
    // Reading the immutable APK also repairs missing/corrupt old external overrides:
    // they are no longer used. Hash every member to detect a broken APK, even OFF.
    std::vector<char> bytes;
    std::string fingerprint;
    for(const auto& a:kComicAssets){
        if(!read_asset(a,bytes)){if(!failed)LOG("MPVR_CZ_PACKS_DEV1450: Czech comics pack missing or incomplete (localization/cs-CZ/mpvr_comic_cz/%s): original comics",a.path);failed=true;break;}
        fingerprint+=a.path;fingerprint+='\n';fingerprint+=a.sha;fingerprint+='\n';
    }
    if(!failed){
        char hash[65];sha256_hex(reinterpret_cast<const uint8_t*>(fingerprint.data()),fingerprint.size(),hash);
        const std::string path=std::string(g_app->activity->externalDataPath)+"/mpvr_comic_cz.ready";
        char previous[66]={0};FILE* f=fopen(path.c_str(),"rb");
        if(f){size_t n=fread(previous,1,sizeof(previous)-1,f);if(ferror(f)||n!=64)previous[0]=0;fclose(f);}
        if(strcmp(previous,hash)&&!write_file_atomic(path.c_str(),hash,64))
            LOG("COMIC CZ readiness marker not saved; immutable APK remains usable");
    }
    LOG("MPVR_COMIC_APK_0958 MPVR_CZ_PACKS_DEV1450: comics from the pack: %s; verification %s",enabled?"ON at image load":"OFF / original images",failed?"FAILED / per-image original fallback":"OK");
}
bool wanted(){return enabled;}
bool pending(){return (requested>.5f)!=enabled;}
bool unavailable(){return failed;}
void hook_ready(bool ok){if(enabled&&!ok)failed=true;}
bool matches(const std::string& path){return enabled&&find(path);}
bool construct(void* image,const std::string& path,void (*decoder)(void*,int,char*,int),int format){
    if(!enabled||!decoder)return false;
    const ComicAsset* a=find(path);if(!a)return false;
    std::vector<char> bytes;
    if(!read_asset(*a,bytes)){failed=true;LOG("COMIC CZ invalid: %s; original retained",path.c_str());return false;}
    // Decoder may mutate its input. This buffer is never reused as a master copy.
    decoder(image,format,bytes.data(),static_cast<int>(bytes.size()));return true;
}
}
