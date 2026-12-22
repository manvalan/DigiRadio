// uses-cert: stamp-file GOLD 6546-9141-30F1-8D6D
/// @file
/// Reading of DAB_DIGRAD_STATUS.

#include "radio/dab_signal.hpp"

#include "radio/dab_constants.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

using Payload = std::span<const std::uint8_t>;

// uses-cert: stamp GOLD 556A-2541-6906-2FDB
DabLevels levelsOf(Payload payload) noexcept
{
    return {static_cast<std::int8_t>(payload[kDigradRssiAt]),
            core::Level<core::dB>{
                static_cast<std::int8_t>(payload[kDigradSnrAt])},
            core::Level<core::dB>{payload[kDigradCnrAt]}};
}

// uses-cert: stamp GOLD 8558-D8CB-C6EB-256C
DabFic ficOf(Payload payload) noexcept
{
    return {core::Ratio<core::percent>{payload[kDigradFicQualityAt]},
            readLe16(payload, kDigradFibErrorsAt),
            (payload[kDigradFlagsAt] & kDigradFicErrorBit) != 0};
}

// uses-cert: stamp GOLD 9F77-0EEE-E241-4D2C
DabLock lockOf(Payload payload) noexcept
{
    return {(payload[kDigradFlagsAt] & kDigradAcquiredBit) != 0,
            payload[kDigradFicQualityAt] > 0,
            DabChannelIndex{payload[kDigradTuneIndexAt]}};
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
