// uses-cert: stamp-file GOLD D6F4-FB5F-7F00-89E0
/// @file
/// FM_RDS_STATUS.

#include "radio/fm_rds_command.hpp"

#include <span>

#include "command_bytes.hpp"

namespace radio {

namespace {

/// The fields of a payload that is long enough.
// uses-cert: stamp GOLD 6B0F-D6DE-CBB1-2DE1
FmRdsReply readRds(std::span<const std::uint8_t> payload) noexcept
{
    const std::uint8_t flags = payload[kFmRdsFlagsAt];
    FmRdsReply read{
        .sync = (flags & kFmRdsSyncBit) != 0 ? RdsSync::Locked
                                             : RdsSync::Lost,
        .loss = (flags & kFmRdsLostBit) != 0 ? RdsLoss::Lost : RdsLoss::None,
        .used = payload[kFmRdsUsedAt]};
    if (read.used != 0) {
        read.group.emplace(std::as_bytes(
            payload.subspan(kFmRdsGroupAt).first<kRdsGroupBytes>()));
    }
    return read;
}

}  // namespace

// uses-cert: stamp GOLD 7C68-0910-1A1A-3BC6
SiCommand fmRdsStatus(RdsIrq irq) noexcept
{
    const std::uint8_t arg1 =
        irq == RdsIrq::Acknowledge ? kFmRdsIntAckBit : std::uint8_t{0};
    return withArg1(kOpFmRdsStatus, arg1);
}

// uses-cert: stamp GOLD 3F8B-F4A5-9337-DB10
RadioResult<FmRdsReply> parseFmRds(const SiReply& reply) noexcept
{
    const auto accepted = reply.accepted();
    if (!accepted) {
        return std::unexpected(accepted.error());
    }
    const std::span<const std::uint8_t> payload = reply.payload();
    if (payload.size() < kFmRdsPayload ||
        payload[kFmRdsUsedAt] > kRdsDrainLimit) {
        return std::unexpected(RadioError::BadReply);
    }
    return readRds(payload);
}

}  // namespace radio
