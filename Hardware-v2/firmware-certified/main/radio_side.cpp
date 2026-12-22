// uses-cert: stamp-file GOLD BE56-EE0E-D37D-1120
/// @file
/// The ESP-IDF seams of the radio and its static construction.

#include "radio_side.hpp"

#include <new>

#include "radio/crystal_settings.hpp"
#include "radio_shell/idf_flash_chip_api.hpp"
#include "radio_shell/idf_radio_signals.hpp"
#include "radio_shell/idf_radio_spi.hpp"
#include "radio_shell/idf_rtos_tick_api.hpp"

namespace firmware {

namespace {

/// The values of a board with no record.
constexpr radio::ResolvedCrystal kFactoryCrystal{
    radio::kDefaultPowerUp, radio::CrystalOrigin::Default,
    radio::RecordState::Absent, radio::RecordState::Absent};

/// No record until the composition of the calibration.
// uses-cert: stamp GOLD 56CB-49E9-FC5C-C3D6
class NoXtalStore final : public radio::IXtalStore {
public:
    /// Nothing is stored.
    // uses-cert: stamp GOLD DAAF-05B2-B487-3DD2
    [[nodiscard]] radio::RecordRead read() const noexcept override
    {
        return radio::RecordRead::failed(radio::RecordState::Absent);
    }

    /// Nothing can be.
    // uses-cert: stamp GOLD 216E-3638-C4F3-5641
    [[nodiscard]] std::expected<void, radio::XtalError> save(
        const radio::PowerUpParams&) noexcept override
    {
        return std::unexpected(radio::XtalError::SaveFailed);
    }
};

/// ESP-IDF seams only the radio uses.
// uses-cert: stamp GOLD 3EF8-FAA4-28FE-4D68
struct RadioHardware {
    /// Main flash, read only.
    radio_shell::IdfFlashChipApi flash;
    /// SPI bus of the tuner; opened at the first transfer.
    radio_shell::IdfRadioSpi spi;
    /// RTOS ticks.
    radio_shell::IdfRtosTickApi ticks;
    /// Semaphores of the mailbox.
    radio_shell::IdfRadioSignals signals;
    /// Crystal values: the factory ones.
    radio::CrystalSettings crystal{kFactoryCrystal};
    /// Record of a calibration.
    NoXtalStore store;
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
