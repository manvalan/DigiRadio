// uses-cert: stamp-file GOLD E22B-E606-16B6-9D39
/// @file
/// Driver of the BQ25896 charger: safe charge configuration and status.
#pragma once

#include <atomic>
#include <cstdint>
#include <optional>

#include "core/quantity.hpp"
#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896_adc.hpp"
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
// uses-cert: stamp GOLD EAF1-E45B-D423-43FB
struct StartupReport {
    /// Whether the watchdog had expired before the configuration.
    WatchdogHistory watchdog;
    /// REG0C as read once; it holds the latched, earlier faults.
    FaultSet latched;
};

/// What a look at the safe settings found.
enum class SettingsAudit : std::uint8_t {
    /// Charge current, watchdog and profile are as the start-up wrote them.
    Intact,
    /// At least one of them differs: the chip lost them, as after a reset.
    Changed,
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
// uses-cert: stamp GOLD BD2E-04CE-431F-9097
class Bq25896 {
public:
    /// Uses the bus without talking to the charger yet.
    // uses-cert: stamp GOLD 5280-0ACB-F751-9307
    explicit Bq25896(platform::II2cBus& bus) noexcept : io_{bus} {}

    /// Whether REG14 has named a BQ25896. It talks to no chip and may be
    /// called from any task.
    // uses-cert: stamp GOLD 4C0D-58BC-EE64-89C4
    [[nodiscard]] ChargerIdentity identity() const noexcept
    {
        return io_.identity();
    }

    /// The identity at the end of the first configureSafeCharge(), kept
    /// until restart: a later read of REG14 does not change it. It talks to
    /// no chip and may be called from any task.
    // uses-cert: stamp GOLD 3C60-16BF-7A11-9C4F
    [[nodiscard]] BootIdentity bootIdentity() const noexcept
    {
        return bootIdentity_.load();
    }

    /// Sets the charge current first, then disables the charge and the
    /// watchdog, checks current and charge again (an expiry in between
    /// restores 2048 mA and charging), writes the charge profile (SYS_MIN
    /// 3.7 V, pre-charge and termination, safety timer, thermal limit) and
    /// reads REG0C. Each write keeps the other bits and is read back. Stops at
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

    /// Reads the charge current, the watchdog and the charge profile and
    /// says whether they still hold what configureSafeCharge() writes for
    /// this limit. It writes nothing; a failed read is its error, another
    /// part at the address is WrongDevice.
    [[nodiscard]] platform::PlatformResult<SettingsAudit> auditSafeSettings(
        const ChargeLimit& limit);

    /// Writes CHG_CONFIG, only when the register differs, and reads it
    /// back. It enables the charge only while the current is within the
    /// limit and the watchdog is off; otherwise it disables the charge and
    /// returns why it could not enable it.
    [[nodiscard]] platform::PlatformStatus setCharge(ChargeEnable enable);

    /// The charge voltage limit REG06 holds now; a failed read is its
    /// error, another part at the address is WrongDevice.
    [[nodiscard]] platform::PlatformResult<core::Voltage<core::mV>>
    chargeVoltageLimit();

    /// The ADC of this charger, over the same identified register access.
    // uses-cert: stamp GOLD C241-3643-FE93-94FC
    [[nodiscard]] Bq25896Adc adc() noexcept { return Bq25896Adc{io_}; }

private:
    /// The shutdown bits go through the same identified register access:
    /// the charger has no other way to them.
    friend class Bq25896Ship;

    /// The configuration of configureSafeCharge().
    [[nodiscard]] platform::PlatformResult<StartupReport> applySafeCharge(
        const ChargeLimit& limit);

    /// Writes the current, the charge disable, the watchdog and the charge
    /// profile, in order.
    [[nodiscard]] platform::PlatformStatus applySafeSettings(
        const ChargeLimit& limit);

    /// Ok when the current is within the limit and the watchdog is off.
    [[nodiscard]] platform::PlatformStatus verifyChargeLimits();

    Bq25896Io io_;
    std::atomic<BootIdentity> bootIdentity_{BootIdentity::Pending};
};

}  // namespace power
