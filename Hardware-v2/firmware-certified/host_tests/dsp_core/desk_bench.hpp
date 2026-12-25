// uses-cert: stamp-file GOLD C351-8D93-2126-F112
/// @file
/// The listening desk over the fake chip.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "dsp/listening_desk.hpp"
#include "safeload_log.hpp"
#include "strip_bench.hpp"
#include "v6_cell_test_constants.hpp"

namespace dsp::test {

/// The desk with its ports.
// uses-cert: stamp GOLD 8112-216E-EAF0-FA10
struct DeskBench {
    /// Bus, delay and safeload.
    StripChip chip;
    /// Core that runs until stopped.
    fakes::FakeCoreProbe probe;
    /// Writer of the input strips.
    mixer::InputStripWriter inputs{chip.safeload, chip.delay};
    /// The equalizer, flat.
    mixer::EqBankSwitch banks{
        {chip.safeload, chip.bus, probe, chip.delay, inputs}};
    /// Desk under test.
    ListeningDesk desk{{chip.safeload, inputs, banks, probe}};

    /// The word the input holds on its left channel.
    // uses-cert: stamp GOLD 8DC8-DF8B-7E63-B1FC
    [[nodiscard]] std::int32_t held(MixerInput input) const
    {
        const auto cells = mixer::kInputVolumeCells.at(
            static_cast<std::size_t>(input));
        return wordsOf(chip.bus, cells.left).back();
    }

    /// Every word the cell received.
    // uses-cert: stamp GOLD 2F7A-FECD-3478-BDCA
    [[nodiscard]] std::vector<std::int32_t> words(std::uint16_t cell) const
    {
        return wordsOf(chip.bus, cell);
    }
};

}  // namespace dsp::test
