// uses-cert: stamp-file GOLD F20F-1DE6-3A29-A386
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

// uses-cert: stamp GOLD D7C0-ABAC-3E85-786C
Application::Application(Services services) noexcept
    : services_(services),
      timeline_(kRecoveryWindowMs, kRecoveryHoldMs),
      confirm_(confirmSourcesOf(services), kStabilityWindowMs)
{
}

// uses-cert: stamp GOLD 5F7D-2DC6-C08B-5E9C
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
    return startNetworkOrSafe();
}

// uses-cert: stamp GOLD 4493-26F2-4F7C-ED45
std::expected<void, BootError> Application::confirmTick(std::uint32_t nowMs)
{
    return confirm_.step(nowMs);
}

// uses-cert: stamp GOLD 8274-9D31-E8FB-E12D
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

// uses-cert: stamp GOLD FA3A-120B-9D7B-1261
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

/// A server that cannot start leaves the board unreachable, so the start asks
/// for the safe image. Where there is none to go to, the boot goes on and the
/// self-test of the server fails the image at its window.
// uses-cert: stamp GOLD 7B67-F4B2-E636-0EC0
std::expected<StartOutcome, BootError> Application::startNetworkOrSafe()
{
    const auto network = startNetwork();
    if (network) {
        return network;
    }
    return goToSafe();
}

// uses-cert: stamp GOLD 4BD6-B2D4-3585-1E5A
std::expected<StartOutcome, BootError> Application::startNetwork()
{
    const auto stack = services_.network.stack.start();
    if (!stack) {
        return std::unexpected(stack.error());
    }
    connectWifi();
    const auto started = services_.network.http.start();
    if (!started) {
        return std::unexpected(started.error());
    }
    return StartOutcome::Continued;
}

// uses-cert: stamp GOLD CBD6-35E3-436C-A635
void Application::connectWifi()
{
    const auto credentials = services_.network.credentials.read();
    if (!credentials) {
        return;
    }
    static_cast<void>(services_.network.wifi.connect(*credentials));
}

}  // namespace boot
