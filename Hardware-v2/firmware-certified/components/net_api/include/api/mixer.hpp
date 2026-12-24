// uses-cert: stamp-file GOLD 04E3-F850-000E-7E01
/// @file
/// Port through which the HTTP layer reaches the mixer.
#pragma once

#include <expected>
#include <span>

#include "dsp/mixer_change.hpp"
#include "dsp/mixer_state.hpp"

namespace api {

/// The mixer as it is now and what each of its strips lets be done.
// uses-cert: stamp GOLD D43F-5AB5-57C0-4D9A
struct MixerView {
    /// Levels, mutes and listened input.
    dsp::MixerState state;
    /// What may be changed now.
    dsp::MixerCapabilities capabilities;
};

/// The mixer. No call switches the analog supply on, and every call answers
/// within kPortReplyTimeoutMs.
// uses-cert: stamp GOLD 3154-7D5A-CB1D-1283
class IMixer {
public:
    /// Lets the concrete port release its resources.
    virtual ~IMixer() = default;

    /// The mixer now. It always answers: what cannot be read is shown as
    /// stored, with every mute open. It changes nothing.
    [[nodiscard]] virtual MixerView view() const = 0;

    /// Makes all the changes or, on a refusal of the rules, none. AnalogOff
    /// without the supply and Busy while the DSP cannot take them: then
    /// nothing is queued. When a command fails, those before it stay.
    [[nodiscard]] virtual std::expected<void, dsp::MixerRefusal> apply(
        std::span<const dsp::MixerChange> changes) = 0;
};

}  // namespace api
