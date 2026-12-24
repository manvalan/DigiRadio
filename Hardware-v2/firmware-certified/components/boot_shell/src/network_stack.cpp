// uses-cert: stamp-file GOLD E532-794D-0907-B352
/// @file
/// Network stack: the netif first, then the event loop.

#include "boot_shell/network_stack.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

namespace {

/// The outcome of one start step: a step already done is a success.
// uses-cert: stamp GOLD 9ADA-BA68-5F0E-4F2E
std::expected<void, boot::BootError> stepOutcome(EspResult<void> step) noexcept
{
    if (step || step.error() == kEspErrInvalidState) {
        return {};
    }
    return std::unexpected(boot::BootError::NetworkStackFailed);
}

}  // namespace

// uses-cert: stamp GOLD D665-FA3B-F699-7BA1
NetworkStack::NetworkStack(IEspNetifApi& api) noexcept : api_(api) {}

// uses-cert: stamp GOLD E5DF-91FD-EDB0-2F04
std::expected<void, boot::BootError> NetworkStack::start()
{
    if (started_) {
        return {};
    }
    return stepOutcome(api_.initNetif())
        .and_then([this] { return stepOutcome(api_.createEventLoop()); })
        .transform([this] { started_ = true; });
}

}  // namespace boot_shell
