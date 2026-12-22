// uses-cert: stamp-file GOLD F058-EE59-2F5E-F32E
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

// uses-cert: stamp GOLD 31DA-8F91-BBD8-C051
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      crystal_(parts.crystal),
      box_(inspectOnce(parts.flash)),
      hardware_(parts, box_),
      runner_(hardware_)
{
    publish();
}

// uses-cert: stamp GOLD ED88-3490-5FCC-D719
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

// uses-cert: stamp GOLD D24B-739E-D48C-1CE5
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD 6454-68A5-FB79-7F89
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD D0BD-AD0B-66DD-95FE
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD 96CE-7514-899A-C5D2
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

// uses-cert: stamp GOLD 6998-C59F-DB9D-0C03
void RadioService::forgetAfterPowerCycle()
{
    if (!window_.isCurrent()) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD 9EA0-886C-4B5B-5667
void RadioService::forgetChip()
{
    window_.open();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD FFF4-F543-61A9-896D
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

// uses-cert: stamp GOLD 57FB-0325-0605-A75C
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn()};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
