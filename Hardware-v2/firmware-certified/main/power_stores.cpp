// uses-cert: stamp-file GOLD 9F17-56F4-8574-5B9C
/// @file
/// The power stores over the NVS seam and the platform.
#include "power_stores.hpp"

#include "board_parts.hpp"
#include "power_shell/idf_die_calibration.hpp"

namespace firmware {

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD EE6A-9795-8EFA-3514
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
                                   .conditions = {fitment.managed,
                                       platform.charge.dieTemperature,
                                       fullCharge, fitment.seen,
                                       power::parseDieCalibration(
                                           power_shell::
                                               readDieCalibrationWord())},
                                   .gate = platform.gate,
                                   .preference = preference},
           dispatcher),
      status(views.power.status)
{
}

}  // namespace firmware
