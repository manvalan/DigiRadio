// uses-cert: stamp-file GOLD 8A7C-C970-4D73-5883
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

// uses-cert: stamp GOLD 00D9-0427-B426-3B37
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

// uses-cert: stamp GOLD 6AC4-D284-FFBB-2547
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

// uses-cert: stamp GOLD 5AC9-77C2-90EA-B0B6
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

// uses-cert: stamp GOLD CF1F-4312-DEB3-7324
RadioPublications RadioService::publications() const noexcept
{
    return runner_.publications();
}

// uses-cert: stamp GOLD EC88-ABDB-0799-F2BF
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 85BA-D698-3ACE-F1C4
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD 1D23-AC2C-C60B-A826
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

// uses-cert: stamp GOLD 769B-D918-745B-285D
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

// uses-cert: stamp GOLD B615-8D69-B0EF-88F6
void RadioService::forgetAfterPowerCycle()
{
    if (!window_.isCurrent()) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD 5CC4-FD43-EF2B-55C8
void RadioService::forgetChip()
{
    window_.open();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD 24A5-AF6B-C60D-082C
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

// uses-cert: stamp GOLD 141D-C187-F1C6-3F7A
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn() ? AnalogSupply::On
                                              : AnalogSupply::Off};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
