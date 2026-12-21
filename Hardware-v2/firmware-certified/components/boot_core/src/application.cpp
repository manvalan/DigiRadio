// uses-cert: stamp-file GOLD 2DF8-15C6-9176-DD12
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

// uses-cert: stamp GOLD C274-7EEC-15D1-092A
Application::Application(Services services) noexcept
    : services_(services),
      timeline_(kRecoveryWindowMs, kRecoveryHoldMs),
      confirm_(confirmSourcesOf(services), kStabilityWindowMs)
{
}

// uses-cert: stamp GOLD BF29-D059-7CAD-3AE2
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

// uses-cert: stamp GOLD D78C-E4BA-5BD9-F855
std::expected<void, BootError> Application::confirmTick(std::uint32_t nowMs)
{
    const auto stepped = confirm_.step(nowMs);
    const auto supervised = superviseCredentials(nowMs);
    return stepped ? supervised : stepped;
}

// uses-cert: stamp GOLD 8959-2E05-A6CE-EE6C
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

// uses-cert: stamp GOLD B57D-A161-4458-775A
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
// uses-cert: stamp GOLD 530F-5402-9E05-F6C9
std::expected<StartOutcome, BootError> Application::startNetworkOrSafe()
{
    const auto network = startNetwork();
    if (network) {
        return network;
    }
    return goToSafe();
}

// uses-cert: stamp GOLD 9EB4-9381-6EDB-B72E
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

// uses-cert: stamp GOLD 9B7A-5BD5-F0BB-AA8F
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
// uses-cert: stamp GOLD B3ED-FF92-30AC-37C6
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

}  // namespace boot
