// uses-cert: stamp-file GOLD 8066-B17D-9C0B-7803
/// @file
/// The power stores over the NVS seam and the platform.
#include "power_stores.hpp"

#include "board_parts.hpp"
#include "services_views.hpp"
#include "power_shell/idf_die_calibration.hpp"

namespace firmware {

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD D131-9EBD-7175-ABC1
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
      ship({nvs, platform.charge.charger, side, views.system}),
      status(views.power.status)
{
}

}  // namespace firmware
