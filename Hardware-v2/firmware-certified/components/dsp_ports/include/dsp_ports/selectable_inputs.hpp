// uses-cert: stamp-file GOLD B504-DCFB-915B-B3A3
/// @file
/// The inputs of the mixer as the rule of the sources sees them.
#pragma once

#include "dsp/input_availability.hpp"
#include "svc/source_selectability.hpp"

namespace dsp_ports {

/// An input may be opened when its source can be listened to. It holds no
/// rule of its own.
// uses-cert: stamp GOLD 54B9-060B-81C2-F191
class SelectableInputs final : public dsp::mixer::IInputAvailability {
public:
    /// The rule must outlive this.
    // uses-cert: stamp GOLD 196E-CD3E-5F74-9199
    explicit SelectableInputs(
        const svc::ISourceSelectability& sources) noexcept
        : sources_(sources) {}

    [[nodiscard]] dsp::mixer::InputAvailability of(
        dsp::MixerInput input) const noexcept override;

private:
    const svc::ISourceSelectability& sources_;
};

}  // namespace dsp_ports
