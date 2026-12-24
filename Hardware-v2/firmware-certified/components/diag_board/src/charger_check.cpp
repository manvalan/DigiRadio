// uses-cert: stamp-file GOLD 870E-A626-A4C9-8FCE
/// @file
/// Verdict of the charger.

#include "diag_board/charger_check.hpp"

#include <cstddef>

#include "diag_board/bus_error_detail.hpp"
#include "diag_board/diag_board_constants.hpp"
#include "diag_board/hex_reading.hpp"
#include "diag/reading_stamp.hpp"
#include "power/fault_set.hpp"

namespace diag {

static_assert(kSafeConfigDetails.size() ==
                  static_cast<std::size_t>(platform::PlatformError::Denied) +
                      1,
              "kSafeConfigDetails needs one word for every PlatformError");

namespace {

/// The words of a failed configuration; NotPowered is the closed bus.
// uses-cert: stamp GOLD 2F8A-3F81-0955-A700
const char* configDetailOf(platform::PlatformError error) noexcept
{
    return error == platform::PlatformError::NotPowered
        ? kBusUnavailableDetail
        : kSafeConfigDetails[static_cast<std::size_t>(error)];
}

/// The words of a charger that was not identified, so never written.
// uses-cert: stamp GOLD 1C48-16D4-783D-5E23
const char* unidentifiedDetailOf(power::ChargerIdentity identity) noexcept
{
    return identity == power::ChargerIdentity::Unread
        ? kUnreadChargerDetail
        : kOtherChargerDetail;
}

/// The words of a failed start of the charger. A closed bus stays
/// bus_unavailable: REG14 could not even be asked for.
// uses-cert: stamp GOLD CD89-A8B5-5342-7BDE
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
// uses-cert: stamp GOLD A2FE-8042-56D6-744F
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
// uses-cert: stamp GOLD ADB0-0D0E-3546-B814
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

// uses-cert: stamp GOLD 6A2E-8FE7-B9CF-F129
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
// uses-cert: stamp GOLD D8A0-AAAA-2B1C-F017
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

// uses-cert: stamp GOLD 68D7-9726-FC66-E128
Reading ChargerCheck::read() const
{
    return cell_.read();
}

}  // namespace diag
