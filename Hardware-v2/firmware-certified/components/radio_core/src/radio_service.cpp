// uses-cert: stamp-file GOLD AE4B-BE26-CB3C-7FCD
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

// uses-cert: stamp GOLD 237F-5145-3A00-67AB
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      box_(inspectOnce(parts.flash)),
      runner_(parts, box_)
{
    publish();
}

// uses-cert: stamp GOLD 1480-3B2D-3C34-D879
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

// uses-cert: stamp GOLD B384-BFA7-5809-0A7B
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD 5CCD-1772-0D10-C53C
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 05C5-29FE-C367-8C7E
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD B422-B9BE-9C82-EA10
RadioStatus RadioService::gated(const RadioCommand& command)
{
    if (std::holds_alternative<command::Shutdown>(command)) {
        return runner_.run(command);
    }
    if (!window_.isUsable()) {
        // AnalogOff is the answer to give: a reset line that fails as well
        // changes nothing for the caller.
        static_cast<void>(runner_.run(command::Shutdown{}));
        return std::unexpected(RadioError::AnalogOff);
    }
    const RadioStatus outcome = runner_.run(command);
    // A refusal of the gates reads as a failed line or bus: say why.
    if (!outcome && !window_.isUsable()) {
        return std::unexpected(RadioError::AnalogOff);
    }
    return outcome;
}

// uses-cert: stamp GOLD 92E6-7B5E-CBC3-AA34
void RadioService::forgetAfterPowerCycle()
{
    if (window_.isCurrent()) {
        return;
    }
    window_.open();
    // The state is forgotten even when the reset line fails; the command
    // that follows reports its own outcome.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD 84CF-AA62-F563-E4B6
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn()};
    runner_.addReadings(readings);
    box_.publish(readings);
}

}  // namespace radio
