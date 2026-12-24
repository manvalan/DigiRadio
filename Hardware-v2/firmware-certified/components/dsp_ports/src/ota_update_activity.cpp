// uses-cert: stamp-file GOLD 6AA0-3F07-A3B1-59D9
/// @file
/// The firmware update as the SigmaStudio+ bridge asks about it.

#include "dsp_ports/ota_update_activity.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD ED27-FAF0-5501-ADFE
bool OtaUpdateActivity::inProgress() const
{
    return ota_.inProgress();
}

}  // namespace dsp_ports
