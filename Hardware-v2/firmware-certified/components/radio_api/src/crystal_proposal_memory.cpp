// uses-cert: stamp-file GOLD 0B82-F328-B14B-9369
/// @file
/// The kept proposal.

#include "radio_api/crystal_proposal_memory.hpp"

namespace radio_api {

// uses-cert: stamp GOLD 0AC4-8541-4EF8-326E
void CrystalProposalMemory::keep(const radio::PowerUpParams& proposed,
                                 core::PowerEpoch measured)
{
    const std::lock_guard lock(mutex_);
    kept_ = Proposal{proposed, measured};
}

// uses-cert: stamp GOLD 4C35-E6B8-4C78-9559
void CrystalProposalMemory::forget()
{
    const std::lock_guard lock(mutex_);
    kept_.reset();
}

// uses-cert: stamp GOLD EEC8-798E-FBEB-CD01
bool CrystalProposalMemory::confirms(
    const radio::command::ApplyCrystal& asked, core::PowerEpoch now) const
{
    const std::lock_guard lock(mutex_);
    return kept_ && kept_->measured == now &&
           asksExactly(asked, kept_->values);
}

// uses-cert: stamp GOLD 412B-7967-F215-1379
bool asksExactly(const radio::command::ApplyCrystal& asked,
                 const radio::PowerUpParams& values) noexcept
{
    return asked.bias == values.bias && asked.crystal == values.crystal &&
           asked.trim == values.trim;
}

}  // namespace radio_api
