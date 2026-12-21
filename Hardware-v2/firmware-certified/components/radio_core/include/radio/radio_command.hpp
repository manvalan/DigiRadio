// uses-cert: stamp-file GOLD 8813-D727-D2A9-216D
/// @file
/// What the radio task can be asked to do.
#pragma once

#include <variant>

#include "radio/band.hpp"
#include "radio/dab_channel.hpp"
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

/// Tune a DAB channel, booting DAB and giving it the plan when needed.
// uses-cert: stamp GOLD 3778-453C-1850-B0E4
struct TuneDab {
    /// The channel.
    DabChannel channel;
};

/// Hold the chip in reset. Works with the analog side off too.
// uses-cert: stamp GOLD BE49-1C2F-5337-200D
struct Shutdown {};

}  // namespace command

/// One command of the radio task.
using RadioCommand = std::variant<command::Boot, command::TuneFm,
                                   command::TuneDab, command::Shutdown>;

}  // namespace radio
