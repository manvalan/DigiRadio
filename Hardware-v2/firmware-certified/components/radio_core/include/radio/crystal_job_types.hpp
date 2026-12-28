// uses-cert: stamp-file GOLD D852-C5DA-AE73-DBEE
/// @file
/// What a crystal job is asked.
#pragma once

#include <optional>

#include "radio/fm_frequency.hpp"

namespace radio {

/// The stations of a crystal job.
// uses-cert: stamp GOLD 8D83-B3EC-18CB-416A
struct CrystalJobRequest {
    /// The strong FM station.
    FmFrequency first;
    /// A second station, to find one that is off.
    std::optional<FmFrequency> second{};
};

}  // namespace radio
