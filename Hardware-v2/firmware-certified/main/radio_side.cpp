// uses-cert: stamp-file GOLD 45FC-668B-CF8B-40AF
/// @file
/// The ESP-IDF seams of the radio and its static construction.

#include "radio_side.hpp"

#include <new>

#include "radio_shell/idf_flash_chip_api.hpp"
#include "radio_shell/idf_radio_signals.hpp"
#include "radio_shell/idf_radio_spi.hpp"
#include "radio_shell/idf_rtos_tick_api.hpp"

namespace firmware {

namespace {

/// ESP-IDF seams only the radio uses.
// uses-cert: stamp GOLD E3F8-B1D5-15E2-CEB0
struct RadioHardware {
    /// Main flash, read only.
    radio_shell::IdfFlashChipApi flash;
    /// SPI bus of the tuner; opened at the first transfer.
    radio_shell::IdfRadioSpi spi;
    /// RTOS ticks.
    radio_shell::IdfRtosTickApi ticks;
    /// Semaphores of the mailbox.
    radio_shell::IdfRadioSignals signals;
};

/// The lines of the tuner, the same pins the gate floats.
// uses-cert: stamp GOLD 143E-C445-56CD-0FF7
radio_shell::RadioBoardSeams boardSeams(AnalogDomain& analog,
                                        RadioHardware& hardware)
{
    return {analog.gate,
            analog.pins.at<platform::kPinSi4684Rstb>(),
            analog.pins.at<platform::kPinSi4684Smode>(),
            analog.pins.at<platform::kPinSi4684Intb>(),
            hardware.spi,
            hardware.flash};
}

/// Time and tasks of the radio.
// uses-cert: stamp GOLD 86FB-104F-08E5-0046
radio_shell::RadioSystemSeams systemSeams(const RadioHost& host,
                                          RadioHardware& hardware)
{
    return {host.timer,   host.uptime, hardware.ticks, hardware.signals,
            host.monitor, host.tasks,  host.run};
}

}  // namespace

// uses-cert: stamp GOLD 8238-675F-2F64-708F
struct RadioRuntime {
    /// Builds the radio over the pins of the gate and the host.
    // uses-cert: stamp GOLD 2FB9-D2D8-0915-A601
    RadioRuntime(AnalogDomain& analog, const RadioHost& host)
        : stack(boardSeams(analog, hardware), systemSeams(host, hardware))
    {
    }

    /// ESP-IDF seams.
    RadioHardware hardware;
    /// The radio.
    radio_shell::RadioStack stack;
};

RadioSide::RadioSide() = default;

RadioSide::~RadioSide() = default;

// uses-cert: stamp GOLD EEA0-93AD-0082-84FD
std::expected<void, boot::BootError> startRadio(RadioSide& side,
                                                const RadioHost& host)
{
    side.runtime.reset(new (std::nothrow) RadioRuntime(side.analog, host));
    if (!side.runtime) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    side.health.bind(side.runtime->stack.health());
    return side.runtime->stack.start();
}

}  // namespace firmware
