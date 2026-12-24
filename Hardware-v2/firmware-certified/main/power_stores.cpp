// uses-cert: stamp-file GOLD E3CD-4991-936D-9CEF
/// @file
/// The power stores: built over the NVS seam and the platform, loaded once
/// at the start.
#include "power_stores.hpp"

#include "platform_side.hpp"

namespace firmware {

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD 8FD6-04D4-EF6B-83FD
PowerStores::PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs,
                         power::PowerStatusCell& cell)
    : fitment(nvs),
      preference(nvs),
      dispatcher(),
      side(composition::PowerParts{.charger = platform.charge.charger,
                                   .limit = platform.charge.limit,
                                   .gauge = platform.charge.gauge,
                                   .alert = platform.charge.alert,
                                   .conditions =
                                       {fitment,
                                        platform.charge.dieTemperature},
                                   .gate = platform.gate,
                                   .preference = preference},
           dispatcher),
      status(cell),
      shutdown(nvs)
{
}

/// The declaration first: the platform steps read it next.
// uses-cert: stamp GOLD 8F15-324A-F05E-63F8
void loadPowerStores(PowerStores& power, power::PowerHealth& health)
{
    static_cast<void>(power.fitment.load());
    static_cast<void>(power.shutdown.record.load());
    health.noteLastShutdown(power.shutdown.record.last());
}

}  // namespace firmware
