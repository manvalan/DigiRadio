// uses-cert: stamp-file GOLD 1169-DDC2-45C5-534F
/// @file
/// Driver of the BQ25896 charger: safe charge configuration and status.
#pragma once

#include <cstdint>

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/charge_limit.hpp"
#include "power/charger_status.hpp"
#include "power/field_write.hpp"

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
// uses-cert: stamp GOLD D3EA-3FAB-5418-EE42
class Bq25896 {
public:
    /// Uses the bus without talking to the charger yet.
    // uses-cert: stamp GOLD 8640-0D06-5BEE-AABD
    explicit Bq25896(platform::II2cBus& bus) noexcept : bus_{bus} {}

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

    /// Reads, changes the field, writes and reads back.
    [[nodiscard]] platform::PlatformStatus updateField(
        const FieldWrite& field);

    /// Ok when the register holds the field content.
    [[nodiscard]] platform::PlatformStatus verifyField(
        const FieldWrite& field);

    /// Byte of the register.
    [[nodiscard]] platform::PlatformResult<ChargerByte> readRegister(
        ChargerRegister reg);

    /// Sends one byte to the register.
    [[nodiscard]] platform::PlatformStatus writeRegister(
        ChargerRegister reg, ChargerByte value);

    /// Reads REG0C twice: the latched faults, then the present ones.
    [[nodiscard]] platform::PlatformResult<FaultReading> readFaults();

    /// Reads REG0C once and describes it.
    [[nodiscard]] platform::PlatformResult<StartupReport> readStartupReport();

    platform::II2cBus& bus_;
};

}  // namespace power
