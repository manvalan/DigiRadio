// uses-cert: stamp-file GOLD 6C84-47F9-B08E-F5B7
/// @file
/// Stations from measures.

#include "radio/found_fm.hpp"

#include <algorithm>

#include "radio/fm_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD C9A7-E739-6DD8-562F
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

// uses-cert: stamp GOLD 0A3D-2FAA-11C4-CAD9
core::Ratio<core::percent> bandShare(core::Frequency<core::kHz> at,
                                     std::int32_t share) noexcept
{
    const std::int32_t width = kFmBandTopKhz - kFmBandBottomKhz;
    const std::int32_t above = std::clamp<std::int32_t>(
        at.value() - kFmBandBottomKhz, std::int32_t{0}, width);
    return core::Ratio<core::percent>{above / (width / share)};
}

}  // namespace radio
