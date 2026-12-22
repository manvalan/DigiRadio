// uses-cert: stamp-file GOLD 336A-61ED-5341-60A1
/// @file
/// The stable boot write as last tried, and its names.

#include "boot/stability_record.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 4467-4939-F17E-CB55
void StabilityRecord::record(StableWrite write) noexcept
{
    write_ = write;
}

// uses-cert: stamp GOLD 4620-5DE5-66CC-14C9
StableWrite StabilityRecord::write() const noexcept
{
    return write_;
}

// uses-cert: stamp GOLD A435-DF1A-80F8-E7CA
std::string_view stableWriteName(StableWrite write) noexcept
{
    if (write == StableWrite::Recorded) {
        return kJsonStableRecorded;
    }
    return write == StableWrite::Failed ? kJsonStableFailed
                                        : kJsonStablePending;
}

}  // namespace boot
