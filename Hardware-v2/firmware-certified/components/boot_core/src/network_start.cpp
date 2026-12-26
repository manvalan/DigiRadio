// uses-cert: stamp-file GOLD 3161-F96B-8D16-882E
/// @file
/// Steps of the network start and of its retries.

#include "boot/network_start.hpp"

namespace boot {

// uses-cert: stamp GOLD 7E97-B247-0BF3-AE9C
NetworkStart::NetworkStart(NetworkServices services) noexcept
    : services_(services),
      appRetry_(services.networkUp, services.stackStatus)
{
}

// uses-cert: stamp GOLD C8CA-EBB5-EFAE-5A3E
std::expected<void, BootError> NetworkStart::bringUp()
{
    return bringStackUp().and_then(
        [this] { return services_.http.start(); });
}

// uses-cert: stamp GOLD CAD2-0A0D-56B2-FCAC
void NetworkStart::bringUpOnce()
{
    if (!bringUp()) {
        fail(ImageTrust::OnTrial);
    }
}

// uses-cert: stamp GOLD 3B89-A814-303B-53D9
void NetworkStart::fail(ImageTrust trust)
{
    policy_.onFailure(trust);
    publish();
}

// uses-cert: stamp GOLD D656-E9C5-C9F9-5164
StackVerdict NetworkStart::verdict() const noexcept
{
    return policy_.verdict();
}

// uses-cert: stamp GOLD C700-8481-7D32-1A4A
void NetworkStart::startStation(SetupAccess access)
{
    if (policy_.verdict() == StackVerdict::RetryLater && !stackUp_) {
        return;
    }
    services_.networkUp.start(access);
}

// uses-cert: stamp GOLD 6034-BB06-6029-CA0D
void NetworkStart::retry(core::Instant<core::ms> now)
{
    if (policy_.verdict() == StackVerdict::RetryLater) {
        retryStack(now);
        return;
    }
    appRetry_.retry(now);
}

/// Only a confirmed image retries, so a failure here is one of its own.
// uses-cert: stamp GOLD 3248-0E64-9F03-E5F1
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

// uses-cert: stamp GOLD E259-F41C-170E-8A21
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
// uses-cert: stamp GOLD 1245-AEC8-DFF2-2C28
std::expected<void, BootError> NetworkStart::serveWithStation()
{
    return bringStackUp().and_then([this] {
        const auto served = services_.http.start();
        services_.networkUp.start(SetupAccess::Allowed);
        return served;
    });
}

// uses-cert: stamp GOLD 1910-1223-2E01-B8A5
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
// uses-cert: stamp GOLD 4596-8D06-E0FA-3311
void NetworkStart::publish() noexcept
{
    NetworkStackStatus status = NetworkStackStatus::Started;
    if (policy_.verdict() == StackVerdict::RetryLater) {
        status = NetworkStackStatus::Retrying;
    } else if (!stackUp_) {
        status = NetworkStackStatus::Failed;
    }
    services_.stackStatus.set(status, policy_.attempts());
}

}  // namespace boot
