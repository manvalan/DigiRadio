// uses-cert: stamp-file GOLD 66F7-9203-DF39-C106
/// @file
/// ESP-IDF implementation of the port that asks the Wi-Fi station for a
/// sleep. Compiled for the target only.
#pragma once

#include <atomic>
#include <expected>

#include "boot/boot_error.hpp"
#include "boot/roam_types.hpp"
#include "boot/station_power_save.hpp"
#include "boot_shell/esp_result.hpp"

namespace boot_shell {

/// Keeps the sleep last asked and gives it to the driver, now and at every
/// start of the station. Until one is asked it keeps the sleep of the start,
/// before VBUS is read. apply() runs in the services task, applyKept() in
/// the task that starts the station.
// uses-cert: stamp GOLD E087-F688-DC49-D58D
class IdfStationPowerSave final : public boot::IStationPowerSave {
public:
    /// Keeps the sleep and asks the driver for it. A driver not initialised
    /// yet takes it when the station starts: that is no refusal.
    [[nodiscard]] std::expected<void, boot::BootError> apply(
        boot::StationPowerSave mode) override;

    /// Asks the driver for the sleep kept. Valid once it has started.
    [[nodiscard]] EspResult<void> applyKept() const;

private:
    std::atomic<boot::StationPowerSave> kept_{boot::startPowerSave()};
};

}  // namespace boot_shell
