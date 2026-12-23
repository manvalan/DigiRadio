// uses-cert: stamp-file GOLD 58F0-A37B-AEF1-B232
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

/// The words of a charger that was not identified, so never written.
// uses-cert: stamp GOLD F8A9-E058-2EC7-0B6A
const char* unidentifiedDetailOf(power::ChargerIdentity identity) noexcept
{
    return identity == power::ChargerIdentity::Unread
        ? kUnreadChargerDetail
        : kOtherChargerDetail;
}

/// The words of a failed start of the charger. A closed bus stays
/// bus_unavailable: REG14 could not even be asked for.
// uses-cert: stamp GOLD 6974-7895-4B0C-3EE3
const char* startDetailOf(
    platform::PlatformError error,
    power::ChargerIdentity identity) noexcept
{
    const bool asked = error != platform::PlatformError::NotPowered;
    return asked && identity != power::ChargerIdentity::Confirmed
        ? unidentifiedDetailOf(identity)
        : configDetailOf(error);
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

// uses-cert: stamp GOLD E56E-F8EB-563E-DD20
void ChargerCheck::onSafeConfig(
    const platform::PlatformResult<power::StartupReport>& report,
    power::ChargerIdentity identity, core::Instant<core::ms> at)
{
    if (report.has_value()) {
        safeConfig_ = SafeConfig::Applied;
        return;
    }
    safeConfig_ = SafeConfig::Failed;
    cell_.publish(makeReading(Outcome::Failed,
                              startDetailOf(report.error(), identity),
                              stampOf(at)));
}

/// A clean reading is a pass only over an applied configuration.
// uses-cert: stamp GOLD 8FFF-E4ED-792B-747C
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

// uses-cert: stamp GOLD D76B-DB29-092E-5622
Reading ChargerCheck::read() const
{
    return cell_.read();
}

}  // namespace diag
