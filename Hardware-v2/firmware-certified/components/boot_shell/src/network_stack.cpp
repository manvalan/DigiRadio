// uses-cert: stamp-file GOLD 2A39-B40C-2C33-EA10
/// @file
/// Network stack: the event loop first, then the netif, each on its own.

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

// uses-cert: stamp GOLD E323-ABBC-CF10-5AAB
NetworkStack::NetworkStack(IEspNetifApi& api) noexcept : api_(api) {}

// uses-cert: stamp GOLD 97AF-A9AC-BD88-3243
std::expected<void, boot::BootError> NetworkStack::start()
{
    if (!loopReady_) {
        loopReady_ = stepOutcome(api_.createEventLoop()).has_value();
    }
    if (!netifReady_) {
        netifReady_ = stepOutcome(api_.initNetif()).has_value();
    }
    if (loopReady_ && netifReady_) {
        return {};
    }
    return std::unexpected(boot::BootError::NetworkStackFailed);
}

// uses-cert: stamp GOLD 1F4E-B26F-C992-AC64
bool NetworkStack::eventLoopReady() const noexcept
{
    return loopReady_;
}

}  // namespace boot_shell
