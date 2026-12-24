// uses-cert: stamp-file GOLD 58BD-6BC8-E336-C7C3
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
// uses-cert: stamp GOLD 89B5-39BD-0475-1614
class SoundPresetId {
public:
    /// The id, or OutOfRange.
    [[nodiscard]] static std::expected<SoundPresetId, ApiError> make(
        std::int64_t value);

    /// Its number.
    // uses-cert: stamp GOLD 6F1A-24B2-F541-A4C3
    [[nodiscard]] std::uint8_t value() const noexcept { return value_; }

private:
    // uses-cert: stamp GOLD 162D-60ED-74DB-4E9C
    explicit SoundPresetId(std::uint8_t value) : value_(value) {}

    std::uint8_t value_;
};

/// A preset name: 1 to 15 bytes of UTF-8 without control characters,
/// quotes or backslashes.
// uses-cert: stamp GOLD B8DB-E64B-99CB-D89C
class PresetName {
public:
    /// The name, or OutOfRange.
    [[nodiscard]] static std::expected<PresetName, ApiError> make(
        std::string_view text);

    /// Its text.
    // uses-cert: stamp GOLD 78E9-48B8-6400-5BB4
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD A56A-4CB4-C41D-29DB
    explicit PresetName(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

/// One band of a preset.
// uses-cert: stamp GOLD D875-BC58-556B-4252
struct PresetBand {
    /// Its gain.
    PresetGain gain = PresetGain::fixed(PresetGainRange::kStart);
};

/// One stored sound.
// uses-cert: stamp GOLD 7ECD-57E5-28C4-34EC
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
// uses-cert: stamp GOLD 9563-8EC0-FA79-24AC
struct PresetDefaults {
    /// For the radio.
    std::optional<SoundPresetId> radio;
    /// For the streams.
    std::optional<SoundPresetId> stream;
};

/// Every preset, the defaults and the last one used.
// uses-cert: stamp GOLD 308F-3532-57EA-1AB0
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
