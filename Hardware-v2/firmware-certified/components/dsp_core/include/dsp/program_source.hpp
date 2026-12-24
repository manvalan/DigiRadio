// uses-cert: stamp-file GOLD B6B0-4439-D173-E4D2
/// @file
/// Where the program image comes from, and why a file of it is refused.
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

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

/// Where the program was taken from, and why not from U3.
// uses-cert: stamp GOLD 90A9-3E03-3614-8582
struct ProgramProvenance {
    /// The place used.
    ProgramSource source;
    /// Why U3 is not used; present only with the internal source.
    std::optional<ProgramFileDefect> reason;
};

/// The name of the source in health.
[[nodiscard]] std::string_view healthText(ProgramSource source);

/// The name of the defect in health.
[[nodiscard]] std::string_view healthText(ProgramFileDefect defect);

}  // namespace dsp
