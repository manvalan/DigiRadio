// uses-cert: stamp-file GOLD B2DF-ADFD-DEDD-A425
/// @file
/// The station seam behind the gate of the network stack.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "boot/join_failure.hpp"
#include "boot/network_stack_status.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_wifi_api.hpp"

namespace boot_shell {

/// Forwards to the driver of the station, but asks it no address while the
/// network stack is not Started: the station then reads as not connected,
/// whatever the version of ESP-IDF does with such a call. The other calls
/// are made only by the Wi-Fi task, which needs the stack to start.
// uses-cert: stamp GOLD BB3E-A16A-359F-F368
class GatedWifiApi final : public IEspWifiApi {
public:
    /// Wraps the driver, which must outlive this. The gate stays closed
    /// until a stack is watched.
    explicit GatedWifiApi(IEspWifiApi& driver) noexcept;

    /// Opens the gate whenever the status in the cell is Started. The cell
    /// must outlive this; call it before any task starts.
    void watch(const boot::NetworkStackStatusCell& stack) noexcept;

    /// Starts the station of the driver.
    [[nodiscard]] EspResult<void> startStation() override;

    /// Sets the transmit power of the driver.
    [[nodiscard]] EspResult<void> setTxPowerQuarterDbm(
        std::int8_t quarterDbm) override;

    /// Gives the driver the network of the next join.
    [[nodiscard]] EspResult<void> configure(
        std::string_view ssid, std::string_view password) override;

    /// Why the link ended, as the driver tells it.
    [[nodiscard]] boot::JoinFailureCause joinFailure() const override;

    /// Starts a join of the driver.
    [[nodiscard]] EspResult<void> join() override;

    /// Address of the driver; empty, without asking it, while the gate is
    /// closed.
    [[nodiscard]] std::string ipAddress() const override;

private:
    IEspWifiApi& driver_;
    std::optional<boot::NetworkUpGate> gate_;
};

}  // namespace boot_shell
