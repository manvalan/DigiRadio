// uses-cert: stamp-file GOLD A0A2-DD1E-D1F4-DACB
/// @file
/// The strip cells of a chip as a v6 scene sets them, to preload and to
/// compare.
#pragma once

#include <cstdint>
#include <map>

#include "dsp/audio_constants.hpp"
#include "dsp/big_endian.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/headroom_rule.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/strip_writer_constants.hpp"
#include "strip_bench.hpp"

namespace dsp::test {

/// A word for each cell.
using CellWords = std::map<std::uint16_t, std::int32_t>;

/// The word of a mute.
// uses-cert: stamp GOLD 0DCD-ECCD-697A-AB06
inline std::int32_t muteWordOf(MuteState state)
{
    return state == MuteState::Muted ? dsp::kMuteClosed : dsp::kMuteOpen;
}

/// Puts a pair of cells in the list.
// uses-cert: stamp GOLD F0B5-29D0-9B78-3AE6
inline void addPair(
    CellWords& words, const StereoCells& cells, std::int32_t word)
{
    words[cells.left] = word;
    words[cells.right] = word;
}

/// Every input cell, the headroom and the cells of the line outputs.
// uses-cert: stamp GOLD 85F1-3394-AA1E-CEC9
inline CellWords cellsOf(const mixer::MixScene& scene)
{
    CellWords words;
    for (std::size_t at = 0; at < kMixerStripCount; ++at) {
        const auto& strip = scene.input(static_cast<MixerInput>(at));
        addPair(words, mixer::kInputVolumeCells[at], wordAt(
            strip.level.value()));
        addPair(words, mixer::kInputMuteCells[at], muteWordOf(strip.mute));
    }
    for (std::size_t at = 1; at < kMixerStripCount; ++at) {
        const auto& strip = scene.output(static_cast<MixerOutput>(at));
        addPair(words, mixer::kOutputVolumeCells[at], wordAt(
            strip.level.value()));
        addPair(words, mixer::kOutputMuteCellsV6[at],
                muteWordOf(strip.mute));
    }
    addPair(words, mixer::kHeadroomCells, wordAt(mixer::headroomFor(
        scene.openInputs(), mixer::EqBoost::fixed(mixer::kUnityLevel))
        .value()));
    return words;
}

/// Puts the chip in the state of the scene.
// uses-cert: stamp GOLD 70CF-8AEB-4955-3760
inline void preload(fakes::FakeAdauBus& bus, const mixer::MixScene& scene)
{
    for (const auto& [cell, word] : cellsOf(scene)) {
        const auto bytes = cellBytes(word);
        bus.preload(cell, {bytes.begin(), bytes.end()});
    }
}

/// What those cells hold now.
// uses-cert: stamp GOLD 7262-9DA0-E21D-0B34
inline CellWords heldLike(
    fakes::FakeAdauBus& bus, const mixer::MixScene& scene)
{
    CellWords held = cellsOf(scene);
    for (auto& [cell, word] : held) {
        word = readCellWord(bus, cell).value();
    }
    return held;
}

}  // namespace dsp::test
