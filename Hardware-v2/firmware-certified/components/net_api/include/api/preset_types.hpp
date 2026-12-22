// uses-cert: stamp-file GOLD 8B4B-B71F-BF04-19E4
/// @file
/// The values of the sound presets and the bank as the app sees it.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "api/api_constants.hpp"
#include "api/api_error.hpp"
#include "api/enhancement_control.hpp"
#include "api/preset_constants.hpp"
#include "core/bounded.hpp"

namespace api {

/// A place of the listener, 0 to 9.
using UserPresetSlot = core::Bounded<std::uint8_t, UserSlotRange>;

/// Gain of one band of a preset.
using PresetGain = core::Bounded<double, PresetGainRange>;

/// The id of a preset: a factory one, 0 to 5, or a user one, 10 to 19.
// uses-cert: stamp GOLD 48CE-7905-48FA-8073
class SoundPresetId {
public:
    /// The id, or OutOfRange.
    [[nodiscard]] static std::expected<SoundPresetId, ApiError> make(
        std::int64_t value);

    /// Its number.
    // uses-cert: stamp GOLD E270-0938-49DB-A01F
    [[nodiscard]] std::uint8_t value() const noexcept { return value_; }

private:
    // uses-cert: stamp GOLD CFCF-9728-AF1D-F616
    explicit SoundPresetId(std::uint8_t value) : value_(value) {}

    std::uint8_t value_;
};

/// A preset name: 1 to 15 bytes of UTF-8 without control characters,
/// quotes or backslashes.
// uses-cert: stamp GOLD 80C4-11D5-1B92-B4C2
class PresetName {
public:
    /// The name, or OutOfRange.
    [[nodiscard]] static std::expected<PresetName, ApiError> make(
        std::string_view text);

    /// Its text.
    // uses-cert: stamp GOLD A2B9-E46F-B1A2-50A9
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD 1D2B-9344-B97A-25A9
    explicit PresetName(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

/// One band of a preset.
// uses-cert: stamp GOLD 9DBE-C15F-CC86-5DB0
struct PresetBand {
    /// Its gain.
    PresetGain gain = PresetGain::fixed(PresetGainRange::kStart);
};

/// One stored sound.
// uses-cert: stamp GOLD A3EF-A0A2-8DD9-2BD7
struct SoundPreset {
    /// Id.
    SoundPresetId id;
    /// Name.
    PresetName name;
    /// Gains of the equalizer bands, in order.
    std::array<PresetBand, kEqBandCount> eq;
    /// Stereo level.
    EnhanceLevel stereo;
    /// Bass level.
    EnhanceLevel bass;
};

/// The preset each kind of source starts with, if any.
// uses-cert: stamp GOLD 9672-743F-5C19-BFB8
struct PresetDefaults {
    /// For the radio.
    std::optional<SoundPresetId> radio;
    /// For the streams.
    std::optional<SoundPresetId> stream;
};

/// Every preset, the defaults and the last one used.
// uses-cert: stamp GOLD C1AA-2FBA-3EE8-93F5
struct PresetBankView {
    /// The factory presets, in order.
    std::vector<SoundPreset> factory;
    /// The user presets by slot; an empty slot holds nothing.
    std::array<std::optional<SoundPreset>, kUserPresetSlots> user{};
    /// The defaults.
    PresetDefaults defaults;
    /// The preset used last.
    std::optional<SoundPresetId> last;
};

}  // namespace api
