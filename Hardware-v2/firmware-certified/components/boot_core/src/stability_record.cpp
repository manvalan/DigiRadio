// uses-cert: stamp-file GOLD 302C-1C29-3F3E-78A2
/// @file
/// The stable boot write as last tried, and its names.

#include "boot/stability_record.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD EA46-4746-BFFA-180B
void StabilityRecord::record(StableWrite write) noexcept
{
    write_ = write;
}

// uses-cert: stamp GOLD 9618-E152-314A-D2F0
StableWrite StabilityRecord::write() const noexcept
{
    return write_;
}

// uses-cert: stamp GOLD DEDF-FE02-82E8-F827
std::string_view stableWriteName(StableWrite write) noexcept
{
    if (write == StableWrite::Recorded) {
        return kJsonStableRecorded;
    }
    return write == StableWrite::Failed ? kJsonStableFailed
                                        : kJsonStablePending;
}

}  // namespace boot
