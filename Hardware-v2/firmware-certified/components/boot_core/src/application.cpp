// uses-cert: stamp-file GOLD 4CD5-7F83-C372-7945
/// @file
/// Start order of the boot path, in the order the boot must follow.

#include "boot/application.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"
#include "boot/trial_snapshot.hpp"

namespace boot {

namespace {

/// Collaborators the confirm cycle needs, taken from the application's.
// uses-cert: stamp GOLD C03B-CD78-4478-254D
ConfirmSources confirmSourcesOf(const Services& services) noexcept
{
    return ConfirmSources{services.health, services.selfTest,
                          services.recovery.control, services.conditions,
                          services.recovery.safeWay.note};
}

/// Only a confirmed image is trusted to stay without a way in; an image on
/// trial, or in a state that cannot be told, is not.
// uses-cert: stamp GOLD 0D0D-2426-2236-3412
ImageTrust trustOf(ConfirmStage stage) noexcept
{
    return stage == ConfirmStage::Confirmed ? ImageTrust::Confirmed
                                            : ImageTrust::OnTrial;
}

/// Why the guard sends this boot to the safe image.
// uses-cert: stamp GOLD 6B55-E051-04EE-3EB4
SafeSwitchReason guardReason(const BootLoopGuard& guard) noexcept
{
    const auto history = guard.historyError();
    if (!history && history.error() == HistoryError::ReadFailed) {
        return SafeSwitchReason::GuardUnreadable;
    }
    return SafeSwitchReason::AbnormalResets;
}

/// Finds the safe image and asks to boot it; Continued where there is none.
// uses-cert: stamp GOLD 96F0-D3A6-5604-0988
std::expected<StartOutcome, BootError> chooseSafeImage(
    const RecoveryServices& recovery, SafeSwitchReason reason)
{
    const auto safe = findRestorableSafeSlot(recovery.slots);
    if (!safe) {
        return std::unexpected(safe.error());
    }
    if (!safe->has_value()) {
        return StartOutcome::Continued;
    }
    const auto booted = bootIntoSafeSlot(
        recovery.control, recovery.safeWay.note, {safe->value(), reason});
    if (!booted) {
        return std::unexpected(booted.error());
    }
    return StartOutcome::SafeRequested;
}

/// The same, with the slot taken first: the installer cannot erase what is
/// being chosen. It stays taken only once the restart is asked.
// uses-cert: stamp GOLD B06E-7D82-AB29-57FD
std::expected<StartOutcome, BootError> requestSafeImage(
    const RecoveryServices& recovery, SafeSwitchReason reason)
{
    if (!recovery.safeWay.arbiter.claim(SafeSlotUse::Boot)) {
        return std::unexpected(BootError::SafeSlotBusy);
    }
    const auto chosen = chooseSafeImage(recovery, reason);
    if (chosen != StartOutcome::SafeRequested) {
        recovery.safeWay.arbiter.release(SafeSlotUse::Boot);
    }
    return chosen;
}

}  // namespace

// uses-cert: stamp GOLD 3E47-BFA5-511E-4F7C
Application::Application(Services services) noexcept
    : services_(services),
      timeline_(kRecoveryWindow, kRecoveryHold),
      confirm_(confirmSourcesOf(services), kConfirmAnalogWindow)
{
}

// uses-cert: stamp GOLD BC48-ED6A-30B5-91A0
std::expected<StartOutcome, BootError> Application::startOrder()
{
    services_.guard.recordBoot();
    const BrownoutSources& drops = services_.recovery.brownouts;
    drops.tally.recordBoot(drops.resets, drops.log);
    const bool buttonAsksSafe = runRecoveryWindow();
    const bool guardAsksSafe =
        services_.guard.action() == GuardAction::GoToSafe;
    const SafeSwitchReason why = buttonAsksSafe
                                     ? SafeSwitchReason::BootButton
                                     : guardReason(services_.guard);
    if ((buttonAsksSafe || guardAsksSafe) &&
        goToSafe(why) == StartOutcome::SafeRequested) {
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

// uses-cert: stamp GOLD 6EC2-65EB-5008-9591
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
// uses-cert: stamp GOLD 0FC3-F2F6-03D1-64CD
void Application::markStability(core::Instant<core::ms> now)
{
    StabilityRecord& stability = services_.conditions.stability;
    if (stability.write() == StableWrite::Recorded
        || now.fromOrigin()
               < core::convertTo<core::ms>(stableUptimeFor(
                   services_.conditions.progress.window()))) {
        return;
    }
    const auto cleared = services_.guard.onStable();
    stability.record(cleared ? StableWrite::Recorded : StableWrite::Failed);
}

// uses-cert: stamp GOLD 496F-BAC6-FFFE-B344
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

// uses-cert: stamp GOLD 8CC7-AC15-B04D-F9FD
std::expected<StartOutcome, BootError> Application::goToSafe(
    SafeSwitchReason reason)
{
    const auto requested = requestSafeImage(services_.recovery, reason);
    if (!requested) {
        services_.recovery.safeReturn.set(SafeReturnStatus::Failed);
    }
    return requested;
}

/// A server that cannot start leaves the board unreachable, so the start asks
/// for the safe image. Where there is none to go to, the boot goes on and the
/// self-test of the server fails the image at its window.
// uses-cert: stamp GOLD 47A0-2879-E87E-3C9E
std::expected<StartOutcome, BootError> Application::startNetworkOrSafe()
{
    const auto network = startNetwork();
    if (network) {
        return network;
    }
    const auto safe = goToSafe(SafeSwitchReason::NetworkStack);
    if (safe) {
        return safe;
    }
    return restartOrStay(safe.error());
}

// uses-cert: stamp GOLD 6D4D-7D43-AEBC-23A1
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

// uses-cert: stamp GOLD D5B4-5DEC-223E-331B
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
// uses-cert: stamp GOLD 2065-2230-3578-10CF
std::expected<void, BootError> Application::superviseAccess(
    core::Instant<core::ms> now)
{
    if (leftForSafe_) {
        return {};
    }
    const NetworkReach reach = services_.network.wifi.isConnected()
                                   ? NetworkReach::Online
                                   : NetworkReach::Offline;
    const ImageTrust trust = trustOf(services_.conditions.progress.stage());
    noAccess_.observe(reach, trust, services_.waysIn, now);
    if (noAccess_.verdict() == NoAccessVerdict::Stay) {
        return {};
    }
    return goToSafe(SafeSwitchReason::NoAccessPath).transform(
        [this](StartOutcome) { leftForSafe_ = true; });
}

/// The failed boot is counted before the restart, which the next boot sees
/// as a normal one; at the limit there is no restart.
// uses-cert: stamp GOLD D3DF-7CF0-A6B9-BC4E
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
// uses-cert: stamp GOLD 11EF-44C8-96D2-1711
void Application::enterMinimalMode()
{
    outcome_ = StartOutcome::MinimalMode;
    services_.recovery.safeReturn.set(SafeReturnStatus::MinimalMode);
}

}  // namespace boot
