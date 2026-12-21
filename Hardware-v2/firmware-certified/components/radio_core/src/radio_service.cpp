// uses-cert: stamp-file GOLD 9002-CF56-1DF9-AF4F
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

// uses-cert: stamp GOLD D50F-0EA5-3D06-329A
RadioService::RadioService(const RadioParts& parts)
    : analog_(parts.analog),
      alive_(parts.alive),
      box_(inspectOnce(parts.flash)),
      runner_(parts, box_.storeReport()),
      powerCycles_(parts.analog.powerCycles())
{
    publish();
}

// uses-cert: stamp GOLD 829A-A326-B93B-2C2E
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

// uses-cert: stamp GOLD ED7D-51A6-5E45-752B
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD 0D28-E275-D7C1-AF52
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 8D6A-4130-8683-28AC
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

// uses-cert: stamp GOLD BC58-6136-F209-C603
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

// uses-cert: stamp GOLD 2650-D52A-E8E7-4CB4
void RadioService::publish()
{
    RadioHealth readings{.analog = analog_.analogOn()};
    runner_.addReadings(readings);
    box_.publish(readings);
}

}  // namespace radio
