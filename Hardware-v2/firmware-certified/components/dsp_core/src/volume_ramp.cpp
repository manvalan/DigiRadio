// uses-cert: stamp-file GOLD B71C-15AC-9133-B664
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
// uses-cert: stamp GOLD 489D-DF25-FD30-9CA0
std::expected<std::int32_t, DspError> volumeWord(double db)
{
    if (db < kMinVolumeDb) {
        return kMuteClosed;
    }
    return gainDbToFixed824(db);
}

}  // namespace

// uses-cert: stamp GOLD 8639-5DF6-90B1-CD7F
std::expected<void, DspError> VolumeRamp::rampTo(double targetDb)
{
    if (std::isnan(targetDb) || targetDb > kMaxVolumeDb) {
        return std::unexpected(DspError::BadArgument);
    }
    const double target = std::max(targetDb, kSilenceVolumeDb);
    auto done = realign();
    while (done && currentDb_ != target) {
        done = writeStep(std::clamp(
            target, currentDb_ - kVolumeStepDb, currentDb_ + kVolumeStepDb));
        if (done && currentDb_ != target) {
            delay_.waitMs(kVolumeStepWaitMs);
        }
    }
    return done;
}

// A step cut short by a bus error may have reached one channel only. Both are
// brought to the lower of the two levels, so that none gets louder.
// uses-cert: stamp GOLD E9A7-FED5-4314-0D2E
std::expected<void, DspError> VolumeRamp::realign()
{
    if (attemptedDb_ == currentDb_) {
        return {};
    }
    return writeStep(std::min(currentDb_, attemptedDb_))
        .transform([this] { delay_.waitMs(kVolumeStepWaitMs); });
}

// uses-cert: stamp GOLD 1B31-03E5-B980-3FAB
std::expected<void, DspError> VolumeRamp::writeStep(double db)
{
    if (attemptedDb_ == currentDb_) {
        attemptedDb_ = db;
    }
    const auto loadAll = [this](std::int32_t word) {
        return writer_.writeStereo(kMasterVolCells, word).and_then(
            [this, word] {
                return writer_.writeWord(kCellLoudnessLevel, word);
            });
    };
    return volumeWord(db).and_then(loadAll).transform([this, db] {
        currentDb_ = db;
        attemptedDb_ = db;
    });
}

}  // namespace dsp
