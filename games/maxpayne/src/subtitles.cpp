#include "subtitles.h"
#include "settings.h"
#include "cz_font_bitmap.h"
#include "cz_subtitles_embedded.h"
#include "hook.h"
#include "identity.h"
#include "internal.h"
#include <android/log.h>
#include <GLES3/gl3.h>
#include <dlfcn.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <fstream>
#include <sys/stat.h>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

void mpvr_flashback_cue(const char* key);   // game.cpp (flashback_rec.h)
#define CZLOG(...) __android_log_print(ANDROID_LOG_INFO, WARVR_LOG_TAG, __VA_ARGS__)
namespace {
struct Cue { int begin, end; std::string text; };
struct Playing { std::string key; double at; unsigned seq; };
std::unordered_map<std::string,std::vector<Cue>> cues;
std::vector<Playing> playing;
std::mutex mutex;
unsigned serial=0;
GLuint tex=0,program=0,vao=0,vbo=0;
GLint uniTex=-1,uniColor=-1,uniShift=-1,uniSolid=-1;
const char* const audioSymbol="_Z15PlayOpenALSoundPKciiiiffPbRK17M_Vector3TemplateIfE";
// This is an exported AArch64 function from the exact English Max Payne Mobile 1.7 lib.
using AudioFn=int(*)(const char*,int,int,int,int,float,float,bool*,const void*);
AudioFn origAudio=nullptr;

double seconds(){using namespace std::chrono;return duration_cast<duration<double>>(steady_clock::now().time_since_epoch()).count();}
std::string key_of(const char* p){
    if(!p)return {};
    std::string s(p);
    if(s.size()>400)return {};
    auto off=s.find_last_of("/\\");if(off!=std::string::npos)s.erase(0,off+1);
    auto dot=s.find_last_of('.');if(dot!=std::string::npos)s.erase(dot);
    for(char& c:s){if(c>='A' && c<='Z')c=(char)(c-'A'+'a');}
    return s;
}
// MPVR v13: source-audio IDs for graphic novel (already translated inside speech balloons).
// Generated from the categorised script.  Sound names are lowercased and extensionless.
const std::unordered_set<std::string>& comic_sound_keys() {
    static const std::unordered_set<std::string> ids={
    "p1l0a_001",
    "p1l0a_003",
    "p1l0a_004",
    "p1l0a_005",
    "p1l0a_006",
    "p1l0a_007",
    "p1l0a_008",
    "p1l0a_009",
    "p1l0a_010",
    "p1l1a_002",
    "p1l1a_003",
    "p1l1a_004",
    "p1l1b_002",
    "p1l1b_003",
    "p1l1b_004",
    "p1l1b_005",
    "p1l2a_002",
    "p1l2a_003",
    "p1l2a_004",
    "p1l2a_005",
    "p1l2a_006",
    "p1l2a_007",
    "p1l2a_008",
    "p1l2a_008b",
    "p1l2a_009",
    "p1l2a_010",
    "p1l2a_011",
    "p1l2b_002",
    "p1l2b_003",
    "p1l2b_004",
    "p1l2b_005",
    "p1l2b_006",
    "p1l2b_007",
    "p1l2b_008",
    "p1l2b_009",
    "p1l3a_002",
    "p1l3a_003",
    "p1l3a_004",
    "p1l3a_005",
    "p1l3a_006",
    "p1l3a_007",
    "p1l3a_008",
    "p1l3b_002",
    "p1l3b_003",
    "p1l3b_004",
    "p1l3b_005",
    "p1l3b_006",
    "p1l3b_007",
    "p1l4a_002",
    "p1l4a_003",
    "p1l4a_004",
    "p1l4a_005",
    "p1l4a_006",
    "p1l4a_007",
    "p1l4a_008",
    "p1l5a_002",
    "p1l5a_003",
    "p1l5a_004",
    "p1l5a_005",
    "p1l5a_006",
    "p1l5a_007",
    "p1l5a_008",
    "p1l5a_009",
    "p1l5a_010",
    "p1l5a_011",
    "p1l5a_012",
    "p2l0a_002",
    "p2l0a_003",
    "p2l0a_004",
    "p2l0a_005",
    "p2l0a_006",
    "p2l0a_007",
    "p2l0a_008",
    "p2l0a_009",
    "p2l1a_002",
    "p2l1a_004",
    "p2l1a_005",
    "p2l1a_006",
    "p2l1a_007",
    "p2l1a_008",
    "p2l1a_009",
    "p2l1a_010",
    "p2l1a_011",
    "p2l1a_012",
    "p2l1a_013",
    "p2l2a_002",
    "p2l2a_003",
    "p2l2a_004",
    "p2l2a_005",
    "p2l2a_006",
    "p2l2a_007",
    "p2l2a_008",
    "p2l2a_009",
    "p2l2a_010",
    "p2l3a_002",
    "p2l3a_003",
    "p2l3a_004",
    "p2l3a_005",
    "p2l4a_002",
    "p2l4a_003",
    "p2l4a_004",
    "p2l4a_005",
    "p2l4a_006",
    "p2l4a_007",
    "p2l4a_008",
    "p2l4a_010",
    "p2l4a_011",
    "p2l4a_012",
    "p3l0a_002",
    "p3l0a_003",
    "p3l0a_004",
    "p3l1a_002",
    "p3l1a_003",
    "p3l1a_004",
    "p3l1a_005",
    "p3l1a_006",
    "p3l1a_007",
    "p3l1a_008",
    "p3l2a_002",
    "p3l2a_003",
    "p3l2a_004",
    "p3l2a_005",
    "p3l2a_006",
    "p3l2a_007",
    "p3l2a_008",
    "p3l2a_009",
    "p3l3a_002",
    "p3l3a_003",
    "p3l3a_004",
    "p3l3a_005",
    "p3l3a_006",
    "p3l3a_007",
    "p3l4a_002",
    "p3l4a_003",
    "p3l4a_004",
    "p3l4a_005",
    "p3l4a_006",
    "p3l4a_007",
    "p3l4a_008",
    "p3l5a_002",
    "p3l5a_003",
    "p3l5a_004",
    "p3l5a_005",
    "p3l5a_006",
    "p3l5a_007",
    "p3l5a_008",
    "p3l5a_009",
    "p3l5a_010",
    "p3l5b_002",
    "p3l5b_003",
    "p3l6a_002",
    "p3l6a_003",
    "p3l6a_004",
    "p3l6a_005",
    "p3l6a_006",
    "p3l6a_007",
    "p3l6a_008",
    "p3l6a_009",
    "p3l6a_010",
    "p3l7a_002",
    "p3l7a_003",
    "p3l7a_005",
    "p3l7a_006",
    "p3l7a_007",
    "p3l7a_008",
    };
    return ids;
}
bool is_comic_key(std::string key) {
    for(char& c:key) { if(c=='\\')c='/'; if(c>='A' && c<='Z')c=(char)(c-'A'+'a'); }
    // Original story folder is a reliable indicator when full paths are available.
    if(key.rfind("story/",0)==0 || key.find("/story/")!=std::string::npos)return true;
    auto slash=key.find_last_of('/');if(slash!=std::string::npos)key.erase(0,slash+1);
    auto dot=key.find_last_of('.');if(dot!=std::string::npos)key.erase(dot);
    return comic_sound_keys().count(key)!=0;
}

int audio_hook(const char* path,int a,int b,int c,int d,float e,float f,bool* g,const void* h){
    // Call the game first; keep its original return value and behavior.
    int r=origAudio(path,a,b,c,d,e,f,g,h);
    std::string key=key_of(path);
    if(is_comic_key(path ? path : "") || is_comic_key(key)) {
        // Guard against lingering captions from an earlier sound when a comic begins.
        std::lock_guard<std::mutex> guard(mutex);
        playing.clear();
        return r;
    }
    { std::lock_guard<std::mutex> guard(mutex); if(key.empty() || !cues.count(key))return r; }   // MPVR_LOC_DEV31: the cue set can be swapped from the menu
    double t=seconds();
    {
        std::lock_guard<std::mutex> guard(mutex);
        playing.erase(std::remove_if(playing.begin(),playing.end(),[&](const Playing& p){return p.key==key || t-p.at>180.;}),playing.end());
        playing.push_back({key,t,++serial});
        if(playing.size()>6)playing.erase(playing.begin());
    }
    CZLOG("CZ SUB: triggered %s (game handle %d)",key.c_str(),r);
    mpvr_flashback_cue(key.c_str());   // MPVR_FLASHBACK_REC_DEV57: cue timeline of a recording
    return r;
}
// MPVR_LOC_DEV31: subtitle language packs. <game data>/localization/<code>/subtitles.tsv (UTF-8: key TAB start ms TAB end ms TAB text, one cue per line).
// cs-CZ falls back to the built-in Czech transcript, so Czech works exactly as before even without the folder. A missing or broken pack shows no subtitles
// for that language and never stops the game; bad lines are skipped.
const char* const kLocCodes[]={"en-US","cs-CZ","pl-PL","de-DE","fr-FR","ru-RU","it-IT","es-ES","pt-PT","pt-BR"};
const char* const kLocNames[]={"ENGLISH","CESTINA","POLSKI","DEUTSCH","FRANCAIS","RUSSKIY","ITALIANO","ESPANOL","Português (Portugal)","Português (Brasil)"};
constexpr int kLocCount=10;
std::string gRoot;
int gLoadedLang=-1;
int parse_tsv(std::istream& f,std::unordered_map<std::string,std::vector<Cue>>& out,int& skippedComic,int& bad){
    std::string line;int count=0;skippedComic=0;bad=0;
    while(std::getline(f,line)){
        if(!line.empty() && line.back()=='\r')line.pop_back();
        if(line.size()>=3 && (unsigned char)line[0]==0xEF && (unsigned char)line[1]==0xBB && (unsigned char)line[2]==0xBF)line.erase(0,3);   // UTF-8 BOM
        if(line.empty() || line[0]=='#')continue;
        size_t a=line.find('\t');if(a==std::string::npos){++bad;continue;}
        size_t b=line.find('\t',a+1);if(b==std::string::npos){++bad;continue;}
        size_t c=line.find('\t',b+1);if(c==std::string::npos){++bad;continue;}
        std::string rawkey=line.substr(0,a);
        if(is_comic_key(rawkey)) {++skippedComic;continue;}
        std::string key=key_of(rawkey.c_str());
        int start=atoi(line.substr(a+1,b-a-1).c_str());int end=atoi(line.substr(b+1,c-b-1).c_str());
        if(end<=start || start<0 || end>180000 || key.empty()){++bad;continue;}
        std::string text=line.substr(c+1);if(text.empty() || text.size()>600){++bad;continue;}
        out[key].push_back({start,end,text});++count;
    }
    for(auto& e:out)std::sort(e.second.begin(),e.second.end(),[](const Cue& a,const Cue& b){return a.begin<b.begin;});
    return count;
}
std::string loc_file(int lang){return gRoot+"/localization/"+kLocCodes[lang]+"/subtitles.tsv";}
bool file_nonempty(const std::string& p){struct stat st;return stat(p.c_str(),&st)==0 && st.st_size>0;}
void load_bundled(){
    // Read only the versioned UTF-8 database embedded in libmpvr_host.so.
    // This works immediately after fresh install, including after app data deletion.
    std::istringstream f(kMpvrEmbeddedCzTsv);
    std::unordered_map<std::string,std::vector<Cue>> next;int skippedComic=0,bad=0;
    int count=parse_tsv(f,next,skippedComic,bad);
    {std::lock_guard<std::mutex> guard(mutex);cues.swap(next);playing.clear();}
    CZLOG("CZ SUB v15: bundled in APK: %d ingame segments / %zu keys, rejected %d comic segments",count,cues.size(),skippedComic);
}
// The folders a user fills: created once with a short README; the Czech transcript is written out as cs-CZ/subtitles.tsv (an example and a copy to edit).
void prepare_localization_folders(){
    if(gRoot.empty())return;
    std::string base=gRoot+"/localization";
    mkdir(base.c_str(),0775);
    for(int i=1;i<kLocCount;i++){
        std::string dir=base+"/"+kLocCodes[i];
        mkdir(dir.c_str(),0775);
        std::string readme=dir+"/README.txt";
        struct stat st;
        if(i>=8){std::string path=dir+"/README_GAME.txt";if(stat(path.c_str(),&st)!=0){std::ofstream r(path);r<<"PT-PT and PT-BR are separate. Add subtitles.tsv for the VR caption overlay. For translated native game text/comics use a compatible Mobile RAS 1.2/3 English-slot pack named x_english.ras in this folder and choose GAME LANGUAGE (restart required). Original English voice files remain in use. No Portuguese game text, subtitles or dub is bundled or downloaded.\n";}}
        if(stat(readme.c_str(),&st)!=0){
            std::ofstream r(readme);
            r<<"Max Payne VR - "<<kLocCodes[i]<<" ("<<kLocNames[i]<<")\n"
               "subtitles.tsv: UTF-8 text, one subtitle per line: sound name<TAB>start ms<TAB>end ms<TAB>text\n"
               "(the same format as ../cs-CZ/subtitles.tsv). Choose the language in the VR menu: LANGUAGE > SUBTITLE LANGUAGE.\n"
               "Game voices and texts of the game's own languages (FR, ES, IT, RU, DE): put x_<language>.ras and MaxPayneSounds<Language>v2.msf\n"
               "from your own Max Payne Mobile copy here and choose LANGUAGE > GAME LANGUAGE (applies after a restart).\n";
            if(i>=8)r<<"PT-PT and PT-BR are separate. Add subtitles.tsv for the VR caption overlay. For translated native game text/comics use a compatible Mobile RAS 1.2/3 English-slot pack named x_english.ras in this folder and choose GAME LANGUAGE (restart required). Original English voice files remain in use. No Portuguese game text, subtitles or dub is bundled or downloaded.\n";
        }
    }
    {   // MPVR_LOC_DEV31: short guides for the folders players fill (written once)
        struct stat st;
        std::string g=base+"/README.txt";
        if(stat(g.c_str(),&st)!=0){std::ofstream r(g);r<<"Max Payne VR - localization\nOne folder per language (cs-CZ, pl-PL, de-DE, fr-FR, ru-RU, it-IT, es-ES, pt-PT, pt-BR), see README.txt inside.\n"
            "subtitles.tsv = subtitles (VR menu: LANGUAGE > SUBTITLE LANGUAGE, at once).\nx_<language>.ras + MaxPayneSounds<Language>v2.msf = game texts and voices (LANGUAGE > GAME LANGUAGE, after a restart).\n";}
        std::string md=gRoot+"/music";mkdir(md.c_str(),0775);
        std::string m=md+"/README.txt";
        if(stat(m.c_str(),&st)!=0){std::ofstream r(m);r<<"Max Payne VR - Discman music\nCopy your MP3 files into this folder. In the game: grab the Discman from the belt, L3 = play / pause, X and Y = change the track.\n"
            "VR menu MODS: MUSIC (DISCMAN) on/off, volume and the current track.\n";}
    }
    std::string cz=loc_file(1);
    if(kMpvrEmbeddedCzTsv[0] && !file_nonempty(cz)){
        std::string tmp=cz+".part";
        {std::ofstream o(tmp,std::ios::binary);o<<"# Max Payne VR - cesky preklad (HaveliSkywalker). key<TAB>start ms<TAB>end ms<TAB>text, UTF-8\n"<<kMpvrEmbeddedCzTsv;}
        if(rename(tmp.c_str(),cz.c_str())!=0)remove(tmp.c_str());
    }
}
} // namespace
float g_subLanguage=1.f;   // MPVR_LOC_DEV31: SUBTITLE LANGUAGE (index into kLocCodes), CESTINA by default
const char* g_subLanguageNames[10];
int g_subLanguageCount=10;
void subtitles_refresh_languages(){   // menu names: a language without its pack says so
    static std::string names[kLocCount];
    for(int i=0;i<kLocCount;i++){
        names[i]=kLocNames[i];
        if(!file_nonempty(loc_file(i)))names[i]+=i>=8?" (SEM PACOTE)":" (NENI)";
        g_subLanguageNames[i]=names[i].c_str();
    }
}
extern float g_gameLanguage;
void subtitles_apply_language(){
    int lang=(int)(g_subLanguage+.5f);if(lang<0||lang>=kLocCount)lang=1;
    if(lang==0&&g_gameLanguage>8.5f)lang=1;   /* MPVR_CZECH_1117: GAME LANGUAGE = CESTINA: the Czech subtitles with it */
    if(lang==gLoadedLang)return;
    gLoadedLang=lang;
    std::unordered_map<std::string,std::vector<Cue>> next;int skipped=0,bad=0,count=0;
    std::string path=loc_file(lang);
    if(file_nonempty(path)){
        std::ifstream f(path,std::ios::binary);
        if(f)count=parse_tsv(f,next,skipped,bad);
    }
    if(count>0){
        {std::lock_guard<std::mutex> guard(mutex);cues.swap(next);playing.clear();}
        CZLOG("MPVR_LOC_DEV31: subtitles %s from %s: %d segments, %d bad lines skipped",kLocCodes[lang],path.c_str(),count,bad);
    }else if(lang==1 && kMpvrEmbeddedCzTsv[0]){
        load_bundled();
        CZLOG("MPVR_LOC_DEV31: subtitles cs-CZ built in");
    }else{
        {std::lock_guard<std::mutex> guard(mutex);cues.clear();playing.clear();}
        CZLOG("MPVR_LOC_DEV31: subtitles %s: no pack (%s), none shown",kLocCodes[lang],path.c_str());
    }
}
namespace {
GLuint shader(GLenum type,const char* source){
    GLuint s=glCreateShader(type);glShaderSource(s,1,&source,nullptr);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){char err[512]={0};glGetShaderInfoLog(s,sizeof err,nullptr,err);CZLOG("CZ SUB shader error: %s",err);glDeleteShader(s);return 0;}
    return s;
}
void gl_init(){
    if(program)return;
    // Unpack rasterized Czech glyph alpha bitmap; a font file is NOT installed.
    CZLOG("%s: the subtitle font is DejaVu Sans", kCzFontDejaVu1477);
    std::vector<unsigned char> atlas(kCzFontGray, kCzFontGray + (size_t)kCzAtlasWidth*kCzAtlasHeight);
    GLint prevTex=0, prevUnpack=4;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&prevTex);
    glGetIntegerv(GL_UNPACK_ALIGNMENT,&prevUnpack);
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,kCzAtlasWidth,kCzAtlasHeight,0,GL_RED,GL_UNSIGNED_BYTE,atlas.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D,(GLuint)prevTex);glPixelStorei(GL_UNPACK_ALIGNMENT,prevUnpack);
    const char* vs="#version 300 es\nlayout(location=0) in vec2 a; layout(location=1) in vec2 b; uniform vec2 shift; out vec2 uv; void main(){gl_Position=vec4(a+shift,0.,1.);uv=b;}\n";
    const char* fs="#version 300 es\nprecision mediump float; in vec2 uv; uniform sampler2D atlas; uniform vec4 col; uniform float solid; out vec4 frag; void main(){float v=mix(texture(atlas,uv).r,1.0,solid)*col.a; frag=vec4(col.rgb*v,v);}\n";
    GLuint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);
    if(!v||!f)return;
    program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glLinkProgram(program);
    glDeleteShader(v);glDeleteShader(f);GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok){CZLOG("CZ SUB: shader program link failed");glDeleteProgram(program);program=0;return;}
    uniTex=glGetUniformLocation(program,"atlas");uniColor=glGetUniformLocation(program,"col");uniShift=glGetUniformLocation(program,"shift");uniSolid=glGetUniformLocation(program,"solid");
    GLint prevVao=0, prevArray=0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&prevVao);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&prevArray);
    glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(float),(void*)0);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,4*sizeof(float),(void*)(2*sizeof(float)));
    glBindVertexArray((GLuint)prevVao);glBindBuffer(GL_ARRAY_BUFFER,(GLuint)prevArray);
}
int codepoint(const std::string& str,size_t& i){
    unsigned char c=(unsigned char)str[i++]; if(c<128)return c;
    int cp=0,n=0;if((c&0xe0)==0xc0){cp=c&31;n=1;}else if((c&0xf0)==0xe0){cp=c&15;n=2;}else if((c&0xf8)==0xf0){cp=c&7;n=3;}else return '?';
    while(n-- && i<str.size()){unsigned char b=(unsigned char)str[i++];if((b&0xc0)!=0x80)return '?';cp=(cp<<6)|(b&63);}return cp;
}
int glyph(int cp){for(int i=0;i<kCzGlyphCount;i++)if(kCzCodepoints[i]==cp)return i;return '?'-32;}
float width_of(const std::string& s,float scale){float w=0;for(size_t i=0;i<s.size();)w+=kCzAdvance[glyph(codepoint(s,i))]*scale;return w;}
std::vector<std::string> split_lines(const std::string& text,float maxWidth,float scale){
    std::vector<std::string> out;
    std::string line,word;
    auto commit=[&](){if(!line.empty()){out.push_back(line);line.clear();}};
    for(size_t i=0;i<=text.size();i++){
        char c=i<text.size()?text[i]:' ';
        if(c!=' ' && c!='\n' && c!='\r' && i!=text.size()){word+=c;continue;}
        if(!word.empty()){
            std::string newLine=line.empty()?word:line+" "+word;
            if(!line.empty() && width_of(newLine,scale)>maxWidth)commit();
            if(!line.empty())line+=' ';
            line+=word;word.clear();
        }
        if(c=='\n')commit();
    }
    commit();return out;
}
void append_quad(std::vector<float>& v,float x,float y,float w,float h,float u0,float v0,float u1,float v1,int screenW,int screenH){
    auto px=[&](float t){return 2.f*t/screenW-1.f;};auto py=[&](float t){return 2.f*t/screenH-1.f;};
    float a[]={px(x),py(y),u0,v1,px(x+w),py(y),u1,v1,px(x+w),py(y+h),u1,v0,
               px(x),py(y),u0,v1,px(x+w),py(y+h),u1,v0,px(x),py(y+h),u0,v0};
    v.insert(v.end(),a,a+24);
}
void render_text(const std::string& text,int w,int h,bool menuCredit=false){
    if(!program)gl_init();if(!program)return;
    // Larger, antialiased font for Quest 3; dynamically reduce for longer voice lines.
    // Credits are deliberately smaller than spoken captions and use the same verified Czech atlas.
    float scale=menuCredit ? std::max(.68f,std::min(1.02f,(float)h/950.f*.78f))
                           : std::max(1.012f,std::min(1.892f,(float)h/950.f*1.364f));
    float maxW=w*(menuCredit ? .60f : .88f);
    std::vector<std::string> lines;
    for(int tries=0;tries<12;tries++){
        lines=split_lines(text,maxW,scale);
        if(lines.size()<=2||scale<=.80f)break;
        scale*=.91f;
    }
    if(lines.empty())return;
    // No text is silently discarded: exceptionally long dialogue may occupy 3+ lines.
    int n=(int)lines.size();float lh=kCzCellHeight*scale;
    float bottom=(float)h*(menuCredit ? .038f : .095f);
    std::vector<float> quads;
    for(int l=0;l<n;l++){
        float x=menuCredit ? (float)w*.965f-width_of(lines[l],scale)
                           : ((float)w-width_of(lines[l],scale))/2.f;
        float y=bottom+(n-1-l)*lh;
        for(size_t i=0;i<lines[l].size();){
            int code=codepoint(lines[l],i),idx=glyph(code);
            if(code!=' '){
                int ix=idx%16,iy=idx/16;
                float u0=(float)(ix*kCzCellWidth)/kCzAtlasWidth,u1=(float)((ix+1)*kCzCellWidth)/kCzAtlasWidth;
                float v0=(float)(iy*kCzCellHeight)/kCzAtlasHeight,v1=(float)((iy+1)*kCzCellHeight)/kCzAtlasHeight;
                append_quad(quads,x,y,kCzCellWidth*scale,kCzCellHeight*scale,u0,v0,u1,v1,w,h);
            }
            x+=kCzAdvance[idx]*scale;
        }
    }
    if(quads.empty())return;
    // Translucent dark card, centered and sized to the longest subtitle line.
    float widest=0.f;
    for(const auto& line:lines)widest=std::max(widest,width_of(line,scale));
    const float padX=menuCredit ? std::max(9.f,scale*8.f) : std::max(18.f,scale*12.f);
    const float padY=menuCredit ? scale*4.f : scale*7.f;
    const float cardW=std::min((float)w,widest+padX*2.f);
    const float cardX=menuCredit ? (float)w*.965f-widest-padX : ((float)w-cardW)*0.5f;
    std::vector<float> backdrop;
    append_quad(backdrop,cardX,bottom-padY,cardW,n*lh+padY*2.f,0.f,0.f,0.f,0.f,w,h);
    GLint oldFbo=0,oldProgram=0,oldVao=0,oldArray=0,oldTex=0,oldActiveTex=0,oldViewport[4]={0};
    GLint srcRGB=0,dstRGB=0,srcA=0,dstA=0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING,&oldFbo);glGetIntegerv(GL_CURRENT_PROGRAM,&oldProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVao);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&oldArray);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&oldActiveTex);glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&oldTex);glGetIntegerv(GL_VIEWPORT,oldViewport);
    glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB);glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
    GLboolean blend=glIsEnabled(GL_BLEND),depth=glIsEnabled(GL_DEPTH_TEST),scissor=glIsEnabled(GL_SCISSOR_TEST),cull=glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    glViewport(0,0,w,h);glUseProgram(program);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);
    glUniform1i(uniTex,0);
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glUniform1f(uniSolid,1.f);
    glUniform2f(uniShift,0.f,0.f);glUniform4f(uniColor,0.f,0.f,0.f,menuCredit ? .43f : .67f);
    glBufferData(GL_ARRAY_BUFFER,backdrop.size()*sizeof(float),backdrop.data(),GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES,0,(GLsizei)(backdrop.size()/4)); // legibility card
    glUniform1f(uniSolid,0.f);
    glBufferData(GL_ARRAY_BUFFER,quads.size()*sizeof(float),quads.data(),GL_STREAM_DRAW);
    glUniform2f(uniShift,2.0f/(float)w,-2.0f/(float)h);
    glUniform4f(uniColor,0.f,0.f,0.f,.80f);
    glDrawArrays(GL_TRIANGLES,0,(GLsizei)(quads.size()/4)); // subtle shadow
    glUniform2f(uniShift,0.f,0.f);
    if(menuCredit)glUniform4f(uniColor,.90f,.88f,.81f,.93f);  // subtle parchment tint, suitable for noir menu
    else glUniform4f(uniColor,1.f,1.f,1.f,.98f);
    glDrawArrays(GL_TRIANGLES,0,(GLsizei)(quads.size()/4)); // smooth white text
    glBindBuffer(GL_ARRAY_BUFFER,(GLuint)oldArray);glBindVertexArray((GLuint)oldVao);
    glBindTexture(GL_TEXTURE_2D,(GLuint)oldTex);glActiveTexture((GLenum)oldActiveTex);glUseProgram((GLuint)oldProgram);
    glBlendFuncSeparate((GLenum)srcRGB,(GLenum)dstRGB,(GLenum)srcA,(GLenum)dstA);
    (blend?glEnable:glDisable)(GL_BLEND);(depth?glEnable:glDisable)(GL_DEPTH_TEST);
    (scissor?glEnable:glDisable)(GL_SCISSOR_TEST);(cull?glEnable:glDisable)(GL_CULL_FACE);
    glViewport(oldViewport[0],oldViewport[1],oldViewport[2],oldViewport[3]);glBindFramebuffer(GL_FRAMEBUFFER,(GLuint)oldFbo);
}
} // namespace
extern "C" __attribute__((used,visibility("default"))) const char mpvr_cz_build_marker_v15[]="MPVR_CZ_V15_EMBEDDED_5023B852F9AF84E8";
void subtitles_init(const char* root,void* lib){
    CZLOG("CZ SUB: runtime v15 bundled subtitles marker %s",mpvr_cz_build_marker_v15);
    gRoot=root?root:"";
    prepare_localization_folders();   // MPVR_LOC_DEV31
    subtitles_refresh_languages();
    subtitles_apply_language();
    void* fn=dlsym(lib,audioSymbol);
    if(!fn){CZLOG("CZ SUB: game lacks PlayOpenALSound symbol");return;}
    bool ok=hook_trampoline(fn,(void*)audio_hook,(void**)&origAudio);
    CZLOG("CZ SUB: sound hook %s at %p",ok?"installed":"FAILED",fn);
}
void subtitles_draw(GLuint target,int w,int h){
    if(w<=0||h<=0)return;
    // Main menu, not pause, comic, or gameplay. These are the MPVR game-state flags.
    // Draw before testing origAudio, because the credit should also work if speech hook fails.
    if(g_isInMenu && *g_isInMenu && g_isInGame && !*g_isInGame){
        GLint previous=0;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previous);
        glBindFramebuffer(GL_FRAMEBUFFER,target);
        // MPVR_RELEASE_0900: the translator credit is no longer drawn here
        glBindFramebuffer(GL_FRAMEBUFFER,(GLuint)previous);
        return;
    }
    if(g_czechSubtitles <= 0.5f)return; // Keep credit above; audio tracking/timing always runs.
    if(!origAudio)return;
    double now=seconds();std::string s;unsigned latest=0;
    {
        std::lock_guard<std::mutex> guard(mutex);
        playing.erase(std::remove_if(playing.begin(),playing.end(),[&](const Playing& p){return now-p.at>180.;}),playing.end());
        for(const Playing& p:playing){
            const auto it=cues.find(p.key);if(it==cues.end())continue;
            int offset=(int)std::max(0.,(now-p.at)*1000.);
            for(const Cue& cue:it->second){if(offset>=cue.begin && offset<cue.end && p.seq>=latest){s=cue.text;latest=p.seq;break;}}
        }
    }
    if(!s.empty()){
        // The render is called while the source game FBO is bound, before host_game_frame_end composites it into VR.
        GLint previous=0;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previous);
        glBindFramebuffer(GL_FRAMEBUFFER,target);
        render_text(s,w,h);
        glBindFramebuffer(GL_FRAMEBUFFER,(GLuint)previous);
    }
}
