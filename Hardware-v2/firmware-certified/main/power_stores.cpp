// uses-cert: stamp-file GOLD 59D4-5056-D27C-E745
/// @file
/// The power stores over the NVS seam and the platform.
#include "power_stores.hpp"

#include "board_parts.hpp"

namespace firmware {

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD 7801-2AF4-BF11-2F9C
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

// uses-cert: stamp GOLD D7E3-F129-90CC-F4AA
ListenSideParts PowerStores::listening(const core::IMonotonicClock& uptime,
                                       svc::IListenerChoice& choice) noexcept
{
    return ListenSideParts{uptime,         choice,     dispatcher,
                           side.control(), preference, restartPending};
}

}  // namespace firmware
