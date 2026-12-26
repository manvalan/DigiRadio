// uses-cert: stamp-file GOLD 48B0-252F-FD52-B620
/// @file
/// Steps of the network start and of its retries.

#include "boot/network_start.hpp"

namespace boot {

namespace {

/// Reads the credentials and asks the station to join; without them it says
/// so.
// uses-cert: stamp GOLD 4C03-CBAE-4465-99D9
void connectStation(const NetworkServices& services)
{
    const auto credentials = services.credentials.read();
    if (!credentials) {
        services.presence.set(CredentialPresence::Missing);
        return;
    }
    static_cast<void>(services.wifi.connect(*credentials));
}

}  // namespace

// uses-cert: stamp GOLD 6CFE-CF17-1141-6728
NetworkStart::NetworkStart(NetworkServices services) noexcept
    : services_(services),
      appRetry_(services.networkUp, services.stackStatus)
{
}

// uses-cert: stamp GOLD FFCA-D8BF-DE7E-47E3
std::expected<void, BootError> NetworkStart::bringUp()
{
    return bringStackUp().and_then(
        [this] { return services_.http.start(); });
}

// uses-cert: stamp GOLD 98D7-D3D3-47B4-AE1E
void NetworkStart::bringUpOnce()
{
    if (!bringUp()) {
        fail(ImageTrust::OnTrial);
    }
}

// uses-cert: stamp GOLD 2646-C33A-1253-FB09
void NetworkStart::fail(ImageTrust trust)
{
    policy_.onFailure(trust);
    publish();
}

// uses-cert: stamp GOLD FAC4-E20B-EF03-5530
StackVerdict NetworkStart::verdict() const noexcept
{
    return policy_.verdict();
}

// uses-cert: stamp GOLD 3021-A64D-F5CE-C009
void NetworkStart::startStation(SetupAccess access)
{
    if (!stackUp_) {
        return;
    }
    services_.networkUp.start(access);
}

// uses-cert: stamp GOLD B018-FEC6-CBD1-CCF2
void NetworkStart::retry(core::Instant<core::ms> now)
{
    if (policy_.verdict() == StackVerdict::RetryLater) {
        retryStack(now);
        return;
    }
    appRetry_.retry(now);
}

/// Only a confirmed image retries, so a failure here is one of its own.
// uses-cert: stamp GOLD A877-659F-F9CD-2992
void NetworkStart::retryStack(core::Instant<core::ms> now)
{
    policy_.schedule(now);
    if (!policy_.due(now)) {
        return;
    }
    if (serveWithStation()) {
        policy_.onSuccess();
        publish();
        return;
    }
    fail(ImageTrust::Confirmed);
    policy_.schedule(now);
}

// uses-cert: stamp GOLD 5A5C-0D1B-C091-DBD1
std::expected<void, BootError> NetworkStart::bringStackUp()
{
    if (stackUp_) {
        return {};
    }
    return services_.stack.start().transform([this] {
        stackUp_ = true;
        connectStation(services_);
    });
}

/// A retry has no start order behind it: the port is called here, after the
/// server, whose failure does not hold the Wi-Fi task back.
// uses-cert: stamp GOLD 3090-E98A-FE18-6FEE
std::expected<void, BootError> NetworkStart::serveWithStation()
{
    return bringStackUp().and_then([this] {
        const auto served = services_.http.start();
        services_.networkUp.start(SetupAccess::Allowed);
        return served;
    });
}

/// A stack that is up stays Started for an image on trial, whatever the
/// server did.
// uses-cert: stamp GOLD 6C60-3B9D-889C-D884
void NetworkStart::publish() noexcept
{
    NetworkStackStatus status = NetworkStackStatus::Started;
    if (policy_.verdict() == StackVerdict::RetryLater) {
        status = NetworkStackStatus::Retrying;
    } else if (!stackUp_) {
        status = NetworkStackStatus::Failed;
    }
    services_.stackStatus.setEventLoop(services_.stack.eventLoopReady()
                                           ? EventLoopStatus::Ready
                                           : EventLoopStatus::Failed);
    services_.stackStatus.set(status, policy_.attempts());
}

}  // namespace boot
