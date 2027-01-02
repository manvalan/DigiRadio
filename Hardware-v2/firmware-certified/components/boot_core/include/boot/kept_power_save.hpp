// uses-cert: stamp-file GOLD FD00-B293-E34A-1B8C
/// @file
/// The sleep last asked of the Wi-Fi station, kept and given to the driver
/// from two tasks without a lock (§15 in elementi/rete-lenta-scheda1.md).
#pragma once

#include <atomic>
#include <expected>

#include "boot/boot_error.hpp"
#include "boot/roam_types.hpp"
#include "boot/station_power_save.hpp"

namespace boot {

/// The driver of the radio, asked for a sleep.
// uses-cert: stamp GOLD 7289-8119-125C-F99D
class IDriverSleep {
public:
    /// Lets the concrete driver release its resources.
    virtual ~IDriverSleep() = default;

    /// Asks the driver for the sleep; PowerSaveFailed when it refuses. A
    /// driver not started yet is no refusal: it takes the sleep kept when
    /// the station starts.
    [[nodiscard]] virtual std::expected<void, BootError> set(
        StationPowerSave mode) = 0;
};

/// Keeps the sleep last asked and gives it to the driver, now and at every
/// start of the station. Until one is asked it keeps the sleep of the
/// start, before VBUS is read. apply() runs in the services task,
/// applyKept() in the task that starts the station: the driver ends on the
/// sleep last asked whatever the order of their steps.
// uses-cert: stamp GOLD D2FE-3E4D-84B9-573F
class KeptPowerSave final : public IStationPowerSave {
public:
    /// The driver outlives the keeper; nothing is asked yet.
    explicit KeptPowerSave(IDriverSleep& driver) noexcept;

    /// Keeps the sleep, then asks the driver for it.
    [[nodiscard]] std::expected<void, BootError> apply(
        StationPowerSave mode) override;

    /// Asks the driver for the sleep kept, again while it changes during
    /// the call, at most kPowerSaveReapplyLimit times: PowerSaveFailed when
    /// the driver refuses or the sleep kept never holds still.
    [[nodiscard]] std::expected<void, BootError> applyKept() const;

private:
    IDriverSleep& driver_;
    std::atomic<StationPowerSave> kept_{startPowerSave()};
};

}  // namespace boot
