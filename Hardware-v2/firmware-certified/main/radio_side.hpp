// uses-cert: stamp-file GOLD DAEE-4BEB-955C-C740
/// @file
/// Composition of the analog gate and of the radio behind it.
#pragma once

#include <expected>
#include <memory>

#include "boot/boot_error.hpp"
#include "boot_shell/esp_nvs_api.hpp"
#include "platform/analog_gate.hpp"
#include "platform/analog_pin_bank.hpp"
#include "platform/board_constants.hpp"
#include "platform/power_rails.hpp"
#include "platform_shell/idf_gpio_pin.hpp"
#include "radio_health/radio_health_bridge.hpp"
#include "radio_health/radio_health_section.hpp"
#include "radio_shell/radio_stack.hpp"

namespace firmware {

/// The analog power domain: enable line, analog pins and the gate, the one
/// owner of them on the board. Nothing here powers the domain.
// uses-cert: stamp GOLD 6329-DA56-A50B-10C0
struct AnalogDomain {
    /// ENABLE_ANALOG.
    platform_shell::IdfGpioPin enable{platform::kPinEnableAnalog};
    /// Pins wired to the domain.
    platform::AnalogPinBank<platform_shell::IdfGpioPin> pins;
    /// Power switch.
    platform::PowerRails rails{enable};
    /// Gate over the switch and the pins.
    platform::AnalogGate gate{rails, pins.pins()};
};

/// Seams and stack of the radio, built when the boot starts it.
struct RadioRuntime;

/// The services of the board the radio task runs on.
// uses-cert: stamp GOLD 4D3E-847A-A3DA-8104
struct RadioHost {
    /// NVS, initialised before the radio is built.
    boot_shell::IEspNvsApi& nvs;
    /// Timer of the uptime.
    const boot_shell::IEspClockApi& timer;
    /// Uptime of the board.
    const boot::IClock& uptime;
    /// Heartbeat monitor.
    boot::HeartbeatMonitor& monitor;
    /// Creation of the task.
    boot_shell::IEspTaskApi& tasks;
    /// Stop condition of the loops.
    const boot::IRunCondition& run;
};

/// What exists of the radio before the boot decides to run this image: the
/// analog domain and the health section, which reads the radio once built.
// uses-cert: stamp GOLD D558-F67F-2428-5BEA
struct RadioSide {
    /// Builds nothing that touches the hardware.
    RadioSide();
    /// The radio is never taken down while the board runs.
    ~RadioSide();

    /// Analog domain.
    AnalogDomain analog;
    /// Health of the radio, empty until the radio starts.
    radio_health::RadioHealthBridge health;
    /// "radio" member of /api/health.
    radio_health::RadioHealthSection section{health};
    /// The radio, empty until it starts; on the heap, being large.
    std::unique_ptr<RadioRuntime> runtime;
};

/// Builds the radio, binds its health and starts its task; call it once.
/// The radio stays in AnalogOff until a person powers the domain.
/// TaskStartFailed when there is no memory or the task cannot start.
[[nodiscard]] std::expected<void, boot::BootError> startRadio(
    RadioSide& side, const RadioHost& host);

}  // namespace firmware
