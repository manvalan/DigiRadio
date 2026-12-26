// uses-cert: stamp-file GOLD 308A-EEAE-BD4C-1895
/// @file
/// The inputs of the mixer as the rule of the sources sees them.

#include "dsp_ports/selectable_inputs.hpp"

#include <array>
#include <cstddef>

#include "dsp/mix_scene_constants.hpp"

namespace dsp_ports {

namespace {

/// The source each input carries, in the order of dsp::MixerInput. The radio
/// input carries FM and DAB, which the rule does not tell apart.
constexpr std::array<svc::AudioSource, dsp::kMixerStripCount> kSourceOf{
    svc::AudioSource::Fm, svc::AudioSource::Bluetooth,
    svc::AudioSource::Esp32};

}  // namespace

// uses-cert: stamp GOLD 9DB0-5E61-B25F-8A91
dsp::mixer::InputAvailability SelectableInputs::of(
    dsp::MixerInput input) const noexcept
{
    const auto source = kSourceOf[static_cast<std::size_t>(input)];
    return sources_.of(source) == svc::Selectability::Selectable
        ? dsp::mixer::InputAvailability::Available
        : dsp::mixer::InputAvailability::Unavailable;
}

}  // namespace dsp_ports
