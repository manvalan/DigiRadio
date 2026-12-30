// uses-cert: stamp-file GOLD 9F02-6B84-BFF0-27DE
/// @file
/// The power stores over the NVS seam and the platform.
#include "power_stores.hpp"

#include "board_parts.hpp"

namespace firmware {

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD 84B8-7659-C2F5-15F5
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
      status(views.power.status)
{
}

}  // namespace firmware
