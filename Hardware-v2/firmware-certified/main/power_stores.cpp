// uses-cert: stamp-file GOLD 70C1-D1F6-A8A4-0599
/// @file
/// The power stores over the NVS seam and the platform.
#include "power_stores.hpp"

#include "board_parts.hpp"

namespace firmware {

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD FB03-3E6A-673F-86E5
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
      restartPending(views.power.restartPending)
{
}

}  // namespace firmware
