// uses-cert: stamp-file GOLD B5AA-5E64-4F16-B2D8
/// @file
/// The reset of esptool on DTR and RTS.
#pragma once

#include <cstddef>
#include <optional>

#include "core/point.hpp"
#include "usb/usb_types.hpp"

namespace usb {

/// Recognizes ClassicReset of esptool (kClassicResetSteps) in the changes
/// of DTR and RTS, within kResetSequenceLimit from its first step. Only
/// that exact sequence counts: a terminal that opens or closes the port
/// never asks for the download (condition 2 of the Architetto).
// uses-cert: stamp GOLD 9310-1E8C-205A-3A14
class ResetSignals {
public:
    /// Takes the lines the host set at this instant. A state equal to
    /// the one before is no change.
    void observe(LineState lines, core::Instant<core::ms> at) noexcept;

    /// Whether the last lines taken ended the sequence.
    [[nodiscard]] bool completed() const noexcept;

private:
    /// Moves along the sequence with lines that changed.
    void step(LineState lines, core::Instant<core::ms> at) noexcept;

    /// Whether the lines are the next step, in time.
    [[nodiscard]] bool continues(LineState lines,
                                 core::Instant<core::ms> at) const noexcept;

    std::optional<LineState> last_;
    std::size_t matched_ = 0;
    core::Instant<core::ms> started_{core::Delay<core::ms>{0}};
    bool completed_ = false;
};

}  // namespace usb
