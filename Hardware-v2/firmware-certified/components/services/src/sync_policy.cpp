// uses-cert: stamp-file GOLD D041-60C6-0B64-0EC4
/// @file
/// Plausibility, rank of the source and expiry of the sample in use.

#include "svc/sync_policy.hpp"

#include "svc/clock_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 9FD0-B2E8-B1F2-C5D0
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

// uses-cert: stamp GOLD C0EC-388A-F160-0A4E
bool SyncPolicy::implausible(const TimeSample& sample)
{
    return sample.utc < kMinPlausibleUtc || kMaxPlausibleUtc < sample.utc;
}

// uses-cert: stamp GOLD 82E1-F46E-784C-1381
bool SyncPolicy::outdated(const TimeSample& current,
                          const TimeSample& incoming)
{
    return incoming.source == current.source &&
           incoming.takenAt <= current.takenAt;
}

// uses-cert: stamp GOLD CCDD-DCE6-B103-3045
bool SyncPolicy::expired(const TimeSample& current,
                         const TimeSample& incoming)
{
    return incoming.takenAt - current.takenAt >=
           core::convertTo<core::ms>(kSourceExpiry);
}

}  // namespace svc
