// uses-cert: stamp-file GOLD 77F3-7207-345A-ED4E
/// @file
/// Ranges of the bounded values shared by the components.
#pragma once

#include "core/bounded.hpp"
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

/// Speed of a UART.
using BaudRate = Bounded<Quantity<baud>, BaudRange>;

}  // namespace core
