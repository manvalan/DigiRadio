// uses-cert: stamp-file GOLD 9D9A-0448-F836-99D6
/// @file
/// Verdict of the battery faults.

#include "diag_board/battery_check.hpp"

#include "diag_board/bus_error_detail.hpp"
#include "diag_board/diag_board_constants.hpp"
#include "power/fault_set.hpp"

namespace diag {

namespace {

/// The verdict of one reading; anything but a clean status fails.
// uses-cert: stamp GOLD 3CD0-E76D-00DD-1651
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
