// uses-cert: stamp-file GOLD FE15-F503-BB93-86FA
/// @file
/// The word held by one parameter cell of the DSP program.
#pragma once

#include <cstdint>

namespace dsp {

/// A cell word, 8.24 or whole number. Not an integer to the rest of the code:
/// it is neither made from one nor added by accident.
// uses-cert: stamp GOLD 33C4-1D17-802D-4108
class ParamWord {
public:
    /// The word with this value.
    // uses-cert: stamp GOLD CFF3-654D-DF95-7DAB
    explicit constexpr ParamWord(std::int32_t value) noexcept
        : value_(value) {}

    /// The value as the chip holds it.
    // uses-cert: stamp GOLD 2725-6C31-BD50-A6B4
    [[nodiscard]] constexpr std::int32_t value() const noexcept
    {
        return value_;
    }

private:
    std::int32_t value_;
};

}  // namespace dsp
