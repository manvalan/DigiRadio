// uses-cert: stamp-file GOLD 22CB-3D0D-856B-3EC3
/// @file
/// The power stores over the NVS seam and the platform.
#include "power_stores.hpp"

#include "board_parts.hpp"

namespace firmware {

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD 45B0-F0D7-47EB-B3F5
PowerStores::PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs,
                         const ServicesViews& views)
    : fitment(nvs),
      preference(nvs),
      dispatcher(preference),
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
      status(views.power),
      restartPending(views.restartPending)
{
}

}  // namespace firmware
