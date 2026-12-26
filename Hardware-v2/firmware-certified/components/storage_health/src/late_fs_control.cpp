// uses-cert: stamp-file GOLD 23B4-B6D6-C4DD-B0CF
/// @file
/// Nothing to format before the filesystem exists.
#include "storage_health/late_fs_control.hpp"

namespace storage_health {

// uses-cert: stamp GOLD DC49-1966-108E-9979
std::expected<void, api::PortFailure> LateFsControl::requestFormat(
    const platform::ExplicitCommand& command)
{
    api::IFsControl* const control = control_.load();
    if (control == nullptr) {
        return std::unexpected{api::PortFailure::Unavailable};
    }
    return control->requestFormat(command);
}

}  // namespace storage_health
