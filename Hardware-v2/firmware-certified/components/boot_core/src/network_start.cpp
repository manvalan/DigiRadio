// uses-cert: stamp-file GOLD D507-A55E-7DAB-573F
/// @file
/// Steps of the network start and of its retries.

#include "boot/network_start.hpp"

namespace boot {

// uses-cert: stamp GOLD F251-D219-6CB4-0C94
NetworkStart::NetworkStart(NetworkServices services) noexcept
    : services_(services),
      appRetry_(services.networkUp, services.stackStatus)
{
}

// uses-cert: stamp GOLD 3C80-DEF2-E0BE-63F3
std::expected<void, BootError> NetworkStart::bringUp()
{
    return bringStackUp().and_then(
        [this] { return services_.http.start(); });
}

// uses-cert: stamp GOLD D8B5-479E-5EF7-7BE4
void NetworkStart::bringUpOnce()
{
    if (!bringUp()) {
        fail(ImageTrust::OnTrial);
    }
}

// uses-cert: stamp GOLD 764C-7A2A-2A11-77D1
void NetworkStart::fail(ImageTrust trust)
{
    policy_.onFailure(trust);
    publish();
}

// uses-cert: stamp GOLD 8D96-38D8-FD31-BDBA
StackVerdict NetworkStart::verdict() const noexcept
{
    return policy_.verdict();
}

// uses-cert: stamp GOLD 6497-CE55-7778-B985
void NetworkStart::startStation(SetupAccess access)
{
    if (!stackUp_) {
        return;
    }
    services_.networkUp.start(access);
}

// uses-cert: stamp GOLD 1433-A439-52E3-BD4D
void NetworkStart::retry(core::Instant<core::ms> now)
{
    if (policy_.verdict() == StackVerdict::RetryLater) {
        retryStack(now);
        return;
    }
    appRetry_.retry(now);
}

/// Only a confirmed image retries, so a failure here is one of its own.
// uses-cert: stamp GOLD 9901-2BCC-0963-B54B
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

// uses-cert: stamp GOLD 4485-8686-22F0-BCCA
std::expected<void, BootError> NetworkStart::bringStackUp()
{
    if (stackUp_) {
        return {};
    }
    return services_.stack.start().transform([this] {
        stackUp_ = true;
        connectWifi();
    });
}

/// A retry has no start order behind it: the port is called here, after the
/// server, whose failure does not hold the Wi-Fi task back.
// uses-cert: stamp GOLD 7C71-7FAF-1FEA-B538
std::expected<void, BootError> NetworkStart::serveWithStation()
{
    return bringStackUp().and_then([this] {
        const auto served = services_.http.start();
        services_.networkUp.start(SetupAccess::Allowed);
        return served;
    });
}

// uses-cert: stamp GOLD 105B-BAC9-F0A3-6FEA
void NetworkStart::connectWifi()
{
    const auto credentials = services_.credentials.read();
    if (!credentials) {
        services_.presence.set(CredentialPresence::Missing);
        return;
    }
    static_cast<void>(services_.wifi.connect(*credentials));
}

/// A stack that is up stays Started for an image on trial, whatever the
/// server did.
// uses-cert: stamp GOLD D32A-56B5-B8A7-CBC0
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
