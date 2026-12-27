// SPDX-License-Identifier: MIT
#pragma once
#include "core/script/walk.h"
namespace survey {
inline bool local(const mis::Param& p){
    if(p.key!="mis_camera_shot" || p.children.empty())return false;
    bool scope=false;
    for(const auto& field:p.children){
        if(!field.named || field.op!="=" || field.block)return false;
        if(field.key=="anchor"){
            if(field.value!="scope")return false;
            scope=true;
        }
    }
    return scope;
}
inline bool camera(auto& r){
    using namespace mis::walk;
    return r.add("mis_each_view",{Domain::presentation,{
        {{"solar_system","every_system_planet"},"OR = { is_star = yes is_capital = yes }"},
        {{"solar_system","every_fleet_in_system"},"is_mobile = yes fleet_power > 0"}
    }});
}
inline bool landmarks(auto& r){
    using namespace mis::walk;
    return r.add("mis_each_landmark",{Domain::sync,{
        {{"solar_system","star"},""},
        {{"solar_system","every_system_planet"},"is_star = no is_capital = yes"}
    }});
}
}
