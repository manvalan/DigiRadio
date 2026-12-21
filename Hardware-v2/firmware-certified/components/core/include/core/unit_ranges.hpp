// uses-cert: stamp-file GOLD 4D85-1B39-7D07-C2CB
/// @file
/// Ranges of the bounded values shared by the components.
#pragma once

#include "core/bounded.hpp"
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

/// Address of a device on an I2C bus.
using I2cAddress = Bounded<Id<I2cAddressTag>, I2cAddressRange>;

/// Speed of a UART.
using BaudRate = Bounded<Quantity<baud>, BaudRange>;

}  // namespace core
