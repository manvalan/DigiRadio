// uses-cert: stamp-file GOLD 31FE-F9D8-7163-4E7B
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

// uses-cert: stamp GOLD B7A0-57EA-D08F-4561
NetworkStart::NetworkStart(NetworkServices services) noexcept
    : services_(services),
      appRetry_(services.networkUp, services.stackStatus)
{
}

// uses-cert: stamp GOLD 9894-E864-E95F-9459
std::expected<void, BootError> NetworkStart::bringUp()
{
    return bringStackUp().and_then(
        [this] { return services_.http.start(); });
}

// uses-cert: stamp GOLD 8201-1952-0673-3EAF
void NetworkStart::bringUpOnce()
{
    if (!bringUp()) {
        fail(ImageTrust::OnTrial);
    }
}

// uses-cert: stamp GOLD 8F6A-302E-DFA3-D13B
void NetworkStart::fail(ImageTrust trust)
{
    policy_.onFailure(trust);
    publish();
}

// uses-cert: stamp GOLD DDC0-084B-737B-757D
void NetworkStart::stayWithoutSafe()
{
    if (stackUp_) {
        return;
    }
    policy_.stayWithoutSafe();
    publish();
}

// uses-cert: stamp GOLD 1A5C-CD5A-228C-83A3
StackVerdict NetworkStart::verdict() const noexcept
{
    return policy_.verdict();
}

// uses-cert: stamp GOLD 1384-845F-111D-01D9
void NetworkStart::startStation(SetupAccess access)
{
    if (!stackUp_) {
        return;
    }
    services_.networkUp.start(access);
}

// uses-cert: stamp GOLD 30BD-8126-113C-D8FB
void NetworkStart::retry(core::Instant<core::ms> now)
{
    if (policy_.verdict() == StackVerdict::RetryLater) {
        retryStack(now);
        return;
    }
    appRetry_.retry(now);
}

/// Whoever retries stays in this image, so a failure here asks for one more
/// retry, as for a confirmed image.
// uses-cert: stamp GOLD 5E01-DED6-83E9-24DF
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

// uses-cert: stamp GOLD 9FE6-AC82-1468-4745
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
// uses-cert: stamp GOLD D46D-6F4B-C028-CD32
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
// uses-cert: stamp GOLD 0825-CA80-E39E-E6CF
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
