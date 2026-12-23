// uses-cert: stamp-file GOLD B33B-B0B5-9F92-7BED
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
// uses-cert: stamp GOLD DC20-9ACC-114D-DE94
struct ChipWords {
    /// CORE_STATUS.
    std::optional<CoreStatusWord> status{};
    /// PLL_LOCK, read by the start only.
    std::optional<PllLockWord> pll{};
};

/// The word of a register read, empty when the bus gave none.
template <class Word>
// uses-cert: stamp GOLD 97D0-DA24-F05A-A06E
[[nodiscard]] std::optional<Word> wordOf(const RegisterRead& read)
{
    if (!read) {
        return std::nullopt;
    }
    return Word{*read};
}

}  // namespace dsp
