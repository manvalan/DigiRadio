// uses-cert: stamp-file GOLD 66C6-2A8E-73CD-088D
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
// uses-cert: stamp GOLD CE1B-795A-61BB-BA48
struct CallLog {
    /// Names of the calls, in order.
    std::vector<std::string> calls;
    /// Names of the calls that fail.
    std::set<std::string> failing;

    /// Records the call and tells whether it succeeds.
    // uses-cert: stamp GOLD 1FE3-6C1A-D0F1-5A26
    bool record(const std::string& call)
    {
        calls.push_back(call);
        return !failing.contains(call);
    }
};

/// A station that records its start.
// uses-cert: stamp GOLD 2EC3-1927-1948-DBFF
class FakeStationRadio final : public boot::IStationRadio {
public:
    /// Writes into the log, which must outlive the station.
    // uses-cert: stamp GOLD CBBB-9343-C3F8-4EA1
    explicit FakeStationRadio(CallLog& log) : log_(log) {}

    /// Records "station".
    // uses-cert: stamp GOLD AD10-DD67-FA0B-3540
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
// uses-cert: stamp GOLD AD14-35A4-1E02-564A
class FakeSoftApApi final : public setup_ap_shell::IEspSoftApApi {
public:
    /// Writes into the log, which must outlive the driver.
    // uses-cert: stamp GOLD 77B4-34AB-1BC1-7818
    explicit FakeSoftApApi(CallLog& log) : log_(log) {}

    /// Records "interface".
    // uses-cert: stamp GOLD A61F-E8A8-644B-4FCC
    boot_shell::EspResult<void> createInterface() override
    {
        return answer("interface");
    }

    /// Records "off".
    // uses-cert: stamp GOLD EE53-7117-678A-7CA0
    boot_shell::EspResult<void> stopRadio() override
    {
        return answer("off");
    }

    /// Records "both".
    // uses-cert: stamp GOLD 4C0A-B6B7-D28E-302E
    boot_shell::EspResult<void> enterAccessPointAndStation() override
    {
        return answer("both");
    }

    /// Records "configure" and the name.
    // uses-cert: stamp GOLD 4BA6-AEAC-2CAA-4D0E
    boot_shell::EspResult<void> configure(
        const setup_ap::ApConfig& config) override
    {
        return answer("configure " + std::string(config.ssid.text()));
    }

    /// Records "on".
    // uses-cert: stamp GOLD A85F-45DA-A4EB-168E
    boot_shell::EspResult<void> startRadio() override
    {
        return answer("on");
    }

    /// Records "leave".
    // uses-cert: stamp GOLD 796D-480E-19A7-0C9B
    boot_shell::EspResult<void> leaveAccessPoint() override
    {
        return answer("leave");
    }

private:
    // uses-cert: stamp GOLD C1D2-5923-E465-C3E3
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
