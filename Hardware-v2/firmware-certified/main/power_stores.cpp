// uses-cert: stamp-file GOLD 4D1B-FE10-1AFD-043F
/// @file
/// The power stores over the NVS seam and the platform.
#include "power_stores.hpp"

#include "board_parts.hpp"

namespace firmware {

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD 8F9E-6B7C-9F3A-5D36
PowerStores::PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs,
                         const ServicesViews& views)
    : fitment(nvs),
      fullCharge(nvs),
      preference(nvs),
      dispatcher(preference),
      side(composition::PowerParts{.charger = platform.charge.charger,
                                   .limit = platform.charge.limit,
                                   .gauge = platform.charge.gauge,
                                   .alert = platform.charge.alert,
                                   .conditions = {fitment,
                                       platform.charge.dieTemperature,
                                       fullCharge},
                                   .gate = platform.gate,
                                   .preference = preference},
           dispatcher),
      status(views.power.status),
      wifiSleep(views.power.status, views.power.stationSleep)
{
}

}  // namespace firmware
