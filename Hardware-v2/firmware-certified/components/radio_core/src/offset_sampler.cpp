// uses-cert: stamp-file GOLD CF4F-DC31-A10C-3CCE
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

// uses-cert: stamp GOLD 8A09-19A1-C226-881E
OffsetResult OffsetSampler::sample(const FmFrequency& station)
{
    if (!desk_.tune(station)) {
        return std::unexpected(desk_.listening().band == RadioBand::Fm
                                   ? XtalError::TuneFailed
                                   : XtalError::BootFailed);
    }
    delay_.waitMs(static_cast<std::uint32_t>(kSettleTime.value()));
    std::array<FmSignal, kOffsetSamples> readings{};
    std::size_t taken = 0;
    for (std::size_t tried = 0; tried < kOffsetSamples; ++tried) {
        if (const auto reading = desk_.measure()) {
            readings[taken++] = *reading;
        }
        delay_.waitMs(static_cast<std::uint32_t>(kSamplePeriod.value()));
    }
    return estimateOffset(std::span(readings).first(taken));
}

}  // namespace radio
