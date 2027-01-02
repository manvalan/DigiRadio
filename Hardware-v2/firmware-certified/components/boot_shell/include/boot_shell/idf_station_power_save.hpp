// uses-cert: stamp-file GOLD FB28-86A0-F3FF-8D7F
/// @file
/// ESP-IDF implementation of the port that asks the Wi-Fi station for a
/// sleep. Compiled for the target only.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"
#include "boot/kept_power_save.hpp"
#include "boot/roam_types.hpp"
#include "boot/station_power_save.hpp"
#include "boot_shell/esp_result.hpp"

namespace boot_shell {

/// The ESP-IDF driver of the radio, asked for a sleep. A driver not
/// initialised yet takes the sleep kept when the station starts: that is no
/// refusal.
// uses-cert: stamp GOLD 8BA6-3AF0-A66A-B9C8
class IdfDriverSleep final : public boot::IDriverSleep {
public:
    /// Asks esp_wifi_set_ps for the sleep.
    [[nodiscard]] std::expected<void, boot::BootError> set(
        boot::StationPowerSave mode) override;
};

/// Keeps the sleep last asked and gives it to the ESP-IDF driver, now and at
/// every start of the station (boot::KeptPowerSave). apply() runs in the
/// services task, applyKept() in the task that starts the station.
// uses-cert: stamp GOLD C492-8D25-0F77-BCA8
class IdfStationPowerSave final : public boot::IStationPowerSave {
public:
    /// Keeps the sleep and asks the driver for it.
    [[nodiscard]] std::expected<void, boot::BootError> apply(
        boot::StationPowerSave mode) override;

    /// Asks the driver for the sleep kept. Valid once it has started.
    [[nodiscard]] EspResult<void> applyKept() const;

private:
    IdfDriverSleep driver_;
    boot::KeptPowerSave kept_{driver_};
};

}  // namespace boot_shell
