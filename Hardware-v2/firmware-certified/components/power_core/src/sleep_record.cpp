// uses-cert: stamp-file GOLD F47D-4E9D-8462-96E7
/// @file
/// The reason of the return, read and cleared once per boot.
#include "power/sleep_record.hpp"

#include "power/sleep_constants.hpp"

namespace power {

namespace {

/// The reason in the memory, or none when the memory was not written by
/// this firmware or holds a number off the list: never a made-up reason.
// uses-cert: stamp GOLD 267E-9168-8ED4-C324
std::optional<SleepReturn> reasonIn(const RetainedSleep& kept) noexcept
{
    if (kept.magic != kSleepRetainedMagic ||
        kept.value > static_cast<std::uint8_t>(kLastSleepReturn)) {
        return std::nullopt;
    }
    return static_cast<SleepReturn>(kept.value);
}

}  // namespace

// uses-cert: stamp GOLD 5865-6161-2471-2C81
RetainedSleepRecord::RetainedSleepRecord(RetainedSleep& kept) noexcept
    : kept_{kept}, atBoot_{reasonIn(kept)}
{
    // Cleared only once copied: the health shows it until the next restart.
    kept_ = RetainedSleep{};
}

// uses-cert: stamp GOLD B03A-40F3-DD34-4412
void RetainedSleepRecord::note(SleepReturn why) noexcept
{
    kept_ = RetainedSleep{kSleepRetainedMagic,
                          static_cast<std::uint8_t>(why)};
}

// uses-cert: stamp GOLD 6374-AEDC-9C83-A85F
std::optional<SleepReturn> RetainedSleepRecord::lastReturn() const noexcept
{
    return atBoot_;
}

}  // namespace power
