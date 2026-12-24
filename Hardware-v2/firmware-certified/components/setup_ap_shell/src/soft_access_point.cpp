// uses-cert: stamp-file GOLD 2BBC-D6CC-71D0-D86B
/// @file
/// Order of the calls that open and close the access point.

#include "setup_ap_shell/soft_access_point.hpp"

namespace setup_ap_shell {

// uses-cert: stamp GOLD BBC7-051E-3E31-7B7C
SoftAccessPoint::SoftAccessPoint(boot::IStationRadio& radio,
                                 IEspSoftApApi& api) noexcept
    : radio_(radio), api_(api)
{
}

// uses-cert: stamp GOLD 772A-C354-AC44-A62B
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

// uses-cert: stamp GOLD F6BC-F98A-CE03-5B27
bool SoftAccessPoint::bringUp(const setup_ap::ApConfig& config)
{
    return api_.enterAccessPointAndStation() && api_.configure(config) &&
           api_.startRadio();
}

/// The radio starts again only once it has left the access point: otherwise
/// it could come up with the settings of the driver, so it stays off and the
/// next attempt configures again.
// uses-cert: stamp GOLD 4787-57B7-E11F-247C
void SoftAccessPoint::restoreStation()
{
    if (api_.leaveAccessPoint()) {
        // A refused start is repeated by the next attempt.
        static_cast<void>(api_.startRadio());
    }
}

// uses-cert: stamp GOLD F07E-75AB-E6CB-5B23
std::expected<void, setup_ap::ApError> SoftAccessPoint::stop()
{
    if (!api_.leaveAccessPoint()) {
        return std::unexpected(setup_ap::ApError::Radio);
    }
    return {};
}

}  // namespace setup_ap_shell
