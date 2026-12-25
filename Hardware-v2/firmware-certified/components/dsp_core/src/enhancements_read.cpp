// uses-cert: stamp-file GOLD C3CC-2D86-BBEF-A9C0
/// @file
/// The enhancement levels the chip holds.

#include "dsp/enhancements_read.hpp"

#include <cstdint>

#include "dsp/bypass_constants.hpp"
#include "dsp/cell_map_v6_image_constants.hpp"
#include "dsp/cell_map_v6_program_bus_constants.hpp"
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

/// The level of a section, none when the program goes around it.
// uses-cert: stamp GOLD FF04-13EA-7BFF-6B69
std::expected<EnhanceLevel, DspError> heard(
    IAdauBus& bus, CellAddress bypass, EnhanceLevel written)
{
    return readCellWord(bus, addressOf(bypass))
        .and_then([written](std::int32_t held)
            -> std::expected<EnhanceLevel, DspError> {
            if (held == kFloatingCellWord) {
                return std::unexpected(DspError::Unhealthy);
            }
            return held == mixer::kSectionIn.value() ? written
                                                     : *EnhanceLevel::make(0);
        });
}

/// The levels as the cells of the two sections hold them.
// uses-cert: stamp GOLD 8879-72B1-2A95-4ADC
std::expected<EnhancementLevels, DspError> written(IAdauBus& bus)
{
    const auto last = static_cast<std::uint16_t>(
        addressOf(v6::kCellBassTableLeft) + kBassTableWords - 1);
    return levelIn(bus, v6::kCellSpread, ParamWord{0},
    v6::kShippedSpread.front())
        .and_then([&bus, last](EnhanceLevel stereo) {
            return levelIn(bus, CellAddress{last}, kFilterUnity,
                           v6::kShippedBassTableLeft.back())
                .transform([stereo](EnhanceLevel bass) {
                    return EnhancementLevels{stereo, bass};
                });
        });
}

}  // namespace

// uses-cert: stamp GOLD CB83-D936-5110-B836
std::expected<EnhancementLevels, DspError> readEnhancements(IAdauBus& bus)
{
    return written(bus).and_then([&bus](EnhancementLevels levels) {
        return heard(bus, v6::kCellBypassSpread, levels.stereo)
            .and_then([&bus, levels](EnhanceLevel stereo) {
                return heard(bus, v6::kCellBypassBass, levels.bass)
                    .transform([stereo](EnhanceLevel bass) {
                        return EnhancementLevels{stereo, bass};
                    });
            });
    });
}

}  // namespace dsp
