#pragma once
#include <string>
#include <cstdlib>
#include <cmath>

// Exact saved Quest 3 DEV offsets, captured in quest_dev_settings_before.txt.
// Order: left hip, right hip, left chest, right chest, back; x/right,y/up,z/forward.
namespace holster_defaults {
static constexpr float offsets[6][3]={{0,0,0},{0,0,0},{0,-.15f,-.05f},{0,-.15f,-.05f},{0,0,0},{0,0,0}};
static const char* const keys[15]={
 "holsterlefthipx","holsterlefthipy","holsterlefthipz","holsterrighthipx","holsterrighthipy","holsterrighthipz",
 "holsterleftchestx","holsterleftchesty","holsterleftchestz","holsterrightchestx","holsterrightchesty","holsterrightchestz",
 "holsterbackx","holsterbacky","holsterbackz"};
static const char* const values[15]={"0","0","0","0","0","0","0","-0.15","-0.05","0","-0.15","-0.05","0","0","0"};
inline int key_index(const std::string& line){
 const auto eq=line.find('=');if(eq==std::string::npos)return -1;
 for(int k=0;k<15;++k)if(line.compare(0,eq,keys[k])==0)return k;
 return -1;
}
// Only the exact old all-zero calibration is eligible. Custom/incomplete or
// invalid files stay byte-identical. Caller backs up the original before writing.
inline bool upgrade_legacy(const std::string& raw,std::string& updated){
 bool found[15]={};
 for(size_t p=0;p<raw.size();){
  auto end=raw.find('\n',p);if(end==std::string::npos)end=raw.size();
  std::string line=raw.substr(p,end-p);int k=key_index(line);
  if(k>=0){const char* start=line.c_str()+line.find('=')+1;char* tail=nullptr;float value=std::strtof(start,&tail);
   if(tail==start||!std::isfinite(value)||value!=0)return false;
   while(*tail==' '||*tail=='\t'||*tail=='\r')++tail;if(*tail)return false;found[k]=true;
  }p=end==raw.size()?end:end+1;
 }
 for(bool present:found)if(!present)return false;
 updated.clear();
 for(size_t p=0;p<raw.size();){
  auto end=raw.find('\n',p);if(end==std::string::npos)end=raw.size();
  const std::string line=raw.substr(p,end-p);int k=key_index(line);
  if(k<0)updated+=line;
  else{updated+=keys[k];updated+='=';updated+=values[k];if(!line.empty()&&line.back()=='\r')updated+='\r';}
  if(end<raw.size())updated+='\n';p=end==raw.size()?end:end+1;
 }
 return true;
}
}
