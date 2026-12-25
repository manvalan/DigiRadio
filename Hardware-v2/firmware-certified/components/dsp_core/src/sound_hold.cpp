// uses-cert: stamp-file GOLD 3C91-61A1-7B67-513A
/// @file
/// The reasons in force, one bit each.

#include "dsp/sound_hold.hpp"

#include <bit>
#include <utility>

namespace dsp {

namespace {

/// The bit of one reason.
// uses-cert: stamp GOLD 4761-2DE5-2609-F097
std::uint8_t bitOf(HoldReason reason) noexcept
{
    return static_cast<std::uint8_t>(1U << std::to_underlying(reason));
}

}  // namespace

// uses-cert: stamp GOLD 1453-9CEA-7E3A-A546
void SoundHold::hold(HoldReason reason) noexcept
{
    held_.fetch_or(bitOf(reason));
}

// uses-cert: stamp GOLD E5C9-4D05-917A-5AC4
void SoundHold::release(HoldReason reason) noexcept
{
    held_.fetch_and(static_cast<std::uint8_t>(~bitOf(reason)));
}

// uses-cert: stamp GOLD 4FE2-5BE7-6B5B-9A9C
std::optional<HoldReason> SoundHold::reason() const noexcept
{
    const std::uint8_t held = held_.load();
    if (held == 0) {
        return std::nullopt;
    }
    return static_cast<HoldReason>(std::countr_zero(held));
}

}  // namespace dsp
