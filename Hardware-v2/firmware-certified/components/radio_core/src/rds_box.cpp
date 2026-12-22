// uses-cert: stamp-file GOLD AE6B-4F38-9ABE-2D77
/// @file
/// The published RDS.

#include "radio/rds_box.hpp"

#include "radio/rds_constants.hpp"
#include "radio/rds_session.hpp"

namespace radio {

static_assert(sizeof(RdsSession) + sizeof(RdsBox) <= kRdsMemoryBytes,
              "the RDS element holds at most this much static memory");

// uses-cert: stamp GOLD C735-1537-D9D2-28E9
void RdsBox::publish(const RdsSnapshot& snapshot)
{
    const std::scoped_lock lock(mutex_);
    published_ = snapshot;
}

// uses-cert: stamp GOLD 50E2-2F9A-49B8-C1DF
RdsSnapshot RdsBox::snapshot() const
{
    const std::scoped_lock lock(mutex_);
    return published_;
}

}  // namespace radio
