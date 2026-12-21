// uses-cert: stamp-file GOLD 9BB8-EF32-A289-05D6
/// @file
/// Network stack: the netif first, then the event loop.

#include "boot_shell/network_stack.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

namespace {

/// The outcome of one start step: a step already done is a success.
// uses-cert: stamp GOLD C00B-8469-9A09-72E6
std::expected<void, boot::BootError> stepOutcome(EspResult<void> step) noexcept
{
    if (step || step.error() == kEspErrInvalidState) {
        return {};
    }
    return std::unexpected(boot::BootError::NetworkStackFailed);
}

}  // namespace

// uses-cert: stamp GOLD 4857-540B-561A-5B1D
NetworkStack::NetworkStack(IEspNetifApi& api) noexcept : api_(api) {}

// uses-cert: stamp GOLD 95EA-4712-58FE-FB2D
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
