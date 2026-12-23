// uses-cert: stamp-file GOLD 7A3B-4620-CB97-3999
/// @file
/// The address of the version route, read from the Wi-Fi station.
#pragma once

#include "api/station_address.hpp"
#include "boot/wifi.hpp"

namespace boot_shell {

/// Turns the dotted text of the station into an address.
// uses-cert: stamp GOLD 4258-789A-4E8E-0E08
class WifiStationAddress final : public api::IStationAddress {
public:
    /// Reads the station, which must outlive the adapter.
    // uses-cert: stamp GOLD DBC6-0834-63D4-8E3F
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
