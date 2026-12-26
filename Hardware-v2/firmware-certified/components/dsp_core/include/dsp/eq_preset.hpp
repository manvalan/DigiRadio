// uses-cert: stamp-file GOLD 3BCC-9F77-D638-B48B
/// @file
/// A named curve, and how a preset is called. Pure values.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <string_view>
#include <variant>

#include "core/bounded.hpp"
#include "dsp/eq_curve.hpp"
#include "dsp/preset_constants.hpp"

namespace dsp {

/// The presets the radio ships with.
enum class FactoryPreset : std::uint8_t {
    Neutral,
    Music,
    Bass,
    Classical,
    Voice,
    Night,
    Rock,
    Pop,
    Dance,
    Live,
    LargeHall,
    Jazz,
};

/// The place of a preset the user saved.
using UserPresetSlot = core::Bounded<std::uint8_t, UserPresetSlotRange>;

/// A factory preset or a user slot.
using PresetId = std::variant<FactoryPreset, UserPresetSlot>;

/// Why a preset is refused.
enum class PresetError : std::uint8_t {
    /// Nothing is saved under that name.
    UnknownPreset,
    /// A factory preset cannot be changed.
    ReadOnlyPreset,
};

/// The name of a preset: one byte at least, no more than the longest.
// uses-cert: stamp GOLD B86E-0DA4-9704-EBD4
class PresetName {
public:
    /// The name of that text, or the side its length falls out of.
    [[nodiscard]] static std::expected<PresetName, core::RangeError> make(
        std::string_view text) noexcept;

    /// The text, valid as long as the name.
    [[nodiscard]] std::string_view view() const noexcept;

    /// Same name.
    [[nodiscard]] bool operator==(const PresetName&) const noexcept = default;

private:
    PresetName() = default;

    std::array<char, kPresetNameMaxBytes> text_{};
    std::uint8_t length_{};
};

/// A curve and its name.
// uses-cert: stamp GOLD 5BD7-3C49-5668-4D26
struct EqPreset {
    /// What the user reads.
    PresetName name;
    /// What the equalizer plays.
    EqCurve curve;

    /// Same preset.
    [[nodiscard]] bool operator==(const EqPreset&) const noexcept = default;
};

}  // namespace dsp
