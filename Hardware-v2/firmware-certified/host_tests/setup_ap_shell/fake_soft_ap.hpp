// uses-cert: stamp-file GOLD 055F-06B2-DE72-9B69
/// @file
/// A station and a driver that record the order of their calls.
#pragma once

#include <expected>
#include <string>
#include <vector>

#include "setup_ap/station_radio.hpp"
#include "setup_ap_shell/esp_soft_ap_api.hpp"

namespace setup_ap_test {

/// The calls made, and the one that must fail.
// uses-cert: stamp GOLD FE37-0D02-077C-B573
struct CallLog {
    /// Names of the calls, in order.
    std::vector<std::string> calls;
    /// Name of the call that fails; empty for none.
    std::string failing;

    /// Records the call and tells whether it succeeds.
    // uses-cert: stamp GOLD 5C01-2BF7-44B8-9B9E
    bool record(const std::string& call)
    {
        calls.push_back(call);
        return call != failing;
    }
};

/// A station that records its start.
// uses-cert: stamp GOLD 1278-D143-26D5-40DB
class FakeStationRadio final : public setup_ap::IStationRadio {
public:
    /// Writes into the log, which must outlive the station.
    // uses-cert: stamp GOLD CBBB-9343-C3F8-4EA1
    explicit FakeStationRadio(CallLog& log) : log_(log) {}

    /// Records "station".
    // uses-cert: stamp GOLD D3E4-D042-600E-2247
    std::expected<void, setup_ap::ApError> ensureStarted() override
    {
        if (!log_.record("station")) {
            return std::unexpected(setup_ap::ApError::Radio);
        }
        return {};
    }

private:
    CallLog& log_;
};

/// A driver that records its calls.
// uses-cert: stamp GOLD 42DF-EC45-4435-D121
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
