// uses-cert: stamp-file GOLD CD91-A104-BABE-7F50
/// @file
/// Driver of the BQ25896 charger: safe charge configuration and status.
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896_io.hpp"
#include "power/charge_limit.hpp"
#include "power/charger_measurements.hpp"
#include "power/charger_status.hpp"

namespace power {

/// Whether the watchdog had expired before the configuration.
enum class WatchdogHistory : std::uint8_t {
    /// It had not.
    NotExpired,
    /// It had, so the registers were back at their defaults.
    Expired,
};

/// Whether the start of the charger identified it.
enum class BootIdentity : std::uint8_t {
    /// The charger has not been configured yet.
    Pending,
    /// REG14 had named a BQ25896 when the first configuration ended.
    Identified,
    /// It had not.
    NotIdentified,
};

/// What the charger reported after it was configured.
// uses-cert: stamp GOLD DD84-0E6D-3842-D8CD
struct StartupReport {
    /// Whether the watchdog had expired before the configuration.
    WatchdogHistory watchdog;
    /// REG0C as read once; it holds the latched, earlier faults.
    FaultSet latched;
};

/// State of CHG_CONFIG.
enum class ChargeEnable : std::uint8_t {
    /// The charger does not charge.
    Disabled,
    /// The charger charges the battery.
    Enabled,
};

/// The BQ25896 on the board bus. A bus failure keeps its own error; a
/// register that does not read back as written fails with Driver, because
/// the chip did not do what the driver asked. A chip whose REG14 does not
/// name a BQ25896, or cannot be read, is never written: not even to turn
/// the charge off.
// uses-cert: stamp GOLD 53E5-1840-35C2-3135
class Bq25896 {
public:
    /// Uses the bus without talking to the charger yet.
    // uses-cert: stamp GOLD 0F45-F28B-CF13-B194
    explicit Bq25896(platform::II2cBus& bus) noexcept : io_{bus} {}

    /// Whether REG14 has named a BQ25896. It talks to no chip and may be
    /// called from any task.
    // uses-cert: stamp GOLD F9B8-AF7E-1A35-3B4B
    [[nodiscard]] ChargerIdentity identity() const noexcept
    {
        return io_.identity();
    }

    /// The identity at the end of the first configureSafeCharge(), kept
    /// until restart: a later read of REG14 does not change it. It talks to
    /// no chip and may be called from any task.
    // uses-cert: stamp GOLD 046C-98F1-9FC1-619D
    [[nodiscard]] BootIdentity bootIdentity() const noexcept
    {
        return bootIdentity_.load();
    }

    /// Sets the charge current first, then disables the charge and the
    /// watchdog, checks current and charge again (an expiry in between
    /// restores 2048 mA and charging), sets SYS_MIN to 3.7 V and reads
    /// REG0C. Each write keeps the other bits and is read back. Stops at
    /// the first failure, then writes CHG_CONFIG 0 once more, reads it
    /// back and returns that first failure. No write is sent before REG14
    /// has confirmed the part.
    [[nodiscard]] platform::PlatformResult<StartupReport> configureSafeCharge(
        const ChargeLimit& limit);

    /// Reads REG0B, then REG0C twice, on every call. REG0C answers first
    /// with the faults latched since its previous read, then with the
    /// present ones (p.45). A failed read is its error, never a default
    /// status; a REG0B without its fixed bit is Driver. Another part at the
    /// address is WrongDevice.
    [[nodiscard]] platform::PlatformResult<ChargerStatus> status();

    /// Writes CHG_CONFIG, only when the register differs, and reads it
    /// back. It enables the charge only while the current is within the
    /// limit and the watchdog is off; otherwise it disables the charge and
    /// returns why it could not enable it.
    [[nodiscard]] platform::PlatformStatus setCharge(ChargeEnable enable);

    /// Starts one ADC conversion: CONV_START 1 and CONV_RATE 0 in REG02,
    /// the other bits kept, both read back (p.35). It does not wait. With
    /// the battery only, the ADC works above SYS_MIN (p.25).
    [[nodiscard]] platform::PlatformStatus startConversion();

    /// The results of the conversion asked before; nothing while
    /// CONV_START still reads 1. The caller asks only after a start that
    /// succeeded: otherwise the registers hold no measurement of its own.
    [[nodiscard]] platform::PlatformResult<
        std::optional<ChargerMeasurements>> measurements();

    /// VBUS_GD of REG11, read now (p.48).
    [[nodiscard]] platform::PlatformResult<VbusPresence> vbus();

private:
    /// The configuration of configureSafeCharge().
    [[nodiscard]] platform::PlatformResult<StartupReport> applySafeCharge(
        const ChargeLimit& limit);

    /// Writes the current, the charge disable, the watchdog and the system
    /// voltage, in order.
    [[nodiscard]] platform::PlatformStatus applySafeSettings(
        const ChargeLimit& limit);

    /// Ok when the current is within the limit and the watchdog is off.
    [[nodiscard]] platform::PlatformStatus verifyChargeLimits();

    Bq25896Io io_;
    std::atomic<BootIdentity> bootIdentity_{BootIdentity::Pending};
};

}  // namespace power
