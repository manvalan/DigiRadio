// uses-cert: stamp-file GOLD 43B5-820A-3AB2-EE6D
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

/// Finds the safe image and asks to boot it; Continued where there is none.
// uses-cert: stamp GOLD 4E4B-5EFD-F2BF-B5C0
std::expected<StartOutcome, BootError> requestSafeImage(
    const RecoveryServices& recovery)
{
    const auto safe = findRestorableSafeSlot(recovery.slots);
    if (!safe) {
        return std::unexpected(safe.error());
    }
    if (!safe->has_value()) {
        return StartOutcome::Continued;
    }
    const auto booted =
        bootIntoSlot(recovery.control, safe->value());
    if (!booted) {
        return std::unexpected(booted.error());
    }
    return StartOutcome::SafeRequested;
}

}  // namespace

// uses-cert: stamp GOLD 001A-BCBD-0DD0-1529
Application::Application(Services services) noexcept
    : services_(services),
      timeline_(kRecoveryWindowMs, kRecoveryHoldMs),
      confirm_(confirmSourcesOf(services), kStabilityWindowMs)
{
}

// uses-cert: stamp GOLD 1480-9E09-18FC-7F57
std::expected<StartOutcome, BootError> Application::startOrder()
{
    services_.guard.recordBoot();
    const bool buttonAsksSafe = runRecoveryWindow();
    const bool guardAsksSafe =
        services_.guard.action() == GuardAction::GoToSafe;
    if ((buttonAsksSafe || guardAsksSafe) &&
        goToSafe() == StartOutcome::SafeRequested) {
        return StartOutcome::SafeRequested;
    }
    if (!guardAsksSafe) {
        return startNetworkOrSafe();
    }
    services_.guard.holdAtLimit();
    enterMinimalMode();
    static_cast<void>(startNetwork());
    return outcome_;
}

// uses-cert: stamp GOLD 2EC7-26F5-2E3E-0846
std::expected<void, BootError> Application::confirmTick(std::uint32_t nowMs)
{
    if (outcome_ == StartOutcome::MinimalMode) {
        return {};
    }
    const auto stepped = confirm_.step(nowMs);
    const auto supervised = superviseCredentials(nowMs);
    return stepped ? supervised : stepped;
}

// uses-cert: stamp GOLD 6887-8FD5-581A-237C
bool Application::runRecoveryWindow()
{
    for (std::uint32_t elapsed = 0; elapsed < kRecoverySamplingLimitMs;
         elapsed += kButtonPollMs) {
        timeline_.sample(elapsed, services_.recovery.button.read());
        if (timeline_.action() != ButtonAction::Waiting) {
            break;
        }
        services_.recovery.delay.waitMs(kButtonPollMs);
    }
    return timeline_.action() == ButtonAction::GoToSafe;
}

// uses-cert: stamp GOLD 64F3-051D-6A93-A1FE
std::expected<StartOutcome, BootError> Application::goToSafe()
{
    const auto requested = requestSafeImage(services_.recovery);
    if (!requested) {
        services_.recovery.safeReturn.set(SafeReturnStatus::Failed);
    }
    return requested;
}

/// A server that cannot start leaves the board unreachable, so the start asks
/// for the safe image. Where there is none to go to, the boot goes on and the
/// self-test of the server fails the image at its window. Where the safe image
/// cannot be had either, the board is restarted or kept up.
// uses-cert: stamp GOLD BE85-D4CA-6FEF-B6D0
std::expected<StartOutcome, BootError> Application::startNetworkOrSafe()
{
    const auto network = startNetwork();
    if (network) {
        return network;
    }
    const auto safe = goToSafe();
    if (safe) {
        return safe;
    }
    return restartOrStay(safe.error());
}

// uses-cert: stamp GOLD 38C3-2E03-311D-9C1A
std::expected<StartOutcome, BootError> Application::startNetwork()
{
    const auto stack = services_.network.stack.start();
    if (!stack) {
        services_.network.stackStatus.set(NetworkStackStatus::Failed);
        return std::unexpected(stack.error());
    }
    connectWifi();
    const auto started = services_.network.http.start();
    if (!started) {
        return std::unexpected(started.error());
    }
    return StartOutcome::Continued;
}

// uses-cert: stamp GOLD B45E-7BF2-DD2F-2F9B
void Application::connectWifi()
{
    const auto credentials = services_.network.credentials.read();
    if (!credentials) {
        services_.network.presence.set(CredentialPresence::Missing);
        return;
    }
    static_cast<void>(services_.network.wifi.connect(*credentials));
}

/// Without credentials the rule looks at the BLE; its verdict is acted on
/// until the safe slot has been asked for, or found missing, once. A failure
/// is tried again at the next period.
// uses-cert: stamp GOLD E76A-275F-39AB-FB2D
std::expected<void, BootError> Application::superviseCredentials(
    std::uint32_t nowMs)
{
    const CredentialPresence presence = services_.network.presence.get();
    if (leftForSafe_ || presence == CredentialPresence::Present) {
        return {};
    }
    noCredentials_.observe(presence, services_.health.report().radio.ble,
                           nowMs);
    if (noCredentials_.verdict() == NoCredentialsVerdict::Stay) {
        return {};
    }
    return goToSafe().transform(
        [this](StartOutcome) { leftForSafe_ = true; });
}

/// The failed boot is counted before the restart, which the next boot sees
/// as a normal one; at the limit there is no restart.
// uses-cert: stamp GOLD 96E7-2C2A-789C-2850
std::expected<StartOutcome, BootError> Application::restartOrStay(
    BootError cause)
{
    services_.guard.recordFailedBoot();
    if (services_.guard.action() == GuardAction::GoToSafe) {
        enterMinimalMode();
        return outcome_;
    }
    services_.recovery.control.restart();
    return std::unexpected(cause);
}

/// From here on confirmTick() does nothing: no confirmation, no rejection and
/// no return to the safe image, so nothing restarts the board by itself.
// uses-cert: stamp GOLD 22DD-E190-E763-8200
void Application::enterMinimalMode()
{
    outcome_ = StartOutcome::MinimalMode;
    services_.recovery.safeReturn.set(SafeReturnStatus::MinimalMode);
}

}  // namespace boot
