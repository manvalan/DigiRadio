// uses-cert: stamp-file GOLD 9EA1-CF3F-976E-CFFD
/// @file
/// Stereo spread of the program.

#include "dsp/stereo_image.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "dsp/cell_map_image_constants.hpp"
#include "dsp/table_write.hpp"
#include "dsp/word_mix.hpp"

namespace dsp {

// uses-cert: stamp GOLD 3D24-DABF-72AD-36CF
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
