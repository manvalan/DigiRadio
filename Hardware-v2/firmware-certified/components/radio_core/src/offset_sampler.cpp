// uses-cert: stamp-file GOLD 7C09-407F-BCA1-713F
/// @file
/// The readings of a station.

#include "radio/offset_sampler.hpp"

namespace radio {

// uses-cert: stamp GOLD 2FE4-95C0-3470-4D0E
OffsetSampler::OffsetSampler(RadioDesk& desk, IDelay& delay) noexcept
    : turns_(desk, delay)
{
}

// uses-cert: stamp GOLD AC53-E994-D523-DCC6
OffsetResult OffsetSampler::sample(const FmFrequency& station)
{
    turns_.begin(station);
    StationTurn done = turns_.turn();
    while (!done) {
        done = turns_.turn();
    }
    return *done;
}

}  // namespace radio
