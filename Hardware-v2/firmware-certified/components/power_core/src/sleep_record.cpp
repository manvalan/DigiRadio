// uses-cert: stamp-file GOLD 267A-012B-485F-A133
/// @file
/// The reason of the return, read and cleared once per boot.
#include "power/sleep_record.hpp"

#include <tuple>

#include "power/sleep_constants.hpp"

namespace power {

namespace {

/// The reason in the memory, or none when the memory was not written by
/// this firmware or holds a number off the list: never a made-up reason.
// uses-cert: stamp GOLD E7AC-393D-FBBB-D9D7
std::optional<SleepReturn> reasonIn(
    const std::optional<RetainedSleep>& kept) noexcept
{
    if (!kept || kept->magic != kSleepRetainedMagic ||
        kept->value > static_cast<std::uint8_t>(kLastSleepReturn)) {
        return std::nullopt;
    }
    return static_cast<SleepReturn>(kept->value);
}

}  // namespace

// uses-cert: stamp GOLD E2A9-D70E-644D-388C
RetainedSleepRecord::RetainedSleepRecord(IRetainedSleepStore& kept) noexcept
    : kept_{kept}, atBoot_{reasonIn(kept.load())}
{
    // Cleared only once copied: the health shows it until the next restart.
    // A clear that fails shows the same reason once more, never a new one.
    std::ignore = kept_.clear();
}

// uses-cert: stamp GOLD E992-C185-3604-FC56
void RetainedSleepRecord::note(SleepReturn why) noexcept
{
    // The restart goes on whatever the store says (Architetto, 27/12).
    std::ignore = kept_.save(
        RetainedSleep{kSleepRetainedMagic, static_cast<std::uint8_t>(why)});
}

// uses-cert: stamp GOLD 5528-B078-6AC5-F58E
std::optional<SleepReturn> RetainedSleepRecord::lastReturn() const noexcept
{
    return atBoot_;
}

}  // namespace power
