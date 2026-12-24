// uses-cert: stamp-file GOLD 5FD2-2022-D600-A787
/// @file
/// Plausibility, rank of the source and expiry of the sample in use.

#include "svc/sync_policy.hpp"

#include "svc/clock_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD A66E-D2A5-7264-9750
std::expected<void, SyncRefusal> SyncPolicy::verdict(
    const std::optional<TimeSample>& current, const TimeSample& incoming)
{
    if (implausible(incoming)) {
        return std::unexpected(SyncRefusal::Implausible);
    }
    if (!current) {
        return {};
    }
    if (outdated(*current, incoming)) {
        return std::unexpected(SyncRefusal::Outdated);
    }
    if (incoming.source <= current->source ||
        expired(*current, incoming)) {
        return {};
    }
    return std::unexpected(SyncRefusal::BetterSourceActive);
}

// uses-cert: stamp GOLD 8D98-0215-B53B-5F94
bool SyncPolicy::implausible(const TimeSample& sample)
{
    return sample.utc < kMinPlausibleUtc || kMaxPlausibleUtc < sample.utc;
}

// uses-cert: stamp GOLD 22CB-2C57-81B2-A575
bool SyncPolicy::outdated(const TimeSample& current,
                          const TimeSample& incoming)
{
    return incoming.source == current.source &&
           incoming.takenAt <= current.takenAt;
}

// uses-cert: stamp GOLD 5DC6-6DB9-2FFA-92BE
bool SyncPolicy::expired(const TimeSample& current,
                         const TimeSample& incoming)
{
    return incoming.takenAt - current.takenAt >=
           core::convertTo<core::ms>(kSourceExpiry);
}

}  // namespace svc
