// uses-cert: stamp-file GOLD 05A1-5A9F-A43B-8127
/// @file
/// The audio controls on a fake chip, shared by their host tests.
#pragma once

#include <cstdint>
#include <vector>

#include "dsp/audio_controls.hpp"
#include "dsp/safeload.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
#include "fakes.hpp"
#include "safeload_log.hpp"

namespace dsp::test {

/// The controls on fake ports, on a chip with the export volume.
// uses-cert: stamp GOLD 6C69-A0CF-BFB8-2318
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
    // uses-cert: stamp GOLD 8662-BDB8-9E8A-37AA
    AudioBench()
    {
        chipHolds(dsp::test::kStartWord, dsp::test::kStartWord);
        // As the image ships it: the radio is heard.
        preload(dsp::test::kInputRadioLeftCell, dsp::test::kUnityCell);
    }

    /// Puts words in the two master volume cells of the chip.
    // uses-cert: stamp GOLD CB7B-FC16-4538-EAF0
    void chipHolds(std::int32_t left, std::int32_t right)
    {
        preload(dsp::test::kMasterVolLeftCellV6, left);
        preload(dsp::test::kMasterVolRightCellV6, right);
    }

    /// Puts one word in a cell.
    // uses-cert: stamp GOLD 838F-6861-23C4-74E4
    void preload(std::uint16_t cell, std::int32_t word)
    {
        const auto bytes = dsp::cellBytes(word);
        bus.preload(cell, {bytes.begin(), bytes.end()});
    }
};

/// Every cell load of the bench, as (cell, word).
// uses-cert: stamp GOLD 85B3-B6E4-4DB7-84E6
inline std::vector<Loaded> loads(const AudioBench& bench)
{
    return dsp::test::loadedCells(bench.bus);
}

/// The loads that mute or unmute both source cells with a word.
// uses-cert: stamp GOLD 7395-B04C-843F-29F4
inline std::vector<Loaded> sourceMute(std::int32_t word)
{
    return {{dsp::test::kSourceMuteLeftCellV6, word},
            {dsp::test::kSourceMuteRightCellV6, word}};
}

}  // namespace dsp::test
