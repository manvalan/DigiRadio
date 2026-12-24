// uses-cert: stamp-file GOLD AD15-5C57-ED72-CBAD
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
// uses-cert: stamp GOLD 5FF1-BC19-9EDB-0A72
struct InstallStatus {
    /// The stage of the installation.
    std::string_view stage = kRecoveryStageIdle;
    /// Why the last move stopped, if it did.
    std::optional<std::string_view> last;
    /// What the recovery slot holds.
    std::string_view slot = kRecoverySlotUnknown;
};

/// The status, written by the installer task and read by the HTTP task.
// uses-cert: stamp GOLD FF2C-1915-DF90-7E3D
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
