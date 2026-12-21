// uses-cert: stamp-file GOLD 84C6-FA37-9CD4-9189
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

// uses-cert: stamp GOLD 2619-3EB8-6048-23AC
RadioService::RadioService(const RadioParts& parts)
    : analog_(parts.analog),
      alive_(parts.alive),
      box_(inspectOnce(parts.flash)),
      runner_(parts, box_.storeState())
{
    publish();
}

// uses-cert: stamp GOLD 413F-4242-8CE6-0428
CommandStatus RadioService::handle(const RadioCommand& command)
{
    const RadioStatus outcome = gated(command);
    box_.record(outcome);
    publish();
    alive_.beat();
    return {outcome, box_.health()};
}

// uses-cert: stamp GOLD 24DB-DD85-2D9F-BFFC
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 9D0E-F8F9-933F-B440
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

// uses-cert: stamp GOLD E6FB-7EE2-3FE0-47B9
void RadioService::publish()
{
    RadioHealth readings{.analog = analog_.analogOn()};
    runner_.addReadings(readings);
    box_.publish(readings);
}

}  // namespace radio
