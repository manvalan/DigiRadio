// uses-cert: stamp-file GOLD 55F2-83A2-6D37-910C
/// @file
/// Nothing to format is unavailable; every other refusal is a rejection.
#include "storage_health/fs_control.hpp"

namespace storage_health {

// uses-cert: stamp GOLD FBB1-5204-C55F-69FC
std::expected<void, api::PortFailure> FsControl::requestFormat(
    const platform::ExplicitCommand& command)
{
    return service_.requestFormat(command).transform_error(
        [](storage::FsRequestError why) {
            return why == storage::FsRequestError::NoTarget
                       ? api::PortFailure::Unavailable
                       : api::PortFailure::Rejected;
        });
}

}  // namespace storage_health
