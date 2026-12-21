// uses-cert: stamp-file GOLD B1DA-DABC-8DA2-E1C0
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

/// The store, checked through a buffer on the stack.
// uses-cert: stamp GOLD 4A8E-2399-F372-001C
StoreReport inspectOnce(const IFlashReader& flash)
{
    std::array<std::uint8_t, kStoreScratchBytes> scratch{};
    return inspectStore(flash, scratch);
}

}  // namespace

// uses-cert: stamp GOLD A35D-8D1B-3412-D692
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      box_(inspectOnce(parts.flash)),
      runner_(parts, box_)
{
    publish();
}

// uses-cert: stamp GOLD 7D26-E37F-77A4-8534
CommandStatus RadioService::handle(const RadioCommand& command)
{
    forgetAfterPowerCycle();
    const RadioStatus outcome = gated(command);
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

// uses-cert: stamp GOLD 45A4-6F8E-7E07-C670
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD 9E89-51FB-2CE1-92FF
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD B2EA-A7F8-AFAB-B8B1
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD 3641-31FF-0D6E-92AB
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

// uses-cert: stamp GOLD A043-2750-26C0-F1B2
void RadioService::forgetAfterPowerCycle()
{
    if (!window_.isCurrent()) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD BA2F-963D-D7E4-F3AE
void RadioService::forgetChip()
{
    window_.open();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD D8DF-9B52-0D03-9747
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn()};
    runner_.addReadings(readings);
    box_.publish(readings);
}

}  // namespace radio
