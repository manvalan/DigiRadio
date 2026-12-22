// uses-cert: stamp-file GOLD 901E-A3BA-6679-6944
/// @file
/// The kept proposal.

#include "radio_api/crystal_proposal_memory.hpp"

namespace radio_api {

// uses-cert: stamp GOLD 90BC-4B4D-15A8-FD7E
void CrystalProposalMemory::keep(const radio::PowerUpParams& proposed,
                                 core::PowerEpoch measured)
{
    const std::lock_guard lock(mutex_);
    kept_ = Proposal{proposed, measured};
}

// uses-cert: stamp GOLD C2DA-B18F-F3B0-F72B
void CrystalProposalMemory::forget()
{
    const std::lock_guard lock(mutex_);
    kept_.reset();
}

// uses-cert: stamp GOLD 5768-2562-0630-AA35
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
