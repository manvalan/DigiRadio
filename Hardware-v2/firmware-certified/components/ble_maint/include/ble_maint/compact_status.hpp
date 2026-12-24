// uses-cert: stamp-file GOLD D062-E48D-E913-1529
/// @file
/// Compact status of the device for the maintenance BLE: fixed members, no
/// lists and no free text, so its length is bounded by construction.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "boot/health_report.hpp"
#include "boot/safe_return_status.hpp"

namespace ble_maint {

/// What the status says of one subsystem, as one letter: "-" Absent, "N"
/// NotRun, "P" Passed, "F" Failed.
enum class SubsystemState { Absent, NotRun, Passed, Failed };

/// State of each subsystem. Absent until the build reports it.
// uses-cert: stamp GOLD 2007-D20B-7675-19C8
struct SubsystemStates {
    /// Analog section.
    SubsystemState analog = SubsystemState::Absent;
    /// Audio DSP.
    SubsystemState dsp = SubsystemState::Absent;
    /// Radio receiver.
    SubsystemState radio = SubsystemState::Absent;
    /// Bluetooth module.
    SubsystemState bt = SubsystemState::Absent;
    /// Battery charger.
    SubsystemState charge = SubsystemState::Absent;
};

/// What the status shows that the health report does not hold.
// uses-cert: stamp GOLD BD91-6EE9-1331-B2E7
struct CompactExtras {
    /// Name or version of the firmware; only its start is shown.
    std::string_view firmware;
    /// State of the subsystems.
    SubsystemStates subsystems{};
    /// What the return to the safe image gave; shown only when it failed.
    boot::SafeReturnStatus safeReturn = boot::SafeReturnStatus::NotFailed;
};

/// One flat JSON object of at most kBleStatusMaxBytes bytes. Pure: the same
/// input always gives the same text.
[[nodiscard]] std::string renderCompactStatus(const boot::HealthReport& report,
                                              const CompactExtras& extras);

/// Length of the longest status renderCompactStatus can give, computed from
/// the longest value of every member.
[[nodiscard]] std::size_t compactStatusWorstBytes() noexcept;

}  // namespace ble_maint
