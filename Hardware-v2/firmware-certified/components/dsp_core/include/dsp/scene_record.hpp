// uses-cert: stamp-file GOLD 1013-3A89-C06B-C2F2
/// @file
/// Stored form of a scene of the mixer. The layout of the payload is in
/// dsp/scene_record_constants.hpp.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "dsp/mix_scene.hpp"
#include "dsp/record_frame.hpp"

namespace dsp {

/// Turns a scene, or a cleared slot, into the bytes that are stored.
// uses-cert: stamp GOLD 334A-C864-BB13-2DF1
struct SceneRecord {
    /// The record of the scene. Mutes and the speaker level are left out.
    [[nodiscard]] static std::vector<std::uint8_t> encode(
        const mixer::MixScene& scene);

    /// The record of a cleared slot.
    [[nodiscard]] static std::vector<std::uint8_t> empty();

    /// The scene of the record, nothing for a cleared one, or why the bytes
    /// are refused. A scene comes back with every mute passing and the
    /// speaker at unity.
    [[nodiscard]] static std::expected<std::optional<mixer::MixScene>,
                                       RecordError>
    decode(std::span<const std::uint8_t> bytes);
};

}  // namespace dsp
