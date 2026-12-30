// SPDX-License-Identifier: MIT
#pragma once
#include <set>
#include <string_view>

namespace mis::posttext {
inline std::string_view trim(std::string_view s){
    constexpr auto spaces=" \t\r\v\f";
    auto first=s.find_first_not_of(spaces);
    return first==s.npos ? std::string_view{} : s.substr(first,s.find_last_not_of(spaces)-first+1);
}

template<class Add,class Warn>
void parse_controls(std::string_view source,std::set<std::string_view>& names,Add add,Warn warn){
    if(source.starts_with("\xef\xbb\xbf"))source.remove_prefix(3);
    for(size_t line=1;!source.empty();++line){
        auto end=source.find('\n');
        auto row=trim(source.substr(0,end));
        source.remove_prefix(end==source.npos?source.size():end+1);
        if(row.empty()||row.front()=='#')continue;
        auto sep=row.find('=');
        if(sep==row.npos){warn(line,"expected control=channel");continue;}
        auto name=trim(row.substr(0,sep)),key=trim(row.substr(sep+1));
        if(name.empty()||name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=name.npos)
            warn(line,"invalid control name");
        else if(key.empty()||key.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.-")!=key.npos)
            warn(line,"invalid channel");
        else if(!names.insert(name).second)warn(line,"duplicate control name");
        else add(name,key);
    }
}
}
