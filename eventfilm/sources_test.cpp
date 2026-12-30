// SPDX-License-Identifier: MPL-2.0
#include "sources.hpp"
#include <cassert>
#include <iostream>
using namespace mis::eventfilm;
using Pack = std::pair<std::filesystem::path,std::map<std::string,std::string>>;
int main(){
    Pack a{"one",{{"mis/event_media/a.txt","GFX_wave = \"mis/event_videos/a.mjf\""},{"mis/event_videos/a.mjf","a"}}};
    Pack b{"two",{{"mis/event_media/b.txt","GFX_rain = \"mis/event_videos/b.mjf\""},{"mis/event_videos/b.mjf","b"}}};
    Sources out;
    auto test=[&](std::vector<Pack> v){
        return index_sources(v,[](auto&,auto&,auto& text,auto& dst){dst=text;return true;},out);
    };
    assert(test({a,b})&&out.size()==4&&out.at("mis/event_videos/b.mjf").root=="two");
    auto bad=b;
    bad.second["mis/event_media/b.txt"]="GFX_wave = \"mis/event_videos/b.mjf\"";
    assert(!test({a,bad}));
    bad.second["mis/event_media/b.txt"]="GFX_rain = \"mis/event_videos/a.mjf\"";
    assert(!test({a,bad}));
    bad=b;bad.second["mis/event_videos/A.mjf"]="duplicate";
    assert(!test({a,bad}));
    bad=b;bad.second["mis/event_media/A.txt"]="# shadow";
    assert(!test({a,bad}));
    bad=b;bad.second["mis/event_media/b.txt"]="broken\nGFX_rain = \"mis/event_videos/b.mjf\"";
    assert(test({a,bad}));
    assert(out.size()==4);
    assert(test({b,a})&&out.size()==4);
    assert(test({a})&&out.size()==2&&!out.contains("mis/event_videos/b.mjf"));
    std::cout<<"PASS both, reverse, conflict, foreign path, collision, syntax, removal\n";
}
