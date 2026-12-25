// uses-cert: stamp-file GOLD C351-04D3-7333-753C
/// @file
/// Port through which the HTTP layer reaches the mixer.
#pragma once

#include <expected>
#include <span>
#include <variant>

#include "api/port_failure.hpp"
#include "dsp/mixer_change.hpp"
#include "dsp/mixer_state.hpp"

namespace api {

/// The mixer as it is now and what each of its strips lets be done.
// uses-cert: stamp GOLD 1A12-EAB4-0F20-12D8
struct MixerView {
    /// Levels, mutes and listened input.
    dsp::MixerState state;
    /// What may be changed now.
    dsp::MixerCapabilities capabilities;
};

/// Why a change was not made: the mixer refused it, or its port failed
/// because the sound is held.
using MixerFailure = std::variant<dsp::MixerRefusal, PortFailure>;

/// The mixer. No call switches the analog supply on, and every call answers
/// within kPortReplyTimeoutMs.
// uses-cert: stamp GOLD BFFE-9E70-2B88-DE26
class IMixer {
public:
    /// Lets the concrete port release its resources.
    virtual ~IMixer() = default;

    /// The mixer now. It always answers: what cannot be read is shown as
    /// stored, with every mute open. It changes nothing.
    [[nodiscard]] virtual MixerView view() const = 0;

    /// Makes all the changes or, on a refusal of the rules, none; what mutes
    /// or lowers is made first. AnalogOff
    /// without the supply and Busy while the DSP cannot take them: then
    /// nothing is queued. While the sound is held, what would open or raise
    /// it fails with the Held failure of the reason; what closes or lowers
    /// it passes. When a command fails, those before it stay.
    [[nodiscard]] virtual std::expected<void, MixerFailure> apply(
        std::span<const dsp::MixerChange> changes) = 0;
};

}  // namespace api
