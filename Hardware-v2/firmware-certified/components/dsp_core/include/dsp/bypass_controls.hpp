// uses-cert: stamp-file GOLD 9AB7-3F2F-A6F5-35A4
/// @file
/// Puts the bass and the spread sections of program v6 in or out.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/enhance_level.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp::mixer {

/// A section of the program that can be left out.
enum class BypassSection : std::uint8_t { Bass, Spread };

/// Whether the signal goes through a section or around it.
enum class SectionState : std::uint8_t { Bypassed, Active };

/// A section is in the signal while its level is above zero.
[[nodiscard]] SectionState sectionFor(EnhanceLevel level) noexcept;

/// Writes Bypass_Bass and Bypass_Spread. The program has no ramp there and
/// the plan asks no mute around the change.
// uses-cert: stamp GOLD 7C3C-0A23-72A2-4602
class BypassControls {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD EA8E-324F-E7EB-C100
    explicit BypassControls(SafeloadWriter& writer) noexcept
        : writer_(writer) {}

    /// Puts the section in that state.
    [[nodiscard]] std::expected<void, DspError> set(
        BypassSection section, SectionState state);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp::mixer
