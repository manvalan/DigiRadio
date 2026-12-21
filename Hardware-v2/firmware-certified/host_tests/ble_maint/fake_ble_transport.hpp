// uses-cert: stamp-file GOLD 3CFA-26E3-D59F-4770
/// @file
/// Fakes of the BLE transport and of the Wi-Fi link, for the tests of the
/// maintenance service.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <vector>

#include "ble_maint/ble_transport.hpp"
#include "boot/wifi.hpp"

namespace ble_maint_test {

/// One call to advertise: the mode and the interval.
// uses-cert: stamp GOLD AE42-DDF6-963D-95B7
struct Advertised {
    /// Mode asked for.
    ble_maint::AdvertisingMode mode;
    /// Interval asked for, in milliseconds.
    std::uint32_t intervalMs;
};

/// What the fake transport saw.
// uses-cert: stamp GOLD 90E2-29DE-8363-3B03
struct TransportLog {
    /// Starts that were asked for.
    std::size_t starts = 0;
    /// Stops that were asked for.
    std::size_t stops = 0;
    /// Every advertise call, in order.
    std::vector<Advertised> advertised;
};

/// Transport that logs its calls and can fail to start.
// uses-cert: stamp GOLD E4A4-6F01-4854-24D9
class FakeTransport final : public ble_maint::IBleTransport {
public:
    /// Writes what it saw in the log, which must outlive the fake.
    // uses-cert: stamp GOLD C52A-DF26-578F-DF26
    explicit FakeTransport(TransportLog& log) : log_(log) {}

    /// Makes every later start fail.
    // uses-cert: stamp GOLD CF64-278D-701D-A4E0
    void failToStart() { failing_ = true; }

    /// Logs the start, or fails.
    // uses-cert: stamp GOLD 630E-7D87-DBC6-2F70
    std::expected<void, ble_maint::TransportError> start(
        const ble_maint::PasswordRecord& record) override
    {
        static_cast<void>(record);
        if (failing_) {
            return std::unexpected(ble_maint::TransportError::StartFailed);
        }
        ++log_.starts;
        return {};
    }

    /// Logs the call.
    // uses-cert: stamp GOLD 0F7F-D3BD-4B40-B0F1
    void advertise(ble_maint::AdvertisingMode mode,
                   std::uint32_t intervalMs) override
    {
        log_.advertised.push_back(Advertised{mode, intervalMs});
    }

    /// Logs the call.
    // uses-cert: stamp GOLD BA93-389D-27AA-63C4
    void stop() override { ++log_.stops; }

private:
    TransportLog& log_;
    bool failing_ = false;
};

/// Wi-Fi link whose state the test sets; it never joins anything.
// uses-cert: stamp GOLD 7075-1C7A-52C9-568B
class FakeLink final : public boot::IWifi {
public:
    /// The link goes up.
    // uses-cert: stamp GOLD 7F02-65B6-A700-8AC9
    void bringUp() { up_ = true; }

    /// The link goes down.
    // uses-cert: stamp GOLD 4680-AFFD-573A-83A5
    void takeDown() { up_ = false; }

    /// The fake joins nothing; it only counts that it was asked.
    // uses-cert: stamp GOLD 2A4A-51F9-F4A7-A3CA
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override
    {
        joinsAsked_ += credentials.ssid().size();
        return {};
    }

    /// Whether the test says the link is up.
    // uses-cert: stamp GOLD 23DD-4455-146C-D6EF
    bool isConnected() const override { return up_; }

    /// No address.
    // uses-cert: stamp GOLD F662-BF0F-DA1C-E19B
    std::string ipAddress() const override { return {}; }

private:
    bool up_ = false;
    std::size_t joinsAsked_ = 0;
};

}  // namespace ble_maint_test
