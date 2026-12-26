// uses-cert: stamp-file GOLD 8644-E208-AF00-AD59
/// @file
/// Steps of the network start and of its retries.

#include "boot/network_start.hpp"

namespace boot {

// uses-cert: stamp GOLD 4A78-9205-B71B-84A9
NetworkStart::NetworkStart(NetworkServices services) noexcept
    : services_(services)
{
}

// uses-cert: stamp GOLD 9749-1395-4261-F87C
std::expected<void, BootError> NetworkStart::bringUp()
{
    return bringStackUp().and_then(
        [this] { return services_.http.start(); });
}

// uses-cert: stamp GOLD CEF0-2A91-A0FD-A6B3
void NetworkStart::bringUpOnce()
{
    if (!bringUp()) {
        fail(ImageTrust::OnTrial);
    }
}

// uses-cert: stamp GOLD 81D0-1D1A-6CAF-1057
void NetworkStart::fail(ImageTrust trust)
{
    policy_.onFailure(trust);
    publish();
}

// uses-cert: stamp GOLD 112F-842B-9EC1-8A0F
StackVerdict NetworkStart::verdict() const noexcept
{
    return policy_.verdict();
}

// uses-cert: stamp GOLD AA1C-C149-E764-8644
void NetworkStart::startStation(SetupAccess access)
{
    if (policy_.verdict() == StackVerdict::RetryLater && !stackUp_) {
        return;
    }
    services_.wifiTask.start(access);
}

/// Only a confirmed image retries, so a failure here is one of its own.
// uses-cert: stamp GOLD DE99-377A-85A1-A6BA
void NetworkStart::retry(core::Instant<core::ms> now)
{
    if (policy_.verdict() != StackVerdict::RetryLater) {
        return;
    }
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

// uses-cert: stamp GOLD 9E61-39A5-DF66-3FE8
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

/// A retry has no start order behind it: the Wi-Fi task is started here,
/// between the station and the server.
// uses-cert: stamp GOLD 1E9A-8602-7D35-28FE
std::expected<void, BootError> NetworkStart::serveWithStation()
{
    return bringStackUp().and_then([this] {
        services_.wifiTask.start(SetupAccess::Allowed);
        return services_.http.start();
    });
}

// uses-cert: stamp GOLD CF38-4591-C40D-F61B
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
// uses-cert: stamp GOLD 85C6-061F-4621-FE1D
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
