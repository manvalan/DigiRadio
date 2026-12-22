// uses-cert: stamp-file GOLD F1A3-BE9B-0AC8-489C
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
// uses-cert: stamp GOLD D4FF-D377-9812-0D6D
struct BaudRange {
    /// Slowest accepted speed.
    static constexpr Quantity<baud> kMin{1200};
    /// Fastest accepted speed.
    static constexpr Quantity<baud> kMax{3000000};
};

/// A percentage of a whole.
// uses-cert: stamp GOLD F1B7-32A1-6E4C-4196
struct PercentRange {
    /// Nothing.
    static constexpr Quantity<percent> kMin{0};
    /// The whole.
    static constexpr Quantity<percent> kMax{100};
};

/// Addresses of a 7 bit I2C bus that are not reserved.
// uses-cert: stamp GOLD D945-3466-A36F-D6D9
struct I2cAddressRange {
    /// Lowest address a device may use.
    static constexpr Id<I2cAddressTag> kMin{kMinI2cAddress};
    /// Highest address a device may use.
    static constexpr Id<I2cAddressTag> kMax{kMaxI2cAddress};
};

/// Volumes the radio can play at.
// uses-cert: stamp GOLD 5389-0F5C-375C-CCB4
struct VolumeRange {
    /// Quietest.
    static constexpr Level<ddB> kMin{kMinVolumeDeciDecibels};
    /// Loudest.
    static constexpr Level<ddB> kMax{kMaxVolumeDeciDecibels};
};

/// Volumes the radio may start at, so that it never starts loud.
// uses-cert: stamp GOLD 5762-26A9-E50F-AA9A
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
