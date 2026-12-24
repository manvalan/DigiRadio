// uses-cert: stamp-file GOLD 58EA-4606-4D90-72FC
/// @file
/// The address of the version route, read from the Wi-Fi station.
#pragma once

#include "api/station_address.hpp"
#include "boot/wifi.hpp"

namespace boot_shell {

/// Turns the dotted text of the station into an address.
// uses-cert: stamp GOLD EE56-49FC-CE8A-F294
class WifiStationAddress final : public api::IStationAddress {
public:
    /// Reads the station, which must outlive the adapter.
    // uses-cert: stamp GOLD B832-2948-F240-F586
    explicit WifiStationAddress(const boot::IWifi& station) noexcept
        : station_(station)
    {
    }

    /// Nothing while the station has no address; Unavailable when its text
    /// is not an IPv4 address.
    [[nodiscard]] std::expected<std::optional<core::Ipv4Address>,
                                api::PortFailure>
    address() const override;

private:
    const boot::IWifi& station_;
};

}  // namespace boot_shell
