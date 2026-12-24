// uses-cert: stamp-file GOLD D6D2-4159-248F-E850
/// @file
/// A DAB tuner over the tuner rig.
#pragma once

#include "radio/dab_tuner.hpp"
#include "tuner_rig.hpp"
#include "tuner_test_constants.hpp"

namespace radio_test {

/// A tuner over a chip that runs DAB, or the given state.
// uses-cert: stamp GOLD F6F1-5B5B-7D3F-81D6
struct DabRig {
    /// A rig whose chip runs this boot state.
    // uses-cert: stamp GOLD 3E81-9CED-73A9-1553
    explicit DabRig(const radio::BootState& state =
                        radio::BootState::booted(radio::Band::Dab)) noexcept
        : chip(state)
    {
    }

    /// Chip, transport and boot state.
    TunerRig chip;
    /// The unit under test.
    radio::DabTuner tuner{chip.transport, chip.boot, chip.stc};
};

}  // namespace radio_test
