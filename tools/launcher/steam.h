// SPDX-License-Identifier: MIT
#pragma once
#include <windows.h>
#include <commdlg.h>
#include <filesystem>
#include <string>
#include <vector>
#include <fstream>
#include <stdexcept>
namespace steam {
namespace fs=std::filesystem;
using std::string;
using std::wstring;
// Steam KeyValues: quoted tokens, named blocks and line comments.
struct Vdf {
    string s;
    size_t i{};
    void space(){
        while(i<s.size()){
            if(s[i]==' '||s[i]=='\t'||s[i]=='\n'||s[i]=='\r'){++i;continue;}
            if(s.compare(i,2,"//")==0){while(i<s.size()&&s[i]!='\n')++i;continue;}
            break;
        }
    }
    string quoted(){
        space();
        if(s.at(i++)!='"')throw std::runtime_error("Steam field");
        string v;
        while(s.at(i)!='"'){
            char c=s.at(i++);
            if(c=='\\' && (s.at(i)=='\\'||s.at(i)=='"'))c=s.at(i++);
            if(!c)throw std::runtime_error("Steam field");
            v+=c;
        }
        ++i;return v;
    }
    using Doc=nlohmann::json;
    Doc object(bool nested=false){
        auto d=Doc::object();
        for(;;){
            space();
            if(i==s.size()&&!nested)return d;
            if(nested && s.at(i)=='}'){++i;return d;}
            auto k=quoted();space();
            if(d.contains(k))throw std::runtime_error("Ambiguous Steam field");
            if(s.at(i)=='{'){++i;d[k]=object(true);}
            else d[k]=quoted();
        }
    }
    static Doc read(const fs::path& p){
        std::ifstream f(p,std::ios::binary);
        if(!f)throw std::runtime_error("Steam file");
        Vdf v{string(std::istreambuf_iterator<char>(f),{})};
        if(v.s.starts_with("\xef\xbb\xbf"))v.i=3;
        return v.object();
    }
};
inline fs::path utf8(const string& v){
    return fs::path(std::u8string(v.begin(),v.end()));
}
inline void add(std::vector<fs::path>& out,fs::path p){
    if(!p.is_absolute())return;
    std::error_code err;
    if(!fs::exists(p,err))return;
    for(auto& q:out)if(fs::equivalent(q,p,err))return;
    out.push_back(p.lexically_normal());
}
inline std::vector<fs::path> discover(const std::vector<fs::path>& roots){
    std::vector<fs::path> libraries,found;
    for(auto& root:roots){
        add(libraries,root);
        auto path=root/L"steamapps/libraryfolders.vdf";
        if(!fs::exists(path))continue;
        auto doc=Vdf::read(path);
        auto& rows=doc.at(doc.contains("libraryfolders")?"libraryfolders":"LibraryFolders");
        for(auto& [key,row]:rows.items()){
            if(key.empty()||key.find_first_not_of("0123456789")!=string::npos)continue;
            auto v=row.is_object()?row.at("path").get<string>():row.get<string>();
            add(libraries,utf8(v));
        }
    }
    for(auto& lib:libraries){
        auto dir=lib/L"steamapps";auto file=dir/L"appmanifest_281990.acf";
        if(!fs::exists(file))continue;
        auto app=Vdf::read(file).at("AppState");
        if(app.at("appid")!="281990"||app.at("StateFlags")!="4")continue;
        auto name=utf8(app.at("installdir").get<string>());
        if(name!=name.filename()||name.empty()||name=="."||name=="..")continue;
        auto exe=dir/L"common"/name/L"stellaris.exe";
        if(fs::is_regular_file(exe))add(found,exe);
    }
    return found;
}
inline fs::path locate(){
    std::vector<fs::path> roots;
    auto key=[&](HKEY hive,const wchar_t* sub,const wchar_t* field,DWORD view){
        wchar_t p[32768]{};DWORD cb=sizeof p;
        if(RegGetValueW(hive,sub,field,RRF_RT_REG_SZ|view,nullptr,p,&cb)==ERROR_SUCCESS)add(roots,p);
    };
    key(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath",0);
    for(auto view:{RRF_SUBKEY_WOW6432KEY,RRF_SUBKEY_WOW6464KEY})
        key(HKEY_LOCAL_MACHINE,L"Software\\Valve\\Steam",L"InstallPath",view);
    try{
        auto found=discover(roots);
        if(found.size()==1)return found.front().parent_path();
    }catch(const std::exception&){}
    wchar_t file[32768]{};
    OPENFILENAMEW dlg{};dlg.lStructSize=sizeof dlg;dlg.lpstrFile=file;dlg.nMaxFile=32768;
    dlg.lpstrFilter=L"Stellaris (stellaris.exe)\0stellaris.exe\0";
    dlg.lpstrTitle=L"请选择 Steam 库中的 stellaris.exe";
    dlg.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER;
    if(!GetOpenFileNameW(&dlg)){
        if(!CommDlgExtendedError())return {};
        throw std::runtime_error("Cannot open file chooser");
    }
    fs::path p=file;
    if(_wcsicmp(p.filename().c_str(),L"stellaris.exe"))throw std::runtime_error("Choose stellaris.exe");
    return p.parent_path();
}
}
