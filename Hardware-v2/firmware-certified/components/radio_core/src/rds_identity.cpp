// uses-cert: stamp-file GOLD 9117-F5F1-6E48-4CCE
/// @file
/// PI and PTY.

#include "radio/rds_identity.hpp"

#include "radio/rds_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 6711-EA73-9E3A-0B5B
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

// uses-cert: stamp GOLD E2B9-589B-36A4-E0BD
std::optional<RdsProgramId> RdsIdentity::programId() const noexcept
{
    return pi_.confirmed();
}

// uses-cert: stamp GOLD E4AA-B8A9-EA17-EFE4
std::optional<ProgrammeType> RdsIdentity::programmeType() const noexcept
{
    return pty_.confirmed();
}

// uses-cert: stamp GOLD 9F90-B5BF-474C-E5B0
void RdsIdentity::reset() noexcept
{
    pi_.reset();
    pty_.reset();
}

}  // namespace radio
