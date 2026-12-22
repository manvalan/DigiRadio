// uses-cert: stamp-file GOLD DC93-10C5-78A9-9E98
/// @file
/// Verdict of the charger.

#include "diag_board/charger_check.hpp"

#include <cstddef>

#include "diag_board/bus_error_detail.hpp"
#include "diag_board/diag_board_constants.hpp"
#include "diag_board/hex_reading.hpp"
#include "diag_board/reading_stamp.hpp"
#include "power/fault_set.hpp"

namespace diag {

static_assert(kSafeConfigDetails.size() ==
                  static_cast<std::size_t>(platform::PlatformError::Denied) +
                      1,
              "kSafeConfigDetails needs one word for every PlatformError");

namespace {

/// The words of a failed configuration; NotPowered is the closed bus.
// uses-cert: stamp GOLD B6D8-5850-BE8A-285E
const char* configDetailOf(platform::PlatformError error) noexcept
{
    return error == platform::PlatformError::NotPowered
        ? kBusUnavailableDetail
        : kSafeConfigDetails[static_cast<std::size_t>(error)];
}

/// The present faults that count with this declaration, as a byte.
// uses-cert: stamp GOLD 6EEC-23C9-A0FD-B972
unsigned countedFaults(const power::FaultSet& present,
                       power::BatteryFitted fitted) noexcept
{
    const unsigned raw = present.raw().value();
    if (fitted == power::BatteryFitted::Yes) {
        return raw;
    }
    const unsigned ignored = power::kBatteryFaultBit.value() |
                             power::kNtcFaultMask.value();
    return raw & ~ignored;
}

/// The verdict of one reading, the configuration left aside.
// uses-cert: stamp GOLD 66C2-5D15-18E0-1D94
Reading verdictOf(
    const platform::PlatformResult<power::ChargerStatus>& status,
    power::BatteryFitted fitted, std::uint32_t nowMs) noexcept
{
    if (!status.has_value()) {
        const bool closed =
            status.error() == platform::PlatformError::NotPowered;
        return makeReading(Outcome::Failed,
                           closed ? kBusUnavailableDetail
                                  : busErrorDetail(status.error()),
                           nowMs);
    }
    const power::FaultSet& present = status->faults.present;
    if (countedFaults(present, fitted) != 0) {
        const std::uint8_t byte[] = {present.raw().value()};
        return makeHexReading(Outcome::Failed, {kChargerFaultWords, byte},
                              nowMs);
    }
    return makeReading(Outcome::Passed, kOkDetail, nowMs);
}

}  // namespace

// uses-cert: stamp GOLD 9874-08E4-3735-136D
void ChargerCheck::onSafeConfig(
    const platform::PlatformResult<power::StartupReport>& report,
    core::Instant<core::ms> at)
{
    if (report.has_value()) {
        safeConfig_ = SafeConfig::Applied;
        return;
    }
    safeConfig_ = SafeConfig::Failed;
    cell_.publish(makeReading(Outcome::Failed,
                              configDetailOf(report.error()), stampOf(at)));
}

/// A clean reading is a pass only over an applied configuration.
// uses-cert: stamp GOLD CB7C-9F81-468C-08B7
void ChargerCheck::onStatus(
    const platform::PlatformResult<power::ChargerStatus>& status,
    std::uint32_t nowMs)
{
    if (safeConfig_ == SafeConfig::Failed) {
        return;
    }
    const Reading verdict = verdictOf(status, fitted_, nowMs);
    const bool unconfigured = verdict.outcome == Outcome::Passed &&
                              safeConfig_ != SafeConfig::Applied;
    cell_.publish(unconfigured
                      ? makeReading(Outcome::NotRun, kNotReadDetail)
                      : verdict);
}

// uses-cert: stamp GOLD 6755-CB35-D09C-B09F
Reading ChargerCheck::read() const
{
    return cell_.read();
}

}  // namespace diag
