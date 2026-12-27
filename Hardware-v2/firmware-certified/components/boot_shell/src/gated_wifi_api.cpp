// uses-cert: stamp-file GOLD 22BF-B539-B023-573E
/// @file
/// Forwards to the station driver, the address only with the stack up.

#include "boot_shell/gated_wifi_api.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 54B7-09B7-E97A-30DC
GatedWifiApi::GatedWifiApi(IEspWifiApi& driver) noexcept : driver_(driver) {}

// uses-cert: stamp GOLD 906B-0B3D-BF21-E937
void GatedWifiApi::watch(const boot::NetworkStackStatusCell& stack) noexcept
{
    gate_.emplace(stack);
}

// uses-cert: stamp GOLD 6EFB-B5C4-9DAE-32D4
EspResult<void> GatedWifiApi::startStation()
{
    return driver_.startStation();
}

// uses-cert: stamp GOLD 34E1-2BCB-6CAE-80B7
EspResult<void> GatedWifiApi::setTxPowerQuarterDbm(std::int8_t quarterDbm)
{
    return driver_.setTxPowerQuarterDbm(quarterDbm);
}

// uses-cert: stamp GOLD D139-378C-BA46-358C
EspResult<void> GatedWifiApi::configure(std::string_view ssid,
                                        std::string_view password)
{
    return driver_.configure(ssid, password);
}

// uses-cert: stamp GOLD E1F2-DFAF-E030-2D77
boot::JoinFailureCause GatedWifiApi::joinFailure() const
{
    return driver_.joinFailure();
}

// uses-cert: stamp GOLD C197-1CE7-1305-2802
EspResult<void> GatedWifiApi::join()
{
    return driver_.join();
}

// uses-cert: stamp GOLD 0716-580C-958B-F3B5
std::string GatedWifiApi::ipAddress() const
{
    if (!gate_ || !gate_->isOpen()) {
        return {};
    }
    return driver_.ipAddress();
}

}  // namespace boot_shell
