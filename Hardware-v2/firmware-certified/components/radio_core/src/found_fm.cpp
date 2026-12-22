// uses-cert: stamp-file GOLD DDE0-6681-8817-01F0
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

// uses-cert: stamp GOLD C953-B71B-8C41-4651
core::Ratio<core::percent> bandShare(core::Frequency<core::kHz> at,
                                     std::int32_t share) noexcept
{
    const std::int32_t width = kFmBandTopKhz - kFmBandBottomKhz;
    const std::int32_t above =
        std::clamp(at.value() - kFmBandBottomKhz, 0, width);
    return core::Ratio<core::percent>{above / (width / share)};
}

}  // namespace radio
