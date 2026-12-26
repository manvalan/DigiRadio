// uses-cert: stamp-file GOLD 9554-7CF0-567D-1527
/// @file
/// The power stores over the NVS seam and the platform.
#include "power_stores.hpp"

#include "board_parts.hpp"
#include "power_shell/idf_die_calibration.hpp"

namespace firmware {

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD C7E0-1791-618E-8D2C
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
      status(views.power.status),
      restartPending(views.power.restartPending)
{
}

}  // namespace firmware
