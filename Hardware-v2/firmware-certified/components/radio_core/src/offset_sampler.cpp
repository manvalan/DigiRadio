// uses-cert: stamp-file GOLD BC52-442F-270D-D903
/// @file
/// The readings of a station.

#include "radio/offset_sampler.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/crystal_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD A0CB-7825-CA12-D9DF
OffsetSampler::OffsetSampler(RadioDesk& desk, IDelay& delay) noexcept
    : desk_(desk), delay_(delay)
{
}

// uses-cert: stamp GOLD 7AA9-8EFE-E179-A09E
OffsetResult OffsetSampler::sample(const FmFrequency& station)
{
    if (!desk_.tune(station)) {
        return std::unexpected(desk_.listening().band == Band::Fm
                                   ? XtalError::TuneFailed
                                   : XtalError::BootFailed);
    }
    delay_.wait(kSettleTime);
    std::array<FmSignal, kOffsetSamples> readings{};
    std::size_t taken = 0;
    for (std::size_t tried = 0; tried < kOffsetSamples; ++tried) {
        if (const auto reading = desk_.measure()) {
            readings[taken++] = *reading;
        }
        delay_.wait(kSamplePeriod);
    }
    return estimateOffset(std::span(readings).first(taken));
}

}  // namespace radio
