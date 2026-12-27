// uses-cert: stamp-file GOLD BEC0-CEEB-F0A5-76E1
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
// uses-cert: stamp GOLD 2FB3-BE4F-3CA4-8DE9
bool isUnreachable(const RadioStatus& outcome)
{
    return !outcome && (outcome.error() == RadioError::ChipMute ||
                        outcome.error() == RadioError::Bus);
}

/// Whether a command leaves the last failure as it is when it works.
// uses-cert: stamp GOLD 84F7-B19D-F85B-949D
bool isSideCommand(const RadioCommand& command)
{
    return std::holds_alternative<command::Refresh>(command) ||
           std::holds_alternative<command::Calibration>(command) ||
           std::holds_alternative<command::AdvanceScan>(command);
}

/// Whether the command of a user takes the radio from a scan.
// uses-cert: stamp GOLD 9B70-CDB3-2002-691B
bool takesOver(const RadioCommand& command)
{
    return !isScanCommand(command) && !isSideCommand(command);
}

/// Whether the command is a tune of the resume of the analog side, which
/// waits for the end of a scan instead of taking the radio from it.
// uses-cert: stamp GOLD F2D7-3DB5-D21F-2803
bool isResumeTune(const RadioCommand& command)
{
    if (const auto* fm = std::get_if<command::TuneFm>(&command)) {
        return fm->origin == TuneOrigin::Resume;
    }
    const auto* dab = std::get_if<command::TuneDab>(&command);
    return dab != nullptr && dab->origin == TuneOrigin::Resume;
}

}  // namespace

// uses-cert: stamp GOLD A27A-2371-03D9-4683
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      crystal_(parts.operations.calibration.settings),
      box_(parts.images.choose()),
      hardware_(parts, box_),
      runner_(hardware_),
      operations_(hardware_, parts.operations)
{
    publish();
}

// uses-cert: stamp GOLD 6A87-875D-5B2A-890E
CommandStatus RadioService::handle(const RadioCommand& command)
{
    // A new power-on leaves a chip that knows nothing.
    if (!window_.isCurrent()) {
        forgetChip();
    }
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

// uses-cert: stamp GOLD 87F7-D116-8110-C212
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

// uses-cert: stamp GOLD AA2F-627B-839F-69F8
RadioPublications RadioService::publications() const noexcept
{
    return runner_.publications();
}

// uses-cert: stamp GOLD D3E1-C38A-3CCF-6569
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD A312-C463-D32C-FB00
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD BD92-0ABD-7574-1134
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

// uses-cert: stamp GOLD 6342-1CC1-4B4B-991D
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
    if (isResumeTune(command) &&
        operations_.activity() == ScanActivity::Running) {
        // Nothing reaches the chip: the scan keeps it, silent.
        return std::unexpected(RadioError::Busy);
    }
    if (takesOver(command)) {
        operations_.scans().discard();
    }
    return runner_.run(command);
}

// uses-cert: stamp GOLD F2DA-01FC-A98D-CB5E
ScanActivity RadioService::scanActivity() const noexcept
{
    return operations_.activity();
}

// uses-cert: stamp GOLD 065A-76DF-C28A-6A83
void RadioService::forgetChip()
{
    window_.open();
    operations_.scans().drop();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD 93BF-EEF9-6872-86A5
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

// uses-cert: stamp GOLD 796D-5999-DEE7-DD96
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn() ? AnalogSupply::On
                                              : AnalogSupply::Off};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
