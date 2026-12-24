// uses-cert: stamp-file GOLD 2A34-1453-C5BA-8AD0
/// @file
/// Ranges of the bounded values shared by the components.
#pragma once

#include "core/bounded.hpp"
#include "core/constants.hpp"
#include "core/hardware_constants.hpp"
#include "core/ids.hpp"
#include "core/quantity.hpp"

namespace core {

/// Speeds a serial line may run at.
// uses-cert: stamp GOLD 199B-230E-4F7E-098D
struct BaudRange {
    /// Slowest accepted speed.
    static constexpr Quantity<baud> kMin{1200};
    /// Fastest accepted speed.
    static constexpr Quantity<baud> kMax{3000000};
};

/// A percentage of a whole.
// uses-cert: stamp GOLD C2F9-A0BE-D917-9E47
struct PercentRange {
    /// Nothing.
    static constexpr Quantity<percent> kMin{0};
    /// The whole.
    static constexpr Quantity<percent> kMax{100};
};

/// Addresses of a 7 bit I2C bus that are not reserved.
// uses-cert: stamp GOLD 7B0B-7BFE-7422-B772
struct I2cAddressRange {
    /// Lowest address a device may use.
    static constexpr Id<I2cAddressTag> kMin{kMinI2cAddress};
    /// Highest address a device may use.
    static constexpr Id<I2cAddressTag> kMax{kMaxI2cAddress};
};

/// Volumes the radio can play at.
// uses-cert: stamp GOLD A509-BE37-AACF-800A
struct VolumeRange {
    /// Quietest.
    static constexpr Level<ddB> kMin{kMinVolumeDeciDecibels};
    /// Loudest.
    static constexpr Level<ddB> kMax{kMaxVolumeDeciDecibels};
};

/// Volumes the radio may start at, so that it never starts loud.
// uses-cert: stamp GOLD CAF8-16DF-5C44-B686
struct StartupVolumeRange {
    /// Quietest.
    static constexpr Level<ddB> kMin{kMinVolumeDeciDecibels};
    /// Loudest.
    static constexpr Level<ddB> kMax{kMaxStartupVolumeDeciDecibels};
};

/// Volume of the radio.
using VolumeLevel = Bounded<Level<ddB>, VolumeRange>;

/// Volume set when the radio starts.
using StartupVolume = Bounded<Level<ddB>, StartupVolumeRange>;

/// Address of a device on an I2C bus.
using I2cAddress = Bounded<Id<I2cAddressTag>, I2cAddressRange>;

/// Speed of a UART.
using BaudRate = Bounded<Quantity<baud>, BaudRange>;

}  // namespace core
