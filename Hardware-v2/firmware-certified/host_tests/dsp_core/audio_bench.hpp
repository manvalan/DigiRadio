// uses-cert: stamp-file GOLD 1372-FEE3-C98E-ECD3
/// @file
/// The audio controls on a fake chip, shared by their host tests.
#pragma once

#include <cstdint>
#include <vector>

#include "dsp/audio_controls.hpp"
#include "dsp/safeload.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"
#include "safeload_log.hpp"

namespace dsp::test {

/// The controls on fake ports, on a chip with the export volume.
// uses-cert: stamp GOLD 4A8C-AC6F-5521-8BA6
struct AudioBench {
    /// Shared call log.
    dsp::fakes::CallLog log;
    /// Recording bus.
    dsp::fakes::FakeAdauBus bus{log};
    /// Recording delay.
    dsp::fakes::FakeDelay delay{log};
    /// Core that runs until stopped.
    dsp::fakes::FakeCoreProbe run;
    /// Controls under test.
    dsp::AudioControls controls{{bus, delay, run}};

    /// Loads both volume cells with the export default.
    // uses-cert: stamp GOLD ADC8-FE5B-C16E-E7B0
    AudioBench() { chipHolds(dsp::test::kStartWord, dsp::test::kStartWord); }

    /// Puts words in the two master volume cells of the chip.
    // uses-cert: stamp GOLD 5A72-0D62-85B9-3DD5
    void chipHolds(std::int32_t left, std::int32_t right)
    {
        preload(dsp::test::kMasterVolLeftCell, left);
        preload(dsp::test::kMasterVolRightCell, right);
    }

    /// Puts one word in a cell.
    // uses-cert: stamp GOLD ACCB-9ED5-2BE8-C3A8
    void preload(std::uint16_t cell, std::int32_t word)
    {
        const auto bytes = dsp::cellBytes(word);
        bus.preload(cell, {bytes.begin(), bytes.end()});
    }
};

/// Every cell load of the bench, as (cell, word).
// uses-cert: stamp GOLD 1D6A-AFC4-C3D1-95A2
inline std::vector<Loaded> loads(const AudioBench& bench)
{
    return dsp::test::loadedCells(bench.bus);
}

/// The loads that mute or unmute both source cells with a word.
// uses-cert: stamp GOLD C623-945A-C47E-F3F7
inline std::vector<Loaded> sourceMute(std::int32_t word)
{
    return {{dsp::test::kSourceMuteLeftCell, word},
            {dsp::test::kSourceMuteRightCell, word}};
}

}  // namespace dsp::test
