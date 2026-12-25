// uses-cert: stamp-file GOLD 4404-CAD2-FF79-C7E6
/// @file
/// The mixer of the HTTP layer over the DSP task.

#include "dsp_ports/mixer_adapter.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <optional>
#include <type_traits>
#include <variant>

#include "api/api_constants.hpp"
#include "dsp/mixer_capabilities_constants.hpp"
#include "dsp/mixer_inputs.hpp"
#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/profile_mapping.hpp"

namespace dsp_ports {

namespace {

/// A request asks at most one command for each strip and kind.
static_assert((kMixerCommandsPerRequest - 1) * kSoundCommandTimeout
                      + kVolumeTimeout
                  < std::chrono::milliseconds{api::kPortReplyTimeoutMs},
              "apply must answer within the reply time of the port");

/// A level in dB as the typed level of the services, held in the range.
// uses-cert: stamp GOLD 6F17-A761-2FD4-54D9
core::Level<core::ddB> tenthsOf(double db, const dsp::LevelSpan& span)
{
    using Tenth = core::ddB::Scale;
    const double held = std::clamp<double>(db * Tenth::den / Tenth::num,
        span.lowest.value(), span.highest.value());
    return core::Level<core::ddB>{
        static_cast<core::Level<core::ddB>::Rep>(std::lround(held))};
}

/// The strip the chosen source plays through; the beep has none.
// uses-cert: stamp GOLD B9C2-2B08-FF12-432F
std::optional<dsp::MixerInput> stripOf(svc::AudioSource source)
{
    switch (source) {
    case svc::AudioSource::Bluetooth:
        return dsp::MixerInput::Bluetooth;
    case svc::AudioSource::Esp32:
        return dsp::MixerInput::Esp32;
    case svc::AudioSource::Beep:
        return std::nullopt;
    case svc::AudioSource::Fm:
    case svc::AudioSource::Dab:
        break;
    }
    return dsp::MixerInput::Radio;
}

/// The program's capabilities, with a mute only for the listened input.
// uses-cert: stamp GOLD B371-417B-0979-83E0
dsp::MixerCapabilities capabilitiesFor(
    std::optional<dsp::MixerInput> listened)
{
    dsp::MixerCapabilities now = dsp::kProgramV51Mixer;
    for (std::size_t at = 0; at < dsp::kMixerStripCount; ++at) {
        if (listened != static_cast<dsp::MixerInput>(at)) {
            now.inputs[at].mute = dsp::MuteKind::Unavailable;
        }
    }
    return now;
}

/// What the chip was last read to hold of the mixer.
// uses-cert: stamp GOLD EE0E-5346-F11C-A9E7
struct Held {
    dsp::AudioSettings audio;
    dsp::MixerChipState mixer;
};

/// Known only on a running chip.
// uses-cert: stamp GOLD 0A9F-32AC-FA86-3376
std::optional<Held> heldOf(const dsp::AudioSnapshot& snapshot)
{
    const dsp::DspSnapshot status = snapshot.latest();
    const auto mixer = snapshot.mixer();
    if (status.state != dsp::DspState::Running || !status.audio || !mixer) {
        return std::nullopt;
    }
    return Held{*status.audio, *mixer};
}

/// Every input at the trim the program ships and every mute open, with the
/// chosen volume on the speaker.
// uses-cert: stamp GOLD 4309-C9D3-DDC5-1FF0
dsp::MixerStateParts storedParts(core::VolumeLevel volume)
{
    const dsp::InputStrip input{
        *core::TrimGain::make(dsp::kFixedOutputLevel),
        dsp::MuteState::Passing};
    const dsp::OutputStrip line{
        *core::VolumeLevel::make(dsp::kFixedOutputLevel),
        dsp::MuteState::Passing};
    return {{input, input, input},
            {dsp::OutputStrip{volume, dsp::MuteState::Passing}, line, line},
            dsp::MixerInput::Radio};
}

/// Puts what the chip holds over the stored parts.
// uses-cert: stamp GOLD 9FFE-A593-05BA-FF44
void overlay(dsp::MixerStateParts& parts, const Held& held,
             const dsp::MixerCapabilities& capabilities)
{
    for (std::size_t at = 0; at < dsp::kMixerStripCount; ++at) {
        parts.inputs[at].level = *core::TrimGain::make(tenthsOf(
            held.mixer.trims[at].decibels(), capabilities.inputs[at].span));
    }
    dsp::OutputStrip& speaker = parts.outputs.front();
    speaker.level = *core::VolumeLevel::make(tenthsOf(
        held.audio.volumeDb, capabilities.outputs.front().span));
    speaker.mute = held.mixer.outputMute;
}

/// The command of the DSP task that carries the action out.
// uses-cert: stamp GOLD 2464-C777-1924-97B4
dsp::AudioCommand commandOf(const dsp::MixerAction& action)
{
    return std::visit(
        [](const auto& wanted) -> dsp::AudioCommand {
            if constexpr (std::is_constructible_v<dsp::PathCommand,
                                                  decltype(wanted)>) {
                return dsp::PathCommand{wanted};
            } else {
                return wanted;
            }
        },
        action);
}

/// What the app is told about a command that failed: the reason of a held
/// sound, or else the refusal of the mixer.
// uses-cert: stamp GOLD 1F3E-22C0-F9A3-4BE7
api::MixerFailure failureOf(dsp::DspError cause)
{
    if (const auto told = portFailureOf(cause);
        told >= api::PortFailure::HeldStopping) {
        return told;
    }
    return cause == dsp::DspError::NotPowered ? dsp::MixerRefusal::AnalogOff
                                              : dsp::MixerRefusal::Busy;
}

}  // namespace

// uses-cert: stamp GOLD 7FC0-FD98-B737-61D9
api::MixerView MixerAdapter::view() const
{
    return seen(ports_.source.hold());
}

// uses-cert: stamp GOLD AA47-B0F9-84DB-AAF8
std::expected<void, api::MixerFailure> MixerAdapter::apply(
    std::span<const dsp::MixerChange> changes)
{
    const svc::SourceHold held = ports_.source.hold();
    return ready()
        .and_then([this, &held, changes] {
            const api::MixerView now = seen(held);
            return dsp::MixerRules{now.capabilities}.apply(now.state, changes);
        })
        .transform_error(
            [](dsp::MixerRefusal why) { return api::MixerFailure{why}; })
        .and_then([this](const dsp::MixerOutcome& outcome)
                      -> std::expected<void, api::MixerFailure> {
            for (const dsp::MixerAction& action : outcome.actions) {
                if (const auto sent = send(action); !sent) {
                    return sent;
                }
            }
            return {};
        });
}

/// The mixer with the source held as given.
// uses-cert: stamp GOLD C9FC-44C2-E2D4-A99F
api::MixerView MixerAdapter::seen(const svc::SourceHold& held) const
{
    const auto listened = stripOf(held.current);
    const dsp::MixerCapabilities capabilities = capabilitiesFor(listened);
    dsp::MixerStateParts parts =
        storedParts(ports_.saved.current().volume());
    parts.listening =
        listened.value_or(*stripOf(held.lastRadio));
    if (const auto chip = heldOf(ports_.snapshot)) {
        overlay(parts, *chip, capabilities);
        if (listened && chip->audio.muted) {
            parts.inputs[static_cast<std::size_t>(*listened)].mute =
                dsp::MuteState::Muted;
        }
    }
    // Every level is held in its range and only a mutable strip is muted.
    return {*dsp::MixerState::make(parts, capabilities), capabilities};
}

/// Whether a change may be asked of the chip now.
// uses-cert: stamp GOLD 1F09-D897-BAB6-42DD
std::expected<void, dsp::MixerRefusal> MixerAdapter::ready() const
{
    if (ports_.snapshot.latest().state == dsp::DspState::AnalogOff) {
        return std::unexpected(dsp::MixerRefusal::AnalogOff);
    }
    // A command now would reopen or move what the standby shut.
    if (ports_.standby.held()) {
        return std::unexpected(dsp::MixerRefusal::Busy);
    }
    if (!heldOf(ports_.snapshot)) {
        return std::unexpected(dsp::MixerRefusal::Busy);
    }
    return {};
}

/// Carries out one action.
// uses-cert: stamp GOLD 43EA-C810-59CE-7A0F
std::expected<void, api::MixerFailure> MixerAdapter::send(
    const dsp::MixerAction& action)
{
    const bool ramps = std::holds_alternative<dsp::SetVolumeDb>(action);
    return carryOut(ports_.mailbox, commandOf(action),
                    ramps ? kVolumeTimeout : kSoundCommandTimeout)
        .transform_error(failureOf);
}

}  // namespace dsp_ports
