// uses-cert: stamp-file GOLD 3838-9232-A08F-00D1
/// @file
/// Stations from measures.

#include "radio/found_fm.hpp"

#include <algorithm>

#include "radio/fm_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 0123-E092-5B1A-DD1B
std::optional<FoundFm> foundOf(const FmSignal& signal) noexcept
{
    const auto channel = FmFrequency::make(signal.frequency);
    if (!channel) {
        return std::nullopt;
    }
    return FoundFm{.frequency = *channel,
                   .rssi = SignalStrength{signal.rssiDbuv},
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
