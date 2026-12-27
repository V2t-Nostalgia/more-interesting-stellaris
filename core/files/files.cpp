/* SPDX-License-Identifier: MPL-2.0 */
#include "bind.h"
#include "../services.h"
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
constexpr size_t max_path = 1024, max_items = 4096;
constexpr size_t max_file = 16u << 20, max_total = 64u << 20;

bool valid(string_view path) {
    if (path.size() > max_path || !path.starts_with("mis/") ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.data(),
                             static_cast<int>(path.size()), nullptr, 0)) return false;
    while (true) {
        auto slash = path.find('/');
        auto part = path.substr(0, slash);
        if (part.empty() || part.size() > 255 || part.front() == ' ' ||
            part.back() == '.' || part.back() == ' ' ||
            part.find_first_of("\\:*?\"<>|%") != string_view::npos) return false;
        for (unsigned char c : part) if (c < 32 || c == 127) return false;
        auto stem = part.substr(0, part.find('.'));
        string key(stem);
        while (!key.empty() && key.back() == ' ') key.pop_back();
        for (char& c : key) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
        if (key == "CON" || key == "PRN" || key == "AUX" || key == "NUL" ||
            key == "CONIN$" || key == "CONOUT$") return false;
        if (key.starts_with("COM") || key.starts_with("LPT")) {
            auto n = string_view(key).substr(3);
            if ((n.size() == 1 && n[0] >= '0' && n[0] <= '9') ||
                n == "¹" || n == "²" || n == "³") return false;
        }
        if (slash == string_view::npos) return true;
        path.remove_prefix(slash + 1);
    }
}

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
    size_t total = 0;
    bool directory(string_view dir) {
        if (dir == "mis") return true;
        if (!valid(dir)) return false;
        while (dir != "mis") {
            if (data.contains(dir)) return false;
            if (!dirs.emplace(dir).second) break;
            if (dirs.size() > max_items) return false;
            dir = dir.substr(0, dir.rfind('/'));
        }
        return true;
    }
    bool add(string_view path, string_view bytes) {
        if (!valid(path) || dirs.contains(path) || bytes.size() > max_file ||
            bytes.size() > max_total - total || data.size() >= max_items ||
            !directory(path.substr(0, path.rfind('/')))) return false;
        total += bytes.size();
        return data.emplace(path, bytes).second;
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
        string_view name(path, strnlen(path, max_path + 1));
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
        string_view name(dir, strnlen(dir, max_path + 1));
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

bool load(View& v, Reader r, const string& path) {
    unique_ptr<void, decltype(r.close)> file(r.open(path.c_str()), r.close);
    if (!file) return false;
    auto size = r.length(file.get());
    if (r.film && r.accept && size>0 && path.starts_with("mis/event_videos/") && path.ends_with(".mjf")) {
        File source(r.film(path));
        LARGE_INTEGER len{};
        if(!source || !GetFileSizeEx(source.get(),&len) || len.QuadPart!=size)return false;
        vector<unsigned char> a(65536),b(a.size());
        for(long long off=0;off<size;){
            auto want=uint32_t((std::min)(size-off,65536LL));
            auto n=r.read(file.get(),a.data(),want);
            if(n<=0 || n>want || !at(source.get(),uint64_t(off),b.data(),uint32_t(n)) ||
               memcmp(a.data(),b.data(),size_t(n)))return false;
            off+=n;
        }
        char extra{};
        return !r.read(file.get(),&extra,1) && r.close(file.release())==1 &&
               v.add(path,{}) && v.films.emplace(path,Film{move(source),uint64_t(size)}).second;
    }
    if (size < 0 || size > static_cast<long long>(max_file)) return false;
    string bytes(static_cast<size_t>(size), '\0');
    size_t pos = 0;
    while (pos < bytes.size()) {
        auto left = bytes.size() - pos;
        auto n = r.read(file.get(), bytes.data() + pos, left);
        if (n <= 0 || n > static_cast<long long>(left)) return false;
        pos += static_cast<size_t>(n);
    }
    char extra{};
    return r.read(file.get(), &extra, 1) == 0 && r.close(file.release()) == 1 &&
           (!r.accept || r.accept(path, bytes)) && v.add(path, bytes);
}
}

bool open_range(const char* path,Range* out) noexcept {
    auto v=active;
    if(!v || !path || !out || sinking || listing || v->map_path)return false;
    try {
        string_view name(path,strnlen(path,max_path+1));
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
    if (active || listing || sinking || (dirs.empty() && (r.required.empty() || !r.accept)) || dirs.size() > max_items ||
        !r.enumerate || !r.release || !r.directory || !r.open ||
        !r.length || !r.read || !r.close) return false;
    try {
        auto v = make_shared<View>();
        set<string> visited;
        size_t count = 0;
        for (auto dir : dirs) {
            if (!valid(dir) || !v->directory(dir) || !visited.emplace(dir).second) return false;
        }
        if (r.required.size() > max_items) return false;
        for (auto path : r.required) {
            if (!valid(path) || !load(*v, r, string(path))) return false;
            ++count;
        }
        v->scanned.insert(visited.begin(), visited.end());
        for (auto& dir : visited) {
            if (r.directory(dir.c_str()) != 1) return false;
            unique_ptr<char*, decltype(r.release)> names(r.enumerate(dir.c_str()), r.release);
            if (!names) return false;
            set<string> seen;
            for (auto p = names.get(); *p; ++p) {
                if (++count > max_items || strnlen(*p, 256) > 255 || strchr(*p, '/')) return false;
                auto path = dir + '/' + *p;
                if (!valid(path)) return false;
                if (!seen.insert(path).second) continue;
                int kind = r.directory(path.c_str());
                if (kind == 1) {
                    if (!v->directory(path)) return false;
                } else if (kind != 0 || (!v->data.contains(path) && !load(*v, r, path))) return false;
            }
        }
        active = std::move(v);
        return true;
    } catch (...) { return false; }
}

bool prepare(span<const Resource> rows, ReadPath map_path) {
    if (active || listing || sinking || rows.empty() || rows.size() > max_items) return false;
    try {
        auto v = make_shared<View>();
        v->map_path = map_path;
        for (auto row : rows) if (!v->add(row.path, row.bytes)) return false;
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



