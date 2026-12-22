// uses-cert: stamp-file GOLD 231D-AA59-B561-CF67
/// @file
/// The published RDS.

#include "radio/rds_box.hpp"

#include "radio/rds_constants.hpp"
#include "radio/rds_session.hpp"

namespace radio {

static_assert(sizeof(RdsSession) + sizeof(RdsBox) <= kRdsMemoryBytes,
              "the RDS element holds at most this much static memory");

// uses-cert: stamp GOLD 082B-1C55-4AED-2F81
void RdsBox::publish(const RdsSnapshot& snapshot, const RdsStats& counted)
{
    const std::scoped_lock lock(mutex_);
    published_ = snapshot;
    counted_ = counted;
}

// uses-cert: stamp GOLD B21D-C04B-68D3-448B
RdsSnapshot RdsBox::snapshot() const
{
    const std::scoped_lock lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD 7CBC-C863-A0E1-AD6E
RdsStats RdsBox::reception() const
{
    const std::scoped_lock lock(mutex_);
    return counted_;
}

// uses-cert: stamp GOLD 5275-BF5A-8463-51EE
std::optional<FmTimeReading> RdsBox::latestTime() const
{
    const std::scoped_lock lock(mutex_);
    return published_.clock.trusted;
}

}  // namespace radio
