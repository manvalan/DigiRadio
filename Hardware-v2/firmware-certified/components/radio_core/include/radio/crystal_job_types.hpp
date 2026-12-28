// uses-cert: stamp-file GOLD D98E-B568-F335-0C8A
/// @file
/// What a crystal job is asked.
#pragma once

#include <cstdint>
#include <optional>

#include "core/quantity.hpp"
#include "radio/crystal_types.hpp"
#include "radio/fm_frequency.hpp"

namespace radio {

/// Whether a crystal job searches CTUN first.
enum class TrimChoice : std::uint8_t {
    /// CTUN from 0 up, then XTAL_FREQ with the winner.
    Search,
    /// XTAL_FREQ only, with the CTUN in use.
    Keep,
};

/// The stations of a crystal job.
// uses-cert: stamp GOLD AC70-FC95-F18B-ED61
struct CrystalJobRequest {
    /// The strong FM station.
    FmFrequency first;
    /// A second station, to find one that is off.
    std::optional<FmFrequency> second{};
    /// Whether CTUN is searched first.
    TrimChoice trim = TrimChoice::Search;
};

/// The error of the first station with one CTUN.
// uses-cert: stamp GOLD F445-9B5A-E37B-6846
struct TrimPoint {
    /// The CTUN of the boot.
    CrystalTrim trim{CrystalTrim::fixed(kDefaultCrystalTrim)};
    /// The error measured.
    core::Deviation<core::ppm> offset{0};
};

}  // namespace radio
