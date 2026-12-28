// SPDX-License-Identifier: MIT
#pragma once
#include "words.h"
#include "resources.h"
#include <list>
#include <sstream>
namespace mis {
inline bool read_words(std::filesystem::path dll,std::vector<mis::Expected>& words){
 // Registration retains these labels across world changes.
 static std::list<std::string> owned;
 dll.concat(L".words");
 if(!session_input::regular(dll))return false;
 std::ifstream f(dll);
 std::string line;
 while(std::getline(f,line)){
  auto bar=line.find('|');
  if(bar==line.npos)return false;
  std::istringstream h(line.substr(0,bar));
  std::string type,name,domain;
  if(!(h>>type>>name)||line.find('\0')!=line.npos)return false;
  const bool page=type=="page_effect",local=page||type=="world_effect";
  if(!local&&type!="effect"&&type!="trigger"&&type!="text")return false;
  uint64_t mask=0;
  while(h>>domain){
   if(domain=="planet")mask|=2;
   else if(domain=="country")mask|=4;
   else if(domain=="fleet")mask|=64;
   else if(domain=="ship")mask|=8;
   else return false;
  }
  if(!mask||(local&&(mask&~uint64_t{6})))return false;
  const char* label=owned.emplace_back(name).c_str();
  const char* params=owned.emplace_back(line.substr(bar+1)).c_str();
  words.push_back({label,type=="trigger",mask,params,type=="text",local,page});
 }
 return !words.empty()&&f.eof();
}
}
