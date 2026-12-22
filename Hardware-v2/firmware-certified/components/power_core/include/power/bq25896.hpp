// uses-cert: stamp-file GOLD 1382-9A1F-8584-3587
/// @file
/// Driver of the BQ25896 charger: safe charge configuration and status.
#pragma once

#include <cstdint>

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/charge_limit.hpp"
#include "power/charger_status.hpp"

namespace power {

/// What the charger reported after it was configured.
// uses-cert: stamp GOLD A25A-1A42-C695-05EC
struct StartupReport {
    /// True when the watchdog had expired before the configuration.
    bool watchdogFaultSeen;
    /// Byte of REG0C as read once; it holds the latched, earlier faults.
    std::uint8_t faultRegister;
};

/// The BQ25896 on the board bus. A bus failure keeps its own error; a
/// register that does not read back as written fails with Driver, because
/// the chip did not do what the driver asked.
// uses-cert: stamp GOLD 4536-E71B-6AB8-4DCE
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
    /// status; a REG0B without its fixed bit is Driver.
    [[nodiscard]] platform::PlatformResult<ChargerStatus> status();

private:
    /// New content of one field of a register.
    // uses-cert: stamp GOLD 37D5-0F9E-2FD7-0EE1
    struct FieldWrite {
        /// Register number.
        std::uint8_t reg;
        /// Bits of the field.
        std::uint8_t mask;
        /// Field content, already at its position.
        std::uint8_t value;
    };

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
    [[nodiscard]] platform::PlatformResult<std::uint8_t> readRegister(
        std::uint8_t reg);

    /// Sends one byte to the register.
    [[nodiscard]] platform::PlatformStatus writeRegister(
        std::uint8_t reg, std::uint8_t value);

    /// Reads REG0C twice: the latched faults, then the present ones.
    [[nodiscard]] platform::PlatformResult<FaultReading> readFaults();

    /// Reads REG0C once and describes it.
    [[nodiscard]] platform::PlatformResult<StartupReport> readStartupReport();

    platform::II2cBus& bus_;
};

}  // namespace power
