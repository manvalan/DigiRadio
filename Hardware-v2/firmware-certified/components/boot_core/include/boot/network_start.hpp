// uses-cert: stamp-file GOLD 9148-9940-9860-76D0
/// @file
/// The start of the network, step by step: stack, station, server, and the
/// retries of the step that failed.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"
#include "boot/credential_presence.hpp"
#include "boot/http_listener.hpp"
#include "boot/network_stack.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/stack_retry_policy.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_task_start.hpp"

namespace boot {

/// Collaborators of the network start.
// uses-cert: stamp GOLD 6D8C-58EA-FAB6-2979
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
    /// Starts the Wi-Fi task, which needs the stack.
    IWifiTaskStart& wifiTask;
};

/// Starts the stack once and connects the station; starts the server. After
/// a failure of a confirmed image it retries from the failed step, on the
/// calls of retry().
// uses-cert: stamp GOLD BB15-6326-16BE-AC59
class NetworkStart {
public:
    /// Uses the collaborators, which must outlive it.
    explicit NetworkStart(NetworkServices services) noexcept;

    /// Starts the steps not yet done: stack and station, then the server.
    [[nodiscard]] std::expected<void, BootError> bringUp();

    /// bringUp() with no retry, for the minimal mode: a failure is only
    /// published.
    void bringUpOnce();

    /// Takes a failed bringUp() of an image of the given trust and publishes
    /// it.
    void fail(ImageTrust trust);

    /// What to do about the last bringUp().
    [[nodiscard]] StackVerdict verdict() const noexcept;

    /// Starts the Wi-Fi task, unless a retry still owes the stack.
    void startStation(SetupAccess access);

    /// When a retry is due, starts the steps not yet done and the Wi-Fi
    /// task as soon as the stack is up.
    void retry(core::Instant<core::ms> now);

private:
    [[nodiscard]] std::expected<void, BootError> bringStackUp();
    [[nodiscard]] std::expected<void, BootError> serveWithStation();
    void connectWifi();
    void publish() noexcept;

    NetworkServices services_;
    StackRetryPolicy policy_;
    bool stackUp_ = false;
};

}  // namespace boot
