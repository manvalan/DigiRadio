// uses-cert: stamp-file GOLD 4338-C088-6838-83D8
/// @file
/// Driver of the BQ25896 charger: safe charge configuration and status.
#pragma once

#include <cstdint>

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896_io.hpp"
#include "power/charge_limit.hpp"
#include "power/charger_status.hpp"

namespace power {

/// Whether the watchdog had expired before the configuration.
enum class WatchdogHistory : std::uint8_t {
    /// It had not.
    NotExpired,
    /// It had, so the registers were back at their defaults.
    Expired,
};

/// What the charger reported after it was configured.
// uses-cert: stamp GOLD DD84-0E6D-3842-D8CD
struct StartupReport {
    /// Whether the watchdog had expired before the configuration.
    WatchdogHistory watchdog;
    /// REG0C as read once; it holds the latched, earlier faults.
    FaultSet latched;
};

/// The BQ25896 on the board bus. A bus failure keeps its own error; a
/// register that does not read back as written fails with Driver, because
/// the chip did not do what the driver asked.
// uses-cert: stamp GOLD A9A6-9D79-4B64-894A
class Bq25896 {
public:
    /// Uses the bus without talking to the charger yet.
    // uses-cert: stamp GOLD 0F45-F28B-CF13-B194
    explicit Bq25896(platform::II2cBus& bus) noexcept : io_{bus} {}

    /// Sets the charge current first, then disables the watchdog, checks
    /// the current again (an expiry in between restores 2048 mA), sets
    /// SYS_MIN to 3.7 V and reads REG0C. Each write keeps the other bits
    /// and is read back. Stops at the first failure.
    [[nodiscard]] platform::PlatformResult<StartupReport> configureSafeCharge(
        const ChargeLimit& limit);

    /// Reads REG0B, then REG0C twice, on every call. REG0C answers first
    /// with the faults latched since its previous read, then with the
    /// present ones (p.45). A failed read is its error, never a default
    /// status.
    [[nodiscard]] platform::PlatformResult<ChargerStatus> status();

private:
    /// Writes the current, the watchdog and the system voltage, in order.
    [[nodiscard]] platform::PlatformStatus applySafeSettings(
        const ChargeLimit& limit);

    /// Reads REG0C twice: the latched faults, then the present ones.
    [[nodiscard]] platform::PlatformResult<FaultReading> readFaults();

    /// Reads REG0C once and describes it.
    [[nodiscard]] platform::PlatformResult<StartupReport> readStartupReport();

    Bq25896Io io_;
};

}  // namespace power
