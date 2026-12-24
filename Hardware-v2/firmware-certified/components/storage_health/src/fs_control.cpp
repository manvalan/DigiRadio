// uses-cert: stamp-file GOLD B783-0F82-C919-D5A3
/// @file
/// Nothing to format is unavailable; every other refusal is a rejection.
#include "storage_health/fs_control.hpp"

namespace storage_health {

// uses-cert: stamp GOLD 6597-475E-DA03-1290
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
