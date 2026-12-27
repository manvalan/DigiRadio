// uses-cert: stamp-file GOLD CD32-3C02-1D1E-D042
/// @file
/// The facts of the decision of the sleep, read from the parts of the
/// radio that hold them (tasto-lungo-sonno.md, 4.3).
#pragma once

#include "boot/boot_state_query.hpp"
#include "power/i_sleep_facts.hpp"
#include "power/power_status_cell.hpp"
#include "storage/fs_access.hpp"
#include "storage/ota_state.hpp"
#include "svc/next_alarm_view.hpp"

namespace composition {

/// Where the facts are read. All of it outlives the source.
// uses-cert: stamp GOLD ADC1-9605-DA7C-3627
struct SleepFactsPorts {
    /// The state of the running image in otadata.
    const boot::IBootStateQuery& image;
    /// Whether an update is being received.
    const storage::IOtaState& ota;
    /// The published state of the filesystem.
    const storage::FsAccess& fs;
    /// The last round of the power task: alert, charger and battery.
    const power::PowerStatusCell& power;
    /// The next alarm that turns the radio on.
    const svc::INextAlarmView& alarms;
};

/// Reads every fact from its owner. Any task may ask; it changes nothing.
// uses-cert: stamp GOLD 3341-06FB-B1AB-ABA1
class SleepFactsSource final : public power::ISleepFacts {
public:
    /// Takes the ports; reads nothing yet.
    explicit SleepFactsSource(const SleepFactsPorts& ports) noexcept;

    /// The facts at that instant. A short write that holds the volume is not
    /// seen, only a format: littlefs keeps its files through a restart.
    [[nodiscard]] power::SleepFacts read(
        core::Instant<core::ms> now) const override;

private:
    SleepFactsPorts ports_;
};

}  // namespace composition
