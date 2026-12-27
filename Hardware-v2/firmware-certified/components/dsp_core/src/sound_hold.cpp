// uses-cert: stamp-file GOLD FB58-9DDD-BA1C-BCD8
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

// uses-cert: stamp GOLD CAC3-9F97-36DF-D57F
void SoundHold::hold(HoldReason reason) noexcept
{
    held_.fetch_or(bitOf(reason));
}

// uses-cert: stamp GOLD 4EC6-101C-D708-2937
void SoundHold::release(HoldReason reason) noexcept
{
    held_.fetch_and(static_cast<std::uint8_t>(~bitOf(reason)));
}

// uses-cert: stamp GOLD 9F37-5B33-5CD8-F746
std::optional<HoldReason> SoundHold::reason() const noexcept
{
    const std::uint8_t held = held_.load();
    if (held == 0) {
        return std::nullopt;
    }
    return static_cast<HoldReason>(std::countr_zero(held));
}

// uses-cert: stamp GOLD D034-3941-A6E9-F25B
bool SoundHold::holds(HoldReason reason) const noexcept
{
    return (held_.load() & bitOf(reason)) != 0;
}

}  // namespace dsp
