// uses-cert: stamp-file GOLD 3C23-FDD1-643B-8806
/// @file
/// Reading of DAB_DIGRAD_STATUS.

#include "radio/dab_signal.hpp"

#include "radio/dab_constants.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

using Payload = std::span<const std::uint8_t>;

// uses-cert: stamp GOLD A03E-F5BF-543A-71B6
DabLevels levelsOf(Payload payload) noexcept
{
    return {static_cast<std::int8_t>(payload[kDigradRssiAt]),
            static_cast<std::int8_t>(payload[kDigradSnrAt]),
            payload[kDigradCnrAt]};
}

// uses-cert: stamp GOLD BF1F-E521-0A8D-49DD
DabFic ficOf(Payload payload) noexcept
{
    return {payload[kDigradFicQualityAt],
            readLe16(payload, kDigradFibErrorsAt),
            (payload[kDigradFlagsAt] & kDigradFicErrorBit) != 0};
}

// uses-cert: stamp GOLD 319A-5FB6-10A0-1240
DabLock lockOf(Payload payload) noexcept
{
    return {(payload[kDigradFlagsAt] & kDigradAcquiredBit) != 0,
            payload[kDigradFicQualityAt] > 0, payload[kDigradTuneIndexAt]};
}

}  // namespace

// uses-cert: stamp GOLD B01F-B7BC-57E7-E797
RadioResult<DabSignal> parseDigradStatus(const SiReply& reply) noexcept
{
    const Payload payload = reply.payload();
    if (payload.size() < kDigradPayloadBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return DabSignal{levelsOf(payload), ficOf(payload), lockOf(payload)};
}

}  // namespace radio
