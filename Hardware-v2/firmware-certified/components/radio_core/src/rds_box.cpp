// uses-cert: stamp-file GOLD 04F6-F211-2DB3-2D78
/// @file
/// The published RDS.

#include "radio/rds_box.hpp"

#include "radio/rds_constants.hpp"
#include "radio/rds_session.hpp"

namespace radio {

static_assert(sizeof(RdsSession) + sizeof(RdsBox) <= kRdsMemoryBytes,
              "the RDS element holds at most this much static memory");

// uses-cert: stamp GOLD ACA4-8A8F-8D2E-20C2
void RdsBox::publish(const RdsSnapshot& snapshot, const RdsStats& counted)
{
    const std::scoped_lock lock(mutex_);
    published_ = snapshot;
    counted_ = counted;
}

// uses-cert: stamp GOLD 5A75-7002-DFA1-2FE0
RdsSnapshot RdsBox::snapshot() const
{
    const std::scoped_lock lock(mutex_);
    return published_;
}

// uses-cert: stamp GOLD 0610-1952-1119-CB95
RdsStats RdsBox::reception() const
{
    const std::scoped_lock lock(mutex_);
    return counted_;
}

// uses-cert: stamp GOLD 8887-35FA-893B-43FB
std::optional<FmTimeReading> RdsBox::latestTime() const
{
    const std::scoped_lock lock(mutex_);
    return published_.clock.trusted;
}

}  // namespace radio
