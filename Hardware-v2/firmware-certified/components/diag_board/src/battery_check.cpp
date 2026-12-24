// uses-cert: stamp-file GOLD 92EE-F604-F51B-0101
/// @file
/// Verdict of the battery faults.

#include "diag_board/battery_check.hpp"

#include "diag_board/bus_error_detail.hpp"
#include "diag_board/diag_board_constants.hpp"
#include "power/fault_set.hpp"

namespace diag {

namespace {

/// The verdict of one reading; anything but a clean status fails.
// uses-cert: stamp GOLD C404-813B-EA56-5C7A
Reading verdictOf(
    const platform::PlatformResult<power::ChargerStatus>& status,
    std::uint32_t nowMs) noexcept
{
    if (!status.has_value()) {
        return makeReading(Outcome::Failed, busErrorDetail(status.error()),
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

// uses-cert: stamp GOLD F8D1-537F-A010-37AC
void BatteryCheck::onStatus(
    const platform::PlatformResult<power::ChargerStatus>& status,
    std::uint32_t nowMs)
{
    cell_.publish(verdictOf(status, nowMs));
}

// uses-cert: stamp GOLD C215-E3E7-1060-1067
Reading BatteryCheck::read() const
{
    return cell_.read();
}

}  // namespace diag
