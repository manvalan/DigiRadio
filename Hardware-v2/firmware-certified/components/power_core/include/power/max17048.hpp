// uses-cert: stamp-file GOLD 4C9B-B9AA-0783-B65B
/// @file
/// Driver of the MAX17048 fuel gauge and its diagnostic verdict.
#pragma once

#include <cstdint>

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"

namespace power {

/// Cell voltage and charge as the gauge estimates them.
// uses-cert: stamp GOLD 55B2-26C0-8B4E-BAF1
struct BatteryLevel {
    /// Cell voltage in mV, truncated from steps of 78.125 uV.
    std::uint32_t millivolts;
    /// State of charge in 1/256 percent, as the SOC register holds it.
    std::uint32_t percentTimes256;
};

/// Whether a gauge answers on the bus.
enum class GaugeState : std::uint8_t {
    /// A MAX17048 answered and was read.
    Present,
    /// Nothing acknowledged the address.
    Absent,
};

/// One reading of the gauge.
// uses-cert: stamp GOLD A62F-C727-E242-8047
struct GaugeReading {
    /// Whether there is a gauge.
    GaugeState state;
    /// Measured level. When the state is Absent it is zero and MUST NOT
    /// be used: it is not a measurement.
    BatteryLevel level;
};

/// Result of the gauge diagnostic.
enum class Verdict : std::uint8_t {
    /// A gauge was read.
    Pass,
    /// No reading; see the reason.
    Fail,
};

/// Why the gauge diagnostic failed.
enum class GaugeReason : std::uint8_t {
    /// It did not fail.
    None,
    /// Nothing answers at the gauge address.
    Absent,
    /// The bus transfer failed.
    BusError,
    /// Something answers, but not as a MAX17048 does.
    NotAGauge,
};

/// Verdict of the diagnostic and its reason.
// uses-cert: stamp GOLD B432-E34A-BA28-9F93
struct GaugeVerdict {
    /// Pass only for a Present reading.
    Verdict verdict;
    /// None when the verdict is Pass.
    GaugeReason reason;
};

/// The MAX17048 on the board bus.
// uses-cert: stamp GOLD 3403-C322-B030-4E51
class Max17048 {
public:
    /// Uses the bus without talking to the gauge yet.
    // uses-cert: stamp GOLD 23D8-DB9D-45D4-BEBD
    explicit Max17048(platform::II2cBus& bus) noexcept : bus_{bus} {}

    /// Probes the address, then reads VERSION, VCELL and SOC. A NACK of
    /// the probe is a successful reading with state Absent. Any other bus
    /// error is returned as it is. A short answer fails with Driver. A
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

    /// Value of a 16-bit register; a short answer fails with Driver.
    [[nodiscard]] platform::PlatformResult<std::uint16_t> readWord(
        std::uint8_t reg);

    platform::II2cBus& bus_;
};

/// Diagnostic verdict of a reading. A WrongDevice error means NotAGauge,
/// every other error BusError, and an Absent reading fails with Absent.
[[nodiscard]] GaugeVerdict diagVerdict(
    const platform::PlatformResult<GaugeReading>& reading) noexcept;

}  // namespace power
