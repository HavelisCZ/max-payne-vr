// Portuguese text packs use Mobile-compatible English-slot archives. No original asset is modified.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>
namespace pt_pack {
static const char* active=nullptr;
static uint32_t word(const uint8_t* p) {uint32_t n;memcpy(&n,p,4);return n;}
static uint32_t crc(const uint8_t* p,size_t n,uint32_t c=0) {
    static uint32_t table[256];static bool ready;
    if(!ready) {for(unsigned i=0;i<256;i++){uint32_t v=i;for(int k=0;k<8;k++)v=(v>>1)^((v&1)?0xedb88320:0);table[i]=v;}ready=true;}
    c=~c;for(size_t i=0;i<n;i++)c=table[(c^p[i])&255]^(c>>8);return ~c;
}
static void decrypt(std::vector<uint8_t>& b,int32_t seed) {
    if(!seed)seed=1;unsigned key=18;
    for(size_t i=0;i<b.size();i++) {
        // int64 avoids overflow for a malformed seed.
        int64_t q=int64_t(seed)/177;
        seed=int32_t(-2*q+171*(int64_t(seed)-q*177));unsigned n=i%5,v=b[i];
        b[i]=uint8_t((((v<<n)|(v>>(8-n)))^key)+seed);key=(key+6)&255;
    }
}
static bool validate_file(FILE* f,uint64_t length) {
    uint8_t prefix[8];if(length<44 || fread(prefix,1,8,f)!=8 || memcmp(prefix,"RAS\0",4))return false;
    std::vector<uint8_t> h(36);if(fread(h.data(),1,36,f)!=36)return false;
    const int32_t seed=int32_t(word(prefix+4));decrypt(h,seed);
    const uint32_t count=word(h.data()),folders=word(h.data()+4),fs=word(h.data()+8),ds=word(h.data()+12);
    float version;memcpy(&version,h.data()+16,4);
    if(!(version>1.199f && version<1.201f) || word(h.data()+32)!=3 || !count || !folders ||
       count>100000 || folders>100000 || fs>32*1024*1024 || ds>32*1024*1024 || uint64_t(44)+fs+ds>length)return false;
    uint8_t header[44];memcpy(header,prefix,8);memcpy(header+8,h.data(),36);memset(header+28,0,4);
    if(crc(header,44)!=word(h.data()+20))return false;
    std::vector<uint8_t> ft(fs),dt(ds);
    if(fread(ft.data(),1,fs,f)!=fs || fread(dt.data(),1,ds,f)!=ds)return false;
    decrypt(ft,seed);decrypt(dt,seed);
    if(crc(ft.data(),fs)!=word(h.data()+24) || crc(dt.data(),ds)!=word(h.data()+28))return false;
    size_t p=0;
    for(uint32_t i=0;i<folders;i++) {
        while(p<dt.size() && dt[p])p++;
        if(p==dt.size() || dt.size()-p<17)return false;p+=17;
    }
    if(p!=dt.size())return false;
    p=0;uint64_t off=uint64_t(44)+fs+ds;
    for(uint32_t i=0;i<count;i++) {
        while(p<ft.size() && ft[p])p++;
        if(p==ft.size() || ft.size()-p-1<40)return false;p++;
        const uint32_t size=word(ft.data()+p),packed=word(ft.data()+p+4),expected=word(ft.data()+p+8),folder=word(ft.data()+p+12);
        p+=40;
        if(folder>=folders || off+packed>length || size>64*1024*1024 || packed>64*1024*1024)return false;
        std::vector<uint8_t> b(packed);if(fread(b.data(),1,packed,f)!=packed)return false;off+=packed;
        if(packed==size) {if(expected && crc(b.data(),b.size())!=expected)return false;continue;}
        if(packed<12 || memcmp(b.data(),"RA->",4) || word(b.data()+4)!=size || word(b.data()+8)!=packed-12)return false;
        // Check decompression bounds and the native file CRC before mounting the pack.
        uint8_t ring[4096]={};size_t rp=4096-18,at=12,out=0;uint32_t checksum=0;
        while(at<b.size() && out<size) {
            unsigned flags=b[at++];
            for(int bit=0;bit<8 && out<size;bit++) {
                if(flags&(1u<<bit)) {
                    if(at>=b.size())return false;
                    uint8_t v=b[at++];ring[rp]=v;rp=(rp+1)&4095;out++;checksum=crc(&v,1,checksum);
                } else {
                    if(b.size()-at<2)return false;unsigned a=b[at++],z=b[at++],idx=a|((z&240)<<4),n=(z&15)+3;
                    if(n>size-out)return false;
                    for(unsigned j=0;j<n;j++){uint8_t v=ring[(idx+j)&4095];ring[rp]=v;rp=(rp+1)&4095;out++;checksum=crc(&v,1,checksum);}
                }
            }
        }
        if(out!=size || at!=b.size() || (expected && checksum!=expected))return false;
    }
    return p==ft.size() && off==length;
}
static bool available(const char* root,const char* code) {
    const std::string path=std::string(root)+"/localization/"+code+"/x_english.ras";
    struct stat st;if(stat(path.c_str(),&st) || !S_ISREG(st.st_mode) || st.st_size<44 || st.st_size>512*1024*1024)return false;
    struct Cache {std::string path;off_t size=0;time_t modified=0,changed=0;bool valid=false;};
    static Cache cache[3];auto& c=cache[!strcmp(code,"pt-BR")?1:!strcmp(code,"cs-CZ")?2:0];   /* MPVR_CZ_INSTALLER_DEV1451 */
    if(c.path==path && c.size==st.st_size && c.modified==st.st_mtime && c.changed==st.st_ctime)return c.valid;
    FILE* f=fopen(path.c_str(),"rb");bool valid=f && validate_file(f,st.st_size);if(f)fclose(f);
    c.path=path;c.size=st.st_size;c.modified=st.st_mtime;c.changed=st.st_ctime;c.valid=valid;return valid;
}
}
