// uses-cert: stamp-file GOLD 8AF1-83B6-5F86-06AE
/// @file
/// The raw status words last read from the chip, kept for diagnosis.
#pragma once

#include <cstdint>
#include <optional>

#include "dsp/core_probe_port.hpp"
#include "dsp/healthy_read.hpp"

namespace dsp {

/// Content of PLL_LOCK as read. A type of its own until core::RegisterValue
/// exists.
enum class PllLockWord : std::uint16_t {};

/// What the chip answered, whether or not it was a good answer. A word is
/// empty while the register was not read or the bus failed.
// uses-cert: stamp GOLD A3F7-417C-53D2-65C6
struct ChipWords {
    /// CORE_STATUS.
    std::optional<CoreStatusWord> status{};
    /// PLL_LOCK, read by the start only.
    std::optional<PllLockWord> pll{};
};

/// The word of a register read, empty when the bus gave none.
template <class Word>
// uses-cert: stamp GOLD A12D-61F5-A16E-7D15
[[nodiscard]] std::optional<Word> wordOf(const RegisterRead& read)
{
    if (!read) {
        return std::nullopt;
    }
    return Word{*read};
}

}  // namespace dsp
