// uses-cert: stamp-file GOLD 67D2-EACF-570C-E998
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

// uses-cert: stamp GOLD 8F26-CA4F-D3A4-8275
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      box_(inspectOnce(parts.flash)),
      runner_(parts, box_)
{
    publish();
}

// uses-cert: stamp GOLD 74D7-4FF3-93C5-C16A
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

// uses-cert: stamp GOLD A037-0779-33CD-03E5
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD 6D94-EAA0-E638-E85E
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 95DD-06B5-CC55-FB3A
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD C9AF-15ED-6D24-D96D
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

// uses-cert: stamp GOLD C70F-47F7-1C0E-5CAC
void RadioService::forgetAfterPowerCycle()
{
    if (!window_.isCurrent()) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD B35A-3A8F-3511-44F4
void RadioService::forgetChip()
{
    window_.open();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD B29C-B163-0FAF-15F1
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

// uses-cert: stamp GOLD 07A5-FAC7-724A-8E23
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn()};
    runner_.addReadings(readings);
    box_.publish(readings);
}

}  // namespace radio
