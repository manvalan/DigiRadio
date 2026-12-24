// uses-cert: stamp-file GOLD 1164-6F64-888A-C637
/// @file
/// Where the installation of the recovery image is, shared between the task
/// that installs and the health card.
#pragma once

#include <mutex>
#include <optional>
#include <string_view>

#include "boot/recovery_section_constants.hpp"

namespace boot {

/// The three members of the card. Every text is a constant of the program.
// uses-cert: stamp GOLD 154B-E322-E94B-36E0
struct InstallStatus {
    /// The stage of the installation.
    std::string_view stage = kRecoveryStageIdle;
    /// Why the last move stopped, if it did.
    std::optional<std::string_view> last;
    /// What the recovery slot holds.
    std::string_view slot = kRecoverySlotUnknown;
};

/// The status, written by the installer task and read by the HTTP task.
// uses-cert: stamp GOLD 4080-8FAE-C2EF-46D1
class InstallStatusCell {
public:
    /// Publishes where the installation is.
    void set(const InstallStatus& status);

    /// The status last published.
    [[nodiscard]] InstallStatus get() const;

private:
    mutable std::mutex mutex_;
    InstallStatus status_;
};

}  // namespace boot
