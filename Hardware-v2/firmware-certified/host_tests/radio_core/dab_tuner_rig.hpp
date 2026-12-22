// uses-cert: stamp-file GOLD 4D34-F2AC-39CB-256E
/// @file
/// A DAB tuner over the tuner rig.
#pragma once

#include "radio/dab_tuner.hpp"
#include "tuner_rig.hpp"
#include "tuner_test_constants.hpp"

namespace radio_test {

/// A tuner over a chip that runs DAB, or the given state.
// uses-cert: stamp GOLD F531-FE22-5D45-0242
struct DabRig {
    /// A rig whose chip runs this boot state.
    // uses-cert: stamp GOLD E6E5-FAAD-4385-1277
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
