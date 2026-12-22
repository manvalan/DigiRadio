// uses-cert: stamp-file GOLD 90AA-0919-BE4D-DCD1
/// @file
/// Verdict of the battery faults.

#include "diag_board/battery_check.hpp"

#include "diag_board/diag_board_constants.hpp"
#include "power/fault_set.hpp"

namespace diag {

namespace {

/// The words of a failed reading of the charger.
// uses-cert: stamp GOLD CB88-6D20-8F5D-C2ED
const char* errorDetailOf(platform::PlatformError error) noexcept
{
    if (error == platform::PlatformError::Nack) {
        return kNackDetail;
    }
    return error == platform::PlatformError::Timeout ? kTimeoutDetail
                                                     : kBusErrorDetail;
}

/// The verdict of one reading; anything but a clean status fails.
// uses-cert: stamp GOLD 531D-A57E-8523-AA95
Reading verdictOf(
    const platform::PlatformResult<power::ChargerStatus>& status,
    std::uint32_t nowMs) noexcept
{
    if (!status.has_value()) {
        return makeReading(Outcome::Failed, errorDetailOf(status.error()),
                           nowMs);
    }
    if (status->faults.present.battery() == power::FaultState::Raised) {
        return makeReading(Outcome::Failed, kBatteryFaultDetail, nowMs);
    }
    if (status->faults.present.thermistor() == power::FaultState::Raised) {
        return makeReading(Outcome::Failed, kNtcFaultDetail, nowMs);
    }
    return makeReading(Outcome::Passed, kOkDetail, nowMs);
}

}  // namespace

// uses-cert: stamp GOLD 5BA3-5F61-C9E7-C6C8
void BatteryCheck::onStatus(
    const platform::PlatformResult<power::ChargerStatus>& status,
    std::uint32_t nowMs)
{
    cell_.publish(verdictOf(status, nowMs));
}

// uses-cert: stamp GOLD B347-A00D-0DBF-D215
Reading BatteryCheck::read() const
{
    return cell_.read();
}

}  // namespace diag
