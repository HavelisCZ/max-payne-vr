#pragma once
#include <string>
namespace comic_textures {
extern float requested;
void start();
bool wanted();
bool pending();
bool unavailable();
void hook_ready(bool ok);
bool matches(const std::string& path);
bool construct(void* image,const std::string& path,void (*decoder)(void*,int,char*,int),int format);
}
