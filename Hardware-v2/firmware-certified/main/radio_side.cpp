// uses-cert: stamp-file GOLD 1BE2-829D-BC2C-FAE8
/// @file
/// The ESP-IDF seams of the radio and its static construction.

#include "radio_side.hpp"

#include <new>

#include "radio/crystal_settings.hpp"
#include "platform_shell/idf_i2c_bus.hpp"
#include "radio_shell/crystal_boot.hpp"
#include "radio_shell/idf_flash_chip_api.hpp"
#include "radio_shell/idf_radio_signals.hpp"
#include "radio_shell/idf_radio_spi.hpp"
#include "radio_shell/idf_rtos_tick_api.hpp"
#include "radio_shell/nvs_xtal_store.hpp"
#include "storage/eeprom24.hpp"
#include "storage_shell/idf_clock.hpp"
#include "storage_shell/idf_yield.hpp"

namespace firmware {

namespace {

/// The crystal values at start. The bus of the EEPROM is opened only for
/// this read and closed again, so that it does not keep the port from the
/// other drivers.
// uses-cert: stamp GOLD 34E1-2BA8-3A00-42A5
radio::ResolvedCrystal crystalAtStart(const radio::IXtalStore& store)
{
    auto bus = platform_shell::IdfI2cBus::open({});
    if (!bus) {
        return radio_shell::resolveCrystal(store);
    }
    storage_shell::IdfClock clock;
    storage_shell::IdfYield yield;
    storage::Eeprom24 eeprom{{*bus, clock, yield}};
    return radio_shell::resolveCrystal(store, eeprom);
}

/// ESP-IDF seams only the radio uses.
// uses-cert: stamp GOLD 3739-5D0D-6B63-4FAB
struct RadioHardware {
    /// Reads the crystal records; built after NVS.
    // uses-cert: stamp GOLD 791C-4BA6-5955-DFFE
    explicit RadioHardware(boot_shell::IEspNvsApi& nvs)
        : store(nvs), crystal(crystalAtStart(store))
    {
    }

    /// Main flash, read only.
    radio_shell::IdfFlashChipApi flash;
    /// SPI bus of the tuner; opened at the first transfer.
    radio_shell::IdfRadioSpi spi;
    /// RTOS ticks.
    radio_shell::IdfRtosTickApi ticks;
    /// Semaphores of the mailbox.
    radio_shell::IdfRadioSignals signals;
    /// Record of a calibration.
    radio_shell::NvsXtalStore store;
    /// Crystal values in use.
    radio::CrystalSettings crystal;
};

/// The lines of the tuner, the same pins the gate floats.
// uses-cert: stamp GOLD F79D-800D-8186-1327
radio_shell::RadioBoardSeams boardSeams(AnalogDomain& analog,
                                        RadioHardware& hardware)
{
    return {analog.gate,
            analog.pins.at<platform::kPinSi4684Rstb>(),
            analog.pins.at<platform::kPinSi4684Smode>(),
            analog.pins.at<platform::kPinSi4684Intb>(),
            hardware.spi,
            hardware.flash,
            {hardware.crystal, hardware.store}};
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

// uses-cert: stamp GOLD 74D7-D57A-F8D8-83CB
struct RadioRuntime {
    /// Builds the radio over the pins of the gate and the host.
    // uses-cert: stamp GOLD A673-BA0C-17A6-27DC
    RadioRuntime(AnalogDomain& analog, const RadioHost& host)
        : hardware(host.nvs),
          stack(boardSeams(analog, hardware), systemSeams(host, hardware))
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
