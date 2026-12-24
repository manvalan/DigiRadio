// uses-cert: stamp-file GOLD F883-CE8F-5B91-090D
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

// uses-cert: stamp GOLD 9B71-C3CA-0B7C-306A
bool CrystalProposalMemory::confirms(
    const radio::command::ApplyCrystal& asked, core::PowerEpoch now) const
{
    const std::lock_guard lock(mutex_);
    return kept_ && kept_->measured == now &&
           asked.bias == kept_->values.bias &&
           asked.crystal == kept_->values.crystal &&
           asked.trim == kept_->values.trim;
}

}  // namespace radio_api
