// uses-cert: stamp-file GOLD EE09-0D15-45A4-622C
/// @file
/// A short text that names a station, or a part of such a name.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "radio/radio_error.hpp"
#include "radio/scan_constants.hpp"

namespace radio {

/// At most kStationTextBytes bytes without control characters.
// uses-cert: stamp GOLD 5C04-03EB-ADC2-A461
class StationText {
public:
    /// The empty text.
    StationText() = default;

    /// Accepts a text that fits and has no control character; BadArgument
    /// otherwise.
    [[nodiscard]] static RadioResult<StationText> make(
        std::string_view text) noexcept;

    /// The text when make() accepts it, the empty text otherwise.
    [[nodiscard]] static StationText fitted(std::string_view text) noexcept;

    /// The bytes.
    [[nodiscard]] std::string_view text() const noexcept;

    /// Whether there is no byte.
    [[nodiscard]] bool isEmpty() const noexcept;

    /// Whether part is in this text, ignoring the case of ASCII letters.
    /// The empty part is in every text.
    [[nodiscard]] bool contains(const StationText& part) const noexcept;

private:
    std::array<char, kStationTextBytes> bytes_{};
    std::size_t size_ = 0;
};

}  // namespace radio
