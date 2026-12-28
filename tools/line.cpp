// SPDX-License-Identifier: MPL-2.0
#include <windows.h>
#include <bcrypt.h>
#include <shlobj.h>
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

namespace {
namespace fs = std::filesystem;
using namespace std::literals;

struct Secret {
    std::vector<wchar_t> data;
    explicit Secret(int count) : data(count) {}
    ~Secret() { SecureZeroMemory(data.data(), data.size() * sizeof(wchar_t)); }
};

bool whitespace(wchar_t c) {
    // Unicode White_Space, independent of the Windows user locale.
    return (c >= 9 && c <= 13) || c == 32 || c == 0x85 || c == 0xa0 ||
           c == 0x1680 || (c >= 0x2000 && c <= 0x200a) || c == 0x2028 ||
           c == 0x2029 || c == 0x202f || c == 0x205f || c == 0x3000;
}

std::string derive(HWND edit) {
    const int capacity = GetWindowTextLengthW(edit) + 1;
    Secret input(capacity);
    int n = GetWindowTextW(edit, input.data.data(), capacity);
    SetWindowTextW(edit, L"");
    SendMessageW(edit, EM_EMPTYUNDOBUFFER, 0, 0);
    auto start = input.data.data();
    while (n && whitespace(start[n - 1])) --n;
    while (n && whitespace(*start)) { ++start; --n; }
    if (!n) throw L"请输入非空口令。";

    int size = NormalizeString(NormalizationKC, start, n, nullptr, 0);
    if (size <= 0) throw L"无法规范化口令。";
    Secret normalized(size);
    n = NormalizeString(NormalizationKC, start, n, normalized.data.data(), size);
    if (n <= 0) throw L"无法规范化口令。";

    // Protocol v1 uses Windows UTF-16LE without a terminator and a shared salt.
    UCHAR salt[] = "mis-line-v1";
    UCHAR key[32];
    if (BCryptDeriveKeyPBKDF2(BCRYPT_HMAC_SHA256_ALG_HANDLE,
            reinterpret_cast<PUCHAR>(normalized.data.data()), n * 2,
            salt, sizeof(salt) - 1, 600000, key, sizeof(key), 0) < 0)
        throw L"Windows 无法计算口令指纹。";
    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    for (auto b : key) {
        result += hex[b >> 4];
        result += hex[b & 15];
    }
    return result;
}

void writeFile(const fs::path& path, const std::string& bytes, bool replace = false) {
    auto temp = path;
    temp += L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) throw L"无法创建临时文件，请检查目录权限。";
    DWORD count = 0;
    BOOL ok = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &count, nullptr);
    if (!CloseHandle(file) || !ok || count != bytes.size() ||
        !MoveFileExW(temp.c_str(), path.c_str(), replace ? MOVEFILE_REPLACE_EXISTING : 0)) {
        DeleteFileW(temp.c_str());
        throw L"写入失败，请检查目录权限或文件占用。";
    }
}

void install(const fs::path& docs, const std::string& hash) {
    auto mods = docs / L"Paradox Interactive/Stellaris/mod";
    auto root = mods / L"mis-line";
    auto outer = mods / L"mis-line.mod";
    auto inner = root / L"descriptor.mod";
    auto line = root / L"common/mis/line.txt";
    auto header = "name=\"MIS Line\"\nsupported_version=\"4.6.*\"\n"s;
    auto path = root.generic_u8string();
    auto descriptor = header + "path=\"" + std::string(path.begin(), path.end()) + "\"\n";

    fs::create_directories(mods);
    auto matches = [](const fs::path& file, const std::string& expected) {
        std::ifstream in(file, std::ios::binary);
        std::string bytes(expected.size() + 1, '\0');
        in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        return in.eof() && !in.bad() && in.gcount() == static_cast<std::streamsize>(expected.size())
            && bytes.compare(0, expected.size(), expected) == 0;
    };
    bool published = fs::exists(outer);
    if (published && !matches(outer, descriptor)) throw L"mis-line.mod 已被占用，未覆盖。";
    if (fs::exists(root)) {
        if (!matches(inner, header)) throw L"mis-line 目录已被占用，未覆盖。";
    } else {
        fs::create_directory(root);
        writeFile(inner, header);
    }
    fs::create_directories(line.parent_path());
    writeFile(line, "# " + hash + "\n", true);
    if (!published) writeFile(outer, descriptor);
}

INT_PTR CALLBACK dialog(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG) {
        SetWindowLongPtrW(window, DWLP_USER, lp);
        SendDlgItemMessageW(window, 100, EM_SETLIMITTEXT, 0, 0);
        return TRUE;
    }
    if (msg != WM_COMMAND) return FALSE;
    if (LOWORD(wp) == IDCANCEL) {
        EndDialog(window, 0);
        return TRUE;
    }
    if (LOWORD(wp) != IDOK) return FALSE;
    try {
        auto hash = derive(GetDlgItem(window, 100));
        install(*reinterpret_cast<const fs::path*>(GetWindowLongPtrW(window, DWLP_USER)), hash);
        auto status = L"已生成 MIS Line。指纹  " + std::wstring(hash.begin(), hash.begin() + 8)
                    + L"\n请和队友核对指纹，首次使用请在启动器启用。";
        SetDlgItemTextW(window, 101, status.c_str());
    } catch (const wchar_t* error) {
        SetDlgItemTextW(window, 101, error);
    } catch (...) {
        SetDlgItemTextW(window, 101, L"无法生成 Mod，请检查文档目录和写入权限。");
    }
    return TRUE;
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    fs::path docs;
    int argc = 0;
    auto argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return 1;
    if (argc == 1) {
        PWSTR folder = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &folder)))
            docs = folder;
        CoTaskMemFree(folder);
    } else if (argc == 3 && argv[1] == L"--documents"sv) {
        docs = argv[2];
    }
    LocalFree(argv);
    if (!docs.is_absolute()) {
        MessageBoxW(nullptr, L"无法定位文档目录。可用 --documents 指定绝对路径。", L"MIS Line", MB_ICONERROR);
        return 1;
    }
    return DialogBoxParamW(instance, MAKEINTRESOURCEW(1), nullptr, dialog,
                           reinterpret_cast<LPARAM>(&docs)) == -1 ? 1 : 0;
}
