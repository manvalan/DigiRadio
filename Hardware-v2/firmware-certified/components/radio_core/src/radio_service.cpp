// uses-cert: stamp-file GOLD E316-A4F7-0ADA-A417
/// @file
/// The radio service.

#include "radio/radio_service.hpp"

#include <array>
#include <cstdint>
#include <variant>

#include "radio/service_constants.hpp"
#include "radio/store_inspector.hpp"

namespace radio {

namespace {

/// Whether the outcome says that the chip can no longer be talked to.
// uses-cert: stamp GOLD 83C0-0023-5F06-0BC1
bool isUnreachable(const RadioStatus& outcome)
{
    return !outcome && (outcome.error() == RadioError::ChipMute ||
                        outcome.error() == RadioError::Bus);
}

/// The store, checked through a buffer on the stack.
// uses-cert: stamp GOLD 4A8E-2399-F372-001C
StoreReport inspectOnce(const IFlashReader& flash)
{
    std::array<std::uint8_t, kStoreScratchBytes> scratch{};
    return inspectStore(flash, scratch);
}

}  // namespace

// uses-cert: stamp GOLD 097B-6B9F-425C-0474
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      crystal_(parts.calibration.settings),
      box_(inspectOnce(parts.flash)),
      hardware_(parts, box_),
      runner_(hardware_),
      calibrator_(hardware_, parts.calibration)
{
    publish();
}

// uses-cert: stamp GOLD C25F-B4A9-DD1D-64BF
CommandStatus RadioService::handle(const RadioCommand& command)
{
    forgetAfterPowerCycle();
    std::optional<CalibrationOutcome> calibration;
    const RadioStatus outcome = gated(command, calibration);
    forgetUnreachableChip(outcome);
    // A refresh or a calibration that works says nothing about the command
    // that failed.
    if (std::holds_alternative<command::Refresh>(command) ||
        std::holds_alternative<command::Calibration>(command)) {
        box_.noteFailure(outcome);
    } else {
        box_.record(outcome);
    }
    publish();
    alive_.beat();
    return {outcome, box_.health(), calibration};
}

// uses-cert: stamp GOLD 68D7-0576-98F4-B523
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD F110-8759-0B48-1DC7
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 8A5A-FC33-267A-6CAB
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD BA08-41F0-793E-1220
RadioStatus RadioService::gated(
    const RadioCommand& command,
    std::optional<CalibrationOutcome>& calibration)
{
    if (std::holds_alternative<command::Shutdown>(command)) {
        return runner_.run(command);
    }
    if (window_.isUsable()) {
        const RadioStatus outcome = execute(command, calibration);
        // Read again: a drop during the command leaves nothing to trust,
        // not even a success.
        if (window_.isUsable()) {
            return outcome;
        }
    }
    forgetChip();
    if (std::holds_alternative<command::Calibration>(command)) {
        calibration = std::unexpected(XtalError::AnalogOff);
    }
    return std::unexpected(RadioError::AnalogOff);
}

// uses-cert: stamp GOLD 64C4-11BD-AAEE-40BB
RadioStatus RadioService::execute(
    const RadioCommand& command,
    std::optional<CalibrationOutcome>& calibration)
{
    if (const auto* request = std::get_if<command::Calibration>(&command)) {
        calibration = calibrator_.run(*request);
        return {};
    }
    return runner_.run(command);
}

// uses-cert: stamp GOLD 6E4A-5A3A-D02C-86CC
void RadioService::forgetAfterPowerCycle()
{
    if (!window_.isCurrent()) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD 3043-D59B-1D68-41F7
void RadioService::forgetChip()
{
    window_.open();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD 5B67-F729-626A-410C
void RadioService::forgetUnreachableChip(const RadioStatus& outcome)
{
    RadioHealth readings{};
    runner_.addReadings(readings);
    // A boot that failed already holds the chip in reset and keeps the band
    // it was asked for.
    if (isUnreachable(outcome) && readings.chip.run == ChipRun::Booted) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD A74B-E1F9-4F6B-0F7A
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn() ? AnalogSupply::On
                                              : AnalogSupply::Off};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
