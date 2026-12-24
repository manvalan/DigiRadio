// uses-cert: stamp-file GOLD 0B16-9385-B61C-58E4
/// @file
/// Volume that moves in small steps on the ADAU1452.

#include "dsp/volume_ramp.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "dsp/fixed_point.hpp"

namespace dsp {

namespace {

/// Linear 8.24 word of a volume; silence below the audible range.
// uses-cert: stamp GOLD 6C46-CBCE-4A75-58BA
std::expected<std::int32_t, DspError> volumeWord(double db)
{
    if (db < kMinVolumeDb) {
        return kMuteClosed;
    }
    return gainDbToFixed824(db);
}

}  // namespace

// uses-cert: stamp GOLD 5B7D-7853-A704-1886
std::expected<void, DspError> VolumeRamp::setLoudness(
    LoudnessMode mode, const ChannelLevels& held)
{
    loudness_ = mode;
    if (mode == LoudnessMode::Off) {
        return writer_.writeWord(kCellLoudnessLevel, kLoudnessFlat);
    }
    return volumeWord(std::min(held.leftDb, held.rightDb))
        .and_then([this](std::int32_t word) {
            return writer_.writeWord(kCellLoudnessLevel, word);
        });
}

// uses-cert: stamp GOLD 34F7-22A8-F5E6-ADB0
std::expected<void, DspError> VolumeRamp::rampTo(
    const ChannelLevels& from, double targetDb)
{
    if (std::isnan(targetDb) || targetDb > kMaxVolumeDb) {
        return std::unexpected(DspError::BadArgument);
    }
    const double target = std::max(targetDb, kSilenceVolumeDb);
    currentDb_ = std::min(from.leftDb, from.rightDb);
    auto done = balance(from);
    while (done && currentDb_ != target) {
        done = writeStep(std::clamp(
            target, currentDb_ - kVolumeStepDb, currentDb_ + kVolumeStepDb));
        if (done && currentDb_ != target) {
            delay_.waitMs(kVolumeStepWaitMs);
        }
    }
    return done;
}

// Uneven channels (a step cut short by a bus error) are both brought to the
// lower of the two levels, so that none gets louder.
// uses-cert: stamp GOLD 24EB-67B0-F7F3-A569
std::expected<void, DspError> VolumeRamp::balance(const ChannelLevels& from)
{
    if (from.leftDb == from.rightDb) {
        return {};
    }
    return writeStep(currentDb_)
        .transform([this] { delay_.waitMs(kVolumeStepWaitMs); });
}

// uses-cert: stamp GOLD 09BC-9DAE-753E-5CC9
std::expected<void, DspError> VolumeRamp::writeStep(double db)
{
    // With the loudness off the level cell keeps the word of the program.
    const auto loadAll = [this](std::int32_t word) {
        return writer_.writeStereo(kMasterVolCells, word).and_then(
            [this, word]() -> std::expected<void, DspError> {
                if (loudness_ == LoudnessMode::Off) {
                    return {};
                }
                return writer_.writeWord(kCellLoudnessLevel, word);
            });
    };
    return volumeWord(db).and_then(loadAll).transform(
        [this, db] { currentDb_ = db; });
}

}  // namespace dsp
