// uses-cert: stamp-file GOLD EEA6-F80F-1304-F6BE
/// @file
/// Reading of DAB_DIGRAD_STATUS.

#include "radio/dab_signal.hpp"

#include "radio/dab_constants.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

using Payload = std::span<const std::uint8_t>;

// uses-cert: stamp GOLD F273-1CF6-493B-CB41
DabLevels levelsOf(Payload payload) noexcept
{
    return {{static_cast<std::int8_t>(payload[kDigradRssiAt])},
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

// uses-cert: stamp GOLD 3D21-DE54-8E5B-4AB6
DabLock lockOf(Payload payload) noexcept
{
    const bool acquired =
        (payload[kDigradFlagsAt] & kDigradAcquiredBit) != 0;
    const bool received = payload[kDigradFicQualityAt] > 0;
    return {acquired ? Acquisition::Acquired : Acquisition::Searching,
            received ? SignalValidity::Valid : SignalValidity::Invalid,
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
