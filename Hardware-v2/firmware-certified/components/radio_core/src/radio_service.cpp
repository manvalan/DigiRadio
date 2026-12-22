// uses-cert: stamp-file GOLD 969E-06B4-4487-5345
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

// uses-cert: stamp GOLD 55AC-519C-94C9-DE70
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

// uses-cert: stamp GOLD E855-F6C6-C5CC-C321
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

// uses-cert: stamp GOLD 6194-DA94-398A-0E96
RadioStatus RadioService::poll(IChipWork& work)
{
    RadioStatus outcome = std::unexpected(RadioError::AnalogOff);
    if (window_.isUsable()) {
        outcome = work.run(hardware_);
    }
    if (window_.isUsable()) {
        forgetUnreachableChip(outcome);
    } else {
        forgetChip();
        outcome = std::unexpected(RadioError::AnalogOff);
    }
    publish();
    return outcome;
}

// uses-cert: stamp GOLD 1D72-CC4E-E0A4-7396
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD FE4F-301B-B2A0-C4B0
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 40FB-2E22-6466-658B
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD EE8A-CE1E-4263-D59F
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

// uses-cert: stamp GOLD 8A70-D55D-7671-BB47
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

// uses-cert: stamp GOLD 0412-5D7E-EA5A-9FAA
void RadioService::forgetAfterPowerCycle()
{
    if (!window_.isCurrent()) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD 35C9-F26A-EBB9-03E4
void RadioService::forgetChip()
{
    window_.open();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD C10D-D104-D1D3-DFDC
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

// uses-cert: stamp GOLD 98AE-ED85-8B07-33EF
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn() ? AnalogSupply::On
                                              : AnalogSupply::Off};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
