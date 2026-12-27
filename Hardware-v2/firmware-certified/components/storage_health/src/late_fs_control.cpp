// uses-cert: stamp-file GOLD A272-3C5D-215E-BD2D
/// @file
/// Nothing to format before the filesystem exists.
#include "storage_health/late_fs_control.hpp"

namespace storage_health {

// uses-cert: stamp GOLD 0130-CB1C-8020-D140
std::expected<void, api::FsFormatRefusal> LateFsControl::requestFormat(
    const platform::ExplicitCommand& command)
{
    api::IFsControl* const control = control_.load();
    if (control == nullptr) {
        return std::unexpected{api::FsFormatRefusal::Unavailable};
    }
    return control->requestFormat(command);
}

}  // namespace storage_health
