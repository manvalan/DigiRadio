// uses-cert: stamp-file GOLD AA76-CFA0-F588-A5AC
/// @file
/// A share of a whole, from none to all, held in one byte.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "core/unit_ranges.hpp"

namespace core {

/// The limits of PercentRange, as the bytes a Percent holds.
// uses-cert: stamp GOLD 732D-FCE3-FB12-79DC
struct WholePercentRange {
    /// Nothing.
    static constexpr std::uint8_t kMin = PercentRange::kMin.value();
    /// The whole.
    static constexpr std::uint8_t kMax = PercentRange::kMax.value();
};

/// Whole hundredths of a whole.
using Percent = Bounded<std::uint8_t, WholePercentRange>;

}  // namespace core
