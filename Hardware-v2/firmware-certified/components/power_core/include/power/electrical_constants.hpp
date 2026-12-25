// uses-cert: stamp-file GOLD C6BB-1EB8-9BB9-86F0
/// @file
/// Values of the history and of the estimates of the power. This file holds
/// values only.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace power {

/// Nameplate charge of the cell (not measured).
constexpr core::Charge<core::mAh> kCellCapacity{3000};

/// Nameplate energy of the cell (not measured).
constexpr core::Energy<core::mWh> kCellEnergy{11100};

/// Time between two samples of the history.
constexpr core::Delay<core::s> kHistoryPeriod{60};

/// Samples the history keeps: 12 hours.
constexpr std::size_t kHistorySamples = 720;

/// Bytes of one sample.
constexpr std::size_t kSampleBytes = 16;

/// Static RAM of the samples.
constexpr std::size_t kHistoryBytes = 11520;

/// Shortest run on battery a window estimate is made of.
constexpr core::Delay<core::s> kWindowMinimum{600};

/// Smallest fall of SOC, in steps of 1/256 %, an estimate is made of.
constexpr std::int32_t kWindowMinimumSteps = 4;

/// Error of a difference of two SOC readings, in steps.
constexpr std::int32_t kSocDifferenceErrorSteps = 1;

/// What one sample of the history holds; the values are its bits.
enum class SampleFlag : std::uint8_t {
    /// The gauge was read: charge and cell voltage.
    Gauge = 0x01,
    /// The gauge gave CRATE.
    Rate = 0x02,
    /// The charger gave a finished conversion.
    Adc = 0x04,
    /// VBUS_GD was read.
    VbusRead = 0x08,
    /// VBUS was there, at the sample or later in its minute.
    VbusPresent = 0x10,
    /// The analog domain was on.
    AnalogOn = 0x20,
    /// The radio was playing to a listener.
    Listening = 0x40,
};

}  // namespace power
