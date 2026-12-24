// uses-cert: stamp-file GOLD 968C-CC55-D548-0CF3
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

// uses-cert: stamp GOLD C2A2-1095-EE29-3844
Application::Application(Services services) noexcept
    : services_(services),
      timeline_(kRecoveryWindow, kRecoveryHold),
      confirm_(confirmSourcesOf(services), kConfirmAnalogWindow)
{
}

// uses-cert: stamp GOLD AB10-4D94-4042-3424
std::expected<StartOutcome, BootError> Application::startOrder()
{
    services_.guard.recordBoot();
    const BrownoutSources& drops = services_.recovery.brownouts;
    drops.tally.recordBoot(drops.resets, drops.log);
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

// uses-cert: stamp GOLD 3727-76E9-5786-F45D
std::expected<void, BootError> Application::confirmTick(
    core::Instant<core::ms> now)
{
    if (outcome_ == StartOutcome::MinimalMode) {
        return {};
    }
    markStability(now);
    const auto stepped = confirm_.step(now);
    const auto supervised = superviseAccess(now);
    return stepped ? supervised : stepped;
}

/// The guard measures that the boot holds, not that the image is good: the
/// count is cleared whatever the confirmation does. A write that fails is
/// tried again at every tick.
// uses-cert: stamp GOLD 130E-154C-C88A-7656
void Application::markStability(core::Instant<core::ms> now)
{
    StabilityRecord& stability = services_.conditions.stability;
    if (stability.write() == StableWrite::Recorded
        || now.fromOrigin()
               < core::convertTo<core::ms>(kGuardStableUptime)) {
        return;
    }
    const auto cleared = services_.guard.onStable();
    stability.record(cleared ? StableWrite::Recorded : StableWrite::Failed);
}

// uses-cert: stamp GOLD F16D-B839-0264-EE30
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

// uses-cert: stamp GOLD 429E-1E06-96FE-8D91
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
// uses-cert: stamp GOLD 017B-C181-C2E4-C30A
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

// uses-cert: stamp GOLD 5DE9-BCC5-9241-92BD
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

// uses-cert: stamp GOLD C454-04FC-85B0-025A
void Application::connectWifi()
{
    const auto credentials = services_.network.credentials.read();
    if (!credentials) {
        services_.network.presence.set(CredentialPresence::Missing);
        return;
    }
    static_cast<void>(services_.network.wifi.connect(*credentials));
}

/// The verdict is acted on until the safe slot has been asked for, or found
/// missing, once. A failure is tried again at the next period.
// uses-cert: stamp GOLD 38B2-35FD-6C21-D92D
std::expected<void, BootError> Application::superviseAccess(
    core::Instant<core::ms> now)
{
    if (leftForSafe_) {
        return {};
    }
    const NetworkReach reach = services_.network.wifi.isConnected()
                                   ? NetworkReach::Online
                                   : NetworkReach::Offline;
    noAccess_.observe(reach, services_.waysIn, now);
    if (noAccess_.verdict() == NoAccessVerdict::Stay) {
        return {};
    }
    return goToSafe().transform(
        [this](StartOutcome) { leftForSafe_ = true; });
}

/// The failed boot is counted before the restart, which the next boot sees
/// as a normal one; at the limit there is no restart.
// uses-cert: stamp GOLD 2712-210B-06D3-1CF8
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
// uses-cert: stamp GOLD 3D8F-AB1D-1759-5685
void Application::enterMinimalMode()
{
    outcome_ = StartOutcome::MinimalMode;
    services_.recovery.safeReturn.set(SafeReturnStatus::MinimalMode);
}

}  // namespace boot
