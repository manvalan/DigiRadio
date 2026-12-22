// uses-cert: stamp-file GOLD DAFF-4990-B55E-F87B
/// @file
/// Order of the calls that open and close the access point.

#include "setup_ap_shell/soft_access_point.hpp"

namespace setup_ap_shell {

// uses-cert: stamp GOLD A2F8-038D-B3AE-DBF2
SoftAccessPoint::SoftAccessPoint(boot::IStationRadio& radio,
                                 IEspSoftApApi& api) noexcept
    : radio_(radio), api_(api)
{
}

// uses-cert: stamp GOLD 822B-C4AE-8696-1D00
std::expected<void, setup_ap::ApError> SoftAccessPoint::start(
    const setup_ap::ApConfig& config)
{
    if (!radio_.ensureStarted() || !api_.createInterface() ||
        !api_.stopRadio()) {
        return std::unexpected(setup_ap::ApError::Radio);
    }
    if (!bringUp(config)) {
        restoreStation();
        return std::unexpected(setup_ap::ApError::Radio);
    }
    return {};
}

// uses-cert: stamp GOLD 666A-C307-DDF0-A258
bool SoftAccessPoint::bringUp(const setup_ap::ApConfig& config)
{
    return api_.enterAccessPointAndStation() && api_.configure(config) &&
           api_.startRadio();
}

/// The radio starts again only once it has left the access point: otherwise
/// it could come up with the settings of the driver, so it stays off and the
/// next attempt configures again.
// uses-cert: stamp GOLD DE4D-302C-6340-088A
void SoftAccessPoint::restoreStation()
{
    if (api_.leaveAccessPoint()) {
        // A refused start is repeated by the next attempt.
        static_cast<void>(api_.startRadio());
    }
}

// uses-cert: stamp GOLD 3AEA-5C4F-AF67-CC08
std::expected<void, setup_ap::ApError> SoftAccessPoint::stop()
{
    if (!api_.leaveAccessPoint()) {
        return std::unexpected(setup_ap::ApError::Radio);
    }
    return {};
}

}  // namespace setup_ap_shell
