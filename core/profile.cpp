// SPDX-License-Identifier: MPL-2.0
#include "profile.h"
#include <windows.h>
#include <bcrypt.h>
#include <nlohmann/json.hpp>
#include <array>
#include <cstring>
#include <type_traits>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace mis {
namespace {
using Json = nlohmann::json;
using Byte = unsigned char;

void require(bool valid) {
    if (!valid) throw std::runtime_error("profile mismatch");
}

std::string hex(const Byte* data, size_t size) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    for (size_t n = 0; n < size; ++n) {
        result += digits[data[n] >> 4];
        result += digits[data[n] & 15];
    }
    return result;
}

std::string digest(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    auto length = input.tellg();
    require(length > 0 && length <= MAXDWORD);
    std::vector<Byte> bytes(static_cast<size_t>(length));
    require(bool(input.seekg(0).read(reinterpret_cast<char*>(bytes.data()), length)));
    std::array<Byte, 32> hash{};
    require(BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, bytes.data(),
                       static_cast<ULONG>(length), hash.data(), 32) >= 0);
    return hex(hash.data(), hash.size());
}

struct Image {
    Byte* base = reinterpret_cast<Byte*>(GetModuleHandleW(nullptr));
    IMAGE_NT_HEADERS* pe = reinterpret_cast<IMAGE_NT_HEADERS*>(
        base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);

    Byte* at(const Json& value, std::string_view section, size_t length) const {
        require(value.is_number_unsigned());
        auto rva = value.get<uint64_t>();
        auto s = IMAGE_FIRST_SECTION(pe);
        for (unsigned n = 0; n < pe->FileHeader.NumberOfSections; ++n, ++s) {
            if (section != std::string_view(reinterpret_cast<char*>(s->Name),
                                            strnlen(reinterpret_cast<char*>(s->Name), 8))) continue;
            require(rva >= s->VirtualAddress && rva < pe->OptionalHeader.SizeOfImage &&
                    rva - s->VirtualAddress + length <= s->Misc.VirtualSize);
            return base + rva;
        }
        throw std::runtime_error("missing section");
    }
};
}

Engine verify(const std::filesystem::path& executable) {
    auto hash = digest(executable);
    std::ifstream stream(executable.parent_path() / "mis" / "profiles" / (hash + ".json"));
    if (!stream) throw std::runtime_error("missing profile");
    const auto profile = Json::parse(stream);
    require(profile.at("format") == 1 && profile.at("sha256") == hash);
    const auto& entries = profile.at("entries");
    Image image;
    Engine e{};
    size_t checked = 0;
    auto code = [&](const char* key, auto& output) {
        const auto& item = entries.at(key);
        auto ptr = image.at(item.at("rva"), ".text", 16);
        require(item.at("code") == hex(ptr, 16));
        output = reinterpret_cast<std::remove_reference_t<decltype(output)>>(ptr);
        ++checked;
    };
    auto table = [&](const char* key, size_t count) {
        const auto& item = entries.at(key);
        auto ptr = image.at(item.at("rva"), ".rdata", count * sizeof(Slot));
        auto slots = reinterpret_cast<Slot*>(ptr);
        require(reinterpret_cast<uintptr_t>(ptr) % alignof(Slot) == 0);
        const auto& targets = item.at("slots");
        require(targets.size() == count);
        for (size_t i = 0; i < count; ++i)
            require(slots[i] == image.at(targets.at(i), ".text", 1));
        ++checked;
        return slots;
    };
    auto database = [&](const char* key) {
        const auto& item = entries.at(key);
        auto ptr = image.at(item.at("rva"), ".data", sizeof(void*));
        auto load = image.at(item.at("load"), ".text", 7);
        int32_t displacement;
        std::memcpy(&displacement, load + 3, sizeof displacement);
        require(std::memcmp(load, "\x48\x8b\x1d", 3) == 0 && displacement == ptr - (load + 7));
        require(reinterpret_cast<uintptr_t>(ptr) % alignof(void*) == 0);
        ++checked;
        return reinterpret_cast<void**>(ptr);
    };
    e.template_table = table("template_table", 2);
    e.effect_table = table("effect_table", 30);
    e.trigger_table = table("trigger_table", 30);
    e.effect_db = database("effect_db");
    e.trigger_db = database("trigger_db");
    code("template_load", e.template_load);
    code("effect_create", e.effect_create);
    code("trigger_create", e.trigger_create);
    code("effect_register", e.effect_register);
    code("trigger_register", e.trigger_register);
    code("allocate", e.allocate);
    code("factory_drop", e.factory_drop);
    code("token", e.token);
    code("string_init", e.string_init);
    code("string_drop", e.string_drop);
    code("read_block", e.read_block);
    code("location", e.location);
    code("log", e.log);
    code("validate_trigger", e.validate_trigger);
    require(e.validate_trigger == e.trigger_table[12]);
    auto field = [&](const char* key) {
        Byte* instruction;
        code(key, instruction);
        const auto& item = entries.at(key);
        auto index = item.at("index").get<size_t>();
        auto width = item.at("width").get<size_t>();
        require((width == 1 || width == 4) && index <= 16 - width);
        size_t offset = 0;
        std::memcpy(&offset, instruction + index, width);
        require(offset > 0 && offset < 1024);
        return offset;
    };
    e.reader_key = field("reader_key");
    e.reader_value = field("reader_value");
    e.effect_flag = field("effect_flag");
    require(entries.size() == checked && e.template_table[0] == reinterpret_cast<Slot>(e.template_load));
    return e;
}
}
