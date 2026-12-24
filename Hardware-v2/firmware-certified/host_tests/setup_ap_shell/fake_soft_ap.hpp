// uses-cert: stamp-file GOLD 3FB5-5CE9-01E2-676B
/// @file
/// A station and a driver that record the order of their calls.
#pragma once

#include <expected>
#include <set>
#include <string>
#include <vector>

#include "boot/station_radio.hpp"
#include "setup_ap_shell/esp_soft_ap_api.hpp"

namespace setup_ap_test {

/// The calls made, and the ones that must fail.
// uses-cert: stamp GOLD CD53-3D4A-2829-613F
struct CallLog {
    /// Names of the calls, in order.
    std::vector<std::string> calls;
    /// Names of the calls that fail.
    std::set<std::string> failing;

    /// Records the call and tells whether it succeeds.
    // uses-cert: stamp GOLD 240B-17DD-B578-FFF0
    bool record(const std::string& call)
    {
        calls.push_back(call);
        return !failing.contains(call);
    }
};

/// A station that records its start.
// uses-cert: stamp GOLD 19F1-E08C-27C5-6582
class FakeStationRadio final : public boot::IStationRadio {
public:
    /// Writes into the log, which must outlive the station.
    // uses-cert: stamp GOLD 8F1B-66AA-B6D9-EAAC
    explicit FakeStationRadio(CallLog& log) : log_(log) {}

    /// Records "station".
    // uses-cert: stamp GOLD 8608-9B92-5940-3D5B
    std::expected<void, boot::BootError> ensureStarted() override
    {
        if (!log_.record("station")) {
            return std::unexpected(boot::BootError::ConnectFailed);
        }
        return {};
    }

private:
    CallLog& log_;
};

/// A driver that records its calls.
// uses-cert: stamp GOLD 0FF6-E6F9-7413-4EE2
class FakeSoftApApi final : public setup_ap_shell::IEspSoftApApi {
public:
    /// Writes into the log, which must outlive the driver.
    // uses-cert: stamp GOLD E646-7A90-FBB9-B19F
    explicit FakeSoftApApi(CallLog& log) : log_(log) {}

    /// Records "interface".
    // uses-cert: stamp GOLD 3B1A-CA11-393F-C9A0
    boot_shell::EspResult<void> createInterface() override
    {
        return answer("interface");
    }

    /// Records "off".
    // uses-cert: stamp GOLD CB81-0834-5318-2D14
    boot_shell::EspResult<void> stopRadio() override
    {
        return answer("off");
    }

    /// Records "both".
    // uses-cert: stamp GOLD 62D7-0714-C79C-7C28
    boot_shell::EspResult<void> enterAccessPointAndStation() override
    {
        return answer("both");
    }

    /// Records "configure" and the name.
    // uses-cert: stamp GOLD 2DAD-DB20-5B31-0EFA
    boot_shell::EspResult<void> configure(
        const setup_ap::ApConfig& config) override
    {
        return answer("configure " + std::string(config.ssid.text()));
    }

    /// Records "on".
    // uses-cert: stamp GOLD C214-4E04-54A5-B0A7
    boot_shell::EspResult<void> startRadio() override
    {
        return answer("on");
    }

    /// Records "leave".
    // uses-cert: stamp GOLD 644E-7A60-F058-03D2
    boot_shell::EspResult<void> leaveAccessPoint() override
    {
        return answer("leave");
    }

private:
    // uses-cert: stamp GOLD EA6E-C540-1FB9-2AB3
    boot_shell::EspResult<void> answer(const std::string& call)
    {
        if (!log_.record(call)) {
            return std::unexpected(boot_shell::kEspFail);
        }
        return {};
    }

    CallLog& log_;
};

}  // namespace setup_ap_test
