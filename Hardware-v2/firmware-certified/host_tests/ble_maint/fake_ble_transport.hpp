// uses-cert: stamp-file GOLD F2A7-D9C6-2D45-EF39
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
// uses-cert: stamp GOLD 186E-CAA2-6DD9-DB56
struct Advertised {
    /// Mode asked for.
    ble_maint::AdvertisingMode mode;
    /// Interval asked for.
    core::Delay<core::ms> interval;
};

/// What the fake transport saw.
// uses-cert: stamp GOLD 6367-DC7C-BCAA-6515
struct TransportLog {
    /// Starts that succeeded.
    std::size_t starts = 0;
    /// Starts that were asked for, failed ones included.
    std::size_t startAttempts = 0;
    /// Stops that were asked for.
    std::size_t stops = 0;
    /// Every advertise call, in order.
    std::vector<Advertised> advertised;
};

/// Transport that logs its calls and can fail to start or to advertise.
// uses-cert: stamp GOLD BE25-197F-559D-A19D
class FakeTransport final : public ble_maint::IBleTransport {
public:
    /// Writes what it saw in the log, which must outlive the fake.
    // uses-cert: stamp GOLD 4478-125C-CC26-04CB
    explicit FakeTransport(TransportLog& log) : log_(log) {}

    /// Makes every later start fail.
    // uses-cert: stamp GOLD DF50-AD99-81D2-F522
    void failToStart() { failing_ = true; }

    /// Makes later starts succeed again.
    // uses-cert: stamp GOLD 8549-FE8A-B6FF-3BE6
    void startWorks() { failing_ = false; }

    /// Makes every later advertise that is not Off fail.
    // uses-cert: stamp GOLD ABC9-940C-66B6-3898
    void failToAdvertise() { deaf_ = true; }

    /// Makes later advertise calls succeed again.
    // uses-cert: stamp GOLD F988-60F1-B3E7-61D5
    void advertiseWorks() { deaf_ = false; }

    /// Logs the start, or fails.
    // uses-cert: stamp GOLD 0204-8DAF-7B54-AB14
    std::expected<void, ble_maint::TransportError> start(
        const ble_maint::PasswordRecord& record) override
    {
        static_cast<void>(record);
        ++log_.startAttempts;
        if (failing_) {
            return std::unexpected(ble_maint::TransportError::StartFailed);
        }
        ++log_.starts;
        return {};
    }

    /// Logs the call.
    // uses-cert: stamp GOLD FD30-A494-B801-0900
    std::expected<void, ble_maint::TransportError> advertise(
        ble_maint::AdvertisingMode mode,
        core::Delay<core::ms> interval) override
    {
        log_.advertised.push_back(Advertised{mode, interval});
        if (deaf_ && mode != ble_maint::AdvertisingMode::Off) {
            return std::unexpected(ble_maint::TransportError::StartFailed);
        }
        return {};
    }

    /// Logs the call.
    // uses-cert: stamp GOLD AC03-2AE7-69AB-0686
    void stop() override { ++log_.stops; }

private:
    TransportLog& log_;
    bool failing_ = false;
    bool deaf_ = false;
};

/// Wi-Fi link whose state the test sets; it never joins anything.
// uses-cert: stamp GOLD D1DD-E398-CFCE-9CCF
class FakeLink final : public boot::IWifi {
public:
    /// The link goes up.
    // uses-cert: stamp GOLD EF0B-8EFD-D15D-E19C
    void bringUp() { up_ = true; }

    /// The link goes down.
    // uses-cert: stamp GOLD A68B-DB2B-3307-DE60
    void takeDown() { up_ = false; }

    /// The fake joins nothing; it only counts that it was asked.
    // uses-cert: stamp GOLD D383-5B18-5F61-C5CD
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override
    {
        joinsAsked_ += credentials.ssid().size();
        return {};
    }

    /// Whether the test says the link is up.
    // uses-cert: stamp GOLD 000D-8F8E-6A4B-1618
    bool isConnected() const override { return up_; }

    /// No address.
    // uses-cert: stamp GOLD DA6D-C559-73C8-B116
    std::string ipAddress() const override { return {}; }

private:
    bool up_ = false;
    std::size_t joinsAsked_ = 0;
};

}  // namespace ble_maint_test
