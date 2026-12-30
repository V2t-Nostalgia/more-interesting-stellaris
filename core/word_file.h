// SPDX-License-Identifier: MIT
#pragma once
#include "words.h"
#include "resources.h"
#include <list>
#include <sstream>
namespace mis {
inline bool read_words(std::filesystem::path dll,std::vector<Expected>& words,
                       std::list<std::string>& storage){
 dll.concat(L".words");
 std::ifstream f(dll,std::ios::binary);
 size_t row=0;
 auto fail=[&](std::string reason){
  diagnostic((dll.filename().string()+" line "+std::to_string(row)+
              ": cannot read declarations: "+reason).c_str());
  return false;
 };
 if(!f)return fail("cannot open file");
 std::list<std::string> labels;
 std::vector<Expected> parsed;
 std::string line;
 while(f.peek()!=EOF){
  line.clear();
  char ch{};
  while(f.get(ch) && ch!='\r' && ch!='\n')line+=ch;
  if(ch=='\r' && f.peek()=='\n')f.get();
  ++row;
  if(row==1 && line.starts_with("\xef\xbb\xbf"))line.erase(0,3);
  if(line.find_first_not_of(" \t\r\v\f")==line.npos)continue;
  auto bar=line.find('|');
  std::istringstream h(line.substr(0,bar));
  std::string type,name,domain;
  if(!(h>>type>>name)||line.find('\0')!=line.npos)return fail("invalid type or name");
  if(bar==line.npos)return fail(name+" missing |");
  const bool page=type=="page_effect",local=page||type=="world_effect";
  if(!local&&type!="effect"&&type!="trigger"&&type!="text")return fail(name+" unknown type "+type);
  uint64_t mask=0;
  while(h>>domain){
   if(domain=="planet")mask|=2;
   else if(domain=="country")mask|=4;
   else if(domain=="fleet")mask|=64;
   else if(domain=="ship")mask|=8;
   else return fail(name+" unknown scope "+domain);
  }
  if(!mask||(local&&(mask&~uint64_t{6})))return fail(name+" missing or unsupported scope");
  const char* label=labels.emplace_back(name).c_str();
  const char* params=labels.emplace_back(line.substr(bar+1)).c_str();
  parsed.push_back({label,type=="trigger",mask,params,type=="text",local,page});
 }
 if(f.bad()||!f.eof())return fail("file read failed");
 if(parsed.empty())return fail("no words declared");
 storage.splice(storage.end(),labels);
 words=std::move(parsed);
 return true;
}
inline bool read_words(std::filesystem::path dll,std::vector<Expected>& words){
 // Selected packages retain these labels across world changes.
 static std::list<std::string> owned;
 return read_words(std::move(dll),words,owned);
}
}
