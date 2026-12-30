/* SPDX-License-Identifier: MPL-2.0 */
#include "bind.h"
#include "../services.h"
#include "../words.h"
#include "view.h"
#include "range.h"
#include <vector>
#include <windows.h>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <cstring>

namespace mis::files {
namespace {
using namespace std;
const char* invalid(string_view path) {
    if (!path.starts_with("mis/")) return "expected a relative path under mis/";
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.data(),
                             static_cast<int>(path.size()), nullptr, 0)) return "invalid UTF-8 path";
    while (true) {
        auto slash = path.find('/');
        auto part = path.substr(0, slash);
        if (part == "..") return "parent traversal is not allowed";
        if (part.empty() || part.front() == ' ' ||
            part.back() == '.' || part.back() == ' ' ||
            part.find_first_of("\\:*?\"<>|") != string_view::npos) return "invalid path component";
        for (unsigned char c : part) if (c < 32 || c == 127) return "control character in path";
        auto stem = part.substr(0, part.find('.'));
        string key(stem);
        while (!key.empty() && key.back() == ' ') key.pop_back();
        for (char& c : key) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
        if (key == "CON" || key == "PRN" || key == "AUX" || key == "NUL" ||
            key == "CONIN$" || key == "CONOUT$") return "reserved device name";
        if (key.starts_with("COM") || key.starts_with("LPT")) {
            auto n = string_view(key).substr(3);
            if ((n.size() == 1 && n[0] >= '0' && n[0] <= '9') ||
                n == "¹" || n == "²" || n == "³") return "reserved device name";
        }
        if (slash == string_view::npos) return nullptr;
        path.remove_prefix(slash + 1);
    }
}

bool valid(string_view path) { return !invalid(path); }

void skipped(string_view work, string_view path, const char* why) noexcept try {
    string line = "Resource skipped for Mod ";
    line += work.empty() ? string_view("(origin unavailable)") : work;
    line += " at ";
    line += path;
    line += ": ";
    line += why;
    for (auto& c : line) if (static_cast<unsigned char>(c) < 32 || c == 127) c = '?';
    diagnostic(line.c_str());
} catch (...) {}

struct Close { void operator()(void* p) const noexcept { CloseHandle(p); } };
using File=unique_ptr<void,Close>;
struct Film { File file; uint64_t size; };
bool at(void* file,uint64_t offset,void* dst,uint32_t size) noexcept {
    OVERLAPPED pos{};
    pos.Offset=DWORD(offset);
    pos.OffsetHigh=DWORD(offset>>32);
    DWORD got{};
    return ReadFile(file,dst,size,&got,&pos) && got==size;
}
struct View {
    map<string,Film,less<>> films;
    ReadPath map_path{};
    map<string,string,less<>> data;
    set<string,less<>> dirs;
    set<string,less<>> scanned;
    // Validate all ancestors before insertion. A rejected child must not
    // leave phantom directories that hide later files.
    bool directory(string_view dir) {
        auto parent = [](string_view p) { return p.substr(0, p.rfind('/')); };
        for (auto p = dir; p != "mis" && !dirs.contains(p); p = parent(p))
            if (data.contains(p)) return false;
        while (dir != "mis" && dirs.emplace(dir).second) dir = parent(dir);
        return true;
    }
    bool add(string_view path, string bytes) {
        if (dirs.contains(path) || !directory(path.substr(0, path.rfind('/')))) return false;
        return data.emplace(path, std::move(bytes)).second;
    }
};

// Lifecycle operations belong exclusively to the game thread.
thread_local shared_ptr<const View> active;
thread_local bool listing, sinking;
struct Guard {
    bool& flag;
    explicit Guard(bool& f) : flag(f) { flag = true; }
    ~Guard() { flag = false; }
};

int read_file(const char* path, void (*sink)(const void*, size_t, void*), void* ctx) noexcept {
    auto v = active;
    if (!v || !path || !sink || sinking) return 0;
    try {
        string_view name(path);
        if (!valid(name)) return 0;
        if (v->map_path) {
            name = v->map_path(name);
            if (!valid(name)) return 0;
        }
        auto it = v->data.find(name);
        if (it == v->data.end() || v->films.contains(name)) return 0;
        Guard guard(sinking);
        sink(it->second.data(), it->second.size(), ctx);
        return active == v;
    } catch (...) { return 0; }
}

int list(const char* dir, void (*each)(const char*, void*), void* ctx) noexcept {
    auto v = active;
    if (!v || v->map_path || !dir || !each || listing || sinking) return 0;
    try {
        string_view name(dir);
        if (!valid(name) || !v->dirs.contains(name) || (!v->scanned.empty() && !v->scanned.contains(name))) return 0;
        string prefix(name);
        prefix += '/';
        Guard guard(listing);
        for (auto it = v->data.lower_bound(prefix); it != v->data.end(); ++it) {
            auto& path = it->first;
            if (!path.starts_with(prefix)) break;
            if (path.find('/', prefix.size()) != string::npos) continue;
            each(path.c_str(), ctx);
            if (active != v || services::closed()) return 0;
        }
        return 1;
    } catch (...) { return 0; }
}

const char* load(View& v, const Reader& r, const string& path) {
    unique_ptr<void, decltype(r.close)> file(r.open(path.c_str()), r.close);
    if (!file) return "mounted reader could not open file";
    auto size = r.length(file.get());
    if (r.film && r.accept && r.ranged && r.ranged(path)) {
        if (size<=0) return "film empty or length unavailable";
        File source(r.film(path));
        LARGE_INTEGER len{};
        if(!source || !GetFileSizeEx(source.get(),&len) || len.QuadPart!=size)return "film source unavailable or length mismatch";
        vector<unsigned char> a(65536),b(a.size());
        for(long long off=0;off<size;){
            auto want=uint32_t((std::min)(size-off,65536LL));
            auto n=r.read(file.get(),a.data(),want);
            if(n<=0 || n>want || !at(source.get(),uint64_t(off),b.data(),uint32_t(n)) ||
               memcmp(a.data(),b.data(),size_t(n)))return "film read failed or mounted bytes differ";
            off+=n;
        }
        char extra{};
        if (r.read(file.get(),&extra,1) || r.close(file.release())!=1)
            return "film end-of-file or close failed";
        if (!v.add(path,{})) return "file conflicts with existing entry";
        try { v.films.emplace(path,Film{move(source),uint64_t(size)}); }
        catch (...) { v.data.erase(path); throw; }
        return nullptr;
    }
    if (size < 0) return "mounted reader could not determine length";
    string bytes(static_cast<size_t>(size), '\0');
    size_t pos = 0;
    while (pos < bytes.size()) {
        auto left = bytes.size() - pos;
        auto n = r.read(file.get(), bytes.data() + pos, left);
        if (n <= 0 || n > static_cast<long long>(left)) return "short or invalid mounted read";
        pos += static_cast<size_t>(n);
    }
    char extra{};
    if (r.read(file.get(), &extra, 1) || r.close(file.release()) != 1)
        return "end-of-file or close failed";
    if (r.accept && !r.accept(path, bytes)) return "mounted source or content rejected";
    return v.add(path, std::move(bytes)) ? nullptr : "file conflicts with existing entry";
}

// Use only validated paths for origin lookups, never reopen an invalid name.
void report(const Reader& r, string_view path, const char* why, string_view lookup) noexcept {
    if (r.origin && !lookup.empty()) try {
        if (auto origin = r.origin(string(lookup).c_str())) return skipped(origin, path, why);
    } catch (...) {}
    skipped(r.work, path, why);
}
void collect(View& v, const Reader& r, const string& path, bool enumerated) try {
    if (v.data.contains(path)) return;
    if (enumerated) {
        int kind = r.directory(path.c_str());
        if (kind == 1) {
            if (!v.directory(path)) report(r,path,"directory conflicts with file",path);
            return;
        }
        if (kind == -1 && r.film) return; // union entry belongs to another work
        if (kind != 0) return report(r,path,"cannot determine entry type",path);
    }
    if (auto why = load(v,r,path)) report(r,path,why,path);
} catch (...) { report(r,path,"exception while reading resource",path); }
}

bool open_range(const char* path,Range* out) noexcept {
    auto v=active;
    if(!v || !path || !out || sinking || listing || v->map_path)return false;
    try {
        string_view name(path);
        if(!valid(name))return false;
        auto it=v->films.find(name);
        if(it==v->films.end())return false;
        auto h=ReOpenFile(it->second.file.get(),GENERIC_READ,FILE_SHARE_READ,0);
        if(h==INVALID_HANDLE_VALUE)return false;
        File handle(h);
        auto lease=make_unique<Film>(Film{move(handle),it->second.size});
        *out={lease.release(),it->second.size,
            [](void* context,uint64_t offset,void* dst,uint32_t count) noexcept {
                auto f=static_cast<const Film*>(context);
                if(!f || offset>f->size || count>f->size-offset || (!dst && count))return false;
                return !count || at(f->file.get(),offset,dst,count);
            },
            [](void* context) noexcept {delete static_cast<Film*>(context);}};
        return true;
    }catch(...){return false;}
}

bool capture(Reader r, span<const string_view> dirs) {
    if (active || listing || sinking || (dirs.empty() && (r.required.empty() || !r.accept)) ||
        !r.enumerate || !r.release || !r.directory || !r.open ||
        !r.length || !r.read || !r.close) return false;
    try {
        auto v = make_shared<View>();
        set<string> visited;
        for (auto dir : dirs) try {
            if (auto why = invalid(dir)) skipped(r.work,dir,why);
            else visited.emplace(dir);
        } catch (...) { skipped(r.work,dir,"exception while recording directory"); }
        for (auto path : r.required) try {
            if (auto why = invalid(path)) skipped(r.work,path,why);
            else collect(*v,r,string(path),false);
        } catch (...) { skipped(r.work,path,"exception while recording resource"); }
        for (auto& dir : visited) try {
            if (r.directory(dir.c_str()) != 1) {
                report(r,dir,"mounted directory unavailable",dir);
                continue;
            }
            unique_ptr<char*, decltype(r.release)> names(r.enumerate(dir.c_str()), r.release);
            if (!names || !v->directory(dir)) {
                report(r,dir,names ? "directory conflicts with file" : "directory enumeration failed",dir);
                continue;
            }
            v->scanned.insert(dir);
            set<string> seen;
            for (auto p = names.get(); *p; ++p) {
                auto path = dir + '/' + *p;
                auto why = strchr(*p, '/') ? "expected one child name" : invalid(path);
                if (why) report(r,path,why,dir);
                else if (seen.insert(path).second) collect(*v,r,path,true);
            }
        } catch (...) { report(r,dir,"exception while scanning directory",dir); }
        if (v->data.empty() && (!r.required.empty() || v->scanned.empty())) return false;
        active = std::move(v);
        return true;
    } catch (...) { return false; }
}

bool prepare(span<const Resource> rows, ReadPath map_path) {
    if (active || listing || sinking || rows.empty()) return false;
    try {
        auto v = make_shared<View>();
        v->map_path = map_path;
        for (auto row : rows) try {
            if (auto why = invalid(row.path)) skipped(row.work,row.path,why);
            else if (!v->add(row.path,string(row.bytes)))
                skipped(row.work,row.path,"duplicate path or directory conflict");
        } catch (...) { skipped(row.work,row.path,"exception while copying resource"); }
        if (v->data.empty()) return false;
        active = std::move(v);
        return true;
    } catch (...) { return false; }
}
#ifdef MIS_FILM_SOURCE
static thread_local bool deferred{};
bool defer_capture() noexcept {
    if(active || deferred || listing || sinking)return false;
    deferred=true;
    return true;
}
void stop() noexcept { active.reset();deferred=false; }
void bind(mis_host& h) {
    h.read_file = (active || deferred) ? read_file : nullptr;
    h.list = (active || deferred) ? list : nullptr;
}
#else
void stop() noexcept { active.reset(); }
void bind(mis_host& h) {
    h.read_file = active ? read_file : nullptr;
    h.list = active ? list : nullptr;
}
#endif
bool idle_for_stop() noexcept { return !listing && !sinking; }
}



