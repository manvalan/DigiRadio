// uses-cert: stamp-file GOLD 533E-62F7-8B2A-0DF3
/// @file
/// Port through which the HTTP layer reaches the mixer.
#pragma once

#include <expected>
#include <optional>
#include <span>
#include <utility>

#include "dsp/mixer_change.hpp"
#include "dsp/mixer_state.hpp"
#include "api/port_failure.hpp"

namespace api {

/// The mixer as it is now and what each of its strips lets be done.
// uses-cert: stamp GOLD 1A12-EAB4-0F20-12D8
struct MixerView {
    /// Levels, mutes and listened input.
    dsp::MixerState state;
    /// What may be changed now.
    dsp::MixerCapabilities capabilities;
};

static_assert(std::to_underlying(PortFailure::HeldRestart)
                      - std::to_underlying(PortFailure::HeldStopping)
                  == std::to_underlying(dsp::MixerRefusal::HeldRestart)
                      - std::to_underlying(dsp::MixerRefusal::HeldStopping),
              "every held failure needs its refusal");

/// The mixer refusal of a held failure; nothing for any other failure.
// uses-cert: stamp GOLD 924B-617B-D902-5FA2
[[nodiscard]] constexpr std::optional<dsp::MixerRefusal> mixerRefusalOf(
    PortFailure failure) noexcept
{
    if (failure < PortFailure::HeldStopping) {
        return std::nullopt;
    }
    return static_cast<dsp::MixerRefusal>(
        std::to_underlying(dsp::MixerRefusal::HeldStopping)
        + std::to_underlying(failure)
        - std::to_underlying(PortFailure::HeldStopping));
}

/// The held failure of a mixer refusal; nothing for any other refusal.
// uses-cert: stamp GOLD E9C3-64EB-925C-FB51
[[nodiscard]] constexpr std::optional<PortFailure> heldFailureOf(
    dsp::MixerRefusal refusal) noexcept
{
    if (refusal < dsp::MixerRefusal::HeldStopping) {
        return std::nullopt;
    }
    return static_cast<PortFailure>(
        std::to_underlying(PortFailure::HeldStopping)
        + std::to_underlying(refusal)
        - std::to_underlying(dsp::MixerRefusal::HeldStopping));
}

/// The mixer. No call switches the analog supply on, and every call answers
/// within kPortReplyTimeoutMs.
// uses-cert: stamp GOLD CE32-6F4F-ECCB-CC92
class IMixer {
public:
    /// Lets the concrete port release its resources.
    virtual ~IMixer() = default;

    /// The mixer now. It always answers: what cannot be read is shown as
    /// stored, with every mute open. It changes nothing.
    [[nodiscard]] virtual MixerView view() const = 0;

    /// Makes all the changes or, on a refusal of the rules, none. AnalogOff
    /// without the supply and Busy while the DSP cannot take them: then
    /// nothing is queued. When a command fails, those before it stay; a
    /// held sound refuses what would open or raise, with its Held value.
    [[nodiscard]] virtual std::expected<void, dsp::MixerRefusal> apply(
        std::span<const dsp::MixerChange> changes) = 0;
};

}  // namespace api
