// uses-cert: stamp-file GOLD CACA-8BA9-43AD-7CBA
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

// uses-cert: stamp GOLD 529E-5D26-515C-6B86
RadioService::RadioService(const RadioParts& parts)
    : analog_(parts.analog),
      alive_(parts.alive),
      box_(inspectOnce(parts.flash)),
      runner_(parts, box_.storeState())
{
    publish();
}

// uses-cert: stamp GOLD 1C06-5254-4A99-A1BE
CommandStatus RadioService::handle(const RadioCommand& command)
{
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

// uses-cert: stamp GOLD A062-B47B-739A-9502
std::optional<ServiceList> RadioService::services() const noexcept
{
    return runner_.services();
}

// uses-cert: stamp GOLD ECB1-8585-92CD-29A1
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 7947-944E-8612-2FA0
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

// uses-cert: stamp GOLD A499-A7B9-83F4-8886
void RadioService::publish()
{
    RadioHealth readings{.analog = analog_.analogOn()};
    runner_.addReadings(readings);
    box_.publish(readings);
}

}  // namespace radio
