// uses-cert: stamp-file GOLD 72E2-3A5D-74C8-660B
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

// uses-cert: stamp GOLD 17A3-0360-F42A-8DAB
RadioService::RadioService(const RadioParts& parts)
    : analog_(parts.analog),
      alive_(parts.alive),
      box_(inspectOnce(parts.flash)),
      runner_(parts, box_),
      powerCycles_(parts.analog.powerCycles())
{
    publish();
}

// uses-cert: stamp GOLD CC27-98FB-3EB5-528A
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

// uses-cert: stamp GOLD 250B-E14A-F07B-ADD6
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD A69D-4D82-FDBF-38A7
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 3F14-BE17-AB6D-4194
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD 1F20-B49E-2E3C-7D74
RadioStatus RadioService::gated(const RadioCommand& command)
{
    if (analog_.analogOn() ||
        std::holds_alternative<command::Shutdown>(command)) {
        return runner_.run(command);
    }
    // AnalogOff is the answer to give: a reset line that fails as well
    // changes nothing for the caller.
    static_cast<void>(runner_.run(command::Shutdown{}));
    return std::unexpected(RadioError::AnalogOff);
}

// uses-cert: stamp GOLD 9F3B-B369-B02F-D731
void RadioService::forgetAfterPowerCycle()
{
    const std::uint32_t now = analog_.powerCycles();
    if (now == powerCycles_) {
        return;
    }
    powerCycles_ = now;
    // The state is forgotten even when the reset line fails; the command
    // that follows reports its own outcome.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD 47C4-6C7F-D37F-169E
void RadioService::publish()
{
    RadioHealth readings{.analog = analog_.analogOn()};
    runner_.addReadings(readings);
    box_.publish(readings);
}

}  // namespace radio
