// uses-cert: stamp-file GOLD B3A3-CD03-F016-D19A
/// @file
/// Query of the master volume the chip holds.

#include "dsp/volume_readback.hpp"

#include <cmath>
#include <cstdint>

#include "dsp/audio_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/fixed_point.hpp"

namespace dsp {

namespace {

/// Volume in dB that a cell word stands for.
// uses-cert: stamp GOLD C546-7B51-BE3E-7262
std::expected<double, DspError> levelDb(std::int32_t word)
{
    if (word == kFloatingCellWord) {
        return std::unexpected(DspError::Unhealthy);
    }
    const double linear = fromFixed824(word);
    if (linear <= 0) {
        return kSilenceVolumeDb;
    }
    const double db =
        std::round(kDbDivisor * std::log10(linear) * kReadStepsPerDb)
        / kReadStepsPerDb;
    if (db > kMaxVolumeDb) {
        return std::unexpected(DspError::Unhealthy);
    }
    return db < kMinVolumeDb ? kSilenceVolumeDb : db;
}

/// Volume in dB of one cell of the chip.
// uses-cert: stamp GOLD 4B0B-A2B1-DFC5-EED9
std::expected<double, DspError> readLevel(IAdauBus& bus, std::uint16_t cell)
{
    return readCellWord(bus, cell).and_then(levelDb);
}

}  // namespace

// uses-cert: stamp GOLD BBA2-F92A-E66B-F346
std::expected<ChannelLevels, DspError> readMasterVolume(IAdauBus& bus)
{
    return readLevel(bus, kMasterVolCells.left).and_then([&bus](double left) {
        return readLevel(bus, kMasterVolCells.right)
            .transform([left](double right) {
                return ChannelLevels{left, right};
            });
    });
}

}  // namespace dsp
