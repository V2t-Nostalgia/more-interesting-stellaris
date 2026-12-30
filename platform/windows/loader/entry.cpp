// SPDX-License-Identifier: MPL-2.0
#include <windows.h>
#include <cstring>
#include <string>
#include <fstream>
#include <filesystem>

extern "C" void* slots[];
namespace {
const char* const symbols[] = {
#include "../forward.inc"
};

HMODULE system_d3d() {
    const UINT size = GetSystemDirectoryW(nullptr, 0);
    if (!size) return nullptr;
    std::wstring path(size, L'\0');
    const UINT length = GetSystemDirectoryW(path.data(), size);
    if (!length || length >= size) return nullptr;
    path.resize(length);
    path += L"\\d3d9.dll";
    return LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
}

std::wstring core_path;

// The installer records only a GUID, never a path supplied to LoadLibrary.
HMODULE previous_d3d() {
    if (core_path.empty()) return nullptr;
    auto dir = std::filesystem::path(core_path).parent_path();
    std::ifstream receipt(dir / L"MIS.install");
    std::string header, row;
    if (!std::getline(receipt, header) || header != "MIS\t2" ||
        !std::getline(receipt, row) || row.size() != 34 ||
        row.compare(0, 2, "P\t") || row.find_first_not_of("0123456789abcdef", 2) != row.npos)
        return nullptr;
    auto path = dir / ("d3d9." + row.substr(2) + ".dll");
    auto dll = LoadLibraryExW(path.c_str(), nullptr,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) OutputDebugStringW((L"MIS: cannot load " + path.wstring() + L", using system d3d9.\n").c_str());
    return dll;
}

HMODULE previous;

FARPROC graphics_export(const char* name) {
    if (previous) {
        if (auto p = GetProcAddress(previous, name)) return p;
    }
    static HMODULE system = system_d3d();
    return system ? GetProcAddress(system, name) : nullptr;
}

ULONG_PTR WINAPI unavailable() { return 0; }
HRESULT WINAPI unavailable_hr() { return E_FAIL; }
}

extern "C" void* bind_system(unsigned index) noexcept {
    // First graphics call, outside process attach. Publish only final targets.
    try {
        for (unsigned i = 0; i < _countof(symbols); ++i) {
            auto p = graphics_export(symbols[i]);
            if (p) InterlockedExchangePointer(&slots[i], reinterpret_cast<void*>(p));
        }
        if (auto p = graphics_export(symbols[index])) return reinterpret_cast<void*>(p);
    } catch (...) {}
    OutputDebugStringA("MIS: cannot resolve system d3d9.dll entry.\n");
    auto name = symbols[index];
    if (!IS_INTRESOURCE(name) && (!strcmp(name,"Direct3DCreate9Ex") ||
                                   !strcmp(name,"Direct3DCreate9On12Ex")))
        return reinterpret_cast<void*>(&unavailable_hr);
    return reinterpret_cast<void*>(&unavailable);
}

namespace {
unsigned char* entry;
unsigned char original[14];
DWORD protection;

void boot() {
    if (auto core = LoadLibraryExW(core_path.c_str(), nullptr,
                                   LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32)) {
        if (auto p = GetProcAddress(core, "mis_start")) {
            reinterpret_cast<void (*)()>(p)();
            return;
        }
    }
    OutputDebugStringW((L"MIS: cannot load mis_start from " + core_path + L"\n").c_str());
}

int WINAPI start() {
    // Keep the original write grant until the original bytes are back in place.
    std::memcpy(entry, original, sizeof original);
    DWORD unused;
    bool flushed = FlushInstructionCache(GetCurrentProcess(), entry, sizeof original);
    if (!VirtualProtect(entry, sizeof original, protection, &unused) || !flushed) {
        OutputDebugStringA("MIS: entry bytes restored but protection or cache flush failed. Skipping MIS.\n");
    } else {
        // A graphics proxy may initialize on load even with a different renderer.
        try { previous = previous_d3d(); }
        catch (...) { OutputDebugStringA("MIS: cannot open previous proxy. Using system d3d9.\n"); }
        try { boot(); }
        catch (...) { OutputDebugStringA("MIS: mis_core.dll startup threw. Skipping MIS.\n"); }
    }
    return reinterpret_cast<int (WINAPI*)()>(entry)();
}

void attach() {
    std::wstring path(128, L'\0');
    for (;;) {
        DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (!length) return;
        if (length < path.size()) { path.resize(length); break; }
        path.resize(path.size() * 2);
    }
    auto file = path.find_last_of(L'\\');
    if (file == path.npos || _wcsicmp(path.c_str()+file+1, L"stellaris.exe")) return;
    core_path = path.substr(0, file+1) + L"mis_core.dll";
    auto image = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    if (!image) return;
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(image);
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(image + dos->e_lfanew);
    auto rva = nt->OptionalHeader.AddressOfEntryPoint;
    if (!rva || rva + sizeof original > nt->OptionalHeader.SizeOfImage) return;
    entry = image + rva;
    unsigned char jump[sizeof original] = {0xff, 0x25};
    auto destination = &start;
    std::memcpy(jump + 6, &destination, sizeof destination);
    if (!VirtualProtect(entry, sizeof original, PAGE_EXECUTE_READWRITE, &protection)) {
        OutputDebugStringA("MIS: cannot write game entry. Skipping MIS.\n");
        return;
    }
    std::memcpy(original, entry, sizeof original);
    std::memcpy(entry, jump, sizeof jump);
    if (!FlushInstructionCache(GetCurrentProcess(), entry, sizeof jump)) {
        std::memcpy(entry, original, sizeof original);
        FlushInstructionCache(GetCurrentProcess(), entry, sizeof original);
        DWORD unused;
        VirtualProtect(entry, sizeof original, protection, &unused);
        OutputDebugStringA("MIS: cannot flush game entry. Skipping MIS.\n");
    }
}
}

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH && reserved) {
        try { attach(); }
        catch (...) { OutputDebugStringA("MIS: cannot prepare game entry. Skipping MIS.\n"); }
    }
    return TRUE;
}
