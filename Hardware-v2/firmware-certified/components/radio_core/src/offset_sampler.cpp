// uses-cert: stamp-file GOLD 8BDB-31EF-1338-8735
/// @file
/// The readings of a station.

#include "radio/offset_sampler.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/crystal_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 1B83-662D-8373-46E3
OffsetSampler::OffsetSampler(RadioDesk& desk, IDelay& delay) noexcept
    : desk_(desk), delay_(delay)
{
}

// uses-cert: stamp GOLD BB31-9194-59B4-5EC4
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
