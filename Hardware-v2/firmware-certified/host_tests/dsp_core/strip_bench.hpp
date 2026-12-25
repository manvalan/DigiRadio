// uses-cert: stamp-file GOLD 14BF-C978-8473-DD9E
/// @file
/// Fake chip and writers shared by the tests of the v6 strips.
#pragma once

#include <algorithm>
#include <vector>

#include "dsp/input_strip_writer.hpp"
#include "dsp/output_strip_writer.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/strip_writer_constants.hpp"
#include "safeload_log.hpp"
#include "strip_test_constants.hpp"

namespace dsp::test {

/// Bus, delay and safeload writer over one call log.
// uses-cert: stamp GOLD 658D-3173-C18C-002A
struct StripChip {
    fakes::CallLog log;
    fakes::FakeAdauBus bus{log};
    fakes::FakeDelay delay{log};
    SafeloadWriter safeload{bus, delay};

    /// Every cell loaded so far, in order.
    // uses-cert: stamp GOLD 6498-CDEE-44C1-6D89
    [[nodiscard]] std::vector<Loaded> loaded() const
    {
        return loadedCells(bus);
    }

    /// How many times the log holds that entry.
    // uses-cert: stamp GOLD 53C0-C6D5-CA94-DCE4
    [[nodiscard]] std::size_t logged(const char* entry) const
    {
        return static_cast<std::size_t>(std::ranges::count(log, entry));
    }
};

/// Speaker owner that records the volumes it is asked.
// uses-cert: stamp GOLD A841-F06E-7680-1F2A
class FakeSpeakerLevel : public mixer::ISpeakerLevel {
public:
    /// Records the volume, or fails.
    // uses-cert: stamp GOLD 5463-E1CE-BBB0-CAED
    std::expected<void, DspError> set(core::VolumeLevel level) override
    {
        asked.push_back(level);
        return answer;
    }

    /// Every volume asked.
    std::vector<core::VolumeLevel> asked;
    /// What the next request gets.
    std::expected<void, DspError> answer{};
};

/// The gain of that level.
// uses-cert: stamp GOLD 59B0-499C-77F4-0038
inline mixer::ChannelGain stripGain(core::Level<core::ddB> level)
{
    return mixer::ChannelGain::make(level).value();
}

/// The word of that level.
// uses-cert: stamp GOLD A172-AB1C-BC17-31F9
inline std::int32_t wordAt(core::Level<core::ddB> level)
{
    return mixer::levelWord(level).value().value();
}

}  // namespace dsp::test
