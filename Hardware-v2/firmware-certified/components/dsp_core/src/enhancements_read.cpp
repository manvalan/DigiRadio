// uses-cert: stamp-file GOLD 07EA-13DC-EEEF-EA5E
/// @file
/// The enhancement levels the chip holds.

#include "dsp/enhancements_read.hpp"

#include <cstdint>

#include "dsp/cell_map_image_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/sound_constants.hpp"
#include "dsp/word_mix.hpp"

namespace dsp {

namespace {

/// The level that the word of one cell stands for.
// uses-cert: stamp GOLD 37B8-B3C3-ADA1-4793
std::expected<EnhanceLevel, DspError> levelIn(
    IAdauBus& bus, CellAddress cell, ParamWord rest, ParamWord full)
{
    return readCellWord(bus, addressOf(cell))
        .and_then([rest, full](std::int32_t held)
            -> std::expected<EnhanceLevel, DspError> {
            // A floating line reads all ones, a hair below level 0.
            if (held == kFloatingCellWord) {
                return std::unexpected(DspError::Unhealthy);
            }
            return levelOfWord(rest, full, ParamWord{held});
        });
}

}  // namespace

// uses-cert: stamp GOLD 7023-D048-28A1-8CC2
std::expected<EnhancementLevels, DspError> readEnhancements(IAdauBus& bus)
{
    const auto last = static_cast<std::uint16_t>(
        addressOf(kCellBassTableLeft) + kBassTableWords - 1);
    return levelIn(bus, kCellSpread, ParamWord{0}, kShippedSpread.front())
        .and_then([&bus, last](EnhanceLevel stereo) {
            return levelIn(bus, CellAddress{last}, kFilterUnity,
                           kShippedBassTableLeft.back())
                .transform([stereo](EnhanceLevel bass) {
                    return EnhancementLevels{stereo, bass};
                });
        });
}

}  // namespace dsp
