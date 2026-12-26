// uses-cert: stamp-file GOLD 558D-D8B1-63F8-0F51
/// @file
/// The dynamic bass boost of the program.

#include "dsp/bass_boost.hpp"

#include "dsp/bypass_controls.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/cell_map_v6_bass_boost_constants.hpp"
#include "dsp/sound_constants.hpp"
#include "dsp/table_write.hpp"
#include "dsp/word_mix.hpp"

namespace dsp {

namespace {

/// The words of a filter or curve at this level, between the flat words
/// and the shipped ones.
template <std::size_t Size>
// uses-cert: stamp GOLD 469F-65F6-22CD-5476
std::array<std::int32_t, Size> atLevel(
    const std::array<ParamWord, Size>& shipped,
    const std::array<std::int32_t, Size>& flat, EnhanceLevel level)
{
    std::array<std::int32_t, Size> words{};
    std::ranges::transform(shipped, flat, words.begin(),
        [level](ParamWord full, std::int32_t rest) {
            return mixedWord(ParamWord{rest}, full, level).value();
        });
    return words;
}

/// Writes the filter and the curve of one channel.
// uses-cert: stamp GOLD C3CA-D4AD-0456-18A7
std::expected<void, DspError> writeChannel(SafeloadWriter& writer,
    const BassChannel& channel, EnhanceLevel level)
{
    std::array<std::int32_t, kBassFilterWords> flatFilter{};
    flatFilter.front() = kFilterUnity.value();
    std::array<std::int32_t, kBassTableWords> flatTable{};
    flatTable.fill(kFilterUnity.value());
    return writeTable(writer, channel.filter,
        atLevel(channel.filterWords, flatFilter, level))
        .and_then([&writer, &channel, &flatTable, level] {
            return writeTable(writer, channel.table,
                atLevel(channel.tableWords, flatTable, level));
        });
}

}  // namespace

// uses-cert: stamp GOLD 4B32-C52B-621A-05B4
std::expected<void, DspError> BassBoost::set(EnhanceLevel level)
{
    return silent_.run([this, level] {
        return writeChannel(writer_, kBassLeft, level)
            .and_then([this, level] {
                return writeChannel(writer_, kBassRight, level);
            })
            .and_then([this, level] {
                return mixer::BypassControls{writer_}.set(
                    mixer::BypassSection::Bass, mixer::sectionFor(level));
            });
    });
}

}  // namespace dsp
