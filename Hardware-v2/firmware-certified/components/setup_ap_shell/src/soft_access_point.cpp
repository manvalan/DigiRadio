// uses-cert: stamp-file GOLD 69AC-A050-278E-6C4A
/// @file
/// Order of the calls that open and close the access point.

#include "setup_ap_shell/soft_access_point.hpp"

namespace setup_ap_shell {

// uses-cert: stamp GOLD E90C-8567-4737-352D
SoftAccessPoint::SoftAccessPoint(setup_ap::IStationRadio& radio,
                                 IEspSoftApApi& api) noexcept
    : radio_(radio), api_(api)
{
}

// uses-cert: stamp GOLD C2C7-714E-A329-24C2
std::expected<void, setup_ap::ApError> SoftAccessPoint::start(
    const setup_ap::ApConfig& config)
{
    if (!radio_.ensureStarted() || !api_.createInterface() ||
        !api_.enterAccessPointAndStation()) {
        return std::unexpected(setup_ap::ApError::Radio);
    }
    return addAccessPoint(config);
}

// uses-cert: stamp GOLD 3022-0DB6-4413-5066
std::expected<void, setup_ap::ApError> SoftAccessPoint::addAccessPoint(
    const setup_ap::ApConfig& config)
{
    if (api_.configure(config)) {
        return {};
    }
    // Never left with the settings of the driver. If leaving fails too, the
    // failure reported is the same and the next attempt configures again.
    static_cast<void>(api_.leaveAccessPoint());
    return std::unexpected(setup_ap::ApError::Radio);
}

// uses-cert: stamp GOLD 6E71-4724-04CC-B60D
std::expected<void, setup_ap::ApError> SoftAccessPoint::stop()
{
    if (!api_.leaveAccessPoint()) {
        return std::unexpected(setup_ap::ApError::Radio);
    }
    return {};
}

}  // namespace setup_ap_shell
