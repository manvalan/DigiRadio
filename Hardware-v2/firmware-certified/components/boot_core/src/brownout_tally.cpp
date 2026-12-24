// uses-cert: stamp-file GOLD 4ABF-09C2-FC9E-3CF6
/// @file
/// Counting of the boots that followed a brownout.

#include "boot/brownout_tally.hpp"

#include <limits>

namespace boot {

// uses-cert: stamp GOLD 4549-199B-9FBA-A196
void BrownoutTally::recordBoot(const IResetHistory& resets,
                               IBrownoutLog& log) noexcept
{
    const auto stored = log.brownoutCount();
    if (!stored.has_value()) {
        return;
    }
    count_ = *stored;
    if (resets.lastReset() != ResetKind::Brownout ||
        *stored == std::numeric_limits<std::uint8_t>::max()) {
        return;
    }
    const auto next = static_cast<std::uint8_t>(*stored + 1);
    if (log.storeBrownoutCount(next).has_value()) {
        count_ = next;
    }
}

// uses-cert: stamp GOLD 38FB-CA4D-5E1B-FC84
std::optional<std::uint8_t> BrownoutTally::count() const noexcept
{
    return count_;
}

}  // namespace boot
