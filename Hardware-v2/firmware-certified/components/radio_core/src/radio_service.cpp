// uses-cert: stamp-file GOLD 1CDF-0EC5-3329-38E6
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

// uses-cert: stamp GOLD F896-2C77-FC3A-4AAA
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      crystal_(parts.crystal),
      box_(inspectOnce(parts.flash)),
      runner_(parts, box_)
{
    publish();
}

// uses-cert: stamp GOLD 4E95-93AE-04BD-2FE9
CommandStatus RadioService::handle(const RadioCommand& command)
{
    forgetAfterPowerCycle();
    const RadioStatus outcome = gated(command);
    forgetUnreachableChip(outcome);
    // A refresh that works says nothing about the command that failed.
    if (std::holds_alternative<command::Refresh>(command)) {
        box_.noteFailure(outcome);
    } else {
        box_.record(outcome);
    }
    publish();
    alive_.beat();
    return {outcome, box_.health()};
}

// uses-cert: stamp GOLD 1F99-052C-7CFE-FCFF
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD B5A1-850C-3CC5-7735
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 107E-F750-199E-5D9F
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD 4F36-B6CF-ADD2-72DE
RadioStatus RadioService::gated(const RadioCommand& command)
{
    if (std::holds_alternative<command::Shutdown>(command)) {
        return runner_.run(command);
    }
    if (window_.isUsable()) {
        const RadioStatus outcome = runner_.run(command);
        // Read again: a drop during the command leaves nothing to trust,
        // not even a success.
        if (window_.isUsable()) {
            return outcome;
        }
    }
    forgetChip();
    return std::unexpected(RadioError::AnalogOff);
}

// uses-cert: stamp GOLD 60EE-529A-9ACF-B059
void RadioService::forgetAfterPowerCycle()
{
    if (!window_.isCurrent()) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD 21D5-F060-7CCE-AB4C
void RadioService::forgetChip()
{
    window_.open();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD D475-57BE-DE55-CE36
void RadioService::forgetUnreachableChip(const RadioStatus& outcome)
{
    RadioHealth readings{};
    runner_.addReadings(readings);
    // A boot that failed already holds the chip in reset and keeps the band
    // it was asked for.
    if (isUnreachable(outcome) && readings.chip.booted) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD 33CB-3F21-DF22-B644
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn()};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
