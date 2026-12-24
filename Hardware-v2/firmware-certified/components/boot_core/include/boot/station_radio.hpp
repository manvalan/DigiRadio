// uses-cert: stamp-file GOLD 8E00-5820-EE12-4603
/// @file
/// Port that starts the Wi-Fi radio in station mode, without joining.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"

namespace boot {

/// The radio of the station. Whoever adds an access point asks for it first,
/// so that a later join does not set the radio to station mode alone.
// uses-cert: stamp GOLD 2B7C-9737-48C9-5CEA
class IStationRadio {
public:
    /// Lets the concrete radio release its resources.
    virtual ~IStationRadio() = default;

    /// Starts the radio once; later calls succeed without doing anything. An
    /// access point already on stays on. ConnectFailed when the driver
    /// refuses; the next call tries again. Call it from the task that drives
    /// the station.
    [[nodiscard]] virtual std::expected<void, BootError> ensureStarted() = 0;
};

}  // namespace boot
