// uses-cert: stamp-file GOLD 3CAF-B5EB-7408-0268
/// @file
/// Verdict of the fuel gauge.

#include "diag_board/gauge_check.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

namespace {

/// True for figures that a cell gives: not zero, not a blank register.
// uses-cert: stamp GOLD CAFE-6CD7-AFB8-0AD3
bool isPlausible(const power::BatteryLevel& level) noexcept
{
    return level.voltage.value() > 0 &&
           level.voltage < kGaugeFullScale &&
           level.charge.value() != kBlankGaugeRegister;
}

/// The words of a reading, or kOkDetail for a good one.
// uses-cert: stamp GOLD A833-9612-1C98-EADF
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
// uses-cert: stamp GOLD D279-9302-EC39-0C9F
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

// uses-cert: stamp GOLD 6518-4735-0948-5A6C
void GaugeCheck::onReading(
    const platform::PlatformResult<power::GaugeReading>& reading,
    std::uint32_t nowMs)
{
    cell_.publish(verdictOf(reading, nowMs));
}

// uses-cert: stamp GOLD A452-E93C-06A5-C13F
Reading GaugeCheck::read() const
{
    return cell_.read();
}

}  // namespace diag
