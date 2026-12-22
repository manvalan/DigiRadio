// uses-cert: stamp-file GOLD F896-89D0-EBD5-C4D0
/// @file
/// Driver of the MAX17048 fuel gauge and its diagnostic.
#pragma once

#include <cstdint>
#include <optional>

#include "core/id.hpp"
#include "core/quantity.hpp"
#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/max17048_register_io.hpp"

namespace power {

/// Family of the raw states of charge of the gauge.
// uses-cert: stamp GOLD E16A-BC58-0939-76B4
struct StateOfChargeTag {
    /// Width of the SOC register.
    using Rep = std::uint16_t;
};

/// State of charge in 1/256 percent, as the SOC register holds it.
using StateOfCharge = core::Id<StateOfChargeTag>;

/// Cell voltage and charge as the gauge estimates them.
// uses-cert: stamp GOLD 063B-2049-4D8A-614D
struct BatteryLevel {
    /// Cell voltage, truncated from steps of 78.125 uV.
    core::Voltage<core::mV> voltage;
    /// State of charge as the SOC register holds it.
    StateOfCharge charge;
};

/// What is known of the gauge chip.
enum class GaugePresence : std::uint8_t {
    /// It was not read.
    Unknown,
    /// A MAX17048 answered and was read.
    Present,
    /// Nothing acknowledged the address.
    Absent,
};

/// One reading of the gauge.
// uses-cert: stamp GOLD 5D32-7123-B78E-6B68
struct GaugeReading {
    /// Whether there is a gauge: Present or Absent.
    GaugePresence presence;
    /// Measured level; there is none when the gauge is Absent.
    std::optional<BatteryLevel> level;
};

/// Why the gauge diagnostic failed.
enum class GaugeFault : std::uint8_t {
    /// It did not fail: a gauge was read.
    None,
    /// Nothing answers at the gauge address.
    Absent,
    /// The bus transfer failed.
    BusError,
    /// Something answers, but not as a MAX17048 does.
    NotAGauge,
};

/// The MAX17048 on the board bus.
// uses-cert: stamp GOLD DE18-5A1E-24A1-7A9D
class Max17048 {
public:
    /// Uses the bus without talking to the gauge yet.
    // uses-cert: stamp GOLD B8B5-D113-E6B5-3796
    explicit Max17048(platform::II2cBus& bus) noexcept : io_{bus} {}

    /// Probes the address, then reads VERSION, VCELL and SOC. A NACK of
    /// the probe is a successful reading with presence Absent. Any other
    /// bus error is returned as it is. A short answer fails with Driver. A
    /// VERSION outside 0x001x fails with WrongDevice: a device that
    /// answers but is not a MAX17048 is not believed. The first SOC is
    /// valid about 1 s after power-on (p.10); an earlier call is not
    /// detected here.
    [[nodiscard]] platform::PlatformResult<GaugeReading> read();

private:
    /// Checks the version of the answering device, then reads its level.
    [[nodiscard]] platform::PlatformResult<GaugeReading> readPresent();

    /// Reads VCELL and SOC.
    [[nodiscard]] platform::PlatformResult<GaugeReading> readLevel();

    Max17048RegisterIo io_;
};

/// Diagnostic of a reading. A WrongDevice error means NotAGauge, every
/// other error BusError, and an Absent reading is Absent.
[[nodiscard]] GaugeFault diagFault(
    const platform::PlatformResult<GaugeReading>& reading) noexcept;

}  // namespace power
