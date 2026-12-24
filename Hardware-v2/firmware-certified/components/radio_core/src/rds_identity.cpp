// uses-cert: stamp-file GOLD 9F16-ACDC-66EB-00CE
/// @file
/// PI and PTY.

#include "radio/rds_identity.hpp"

#include "radio/rds_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 437F-2F01-D10F-4980
void RdsIdentity::apply(const RdsGroup& group) noexcept
{
    const auto id =
        RdsProgramId::make(group.word(RdsBlockId::A).value);
    if (id && group.quality(RdsBlockId::A) != BlockQuality::Rejected) {
        pi_.offer(*id);
    }
    if (group.quality(RdsBlockId::B) == BlockQuality::Rejected) {
        return;
    }
    const unsigned code =
        (group.word(RdsBlockId::B).value >> kRdsPtyShift) & kRdsPtyMask;
    pty_.offer(*ProgrammeType::make(static_cast<std::uint8_t>(code)));
}

// uses-cert: stamp GOLD 47BF-01E3-E5B1-A107
std::optional<RdsProgramId> RdsIdentity::programId() const noexcept
{
    return pi_.confirmed();
}

// uses-cert: stamp GOLD 6D26-04CF-A6CA-2B72
std::optional<ProgrammeType> RdsIdentity::programmeType() const noexcept
{
    return pty_.confirmed();
}

// uses-cert: stamp GOLD A28A-008A-20CD-CDEB
void RdsIdentity::reset() noexcept
{
    pi_.reset();
    pty_.reset();
}

}  // namespace radio
