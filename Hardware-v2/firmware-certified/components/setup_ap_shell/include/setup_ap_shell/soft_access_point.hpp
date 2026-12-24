// uses-cert: stamp-file GOLD 2A86-CD62-6A89-D097
/// @file
/// The access point as an order of driver calls.
#pragma once

#include <expected>

#include "boot/station_radio.hpp"
#include "setup_ap/access_point.hpp"
#include "setup_ap_shell/esp_soft_ap_api.hpp"

namespace setup_ap_shell {

/// Opens the access point next to the station, never leaving it open with
/// anything but the given configuration.
// uses-cert: stamp GOLD 087A-4EA0-E386-C514
class SoftAccessPoint final : public setup_ap::IAccessPoint {
public:
    /// Works through the station and the seam, which must outlive it.
    SoftAccessPoint(boot::IStationRadio& radio,
                    IEspSoftApApi& api) noexcept;

    /// Starts the station first; then, with the radio off the air, adds and
    /// configures the access point and starts it. If any of that is refused
    /// the radio goes back to the station alone.
    [[nodiscard]] std::expected<void, setup_ap::ApError> start(
        const setup_ap::ApConfig& config) override;

    /// Leaves the station alone on the radio.
    [[nodiscard]] std::expected<void, setup_ap::ApError> stop() override;

private:
    [[nodiscard]] bool bringUp(const setup_ap::ApConfig& config);
    void restoreStation();

    boot::IStationRadio& radio_;
    IEspSoftApApi& api_;
};

}  // namespace setup_ap_shell
