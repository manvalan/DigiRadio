// uses-cert: stamp-file GOLD B1DA-8DFE-4B2D-D719
/// @file
/// Verdict of the fuel gauge.

#include "diag_board/gauge_check.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

namespace {

/// True for figures that a cell gives: not zero, not a blank register.
// uses-cert: stamp GOLD 746A-D0DD-5784-8CBC
bool isPlausible(const power::BatteryLevel& level) noexcept
{
    return level.voltage.value() > 0 &&
           level.voltage < kGaugeFullScale &&
           level.charge.value() != kBlankGaugeRegister;
}

/// The words of a reading, or kOkDetail for a good one.
// uses-cert: stamp GOLD 0F73-19BA-9167-E6DC
const char* detailOf(
    const platform::PlatformResult<power::GaugeReading>& reading) noexcept
{
    switch (power::diagFault(reading)) {
    case power::GaugeFault::Absent:
        return kGaugeAbsentDetail;
    case power::GaugeFault::NotAGauge:
        return kNotAGaugeDetail;
    case power::GaugeFault::BusError:
        return kBusErrorDetail;
    case power::GaugeFault::None:
        break;
    }
    const bool plausible = reading->level && isPlausible(*reading->level);
    return plausible ? kOkDetail : kImplausibleDetail;
}

/// The verdict of one reading taken at the given uptime.
// uses-cert: stamp GOLD 1394-9AE2-F5A5-1F0B
Reading verdictOf(
    const platform::PlatformResult<power::GaugeReading>& reading,
    std::uint32_t nowMs) noexcept
{
    if (nowMs < kGaugeWarmUp.value()) {
        return makeReading(Outcome::NotRun, kWarmingDetail, nowMs);
    }
    const std::string_view detail = detailOf(reading);
    const Outcome outcome =
        detail == kOkDetail ? Outcome::Passed : Outcome::Failed;
    return makeReading(outcome, detail, nowMs);
}

}  // namespace

// uses-cert: stamp GOLD E145-33FA-2D20-2E1A
void GaugeCheck::onReading(
    const platform::PlatformResult<power::GaugeReading>& reading,
    std::uint32_t nowMs)
{
    cell_.publish(verdictOf(reading, nowMs));
}

// uses-cert: stamp GOLD 1C7D-21FE-AD9B-CCC5
Reading GaugeCheck::read() const
{
    return cell_.read();
}

}  // namespace diag
