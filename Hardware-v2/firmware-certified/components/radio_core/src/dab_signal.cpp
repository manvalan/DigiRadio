// uses-cert: stamp-file GOLD 776D-6CBF-9AC6-7AC0
/// @file
/// Reading of DAB_DIGRAD_STATUS.

#include "radio/dab_signal.hpp"

#include "radio/dab_constants.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

using Payload = std::span<const std::uint8_t>;

// uses-cert: stamp GOLD 25D6-2497-6AE7-BF1C
DabLevels levelsOf(Payload payload) noexcept
{
    return {{static_cast<std::int8_t>(payload[kDigradRssiAt])},
            core::Level<core::dB>{
                static_cast<std::int8_t>(payload[kDigradSnrAt])},
            core::Level<core::dB>{payload[kDigradCnrAt]}};
}

// uses-cert: stamp GOLD C33F-F66C-B8F5-24FD
DabFic ficOf(Payload payload) noexcept
{
    return {core::Ratio<core::percent>{payload[kDigradFicQualityAt]},
            readLe16(payload, kDigradFibErrorsAt),
            (payload[kDigradFlagsAt] & kDigradFicErrorBit) != 0};
}

// uses-cert: stamp GOLD C27E-2D5B-1281-1C12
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

// uses-cert: stamp GOLD E558-75CF-3333-1BBB
RadioResult<DabSignal> parseDigradStatus(const SiReply& reply) noexcept
{
    const Payload payload = reply.payload();
    if (payload.size() < kDigradPayloadBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return DabSignal{levelsOf(payload), ficOf(payload), lockOf(payload)};
}

}  // namespace radio
