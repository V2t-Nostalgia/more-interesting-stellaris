// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <cstdint>
namespace mis::media {
using View=ID3D11ShaderResourceView;
using Microsoft::WRL::ComPtr;
// Private to the resident host. Never a game object or an SDK handle.
struct Target {
    uint64_t world{}, revision{}, audience{}, caller{};
    unsigned windows{}, distinctAudiences{};
    bool dedicated{}, complete{}, localSinglePlayer{}, dispatch{};
    uint32_t width{},height{};
    ComPtr<View> original;
};
enum class Restore { restored, displaced, fault };
struct Provider {
    // A trusted host must guarantee a serialized pre-invalidation barrier.
    bool preInvalidate{}, renderOwner{};
    bool (*resolve)(const char*,Target&) noexcept;
    // Recheck the complete grant, identity and original view before replacing.
    // False must leave the target unchanged. Retain no references to Target.
    bool (*install)(const Target&,View*) noexcept;
    // Compare identity and current view before restoring. Permission may have ended.
    Restore (*restore)(const Target&,View*) noexcept;
};
bool prepare(Provider) noexcept; // once, before first host()
bool invalidate() noexcept; // synchronous, BEFORE visibility, world or device changes
bool shutdown() noexcept; // BEFORE provider goes away, no further dispatch
}
