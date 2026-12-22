// uses-cert: stamp-file GOLD 65F5-098C-0186-3C09
/// @file
/// The RDS decoder.

#include "radio/rds_decoder.hpp"

namespace radio {

// uses-cert: stamp GOLD 6FC7-CF60-C23C-A2A1
void RdsDecoder::apply(const RdsGroup& group,
                       core::Instant<core::ms> at) noexcept
{
    if (group.quality(RdsBlockId::B) == BlockQuality::Rejected) {
        return;
    }
    identity_.apply(group);
    applyTexts(group);
    ct_.apply(group, at);
}

// uses-cert: stamp GOLD ED95-6C60-3FB7-E245
void RdsDecoder::applyTexts(const RdsGroup& group) noexcept
{
    if (rt_.apply(group) == RtChange::Restarted) {
        plus_.invalidate();
    }
    ps_.apply(group);
    plus_.apply(group);
    af_.apply(group);
}

// uses-cert: stamp GOLD 163A-3436-48CD-8729
RdsSnapshot RdsDecoder::snapshot() const noexcept
{
    return {.station = {identity_.programId(), identity_.programmeType()},
            .name = ps_.name(),
            .text = rt_.text(),
            .item = plus_.item(rt_.raw()),
            .alternates = af_.list(),
            .clock = {ct_.latest(), ct_.trusted()}};
}

// uses-cert: stamp GOLD E99E-3F79-B380-79B4
void RdsDecoder::reset() noexcept
{
    identity_.reset();
    ps_.reset();
    rt_.reset();
    plus_.reset();
    af_.reset();
    ct_.reset();
}

}  // namespace radio
