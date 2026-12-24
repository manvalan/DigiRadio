// uses-cert: stamp-file GOLD 69F8-D9AA-6D2B-AACD
/// @file
/// The word held by one parameter cell of the DSP program.
#pragma once

#include <cstdint>

namespace dsp {

/// A cell word, 8.24 or whole number. Not an integer to the rest of the code:
/// it is neither made from one nor added by accident.
// uses-cert: stamp GOLD D9FC-ED2B-E827-5681
class ParamWord {
public:
    /// The word with this value.
    // uses-cert: stamp GOLD 29C2-3440-E305-C19B
    explicit constexpr ParamWord(std::int32_t value) noexcept
        : value_(value) {}

    /// The value as the chip holds it.
    // uses-cert: stamp GOLD 0B8C-FBEC-11FE-5AB3
    [[nodiscard]] constexpr std::int32_t value() const noexcept
    {
        return value_;
    }

private:
    std::int32_t value_;
};

}  // namespace dsp
