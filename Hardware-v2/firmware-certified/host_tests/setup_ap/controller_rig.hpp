// uses-cert: stamp-file GOLD E3A0-CA9D-EAE0-8616
/// @file
/// A controller with a scripted network and a recorded access point.
#pragma once

#include <expected>
#include <string>
#include <vector>

#include "ap_test_constants.hpp"
#include "ble_maint/fake_board_ap_secret.hpp"
#include "instant_at.hpp"
#include "setup_ap/access_point_controller.hpp"
#include "setup_ap/board_ap_config.hpp"

namespace setup_ap_test {

/// A station that is on the network when the test says so.
// uses-cert: stamp GOLD 17AD-5FB5-F8C8-B673
class FakeStation final : public boot::IWifi {
public:
    /// Set by the test.
    bool connected = false;

    /// Not used by the access point.
    // uses-cert: stamp GOLD 5C2B-CCF3-F0C3-056E
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials&) override
    {
        return {};
    }

    /// What the test set.
    // uses-cert: stamp GOLD 81B3-D4A5-87D6-65E5
    bool isConnected() const override { return connected; }

    /// Not used by the access point.
    // uses-cert: stamp GOLD 41CE-C753-89E4-25F1
    std::string ipAddress() const override { return {}; }
};

/// An update the test switches on.
// uses-cert: stamp GOLD 8D8B-CC57-7E26-27FE
class FakeOtaFlag final : public boot::IOtaState {
public:
    /// Set by the test.
    bool running = false;

    /// What the test set.
    // uses-cert: stamp GOLD 9DF6-9A3B-3123-8B4D
    bool inProgress() const override { return running; }
};

/// Records the calls and fails when told to.
// uses-cert: stamp GOLD 317A-B860-7212-2FF9
class FakeAccessPoint final : public setup_ap::IAccessPoint {
public:
    /// Names of the calls, in order.
    std::vector<std::string> calls;
    /// Set by the test to make every call fail.
    bool broken = false;

    /// Records the name of the network.
    // uses-cert: stamp GOLD 16D7-47B9-9765-0380
    std::expected<void, setup_ap::ApError> start(
        const setup_ap::ApConfig& config) override
    {
        return record("start " + std::string(config.ssid.text()));
    }

    /// Records the closing.
    // uses-cert: stamp GOLD 0A35-15DE-E75E-083D
    std::expected<void, setup_ap::ApError> stop() override
    {
        return record("stop");
    }

private:
    // uses-cert: stamp GOLD E214-1C98-E69C-F834
    std::expected<void, setup_ap::ApError> record(const std::string& call)
    {
        calls.push_back(call);
        if (broken) {
            return std::unexpected(setup_ap::ApError::Radio);
        }
        return {};
    }
};

/// Everything the controller watches.
// uses-cert: stamp GOLD 3567-622F-324F-05AD
struct FakeNetwork {
    FakeStation station;
    boot::CredentialPresenceCell presence;
    FakeOtaFlag update;
};

/// The controller and everything around it.
// uses-cert: stamp GOLD 1471-7321-0D10-9FC7
struct ControllerRig {
    FakeNetwork network;
    FakeAccessPoint accessPoint;
    ble_maint_test::FakeBoardApSecret record;
    setup_ap::BoardApConfig config{record, core::MacAddress(kMac)};
    setup_ap::ApStateCell state;
    setup_ap::AccessPointController controller{
        {{network.station, network.presence, network.update},
         accessPoint,
         config,
         state,
         setup_ap::kDefaultApTiming}};

    /// A prepared board with nothing stored for the home network.
    // uses-cert: stamp GOLD 4DB0-0E74-5334-28E9
    ControllerRig()
    {
        record.held = kBoardPassphrase;
        network.presence.set(boot::CredentialPresence::Missing);
    }

    /// One period of the Wi-Fi task.
    // uses-cert: stamp GOLD 5466-306C-3EA2-3709
    void tickAt(core::Delay<core::ms> since)
    {
        controller.tick(test_time::at(since));
    }
};

}  // namespace setup_ap_test
