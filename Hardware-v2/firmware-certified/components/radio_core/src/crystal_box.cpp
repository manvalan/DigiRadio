// uses-cert: stamp-file GOLD 6D3B-EE59-67C6-3F26
/// @file
/// The findings of the crystal job.

#include "radio/crystal_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 65ED-2A1F-EAA9-99D8
void CrystalBox::begin(const PowerUpParams& base)
{
    const std::lock_guard lock(mutex_);
    findings_ = CrystalFindings{.base = base};
}

// uses-cert: stamp GOLD C1DD-6059-7735-C97B
void CrystalBox::add(const TrimPoint& point)
{
    const std::lock_guard lock(mutex_);
    // The box holds every trial of a search.
    static_cast<void>(findings_.trims.append(point));
}

// uses-cert: stamp GOLD 184A-374B-D4D0-CE98
void CrystalBox::propose(const CrystalProposal& proposal)
{
    const std::lock_guard lock(mutex_);
    findings_.proposal = proposal;
}

// uses-cert: stamp GOLD D495-5646-CF5F-2099
void CrystalBox::fail(XtalError error)
{
    const std::lock_guard lock(mutex_);
    findings_.error = error;
}

// uses-cert: stamp GOLD 369D-8A71-92DC-F4D8
CrystalFindings CrystalBox::findings() const
{
    const std::lock_guard lock(mutex_);
    return findings_;
}

}  // namespace radio
