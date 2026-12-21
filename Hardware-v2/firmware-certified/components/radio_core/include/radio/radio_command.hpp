// uses-cert: stamp-file GOLD 308A-3230-FD59-952F
/// @file
/// What the radio task can be asked to do.
#pragma once

#include <variant>

#include "radio/band.hpp"
#include "radio/fm_frequency.hpp"

namespace radio {

namespace command {

/// Boot the application of a band, unless it already runs.
// uses-cert: stamp GOLD 0A59-A098-7DEB-797A
struct Boot {
    /// The band wanted.
    Band band;
};

/// Tune an FM channel, booting FM when needed.
// uses-cert: stamp GOLD E691-F78E-C06B-F087
struct TuneFm {
    /// The channel.
    FmFrequency frequency;
};

/// Hold the chip in reset. Works with the analog side off too.
// uses-cert: stamp GOLD BE49-1C2F-5337-200D
struct Shutdown {};

}  // namespace command

/// One command of the radio task.
using RadioCommand = std::variant<command::Boot, command::TuneFm,
                                   command::Shutdown>;

}  // namespace radio
