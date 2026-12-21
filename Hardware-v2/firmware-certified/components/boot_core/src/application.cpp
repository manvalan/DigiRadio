// uses-cert: stamp-file GOLD B116-CB68-2323-5B66
/// @file
/// Start order of the boot path, in the order the boot must follow.

#include "boot/application.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

namespace {

/// Collaborators the confirm cycle needs, taken from the application's.
// uses-cert: stamp GOLD 6000-9266-B201-D21C
ConfirmSources confirmSourcesOf(const Services& services) noexcept
{
    return ConfirmSources{services.health, services.selfTest,
                          services.recovery.control, services.guard};
}

}  // namespace

// uses-cert: stamp GOLD C7E6-FA57-73F6-F84D
Application::Application(Services services) noexcept
    : services_(services),
      timeline_(kRecoveryWindowMs, kRecoveryHoldMs),
      confirm_(confirmSourcesOf(services), kStabilityWindowMs)
{
}

// uses-cert: stamp GOLD D878-2FB1-74C0-1860
std::expected<StartOutcome, BootError> Application::startOrder()
{
    services_.guard.recordBoot();
    const bool buttonAsksSafe = runRecoveryWindow();
    const bool guardAsksSafe =
        services_.guard.action() == GuardAction::GoToSafe;
    if (buttonAsksSafe || guardAsksSafe) {
        const auto outcome = goToSafe();
        if (!outcome || *outcome == StartOutcome::SafeRequested) {
            return outcome;
        }
    }
    return startNetwork();
}

// uses-cert: stamp GOLD 031B-45BB-8F50-D6DE
std::expected<void, BootError> Application::confirmTick(std::uint32_t nowMs)
{
    return confirm_.step(nowMs);
}

// uses-cert: stamp GOLD F20E-6629-2174-04B4
bool Application::runRecoveryWindow()
{
    for (std::uint32_t elapsed = 0; elapsed < kRecoveryWindowMs;
         elapsed += kButtonPollMs) {
        timeline_.sample(elapsed, services_.recovery.button.read());
        if (timeline_.action() == ButtonAction::GoToSafe) {
            return true;
        }
        services_.recovery.delay.waitMs(kButtonPollMs);
    }
    return false;
}

// uses-cert: stamp GOLD 29E8-D495-7815-BE13
std::expected<StartOutcome, BootError> Application::goToSafe()
{
    const auto safe = findRestorableSafeSlot(services_.recovery.slots);
    if (!safe) {
        return std::unexpected(safe.error());
    }
    if (!safe->has_value()) {
        return StartOutcome::Continued;
    }
    const auto booted =
        bootIntoSlot(services_.recovery.control, safe->value());
    if (!booted) {
        return std::unexpected(booted.error());
    }
    return StartOutcome::SafeRequested;
}

// uses-cert: stamp GOLD 34BB-71FE-8F09-3A7B
std::expected<StartOutcome, BootError> Application::startNetwork()
{
    connectWifi();
    const auto started = services_.network.http.start();
    if (!started) {
        return std::unexpected(started.error());
    }
    return StartOutcome::Continued;
}

// uses-cert: stamp GOLD FB62-74C3-5589-2765
void Application::connectWifi()
{
    const auto credentials = services_.network.credentials.read();
    if (!credentials) {
        return;
    }
    static_cast<void>(services_.network.wifi.connect(*credentials));
}

}  // namespace boot
