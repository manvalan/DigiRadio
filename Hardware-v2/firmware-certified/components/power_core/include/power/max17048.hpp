// uses-cert: stamp-file GOLD 8346-9835-4FB8-3F13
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

/// Family of the raw rates of charge of the gauge.
// uses-cert: stamp GOLD 214A-D5DE-FF53-1970
struct ChargeRateTag {
    /// Width of the CRATE register, signed.
    using Rep = std::int16_t;
};

/// Rate of charge in steps of 0.208 %/h, as CRATE holds it: positive while
/// the cell charges, negative while it discharges (p.11).
using ChargeRate = core::Id<ChargeRateTag>;

/// What the board knows of the configuration of the gauge.
enum class GaugeSetup : std::uint8_t {
    /// Not looked at in this round.
    Unknown,
    /// Written in this run and read back as written.
    Configured,
    /// A write or its read back failed: it is tried again next round.
    Failed,
};

/// The alert flags of STATUS and the ALRT bit of CONFIG, as read.
// uses-cert: stamp GOLD 1F94-F89A-158A-C96F
class GaugeFlags {
public:
    /// The flags of these two words.
    // uses-cert: stamp GOLD C1A8-1C9B-A22E-7D89
    constexpr GaugeFlags(GaugeWord status, GaugeWord config) noexcept
        : status_{status}, config_{config}
    {
    }

    /// Whether a flag or ALRT is set: the line PWR_ALERT is held low.
    // uses-cert: stamp GOLD 010E-FE18-5CE4-FEBD
    [[nodiscard]] constexpr bool pending() const noexcept
    {
        return has(status_, kStatusAlertMask) ||
            has(config_, kConfigAlertBit);
    }

    /// Whether RI says the chip was reset and needs its configuration.
    // uses-cert: stamp GOLD 9812-EED7-5209-C6E4
    [[nodiscard]] constexpr bool resetIndicated() const noexcept
    {
        return has(status_, kStatusResetBit);
    }

    /// Whether this one flag of STATUS is set.
    // uses-cert: stamp GOLD 5A44-1931-FF55-A59D
    [[nodiscard]] constexpr bool raised(GaugeWord flag) const noexcept
    {
        return has(status_, flag);
    }

    /// STATUS as read.
    // uses-cert: stamp GOLD A321-13E9-C1A4-8A4E
    [[nodiscard]] constexpr GaugeWord status() const noexcept
    {
        return status_;
    }

    /// CONFIG as read.
    // uses-cert: stamp GOLD 3974-1E29-B5DC-3D21
    [[nodiscard]] constexpr GaugeWord config() const noexcept
    {
        return config_;
    }

private:
    /// Whether a bit of the mask is set in the word.
    // uses-cert: stamp GOLD 0F48-A7A0-A165-BB7F
    [[nodiscard]] static constexpr bool has(
        GaugeWord word, GaugeWord mask) noexcept
    {
        return (word.value() & mask.value()) != 0;
    }

    GaugeWord status_;
    GaugeWord config_;
};

/// What the keeper of the gauge did and read in one round.
// uses-cert: stamp GOLD DE2A-B17C-3DCA-3D64
struct GaugeService {
    /// The configuration.
    GaugeSetup setup{GaugeSetup::Unknown};
    /// The flags found before they were cleared; nothing when unread.
    std::optional<GaugeFlags> flags{};
    /// CRATE; nothing when unread.
    std::optional<ChargeRate> rate{};
};

/// Cell voltage and charge as the gauge estimates them.
// uses-cert: stamp GOLD 9A09-F36D-6CC2-E238
struct BatteryLevel {
    /// Cell voltage, truncated from steps of 78.125 uV.
    core::Voltage<core::mV> voltage;
    /// State of charge as the SOC register holds it.
    StateOfCharge charge;
    /// Configuration, alerts and rate, when a keeper looked after the gauge.
    GaugeService service{};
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
// uses-cert: stamp GOLD 0D43-9D8D-DF45-104B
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

    /// Writes CONFIG, VALRT and the high byte of VRESET/ID, reads each back
    /// (Driver when one differs), then writes STATUS 0, which clears RI and
    /// the flags (p.14). Nothing is written to a device that is not a
    /// MAX17048.
    [[nodiscard]] platform::PlatformStatus configure();

    /// STATUS and CONFIG, as read now.
    [[nodiscard]] platform::PlatformResult<GaugeFlags> flags();

    /// Clears the flags of STATUS, then ALRT of CONFIG, the order of the
    /// datasheet (p.10, p.14), and reads CONFIG back. RI and the other bits
    /// are kept.
    [[nodiscard]] platform::PlatformStatus clearAlerts(
        const GaugeFlags& found);

    /// CRATE, as read now.
    [[nodiscard]] platform::PlatformResult<ChargeRate> rate();

private:
    /// Checks the version of the answering device, then reads its level.
    [[nodiscard]] platform::PlatformResult<GaugeReading> readPresent();

    /// Reads VCELL and SOC.
    [[nodiscard]] platform::PlatformResult<GaugeReading> readLevel();

    /// Writes the high byte of VRESET/ID, keeping the ID, and reads it back.
    [[nodiscard]] platform::PlatformStatus updateReset();

    Max17048RegisterIo io_;
};

/// Diagnostic of a reading. A WrongDevice error means NotAGauge, every
/// other error BusError, and an Absent reading is Absent.
[[nodiscard]] GaugeFault diagFault(
    const platform::PlatformResult<GaugeReading>& reading) noexcept;

}  // namespace power
