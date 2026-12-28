// uses-cert: stamp-file GOLD B53A-901E-0710-6321
/// @file
/// The findings of the crystal job.

#include "radio/crystal_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 4113-968B-85A2-7624
void CrystalBox::begin(const PowerUpParams& base)
{
    const std::lock_guard lock(mutex_);
    findings_ = CrystalFindings{.base = base};
}

// uses-cert: stamp GOLD 46E6-E823-7239-42D4
void CrystalBox::propose(const CrystalProposal& proposal)
{
    const std::lock_guard lock(mutex_);
    findings_.proposal = proposal;
}

// uses-cert: stamp GOLD 6B55-6918-6728-6513
void CrystalBox::fail(XtalError error)
{
    const std::lock_guard lock(mutex_);
    findings_.error = error;
}

// uses-cert: stamp GOLD 4A68-C415-4817-D439
CrystalFindings CrystalBox::findings() const
{
    const std::lock_guard lock(mutex_);
    return findings_;
}

}  // namespace radio
