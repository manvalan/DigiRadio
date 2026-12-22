// uses-cert: stamp-file GOLD 2713-40F9-E6EC-991D
/// @file
/// Start order of the boot path, in the order the boot must follow.

#include "boot/application.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

namespace {

/// Collaborators the confirm cycle needs, taken from the application's.
// uses-cert: stamp GOLD 5A2D-DEE0-2387-32D7
ConfirmSources confirmSourcesOf(const Services& services) noexcept
{
    return ConfirmSources{services.health, services.selfTest,
                          services.recovery.control, services.conditions};
}

}  // namespace

// uses-cert: stamp GOLD E9EA-7E5F-ABCE-5996
Application::Application(Services services) noexcept
    : services_(services),
      timeline_(kRecoveryWindow, kRecoveryHold),
      confirm_(confirmSourcesOf(services), kConfirmAnalogWindow)
{
}

// uses-cert: stamp GOLD 5F94-6F1B-646A-46EE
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

// uses-cert: stamp GOLD D7D0-EDE7-D2CD-CB59
std::expected<void, BootError> Application::confirmTick(
    core::Instant<core::ms> now)
{
    markStability(now);
    const auto stepped = confirm_.step(now);
    const auto supervised = superviseCredentials(now);
    return stepped ? supervised : stepped;
}

/// The guard measures that the boot holds, not that the image is good: the
/// count is cleared once per boot, whatever the confirmation does.
// uses-cert: stamp GOLD 46C7-A0CC-07E2-24C0
void Application::markStability(core::Instant<core::ms> now)
{
    if (stable_ || now.fromOrigin()
                       < core::convertTo<core::ms>(kGuardStableUptime)) {
        return;
    }
    services_.guard.onStable();
    stable_ = true;
}

// uses-cert: stamp GOLD 5FCC-B880-AFD3-0258
bool Application::runRecoveryWindow()
{
    for (core::Delay<core::ms> elapsed{0}; elapsed < kRecoveryWindow;
         elapsed = elapsed + kButtonPoll) {
        timeline_.sample(elapsed, services_.recovery.button.read());
        if (timeline_.action() == ButtonAction::GoToSafe) {
            return true;
        }
        services_.recovery.delay.wait(kButtonPoll);
    }
    return false;
}

// uses-cert: stamp GOLD 135C-BCCA-9B23-1B13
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
// uses-cert: stamp GOLD DBB5-3FE1-897A-BE4E
std::expected<StartOutcome, BootError> Application::startNetworkOrSafe()
{
    const auto network = startNetwork();
    if (network) {
        return network;
    }
    return goToSafe();
}

// uses-cert: stamp GOLD F6C7-B9B8-B13F-4A97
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

// uses-cert: stamp GOLD 30CF-F0C3-C57D-0D6A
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
// uses-cert: stamp GOLD 3801-3048-7A54-B7BC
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
