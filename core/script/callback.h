// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "provider.h"
#include <string>
#include <vector>

namespace mis::script {
// Stable address owned by the database. Register all routes in ONE prepare().
class Callback final {
    std::string scope, condition, body;
    const char* action;
    const mis_script_handle *predicate{}, *effect{};
    mis_script test_spec() const {return {scope.c_str(),MIS_TRIGGER,condition.c_str()};}
    mis_script run_spec() const {return {scope.c_str(),MIS_EFFECT,body.c_str()};}
public:
    Callback(std::string s,std::string when,std::string then,const char* pinned=nullptr)
        :scope(std::move(s)),condition(std::move(when)),body(std::move(then)),action(pinned){}
    Callback(const Callback&)=delete;
    Callback& operator=(const Callback&)=delete;
    bool declare(std::vector<Declaration>& ds,std::vector<Action>& as) const {
        if((condition.empty() && body.empty()) || (action && body.empty()))return false;
        for(auto p:{&scope,&condition,&body})if(p->find('\0')!=std::string::npos)return false;
        if(!condition.empty())ds.push_back({this,test_spec()});
        if(!body.empty())ds.push_back({this,run_spec()});
        if(action)as.push_back({this,action,scope=="planet"?2u:scope=="country"?4u:0u});
        return true;
    }
    // Services.current must expose {Origin::loading,this} for this call.
    bool claim(const mis_host& h) {
        predicate=effect=nullptr;
        if(!h.compile || (action && !h.fire))return false;
        auto t=test_spec(),e=run_spec();
        if(!condition.empty() && (!h.test || (predicate=h.compile(&t))==nullptr))return false;
        if(!body.empty() && (!h.run || (effect=h.compile(&e))==nullptr))return false;
        return predicate || effect;
    }
    // A true result means the test passed and dispatch was requested.
    // Host run/fire are void. Check postconditions in script.
    bool invoke(const mis_host& h,mis_ref r) const {
        if(!condition.empty() && (!predicate || !h.test || !h.test(r,predicate)))return false;
        if(body.empty())return predicate!=nullptr;
        if(!effect || !h.run || (action && !h.fire))return false;
        h.run(r,effect);
        if(action)h.fire(action,r);
        return true;
    }
};
}
