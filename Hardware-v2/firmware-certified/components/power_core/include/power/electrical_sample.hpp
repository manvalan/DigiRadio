// uses-cert: stamp-file GOLD 5948-E455-A1C4-6FF4
/// @file
/// One sample of the history, packed: a minute of the gauge and the charger.
#pragma once

#include <cstdint>
#include <utility>

#include "core/id.hpp"
#include "core/quantity.hpp"
#include "power/electrical_constants.hpp"
#include "power/max17048.hpp"

namespace power {

/// Family of the minutes since the boot.
// uses-cert: stamp GOLD AEC5-3B7F-2BE9-B228
struct UptimeMinuteTag {
    /// The clock is 64-bit; this many minutes are thousands of years.
    using Rep = std::uint32_t;
};

/// Whole minutes since the boot.
using UptimeMinute = core::Id<UptimeMinuteTag>;

/// Family of the minute a sample keeps.
// uses-cert: stamp GOLD AC9E-76E2-9182-CCFB
struct SampleMinuteTag {
    /// The low part of the minute; the history keeps the rest.
    using Rep = std::uint16_t;
};

/// The low part of an UptimeMinute.
using SampleMinute = core::Id<SampleMinuteTag>;

/// A quantity kept in two bytes. The readings of the chips are never
/// negative and fit.
// uses-cert: stamp GOLD DD47-E024-A7EA-2110
template <core::Unit U>
class Stored {
public:
    /// Nothing stored.
    constexpr Stored() noexcept = default;

    /// Keeps the quantity.
    // uses-cert: stamp GOLD E936-1EA4-0484-3FE3
    constexpr explicit Stored(core::Quantity<U> quantity) noexcept
        : count_(static_cast<std::uint16_t>(quantity.value()))
    {
    }

    /// The quantity kept.
    // uses-cert: stamp GOLD 6618-FC6B-4E91-0A3C
    [[nodiscard]] constexpr core::Quantity<U> get() const noexcept
    {
        return core::Quantity<U>{static_cast<typename U::Rep>(count_)};
    }

private:
    std::uint16_t count_{0};
};

/// The bits of a sample.
// uses-cert: stamp GOLD C61E-6220-C64A-8943
class SampleFlags {
public:
    /// Sets the bit.
    // uses-cert: stamp GOLD C187-0EA7-34FA-9978
    constexpr void set(SampleFlag flag) noexcept
    {
        bits_ = static_cast<std::uint8_t>(bits_ | std::to_underlying(flag));
    }

    /// Whether the bit is set.
    // uses-cert: stamp GOLD 1118-2638-8F0D-14E8
    [[nodiscard]] constexpr bool has(SampleFlag flag) const noexcept
    {
        return (bits_ & std::to_underlying(flag)) != 0;
    }

private:
    std::uint8_t bits_{0};
};

/// What the gauge gave; it counts only with SampleFlag::Gauge.
// uses-cert: stamp GOLD A50D-754A-8C1B-F4DB
struct GaugeSample {
    /// SOC, 1/256 %.
    StateOfCharge charge{0};
    /// VCELL.
    Stored<core::mV> cell{};
    /// CRATE; it counts only with SampleFlag::Rate.
    ChargeRate rate{0};
};

/// What the ADC of the charger gave; it counts only with SampleFlag::Adc.
// uses-cert: stamp GOLD A029-20B3-FDAA-26E9
struct AdcSample {
    /// VSYS.
    Stored<core::mV> system{};
    /// VBUS; it means nothing without VBUS.
    Stored<core::mV> input{};
    /// ICHGR.
    Stored<core::mA> charge{};
};

/// One minute of the history.
// uses-cert: stamp GOLD C496-B216-9F98-B8EF
struct ElectricalSample {
    /// The minute it was taken in; set by the history.
    SampleMinute minute{0};
    /// The gauge.
    GaugeSample gauge{};
    /// The charger.
    AdcSample adc{};
    /// Which of the values count, and the state of the loads.
    SampleFlags flags{};
};

static_assert(sizeof(ElectricalSample) == kSampleBytes);

}  // namespace power
