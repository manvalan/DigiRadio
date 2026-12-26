// uses-cert: stamp-file GOLD 03B1-D09B-DEE6-7E6D
/// @file
/// Start order of the boot path: wiring of the collaborators, no decisions
/// of its own beyond the order in which they are asked.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_control.hpp"
#include "boot/boot_error.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/brownout_tally.hpp"
#include "boot/button.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/delay.hpp"
#include "boot/health_source.hpp"
#include "boot/network_start.hpp"
#include "boot/no_access_path_policy.hpp"
#include "boot/recovery_button_timeline.hpp"
#include "boot/safe_return_status.hpp"
#include "boot/safe_switch.hpp"
#include "boot/self_test_source.hpp"
#include "boot/slot_table.hpp"

namespace boot {

/// What the start order ended with: the normal boot, a restart into the safe
/// image that has already been requested, or the minimal mode, in which the
/// board stays up without confirming the image and never restarts by itself.
enum class StartOutcome { Continued, SafeRequested, MinimalMode };

/// Collaborators of the recovery window and of the boot decision to safe.
// uses-cert: stamp GOLD 4CE4-B5C2-D378-C1D4
struct RecoveryServices {
    /// BOOT button sampled during the window.
    IButton& button;
    /// Wait between two samples.
    IDelay& delay;
    /// Slot table, to find the safe image.
    ISlotTable& slots;
    /// Control that selects the slot and restarts the board.
    IBootControl& control;
    /// Where a failed return to the safe image is published.
    SafeReturnStatusCell& safeReturn;
    /// Count of the boots that followed a brownout, shown by the health card.
    BrownoutSources brownouts;
    /// What a way into the safe slot takes and notes.
    SafeSlotWay safeWay;
};

/// Every collaborator of the boot path, passed as one object.
// uses-cert: stamp GOLD C730-9E6B-5DF4-715D
struct Services {
    /// Guard that counts abnormal resets and decides the safe image.
    BootLoopGuard& guard;
    /// Collaborators of the recovery window.
    RecoveryServices recovery;
    /// Collaborators of the network start.
    NetworkServices network;
    /// Read-only health of the board.
    IHealthSource& health;
    /// Read-only self-test checks.
    ISelfTestSource& selfTest;
    /// Analog window, consent and stable boot of the confirmation.
    ConfirmConditions conditions;
    /// The BLE password and the access point secret the board holds.
    const IStoredWaysIn& waysIn;
};

/// Runs the start order: record the boot, sample the recovery button, apply
/// the guard, start the stack, connect, serve, start the Wi-Fi task.
/// Confirmation and the retries of the network run later, through
/// confirmTick().
// uses-cert: stamp GOLD BB0B-6AD5-1050-62DF
class Application {
public:
    /// Wires the application to its services.
    explicit Application(Services services) noexcept;

    /// Runs the start order once. Returns SafeRequested when a restart into
    /// the safe image was asked, which ends the start. A confirmed image
    /// whose network cannot start stays and goes on. On trial, with the stack
    /// down and no safe image, it goes on too and the stack is retried. When
    /// the safe image is there but cannot be chosen, a counted restart is
    /// asked and the error is returned; at the limit of the guard,
    /// MinimalMode, where nothing is retried.
    /// Any other end starts the Wi-Fi task once the stack allows it.
    [[nodiscard]] std::expected<StartOutcome, BootError> startOrder();

    /// Gives the guard, the confirm cycle, the rule of the board with no way
    /// in and the retry of the network the instant of the clock, once per
    /// period. In minimal mode it does nothing. A confirmed image, and a
    /// board with a way in, never leave for safe for lack of a network.
    [[nodiscard]] std::expected<void, BootError> confirmTick(
        core::Instant<core::ms> now);

private:
    void markStability(core::Instant<core::ms> now);
    [[nodiscard]] bool runRecoveryWindow();
    [[nodiscard]] std::expected<StartOutcome, BootError> goToSafe(
        SafeSwitchReason reason);
    [[nodiscard]] std::expected<StartOutcome, BootError> decideStart();
    [[nodiscard]] std::expected<StartOutcome, BootError> startNetworkOrSafe();
    [[nodiscard]] std::expected<StartOutcome, BootError> restartOrStay(
        BootError cause);
    void enterMinimalMode();
    [[nodiscard]] std::expected<void, BootError> superviseAccess(
        core::Instant<core::ms> now);

    Services services_;
    NetworkStart network_;
    RecoveryButtonTimeline timeline_;
    ConfirmCycle confirm_;
    NoAccessPathPolicy noAccess_{
        core::Instant<core::ms>{core::Delay<core::ms>{0}}};
    bool leftForSafe_ = false;
    StartOutcome outcome_ = StartOutcome::Continued;
};

}  // namespace boot
