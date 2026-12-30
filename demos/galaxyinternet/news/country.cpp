// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include <windows.h>
#include <filesystem>
#include <string_view>
#include <format>

namespace {
const mis_host* api;
uint64_t sequence;
struct Fact { mis_call* call; uint32_t country; std::string_view value; };
void publish(const wchar_t* box, void* data) {
    auto& f=*static_cast<Fact*>(data);
    auto name=std::format("gi-{}-{:020}-{}.fact",f.country,++sequence,f.value);
    auto path=std::filesystem::path(box)/name;
    // An empty file is an atomic record. Never overwrite an existing entry.
    HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_DELETE,nullptr,
                         CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
    else if(api->log)api->log(f.call,("Cannot publish "+name+" in mis/mailbox, Windows error "+
                                      std::to_string(GetLastError())).c_str());
}
void record(mis_call* call) noexcept try {
    auto scope=api->scope(call);
    auto arg=api->arg(call,"value");
    if(scope.kind!=4 || scope.id==UINT32_MAX || !arg)return;
    Fact fact{call,scope.id,arg};
    if(fact.value!="proactive" && fact.value!="cautious" &&
       fact.value!="attack_allowed" && fact.value!="declared")return;
    using Inbox=void (*)(mis_ref,void (*)(const wchar_t*,void*),void*) noexcept;
    auto text=GetModuleHandleW(L"posttext.dll");
    if(text)if(auto inbox=reinterpret_cast<Inbox>(GetProcAddress(text,"control_inbox")))
        inbox(scope,publish,&fact);
}catch(...){}
void begin(){sequence=0;}
void end(){}
}
void mis_plugin(const mis_host* host) {
    if(!host || host->abi!=MIS_ABI || !host->scope || !host->arg ||
       !host->effect || !host->on_world)return;
    api=host;
    host->on_world(begin,end);
    static const mis_word word{"gi_news_fact","country","value:string","Publish a local news fact."};
    host->effect(&word,record);
}
