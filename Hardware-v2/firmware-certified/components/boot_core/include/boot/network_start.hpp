// uses-cert: stamp-file GOLD 2EFC-8BE3-DB0E-843C
/// @file
/// The start of the network, step by step: stack, station, server, and the
/// retries of the step that failed.
#pragma once

#include <expected>

#include "boot/app_server_retry.hpp"
#include "boot/boot_error.hpp"
#include "boot/credential_presence.hpp"
#include "boot/http_listener.hpp"
#include "boot/network_stack.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/network_up_start.hpp"
#include "boot/stack_retry_policy.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_source.hpp"

namespace boot {

/// Collaborators of the network start.
// uses-cert: stamp GOLD 7B7B-805B-6BEE-C3BA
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
    /// Starts the Wi-Fi task and the application server, which need the
    /// stack.
    INetworkUpStart& networkUp;
};

/// Starts the stack once and connects the station; starts the server. After
/// a failure of a confirmed image, or of the stack with no safe image to
/// leave for, it retries from the failed step, on the calls of retry().
// uses-cert: stamp GOLD E630-14A8-5092-6EB3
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

    /// Called when a GoToSafe found no safe image. With the stack down, the
    /// verdict becomes RetryLater and retry() works from then on; with the
    /// stack up nothing changes.
    void stayWithoutSafe();

    /// What to do about the last bringUp().
    [[nodiscard]] StackVerdict verdict() const noexcept;

    /// Calls the port of the Wi-Fi task and of the application server,
    /// unless the stack is not up: the Wi-Fi driver needs it.
    void startStation(SetupAccess access);

    /// When a retry is due, starts the steps not yet done and calls the
    /// port as soon as the stack is up. With the network up, retries a
    /// failed application server.
    void retry(core::Instant<core::ms> now);

private:
    [[nodiscard]] std::expected<void, BootError> bringStackUp();
    [[nodiscard]] std::expected<void, BootError> serveWithStation();
    void retryStack(core::Instant<core::ms> now);
    void publish() noexcept;

    NetworkServices services_;
    StackRetryPolicy policy_;
    bool stackUp_ = false;
    AppServerRetry appRetry_;
};

}  // namespace boot
