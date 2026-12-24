// uses-cert: stamp-file GOLD DBB5-FF2A-66C3-ED1E
/// @file
/// The RDS decoder.

#include "radio/rds_decoder.hpp"

namespace radio {

// uses-cert: stamp GOLD F60C-91C2-2334-8F1C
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

// uses-cert: stamp GOLD 3D6C-5CEE-5272-0533
void RdsDecoder::applyTexts(const RdsGroup& group) noexcept
{
    if (rt_.apply(group) == RtChange::Restarted) {
        plus_.invalidate();
    }
    ps_.apply(group);
    plus_.apply(group);
    af_.apply(group);
}

// uses-cert: stamp GOLD 794A-2C27-AC33-70F9
RdsSnapshot RdsDecoder::snapshot() const noexcept
{
    return {.station = {identity_.programId(), identity_.programmeType()},
            .name = ps_.name(),
            .text = rt_.text(),
            .item = plus_.item(rt_.raw()),
            .alternates = af_.list(),
            .clock = {ct_.latest(), ct_.trusted()}};
}

// uses-cert: stamp GOLD 5569-A6BB-F213-A48C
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
