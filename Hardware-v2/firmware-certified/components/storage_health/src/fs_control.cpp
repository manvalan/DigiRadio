// uses-cert: stamp-file GOLD F73B-EDF8-C6D7-42D3
/// @file
/// Nothing to format is unavailable, a low battery is named, every other
/// refusal is a rejection.
#include "storage_health/fs_control.hpp"

namespace storage_health {
namespace {

/// The port failure of a refusal: nothing to format is unavailable, a low
/// battery is named, every other refusal is a rejection.
// uses-cert: stamp GOLD DAA7-8FBC-6B2E-528E
api::PortFailure failureOf(storage::FsRequestError why) noexcept
{
    if (why == storage::FsRequestError::NoTarget) {
        return api::PortFailure::Unavailable;
    }
    return why == storage::FsRequestError::BatteryLow
               ? api::PortFailure::BatteryLow
               : api::PortFailure::Rejected;
}

}  // namespace

// uses-cert: stamp GOLD DBD9-6BA3-F456-1444
std::expected<void, api::PortFailure> FsControl::requestFormat(
    const platform::ExplicitCommand& command)
{
    return service_.requestFormat(command).transform_error(failureOf);
}

}  // namespace storage_health
