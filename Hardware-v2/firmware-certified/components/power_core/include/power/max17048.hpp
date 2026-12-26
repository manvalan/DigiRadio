// uses-cert: stamp-file GOLD 9E0D-5D64-2CF9-9669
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
// uses-cert: stamp GOLD F416-333B-4AA7-C9D6
struct StateOfChargeTag {
    /// Width of the SOC register.
    using Rep = std::uint16_t;
};

/// State of charge in 1/256 percent, as the SOC register holds it.
using StateOfCharge = core::Id<StateOfChargeTag>;

/// Family of the raw rates of charge of the gauge.
// uses-cert: stamp GOLD D801-120A-D1B6-1FE5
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
// uses-cert: stamp GOLD 73CB-AB35-A390-DABC
class GaugeFlags {
public:
    /// The flags of these two words.
    // uses-cert: stamp GOLD AA07-8C74-EEA6-8E8F
    constexpr GaugeFlags(GaugeWord status, GaugeWord config) noexcept
        : status_{status}, config_{config}
    {
    }

    /// Whether a flag or ALRT is set: the line PWR_ALERT is held low.
    // uses-cert: stamp GOLD 0FFB-626C-82C4-E386
    [[nodiscard]] constexpr bool pending() const noexcept
    {
        return has(status_, kStatusAlertMask) ||
            has(config_, kConfigAlertBit);
    }

    /// Whether RI says the chip was reset and needs its configuration.
    // uses-cert: stamp GOLD D396-6CC5-4A09-ED57
    [[nodiscard]] constexpr bool resetIndicated() const noexcept
    {
        return has(status_, kStatusResetBit);
    }

    /// Whether this one flag of STATUS is set.
    // uses-cert: stamp GOLD FFCB-26EA-A4C7-3645
    [[nodiscard]] constexpr bool raised(GaugeWord flag) const noexcept
    {
        return has(status_, flag);
    }

    /// STATUS as read.
    // uses-cert: stamp GOLD 27A9-2273-C14B-0574
    [[nodiscard]] constexpr GaugeWord status() const noexcept
    {
        return status_;
    }

    /// CONFIG as read.
    // uses-cert: stamp GOLD 425F-DC91-B8D3-97D3
    [[nodiscard]] constexpr GaugeWord config() const noexcept
    {
        return config_;
    }

private:
    /// Whether a bit of the mask is set in the word.
    // uses-cert: stamp GOLD 3404-1D78-DDEE-8CCE
    [[nodiscard]] static constexpr bool has(
        GaugeWord word, GaugeWord mask) noexcept
    {
        return (word.value() & mask.value()) != 0;
    }

    GaugeWord status_;
    GaugeWord config_;
};

/// What the keeper of the gauge did and read in one round.
// uses-cert: stamp GOLD F820-C7D4-5A90-6873
struct GaugeService {
    /// The configuration.
    GaugeSetup setup{GaugeSetup::Unknown};
    /// The flags found before they were cleared; nothing when unread.
    std::optional<GaugeFlags> flags{};
    /// CRATE; nothing when unread.
    std::optional<ChargeRate> rate{};
};

/// Cell voltage and charge as the gauge estimates them.
// uses-cert: stamp GOLD C49B-85D0-35FB-44B2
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
// uses-cert: stamp GOLD 279B-8F91-3174-D5B5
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
// uses-cert: stamp GOLD F74B-04DA-FB3C-E9AD
class Max17048 {
public:
    /// Uses the bus without talking to the gauge yet.
    // uses-cert: stamp GOLD 593A-9E56-D9EA-AAB7
    explicit Max17048(platform::II2cBus& bus) noexcept : io_{bus} {}

    /// Probes the address, then reads VERSION, VCELL and SOC. A NACK of
    /// the probe is a successful reading with presence Absent. Any other
    /// bus error is returned as it is. A short answer fails with Driver. A
    /// VERSION outside 0x001x fails with WrongDevice: a device that
    /// answers but is not a MAX17048 is not believed. The first SOC is
    /// valid about 1 s after power-on (p.10); an earlier call is not
    /// detected here.
    [[nodiscard]] platform::PlatformResult<GaugeReading> read();

    /// Writes CONFIG, VALRT, the high byte of VRESET/ID and HIBRT, reads
    /// each back (Driver when one differs), then writes STATUS 0, which
    /// clears RI and the flags (p.14). Nothing is written to a device that
    /// is not a MAX17048.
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

    /// Writes and reads back the board words, stopping at the first that
    /// fails.
    [[nodiscard]] platform::PlatformStatus writeBoardWords();

    /// Writes the high byte of VRESET/ID, keeping the ID, and reads it back.
    [[nodiscard]] platform::PlatformStatus updateReset();

    Max17048RegisterIo io_;
};

/// Diagnostic of a reading. A WrongDevice error means NotAGauge, every
/// other error BusError, and an Absent reading is Absent.
[[nodiscard]] GaugeFault diagFault(
    const platform::PlatformResult<GaugeReading>& reading) noexcept;

}  // namespace power
