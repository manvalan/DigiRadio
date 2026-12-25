// uses-cert: stamp-file GOLD 905F-CE83-B579-FC2E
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
// uses-cert: stamp GOLD 080D-CD48-93EE-C637
struct SceneRecord {
    /// The record of the scene. Mutes and the speaker level are left out.
    [[nodiscard]] static std::vector<std::uint8_t> encode(
        const mixer::MixScene& scene);

    /// The record of a cleared slot.
    [[nodiscard]] static std::vector<std::uint8_t> empty();

    /// Appends the payload of the scene, for a record that holds one.
    static void appendPayload(std::vector<std::uint8_t>& out,
                              const mixer::MixScene& scene);

    /// The scene of a payload, or nothing when its length or one of its
    /// values is refused.
    [[nodiscard]] static std::optional<mixer::MixScene> fromPayload(
        std::span<const std::uint8_t> payload);

    /// The scene of the record, nothing for a cleared one, or why the bytes
    /// are refused. A scene comes back with every mute passing and the
    /// speaker at unity.
    [[nodiscard]] static std::expected<std::optional<mixer::MixScene>,
                                       RecordError>
    decode(std::span<const std::uint8_t> bytes);
};

}  // namespace dsp
