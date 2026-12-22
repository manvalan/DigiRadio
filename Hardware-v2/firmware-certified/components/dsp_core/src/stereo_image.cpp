// uses-cert: stamp-file GOLD 34D3-99D1-42FD-5A42
/// @file
/// Stereo spread and output matrix of the program.

#include "dsp/stereo_image.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/cell_map_image_constants.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/table_write.hpp"
#include "dsp/word_mix.hpp"

namespace dsp {

namespace {

/// Linear gains of the matrix, in cell order: LL, LR, RL, RR.
// uses-cert: stamp GOLD FA6C-2297-C38C-537E
std::array<double, kShippedMatrix.size()> gainsOf(
    const MatrixSetting& setting)
{
    const double width =
        setting.mono == MonoMode::On ? 0 : setting.width.factor();
    const double same = (1 + width) / 2;
    const double cross = (1 - width) / 2;
    const double left = 1 - std::max(setting.balance.side(), 0.0);
    const double right = 1 + std::min(setting.balance.side(), 0.0);
    return {same * left, cross * left, cross * right, same * right};
}

}  // namespace

// uses-cert: stamp GOLD 002D-6DE7-6547-7E3E
std::expected<void, DspError> StereoImage::setMatrix(
    const MatrixSetting& setting)
{
    const auto gains = gainsOf(setting);
    std::array<std::int32_t, kShippedMatrix.size()> words{};
    for (std::size_t at = 0; at < gains.size(); ++at) {
        const auto word = toFixed824(gains[at]);
        if (!word) {
            return std::unexpected(word.error());
        }
        words[at] = *word;
    }
    return writeTable(writer_, kCellMatrix, words);
}

// uses-cert: stamp GOLD 88F5-C922-D9DE-A576
std::expected<void, DspError> StereoImage::setSpread(EnhanceLevel level)
{
    std::array<std::int32_t, kShippedSpread.size()> words{};
    std::ranges::transform(kShippedSpread, words.begin(),
        [level](ParamWord full) {
            return mixedWord(ParamWord{0}, full, level).value();
        });
    return writeTable(writer_, kCellSpread, words);
}

}  // namespace dsp
