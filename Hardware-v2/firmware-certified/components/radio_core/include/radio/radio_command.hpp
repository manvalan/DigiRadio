// uses-cert: stamp-file GOLD 9C57-94BD-0C9D-0DB7
/// @file
/// What the radio task can be asked to do.
#pragma once

#include <variant>

#include "radio/band.hpp"

namespace radio {

namespace command {

/// Boot the application of a band, unless it already runs.
// uses-cert: stamp GOLD 0A59-A098-7DEB-797A
struct Boot {
    /// The band wanted.
    Band band;
};

/// Hold the chip in reset. Works with the analog side off too.
// uses-cert: stamp GOLD BE49-1C2F-5337-200D
struct Shutdown {};

}  // namespace command

/// One command of the radio task.
using RadioCommand = std::variant<command::Boot, command::Shutdown>;

}  // namespace radio
