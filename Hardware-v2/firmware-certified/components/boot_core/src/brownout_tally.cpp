// uses-cert: stamp-file GOLD BD2B-0B49-E0D4-CABD
/// @file
/// Counting of the boots that followed a brownout.

#include "boot/brownout_tally.hpp"

#include <limits>

namespace boot {

// uses-cert: stamp GOLD 3BAC-83E6-BE26-CEF5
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

// uses-cert: stamp GOLD 71F3-87D2-A859-7A7D
std::optional<std::uint8_t> BrownoutTally::count() const noexcept
{
    return count_;
}

}  // namespace boot
