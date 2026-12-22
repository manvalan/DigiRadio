// uses-cert: stamp-file GOLD BD43-F6D8-7B1F-3442
/// @file
/// The firmware update as the SigmaStudio+ bridge asks about it.

#include "dsp_ports/ota_update_activity.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD B27B-E20B-CEAA-2103
bool OtaUpdateActivity::inProgress() const
{
    return ota_.inProgress();
}

}  // namespace dsp_ports
