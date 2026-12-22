// uses-cert: stamp-file GOLD EAEE-EB18-A7F2-75E6
/// @file
/// The RDS FIFO.

#include "radio/rds_reader.hpp"

#include <array>

namespace radio {

namespace {

/// Counts what a reply says and gives its group to the decoder.
// uses-cert: stamp GOLD B1C5-ADBD-E7A9-E35E
void take(const FmRdsReply& reply, RdsDecoder& decoder,
          core::Instant<core::ms> at, RdsDrain& drain) noexcept
{
    drain.sync = reply.sync;
    drain.losses += reply.loss == RdsLoss::Lost ? 1 : 0;
    if (!reply.group) {
        return;
    }
    ++drain.read;
    drain.rejected +=
        reply.group->quality(RdsBlockId::B) == BlockQuality::Rejected ? 1 : 0;
    decoder.apply(*reply.group, at);
}

}  // namespace

// uses-cert: stamp GOLD 2977-3AC6-5722-25BD
RdsReader::RdsReader(const TunerLink& link) noexcept : link_(link) {}

// uses-cert: stamp GOLD F4C3-CB50-5BE5-C795
RadioResult<RdsDrain> RdsReader::drain(RdsDecoder& decoder,
                                       core::Instant<core::ms> at)
{
    if (const auto ready = link_.requireBand(); !ready) {
        return std::unexpected(ready.error());
    }
    RdsDrain drain{};
    for (std::size_t turn = 0; turn < kRdsDrainLimit; ++turn) {
        const auto reply = readOne();
        if (!reply) {
            return std::unexpected(reply.error());
        }
        take(*reply, decoder, at, drain);
        // One left was the one just removed.
        if (reply->used <= 1) {
            break;
        }
    }
    return drain;
}

// uses-cert: stamp GOLD E285-F564-3209-BE3D
RadioResult<FmRdsReply> RdsReader::readOne()
{
    std::array<std::uint8_t, kFmRdsReplyBytes> buffer{};
    return link_.query(fmRdsStatus(RdsIrq::Acknowledge), buffer)
        .and_then(parseFmRds);
}

}  // namespace radio
