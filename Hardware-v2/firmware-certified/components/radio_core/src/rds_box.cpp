// uses-cert: stamp-file GOLD 3E7C-6925-7951-2B43
/// @file
/// The published RDS.

#include "radio/rds_box.hpp"

#include "radio/rds_constants.hpp"
#include "radio/rds_session.hpp"

namespace radio {

static_assert(sizeof(RdsSession) + sizeof(RdsBox) <= kRdsMemoryBytes,
              "the RDS element holds at most this much static memory");

// uses-cert: stamp GOLD FBEB-2886-43F8-6DE3
void RdsBox::publish(const RdsSnapshot& snapshot)
{
    const std::scoped_lock lock(mutex_);
    published_ = snapshot;
}

// uses-cert: stamp GOLD FA71-7E5D-1191-2C7B
RdsSnapshot RdsBox::snapshot() const
{
    const std::scoped_lock lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD 524A-9BAC-69CC-A5E3
std::optional<FmTimeReading> RdsBox::latestTime() const
{
    const std::scoped_lock lock(mutex_);
    return published_.clock.trusted;
}

}  // namespace radio
