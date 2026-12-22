// uses-cert: stamp-file GOLD F74E-2E2B-34D8-FF5D
/// @file
/// The radio service.

#include "radio/radio_service.hpp"

#include <array>
#include <cstdint>
#include <variant>

#include "radio/scan_commands.hpp"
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

/// Whether a command leaves the last failure as it is when it works.
// uses-cert: stamp GOLD F6CE-689B-B434-F0E9
bool isSideCommand(const RadioCommand& command)
{
    return std::holds_alternative<command::Refresh>(command) ||
           std::holds_alternative<command::Calibration>(command) ||
           std::holds_alternative<command::AdvanceScan>(command);
}

/// Whether the command of a user takes the radio from a scan.
// uses-cert: stamp GOLD C7A2-BD20-26FA-B625
bool takesOver(const RadioCommand& command)
{
    return !isScanCommand(command) && !isSideCommand(command);
}

/// The store, checked through a buffer on the stack.
// uses-cert: stamp GOLD 4A8E-2399-F372-001C
StoreReport inspectOnce(const IFlashReader& flash)
{
    std::array<std::uint8_t, kStoreScratchBytes> scratch{};
    return inspectStore(flash, scratch);
}

}  // namespace

// uses-cert: stamp GOLD 531D-81CE-0697-868F
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      crystal_(parts.operations.calibration.settings),
      box_(inspectOnce(parts.flash)),
      hardware_(parts, box_),
      runner_(hardware_),
      operations_(hardware_, parts.operations)
{
    publish();
}

// uses-cert: stamp GOLD 6EB6-197F-82EE-9FDF
CommandStatus RadioService::handle(const RadioCommand& command)
{
    forgetAfterPowerCycle();
    std::optional<CalibrationOutcome> calibration;
    const RadioStatus outcome = gated(command, calibration);
    forgetUnreachableChip(outcome);
    // A refresh, a calibration or a turn of a scan that works says
    // nothing about the command that failed.
    if (isSideCommand(command)) {
        box_.noteFailure(outcome);
    } else {
        box_.record(outcome);
    }
    publish();
    alive_.beat();
    return {outcome, box_.health(), calibration};
}

// uses-cert: stamp GOLD E7B2-E4D8-C79D-8064
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD 0580-8630-9AE8-84AF
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD D87B-8632-0572-41E6
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD A55C-46EF-2CF1-6D86
RadioStatus RadioService::gated(
    const RadioCommand& command,
    std::optional<CalibrationOutcome>& calibration)
{
    if (std::holds_alternative<command::Shutdown>(command)) {
        // The user wins over a scan; the chip is about to be in reset.
        operations_.scans().drop();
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

// uses-cert: stamp GOLD CE17-B7FD-9C29-EBBC
RadioStatus RadioService::execute(
    const RadioCommand& command,
    std::optional<CalibrationOutcome>& calibration)
{
    if (isScanCommand(command)) {
        return ScanCommands(operations_.scans()).run(command);
    }
    if (const auto* request = std::get_if<command::Calibration>(&command)) {
        return operations_.calibrate(*request, calibration);
    }
    if (takesOver(command)) {
        operations_.scans().discard();
    }
    return runner_.run(command);
}

// uses-cert: stamp GOLD C0DB-7485-A5D0-34EB
ScanActivity RadioService::scanActivity() const noexcept
{
    return operations_.activity();
}

// uses-cert: stamp GOLD E5CE-7504-B5B8-9853
void RadioService::forgetAfterPowerCycle()
{
    if (!window_.isCurrent()) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD 9618-A4A6-232C-6D74
void RadioService::forgetChip()
{
    window_.open();
    operations_.scans().drop();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD 5513-6D7D-3D37-C1A6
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

// uses-cert: stamp GOLD 963A-A7F5-1DA8-164E
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn() ? AnalogSupply::On
                                              : AnalogSupply::Off};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
