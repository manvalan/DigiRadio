// uses-cert: stamp-file GOLD 3AA0-C98F-8C9D-9311
/// @file
/// The name of a preset.

#include "dsp/eq_preset.hpp"

#include <algorithm>

namespace dsp {

// uses-cert: stamp GOLD AEF1-C7A4-89C1-2F6D
std::expected<PresetName, core::RangeError> PresetName::make(
    std::string_view text) noexcept
{
    if (text.empty()) {
        return std::unexpected(core::RangeError::BelowMin);
    }
    if (text.size() > kPresetNameMaxBytes) {
        return std::unexpected(core::RangeError::AboveMax);
    }
    PresetName name;
    std::ranges::copy(text, name.text_.begin());
    name.length_ = static_cast<std::uint8_t>(text.size());
    return name;
}

// uses-cert: stamp GOLD 093A-C789-FB6B-A3C4
std::string_view PresetName::view() const noexcept
{
    return {text_.data(), length_};
}

}  // namespace dsp
