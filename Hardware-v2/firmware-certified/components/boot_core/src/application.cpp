// uses-cert: stamp-file GOLD 5B1D-9DB3-F500-C988
/// @file
/// Start order of the boot path, in the order the boot must follow.

#include "boot/application.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

namespace {

/// Collaborators the confirm cycle needs, taken from the application's.
// uses-cert: stamp GOLD 717D-1B80-82F8-1304
ConfirmSources confirmSourcesOf(const Services& services) noexcept
{
    return ConfirmSources{services.health, services.selfTest,
                          services.recovery.control, services.conditions};
}

/// Finds the safe image and asks to boot it; Continued where there is none.
// uses-cert: stamp GOLD 6936-D233-20CB-7FA0
std::expected<StartOutcome, BootError> chooseSafeImage(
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

/// The same, with the slot taken first: the installer cannot erase what is
/// being chosen. It stays taken only once the restart is asked.
// uses-cert: stamp GOLD 31DB-C455-EF50-D69D
std::expected<StartOutcome, BootError> requestSafeImage(
    const RecoveryServices& recovery)
{
    if (!recovery.safeSlot.claim(SafeSlotUse::Boot)) {
        return std::unexpected(BootError::SafeSlotBusy);
    }
    const auto chosen = chooseSafeImage(recovery);
    if (chosen != StartOutcome::SafeRequested) {
        recovery.safeSlot.release(SafeSlotUse::Boot);
    }
    return chosen;
}

}  // namespace

// uses-cert: stamp GOLD 41B3-C7C4-6AAD-8035
Application::Application(Services services) noexcept
    : services_(services),
      timeline_(kRecoveryWindow, kRecoveryHold),
      confirm_(confirmSourcesOf(services), kConfirmAnalogWindow)
{
}

// uses-cert: stamp GOLD D203-0ED3-7D39-8894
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

// uses-cert: stamp GOLD A958-2A83-FB14-250E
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
// uses-cert: stamp GOLD 5F9D-149F-94A1-C83C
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

// uses-cert: stamp GOLD 60D2-9C11-73E4-FC61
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

// uses-cert: stamp GOLD 5AC4-5D50-7B60-84F5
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
// uses-cert: stamp GOLD 24FA-43E1-017D-6A6C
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

// uses-cert: stamp GOLD B127-CC4C-433A-45A8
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

// uses-cert: stamp GOLD F106-06F7-33C4-3EB4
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
// uses-cert: stamp GOLD E990-BCA8-C9DC-8D61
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
// uses-cert: stamp GOLD A58C-1368-FA00-A794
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
// uses-cert: stamp GOLD 4D7B-8A91-F7DE-BFFC
void Application::enterMinimalMode()
{
    outcome_ = StartOutcome::MinimalMode;
    services_.recovery.safeReturn.set(SafeReturnStatus::MinimalMode);
}

}  // namespace boot
