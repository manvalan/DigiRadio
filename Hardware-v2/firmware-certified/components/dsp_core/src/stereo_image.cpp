// uses-cert: stamp-file GOLD BAD1-AE18-4913-7A90
/// @file
/// Stereo spread and output matrix of the program.

#include "dsp/stereo_image.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/cell_map_v6_image_constants.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/table_write.hpp"
#include "dsp/word_mix.hpp"

namespace dsp {

namespace {

/// Linear gains of the matrix, in cell order: LL, LR, RL, RR.
// uses-cert: stamp GOLD 5C82-A918-2FE7-B9C1
std::array<double, v6::kShippedMatrix.size()> gainsOf(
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

// uses-cert: stamp GOLD 6811-0E46-2D9A-8486
std::expected<void, DspError> StereoImage::setMatrix(
    const MatrixSetting& setting)
{
    const auto gains = gainsOf(setting);
    std::array<std::int32_t, v6::kShippedMatrix.size()> words{};
    for (std::size_t at = 0; at < gains.size(); ++at) {
        const auto word = toFixed824(gains[at]);
        if (!word) {
            return std::unexpected(word.error());
        }
        words[at] = *word;
    }
    return writeTable(writer_, v6::kCellMatrix, words);
}

// uses-cert: stamp GOLD E833-EF1C-DCBA-9024
std::expected<void, DspError> StereoImage::setSpread(EnhanceLevel level)
{
    std::array<std::int32_t, v6::kShippedSpread.size()> words{};
    std::ranges::transform(v6::kShippedSpread, words.begin(),
        [level](ParamWord full) {
            return mixedWord(ParamWord{0}, full, level).value();
        });
    return writeTable(writer_, v6::kCellSpread, words);
}

}  // namespace dsp
