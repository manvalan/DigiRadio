// uses-cert: stamp-file GOLD BE6A-B15D-63B6-52B6
/// @file
/// Which inputs may open, as a test says.
#pragma once

#include <optional>

#include "dsp/input_availability.hpp"

namespace dsp::test {

/// Every input may open, but the one a test closes.
// uses-cert: stamp GOLD A6AA-8ED0-D71E-A0D0
class FakeInputs : public dsp::mixer::IInputAvailability {
public:
    // uses-cert: stamp GOLD 96D1-440B-5D6E-20C2
    [[nodiscard]] dsp::mixer::InputAvailability of(
        dsp::MixerInput input) const noexcept override
    {
        if (real != nullptr) {
            return real->of(input);
        }
        return forbidden == input ? dsp::mixer::InputAvailability::Unavailable
                                  : dsp::mixer::InputAvailability::Available;
    }

    /// The input that may not open, if any.
    std::optional<dsp::MixerInput> forbidden;
    /// When set, what really answers.
    const dsp::mixer::IInputAvailability* real = nullptr;
};

}  // namespace dsp::test
