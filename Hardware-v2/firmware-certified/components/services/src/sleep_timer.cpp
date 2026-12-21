// uses-cert: stamp-file GOLD FAF6-BFB8-9CB5-F53C
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

#include "svc/sleep_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 8E72-C055-FC7C-6CCC
std::expected<void, SleepError> SleepTimer::start(std::uint32_t minutes,
                                                  std::uint32_t nowMs)
{
    if (minutes < kMinSleepMinutes || minutes > kMaxSleepMinutes) {
        return std::unexpected(SleepError::OutOfRange);
    }
    countdown_ = Countdown{nowMs, minutes * kMsPerSleepMinute};
    return {};
}

// uses-cert: stamp GOLD 4252-A3BE-7E17-85FE
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

}  // namespace svc
