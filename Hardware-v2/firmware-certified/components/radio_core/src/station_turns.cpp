// uses-cert: stamp-file GOLD B9C0-54F2-84E3-40EF
/// @file
/// The readings of a station in turns.

#include "radio/station_turns.hpp"

#include <span>

namespace radio {

// uses-cert: stamp GOLD 7EB3-785E-2862-AEE7
StationTurns::StationTurns(RadioDesk& desk, IDelay& delay) noexcept
    : desk_(desk), delay_(delay)
{
}

// uses-cert: stamp GOLD 29C2-4626-5A8C-0759
void StationTurns::begin(const FmFrequency& station) noexcept
{
    station_ = station;
    cursor_ = {};
}

// uses-cert: stamp GOLD 539B-4EB2-3F52-F199
StationTurn StationTurns::turn()
{
    if (!cursor_.tuned) {
        return tune();
    }
    if (cursor_.slices < kSettleSlices) {
        delay_.wait(kSettleSlice);
        ++cursor_.slices;
        return std::nullopt;
    }
    return read();
}

// uses-cert: stamp GOLD 7635-8EAD-A1B1-4528
StationTurn StationTurns::tune()
{
    // begin() gave the station before the first turn.
    if (!desk_.tune(*station_)) {
        return std::unexpected(desk_.listening().band == Band::Fm
                                   ? XtalError::TuneFailed
                                   : XtalError::BootFailed);
    }
    cursor_.tuned = true;
    return std::nullopt;
}

// uses-cert: stamp GOLD 962D-59B4-D2AE-0FC4
StationTurn StationTurns::read()
{
    if (const auto reading = desk_.measure()) {
        readings_[cursor_.taken++] = *reading;
    }
    delay_.wait(kSamplePeriod);
    if (++cursor_.tried < kOffsetSamples) {
        return std::nullopt;
    }
    return estimateOffset(std::span(readings_).first(cursor_.taken));
}

}  // namespace radio
