// uses-cert: stamp-file GOLD 599B-6C1E-0BFC-AC9A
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
#include "boot/credential_presence.hpp"
#include "boot/delay.hpp"
#include "boot/health_source.hpp"
#include "boot/http_listener.hpp"
#include "boot/network_stack.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/no_access_path_policy.hpp"
#include "boot/recovery_button_timeline.hpp"
#include "boot/safe_return_status.hpp"
#include "boot/safe_switch.hpp"
#include "boot/self_test_source.hpp"
#include "boot/slot_table.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_source.hpp"

namespace boot {

/// What the start order ended with: the normal boot, a restart into the safe
/// image that has already been requested, or the minimal mode, in which the
/// board stays up without confirming the image and never restarts by itself.
enum class StartOutcome { Continued, SafeRequested, MinimalMode };

/// Collaborators of the recovery window and of the boot decision to safe.
// uses-cert: stamp GOLD FB76-BC51-B84B-3EC6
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
    /// Where the reason of a switch to the safe image is noted.
    ISafeSwitchNote& switchNote;
};

/// Collaborators of the network start.
// uses-cert: stamp GOLD A010-D26F-EEA1-4C1F
struct NetworkServices {
    /// TCP/IP stack, started before anything that opens a socket.
    INetworkStack& stack;
    /// Source of the stored home Wi-Fi credentials.
    IWifiCredentialSource& credentials;
    /// Station that joins the network.
    IWifi& wifi;
    /// HTTP server that serves the boot endpoints.
    IHttpListener& http;
    /// Where the start publishes whether it found credentials.
    CredentialPresenceCell& presence;
    /// Where the start publishes a stack that did not start.
    NetworkStackStatusCell& stackStatus;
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
/// the guard, start the stack, connect, serve. Confirmation runs later, through
/// confirmTick().
// uses-cert: stamp GOLD 5AB6-BF5E-43AF-3566
class Application {
public:
    /// Wires the application to its services.
    explicit Application(Services services) noexcept;

    /// Runs the start order once. Returns SafeRequested when a restart into
    /// the safe image was asked, which ends the start. When neither the
    /// network nor the safe image can be had, a counted restart is asked and
    /// the error is returned; at the limit of the guard, MinimalMode.
    [[nodiscard]] std::expected<StartOutcome, BootError> startOrder();

    /// Gives the guard, the confirm cycle and the rule of the board with no
    /// way in the instant of the clock, once per period. In minimal mode it
    /// does nothing. A confirmed image, and a board with a way in, never
    /// leave for safe for lack of a network.
    [[nodiscard]] std::expected<void, BootError> confirmTick(
        core::Instant<core::ms> now);

private:
    void markStability(core::Instant<core::ms> now);
    [[nodiscard]] bool runRecoveryWindow();
    [[nodiscard]] std::expected<StartOutcome, BootError> goToSafe(
        SafeSwitchReason reason);
    [[nodiscard]] std::expected<StartOutcome, BootError> startNetwork();
    [[nodiscard]] std::expected<StartOutcome, BootError> startNetworkOrSafe();
    [[nodiscard]] std::expected<StartOutcome, BootError> restartOrStay(
        BootError cause);
    void enterMinimalMode();
    void connectWifi();
    [[nodiscard]] std::expected<void, BootError> superviseAccess(
        core::Instant<core::ms> now);

    Services services_;
    RecoveryButtonTimeline timeline_;
    ConfirmCycle confirm_;
    NoAccessPathPolicy noAccess_{
        core::Instant<core::ms>{core::Delay<core::ms>{0}}};
    bool leftForSafe_ = false;
    StartOutcome outcome_ = StartOutcome::Continued;
};

}  // namespace boot
