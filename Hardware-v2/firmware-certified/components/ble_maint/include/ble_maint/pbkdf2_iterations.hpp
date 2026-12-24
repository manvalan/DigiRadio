// uses-cert: stamp-file GOLD 8E13-5F71-C019-7B66
/// @file
/// Cost of the salted hash of the maintenance password, kept in its range.
#pragma once

#include <cstdint>

#include "ble_maint/ble_constants.hpp"
#include "core/bounded.hpp"
#include "core/id.hpp"

namespace ble_maint {

/// Family of the PBKDF2 iteration counts.
// uses-cert: stamp GOLD 1746-5C12-66C5-D595
struct IterationsTag {
    /// Integer that holds the count; also its width in the record.
    using Rep = std::uint32_t;
};

/// The iteration counts the board accepts, both ends included.
// uses-cert: stamp GOLD F2C7-8D90-CCA3-91DA
struct IterationsRange {
    /// Cheapest accepted derivation.
    static constexpr core::Id<IterationsTag> kMin{kMinPbkdf2Iterations};
    /// Costliest accepted derivation.
    static constexpr core::Id<IterationsTag> kMax{kMaxPbkdf2Iterations};
};

/// A number of PBKDF2 iterations, built only through make() or fixed().
using Pbkdf2Iterations =
    core::Bounded<core::Id<IterationsTag>, IterationsRange>;

/// Iterations of the records this firmware creates.
inline constexpr Pbkdf2Iterations kDefaultPbkdf2Iterations =
    Pbkdf2Iterations::fixed(core::Id<IterationsTag>{kPbkdf2Iterations});

/// Iterations of the version 2 records, which do not store them.
inline constexpr Pbkdf2Iterations kLegacyRecordIterations =
    Pbkdf2Iterations::fixed(core::Id<IterationsTag>{kLegacyPbkdf2Iterations});

}  // namespace ble_maint
