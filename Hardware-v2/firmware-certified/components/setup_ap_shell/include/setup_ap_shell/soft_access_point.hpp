// uses-cert: stamp-file GOLD D02B-26BC-8AC3-D5CF
/// @file
/// The access point as an order of driver calls.
#pragma once

#include <expected>

#include "setup_ap/access_point.hpp"
#include "setup_ap/station_radio.hpp"
#include "setup_ap_shell/esp_soft_ap_api.hpp"

namespace setup_ap_shell {

/// Opens the access point next to the station, never leaving it open with
/// anything but the given configuration.
// uses-cert: stamp GOLD CF8A-241D-0CFF-181C
class SoftAccessPoint final : public setup_ap::IAccessPoint {
public:
    /// Works through the station and the seam, which must outlive it.
    SoftAccessPoint(setup_ap::IStationRadio& radio,
                    IEspSoftApApi& api) noexcept;

    /// Starts the station first, then adds and configures the access point;
    /// if the configuration is refused the access point is closed again.
    [[nodiscard]] std::expected<void, setup_ap::ApError> start(
        const setup_ap::ApConfig& config) override;

    /// Leaves the station alone on the radio.
    [[nodiscard]] std::expected<void, setup_ap::ApError> stop() override;

private:
    [[nodiscard]] std::expected<void, setup_ap::ApError> addAccessPoint(
        const setup_ap::ApConfig& config);

    setup_ap::IStationRadio& radio_;
    IEspSoftApApi& api_;
};

}  // namespace setup_ap_shell
