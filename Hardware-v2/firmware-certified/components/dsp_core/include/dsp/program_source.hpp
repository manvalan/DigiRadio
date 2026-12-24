// uses-cert: stamp-file GOLD 4D39-A4EE-EC8F-2103
/// @file
/// Where the program image comes from, and why a file of it is refused.
#pragma once

#include <cstdint>

namespace dsp {

/// The place the program image is taken from.
enum class ProgramSource : std::uint8_t { U3, Internal };

/// Why the program of U3 is not used.
enum class ProgramFileDefect : std::uint8_t {
    VolumeNotReady,
    Absent,
    ReadError,
    BadLength,
    BadHeader,
    OtherProgram,
    BadCrc,
    BadImage,
};

}  // namespace dsp
