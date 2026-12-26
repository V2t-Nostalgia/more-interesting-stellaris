// SPDX-License-Identifier: MPL-2.0
#include "mis/event_media.h"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

constexpr uint32_t kResourceProviderAbi = 1U;

struct ParsedEntry {
    std::string picture_key;
    std::string resource_path;
    bool loop = false;
    std::string source_file;
    uint32_t source_line = 0;
};

struct ParseFailure : std::runtime_error {
    ParseFailure(std::string file, uint32_t line, std::string message)
        : std::runtime_error(std::move(message)), file(std::move(file)), line(line) {}
    std::string file;
    uint32_t line;
};

std::string_view trim(std::string_view value) {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) {
        value.remove_prefix(1);
    }
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {
        value.remove_suffix(1);
    }
    return value;
}

std::string quoted(std::string_view value, const std::string& file, uint32_t line) {
    value = trim(value);
    if (value.size() < 2U || value.front() != '"' || value.back() != '"') {
        throw ParseFailure(file, line, "expected a quoted string");
    }
    value.remove_prefix(1);
    value.remove_suffix(1);
    if (value.find('"') != std::string_view::npos) {
        throw ParseFailure(file, line, "quoted strings cannot contain a quote");
    }
    return std::string(value);
}

std::string_view next_token(std::string_view& input) {
    input = trim(input);
    if (input.empty()) {
        return {};
    }
    if (input.front() == '"') {
        const size_t end = input.find('"', 1U);
        if (end == std::string_view::npos) {
            const auto token = input;
            input = {};
            return token;
        }
        const auto token = input.substr(0U, end + 1U);
        input.remove_prefix(end + 1U);
        return token;
    }
    const size_t end = input.find_first_of(" \t\r\n}");
    if (end == std::string_view::npos) {
        const auto token = input;
        input = {};
        return token;
    }
    const auto token = input.substr(0U, end);
    input.remove_prefix(end);
    return token;
}

ParsedEntry parse_line(std::string_view raw, const std::string& file, uint32_t line) {
    raw = trim(raw);
    if (raw.empty() || raw.front() == '#') {
        return {};
    }
    const size_t equals = raw.find('=');
    if (equals == std::string_view::npos) {
        throw ParseFailure(file, line, "expected '='");
    }
    ParsedEntry entry;
    entry.picture_key = std::string(trim(raw.substr(0U, equals)));
    if (entry.picture_key.empty()) {
        throw ParseFailure(file, line, "picture key is empty");
    }
    std::string_view rhs = trim(raw.substr(equals + 1U));
    if (rhs.empty()) {
        throw ParseFailure(file, line, "mapping value is empty");
    }
    if (rhs.front() == '"') {
        entry.resource_path = quoted(rhs, file, line);
        if (entry.resource_path.empty()) {
            throw ParseFailure(file, line, "resource path is empty");
        }
        entry.source_file = file;
        entry.source_line = line;
        return entry;
    }
    if (rhs.front() != '{' || rhs.back() != '}') {
        throw ParseFailure(file, line, "expected a quoted resource or a mapping block");
    }
    rhs.remove_prefix(1U);
    rhs.remove_suffix(1U);
    bool saw_file = false;
    while (true) {
        const auto key = next_token(rhs);
        if (key.empty()) {
            break;
        }
        if (key == "file") {
            std::string_view separator = trim(rhs);
            if (separator.empty() || separator.front() != '=') {
                throw ParseFailure(file, line, "expected '=' after file");
            }
            separator.remove_prefix(1U);
            rhs = separator;
            const auto path_token = next_token(rhs);
            entry.resource_path = quoted(path_token, file, line);
            saw_file = true;
        } else if (key == "loop") {
            std::string_view separator = trim(rhs);
            if (separator.empty() || separator.front() != '=') {
                throw ParseFailure(file, line, "expected '=' after loop");
            }
            separator.remove_prefix(1U);
            rhs = separator;
            const auto value = next_token(rhs);
            if (value == "yes") {
                entry.loop = true;
            } else if (value == "no") {
                entry.loop = false;
            } else {
                throw ParseFailure(file, line, "loop accepts yes or no");
            }
        } else {
            throw ParseFailure(file, line, "unknown mapping field");
        }
    }
    if (!saw_file || entry.resource_path.empty()) {
        throw ParseFailure(file, line, "mapping block requires file");
    }
    entry.source_file = file;
    entry.source_line = line;
    return entry;
}

std::string error_message(const ParseFailure& failure) {
    char buffer[512]{};
    std::snprintf(buffer, sizeof(buffer), "%s:%u: %s", failure.file.c_str(),
                  failure.line, failure.what());
    return buffer;
}

void set_error(mis_event_media_error* error, mis_status status, const std::string& message) {
    if (error == nullptr) {
        return;
    }
    error->status = status;
    std::snprintf(error->message, sizeof(error->message), "%s", message.c_str());
}

struct EnumerationState {
    std::vector<std::string> paths;
};

void collect_path(const char* path, void* user_data) {
    auto& state = *static_cast<EnumerationState*>(user_data);
    state.paths.emplace_back(path);
}

}  // namespace

struct mis_event_media_catalog {
    std::vector<ParsedEntry> entries;
};

extern "C" MIS_API mis_status mis_event_media_scan(
    const mis_resource_provider* provider,
    const char* directory,
    mis_event_media_catalog** out_catalog,
    mis_event_media_error* out_error) {
    if (out_catalog != nullptr) {
        *out_catalog = nullptr;
    }
    if (provider == nullptr || directory == nullptr || out_catalog == nullptr ||
        provider->abi_version != kResourceProviderAbi || provider->struct_size < sizeof(*provider) ||
        provider->enumerate == nullptr || provider->read == nullptr || provider->release == nullptr) {
        set_error(out_error, MIS_STATUS_INVALID_ARGUMENT, "invalid resource provider");
        return MIS_STATUS_INVALID_ARGUMENT;
    }

    EnumerationState enumeration;
    const mis_status enumerate_status = provider->enumerate(
        provider->context, directory, collect_path, &enumeration);
    if (enumerate_status != MIS_STATUS_OK) {
        set_error(out_error, enumerate_status, "resource enumeration failed");
        return enumerate_status;
    }
    std::sort(enumeration.paths.begin(), enumeration.paths.end());

    std::map<std::string, ParsedEntry> merged;
    try {
        for (const std::string& path : enumeration.paths) {
            const uint8_t* data = nullptr;
            size_t size = 0U;
            void* allocation = nullptr;
            const mis_status read_status = provider->read(
                provider->context, path.c_str(), &data, &size, &allocation);
            if (read_status != MIS_STATUS_OK) {
                set_error(out_error, read_status, path + ": resource read failed");
                return read_status;
            }
            const std::string contents(reinterpret_cast<const char*>(data), size);
            provider->release(provider->context, allocation);

            uint32_t line_number = 1U;
            size_t cursor = 0U;
            while (cursor <= contents.size()) {
                const size_t end = contents.find('\n', cursor);
                const size_t length = end == std::string::npos ? contents.size() - cursor : end - cursor;
                const ParsedEntry entry = parse_line(
                    std::string_view(contents).substr(cursor, length), path, line_number);
                if (!entry.picture_key.empty()) {
                    merged[entry.picture_key] = entry;
                }
                if (end == std::string::npos) {
                    break;
                }
                cursor = end + 1U;
                ++line_number;
            }
        }
    } catch (const std::bad_alloc&) {
        set_error(out_error, MIS_STATUS_OUT_OF_MEMORY, "event media catalog allocation failed");
        return MIS_STATUS_OUT_OF_MEMORY;
    } catch (const ParseFailure& failure) {
        set_error(out_error, MIS_STATUS_PARSE_ERROR, error_message(failure));
        return MIS_STATUS_PARSE_ERROR;
    }

    auto catalog = std::make_unique<mis_event_media_catalog>();
    catalog->entries.reserve(merged.size());
    for (auto& [key, entry] : merged) {
        catalog->entries.push_back(std::move(entry));
    }
    *out_catalog = catalog.release();
    set_error(out_error, MIS_STATUS_OK, "");
    return MIS_STATUS_OK;
}

extern "C" MIS_API size_t mis_event_media_count(
    const mis_event_media_catalog* catalog) {
    return catalog == nullptr ? 0U : catalog->entries.size();
}

extern "C" MIS_API mis_status mis_event_media_get(
    const mis_event_media_catalog* catalog,
    size_t index,
    mis_event_media_entry* out_entry) {
    if (catalog == nullptr || out_entry == nullptr || index >= catalog->entries.size()) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    const ParsedEntry& entry = catalog->entries[index];
    out_entry->picture_key = entry.picture_key.c_str();
    out_entry->resource_path = entry.resource_path.c_str();
    out_entry->loop = entry.loop ? 1U : 0U;
    out_entry->source_file = entry.source_file.c_str();
    out_entry->source_line = entry.source_line;
    return MIS_STATUS_OK;
}

extern "C" MIS_API void mis_event_media_release(
    mis_event_media_catalog* catalog) {
    delete catalog;
}
