// uses-cert: stamp-file GOLD 2E07-8955-E188-CD89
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

// uses-cert: stamp GOLD 7D97-DC84-3ECA-C5C2
Application::Application(Services services) noexcept
    : services_(services),
      timeline_(kRecoveryWindow, kRecoveryHold),
      confirm_(confirmSourcesOf(services), kStabilityWindow)
{
}

// uses-cert: stamp GOLD 8803-0383-4532-DA35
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
    return startNetworkOrSafe();
}

// uses-cert: stamp GOLD 70E7-7DBE-0DF3-0105
std::expected<void, BootError> Application::confirmTick(
    core::Instant<core::ms> now)
{
    const auto stepped = confirm_.step(now);
    const auto supervised = superviseCredentials(now);
    return stepped ? supervised : stepped;
}

// uses-cert: stamp GOLD 9EE3-474B-A00C-1EED
bool Application::runRecoveryWindow()
{
    for (core::Delay<core::ms> elapsed{0}; elapsed < kRecoverySamplingLimit;
         elapsed = elapsed + kButtonPoll) {
        timeline_.sample(elapsed, services_.recovery.button.read());
        if (timeline_.action() != ButtonAction::Waiting) {
            break;
        }
        services_.recovery.delay.wait(kButtonPoll);
    }
    return timeline_.action() == ButtonAction::GoToSafe;
}

// uses-cert: stamp GOLD D2A6-95B4-ECD9-EA98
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
/// self-test of the server fails the image at its window.
// uses-cert: stamp GOLD 3F40-E8EC-749B-D911
std::expected<StartOutcome, BootError> Application::startNetworkOrSafe()
{
    const auto network = startNetwork();
    if (network) {
        return network;
    }
    return goToSafe();
}

// uses-cert: stamp GOLD 0244-F7D5-3B91-C9C2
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

// uses-cert: stamp GOLD 6571-04F1-F8E9-AEF6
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
// uses-cert: stamp GOLD CD4D-0F3F-AE0E-EDEA
std::expected<void, BootError> Application::superviseCredentials(
    core::Instant<core::ms> now)
{
    const CredentialPresence presence = services_.network.presence.get();
    if (leftForSafe_ || presence == CredentialPresence::Present) {
        return {};
    }
    noCredentials_.observe(presence, services_.health.report().radio.ble,
                           now);
    if (noCredentials_.verdict() == NoCredentialsVerdict::Stay) {
        return {};
    }
    return goToSafe().transform(
        [this](StartOutcome) { leftForSafe_ = true; });
}

}  // namespace boot
