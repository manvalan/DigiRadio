// uses-cert: stamp-file GOLD B975-0A64-B622-BA6F
/// @file
/// Start order of the boot path: wiring of the collaborators, no decisions
/// of its own beyond the order in which they are asked.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_control.hpp"
#include "boot/boot_error.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/button.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/delay.hpp"
#include "boot/health_source.hpp"
#include "boot/http_listener.hpp"
#include "boot/network_stack.hpp"
#include "boot/recovery_button_timeline.hpp"
#include "boot/self_test_source.hpp"
#include "boot/slot_table.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_source.hpp"

namespace boot {

/// What the start order ended with: the normal boot, or a restart into the
/// safe image that has already been requested.
enum class StartOutcome { Continued, SafeRequested };

/// Collaborators of the recovery window and of the boot decision to safe.
// uses-cert: stamp GOLD ACDF-C443-3496-AF7B
struct RecoveryServices {
    /// BOOT button sampled during the window.
    IButton& button;
    /// Wait between two samples.
    IDelay& delay;
    /// Slot table, to find the safe image.
    ISlotTable& slots;
    /// Control that selects the slot and restarts the board.
    IBootControl& control;
};

/// Collaborators of the network start.
// uses-cert: stamp GOLD C47C-1D04-AA9B-CC72
struct NetworkServices {
    /// TCP/IP stack, started before anything that opens a socket.
    INetworkStack& stack;
    /// Source of the stored home Wi-Fi credentials.
    IWifiCredentialSource& credentials;
    /// Station that joins the network.
    IWifi& wifi;
    /// HTTP server that serves the boot endpoints.
    IHttpListener& http;
};

/// Every collaborator of the boot path, passed as one object.
// uses-cert: stamp GOLD 7F5D-4053-718E-12F0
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
};

/// Runs the start order: record the boot, sample the recovery button, apply
/// the guard, start the stack, connect, serve. Confirmation runs later, through
/// confirmTick().
// uses-cert: stamp GOLD 0440-EDB4-88F3-4590
class Application {
public:
    /// Wires the application to its services.
    explicit Application(Services services) noexcept;

    /// Runs the start order once. Returns SafeRequested when a restart into
    /// the safe image was asked, which ends the start.
    [[nodiscard]] std::expected<StartOutcome, BootError> startOrder();

    /// Gives the confirm cycle the uptime of the board, once per period.
    [[nodiscard]] std::expected<void, BootError> confirmTick(
        std::uint32_t nowMs);

private:
    [[nodiscard]] bool runRecoveryWindow();
    [[nodiscard]] std::expected<StartOutcome, BootError> goToSafe();
    [[nodiscard]] std::expected<StartOutcome, BootError> startNetwork();
    [[nodiscard]] std::expected<StartOutcome, BootError> startNetworkOrSafe();
    void connectWifi();

    Services services_;
    RecoveryButtonTimeline timeline_;
    ConfirmCycle confirm_;
};

}  // namespace boot
