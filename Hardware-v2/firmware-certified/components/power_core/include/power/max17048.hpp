// uses-cert: stamp-file GOLD CE91-3DC2-BDE9-03B0
/// @file
/// Driver of the MAX17048 fuel gauge and its diagnostic verdict.
#pragma once

#include <cstdint>
#include <optional>

#include "core/id.hpp"
#include "core/quantity.hpp"
#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"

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

/// Whether a gauge answers on the bus.
enum class GaugeState : std::uint8_t {
    /// A MAX17048 answered and was read.
    Present,
    /// Nothing acknowledged the address.
    Absent,
};

/// One reading of the gauge.
// uses-cert: stamp GOLD 690E-625A-CFA6-40D2
struct GaugeReading {
    /// Whether there is a gauge.
    GaugeState state;
    /// Measured level; there is none when the state is Absent.
    std::optional<BatteryLevel> level;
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
// uses-cert: stamp GOLD 41E6-4EFD-5352-4199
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
