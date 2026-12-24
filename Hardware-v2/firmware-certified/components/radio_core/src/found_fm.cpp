// uses-cert: stamp-file GOLD F9C1-4983-D778-131D
/// @file
/// Stations from measures.

#include "radio/found_fm.hpp"

#include <algorithm>

#include "radio/fm_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD E216-43F7-88D9-0165
std::optional<FoundFm> foundOf(const FmSignal& signal) noexcept
{
    const auto channel = FmFrequency::make(signal.frequency);
    if (!channel) {
        return std::nullopt;
    }
    return FoundFm{.frequency = *channel,
                   .rssi = signal.rssi,
                   .snr = signal.snr};
}

// uses-cert: stamp GOLD 646E-C1C5-FB28-A12E
core::Ratio<core::percent> bandShare(core::Frequency<core::kHz> at,
                                     std::int32_t share) noexcept
{
    const std::int32_t width = kFmBandTopKhz - kFmBandBottomKhz;
    const std::int32_t above = std::clamp<std::int32_t>(
        at.value() - kFmBandBottomKhz, std::int32_t{0}, width);
    return core::Ratio<core::percent>{above / (width / share)};
}

}  // namespace radio
