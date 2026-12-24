// uses-cert: stamp-file GOLD 938E-D153-7642-3DCD
/// @file
/// The RDS FIFO.

#include "radio/rds_reader.hpp"

#include <array>

namespace radio {

namespace {

/// Counts what a reply says and gives its group to the decoder.
// uses-cert: stamp GOLD 7FA6-8F01-8EE3-F72E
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

// uses-cert: stamp GOLD 92C7-DB54-8EF6-1899
RdsReader::RdsReader(const TunerLink& link) noexcept : link_(link) {}

// uses-cert: stamp GOLD CA5D-03BB-2249-9968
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

// uses-cert: stamp GOLD 82F4-B47D-498D-BD2A
RadioResult<FmRdsReply> RdsReader::readOne()
{
    std::array<std::uint8_t, kFmRdsReplyBytes> buffer{};
    return link_.query(fmRdsStatus(RdsIrq::Acknowledge), buffer)
        .and_then(parseFmRds);
}

}  // namespace radio
